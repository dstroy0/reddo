# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Where the busiest thread of a program spends its time, on Windows.

The sampler stops each thread for a moment, reads the address of its instruction, and lets it go on. Each address inside the
program gets its function and its line from the .pdb beside the program, through llvm-symbolizer. An inline function counts
apart from the one that holds it. An address outside the program is in a library of the system.
"""

import collections
import ctypes
import os
import subprocess
import time
from ctypes import wintypes

THREADS, MODULES = 0x4, 0x18
# the rights to stop a thread and to read its registers
THREAD_READ = 0x0002 | 0x0008
CONTEXT_BYTES, FLAGS_AT, RIP_AT, CONTROL = 1232, 0x30, 0xF8, 0x100001


class ThreadEntry(ctypes.Structure):
    _fields_ = [("size", wintypes.DWORD), ("usage", wintypes.DWORD), ("thread", wintypes.DWORD), ("process", wintypes.DWORD),
                ("base", wintypes.LONG), ("delta", wintypes.LONG), ("flags", wintypes.DWORD)]


class ModuleEntry(ctypes.Structure):
    _fields_ = [("size", wintypes.DWORD), ("id", wintypes.DWORD), ("process", wintypes.DWORD), ("usage", wintypes.DWORD),
                ("own", wintypes.DWORD), ("base", ctypes.c_void_p), ("bytes", wintypes.DWORD), ("handle", wintypes.HMODULE),
                ("name", ctypes.c_wchar * 256), ("path", ctypes.c_wchar * 260)]


def system():
    kernel = ctypes.WinDLL("kernel32", use_last_error=True)
    kernel.CreateToolhelp32Snapshot.restype = wintypes.HANDLE
    kernel.OpenThread.restype = wintypes.HANDLE
    for call in (kernel.SuspendThread, kernel.ResumeThread, kernel.CloseHandle):
        call.argtypes = [wintypes.HANDLE]
    kernel.GetThreadContext.argtypes = [wintypes.HANDLE, ctypes.c_void_p]
    kernel.Thread32First.argtypes = kernel.Thread32Next.argtypes = [wintypes.HANDLE, ctypes.c_void_p]
    kernel.Module32FirstW.argtypes = [wintypes.HANDLE, ctypes.c_void_p]
    return kernel


def program_of(kernel, process):
    """The base, the size and the path of the program of a process."""
    snapshot = kernel.CreateToolhelp32Snapshot(MODULES, process)
    entry = ModuleEntry(size=ctypes.sizeof(ModuleEntry))
    found = kernel.Module32FirstW(snapshot, ctypes.byref(entry))
    kernel.CloseHandle(snapshot)
    if not found:
        raise OSError("no modules of the process %d" % process)
    return entry.base, entry.bytes, entry.path


def threads_of(kernel, process):
    snapshot = kernel.CreateToolhelp32Snapshot(THREADS, 0)
    entry, found = ThreadEntry(size=ctypes.sizeof(ThreadEntry)), []
    going = kernel.Thread32First(snapshot, ctypes.byref(entry))
    while going:
        if entry.process == process:
            found.append(entry.thread)
        going = kernel.Thread32Next(snapshot, ctypes.byref(entry))
    kernel.CloseHandle(snapshot)
    return found


def sampled(process, seconds):
    """The addresses of the thread that works the most, as offsets in the program, with None for a library."""
    kernel = system()
    base, size, path = program_of(kernel, process)
    room = ctypes.create_string_buffer(CONTEXT_BYTES + 16)
    context = (ctypes.addressof(room) + 15) & ~15
    handles = {thread: kernel.OpenThread(THREAD_READ, False, thread) for thread in threads_of(kernel, process)}
    seen = {thread: collections.Counter() for thread in handles}
    until = time.perf_counter() + seconds
    while time.perf_counter() < until:
        for thread, handle in handles.items():
            if kernel.SuspendThread(handle) == 0xFFFFFFFF:
                continue
            ctypes.c_uint32.from_address(context + FLAGS_AT).value = CONTROL
            read = kernel.GetThreadContext(handle, context)
            address = ctypes.c_uint64.from_address(context + RIP_AT).value
            kernel.ResumeThread(handle)
            if read:
                offset = address - base
                seen[thread][offset if 0 <= offset < size else None] += 1
    for handle in handles.values():
        kernel.CloseHandle(handle)
    best = max(seen.values(), key=lambda counts: sum(count for offset, count in counts.items() if offset is not None))
    return best, path


def named(path, offsets):
    """The chain of the functions and the line of each offset, the innermost first."""
    asked = "\n".join("0x%x" % offset for offset in offsets) + "\n"
    done = subprocess.run(["llvm-symbolizer", "--obj=" + path, "--relative-address", "--output-style=LLVM", "--inlines"],
                          input=asked, capture_output=True, text=True)
    chains = []
    for block in done.stdout.split("\n\n"):
        lines = [line for line in block.split("\n") if line]
        if lines:
            chains.append([(lines[at], os.path.basename(lines[at + 1].rsplit(":", 1)[0])) for at in range(0, len(lines) - 1, 2)])
    return chains


def said(counts, path, most=25):
    whole = sum(counts.values())
    inside = [offset for offset in counts if offset is not None]
    own, held, lines = collections.Counter(), collections.Counter(), collections.Counter()
    for offset, chain in zip(inside, named(path, inside)):
        if chain:
            own[chain[0][0]] += counts[offset]
            lines[chain[0][1]] += counts[offset]
            held[chain[-1][0]] += counts[offset]
    print("%d samples, %.1f %% in libraries of the system" % (whole, 100.0 * counts[None] / max(1, whole)))
    for title, table in (("function, with what is inline in it", held), ("function alone", own), ("line", lines)):
        print("\n  %%    %s" % title)
        for name, count in table.most_common(most):
            print("%6.2f %s" % (100.0 * count / whole, name))


def cmd_sample(a):
    """The functions and the lines of a running program where its busiest thread is."""
    if os.name != "nt":
        print("the sampler reads the threads of Windows")
        return 1
    counts, path = sampled(a.id, a.seconds)
    said(counts, path, a.most)
    return 0

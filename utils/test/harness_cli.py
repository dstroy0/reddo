# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""What the commands of the harness share. It runs a child and streams its output, reads the counts that a suite prints,
and gives a suite its environment. The output of a child goes through that of the harness, and thus the log of the invocation
under build/harness/log holds it."""

import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))

from utils.tools import findroot  # noqa: E402
from utils.tools import toolchain_where  # noqa: E402

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

ROOT = findroot.root()
# the lines a suite's checks print as the harness reads them: "N checks, M failed" and "test exit N"
CHECKS_LINE = re.compile(r"(\d+) checks, (\d+) failed")
EXIT_LINE = re.compile(r"test exit (\d+)")


def output_read(text):
    """(checks, failed, exits) of a suite's output: the checks and failures its check lines count, and every test exit
    it printed."""
    checks = failed = 0
    for m in CHECKS_LINE.finditer(text):
        checks += int(m.group(1))
        failed += int(m.group(2))
    return checks, failed, [int(m.group(1)) for m in EXIT_LINE.finditer(text)]


def checks_summed(label, text, code):
    """The checks of the output `text` counted, printed after `label`. Each failed check prints above the count, with
    the words of its own line. The call gives the failed checks, the files that failed, and every test exit."""
    checks, failed, exits = output_read(text)
    # a file ended as stalled printed no exit of its own
    failing = sum(1 for one in exits if one != 0) + (1 if code == 124 else 0)
    for line in text.splitlines():
        if line.startswith("  FAIL "):
            print("%s: failed: %s" % (label, line[len("  FAIL "):]), flush=True)
    print("%s: %d checks, %d failed, %d of %d files failing" % (label, checks, failed, failing, len(exits)), flush=True)
    return failed, failing, exits


def bash():
    """The bash that runs the scripts. On Windows it is that of Git, as the one of System32 opens WSL. The lookup needs no imp."""
    return toolchain_where.bootstrap_bash()


def processor_seconds(process, job=None):
    """The processor time of a child and its descendants, in seconds. None where the system does not give it. On
    Windows `job` gives the descendants. The child joins that job as it starts (harness_win32.job_joined)."""
    if os.name == "nt":
        import harness_win32 as win

        return win.job_processor_seconds(job) if job else None
    # a system with no /proc, as macOS has none, cannot say
    if not os.path.isdir("/proc"):
        return None
    # every process under the child, running or ended: a process's own stat counts its running children not at all
    parents = {}
    ticks = {}
    for name in os.listdir("/proc"):
        if not name.isdigit():
            continue
        try:
            with open("/proc/%s/stat" % name, encoding="ascii", errors="replace") as stat:
                fields = stat.read().rsplit(")", 1)[1].split()
            parents[int(name)] = int(fields[1])
            ticks[int(name)] = int(fields[11]) + int(fields[12]) + int(fields[13]) + int(fields[14])
        except (OSError, IndexError, ValueError):
            continue
    if process.pid not in ticks:
        return None
    total = 0
    for pid, ticked in ticks.items():
        above = pid
        while (above != process.pid) and (above in parents) and (above != 1):
            above = parents[above]
        total += ticked if above == process.pid else 0
    return total / os.sysconf("SC_CLK_TCK")


def idle_processor_seconds():
    """The time that the processors of the machine had no work, summed over each of them, in seconds. None where the
    system does not give it."""
    if os.name == "nt":
        import harness_win32 as win

        return win.idle_processor_seconds()
    try:
        with open("/proc/stat", encoding="ascii", errors="replace") as stat:
            return int(stat.readline().split()[4]) / os.sysconf("SC_CLK_TCK")
    except (OSError, IndexError, ValueError):
        return None


# A child stalls where it gives no line and uses no processor time for STALL_SECONDS, and the harness then ends it. A
# quiet child that still works gets a heartbeat line each HEARTBEAT_SECONDS. The tests run at a low priority, and on a
# full machine a child that has work waits for its turn. Thus only the time with a processor to spare counts toward a
# stall. SPARE_SHARE is the share of one processor that the machine must have to spare
STALL_SECONDS = 90
HEARTBEAT_SECONDS = 30
SPARE_SHARE = 0.5


def streamed(command, cwd=ROOT, env=None, stall=STALL_SECONDS, seen=None):
    """Runs a command and gives its exit code. Its output goes line by line to the harness's standard output, and each
    line goes to `seen` where that is a list.

    A quiet child gets a heartbeat line each HEARTBEAT_SECONDS. The harness ends a child that uses no processor time
    for `stall` seconds while the machine has a processor to spare. The exit code is then 124.

    A child whose work runs inside a container shows no processor time here. Give such a child no `stall`, and it has
    the heartbeat alone."""
    import queue
    import threading
    import time

    # on Windows the child starts suspended and joins a job before it runs. The job then counts every process under it
    job = None
    flags = 0
    if os.name == "nt":
        import harness_win32 as win

        flags = win.CREATE_SUSPENDED
    process = subprocess.Popen(command, cwd=cwd, env=env, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace", bufsize=1, creationflags=flags)
    if os.name == "nt":
        job = win.job_joined(process._handle)
        if win.threads_resumed(process.pid) == 0:
            process.kill()
            process.wait()
            print("not started: the child's thread could not be let run: %s" % " ".join(command), flush=True)
            return 1
    lines = queue.Queue()

    def reading():
        for line in process.stdout:
            lines.put(line)
        lines.put(None)

    threading.Thread(target=reading, daemon=True).start()
    quiet_since = time.monotonic()
    said_at = quiet_since
    cpu_was = processor_seconds(process, job)
    idle_was = idle_processor_seconds()
    looked_at = quiet_since
    still = 0.0
    while True:
        try:
            line = lines.get(timeout=5)
        except queue.Empty:
            now = time.monotonic()
            cpu = processor_seconds(process, job)
            idle = idle_processor_seconds()
            spare = (idle is None) or (idle_was is None) or (idle - idle_was >= SPARE_SHARE * (now - looked_at))
            still += (now - looked_at) if spare else 0.0
            if cpu is not None and cpu_was is not None and cpu > cpu_was + 0.05:
                still = 0.0
            idle_was = idle
            looked_at = now
            cpu_was = cpu if cpu is not None else cpu_was
            # a system that cannot say the child's processor time, as macOS cannot, gives no ground to call a quiet
            # child stalled: the heartbeat alone
            if (stall is not None) and (cpu is not None) and (still >= stall):
                print("stalled: no output and no processor time for %d s, ended: %s" % (stall, " ".join(command)), flush=True)
                # the child's own children are in its job, and a stalled check is such a child of its script
                if job is not None:
                    win.job_ended(job)
                process.kill()
                process.wait()
                return 124
            if now - said_at >= HEARTBEAT_SECONDS:
                said_at = now
                print("alive: quiet %d s, processor %.1f s" % (now - quiet_since, cpu or 0.0), flush=True)
            continue
        if line is None:
            break
        print(line, end="", flush=True)
        if seen is not None:
            seen.append(line)
        quiet_since = said_at = looked_at = time.monotonic()
        idle_was = idle_processor_seconds()
        still = 0.0
    return process.wait()


def host_target():
    """The clang target triple and the end of the name of a program on this machine, as ui/reddo/build.sh builds."""
    if sys.platform == "win32":
        return "x86_64-pc-windows-msvc", ".exe"
    machine = os.uname().machine
    return machine + ("-apple-darwin" if sys.platform == "darwin" else "-unknown-linux-gnu"), ""


def program_name(root, program_id):
    """The name of the program `program_id` that the tree builds, as bin_names.tsv at the top of the tree gives it."""
    with open(os.path.join(root, "bin_names.tsv"), encoding="utf-8") as names:
        return next(line.split("\t")[1] for line in names if line.startswith(program_id + "\t"))


def suite_env():
    """The environment of a suite. Git signs no commit and no tag of a fixture, and it leaves their line ends as written."""
    return dict(os.environ, GIT_CONFIG_COUNT="3", GIT_CONFIG_KEY_0="commit.gpgsign", GIT_CONFIG_VALUE_0="false",
                GIT_CONFIG_KEY_1="tag.gpgsign", GIT_CONFIG_VALUE_1="false", GIT_CONFIG_KEY_2="core.autocrlf",
                GIT_CONFIG_VALUE_2="false")

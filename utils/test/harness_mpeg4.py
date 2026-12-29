# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""harness.py reddo2d mpeg4: the videos of the check mpeg4 read by the reader of Windows.

The check mpeg4_test.c writes each scene as an AVI and as a MOV, with the planes of the writer beside them. The program
media_frames.c reads both files through Media Foundation. Each file must have all its frames at their times. The planes
must be near those of the writer, and as near at the end as after a key frame. The reader smooths what it shows, and thus
its planes are not the same."""

import os
import shutil
import struct
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
FOLDER = os.path.join(ROOT, "build", "reddo2d_test", "mpeg4")
PLAY = os.path.join(ROOT, "build", "play", "mpeg4")
SOURCE = os.path.join(ROOT, "utils", "test", "src", "system", "media_frames.c")
FRAMES, RATE = 39, 30
# the most mean square of the luma, for a quality of 75 and more and for each other one
APART_GOOD, APART_LOW = 12.0, 90.0
LOW = {"pan_low", "even_low", "noise", "dot", "pan_fast"}


def program_built():
    """The path of the reader, or "" where it does not build."""
    os.makedirs(PLAY, exist_ok=True)
    program = os.path.join(PLAY, "media_frames.exe")
    built = subprocess.run(["clang", "-O2", "-Wall", SOURCE, "-o", program, "-Xlinker", "-entry:wmainCRTStartup",
                            "-Xlinker", "-subsystem:console", "-lmfplat", "-lmfreadwrite", "-lmfuuid", "-lole32",
                            "-lkernel32"], stdin=subprocess.DEVNULL, capture_output=True, text=True)
    if built.returncode != 0:
        print(built.stderr.strip())
    return program if built.returncode == 0 else ""


def sides_of(path):
    """The sides of the frames that the head of an AVI has."""
    with open(path, "rb") as handle:
        head = handle.read(256)
    return struct.unpack("<II", head[64:72])


def luma_apart(mine, his, width, row, height, high):
    """The mean square of the luma of one frame, whose rows are `row` bytes in the frame of the reader."""
    total = 0
    for line in range(height):
        one = mine[line * width:(line + 1) * width]
        other = his[line * row:line * row + width]
        total += sum((a - b) ** 2 for a, b in zip(one, other)) if one != other else 0
    return total / (width * height) if high >= height else 1e9


def file_findings(program, name, end):
    """What is wrong with the file of the scene `name`, and the words about it."""
    path = os.path.join(FOLDER, name + end)
    out = os.path.join(PLAY, name + end + ".nv12")
    said = subprocess.run([program, path, out], stdin=subprocess.DEVNULL, capture_output=True, text=True, timeout=60)
    words = said.stdout.split()
    if said.returncode != 0 or len(words) != 6:
        return ["%s%s: %s" % (name, end, said.stdout.strip())], ""
    width, height, row, high, frames, last = (int(word) for word in words)
    with open(os.path.join(FOLDER, name + ".yuv"), "rb") as handle:
        mine = handle.read()
    with open(out, "rb") as handle:
        his = handle.read()
    findings = []
    if (width, height) != sides_of(os.path.join(FOLDER, name + ".avi")):
        findings.append("%s%s: %d by %d pixels" % (name, end, width, height))
    if frames != FRAMES or abs(last / 1e7 - (FRAMES - 1) / RATE) > 0.002:
        findings.append("%s%s: %d frames, the last one at %.3f s" % (name, end, frames, last / 1e7))
    size, step = width * height * 3 // 2, row * high * 3 // 2
    apart = [luma_apart(mine[at * size:], his[at * step:at * step + step], width, row, height, high)
             for at in range(0, frames, 3 if width * height > 10000 else 1)]
    most = APART_LOW if name in LOW else APART_GOOD
    if max(apart) > most:
        findings.append("%s%s: the luma is %.1f apart" % (name, end, max(apart)))
    return findings, "%d x %d, %d frames, mean square %.2f at most and %.2f at the end" % (
        width, height, frames, max(apart), apart[-1])


def cmd_mpeg4(_):
    """0 where Windows reads each file of the check to what the writer made, else 1."""
    names = sorted(name[:-4] for name in os.listdir(FOLDER) if name.endswith(".yuv")) if os.path.isdir(FOLDER) else []
    if sys.platform != "win32" or not names:
        print("mpeg4: the reader is that of Windows, and the files are those of `harness.py reddo2d check mpeg4`.")
        return 1
    program = program_built()
    findings = [] if program else ["the reader does not build"]
    for name in names if program else []:
        for end in (".avi", ".mov"):
            wrong, words = file_findings(program, name, end)
            findings += wrong
            print("mpeg4: %-10s %s  %s" % (name, end, words))
    shutil.rmtree(PLAY, ignore_errors=True)
    for finding in findings:
        print("mpeg4: " + finding)
    print("mpeg4: %d videos, %d findings" % (2 * len(names), len(findings)))
    return 1 if findings else 0

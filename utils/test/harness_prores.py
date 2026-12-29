# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""harness.py reddo2d prores: the frames of the check prores read by ffmpeg.

The check prores_test.c writes each picture as a QuickTime file of one frame of ProRes 4444. Beside it are the pixels
that a reader makes. This step reads the file with ffmpeg. The alpha must be the same, and a color must be near, as a
reader can round it in its own way."""

import glob
import json
import os
import shutil
import subprocess

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
FOLDER = os.path.join(ROOT, "build", "reddo2d_test", "prores")
# the most steps of a channel between the two readers
APART = 2


def ran(words):
    """The bytes that a program of ffmpeg gives, and what it says."""
    result = subprocess.run(words, stdin=subprocess.DEVNULL, capture_output=True)
    return result.stdout, result.stderr.decode("utf-8", "replace").strip()


def frame_checked(program, probe, path):
    """The findings of one file."""
    findings = []
    out, said = ran([probe, "-v", "warning", "-show_entries", "stream=codec_name,profile,color_space,pix_fmt", "-of", "json",
                     path])
    stream = json.loads(out)["streams"][0]
    findings += [said] if said else []
    if (stream["codec_name"], stream["profile"], stream["color_space"]) != ("prores", "4444", "bt709"):
        findings.append("the stream is %s" % stream)
    with open(path[: -len(".mov")] + ".raw", "rb") as handle:
        shown = handle.read()
    # the alpha at the depth of the reader, as a step down to 8 bits rounds it
    planes, said = ran([program, "-v", "error", "-i", path, "-f", "rawvideo", "-pix_fmt", "yuva444p12le", "-"])
    findings += [said] if said else []
    alpha = planes[len(planes) // 4 * 3:]
    if bytes(alpha[at] // 16 + alpha[at + 1] % 16 * 16 for at in range(0, len(alpha), 2)) != shown[3::4]:
        findings.append("an alpha is another one")
    out, said = ran([program, "-v", "error", "-i", path, "-vf",
                     "scale=in_color_matrix=bt709:in_range=tv:flags=accurate_rnd+full_chroma_int,format=bgra", "-f",
                     "rawvideo", "-"])
    findings += [said] if said else []
    if len(out) != len(shown):
        return findings + ["%d of %d bytes" % (len(out), len(shown))]
    most = max((abs(out[at] - shown[at]) for at in range(len(out)) if at % 4 != 3 and out[at | 3]), default=0)
    if most > APART:
        findings.append("a channel is %d steps apart" % most)
    return findings


def cmd_prores(_):
    """0 where ffmpeg reads each frame to the pixels of the check, else 1."""
    program, probe = shutil.which("ffmpeg"), shutil.which("ffprobe")
    paths = sorted(glob.glob(os.path.join(FOLDER, "*.mov")))
    if not program or not probe or not paths:
        print("prores: no ffmpeg on this machine, or no files. Run `harness.py reddo2d check prores` first.")
        return 1
    count = 0
    for path in paths:
        for finding in frame_checked(program, probe, path):
            print("prores: %s: %s" % (os.path.basename(path), finding))
            count += 1
    print("prores: %d frames, %d findings" % (len(paths), count))
    return 1 if count else 0

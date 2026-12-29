# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""harness.py reddo2d webm: the WebM file of the check webm read by ffmpeg.

The check webm_test.c writes a WebM file with an alpha and a sound. It puts the alpha and the samples that went in
beside it. This step reads the file with ffmpeg. The frames must have their times, and a seek to the second key frame
must find it. The alpha and the sound must be near what went in."""

import json
import math
import os
import shutil
import struct
import subprocess

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
FOLDER = os.path.join(ROOT, "build", "reddo2d_test", "webm")
WIDTH, HEIGHT, FRAMES, RATE = 90, 70, 45, 30
KEYS = 20
# the most mean square of the alpha, and the least distance of the error below the sound in decibels
ALPHA_APART = 12.0
SOUND_BELOW = 20.0


def ran(words):
    """The bytes that a program of ffmpeg gives, and what it says."""
    result = subprocess.run(words, stdin=subprocess.DEVNULL, capture_output=True)
    return result.stdout, result.stderr.decode("utf-8", "replace").strip()


def cmd_webm(_):
    """0 where ffmpeg reads the file to what went in, else 1."""
    program, probe = shutil.which("ffmpeg"), shutil.which("ffprobe")
    path = os.path.join(FOLDER, "square.webm")
    if not program or not probe or not os.path.exists(path):
        print("webm: no ffmpeg on this machine, or no file. Run `harness.py reddo2d check webm` first.")
        return 1
    findings = []
    out, said = ran([probe, "-v", "warning", "-show_entries", "packet=codec_type,pts_time,flags,duration_time", "-of",
                     "json", path])
    packets = json.loads(out)["packets"]
    frames = [packet for packet in packets if packet["codec_type"] == "video"]
    findings += [said] if said else []
    for at, frame in enumerate(frames):
        if abs(float(frame["pts_time"]) - at / RATE) > 0.001 or frame["flags"].startswith("K") != (at % KEYS == 0):
            findings.append("frame %d has the time %s and the flags %s" % (at, frame["pts_time"], frame["flags"]))
    if len(frames) != FRAMES:
        findings.append("%d frames, and %d went in" % (len(frames), FRAMES))
    with open(os.path.join(FOLDER, "square.alpha"), "rb") as handle:
        alpha = handle.read()
    # of the decoders of ffmpeg, only that of libvpx gives the alpha
    out, said = ran([program, "-v", "error", "-c:v", "libvpx", "-i", path, "-vf", "alphaextract,format=gray", "-f",
                     "rawvideo", "-fps_mode", "passthrough", "-"])
    findings += [said] if said else []
    apart = sum((one - other) ** 2 for one, other in zip(out, alpha)) / max(len(alpha), 1)
    if len(out) != len(alpha) or apart > ALPHA_APART:
        findings.append("the alpha has %d of %d bytes and the mean square %.1f" % (len(out), len(alpha), apart))
    with open(os.path.join(FOLDER, "square.pcm"), "rb") as handle:
        given = handle.read()
    out, said = ran([program, "-v", "error", "-i", path, "-vn", "-f", "s16le", "-"])
    findings += [said] if said else []
    count = min(len(out), len(given)) // 2
    was = struct.unpack("<%dh" % count, given[: count * 2])
    now = struct.unpack("<%dh" % count, out[: count * 2])
    error = sum((one - other) ** 2 for one, other in zip(was, now))
    below = 10 * math.log10(sum(one * one for one in was) / max(error, 1))
    if len(out) < len(given) or below < SOUND_BELOW:
        findings.append("the sound has %d of %d bytes and an error %.1f dB below" % (len(out), len(given), below))
    out, said = ran([probe, "-v", "warning", "-read_intervals", "1%+#1", "-select_streams", "v", "-show_entries",
                     "packet=pts_time,flags", "-of", "json", path])
    first = json.loads(out)["packets"][0]
    findings += [said] if said else []
    if abs(float(first["pts_time"]) - KEYS / RATE) > 0.001:
        findings.append("a seek to a second finds the frame at %s" % first["pts_time"])
    for finding in findings:
        print("webm: " + finding)
    print("webm: %d bytes, %d frames, alpha mean square %.2f, sound error %.1f dB below, %d findings" % (
        os.path.getsize(path), len(frames), apart, below, len(findings)))
    return 1 if findings else 0

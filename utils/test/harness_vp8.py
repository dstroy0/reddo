# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""harness.py reddo2d vp8: the videos of the check vp8_video read by ffmpeg.

The check vp8_video_test.c writes each scene as an IVF file, and beside it the planes that the writer has for each
frame. A decoder must make the same planes. This step reads each file with the VP8 decoder of ffmpeg and compares the
bytes."""

import glob
import os
import shutil
import struct
import subprocess
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
FOLDER = os.path.join(ROOT, "build", "reddo2d_test", "vp8_video")


def decoded(program, path):
    """The planes that ffmpeg makes of the IVF file, and what it says."""
    result = subprocess.run([program, "-v", "error", "-c:v", "vp8", "-i", path, "-f", "rawvideo", "-pix_fmt", "yuv420p",
                             "-fps_mode", "passthrough", "-"], stdin=subprocess.DEVNULL, capture_output=True)
    return result.stdout, result.stderr.decode("utf-8", "replace").strip()


def video_checked(program, path):
    """The line of one video, and 1 where a frame is another one."""
    name = os.path.basename(path)[: -len(".ivf")]
    with open(path, "rb") as handle:
        head = handle.read(32)
        size = handle.seek(0, os.SEEK_END)
    with open(path[: -len(".ivf")] + ".yuv", "rb") as handle:
        planes = handle.read()
    width, height = struct.unpack_from("<HH", head, 12)
    frame = width * height + 2 * ((width + 1) // 2) * ((height + 1) // 2)
    read, said = decoded(program, path)
    said = said.splitlines()[0] if said else ""
    if read == planes:
        return "vp8: %-12s %4d x %-4d %3d frames, %7d bytes, same %s" % (
            name, width, height, len(planes) // frame, size, said), 1 if said else 0
    first = next((at for at in range(min(len(read), len(planes))) if read[at] != planes[at]), min(len(read), len(planes)))
    at = first % frame
    place = "luma %d, %d" % (at % width, at // width) if at < width * height else "chroma"
    return "vp8: %-12s OTHER at frame %d, %s, %d of %d bytes %s" % (
        name, first // frame, place, len(read), len(planes), said), 1


def cmd_vp8(_):
    """0 where ffmpeg reads each video to the planes of the check, else 1."""
    program = shutil.which("ffmpeg")
    paths = sorted(glob.glob(os.path.join(FOLDER, "*.ivf")))
    if not program or not paths:
        print("vp8: no ffmpeg on this machine" if not program else
              "vp8: no files. Run `harness.py reddo2d check vp8_video` first.")
        return 1
    with ThreadPoolExecutor(8) as pool:
        lines = list(pool.map(lambda path: video_checked(program, path), paths))
    for line, _ in lines:
        print(line)
    findings = sum(found for _, found in lines)
    print("vp8: %d videos, %d findings" % (len(paths), findings))
    return 1 if findings else 0

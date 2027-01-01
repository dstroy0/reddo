# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Put one more wizard, or one more familiar, into the free place of a group picture.

    group_picture.py wizard <old.gif> <out.gif> <column> <row> <animation.macro>
    group_picture.py familiar <old.gif> <out.gif> <column> <row> <familiar.macro> <shot.macro>

ffmpeg reads the GIFs, and rpx writes the new one.
"""

import os
import subprocess
import sys

from art_files import WORK, gif, studio

BACKGROUND = "3a3e50"
# the frame of the animation that each frame of the group shows: the idle, the cast and two walks
WIZARD_ORDER = list(range(1, 45)) + list(range(33, 45))
WIZARD_TIMES = [110] * 12 + [80] * 44
# the spawn, the idle, the shot and the idle again
FAMILIAR_ORDER = list(range(1, 30)) + list(range(13, 21))
FAMILIAR_TIMES = [80] * 12 + [110] * 8 + [70] * 9 + [110] * 8
# the shot flies in six frames of the group: its first frame, its first place and its step
SHOT_FIRST, SHOT_LEFT, SHOT_TOP, SHOT_STEP = 26, 184, 72, 36


def size_of(path):
    out = subprocess.run(["ffprobe", "-v", "error", "-show_entries", "stream=width,height", "-of", "csv=p=0", path],
                         capture_output=True, text=True, check=True).stdout
    wide, high = out.strip().strip(",").split(",")[:2]
    return int(wide), int(high)


def pictures(path):
    """The size of a GIF, and the pixels of each of its frames."""
    wide, high = size_of(path)
    data = subprocess.run(["ffmpeg", "-v", "error", "-i", path, "-fps_mode", "passthrough", "-f", "rawvideo", "-pix_fmt", "rgb24", "-"],
                          capture_output=True, check=True).stdout
    step = 3 * wide * high
    return wide, high, [data[at:at + step] for at in range(0, len(data), step)]


def put(under, under_wide, over, wide, high, left, top, clear=None):
    """Copy a picture onto another. Pixels of the color `clear` do not go over."""
    for y in range(high):
        row = over[3 * y * wide:3 * (y + 1) * wide]
        at = 3 * ((top + y) * under_wide + left)
        if clear is None:
            under[at:at + 3 * wide] = row
        elif row != clear * wide:
            for x in range(wide):
                if row[3 * x:3 * x + 3] != clear:
                    under[at + 3 * x:at + 3 * x + 3] = row[3 * x:3 * x + 3]


def play(macro, scale):
    os.makedirs(WORK, exist_ok=True)
    out = os.path.join(WORK, "group_" + os.path.splitext(os.path.basename(macro))[0] + ".gif")
    gif(macro, out, scale, BACKGROUND)
    return pictures(out)


def group(kind, old, out, column, row, macros):
    wide, high, frames = pictures(old)
    order, times = (WIZARD_ORDER, WIZARD_TIMES) if kind == "wizard" else (FAMILIAR_ORDER, FAMILIAR_TIMES)
    if len(frames) != len(order):
        sys.exit("%s has %d frames, and the group has %d" % (old, len(frames), len(order)))
    clear = bytes.fromhex(BACKGROUND)
    new_wide, new_high, new = play(macros[0], 1 if kind == "wizard" else 2)
    left, top = (256 * column, 304 * row) if kind == "wizard" else (480 * column, 280 * row + 12)
    shot = play(macros[1], 2) if kind == "familiar" else None
    whole = []
    for at, frame in enumerate(frames):
        canvas = bytearray(frame)
        put(canvas, wide, new[order[at] - 1], new_wide, new_high, left, top)
        if shot and 0 <= at + 1 - SHOT_FIRST < 6:
            step = at + 1 - SHOT_FIRST
            put(canvas, wide, shot[2][step], shot[0], shot[1], left + SHOT_LEFT + SHOT_STEP * step, top - 12 + SHOT_TOP, clear)
        whole.append(bytes(canvas))
    # the frames go into rpx as one picture, one below the other
    sheet = os.path.join(WORK, "group_%s.png" % kind)
    subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", "%dx%d" % (wide, high * len(whole)),
                    "-i", "-", "-frames:v", "1", sheet], input=b"".join(whole), check=True)
    words = ["--run", "import-sprite-sheet", "0", "0", str(wide), str(high)]
    for at, time in enumerate(times):
        words += ["--run", "go-to-frame", str(at + 1), "--run", "frame-duration", str(time)]
    studio(sheet, *words, "--run", "save-copy-as", os.path.abspath(out))


if __name__ == "__main__":
    if len(sys.argv) < 7 or sys.argv[1] not in ("wizard", "familiar") or len(sys.argv) != (7 if sys.argv[1] == "wizard" else 8):
        sys.exit(__doc__)
    group(sys.argv[1], sys.argv[2], sys.argv[3], int(sys.argv[4]), int(sys.argv[5]), sys.argv[6:])

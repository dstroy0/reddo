# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Play a macro in rpx and write its files.

    art_files.py <macro> <out.gif> <scale> <background> [from] [to]
    art_files.py <macro> <out_sheet.png> <columns>
    art_files.py parts <macro> <out> <columns>
"""

import glob
import os
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", "..", ".."))
WORK = os.path.join(ROOT, "build", "art")


def studio(*words):
    """Run rpx. An error of rpx ends the script."""
    found = [path for path in glob.glob(os.path.join(ROOT, "build", "cli", "*", "rpx*"))
             if os.path.splitext(path)[1] in ("", ".exe") and os.path.isfile(path)]
    if not found:
        sys.exit("rpx is not there: run ui/reddo_pixel/build.sh")
    done = subprocess.run([found[0], *words], cwd=ROOT, capture_output=True, text=True)
    if done.returncode:
        sys.exit(done.stdout + done.stderr)


def frames_of(lines):
    return 1 + sum(line in ("new-frame", "new-empty-frame") for line in lines)


def drawn_alone(lines, first, last):
    """The macro with strokes in the frames from `first` to `last` alone. Each layer stays, and thus their order does."""
    out, frame = [], 1
    for line in lines:
        frame += line == "new-empty-frame"
        if first <= frame <= last or not line.startswith(("use-tool", "outline", "foreground-color")):
            out.append(line)
    return out


def gif(macro, out, scale, background, first=1, last=None):
    """The frames from `first` to `last` on one color, as a GIF."""
    with open(macro, encoding="utf-8") as file:
        lines = file.read().splitlines()
    wide, high = next(line.split()[1:3] for line in lines if line.startswith("new-sprite"))
    count = frames_of(lines)
    last = last or count
    if "new-frame" not in lines:
        lines = drawn_alone(lines, first, last)
    lines += ["tool-opacity 255", "ink-simple", "contour", "select-layer 0", "new-layer-below background",
              "foreground-color " + background]
    for frame in range(1, count + 1):
        lines += ["go-to-frame %d" % frame, "use-tool -2 -2 {0} -2 {0} {1} -2 {1}".format(int(wide) + 2, int(high) + 2)]
    lines += ["go-to-frame %d" % count] + ["delete-frame"] * (count - last)
    lines += ["go-to-frame 1"] + ["delete-frame"] * (first - 1)
    os.makedirs(WORK, exist_ok=True)
    played = os.path.join(WORK, os.path.basename(out) + ".macro")
    with open(played, "w", encoding="utf-8", newline="\n") as file:
        file.write("\n".join(lines) + "\n")
    studio("--macro", played, "--run", "save-copy-as", os.path.abspath(out), str(scale))


def sheet(macro, out, columns, first=1, last=None):
    """All the frames in one picture, or those from `first` to `last`, and their data in a JSON file beside it."""
    data = os.path.splitext(os.path.abspath(out))[0] + ".json"
    if last:
        with open(macro, encoding="utf-8") as file:
            lines = drawn_alone(file.read().splitlines(), first, last)
        count = frames_of(lines)
        lines = [line for line in lines if not line.startswith("new-tag")]
        lines += ["go-to-frame %d" % count] + ["delete-frame"] * (count - last) + ["go-to-frame 1"] + ["delete-frame"] * (first - 1)
        os.makedirs(WORK, exist_ok=True)
        macro = os.path.join(WORK, os.path.basename(out) + ".macro")
        with open(macro, "w", encoding="utf-8", newline="\n") as file:
            file.write("\n".join(lines) + "\n")
    studio("--macro", os.path.abspath(macro), "--run", "export-sprite-sheet", os.path.abspath(out), data, str(columns))


def parts(macro, out, columns):
    """The sheets for a game with its own person: what is behind him, the player, the color of his body, and what is in front.

    The layers whose name begins with "player " are only in the whole sheet. They are copies of him, and a game makes them from its own person.
    """
    with open(macro, encoding="utf-8") as file:
        lines = file.read().splitlines()
    os.makedirs(WORK, exist_ok=True)
    colored = 'new-layer "body color"' in lines
    for part in ("behind", "player", *(("color",) if colored else ()), "front"):
        kept, now, name = [], "behind", ""
        for line in lines:
            words = line.split(" ", 1)
            if words[0] in ("new-empty-frame", "frame-duration", "new-sprite"):
                now, name = "behind", ""
            elif words[0] in ("new-layer", "select-layer"):
                name = words[1].strip('"')
                now = "player" if name == "player" else "color" if name == "body color" else "behind" if now == "behind" else "front"
            if words[0] != "toggle-visibility" and (not name or now == part and not name.startswith("player ")):
                kept.append(line)
        played = os.path.join(WORK, "%s_%s.macro" % (os.path.basename(out), part))
        with open(played, "w", encoding="utf-8", newline="\n") as file:
            file.write("\n".join(kept) + "\n")
        studio("--macro", played, "--run", "export-sprite-sheet", os.path.abspath("%s_%s.png" % (out, part)), os.path.splitext(played)[0] + ".json", str(columns))


if __name__ == "__main__":
    if len(sys.argv) == 5 and sys.argv[1] == "parts":
        parts(sys.argv[2], sys.argv[3], int(sys.argv[4]))
    elif len(sys.argv) in (4, 6):
        sheet(sys.argv[1], sys.argv[2], *[int(word) for word in sys.argv[3:]])
    elif len(sys.argv) in (5, 7):
        gif(sys.argv[1], sys.argv[2], int(sys.argv[3]), sys.argv[4], *[int(word) for word in sys.argv[5:]])
    else:
        sys.exit(__doc__)

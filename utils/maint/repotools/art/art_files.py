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
        frame += line in ("new-empty-frame", "new-frame")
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


def seen(lines):
    """The macro of a fighter with one layer for the target, in white or in its color, and with no hidden color.

    Its picture is the same. A large picture with all of the layers has no memory for its sheet.
    """
    frames = [[]]
    for line in lines:
        if line in ("new-empty-frame", "new-frame"):
            frames.append([])
        frames[-1].append(line)
    out = []
    for frame in frames:
        parts, name = [], ""
        for line in frame:
            words = line.split(" ", 1)
            if words[0] in ("new-layer", "select-layer"):
                name = words[1].strip('"')
            parts.append((name, line))
        colored = any(name == "target in color" and line.startswith("use-tool") for name, line in parts)
        gone = ("body color", "target" if colored else "target in color")
        out += [line.replace('"target in color"', '"target"') for name, line in parts if name not in gone]
    return out


# the pixels of all frames that the memory of rpx has room for, with their layers and their sheet
ROOM = 60_000_000


def halves(lines, out, data, columns):
    """The sheet of a picture that is too large for the memory of rpx. Each half has its own frames, and ffmpeg joins their rows."""
    count = frames_of(lines)
    rows = (count + 2 * columns - 1) // (2 * columns)
    made = []
    for number, (first, last) in enumerate(((1, rows * columns), (rows * columns + 1, count))):
        macro, half = (os.path.join(WORK, "%s_half_%d.%s" % (os.path.basename(out), number, end)) for end in ("macro", "png"))
        with open(macro, "w", encoding="utf-8", newline="\n") as file:
            file.write("\n".join(drawn_alone(lines, first, last)) + "\n")
        studio("--macro", macro, "--run", "export-sprite-sheet", half, data, str(columns))
        made.append(half)
    high = rows * int(next(line.split()[2] for line in lines if line.startswith("new-sprite")))
    join = "[0]crop=iw:%d:0:0[a];[1]crop=iw:ih-%d:0:%d[b];[a][b]vstack" % (high, high, high)
    subprocess.run(["ffmpeg", "-nostdin", "-v", "error", "-y", "-i", made[0], "-i", made[1], "-filter_complex", join, "-frames:v", "1", os.path.abspath(out)], check=True)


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
    with open(macro, encoding="utf-8") as file:
        lines = file.read().splitlines()
    if 'new-layer "target"' in lines:
        # the picture of a fighter is large, and what it does not show takes the memory of the sheet
        os.makedirs(WORK, exist_ok=True)
        macro = os.path.join(WORK, os.path.basename(out) + ".macro")
        with open(macro, "w", encoding="utf-8", newline="\n") as file:
            file.write("\n".join(seen(lines)) + "\n")
        wide, high = (int(word) for word in next(line for line in lines if line.startswith("new-sprite")).split()[1:3])
        if wide * high * frames_of(lines) > ROOM:
            halves(seen(lines), out, data, columns)
            return
    studio("--macro", os.path.abspath(macro), "--run", "export-sprite-sheet", os.path.abspath(out), data, str(columns))


def parts(macro, out, columns):
    """The sheets for a game with its own person: what is behind him, the player, the color of his body, and what is in front.

    The layers whose name begins with "player " are only in the whole sheet. They are copies of him, and a game makes them from its own person.
    A picture with a fighter has the fighter, the target, the color of its body, and the magic.
    """
    with open(macro, encoding="utf-8") as file:
        lines = file.read().splitlines()
    os.makedirs(WORK, exist_ok=True)
    colored = 'new-layer "body color"' in lines
    names = [line.split(" ", 1)[1].strip('"') for line in lines if line.startswith("new-layer ")]
    aimed = names.index("shadow of the target") if "target" in names else None

    def group(name, before):
        """The sheet of a layer. `before` is the sheet of the layer before it."""
        if name == "body color":
            return "color"
        if aimed is None:
            return "player" if name == "player" else "behind" if before == "behind" else "front"
        return "target" if name in ("shadow of the target", "target") else "fighter" if names.index(name) < aimed else "magic"

    for part in ("behind", "player", *(("color",) if colored else ()), "front") if aimed is None else ("fighter", "target", "color", "magic"):
        kept, now, name = [], "behind", ""
        for line in lines:
            words = line.split(" ", 1)
            if words[0] in ("new-empty-frame", "new-frame", "frame-duration", "new-sprite"):
                now, name = "behind", ""
            elif words[0] in ("new-layer", "select-layer"):
                name = words[1].strip('"')
                now = group(name, now)
            if words[0] != "toggle-visibility" and (not name or now == part and name != "target in color" and not name.startswith("player ")):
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

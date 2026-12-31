# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The pixel studio driven by macros, and its pictures compared with those of the repository, pixel for pixel.

    reddo2d studio [name...]    each macro of examples/pixel or those named, then the checks
    reddo2d studio window       the window driven by them (harness_pixel_window.py)

A macro comes in over the command line. The studio plays it and writes the frames of its sprite as one row. The harness
reads that file with its own reader and compares each pixel with the pictures of TABLE. Then come these checks:

- one stroke more must make the compare fail, and thus the compare can fail
- a picture goes through a file of each format and comes back the same
- a macro that the studio recorded gives the picture of its commands again"""
import os
import struct
import shutil
import subprocess
import zlib

import harness_cli

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
PIXELS = os.path.join(ROOT, "examples", "reddo2d", "pixels")
WORK = os.path.join(ROOT, "build", "harness", "pixel")
# the settings of the checks, away from those of the person who runs them
HOME = os.path.join(WORK, "home")
# the pictures of the frames that each macro draws
TABLE = {
    "head": ["kuro/head"],
    "outline": ["kuro/head"],
    "faces": ["kuro/blink", "kuro/joy"],
    "shapes": ["kuro/derp"],
    "fist": ["sol/fist_front"],
    "turns": ["kuro/hair"],
    "tiles": ["kuro/troll"],
}
FORMATS = ("rpx", "aseprite", "sprite", "png", "apng", "gif", "webp", "qoi", "tga", "bmp", "ico")
CHANNELS = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}


def lines_of(raw, height, width, stride):
    """The rows of a PNG with the filter of each row undone. A byte of a filter reads the one `width` places before it."""
    rows, above = [], bytes(stride)
    for at in range(height):
        kind = raw[at * (stride + 1)]
        row = bytearray(raw[at * (stride + 1) + 1:(at + 1) * (stride + 1)])
        for place in range(stride):
            left = row[place - width] if place >= width else 0
            corner = above[place - width] if place >= width else 0
            up = above[place]
            near = min((abs(up - corner), 0, left), (abs(left - corner), 1, up), (abs(left + up - 2 * corner), 2, corner))[2]
            row[place] = (row[place] + (0, left, up, (left + up) // 2, near)[kind]) & 255
        rows.append(row)
        above = row
    return rows


def picture(path):
    """The width, the height and the pixels of a PNG of 8 bits, each pixel as four numbers. A clear pixel has no color."""
    with open(path, "rb") as handle:
        data = handle.read()
    at, packed, palette, clear = 8, b"", b"", b""
    while at < len(data):
        size, kind = struct.unpack(">I4s", data[at:at + 8])
        body = data[at + 8:at + 8 + size]
        at += size + 12
        if kind == b"IHDR":
            width, height, depth, color = struct.unpack(">IIBB", body[:10])
        elif kind == b"PLTE":
            palette = body
        elif kind == b"tRNS":
            clear = body
        elif kind == b"IDAT":
            packed += body
    if depth != 8:
        raise ValueError("%s has %d bits for a channel" % (path, depth))
    count = CHANNELS[color]
    pixels = []
    for row in lines_of(zlib.decompress(packed), height, count, width * count):
        for place in range(0, width * count, count):
            one = tuple(row[place:place + count])
            if color == 3:
                alpha = clear[one[0]] if one[0] < len(clear) else 255
                one = tuple(palette[3 * one[0]:3 * one[0] + 3]) + (alpha,)
            elif color in (0, 4):
                one = (one[0],) * 3 + (one[1:] or (255,))
            elif color == 2:
                one += (255,)
            pixels.append(one if one[3] else (0, 0, 0, 0))
    return width, height, pixels


def apart(path, names):
    """What differs between the file `path` and the pictures `names`, side by side in one row, or an empty text."""
    width, height, pixels = picture(path)
    from_x = 0
    for name in names:
        wide, tall, wanted = picture(os.path.join(PIXELS, name + ".png"))
        if from_x + wide > width or tall != height:
            return "%s is %d by %d in a row of %d by %d" % (name, wide, tall, width, height)
        bad = [(x, y) for y in range(tall) for x in range(wide)
               if wanted[y * wide + x] != pixels[y * width + from_x + x]]
        if bad:
            return "%s has %d other pixels, the first at %d, %d" % ((name, len(bad)) + bad[0])
        from_x += wide
    return "" if from_x == width else "the row has more frames than %s" % " ".join(names)


def home_emptied():
    """The settings of the checks taken away, as a saved brush of an earlier run changes what a key does."""
    shutil.rmtree(HOME, ignore_errors=True)


def studio(program, *words):
    """The studio run with `words` at the top of the repository: the refusal, or an empty text."""
    ran = subprocess.run([program, *words], cwd=ROOT, capture_output=True, text=True, encoding="utf-8", timeout=60,
                         env=dict(os.environ, REDDO_HOME=HOME))
    return "" if ran.returncode == 0 else (ran.stderr or "exit %d" % ran.returncode).strip()


def macro_of(name):
    return "examples/pixel/%s.macro" % name


def played(program, name, more=()):
    """The macro `name` played, and what its picture has apart from those of TABLE."""
    out = os.path.join(WORK, name + ".png")
    return (studio(program, "--macro", macro_of(name), *more, "--run", "export-sprite-sheet", out) or
            apart(out, TABLE[name]))


def through_format(program, end):
    """The head written as a file of the format `end` and read again."""
    first, out = os.path.join(WORK, "head." + end), os.path.join(WORK, "head_%s.png" % end)
    return (studio(program, "--macro", macro_of("head"), "--run", "save-copy-as", first) or
            studio(program, first, "--run", "save-copy-as", out) or apart(out, TABLE["head"]))


def ended(program):
    """The head saved by `save-as` under a name with no end, and the file with the end of the studio read again."""
    name, out = os.path.join(WORK, "plain"), os.path.join(WORK, "plain_back.png")
    return (studio(program, "--macro", macro_of("head"), "--run", "save-as", name) or
            studio(program, name + ".rpx", "--run", "save-copy-as", out) or apart(out, TABLE["head"]))


def recorded(program):
    """The macro `head` recorded as the studio plays it, and the recorded macro played after it."""
    with open(os.path.join(ROOT, macro_of("head")), encoding="utf-8") as handle:
        lines = [line.split() for line in handle if line.strip() and not line.startswith(";")]
    keys = {"G": "paint-bucket", "D": "contour"}
    words = ["--run", "macro-record"]
    for line in lines:
        words += ["--run"] + ([keys[line[1]]] if line[0] == "key" else line)
    kept, out = os.path.join(WORK, "recorded.macro"), os.path.join(WORK, "recorded.png")
    return (studio(program, *words, "--run", "macro-record", "--run", "macro-save", kept) or
            studio(program, "--macro", kept, "--run", "export-sprite-sheet", out) or apart(out, TABLE["head"]))


def refused(program, required, *words):
    """The words of the command line that the studio must refuse with the text `required`."""
    said = studio(program, *words)
    return "" if required in said else "the studio did not refuse it: %s" % (said or "no answer")


def layerless(program, command):
    """The command `command` on a sprite with no layer. The studio refuses it."""
    return refused(program, "There is no layer", "--run", "new-sprite", "8", "8", "--run", "delete-layer", "--run",
                   command)


# The keys that flip or turn a tile or a brush, and the commands that do the same with the pixels
FACES = [
    (["Space+X"], ["flip-horizontal"]),
    (["Space+Y"], ["flip-vertical"]),
    (["Space+D"], ["rotate-90-cw", "flip-horizontal"]),
    (["Space+R"], ["rotate-90-cw"]),
    (["Space+R", "Space+R"], ["rotate-180"]),
    (["Space+R", "Space+Y"], ["rotate-90-cw", "flip-vertical"]),
    (["Space+X", "Space+R", "Space+R", "Space+R"], ["flip-horizontal", "rotate-90-ccw"]),
]


def drawn_alike(program, first, second):
    """The macros of the lines `first` and `second` played, and what their pictures have apart."""
    outs = []
    for name, lines in (("first", first), ("second", second)):
        macro, out = os.path.join(WORK, name + ".macro"), os.path.join(WORK, name + ".png")
        with open(macro, "w", encoding="utf-8") as handle:
            handle.write("\n".join(lines) + "\n")
        refused = studio(program, "--macro", macro, "--run", "save-copy-as", out)
        if refused:
            return refused
        outs.append(picture(out))
    return "" if outs[0] == outs[1] else "the pictures differ"


def faced(program, keys, commands, brush):
    """A tile or a brush of 4 by 4 pixels flipped by `keys`, against the same pixels copied and flipped by commands."""
    drawn = ["new-sprite 12 4", "foreground-color 2060c0", "pencil", "use-tool 0 0 3 0", "use-tool 0 1 0 2",
             "use-tool 2 3 2 3"]
    turns = ["key " + key for key in keys]
    if brush:
        put = ["select-box 0 0 4 4", "new-brush", "deselect-all"] + turns + ["use-tool 6 2 6 2"]
    else:
        put = ["convert-to-tilemap 4 4", "key Space+Tab", "tile 1"] + turns + ["use-tool 5 1 5 1"]
    pixels = ["select-box 0 0 4 4", "copy", "deselect-all", "paste 4 0", "select-box 4 0 4 4"] + commands
    return drawn_alike(program, drawn + put, drawn + pixels)


def texted(program):
    """A text at a place against the same text moved there, with whole pixels of one color alone."""
    first = ["new-sprite 64 24", "foreground-color 2060c0", "text-size 16"]
    both, out = first + ["insert-text Hg 5 3"], os.path.join(WORK, "first.png")
    refusal = drawn_alike(program, both, first + ["insert-text Hg 0 0", "move-mask 5 3"])
    colors = set() if refusal else {pixel for pixel in picture(out)[2] if pixel[3] != 0}
    return refusal or ("" if colors == {(0x20, 0x60, 0xc0, 0xff)} else "the text has the colors %s" % sorted(colors))


def sprites_alike(program, first, other):
    """The files of the sprites that two lists of commands give. The palette with its alpha is in them."""
    kept = []
    for at, lines in enumerate((first, other)):
        path = os.path.join(WORK, "colors%d.rpx" % at)
        words = [word for line in ["new-sprite 8 8"] + lines for word in ["--run"] + line.split()]
        said = studio(program, *words, "--run", "save-copy-as", path)
        if said:
            return said
        with open(path, encoding="utf-8") as handle:
            kept.append(handle.read())
    return "" if kept[0] == kept[1] else "the sprites differ"


def properties_kept(program):
    """The sides of a pixel and the transparent color through a file of Aseprite and one of the studio."""
    drawn = ["new-sprite 8 8", "color-mode-indexed", "palette-pico-8", "pencil", "foreground-color 29adff",
             "use-tool 5 1 5 3", "foreground-color ff004d", "use-tool 1 1 3 3", "sprite-properties 2 1 8"]
    paths = [os.path.join(WORK, "wide" + end) for end in (".aseprite", ".rpx")]
    words = [word for line in drawn for word in ["--run"] + line.split()]
    said = studio(program, *words, "--run", "save-copy-as", paths[0]) or studio(
        program, paths[0], "--run", "save-copy-as", paths[1])
    if said:
        return said
    with open(paths[1], encoding="utf-8") as handle:
        first = handle.readline()
    if " transparent 8 " not in first or " pixelWidth 2 pixelHeight 1 " not in first:
        return "the file has " + first.strip()
    out = os.path.join(WORK, "wide.png")
    said = studio(program, paths[1], "--run", "save-copy-as", out)
    # the place 0 of the palette shows between the strokes, and the place 8 does not
    shown = [] if said else [picture(out)[2][at][3] for at in (0, 9, 10, 13)]
    return said or ("" if shown == [0, 0, 255, 255] else "the pixels have the alphas %s" % shown)


def brush_kept(program, mode):
    """A brush of an indexed sprite saved, and drawn by a later run on a sprite of `mode`, against its pixels."""
    drawn = ["new-sprite 8 8", "color-mode-indexed", "pencil", "foreground-color d95763", "use-tool 1 1 3 1",
             "foreground-color 5fcde4", "use-tool 1 2 3 2"]
    words = [word for line in drawn + ["new-brush", "save-brush 3"] for word in ["--run"] + line.split()]
    after = ["new-sprite 8 8"] + ([mode] if mode else [])
    return studio(program, *words) or drawn_alike(
        program, after + ["custom-brush-3", "use-tool 2 2 2 2"], drawn + ["color-mode-rgb"] + ([mode] if mode else []))


def options_kept(program):
    """The size, the angle, the opacity and the colors of a saved brush in a later run. A deleted one is not there."""
    given = ["pencil", "brush-line", "brush-size 5", "brush-angle -30", "tool-opacity 128", "foreground-color 2060c0"]
    begun, stroke = ["new-sprite 16 16"], ["use-tool 4 8 11 8"]
    words = [word for line in given + ["save-brush 10"] for word in ["--run"] + line.split()]
    said = (studio(program, *words) or drawn_alike(program, begun + ["custom-brush-10"] + stroke, begun + given + stroke) or
            studio(program, "--run", "delete-brush", "10"))
    return said or ("" if studio(program, "--run", "delete-brush", "10") else "the deleted brush is still there")


def lines_of_windows(program):
    """A macro with the line ends of Windows, whose keys and commands work as those of a plain one."""
    path = os.path.join(WORK, "windows.macro")
    with open(path, "wb") as handle:
        handle.write(b"new-sprite 8 8\r\npencil\r\nuse-tool 1 1 5 1\r\nkey Ctrl+Z\r\n")
    return studio(program, "--macro", path)


def grid_moved(program):
    """The selected pixels moved by the keys of the grid, against the same move by its numbers."""
    drawn = ["new-sprite 24 24", "foreground-color 2060c0", "pencil", "use-tool 2 2 5 3", "grid-settings 0 0 7 5",
             "rectangular-marquee", "select-box 1 1 6 4"]
    keys = ["key Shift+Right", "key Shift+Right", "key Shift+Left", "key Shift+Down", "key Down", "key Up"]
    return drawn_alike(program, drawn + keys, drawn + ["transform 8 6"])


def studio_checked(names, program):
    """The macros, the formats and the record. Each check gives a line, and the last line has the count of all"""
    chosen = names or sorted(TABLE)
    unknown = [name for name in chosen if name not in TABLE]
    if unknown:
        print("no macro of the table is named %s. It has %s" % (" ".join(unknown), " ".join(sorted(TABLE))), flush=True)
        return 2
    os.makedirs(WORK, exist_ok=True)
    home_emptied()
    for name in os.listdir(WORK):
        if os.path.isfile(os.path.join(WORK, name)):
            os.remove(os.path.join(WORK, name))
    checks = [("the macro %s draws %s" % (name, " and ".join(TABLE[name])), lambda name=name: played(program, name))
              for name in chosen]
    if not names:
        wrong = ("--run", "foreground-color", "00ff00", "--run", "pencil", "--run", "use-tool", "10", "10")
        checks.append(("one stroke more makes the compare fail",
                       lambda: "" if "1 other pixels" in played(program, "head", wrong) else "the compare did not see it"))
        checks += [("the head goes through a file of %s" % end, lambda end=end: through_format(program, end))
                   for end in FORMATS]
        checks.append(("a name with no end gets .rpx, and the file reads", lambda: ended(program)))
        checks += [("%s with no layer is refused" % command, lambda command=command: layerless(program, command))
                   for command in ("duplicate-cel", "duplicate-linked-cel")]
        checks += [("the keys %s flip a %s as its pixels" % (" ".join(keys), "brush" if brush else "tile"),
                    lambda keys=keys, commands=commands, brush=brush: faced(program, keys, commands, brush))
                   for brush in (0, 1) for keys, commands in FACES]
        checks += [("the layer of %s has a name" % what,
                    lambda words=words: studio(program, *words, "--run", "select-layer", "Layer 1"))
                   for what, words in (("a new sprite", ("--run", "new-sprite", "8", "8")),
                                       ("an image", (os.path.join("examples", "reddo2d", "pixels", "kuro", "troll.png"),)))]
        sprite = ("--run", "new-sprite", "8", "8")
        checks.append(("a text has whole pixels of its color", lambda: texted(program)))
        checks += [("a saved brush draws %s" % name, lambda mode=mode: brush_kept(program, mode))
                   for name, mode in (("in colors", ""), ("in grays", "color-mode-grayscale"),
                                      ("with a palette", "color-mode-indexed"))]
        checks.append(("a file keeps the sides of a pixel and the transparent color", lambda: properties_kept(program)))
        checks.append(("a sprite in colors has no transparent color", lambda: "" if studio(
            program, "--run", "new-sprite", "8", "8", "--run", "transparent-color", "0") else "it took one"))
        checks.append(("a saved brush keeps its options", lambda: options_kept(program)))
        checks.append(("a macro with the line ends of Windows plays", lambda: lines_of_windows(program)))
        drawn = ["foreground-color d95763", "pencil", "use-tool 1 1 5 1"]
        checks.append(("a new sprite with a palette takes the colors of it", lambda: drawn_alike(
            program, ["new-sprite 8 8", "color-mode-indexed"] + drawn, ["new-sprite 8 8"] + drawn)))
        tones = ["color-mode-indexed", "palette-pico-8", "palette-color 3 336699", "palette-color 4 808080ff"]
        colors = [[tones + ["select-colors 3 4", "palette-hue 0"], tones + ["palette-color 3 993333"]],
                  [tones + ["select-colors 3", "palette-alpha 0"], tones + ["palette-color 3 33669900"]],
                  [tones + ["palette-value 20 3 3"], tones + ["palette-color 3 112233"]]]
        for at, (short, long) in enumerate(colors):
            checks.append(("a part of the selected colors, %d" % (at + 1), lambda short=short, long=long: sprites_alike(
                program, short, long)))
        frames = ["new-frame", "new-frame", "new-frame"]
        loops = [["set-loop-section 2 3"], ["new-tag Loop 2 3"]], [
            ["select-frames 2 3", "set-loop-section", "tag-properties Loop walk reverse 4"], ["new-tag walk 2 3 reverse 4"]], [
            ["go-to-frame 2", "set-loop-section", "set-loop-section"], []]
        for at, (short, long) in enumerate(loops):
            checks.append(("the loop section, %d" % (at + 1), lambda short=short, long=long: sprites_alike(
                program, frames + short, frames + long)))
        mark, line, more = ["pencil", "use-tool 1 1 6 1"], ["use-tool 1 5 6 5"], ["new-empty-frame"]
        first, second = ["layer-name A"] + mark, ["new-layer", "layer-name B"] + line
        carried = [("cels move past the end", mark + ["move-cels 3"], more * 2 + mark),
                   ("cels move over their own place", mark + ["new-frame"] + line + ["select-cels 1 2", "move-cels 2"],
                    more + mark + ["new-frame"] + line),
                   ("a copy of a cel is its duplicate", mark + ["copy-cels 2"], mark + ["duplicate-cel"]),
                   ("a copy of a frame is a new frame", mark + ["copy-frames 2"], mark + ["new-frame"]),
                   ("a copy of a frame goes before others", mark + ["new-frame"] + line + ["copy-frames 1"],
                    mark + ["new-frame", "new-frame", "go-to-frame 1"] + line + ["go-to-frame 3"] + line),
                   ("the selected layers move up",
                    first + second + ["new-layer", "layer-name C", "select-layers 0 1", "move-layer 3"],
                    ["layer-name C", "new-layer"] + first + second),
                   ("the selected layers move down",
                    ["layer-name C"] + ["new-layer"] + first + second + ["select-layers 1 2", "move-layer 0"],
                    first + second + ["new-layer", "layer-name C"]),
                   ("a new layer takes the place of the selection",
                    first + second + ["select-layers 0", "new-layer", "move-layer 0"],
                    first + second + ["go-to-frame 1", "select-layer 0", "new-layer", "move-layer 0"]),
                   ("a copy of a layer is its duplicate", mark + ["copy-layer 1"], mark + ["duplicate-layer"])]
        for name, short, long in carried:
            checks.append((name, lambda short=short, long=long: sprites_alike(program, short, long)))
        checks.append(("a text of blanks is refused",
                       lambda: refused(program, "The text has no pixels", *sprite, "--run", "insert-text", "  ")))
        checks.append(("a font that is not there is refused",
                       lambda: refused(program, "The font does not read", *sprite, "--run", "text-font", "none.ttf",
                                       "--run", "insert-text", "a")))
        checks.append(("the keys of the grid move the selected pixels", lambda: grid_moved(program)))
        checks.append(("a recorded macro draws the head again", lambda: recorded(program)))
    failed = 0
    for what, check in checks:
        why = check()
        failed += why != ""
        print("%s  %s%s" % ("FAIL" if why else "pass", what, ": " + why if why else ""), flush=True)
    print("%d checks, %d failed" % (len(checks), failed), flush=True)
    return 1 if failed else 0


def ran(names, build, program):
    """The studio built by the script `build`, and its checks. `program` gives the path of the program, or None"""
    code = harness_cli.streamed([harness_cli.bash(), build])
    path = program() if code == 0 else None
    if path and names == ["window"]:
        # the check of the window reads the tables of this file
        import harness_pixel_window
        return harness_pixel_window.window_checked(path)
    return studio_checked(names, path) if path else (code or 1)

# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The window of the pixel studio driven through its door, and its pictures compared pixel for pixel.

    reddo2d studio window       the window opened on the display, and the checks of TABLE after it

The macros of examples/pixel play in the window and must draw the pictures that they draw with no window. Then the
pointer and the keys do what commands of the command line do, and the two pictures must be the same. The window closes at
the end. A machine with no display gives one line and no check."""
import importlib.util
import json
import os
import subprocess
import time

import harness_pixel

ROOT = harness_pixel.ROOT
WORK = os.path.join(ROOT, "build", "harness", "pixel_window")
DOOR = os.path.join(ROOT, "examples", "door", "reddo_door.py")
OPEN_SECONDS = 20
# a menu with a menu in it has two titles before its row
MENU_DEEP = 3
# the command that the settings of the checks give other keys, and those keys
OWN_COMMAND = "flip-horizontal"
OWN_KEYS = "Shift+J"

# What the pointer and the keys do in the window, and the commands that do the same with no window. A click on the tool
# that is on takes the next tool of its group. Thus a key picks a tool that can be on already
STROKES = [
    ("a stroke of the pointer draws the line of use-tool",
     ["tool pencil", "drag 2,3 9,3 9,8"],
     [["pencil"], ["use-tool", "2", "3", "9", "3", "9", "8"]]),
    ("a rectangle by the pointer",
     ["key U", "drag 1,1 12,10"],
     [["rectangle"], ["use-tool", "1", "1", "12", "10"]]),
    ("a fill by the pointer inside an ellipse",
     ["key Shift+U", "drag 2,2 13,13", "tool paint-bucket", "drag 7,7"],
     [["ellipse"], ["use-tool", "2", "2", "13", "13"], ["paint-bucket"], ["use-tool", "7", "7"]]),
    ("the menus flip the sprite",
     ["key B", "drag 1,1 6,3", "item flip-horizontal"],
     [["pencil"], ["use-tool", "1", "1", "6", "3"], ["flip-horizontal"]]),
    ("a key takes a stroke back",
     ["key B", "drag 1,1 6,3", "drag 9,9 12,12", "key Ctrl+Z"],
     [["pencil"], ["use-tool", "1", "1", "6", "3"]]),
    ("the prompt takes the words of a command",
     ["key B", "drag 1,1 6,3", "key C", "text 20 12", "key Enter"],
     [["pencil"], ["use-tool", "1", "1", "6", "3"], ["canvas-size", "20", "12"]]),
    ("the pointer selects and moves the pixels",
     ["key B", "drag 2,2 5,2", "tool rectangular-marquee", "drag 1,1 6,4", "drag 3,2 6,7", "key Enter"],
     [["pencil"], ["use-tool", "2", "2", "5", "2"], ["select-box", "1", "1", "6", "4"], ["transform", "4", "6"]]),
    ("a paste moved by the pointer lands where it goes",
     ["key B", "drag 2,2 5,2", "key Ctrl+A", "key Ctrl+C", "key Ctrl+V", "drag 3,3 4,8", "key Enter"],
     [["pencil"], ["use-tool", "2", "2", "5", "2"], ["use-tool", "3", "7", "6", "7"]]),
    ("a paste given up leaves nothing",
     ["key B", "drag 2,2 5,2", "key Ctrl+A", "key Ctrl+C", "key Ctrl+V", "drag 3,3 4,8", "key Escape"],
     [["pencil"], ["use-tool", "2", "2", "5", "2"]]),
    ("Enter ends the clicks of a polygon",
     ["key Shift+D", "drag 2,2", "drag 12,3", "drag 7,12", "key Enter"],
     [["polygon"], ["use-tool", "2", "2", "12", "3", "7", "12"]]),
    ("the arrows move the selected pixels",
     ["key B", "drag 2,2 5,2", "tool rectangular-marquee", "drag 1,1 6,4", "key Right", "key Right", "key Down",
      "key Enter"],
     [["pencil"], ["use-tool", "2", "2", "5", "2"], ["select-box", "1", "1", "6", "4"], ["transform", "3", "2"]]),
    ("the arrows with no selection go to the frames",
     ["key B", "drag 2,2 5,2", "key Alt+B", "drag 3,5 9,5", "key Left", "drag 1,9 8,9", "key Right",
      "key Alt+C"],
     [["pencil"], ["use-tool", "2", "2", "5", "2"], ["use-tool", "1", "9", "8", "9"]]),
    ("the keys with Alt run their commands and open no menu",
     ["key B", "drag 2,2 5,2", "key Alt+N", "key Alt+D", "key Alt+M", "key Alt+I", "key Alt+C", "key Alt+C",
      "key Alt+C", "drag 1,9 8,9"],
     [["pencil"], ["use-tool", "2", "2", "5", "2"], ["use-tool", "1", "9", "8", "9"]]),
    ("the pointer draws in the advanced mode and after the full preview",
     ["key B", "key Ctrl+F", "drag 2,2 5,2", "key Ctrl+F", "key F8", "key Escape", "drag 1,9 8,9"],
     [["pencil"], ["use-tool", "2", "2", "5", "2"], ["use-tool", "1", "9", "8", "9"]]),
    ("the first Alt+4 saves the brush, and the second one takes it back",
     ["key B", "key =", "key =", "key Alt+4", "key -", "key -", "drag 2,2 5,2", "key Alt+4", "drag 2,9 8,9",
      "key -", "key -"],
     [["pencil"], ["use-tool", "2", "2", "5", "2"], ["brush-size", "3"], ["use-tool", "2", "9", "8", "9"]]),
    ("the pointer finds its pixels where a pixel is wide",
     ["key B", "key Ctrl+P", "key Backspace", "key Backspace", "key Backspace", "text 2 1", "key Enter",
      "drag 2,2 12,2", "drag 3,5 3,13"],
     [["pencil"], ["sprite-properties", "2", "1"], ["use-tool", "2", "2", "12", "2"],
      ["use-tool", "3", "5", "3", "13"]]),
    ("the middle button over the palette gives the transparent color",
     ["run color-mode-indexed", "run palette-pico-8", "key B", "drag 2,2 5,2", "middle 8", "drag 1,9 8,9"],
     [["color-mode-indexed"], ["palette-pico-8"], ["pencil"], ["use-tool", "2", "2", "5", "2"],
      ["transparent-color", "8"], ["use-tool", "1", "9", "8", "9"]]),
    ("the text tool puts a typed text at the press",
     ["key T", "drag 2,3", "text Hi z", "key Enter", "drag 4,10 5,12", "key Enter"],
     [["insert-text", "Hi z", "3", "5"]]),
    ("the palette editor sets a part of the selected colors",
     ["key F4", "colors 5 7", "slide palette-green 1,1", "colors 6", "key B", "drag 1,1 12,1", "colors 7",
      "drag 1,5 12,5", "key F4"],
     [["select-colors", "5", "7"], ["palette-green", "255"], ["foreground-color", "d9ff66"], ["pencil"],
      ["use-tool", "1", "1", "12", "1"], ["foreground-color", "eeff9a"], ["use-tool", "1", "5", "12", "5"]]),
    ("the second F2 names the tag of the loop section",
     ["key B", "drag 3,5 9,5", "key Alt+N", "run select-frames 2", "key F2", "key F2", "text run", "key Enter",
      "run delete-tag run", "key Alt+C"],
     [["pencil"], ["use-tool", "3", "5", "9", "5"]]),
    ("a drag from the border of the selected cels moves them",
     ["key B", "drag 2,2 9,2", "key Shift+N", "drag 2,6 9,6", "key Alt+B", "drag 3,9 9,9", "cels 1,0 1,1",
      "carry 1,1 2,1", "key Home", "key Alt+C", "drag 1,12 5,12"],
     [["pencil"], ["use-tool", "2", "2", "9", "2"], ["use-tool", "2", "6", "9", "6"],
      ["use-tool", "1", "12", "5", "12"]]),
    ("a key makes a layer below",
     ["key B", "drag 2,2 9,2", "key Space+Shift+N", "key X", "drag 5,1 5,6"],
     [["pencil"], ["swap-colors"], ["use-tool", "5", "1", "5", "6"], ["new-layer"], ["swap-colors"],
      ["use-tool", "2", "2", "9", "2"]]),
    ("a key of the settings runs its command, and Preferences stays open over a drag",
     ["key B", "drag 2,2 5,2", "key Ctrl+K", "drag 1,9 8,9", "key Ctrl+K", "key %s" % OWN_KEYS,
      "key Ctrl+Alt+Shift+K", "run preferences"],
     [["pencil"], ["use-tool", "2", "2", "5", "2"], ["use-tool", "1", "9", "8", "9"], [OWN_COMMAND]]),
    ("a key sets the opacity of the layer",
     ["key B", "drag 2,2 9,2", "key Shift+2"],
     [["pencil"], ["use-tool", "2", "2", "9", "2"], ["layer-opacity", "127"]]),
]


def settings_put():
    """The settings of the checks, with the keys of one command. With no state.json, a folder has no settings."""
    os.makedirs(harness_pixel.HOME, exist_ok=True)
    for name, held in (("settings.json", {"keys." + OWN_COMMAND: OWN_KEYS}), ("state.json", {})):
        with open(os.path.join(harness_pixel.HOME, name), "w", encoding="utf-8") as file:
            json.dump(held, file)


def door_module():
    """The client of the door that the examples have, and thus its example is under a check too."""
    spec = importlib.util.spec_from_file_location("reddo_door", DOOR)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


class Window:
    """The window of the studio open on the display, with its door."""

    def __init__(self, program):
        self.process = subprocess.Popen([program, "--window"], cwd=ROOT, stdout=subprocess.DEVNULL,
                                        stderr=subprocess.PIPE, env=dict(os.environ, REDDO_HOME=harness_pixel.HOME))
        module, ends = door_module(), time.monotonic() + OPEN_SECONDS
        found = []
        while not found and self.process.poll() is None and time.monotonic() < ends:
            time.sleep(0.05)
            found = [one for one in module.windows() if one[0] == str(self.process.pid)]
        if not found:
            self.closed()
            raise OSError("the window did not open its door")
        self.door = module.Door(found[0][2], found[0][3])

    def run(self, command, *words):
        """The command done in the window. A refusal raises, with the command in its text."""
        done, text = self.door.run(command, list(words))
        if not done:
            raise OSError("the window refused %s: %s" % (" ".join((command,) + words), text))

    def step(self, step):
        """One step of STROKES. A step is a tool of the strip, a row of a menu, a key or a text, or a drag over pixels. It
        can also be a drag over the colors of the palette or over the timeline, or of a slider to a pixel."""
        kind, _, rest = step.partition(" ")
        if kind == "tool":
            self.run("pixel-pointer", "to", "tool", rest)
            self.run("pixel-pointer", "click")
        elif kind == "middle":
            self.run("pixel-pointer", "to", "color", rest)
            self.run("pixel-pointer", "click", "middle")
        elif kind == "colors":
            places = rest.split()
            self.run("pixel-pointer", "to", "color", places[0])
            self.run("pixel-pointer", "press")
            for place in places[1:]:
                self.run("pixel-pointer", "to", "color", place, "--speed", "0")
            self.run("pixel-pointer", "release")
        elif kind in ("cels", "carry"):
            places = rest.split()
            self.run("pixel-pointer", "to", "cel" if kind == "cels" else "cel-border", places[0])
            self.run("pixel-pointer", "press")
            self.run("pixel-pointer", "to", "cel", places[1], "--speed", "0")
            self.run("pixel-pointer", "release")
        elif kind == "slide":
            name, place = rest.split()
            self.run("pixel-pointer", "to", "tool", name)
            self.run("pixel-pointer", "press")
            self.run("pixel-pointer", "to", "pixel", place, "--speed", "0")
            self.run("pixel-pointer", "release")
        elif kind == "drag":
            places = rest.split()
            self.run("pixel-pointer", "to", "pixel", places[0])
            self.run("pixel-pointer", "press")
            for place in places[1:]:
                self.run("pixel-pointer", "to", "pixel", place, "--speed", "0")
            self.run("pixel-pointer", "release")
        elif kind == "item":
            for _ in range(MENU_DEEP):
                done, _ = self.door.run("pixel-pointer", ["to", "item", rest])
                if done:
                    self.run("pixel-pointer", "click")
        elif kind == "run":
            self.run(*rest.split())
        else:
            self.run("pixel-input", step)

    def closed(self):
        """The window closed by its own command, and ended where it does not close."""
        if self.process.poll() is None:
            try:
                self.door.run("exit", [])
                self.process.wait(timeout=5)
            except (AttributeError, IndexError, OSError, subprocess.TimeoutExpired):
                self.process.kill()
                self.process.wait()
        self.process.stderr.close()


def played(window, name):
    """The macro `name` played in the window, and what its picture has apart from that of the repository."""
    out = os.path.join(WORK, name + ".png")
    window.run("macro-play", harness_pixel.macro_of(name))
    window.run("export-sprite-sheet", out)
    window.run("close")
    return harness_pixel.apart(out, harness_pixel.TABLE[name])


def taught(window, name):
    """The macro `name` step by step as a tutorial, and what its picture has apart from that of the repository. After the
    last step the tutorial is over, and the window refuses a further step."""
    with open(harness_pixel.macro_of(name), encoding="utf-8") as macro:
        lines = [line for line in macro.read().split("\n") if line]
    steps = sum(line[0] == ";" and (at == 0 or lines[at - 1][0] != ";") for at, line in enumerate(lines))
    out = os.path.join(WORK, name + "_taught.png")
    window.run("tutorial", harness_pixel.macro_of(name))
    for _ in range(steps - 1):
        window.run("tutorial-next")
    window.run("export-sprite-sheet", out)
    window.run("tutorial-next")
    try:
        window.run("tutorial-next")
    except OSError:
        window.run("close")
        return harness_pixel.apart(out, harness_pixel.TABLE[name])
    return "a tutorial that is over took a step"


def same(first, other):
    """What differs between the two pictures, or an empty text."""
    one, two = harness_pixel.picture(first), harness_pixel.picture(other)
    if one[:2] != two[:2]:
        return "%d by %d in place of %d by %d" % (one[:2] + two[:2])
    bad = [at for at in range(len(one[2])) if one[2][at] != two[2][at]]
    return "%d other pixels, the first at %d, %d" % (len(bad), bad[0] % one[0], bad[0] // one[0]) if bad else ""


def stroked(window, program, at):
    """The steps `at` of STROKES in the window, and its commands with no window. The two pictures must be the same, and
    the macro that the window recorded meanwhile must draw the picture again."""
    _, steps, commands = STROKES[at]
    shown, plain, again, kept = [os.path.join(WORK, "%s%d%s" % part) for part in
                                 (("window", at, ".png"), ("line", at, ".png"), ("again", at, ".png"), ("kept", at, ".macro"))]
    window.run("new-sprite", "16", "16")
    window.run("foreground-color", "2060c0")
    window.run("macro-record")
    for step in steps:
        window.step(step)
    window.run("macro-record")
    window.run("save-copy-as", shown)
    window.run("macro-save", kept)
    window.run("close")
    begins = ["--run", "new-sprite", "16", "16", "--run", "foreground-color", "2060c0"]
    words = [word for command in commands for word in ["--run"] + command]
    return (harness_pixel.studio(program, *begins, *words, "--run", "save-copy-as", plain) or same(shown, plain) or
            harness_pixel.studio(program, *begins, "--macro", kept, "--run", "save-copy-as", again) or
            same(again, plain))


def window_checked(program):
    """Each check of the window gives a line, and the last line has the count of all"""
    if os.name == "posix" and not (os.environ.get("DISPLAY") or os.environ.get("WAYLAND_DISPLAY")):
        print("no display here, and thus no check of the window", flush=True)
        return 0
    os.makedirs(WORK, exist_ok=True)
    harness_pixel.home_emptied()
    settings_put()
    window = Window(program)
    checks = [("the macro %s draws its pictures in the window" % name, lambda name=name: played(window, name))
              for name in sorted(harness_pixel.TABLE)]
    checks += [("a tutorial draws its picture step by step", lambda: taught(window, "fist"))]
    checks += [(row[0], lambda at=at: stroked(window, program, at)) for at, row in enumerate(STROKES)]
    failed = 0
    try:
        for what, check in checks:
            try:
                why = check()
            except (OSError, ValueError) as error:
                why = str(error)
            failed += why != ""
            print("%s  %s%s" % ("FAIL" if why else "pass", what, ": " + why if why else ""), flush=True)
    finally:
        window.closed()
    ended = window.process.returncode
    print("%s  the window closes with the exit %s" % ("FAIL" if ended else "pass", ended), flush=True)
    failed += ended != 0
    print("%d checks, %d failed" % (len(checks) + 1, failed), flush=True)
    return 1 if failed else 0

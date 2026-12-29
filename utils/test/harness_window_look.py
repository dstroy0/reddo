# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""harness.py window look: a file looked at in reddo in one step, with a picture of it.

    harness.py window look FILE [--animate] [--do ACT]... [--to NAME] [--doc NAME X Y W H]

The command starts reddo alone on FILE, with settings of its own, and gives the window one size on the display. Then it
does each ACT in turn, writes the pictures, and ends the window. An ACT is a word with its values:

- `click X Y`, `right X Y` and `double X Y` press a button.
- `ctrl X Y` and `shift X Y` press the left button with that key down.
- `drag X Y X2 Y2` presses at X, Y and drags to X2, Y2.
- `wheel X Y ROWS` turns the wheel.
- `keys NAME...` presses keys by their names, as Mod+E.
- `chars TEXT` types a text.
- `run COMMAND WORD...` runs a command of the catalog through the door of the window (docs/window/door.md).
- `wait SECONDS` waits.

The option --to writes the whole window to build/harness/NAME.png. The option --doc writes a part of it to docs/images/NAME.png through
Pillow, with 256 colors where that does not show. The part starts at X, Y and has W by H pixels. The pointer of the person stays where it
is."""

import argparse
import os
import shutil
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import harness_window  # noqa: E402

LOOK_HOME = os.path.join(harness_window.ROOT, "build", "look_home")
LOOK_LOG = os.path.join(harness_window.HARNESS_BUILD, "reddo_look.txt")
DOC_IMAGES = os.path.join(harness_window.ROOT, "docs", "images")
# the seconds that the window has for its first frame, and the ones after each act
LOOK_START_S = 4.0
LOOK_ACT_S = 0.6
# the least difference of a pixel that shows, and the share of such pixels that a picture can have
DOC_APART = 10
DOC_SHARE = 0.01
# the modifiers of the acts that hold one
HELD_OF = {"ctrl": ("Control",), "shift": ("Shift",)}


def act_done(process_id, handle, text):
    """The act `text` done in the window. True, or False for a text that is no act."""
    win = harness_window.screen()
    word, _, rest = text.partition(" ")
    if word == "chars":
        win.chars_sent(handle, rest)
        return True
    words = rest.split()
    if word == "run" and words:
        ran, said = harness_window.window_joined(process_id).command("", words[0], words[1:])
        if not ran:
            print(said)
        return ran
    if word == "keys":
        return bool(words) and win.keys_sent(handle, words)
    try:
        numbers = [float(one) for one in words]
    except ValueError:
        return False
    places = [int(one) for one in numbers]
    if word == "wait" and len(numbers) == 1:
        time.sleep(numbers[0])
    elif word in ("click", "right", "double", "ctrl", "shift") and len(places) == 2:
        for _ in range(2 if word == "double" else 1):
            win.pointer_sent(handle, places[0], places[1], True, True, [], "right" if word == "right" else "left",
                             HELD_OF.get(word, ()))
    elif word == "drag" and len(places) == 4:
        win.pointer_sent(handle, places[0], places[1], True, True, [(places[2], places[3])], "left", ())
    elif word == "wheel" and len(places) == 3:
        win.wheel_sent(handle, *places)
    else:
        return False
    return True


def doc_written(shot, name, crop):
    """The part `crop` of the picture at `shot` written to docs/images/NAME.png."""
    from PIL import Image, ImageChops  # noqa: PLC0415

    left, top, width, height = crop
    path = os.path.join(DOC_IMAGES, name + ".png")
    with Image.open(shot) as whole:
        part = whole.convert("RGB").crop((left, top, left + width, top + height))
    few = part.quantize(256, dither=0)
    # a picture whose colors differ too much with 256 of them, as one of a color wheel, keeps them all
    apart = ImageChops.difference(part, few.convert("RGB")).convert("L").histogram()
    (part if sum(apart[DOC_APART:]) > width * height * DOC_SHARE else few).save(path, optimize=True)
    print("doc %d x %d, %d bytes: %s" % (width, height, os.path.getsize(path), path))


def looked(a, process):
    """The acts and the pictures of the window of `process`. The answer is the exit of the command."""
    if not harness_window.window_placed(process.pid, a.display, titled=False):
        return 1
    win = harness_window.screen()
    _, handle, rect = harness_window.window_of(process.pid)
    win.window_sized(handle, rect[0], rect[1], a.width, a.height)
    time.sleep(1.0)
    for text in a.acts or []:
        if not act_done(process.pid, handle, text):
            print("no such act, or the window did not take it: %s" % text)
            return 1
        time.sleep(LOOK_ACT_S)
    time.sleep(a.settle)
    _, handle, rect = harness_window.window_of(process.pid)
    path = harness_window.shot_path(a.to)
    print("shot %d x %d: %s" % (*harness_window.shot_written(handle, rect, 0, 0, path), path))
    for name, *crop in a.docs or []:
        doc_written(path, name, [int(one) for one in crop])
    return 0


def cmd_look(a):
    program = os.path.join(os.path.dirname(harness_window.program()), harness_window.bin_named("reddo") +
                           (".exe" if os.name == "nt" else ""))
    env = dict(os.environ, ORIOR_ROOT=harness_window.ROOT, REDDO_HOME=LOOK_HOME)
    os.makedirs(harness_window.HARNESS_BUILD, exist_ok=True)
    shutil.rmtree(LOOK_HOME, ignore_errors=True)
    os.makedirs(LOOK_HOME)
    words = [program, a.file, "--no-save-prompt"] + (["--animate-mode"] if a.animate else [])
    with open(LOOK_LOG, "wb") as out:
        process = subprocess.Popen(words, cwd=harness_window.ROOT, env=env, stdin=subprocess.DEVNULL, stdout=out,
                                   stderr=subprocess.STDOUT)
    try:
        code = process.wait(LOOK_START_S)
        with open(LOOK_LOG, encoding="utf-8", errors="replace") as kept:
            print("reddo ended with %d:\n%s" % (code, kept.read()))
        return 1
    except subprocess.TimeoutExpired:
        return looked(a, process)
    finally:
        # the window has edits of a look at most, and they do not go into the file
        if process.poll() is None:
            process.kill()
            process.wait()
        record = os.path.join(os.environ.get("APPDATA", ""), "orior", "windows", "%d.window" % process.pid)
        if os.path.exists(record):
            os.remove(record)
        shutil.rmtree(LOOK_HOME, ignore_errors=True)


def register(window):
    """The look command, added to the window group."""
    p = window.add_parser("look", help="a file opened alone in reddo at one size, acts done there, its pictures "
                          "written, and the window ended", description=__doc__,
                          formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("file", help="the file, from the top of the tree, as examples/tutorial/robot.skeleton")
    p.add_argument("--animate", action="store_true", help="a skeleton opened in animate mode")
    p.add_argument("--do", dest="acts", action="append", metavar="ACT", help="an act, as 'click 116 288' or 'keys Mod+E'")
    p.add_argument("--to", default="look", help="the picture of the whole window, build/harness/NAME.png")
    p.add_argument("--doc", dest="docs", nargs=5, action="append", metavar=("NAME", "X", "Y", "W", "H"),
                   help="a part of the window written to docs/images/NAME.png")
    p.add_argument("--width", type=int, default=1600, help="the width of the window")
    p.add_argument("--height", type=int, default=940, help="the height of the window")
    p.add_argument("--settle", type=float, default=0.5, help="the seconds after the last act before the pictures")
    p.add_argument("--display", default="\\\\.\\DISPLAY3", help="the display's device name")
    p.set_defaults(fn=cmd_look)

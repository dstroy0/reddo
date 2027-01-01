# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""harness.py window test: the whole window driven through its door, as the window test of tabvla drives tab.

    harness.py window test [--state NAME]... [--way NAME]... [--only TEXT] [--shots] [--here] [--wayland] [--closes]

The test starts the built reddo on a copy of the examples, with settings of its own. Each state has its own window, and
the windows run at the same time:

- `game` has a game open.
- `setup` has a skeleton open in setup mode, and `animate` has it in animate mode.
- `preferences` has Preferences open over a skeleton.

Each window gets the commands of ui/reddo/commands.json in these ways:

- `door` sends each command bare, with its words filled, and with each choice of its words.
- `mouse` goes with the pointer of the window through the menus to each row, and presses it.
- `keys` presses each chord of the catalog.
- `places` hovers, presses, drags and turns the wheel at places all over the window.
- `input` moves, presses, turns and types through the display server. The other ways go through the door, and the server
  sends the window no event of theirs. It does not run with --here.
- `preferences` presses each row of each tab of Preferences and types in the fields. The state `preferences`
  has this way alone, as Preferences is the same for each file. It does not run with --here.

On Linux each window has an X display in memory. The window cannot reach the sound card, the network, the session bus or
the browser of the person. Thus nothing of the test shows on the desktop. The option --here puts the windows on the
display of the caller, as Windows does. There the cursor of the person goes to the corner of the display first.

The option --wayland gives each window a compositor of Wayland in memory, which is labwc. The state `preferences` presses
nothing there, as its presses are events of X. The desktop of labwc must show the window (`input`). The option --closes
ends each window through its close, and not through a signal. A build with counters needs it, as it writes its counts at
its exit (window_coverage.sh).

The run fails where a window ends or stops its answers. It also fails where no state has a handler for a command, or
where the mouse does not get to a row. It fails too where no press in Preferences writes a setting. The menu of the keys
must have only names that the views read as keys. The report goes to
build/window_test/report.md, with a picture of each fault. With --shots it has a picture after each command."""

import argparse
import json
import os
import queue
import re
import shutil
import signal
import subprocess
import sys
import tempfile
import threading
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import harness_wayland  # noqa: E402
import harness_window  # noqa: E402

ROOT = harness_window.ROOT
CATALOG = os.path.join(ROOT, "ui", "reddo", "commands.json")
# the keys that the views read on their own. The catalog has them in this menu, where a person changes them, and no
# command has their names
KEYS = os.path.join(ROOT, "includes", "reddo", "window", "key.c")
KEYS_MENU = "menu.keys"
OUT = os.path.join(ROOT, "build", "window_test")
WAYS = ("door", "mouse", "keys", "places", "input", "preferences")
# the pixels of the output of labwc in memory
OUTPUT = (1280, 720)
# the chords that go through the display server, by the names of xdotool and of wtype
INPUT_CHORDS = ("Escape", "F2", "Left", "Right", "Up", "Down", "Home", "End", "Tab", "Prior", "Next", "ctrl+a", "ctrl+c",
                "ctrl+v", "ctrl+z", "ctrl+y", "shift+Right", "alt+b", "KP_Add", "KP_5", "BackSpace", "Return", "Escape")
INPUT_TEXT = "Name 7 \u00e9"
# the steps of a drag, and the seconds between two events of the pointer
INPUT_STEPS = 8
INPUT_PAUSE_S = 0.02
# a picture with more values of a byte than this shows a window, and not the bare desktop
SHOWN_BYTES = 32
# the file of each state, from the top of the examples, and the options of its window
STATES = {
    "game": ("reddo2d/demo.game", []),
    "setup": ("reddo2d/raze.skeleton", []),
    "animate": ("reddo2d/raze.skeleton", ["--animate-mode"]),
    "preferences": ("reddo2d/raze.skeleton", []),
}
SCREEN = "1280x800x24"
# the seconds for the first answer of a window, for an answer of a command, and for the display in memory
START_S = 60.0
ANSWER_S = 20.0
DISPLAY_S = 10.0
# the seconds in which a window whose command closes it ends
CLOSE_S = 20.0
END_S = 10.0
# the distance of the places of the sweep, and the band at the top that has the buttons of the caption
PLACE_STEP = 96
PLACE_TOP = 48

# The window of Preferences. Its tabs are in a band at the top, with the button that closes it at the right end. The rows
# of a tab are under the band. A press goes to the box of a row and to the middle of its field. The wheel turns by
# PREFERENCES_TURN notches between two pages of the rows. The sizes are those of a zoom of 100%
PREFERENCES = "Preferences"
PREFERENCES_TAB = 46
PREFERENCES_TAB_START = 60
PREFERENCES_TAB_STEP = 45
PREFERENCES_END = 60
PREFERENCES_ROWS = 80
PREFERENCES_ROW = 30
PREFERENCES_PRESSES = (231, 340)
PREFERENCES_PAGES = 5
PREFERENCES_TURN = 5
PREFERENCES_S = 240.0
# the rows of pixels that show which tab is open, over the place of the pointer, and the seconds of a draw
PREFERENCES_BAND = (24, 34)
PREFERENCES_DRAW_S = 0.15
# two pictures of the band show one tab where fewer bytes than this share of them differ by more than the other number.
# The lattice of the ground moves, and it changes each byte by a little
PREFERENCES_SAME = 0.01
PREFERENCES_APART = 40
# the texts that each field of the settings gets, a tag of a language and a color
PREFERENCES_TYPED = ("en", "#336699")
# the setting that a press and a text do not write: a hotkey, which has a tab of its own
PREFERENCES_OTHER = ("keys",)

# the word that each word to fill gets, by its name. A word that is not here gets VALUE
FILLED = {
    "skeleton": "reddo2d/fx.skeleton", "game": "tutorial/first.game", "file": "sweep.skeleton", "zip": "sweep.zip",
    "json": "none.json", "skel": "none.skel", "psd": "none.psd", "percent": "100", "count": "2", "color": "#336699",
    "tag": "en", "command": "undo", "keys": "Ctrl+Alt+Shift+F12",
}
VALUE = "sweep"
# the commands that the sweep does not send, and why
BLOCKED = {
    "report-issue": "it opens the tracker in a browser",
    "show-release-notes": "it opens a page in a browser",
    "reddo-pointer": "the sweep drives with it",
    "reddo-input": "the sweep drives with it",
}
# the commands that start another window. Save As also closes the window that it came from
OPENS = ("new-project", "open-project", "save-as")
CLOSES = ("save-as",)


def catalog_rows():
    """Each command of the menus once, as its catalog row, with the presses that bring the mouse to it. The presses are
    0 for a row that no menu of the bar has."""
    with open(CATALOG, encoding="utf-8") as kept:
        menus = json.load(kept)["menus"]
    rows, seen = [], set()

    def walked(items, presses, on_bar, key):
        for item in items:
            if isinstance(item, str):
                # a line between two groups of rows
                continue
            command = item.get("command")
            if command and command not in seen:
                seen.add(command)
                rows.append({"command": command, "args": item.get("args", ""), "keys": item.get("keys", ""),
                             "setting": bool(item.get("setting") or item.get("items")),
                             "option": bool(item.get("setting")), "key": key,
                             "presses": presses if on_bar and not item.get("hidden") else 0})
            walked(item.get("items", []), presses + 1, on_bar, key)

    for menu in menus:
        walked(menu["items"], 2, not menu.get("popup"), menu["title"] == KEYS_MENU)
    return rows


def keys_apart(rows):
    """The names in the menu of the keys that no view reads as a key, sorted. The door does not get the names of that menu,
    and thus a command must not be among them."""
    with open(KEYS, encoding="utf-8") as kept:
        named = set(re.findall(r'^\s*\[REDDO_KEY_\w+\] = "([^"]+)"', kept.read(), re.MULTILINE))
    return sorted({row["command"] for row in rows if row["key"]} - named)


def words_of(args):
    """The forms of a command whose help has the words `args`: bare, each word filled, and each choice on its own."""
    parts = re.findall(r"<[^<>]*>|\[[^\[\]]*\]", args)
    choices = [[FILLED.get(one, one if len(part[1:-1].split("|")) > 1 else VALUE) for one in part[1:-1].split("|")]
               for part in parts]
    forms = [[]]
    for at, one in enumerate(choices):
        for choice in one:
            form = [choice if other == at else words[0] for other, words in enumerate(choices)]
            if form not in forms:
                forms.append(form)
    return forms


class Ended(Exception):
    """The window ended, or it did not answer in its time."""


class Window:
    """One window of the test: its display, its process and the pipe to its door."""

    def __init__(self, state, options):
        self.state = state
        self.options = options
        self.out = os.path.join(OUT, state)
        self.tree = os.path.join(self.out, "tree")
        self.home = os.path.join(self.out, "home")
        self.server = None
        self.runtime = None
        self.process = None
        self.pipe = None
        os.makedirs(self.out)
        self.env = dict(os.environ, REDDO_HOME=self.home, TABVLA_HOME=self.home, TABVLA_ROOT=self.tree)
        self.private = os.name != "nt" and not options.here
        if self.private:
            self.display_made()

    def display_made(self):
        """A display in memory, and an environment that reaches nothing of the person's session."""
        if self.options.wayland:
            self.compositor_made()
            return
        read, write = os.pipe()
        self.server = subprocess.Popen(["Xvfb", "-displayfd", str(write), "-screen", "0", SCREEN, "-dpi", "96", "-noreset",
                                        "-nolisten", "tcp"], pass_fds=(write,), stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                                       stderr=subprocess.DEVNULL)
        os.close(write)
        with os.fdopen(read) as named:
            number = named.readline().strip()
        if not number:
            raise SystemExit("window test: Xvfb gives no display")
        # a program of these names does nothing, and thus no browser opens
        stubs = os.path.join(self.out, "bin")
        os.makedirs(stubs)
        for name in ("xdg-open", "open"):
            path = os.path.join(stubs, name)
            with open(path, "w", encoding="utf-8") as stub:
                stub.write("#!/bin/sh\nexit 0\n")
            os.chmod(path, 0o755)
        # the door is a socket in this folder, and the name of a socket has 107 bytes at most. The checkout can be deep
        self.runtime = tempfile.mkdtemp(prefix="reddo-", dir="/tmp")
        for name in ("WAYLAND_DISPLAY", "DBUS_SESSION_BUS_ADDRESS", "XAUTHORITY"):
            self.env.pop(name, None)
        self.env.update(DISPLAY=":" + number, TMPDIR=self.runtime, XDG_RUNTIME_DIR=self.runtime,
                        PATH=stubs + os.pathsep + self.env["PATH"])

    def compositor_made(self):
        """A compositor of Wayland with an output in memory and no device."""
        self.runtime = tempfile.mkdtemp(prefix="reddo-", dir="/tmp")
        for name in ("DISPLAY", "WAYLAND_DISPLAY", "DBUS_SESSION_BUS_ADDRESS", "XAUTHORITY"):
            self.env.pop(name, None)
        self.env.update(TMPDIR=self.runtime, XDG_RUNTIME_DIR=self.runtime, WLR_BACKENDS="headless",
                        WLR_RENDERER="pixman", WLR_LIBINPUT_NO_DEVICES="1")
        # a press beside the window opens no menu of the desktop, whose rows start a terminal and end labwc
        with open(os.path.join(self.runtime, "menu.xml"), "w", encoding="utf-8") as menu:
            menu.write("<openbox_menu><menu id=\"root-menu\" label=\"\"></menu></openbox_menu>\n")
        self.server = subprocess.Popen(["labwc", "-C", self.runtime], env=self.env, stdin=subprocess.DEVNULL,
                                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        until = time.monotonic() + START_S
        while not os.path.exists(os.path.join(self.runtime, "wayland-0")):
            if time.monotonic() > until:
                raise SystemExit("window test: labwc gives no display")
            time.sleep(0.05)
        self.env["WAYLAND_DISPLAY"] = "wayland-0"

    def words(self):
        """The command line of the window. Where the system lets a person hide a folder from one program, the window
        gets no sound card and no network."""
        path, more = STATES[self.state]
        words = [harness_window.program(), os.path.join(self.tree, path), "--no-save-prompt"] + more
        if self.private and sys.platform.startswith("linux"):
            card = os.path.isdir("/dev/snd")
            hidden = ["unshare", "--user", "--map-root-user", "--mount", "--net", "sh", "-c",
                      ("mount -t tmpfs none /dev/snd && " if card else "") + 'exec "$@"', "sh"]
            if subprocess.run(hidden + ["true"], capture_output=True, check=False).returncode == 0:
                return hidden + words
            if card:
                raise SystemExit("window test: the sound card cannot be hidden from the window; --here runs it with sound")
        return words

    def start(self):
        """The window started on a new copy of the examples, and its door joined."""
        self.stop()
        if self.private and self.server is None:
            self.display_made()
        shutil.rmtree(self.tree, ignore_errors=True)
        shutil.rmtree(self.home, ignore_errors=True)
        shutil.copytree(os.path.join(ROOT, "examples"), self.tree)
        os.makedirs(self.home)
        with open(os.path.join(self.out, "window.log"), "ab") as log:
            self.process = subprocess.Popen(self.words(), cwd=self.tree, env=self.env, stdin=subprocess.DEVNULL, stdout=log,
                                            stderr=log, start_new_session=True)
        until = time.monotonic() + START_S
        while time.monotonic() < until and self.process.poll() is None:
            if self.process.pid in self.listed():
                try:
                    self.pipe = harness_window.WindowPipe(self.process.pid, self.home)
                    self.answered("reddo-pointer", ["off"])
                    return
                except (OSError, IndexError):
                    # the window writes its file and then opens its door
                    self.pipe = None
            time.sleep(0.05)
        raise Ended("the window of %s did not start: %s" % (self.state, os.path.join(self.out, "window.log")))

    def listed(self):
        """The process ids of the windows that this home has."""
        folder = os.path.join(self.home, "windows")
        names = os.listdir(folder) if os.path.isdir(folder) else []
        return {int(name[: -len(".window")]) for name in names if re.fullmatch(r"\d+\.window", name)}

    def answered(self, command, words=()):
        """The answer of the window to a command: its mark, `1`, `0` or `3`, and its text."""
        got = queue.Queue()

        def asked():
            try:
                got.put(self.pipe.answer("", command, list(words)))
            except (OSError, ValueError) as error:
                got.put(error)

        threading.Thread(target=asked, daemon=True).start()
        try:
            answer = got.get(timeout=ANSWER_S)
        except queue.Empty:
            raise Ended("no answer in %d s" % ANSWER_S) from None
        if isinstance(answer, Exception):
            raise Ended("the door shut: %s" % self.end_said())
        return answer

    def end_said(self):
        """How the process ended, in words."""
        try:
            code = self.process.wait(timeout=END_S)
        except subprocess.TimeoutExpired:
            return "the process still runs"
        return "signal %s" % signal.Signals(-code).name if code < 0 else "exit %d" % code

    def pointed(self, *words):
        return self.answered("reddo-pointer", [str(word) for word in words])[0] == "1"

    def keyed(self, *names):
        return self.answered("reddo-input", ["key " + name for name in names])[0] == "1"

    def tool(self, *words, text=None):
        """A program run on the display of the window, and what it writes."""
        try:
            return subprocess.run(words, env=self.env, input=text, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                                  encoding="utf-8", timeout=END_S, check=False).stdout
        except subprocess.TimeoutExpired:
            return ""

    def pointer(self):
        """The calls that move, press and turn the pointer of the display server."""
        if self.options.wayland:
            virtual = harness_wayland.Pointer(os.path.join(self.runtime, self.env["WAYLAND_DISPLAY"]))
            return lambda x, y: virtual.moved(x, y, *OUTPUT), virtual.pressed, virtual.turned
        buttons = {"left": "1", "middle": "2", "right": "3"}
        return (lambda x, y: self.tool("xdotool", "mousemove", str(x), str(y)),
                lambda button, down: self.tool("xdotool", "mousedown" if down else "mouseup", buttons[button]),
                lambda notches, across=False: self.tool("xdotool", "click", "--repeat", str(abs(notches)), str(
                    (6 if across else 4) + (1 if notches > 0 else 0))))

    def typed(self, chord):
        """A chord through the keyboard of the display server."""
        *held, key = chord.split("+")
        if self.options.wayland:
            self.tool("wtype", *(word for one in held for word in ("-M", one)), "-k", key,
                      *(word for one in held for word in ("-m", one)))
        else:
            self.tool("xdotool", "key", chord)

    def worded(self, text):
        self.tool(*(("wtype", text) if self.options.wayland else ("xdotool", "type", text)))

    def displayed(self):
        """Whether the desktop of Wayland shows the window, by a picture of the whole output. The picture of the door is the
        raster of reddo, which can be right while the desktop shows nothing."""
        until = time.monotonic() + START_S
        while time.monotonic() < until:
            picture = subprocess.run(["grim", "-t", "ppm", "-"], env=self.env, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                                     timeout=END_S, check=False).stdout
            # the header, then three bytes a pixel. The desktop of the test is one color
            if len(set(picture[32:])) > SHOWN_BYTES:
                return True
            time.sleep(0.1)
        return False

    def pictured(self, name):
        """The window written to the report's folder, by a process that has the display of the window."""
        path = os.path.join(self.out, re.sub(r"[^A-Za-z0-9_-]+", "_", name)[:80] + ".png")
        words = [sys.executable, os.path.join(ROOT, "utils", "test", "harness.py"), "window", "shot", "--id",
                 str(self.process.pid), "--width", "0", "--height", "0", "--to", path]
        subprocess.run(words, env=self.env, stdin=subprocess.DEVNULL, capture_output=True, check=False)
        return os.path.relpath(path, OUT) if os.path.exists(path) else ""

    def stop(self):
        """The process ended, with each window that it started."""
        self.pipe = None
        if self.process is None:
            return
        others = self.listed() - {self.process.pid}
        if os.name == "nt":
            for process_id in others | {self.process.pid}:
                harness_window.screen().ended(process_id)
        else:
            if self.options.closes:
                self.closed(others | {self.process.pid})
            for process_id in others:
                try:
                    os.kill(process_id, signal.SIGKILL)
                except ProcessLookupError:
                    pass
            if self.process.poll() is None:
                os.killpg(self.process.pid, signal.SIGKILL)
        self.process.wait()
        self.process = None

    def closed(self, processes):
        """Each window of the processes asked to close as its close box asks it, and the ends waited for. A program that a
        signal stops writes no counts of its lines."""
        if self.options.wayland:
            # a window ends with the display that it is on
            self.server.terminate()
            self.server.wait()
            self.server = None
            shutil.rmtree(self.runtime, ignore_errors=True)
        else:
            words = [sys.executable, os.path.abspath(__file__), "close", *map(str, sorted(processes))]
            subprocess.run(words, env=self.env, stdin=subprocess.DEVNULL, capture_output=True, check=False)
        try:
            self.process.wait(timeout=CLOSE_S)
        except subprocess.TimeoutExpired:
            print("window test: a window of %s did not close" % self.state, flush=True)

    def close(self):
        self.stop()
        if self.server is not None:
            self.server.terminate()
            self.server.wait()
        if self.runtime is not None:
            shutil.rmtree(self.runtime, ignore_errors=True)


class Sweep:
    """The ways over one state, with what each act gave."""

    def __init__(self, state, options, rows):
        self.window = Window(state, options)
        self.state = state
        self.options = options
        self.rows = [row for row in rows if options.only in row["command"]]
        self.acts = 0
        self.faults = []
        self.refused = []
        # the commands that this state has a handler for, and those that it does not know
        self.known = set()
        self.unknown = set()

    def act(self, name, run):
        """One act of the sweep. A window that ends under it is a fault, and the sweep goes on with a new window."""
        self.acts += 1
        try:
            run()
            if self.options.shots:
                self.window.pictured(name)
        except Ended as error:
            running = self.window.process is not None and self.window.process.poll() is None
            shot = self.window.pictured("fault " + name) if running else ""
            self.faults.append((name, str(error), shot))
            self.window.start()

    def fault(self, name, text):
        self.faults.append((name, text, self.window.pictured("fault " + name)))

    def cleared(self):
        """Each menu, pane and text field that an act left open closed."""
        self.window.keyed("Escape", "Escape", "Escape")

    def sent(self, command, words):
        name = " ".join([command] + words)
        before = self.window.listed()
        mark, text = self.window.answered(command, words)
        (self.unknown if mark == "3" else self.known).add(command)
        if mark == "0":
            self.refused.append((name, text.strip()))
        if mark != "1" or command not in OPENS:
            self.cleared()
            return
        # the command started another window, which must open its door too
        until = time.monotonic() + START_S
        while not self.window.listed() - before and time.monotonic() < until:
            time.sleep(0.05)
        if not self.window.listed() - before:
            self.fault("door " + name, "the other window did not open")
        elif command in CLOSES and self.window.end_said() != "exit 0":
            self.fault("door " + name, "the first window did not close: " + self.window.end_said())
        self.window.start()

    def door(self):
        # a command that starts a window goes last, as the sweep then starts again
        for row in sorted(self.rows, key=lambda one: one["command"] in OPENS):
            # the door takes no setting, as Preferences has them. It takes no key of a view, which the way `keys` presses
            if row["command"] in BLOCKED or row["setting"] or row["key"]:
                continue
            for words in words_of(row["args"]):
                self.act("door " + " ".join([row["command"]] + words),
                         lambda command=row["command"], given=words: self.sent(command, given))

    def moused(self, row):
        name = "mouse " + row["command"]
        for press in range(row["presses"]):
            if not self.window.pointed("to", "item", row["command"], "--speed", "0"):
                self.fault(name, "the pointer got no control at press %d of %d" % (press + 1, row["presses"]))
                break
            self.window.pointed("click")
        self.cleared()

    def mouse(self):
        for row in self.rows:
            # a press of these asks the picker of the system, which the display in memory does not have
            if row["presses"] and row["command"] not in BLOCKED:
                self.act("mouse " + row["command"], lambda one=row: self.moused(one))

    def keys(self):
        for row in self.rows:
            for chord in row["keys"].split() if row["command"] not in BLOCKED else []:
                self.act("keys %s, %s" % (chord, row["command"]), lambda one=chord: self.chorded(one))

    def chorded(self, chord):
        if not self.window.keyed(chord):
            self.fault("keys " + chord, "the window refuses the chord")
        self.cleared()

    def placed(self, x, y):
        self.window.pointed(x, y)
        self.window.pointed("click")
        self.window.pointed("click", "right")
        self.window.keyed("Escape")
        self.window.pointed("wheel", "down", 1)
        self.window.pointed("wheel", "up", 1)
        self.window.pointed("drag", x + (PLACE_STEP // 2), y + (PLACE_STEP // 2))
        self.cleared()

    def places(self):
        if self.options.only:
            return
        width, height = (int(one) for one in SCREEN.split("x")[:2])
        for y in range(PLACE_TOP, height, PLACE_STEP):
            for x in range(PLACE_STEP // 4, width, PLACE_STEP):
                self.act("places %d,%d" % (x, y), lambda left=x, top=y: self.placed(left, top))

    def input(self):
        if not self.window.private or self.options.only:
            return
        if self.options.wayland and not self.window.displayed():
            self.fault("input window", "the desktop does not show the window")
        moved, pressed, turned = self.window.pointer()
        width, height = OUTPUT if self.options.wayland else (int(one) for one in SCREEN.split("x")[:2])
        for y in range(PLACE_STEP // 2, height, PLACE_STEP * 2):
            for x in range(PLACE_STEP // 2, width, PLACE_STEP * 2):
                self.act("input at %d, %d" % (x, y), lambda one=x, other=y: self.served(one, other, moved, pressed, turned))
        for chord in INPUT_CHORDS:
            self.act("input " + chord, lambda one=chord: self.window.typed(one))
        self.act("input text", lambda: self.window.worded(INPUT_TEXT))

    def served(self, x, y, moved, pressed, turned):
        """The pointer of the display server moved to a place, each button pressed there, the wheel turned, and a drag."""
        moved(x, y)
        for button in ("left", "right", "middle"):
            pressed(button, True)
            pressed(button, False)
        time.sleep(INPUT_PAUSE_S)
        self.window.typed("Escape")
        for across in (False, True):
            turned(1, across)
            turned(-1, across)
        pressed("left", True)
        for step in range(1, INPUT_STEPS + 1):
            moved(x + step * PLACE_STEP // INPUT_STEPS, y + step * PLACE_STEP // INPUT_STEPS)
            time.sleep(INPUT_PAUSE_S)
        pressed("left", False)
        self.cleared()

    def preferences(self):
        # the presses go to the display itself, as the door has no pointer in the window of Preferences
        if self.window.private and not self.options.only and not self.options.wayland:
            self.act("preferences", self.preferred)

    def preferred(self):
        self.window.answered("reddo-preferences")
        words = [sys.executable, os.path.abspath(__file__), str(self.window.process.pid)]
        try:
            swept = subprocess.run(words, env=self.window.env, stdin=subprocess.DEVNULL, capture_output=True, text=True,
                                   timeout=PREFERENCES_S, check=False)
        except subprocess.TimeoutExpired:
            raise Ended("Preferences does not take its presses in %d s" % PREFERENCES_S) from None
        self.window.answered("reddo-pointer", ["off"])
        if swept.returncode:
            self.fault("preferences", (swept.stdout + swept.stderr).strip()[-300:])
            return
        self.acts += int(swept.stdout)
        with open(os.path.join(self.window.home, "settings.json"), encoding="utf-8") as kept:
            written = {name.rpartition(".")[2] for name in json.load(kept)}
        for row in self.rows:
            if row["option"] and row["command"] not in PREFERENCES_OTHER and row["command"] not in written:
                self.fault("preferences " + row["command"], "no press wrote the setting")

    def run(self):
        try:
            for way in self.options.ways or WAYS:
                if (way == "preferences") != (self.state == "preferences"):
                    continue
                began, acts = time.monotonic(), self.acts
                # each way begins with the files and the settings as they came
                self.window.start()
                getattr(self, way)()
                print("window test: %s, %s: %d acts in %.0f s" % (self.state, way, self.acts - acts,
                                                                   time.monotonic() - began), flush=True)
        except (Ended, SystemExit) as error:
            self.faults.append(("the start", str(error), ""))
        finally:
            self.window.close()


def report_written(sweeps, nowhere):
    lines = ["# The window test", ""]
    for sweep in sweeps:
        lines += ["## %s" % sweep.state, "", "%d acts, %d faults, %d refusals." %
                  (sweep.acts, len(sweep.faults), len(sweep.refused)), ""]
        lines += ["- FAULT `%s`: %s%s" % (name, text, " ![](%s)" % shot if shot else "") for name, text, shot in sweep.faults]
        lines += ["- refused `%s`: %s" % (name, text or "no reason") for name, text in sweep.refused] + [""]
    lines += ["## Commands with no handler in any state", ""] + ["- `%s`" % command for command in nowhere] + [""]
    lines += ["## Not sent", ""] + ["- `%s`: %s" % one for one in BLOCKED.items()] + [""]
    path = os.path.join(OUT, "report.md")
    with open(path, "w", encoding="utf-8", newline="\n") as out:
        out.write("\n".join(lines))
    return path


def cmd_test(a):
    if not os.path.isfile(harness_window.program()):
        print("window test: %s is not there. Run ui/reddo/build.sh" % harness_window.program())
        return 1
    shutil.rmtree(OUT, ignore_errors=True)
    os.makedirs(OUT)
    rows = catalog_rows()
    apart = keys_apart(rows)
    for name in apart:
        print("  FAULT %s is in %s of the catalog, and no view reads it as a key" % (name, KEYS_MENU))
    if a.here or os.name == "nt":
        areas = harness_window.screen().displays()
        harness_window.cursor_aside(areas[harness_window.display_numbered(1)])
    sweeps = [Sweep(state, a, rows) for state in a.states or STATES]
    threads = [threading.Thread(target=sweep.run) for sweep in sweeps]
    for thread in threads:
        thread.start()
    for thread in threads:
        thread.join()
    known = set().union(*(sweep.known for sweep in sweeps))
    unknown = set().union(*(sweep.unknown for sweep in sweeps))
    # a command of one state alone has no handler in the others, and thus this needs each state
    nowhere = sorted(unknown - known) if len(sweeps) == len(STATES) else []
    faults = [(sweep.state, *fault) for sweep in sweeps for fault in sweep.faults]
    for state, name, text, _ in faults:
        print("  FAULT %s: %s: %s" % (state, name, text))
    for command in nowhere:
        print("  FAULT no state has a handler for %s" % command)
    print("window test: %d acts, %d faults, %d commands with no handler; %s" %
          (sum(sweep.acts for sweep in sweeps), len(faults), len(nowhere), report_written(sweeps, nowhere)))
    return 1 if faults or nowhere or apart else 0


def preferences_swept(process_id):
    """Each tab of Preferences and each row of the tabs pressed, in the window of the process. The number of presses.

    The rows go from the last to the first, and the tabs too. Thus the zoom, which moves each row, is the last one"""
    win = harness_window.screen()
    until = time.monotonic() + START_S
    handle = 0
    while not handle and time.monotonic() < until:
        handle, _ = win.titled_window(process_id, PREFERENCES)
        time.sleep(0.05)
    if not handle:
        raise SystemExit("Preferences did not open")
    width, height = win.client_size(handle)
    middle = height // 2
    presses = 0
    band = b""
    for tab in reversed(range(PREFERENCES_TAB_START, width - PREFERENCES_END, PREFERENCES_TAB_STEP)):
        win.pointer_sent(handle, tab, PREFERENCES_TAB, True, True)
        time.sleep(PREFERENCES_DRAW_S)
        shown = b"".join(win.screen_pixels(0, 0, width, PREFERENCES_BAND[1], handle)[PREFERENCES_BAND[0]:])
        apart = sum(abs(one - other) > PREFERENCES_APART for one, other in zip(shown, band))
        if band and apart < len(shown) * PREFERENCES_SAME:
            # a wide tab has more than one of the places
            continue
        band = shown
        win.wheel_sent(handle, width // 2, middle, PREFERENCES_PAGES * PREFERENCES_TURN)
        for _ in range(PREFERENCES_PAGES):
            for y in reversed(range(PREFERENCES_ROWS, height - PREFERENCES_ROW, PREFERENCES_ROW)):
                for x in PREFERENCES_PRESSES:
                    win.pointer_sent(handle, x, y, True, True)
                    presses += 1
                # the settings are the tab at the left end
                for text in PREFERENCES_TYPED if tab == PREFERENCES_TAB_START else ():
                    win.chars_sent(handle, text)
                    win.keys_sent(handle, ["Enter"])
                    win.pointer_sent(handle, x, y, True, True)
            win.wheel_sent(handle, width // 2, middle, -PREFERENCES_TURN)
        if win.titled_window(process_id, PREFERENCES)[0] != handle:
            raise SystemExit("Preferences closed at the tab at %d" % tab)
    return presses


def register(window):
    """The test command, added to the window group."""
    p = window.add_parser("test", help="each command, menu row, chord and place of the window driven through its door",
                          description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--state", dest="states", action="append", choices=sorted(STATES), help="this state alone")
    p.add_argument("--way", dest="ways", action="append", choices=WAYS, help="this way alone")
    p.add_argument("--only", default="", metavar="TEXT", help="the commands whose name has this text")
    p.add_argument("--shots", action="store_true", help="a picture after each act")
    p.add_argument("--here", action="store_true", help="the windows on the display of the caller")
    p.add_argument("--wayland", action="store_true", help="the windows on a compositor of Wayland in memory")
    p.add_argument("--closes", action="store_true", help="each window closed and not stopped, as a build with counters needs it")
    p.set_defaults(fn=cmd_test)


if __name__ == "__main__":
    if sys.argv[1] == "close":
        for closing in map(int, sys.argv[2:]):
            for one in harness_window.screen().windows_of(closing):
                harness_window.screen()._closed(one)
            harness_window.screen()._x().synced()
    else:
        print(preferences_swept(int(sys.argv[1])))

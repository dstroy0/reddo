# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The window of the music studio driven through its door, once in each layout.

    reddo2d music window [layout]...    the studio built, its window opened on the display, and the checks of this file

Each layout is a file of ui/reddo_music/layouts. Each command, message and icon that it names must be there, and no key
can have two commands. Then the window opens with a small project of its own. Its keys, its menus, its buttons and the
pointer do what the layout says, and the command `state` tells what came of it. The master is silent, and thus no check
makes a sound. A machine with no display checks the files of the layouts alone."""
import json
import os
import re
import shutil
import socket
import struct
import subprocess
import sys
import tempfile
import threading
import time

import harness_cli
import harness_pixel_window

ROOT = harness_pixel_window.ROOT
STUDIO = os.path.join(ROOT, "ui", "reddo_music")
WORK = os.path.join(ROOT, "build", "harness", "music_window")
LAYOUTS = ("cubase", "nuendo", "reaper")
OPEN_SECONDS = 20
LOST_SECONDS = 20
# the numbers of the answer of `state`, in its order
STATE = ("layout", "channel", "rolls", "place", "first", "zoom", "mixer", "transport", "keyboard", "tall", "level", "pan",
         "muted", "soloed", "keyed", "down", "tracks", "struck", "follows", "steps", "bar", "step", "length",
         "swing", "notes", "undo", "redo", "unsaved", "records", "clicks",
         "counts", "lead", "left", "right", "goes_in", "goes_out", "cycles",
         "macro")
SECOND = 48000


def read(path):
    with open(path, "rb") as file:
        return file.read()


def songs_written():
    """The project of the checks: two instruments of one song, a recording, and a group, with a silent master."""
    os.makedirs(WORK, exist_ok=True)

    def put(name, data):
        with open(os.path.join(WORK, name), "wb") as out:
            out.write(data)

    frames = b"".join(struct.pack("<h", ((at * 441) % 20000) - 10000) for at in range(SECOND))
    put("saw.wav", b"RIFF" + struct.pack("<I", 36 + len(frames)) + b"WAVEfmt " +
        struct.pack("<IHHIIHH", 16, 1, 1, SECOND, SECOND * 2, 2, 16) + b"data" + struct.pack("<I", len(frames)) + frames)
    put("saw.sfz", b"<region> sample=saw.wav lokey=0 hikey=127 pitch_keycenter=60\n")
    put("set.txt", b"sounds 1\ntone 1 0 saw.sfz\n")
    # 480 ticks in a quarter note at 120 a minute, and a quarter note of each channel 16 times
    track = b"\x00\xff\x51\x03\x07\xa1\x20"
    for at in range(16):
        for status in (0x90, 0x91):
            track += bytes((0, status, 60 + (at % 12), 100))
        track += b"\x83\x60" + bytes((0x80, 60 + (at % 12), 0)) + bytes((0, 0x81, 60 + (at % 12), 0))
    track += b"\x00\xff\x2f\x00"
    song = track
    put("song.mid", b"MThd" + struct.pack(">IHHH", 6, 0, 1, 480) + b"MTrk" + struct.pack(">I", len(track)) + track)
    # a bar of 3/4 and then bars of 6/8, with a note on each beat
    track = b"\x00\xff\x51\x03\x07\xa1\x20\x00\xff\x58\x04\x03\x02\x18\x08"
    for at in range(15):
        track += b"\x00\xff\x58\x04\x06\x03\x18\x08" if at == 3 else b""
        track += bytes((0, 0x90, 60, 100)) + (b"\x83\x60" if at < 3 else b"\x81\x70") + bytes((0x80, 60, 0))
    track += b"\x00\xff\x2f\x00"
    put("signed.mid", b"MThd" + struct.pack(">IHHH", 6, 0, 1, 480) + b"MTrk" + struct.pack(">I", len(track)) + track)
    put("signed.rson", b"project 1\nsounds 1 set.txt\ninstrument 1 signed.mid 1\nlevel 0 -144\n")
    put("marks.mid", b"MThd" + struct.pack(">IHHH", 6, 0, 1, 480) + b"MTrk" + struct.pack(">I", len(song)) + song)
    # the same quarter notes at 96 ticks, for a file with a time of its own
    track = b"\x00\x90\x40\x64" + b"\x60\x40\x00\x00\x40\x64" * 15 + b"\x60\x40\x00\x00\xff\x2f\x00"
    put("other.mid", b"MThd" + struct.pack(">IHHH", 6, 0, 1, 96) + b"MTrk" + struct.pack(">I", len(track)) + track)
    put("marks.rson", b"project 1\nsounds 1 set.txt\ninstrument 1 marks.mid 1 1\ninstrument 2 other.mid 1\n"
        b"instrument 3 marks.mid 1 2\nlevel 0 -144\n")
    put("project.rson", b"project 1\nsounds 1 set.txt\ninstrument 1 song.mid 1 1\ninstrument 2 song.mid 1 2\n"
        b"audio 3 saw.wav 1\ngroup 4\nout 1 4\nlevel 2 -3\nlevel 0 -144\n")
    return os.path.join(WORK, "project.rson")


def layout_read(name):
    with open(os.path.join(STUDIO, "layouts", name + ".json"), encoding="utf-8") as text:
        return json.load(text)


def commands_listed():
    """Each command of the studio has its row in commands.json with a label, and no row names another command."""
    with open(os.path.join(STUDIO, "commands.json"), encoding="utf-8") as text:
        rows = json.load(text)["menus"][0]["items"]
    with open(os.path.join(STUDIO, "studio_command.c"), encoding="utf-8") as code:
        table = code.read().split("s_commands[] = {")[1].split("};")[0]
    named = re.findall(r'^\s*\{"([^"]+)"', table, re.M)
    with open(os.path.join(STUDIO, "messages", "en.json"), encoding="utf-8") as text:
        said = json.load(text)["messages"]
    if [row["command"] for row in rows] != named:
        return "commands.json and the studio differ in %s" % sorted({row["command"] for row in rows} ^ set(named))
    away = [row["command"] for row in rows if row["label"] not in said]
    return "no label for %s" % away if away else ""


def translated(program):
    """A catalog beside the program gives each text in its language, and the words that a person types too."""
    top = os.path.join(WORK, "translated")
    shutil.rmtree(top, ignore_errors=True)
    for folder in ("messages", "home"):
        os.makedirs(os.path.join(top, folder))
    copy = os.path.join(top, os.path.basename(program))
    shutil.copy2(program, copy)
    texts = {"music.usage": "rson --run <Befehl> ...", "music.command.set-tempo": "Tempo setzen",
             "music.word.on": "an", "music.word.off": "aus", "music.priority.on": "Der Klang hat Vorrang.",
             "music.render.unread": "{text} ist nicht lesbar."}
    with open(os.path.join(top, "messages", "de.json"), "w", encoding="utf-8") as out:
        json.dump({"locale": "de", "messages": texts}, out)
    with open(os.path.join(top, "home", "settings.json"), "w", encoding="utf-8") as out:
        json.dump({"language": "de"}, out)
    # the settings count where the folder has its state too
    with open(os.path.join(top, "home", "state.json"), "w", encoding="utf-8") as out:
        json.dump({}, out)

    def said(*words):
        ran = subprocess.run([copy, *words], capture_output=True, text=True, encoding="utf-8", timeout=20,
                             env=dict(os.environ, REDDO_HOME=os.path.join(top, "home")))
        return ran.stdout + ran.stderr

    usage = said("--help")
    if texts["music.usage"] not in usage or "set-tempo <bar> <tempo>\n    Tempo setzen\n" not in usage:
        return "the usage is %s" % usage[:200]
    if texts["music.priority.on"] not in said("--run", "sound-priority", "an"):
        return "the word for on does not turn the setting on"
    unread = said("--run", "mix", "away.rson", "away.wav")
    return "" if "away.rson ist nicht lesbar." in unread else "the refusal is %s" % unread


def rows_of(rows):
    """Each row of a menu with a command, and those of the menus in it."""
    for row in rows:
        if isinstance(row, dict):
            yield row
            yield from rows_of(row.get("items", []))


def way_of(rows, command):
    """The rows to press from an open menu to the command `command`, or 0 where it is not in `rows`."""
    for row in rows:
        if isinstance(row, dict):
            inner = way_of(row.get("items", []), command)
            if row.get("command") == command or inner:
                return 1 + inner
    return 0


def words_of(*parts):
    with open(os.path.join(ROOT, *parts), encoding="utf-8") as text:
        return text.read()


def layout_whole(name):
    """What the file of the layout `name` has that the studio does not, or an empty text."""
    layout = layout_read(name)
    commands = set(re.findall(r'^    \{"([a-z-]+)", \d', words_of("ui", "reddo_music", "studio_command.c"), re.M))
    icons = set(re.findall(r'^ *\{"([a-z_]+)"', words_of("includes", "reddo", "icon", "reddo_icons.h"), re.M))
    messages = {}
    for catalog in (("deps", "export", "includes", "text", "messages", "catalogs"), ("ui", "reddo_music", "messages")):
        messages.update(json.loads(words_of(*catalog, "en.json"))["messages"])
    bad, keys = [], {}
    for menu in layout["menus"]:
        bad += [] if menu["title"] in messages else ["the message " + menu["title"]]
        for row in rows_of(menu["items"]):
            bad += [] if row["label"] in messages else ["the message " + row["label"]]
            if "command" not in row:
                continue
            bad += [] if row["command"] in commands else ["the command " + row["command"]]
            for key in (row.get("keys"), row.get("also")):
                if key in keys:
                    bad.append("%s for %s and %s" % (key, keys[key], row["command"]))
                if key:
                    keys[key] = row["command"]
    for button in layout["toolbar"] + layout["transport"]:
        if button["command"]:
            bad += [] if button["command"] in commands else ["the command " + button["command"]]
            bad += [] if button["icon"] in icons else ["the icon " + button["icon"]]
    return ", ".join(bad)


class Studio:
    """The window of the studio open on the display, with its door."""

    def __init__(self, program, project, surroundings=None):
        home = os.path.join(WORK, "home")
        os.makedirs(home, exist_ok=True)
        for name in os.listdir(home):
            path = os.path.join(home, name)
            if os.path.isfile(path):
                os.remove(path)
        self.process = subprocess.Popen([program, "--window", project], cwd=ROOT, stdout=subprocess.DEVNULL,
                                        stderr=subprocess.DEVNULL, env=dict(os.environ, REDDO_HOME=home, **(surroundings or {})))
        module, ends, found = harness_pixel_window.door_module(), time.monotonic() + OPEN_SECONDS, []
        while not found and self.process.poll() is None and time.monotonic() < ends:
            time.sleep(0.05)
            found = [one for one in module.windows() if one[0] == str(self.process.pid)]
        if not found:
            self.closed()
            raise OSError("the window did not open its door")
        self.door = module.Door(found[0][2], found[0][3])

    def run(self, command, *words):
        done, text = self.door.run(command, list(words))
        if not done:
            raise OSError("the window refused %s: %s" % (" ".join((command,) + words), text))
        return text

    def state(self):
        return dict(zip(STATE, (int(number) for number in self.run("state").split())))

    def key(self, name):
        self.run("music-input", "key " + name)

    def click(self, *control):
        self.run("music-pointer", "to", *control, "--speed", "0")
        self.run("music-pointer", "click")

    def item(self, name, command):
        """The row of the menus of the layout `name` with the command `command`, pressed after each menu on its way."""
        for _ in range(1 + max(way_of(menu["items"], command) for menu in layout_read(name)["menus"])):
            self.click("item", command)

    def laid(self, name):
        """The layout `name` by its button on the strip."""
        self.click("strip", "layout-" + name)
        self.until("layout", LAYOUTS.index(name))

    def until(self, field, value, seconds=3):
        """The state once its `field` has the value, as the window changes some of them with its next frame."""
        ends = time.monotonic() + seconds
        state = self.state()
        while state[field] != value and time.monotonic() < ends:
            time.sleep(0.02)
            state = self.state()
        if state[field] != value:
            raise OSError("%s is %d in place of %d" % (field, state[field], value))
        return state

    def closed(self):
        if self.process.poll() is None:
            try:
                # a check that failed can leave a change with no file, and the first exit asks for that one
                if not self.door.run("exit", [])[0]:
                    self.door.run("exit", [])
                self.process.wait(timeout=5)
            except (AttributeError, IndexError, OSError, subprocess.TimeoutExpired):
                self.process.kill()
                self.process.wait()


class SoundRelay:
    """A sound server of its own folder, which gives each byte on to the server of the user. `cut` ends it, as a server
    that goes away does."""

    def __init__(self):
        real = os.environ.get("XDG_RUNTIME_DIR") or "/run/user/%d" % os.getuid()
        self.folder = tempfile.mkdtemp(prefix="sound")
        os.mkdir(os.path.join(self.folder, "pulse"))
        for name in os.listdir(real):
            # the window needs the display there too
            if name.startswith("wayland"):
                os.symlink(os.path.join(real, name), os.path.join(self.folder, name))
        self.server = os.path.join(real, "pulse", "native")
        self.ends = [socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)]
        self.ends[0].bind(os.path.join(self.folder, "pulse", "native"))
        self.ends[0].listen()
        threading.Thread(target=self.accepted, daemon=True).start()

    def accepted(self):
        while True:
            try:
                near = self.ends[0].accept()[0]
            except OSError:
                return
            far = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
            far.connect(self.server)
            self.ends += [near, far]
            for one, other in ((near, far), (far, near)):
                threading.Thread(target=self.given, args=(one, other), daemon=True).start()

    @staticmethod
    def given(one, other):
        try:
            while data := one.recv(65536):
                other.sendall(data)
        except OSError:
            pass
        for end in (one, other):
            try:
                end.shutdown(socket.SHUT_RDWR)
            except OSError:
                pass

    def cut(self):
        for end in self.ends:
            try:
                end.shutdown(socket.SHUT_RDWR)
            except OSError:
                pass
            end.close()
        shutil.rmtree(self.folder)


def lost_checked(program, project):
    """The sound server goes away under a key that is down, and the window goes on with that key up."""
    relay, studio, timer = SoundRelay(), None, None
    try:
        studio = Studio(program, project, {"XDG_RUNTIME_DIR": relay.folder})
        # a window that hangs gives no answer, and its end gives one
        timer = threading.Timer(LOST_SECONDS, studio.process.kill)
        timer.start()
        none = studio.state()["keyed"]
        studio.run("show-keyboard")
        # the keyboard takes the focus as it opens, and the studio lets its keys go then
        time.sleep(1)
        studio.run("key-down", "60")
        time.sleep(0.5)
        studio.until("down", 1)
        if len(relay.ends) < 3:
            return "the studio did not ask the server"
        relay.cut()
        relay = None
        while studio.state()["keyed"] != none:
            time.sleep(0.1)
        studio.run("show-keyboard")
        studio.until("down", 0)
        return ""
    except IndexError:
        return "the window hangs"
    finally:
        if timer:
            timer.cancel()
        if studio:
            studio.closed()
        if relay:
            relay.cut()


def keys_checked(studio, name):
    """Each key of the layout does its command. The command itself runs in another pass from the same state, and the two
    states must be the same. A key that changes nothing is none of the layout's. Undo, Redo and Save need a change, and the
    check of the sequencer has their keys. The checks of a record have the keys of Record, Stop and the keys without one."""
    bad = []
    for menu in layout_read(name)["menus"]:
        for row in rows_of(menu["items"]):
            command = row.get("command")
            if command in (None, "open", "close", "exit", "play", "play-stop", "play-pause", "undo", "redo",
                           "save", "record", "retrospective-record", "stop"):
                continue
            for key in (row.get("keys"), row.get("also")):
                if not key:
                    continue
                states = []
                for way in (lambda: studio.key(key), lambda command=command: studio.run(command)):
                    begun(studio, name)
                    first = studio.state()
                    way()
                    states.append(studio.state())
                    bad += ["%s does nothing" % key] if states[-1] == first else []
                away = [part for part in STATE if states[0][part] != states[1][part]]
                bad += ["%s is not %s (%s)" % (key, command, " ".join(away))] if away else []
    return ", ".join(bad)


def begun(studio, name):
    """The studio as each check finds it: the second track, a place inside the song, and each part that shows at first."""
    studio.run("stop")
    state = studio.state()
    for part, command in (("mixer", "show-mixer"), ("transport", "show-transport"), ("follows", "auto-scroll")):
        if not state[part]:
            studio.run(command)
    for part, command in (("keyboard", "show-keyboard"), ("muted", "mute"), ("soloed", "solo"), ("clicks", "metronome"),
                          ("counts", "count-in"), ("goes_in", "punch-in"), ("goes_out", "punch-out"),
                          ("cycles", "cycle")):
        if state[part]:
            studio.run(command)
    studio.run("select-track", "2")
    state = studio.state()
    for part, command in (("muted", "mute"), ("soloed", "solo")):
        if state[part]:
            studio.run(command)
    studio.run("level", "-3")
    studio.run("locate", "4")
    for command in ("set-left-locator", "set-right-locator"):
        studio.run(command, "1")
    tall = layout_read(name)["tall"]
    while studio.state()["tall"] != tall:
        studio.run("zoom-in-tracks" if studio.state()["tall"] < tall else "zoom-out-tracks")
    # the zoom of these checks is not that of the whole song
    studio.run("zoom-full")
    studio.run("music-pointer", "to", "track", "2", "--speed", "0")
    studio.run("zoom-in")


def played(studio, name):
    """Space starts and stops the song, and the line of the song goes on between."""
    begun(studio, name)
    studio.key("Space")
    first = studio.until("rolls", 1)["place"]
    time.sleep(0.4)
    went = studio.state()["place"] - first
    studio.key("Space")
    studio.until("rolls", 0)
    return "" if SECOND // 5 < went < SECOND * 2 else "the song went on by %d frames in 0.4 s" % went


def mixed(studio, name):
    """A strip of the mixer by the pointer: the mute, the solo, the fader and the pan, and a click back to 0 dB."""
    begun(studio, name)
    studio.click("mute", "2")
    studio.click("solo", "2")
    state = studio.state()
    if (state["muted"], state["soloed"]) != (1, 1):
        return "the switches are %d and %d" % (state["muted"], state["soloed"])
    studio.run("music-pointer", "to", "fader", "2")
    studio.run("music-pointer", "press")
    studio.run("music-pointer", "to", "pan", "2", "--speed", "0")
    studio.run("music-pointer", "release")
    most = layout_read(name)["most"]
    if studio.state()["level"] not in (most, most - 1, most + 1):
        return "the top of the fader is %d" % studio.state()["level"]
    studio.run("music-pointer", "to", "fader", "2")
    studio.run("music-pointer", "click")
    studio.run("music-pointer", "click")
    return "" if studio.state()["level"] == 0 else "a second click leaves %d" % studio.state()["level"]


def pianoed(studio, name):
    """The keyboard over the studio: its keys by the pointer, and by the keys of the computer that the layout names."""
    begun(studio, name)
    studio.click("strip", "show-keyboard")
    state = studio.until("keyed", 2)
    studio.run("music-pointer", "to", "key", "60")
    studio.run("music-pointer", "press")
    if studio.state()["down"] != 1:
        return "a press holds %d keys" % studio.state()["down"]
    studio.run("music-pointer", "release")
    after = studio.state()
    if (after["down"], after["struck"]) != (0, state["struck"] + 1):
        return "a press struck %d keys" % (after["struck"] - state["struck"])
    plays = layout_read(name)["plays"]
    if harness_cli.host_target()[0].endswith("linux-gnu"):
        import harness_x11
        handle = harness_x11.windows_of(studio.process.pid)
        for key in plays:
            harness_x11.keys_sent(handle[0], [key])
        ends = time.monotonic() + 3
        while studio.state()["struck"] < after["struck"] + len(plays) and time.monotonic() < ends:
            time.sleep(0.02)
        last = studio.state()
        if (last["struck"] - after["struck"], last["down"]) != (len(plays), 0):
            return "%d keys struck %d, and %d stay" % (len(plays), last["struck"] - after["struck"], last["down"])
        # no command had one of those keys
        if any(last[part] != after[part] for part in ("zoom", "tall", "muted", "soloed", "channel", "follows")):
            return "a key that plays did a command too"
    studio.click("tool", "octave-up")
    studio.click("tool", "octave-down")
    studio.click("tool", "show-keyboard")
    return "" if studio.state()["keyboard"] == 0 else "the keyboard does not close"


def notes_of(path):
    """Each note of the MIDI file of these checks, as its channel, key, velocity, tick and length."""
    data = read(path)
    at, tick, status, open_notes, notes = 22, 0, 0, {}, []
    while at < len(data):
        part, more = 0, True
        while more:
            part, more, at = part * 128 + (data[at] & 127), data[at] > 127, at + 1
        tick += part
        if data[at] == 0xff:
            at += 3 + data[at + 2]
            continue
        if data[at] > 127:
            status, at = data[at], at + 1
        key, velocity, at = data[at], data[at + 1], at + 2
        where = (status & 15, key)
        if where in open_notes:
            first = open_notes.pop(where)
            notes.append(where + (first[1], first[0], tick - first[0]))
        if status >> 4 == 9 and velocity:
            open_notes[where] = (tick, velocity)
    return sorted(notes)


def stepped(studio, name):
    """The step sequencer by the pointer: a note put, painted, leveled and taken out, then Undo, Redo and Save."""
    begun(studio, name)
    path = os.path.join(WORK, "song.mid")
    bytes_first = read(path)
    first = notes_of(path)
    studio.click("strip", "show-sequencer")
    state = studio.until("steps", 1)
    if state["mixer"] or state["notes"] != 16:
        return "the mixer is %d, and the track has %d notes" % (state["mixer"], state["notes"])

    def place(step, key=66):
        return "step", str(key * 100000 + step)

    struck = studio.state()["struck"]
    studio.click("row", "66")
    if (studio.state()["struck"], studio.state()["down"]) != (struck + 1, 0):
        return "the name of a key strikes %d keys" % (studio.state()["struck"] - struck)
    studio.click(*place(1))
    if studio.state()["notes"] != 17:
        return "a press on an empty step gives %d notes" % studio.state()["notes"]
    studio.click(*place(1))
    if studio.state()["notes"] != 16:
        return "a press on a note leaves %d notes" % studio.state()["notes"]
    studio.run("music-pointer", "to", *place(2), "--speed", "0")
    studio.run("music-pointer", "press")
    for step in (3, 4, 5):
        studio.run("music-pointer", "to", *place(step), "--speed", "0")
    studio.run("music-pointer", "release")
    state = studio.state()
    if (state["notes"], state["undo"]) != (20, 3):
        return "a drag over 4 steps gives %d notes and %d changes" % (state["notes"], state["undo"])
    studio.item(name, "undo")
    if (studio.state()["notes"], studio.state()["redo"]) != (16, 1):
        return "Undo leaves %d notes" % studio.state()["notes"]
    studio.item(name, "redo")
    studio.run("step-swing", "60")
    studio.run("step-length", "50")
    studio.run("step", "70", "7", "33")
    studio.run("step", "66", "3", "44")
    studio.item(name, "save")
    if studio.state()["unsaved"]:
        return "a change stays with no file after the save"
    # a step has 120 ticks. The swing of 60 percent puts the odd ones 24 later
    put = [(1, 66, velocity, tick, 108) for velocity, tick in ((100, 240), (44, 360), (100, 480), (100, 600))]
    found = notes_of(path)
    wanted = sorted(first + put + [(1, 70, 33, 864, 60)])
    if found != wanted:
        return "the file has %s in place of %s" % (sorted(set(found) - set(wanted)), sorted(set(wanted) - set(found)))
    studio.key("Ctrl+Z")
    if studio.state()["redo"] != 1:
        return "the key of Undo takes no change back"
    studio.key("Ctrl+Shift+Z")
    if (studio.state()["undo"], studio.state()["redo"]) != (5, 0):
        return "the key of Redo leaves %d changes" % studio.state()["undo"]
    if harness_cli.host_target()[0].endswith("linux-gnu"):
        import harness_x11
        # the close box of the desktop stops too, and each change after it makes the next close ask again
        harness_x11._closed(harness_x11.windows_of(studio.process.pid)[0])
        time.sleep(0.3)
        if studio.process.poll() is not None:
            return "the close box loses the changes with no question"
    for _ in range(studio.state()["undo"]):
        studio.key("Ctrl+Z")
    done, _ = studio.door.run("close", [])
    if done or studio.state()["tracks"] == 0:
        return "a close loses the changes with no question"
    studio.key("Ctrl+S")
    studio.until("unsaved", 0)
    if read(path) != bytes_first:
        return "Undo and Save do not give the first file"
    studio.run("step-swing", "0")
    studio.run("step-length", "90")
    studio.click("tool", "next-bar")
    if studio.state()["bar"] != 1:
        return "the button of the next bar gives the bar %d" % studio.state()["bar"]
    studio.run("previous-bar")
    studio.click("strip", "show-mixer")
    state = studio.state()
    return "" if (state["steps"], state["mixer"]) == (0, 1) else "the mixer does not take its place back"


def recorded(studio, name):
    """Two keys go into the song while it plays, and it goes on after the record. The next record ends with the song."""
    begun(studio, name)
    layout = layout_read(name)
    keys = {row["command"]: row.get("keys") for menu in layout["menus"] for row in rows_of(menu["items"]) if "command" in row}
    studio.run("locate", "0.5")
    first = studio.state()
    if harness_cli.host_target()[0].endswith("linux-gnu"):
        import harness_x11
        window = harness_x11.windows_of(studio.process.pid)[0]
        # the keys of the number pad have the keysyms of no Num Lock first
        pads = {"Numpad0": 0xff9e, "NumpadMultiply": 0xffaa}

        def key(command):
            named = keys[command]
            if named in pads:
                table = harness_x11._keyboard()[1]
                harness_x11._pressed(window, [], harness_x11._keycode(table, pads[named])[0], 0)
            else:
                harness_x11.keys_sent(window, [named])
    else:
        def key(command):
            studio.key(keys[command])
    key("record")
    state = studio.until("records", 1)
    if (state["rolls"], state["keyed"]) != (1, 2):
        return "a record leaves the song at %d and the keys at %d" % (state["rolls"], state["keyed"])
    # a key before the output starts goes to the place of the record
    for _ in range(100):
        if studio.state()["place"] > first["place"]:
            break
        time.sleep(0.02)
    for note in ("72", "74"):
        studio.run("key-down", note)
        time.sleep(0.1)
        studio.run("key-up", note)
    time.sleep(0.1)
    key("record")
    state = studio.until("records", 0)
    if (state["rolls"], state["notes"], state["undo"]) != (1, first["notes"] + 2, first["undo"] + 1):
        return "a record of 2 notes gives %d of them and %d changes" % (state["notes"] - first["notes"], state["undo"])
    studio.click("tool", "record")
    studio.until("records", 1)
    studio.run("key-down", "76")
    time.sleep(0.1)
    if keys.get("stop"):
        key("stop")
    else:
        studio.click("tool", "stop")
    state = studio.until("records", 0)
    # the track lets its keys go with the stop
    if (state["rolls"], state["down"], state["notes"]) != (0, 0, first["notes"] + 3):
        return "a stop with a key down gives %d notes, and %d keys stay" % (state["notes"] - first["notes"], state["down"])
    studio.run("save")
    notes = [note for note in notes_of(os.path.join(WORK, "song.mid")) if note[1] > 71]
    # the two notes start after the place of the record, at 480 ticks for half of a second
    times = sorted(note[3] for note in notes)
    if [note[:2] for note in notes] != [(1, 72), (1, 74), (1, 76)] or times[0] < 480 or times[1] - times[0] < 80:
        return "the file has the notes %s" % notes
    if any(not 60 <= note[4] <= 300 for note in notes):
        return "a key of 0.1 s has %s ticks" % [note[4] for note in notes]
    while studio.state()["undo"] > first["undo"]:
        studio.run("undo")
    studio.run("save")
    return "" if studio.state()["notes"] == first["notes"] else "Undo leaves the notes of the record"


def remembered(studio, name):
    """Two keys with no record go into the song after they sound. Undo takes them back, and Redo gives them again."""
    begun(studio, name)
    studio.run("show-keyboard")
    studio.until("keyboard", 1)
    first = studio.state()
    for note in ("79", "81"):
        studio.run("key-down", note)
        time.sleep(0.1)
        studio.run("key-up", note)
    time.sleep(0.1)
    own = [row.get("keys") for menu in layout_read(name)["menus"] for row in rows_of(menu["items"])
           if row.get("command") == "retrospective-record"][0]
    if own:
        studio.key(own)
    else:
        studio.run("retrospective-record")
    state = studio.state()
    if (state["rolls"], state["notes"], state["undo"]) != (0, first["notes"] + 2, first["undo"] + 1):
        return "2 keys with no record give %d notes and %d changes" % (state["notes"] - first["notes"], state["undo"])
    seen = []
    for command in ("undo", "redo", "undo", "redo", "undo"):
        studio.run(command)
        seen.append(studio.state()["notes"] - first["notes"])
    studio.run("show-keyboard")
    studio.until("keyboard", 0)
    return "" if seen == [0, 2, 0, 2, 0] else "Undo and Redo give %s notes" % seen


def punched(studio, name):
    """A record goes in and out at the locators while the song plays on. Of three keys, the one between them goes in."""
    begun(studio, name)
    first = studio.state()
    studio.run("locate", "2")
    studio.run("set-left-locator")
    studio.run("set-right-locator", "2", "3")
    studio.run("auto-punch")
    state = studio.state()
    if [state[field] for field in ("left", "right", "goes_in", "goes_out")] != [2 * SECOND, 3 * SECOND, 1, 1]:
        return "the locators are %d and %d" % (state["left"], state["right"])
    studio.run("locate", "1.5")
    studio.run("record")
    for note, place in (("84", 1.6), ("86", 2.3), ("88", 3.2)):
        while studio.state()["place"] < place * SECOND:
            time.sleep(0.01)
        studio.run("key-down", note)
        time.sleep(0.05)
        studio.run("key-up", note)
    state = studio.state()
    studio.run("stop")
    studio.run("auto-punch")
    if (state["rolls"], state["records"], state["notes"]) != (1, 0, first["notes"] + 1):
        return "3 keys and a punch give %d notes, and the record is %d" % (state["notes"] - first["notes"], state["records"])
    studio.run("undo")
    return "" if studio.state()["notes"] == first["notes"] else "Undo leaves the notes of the punch"


def cycled(studio, name):
    """The song goes around between the locators, and a record has the keys of two passes as one change."""
    begun(studio, name)
    studio.run("set-left-locator", "1", "3")
    studio.run("set-right-locator", "2", "1")
    studio.run("cycle")
    first = studio.state()
    studio.run("locate", "1")
    studio.run("record")
    ends = time.monotonic() + 2.6
    places, struck = [], set()
    while time.monotonic() < ends:
        place = studio.state()["place"]
        turned = len([1 for one, other in zip(places, places[1:]) if other < one])
        places.append(place)
        if turned < 2 and turned not in struck and place > 1.3 * SECOND:
            struck.add(turned)
            studio.run("key-down", str(84 + (2 * turned)))
            time.sleep(0.05)
            studio.run("key-up", str(84 + (2 * turned)))
        time.sleep(0.01)
    studio.run("record")
    state = studio.state()
    studio.run("stop")
    studio.run("undo")
    if turned != 2 or min(places) < SECOND - 1 or max(places) >= 2 * SECOND:
        return "2.6 s of a cycle have %d turns, from %d to %d" % (turned, min(places), max(places))
    if (state["notes"], state["undo"]) != (first["notes"] + 2, first["undo"] + 1):
        return "two passes give %d notes in %d changes" % (state["notes"] - first["notes"], state["undo"] - first["undo"])
    return "" if studio.state()["notes"] == first["notes"] else "Undo leaves the notes of a pass"


def macro_read(path):
    """The lines of a macro as pairs of a time and a command."""
    now, lines = 0, []
    with open(path, encoding="utf-8") as text:
        for line in text.read().splitlines():
            if line.startswith("at "):
                now = int(line[3:])
            else:
                lines.append((now, line))
    return lines


def project_opened(studio, name):
    """The project `name` of these checks opened. Changes with no file stop the first open."""
    path = os.path.join(WORK, name)
    try:
        studio.run("open", path)
    except OSError:
        studio.run("open", path)


def replayed(studio, name):
    """A session of commands, keys and the pointer, played again, gives the same studio and the same session."""
    begun(studio, name)
    files = [os.path.join(WORK, "%s.%s.macro" % (name, part)) for part in ("first", "again")]
    project_opened(studio, "project.rson")
    studio.run("show-keyboard", "on")
    studio.run("select-track", "2")
    studio.click("mute", "1")
    studio.run("level", "-7.25", "1")
    studio.run("step", "40", "3", "90")
    studio.run("locate-beat", "3")
    studio.run("record")
    for key in (84, 86, 88):
        studio.run("key-down", str(key))
        time.sleep(0.12)
        studio.run("key-up", str(key))
    studio.run("record")
    studio.run("stop")
    studio.run("undo")
    studio.run("redo")
    studio.run("set-left-locator", "2")
    studio.run("show-keyboard", "off")
    studio.run("save-session", files[0])
    first = studio.state()
    try:
        studio.run("replay-session")
        return "a replay takes the changes with no file away at once"
    except OSError:
        studio.run("replay-session")
    studio.until("macro", 0, 15)
    studio.run("save-session", files[1])
    again = studio.state()
    same = ("channel", "rolls", "place", "keyboard", "level", "pan", "muted", "soloed", "tracks", "notes", "undo",
            "redo", "unsaved", "records", "left", "right", "goes_in", "goes_out", "cycles")
    away = ["%s %d for %d" % (part, again[part], first[part]) for part in same if again[part] != first[part]]
    if away or first["undo"] != 2 or first["place"] <= 4 * SECOND:
        return "the replay leaves %s" % (", ".join(away) or "a session that did nothing")
    lines = [macro_read(path) for path in files]
    # the open of the replay writes its own state first, and the lines of the session come after it
    lines[1] = lines[1][-len(lines[0]) + 1:]
    lines[0] = lines[0][1:]
    if [line for _, line in lines[0]] != [line for _, line in lines[1]]:
        return "the session of the replay has other lines: %s" % files[1]
    late = max(abs(one[0] - other[0]) for one, other in zip(*lines))
    print("      %s: a line of the replay is %d ms away at the most" % (name, late))
    for _ in range(2):
        studio.run("undo")
    # the next check finds the mixer of the project
    studio.run("mute", "1", "off")
    studio.run("level", "0", "1")
    return "" if late <= 25 else "a line of the replay comes %d ms away" % late


def timed(studio, name):
    """The door gives the song in beats and in the frames of a scene. The song of the checks has 120 beats a minute."""
    begun(studio, name)
    studio.run("locate-beat", "2", "3")
    told = [studio.run("time"), studio.run("time", "60"), studio.run("beats", "1", "5"),
            studio.run("beats", "3", "2", "60")]
    wanted = ["0 2 3 0 500000 90", "0 2 3 0 500000 180", "0 15 30 45 60", "240 270"]
    if told != wanted:
        return "the door gives the times %s" % told
    studio.run("play")
    time.sleep(0.5)
    rolls, bar, beat, part, _, frame = (int(number) for number in studio.run("time").split())
    studio.run("stop")
    place = (((bar - 1) * 4) + (beat - 1) + (part / 960)) * 15
    return "" if rolls == 1 and frame > 90 and abs(place - frame) <= 1 else "a song that plays is at the frame %d" % frame


def signed(studio, name):
    """The bars follow the time signatures of a song, which has a bar of 3/4 and then bars of 6/8."""
    begun(studio, name)
    project_opened(studio, "signed.rson")
    told = [studio.run("time-signature"), studio.run("time-signature", "2"), studio.run("beats", "1", "5", "1000"),
            studio.run("beats", "3", "1", "1000")]
    for bar, beat in (("2", "6"), ("3", "1")):
        studio.run("locate-beat", bar, beat)
        told.append(studio.run("time", "1000"))
    for command in ("rewind", "rewind", "fast-forward"):
        studio.run(command)
        told.append(studio.run("time", "1000"))
    wanted = ["3 4", "6 8", "0 500 1000 1500 1750", "3000", "0 2 6 0 250000 2750", "0 3 1 0 250000 3000",
              "0 2 1 0 250000 1500", "0 1 1 0 500000 0", "0 2 1 0 250000 1500"]
    if told != wanted:
        return "the door gives the bars %s" % told
    try:
        studio.run("locate-beat", "1", "4")
        return "a bar of 3/4 has a fourth beat"
    except OSError:
        pass
    # the steps of the second bar begin at its first beat, and the key 62 has no note there
    studio.run("select-track", "1")
    studio.click("strip", "show-sequencer")
    studio.until("steps", 1)
    studio.run("next-bar")
    studio.run("step-size", "4")
    studio.click("step", str(62 * 100000 + 3 * 4))
    studio.run("save")
    notes = [note for note in notes_of(os.path.join(WORK, "signed.mid")) if note[1] == 62]
    studio.run("undo")
    studio.run("save")
    studio.run("show-mixer")
    project_opened(studio, "project.rson")
    return "" if [note[3] for note in notes] == [1440] else "the first step of the bar 2 has the notes %s" % notes


def marked(studio, name):
    """A tempo and a time signature go into each MIDI file of a project, and one Undo takes each change back."""
    begun(studio, name)
    project_opened(studio, "marks.rson")
    studio.run("select-track", "2")
    files = [os.path.join(WORK, part) for part in ("marks.mid", "other.mid")]
    old = [read(path) for path in files]
    channel = studio.state()["channel"]
    first = studio.run("beats", "1", "9", "1000")
    studio.run("set-time-signature", "2", "3", "4")
    studio.run("set-tempo", "2", "60")
    told = [studio.run("time-signature", "1"), studio.run("time-signature", "2"),
            studio.run("beats", "1", "9", "1000")]
    wanted = ["4 4", "3 4", "0 500 1000 1500 2000 3000 4000 5000 6000"]
    if first != "0 500 1000 1500 2000 2500 3000 3500 4000" or told != wanted:
        return "the door gives the bars %s" % told
    for words in (("set-tempo", "2", "3"), ("set-time-signature", "2", "3", "5"), ("set-tempo", "0", "60")):
        try:
            studio.run(*words)
            return "the door takes %s" % " ".join(words)
        except OSError:
            pass
    studio.run("save")
    marks = (b"\xff\x51\x03\x0f\x42\x40", b"\xff\x58\x04\x03\x02\x18\x08")
    for path in files:
        if [read(path).count(mark) for mark in marks] != [1, 1]:
            return "%s does not have the tempo and the time signature" % path
    studio.run("undo")
    slow = studio.run("beats", "1", "9", "1000")
    studio.run("undo")
    back = studio.run("time-signature", "2")
    studio.run("redo")
    again = studio.run("time-signature", "2")
    studio.run("undo")
    if (slow, back, again) != (first, "4 4", "3 4"):
        return "Undo and Redo give %s" % [slow, back, again]
    if studio.state()["channel"] != channel:
        return "the change chooses another track"
    studio.run("save")
    project_opened(studio, "project.rson")
    return "" if [read(path) for path in files] == old else "the files are not as before"


def counted(studio, name):
    """The metronome goes on and off. With its count, a record starts after two bars, and its place stands up to then."""
    begun(studio, name)
    studio.run("locate", "1")
    first = studio.state()
    if (first["clicks"], first["counts"], first["lead"]) != (0, 0, 0):
        return "the metronome is on at first"
    row = [row for menu in layout_read(name)["menus"] for row in rows_of(menu["items"])
           if "command" in row and row["command"] == "metronome"][0]
    if row.get("keys"):
        studio.key(row["keys"])
    else:
        studio.click("tool", "metronome")
    studio.until("clicks", 1)
    studio.click("tool", "count-in")
    studio.until("counts", 1)
    studio.run("record")
    state = studio.until("records", 1)
    # two bars of the song, which has 120 quarter notes a minute
    if (state["lead"], state["place"], state["rolls"]) != (8 * 24000, first["place"], 1):
        return "the count has %d frames at %d" % (state["lead"], state["place"])
    time.sleep(1)
    if studio.state()["place"] != first["place"]:
        return "the song goes on in the count"
    studio.run("key-down", "75")
    for _ in range(100):
        if studio.state()["place"] > first["place"] + 4800:
            break
        time.sleep(0.05)
    studio.run("key-up", "75")
    time.sleep(0.1)
    studio.run("stop")
    state = studio.until("records", 0)
    if (state["lead"], state["notes"]) != (0, first["notes"] + 1) or state["place"] <= first["place"] + 4800:
        return "a record with a count gives %d notes" % (state["notes"] - first["notes"])
    studio.run("undo")
    studio.run("save")
    # a song that plays with no record has no count
    studio.run("play")
    state = studio.state()
    studio.run("stop")
    studio.run("metronome")
    studio.run("count-in")
    studio.run("locate", "1")
    state = (state["lead"], studio.state()["clicks"], studio.state()["counts"])
    return "" if state == (0, 0, 0) else "the metronome ends with %s" % (state,)


def menued(studio, name):
    """A row of a menu in a menu, or of a menu, by the pointer: the track heights and the mixer."""
    begun(studio, name)
    first = studio.state()
    studio.item(name, "zoom-in-tracks")
    studio.item(name, "show-mixer")
    state = studio.state()
    if state["tall"] <= first["tall"]:
        return "the tracks stay %d high" % state["tall"]
    return "" if state["mixer"] == 0 else "the mixer stays"


def buttoned(studio, name):
    """Each button of the toolbar and of the transport has its place, and Start and Stop do theirs."""
    begun(studio, name)
    layout = layout_read(name)
    for button in layout["toolbar"] + layout["transport"]:
        if button["command"]:
            studio.run("music-pointer", "to", "tool", button["command"])
    studio.click("tool", "play")
    studio.until("rolls", 1)
    studio.click("tool", "stop")
    studio.until("rolls", 0)
    return ""


def kept(name):
    """The settings have the layout `name` of the last press, for the next window."""
    home = os.path.join(WORK, "home", "state.json")
    with open(home, encoding="utf-8") as state:
        saved = json.load(state)
    return "" if saved.get("music." + name) is True else "the settings have %s" % saved


def checks_ran(checks):
    failed = 0
    for what, check in checks:
        try:
            why = check()
        except (OSError, ValueError) as error:
            why = str(error)
        failed += why != ""
        print("%s  %s%s" % ("FAIL" if why else "pass", what, ": " + why if why else ""), flush=True)
    return failed


def window_checked(program, names):
    """Each check gives a line, and the last line has the count of all. `names` are the layouts to open, or none for each"""
    checks = [("the layout %s names what the studio has" % name, lambda name=name: layout_whole(name)) for name in LAYOUTS]
    checks.append(("each command has its row and its label", commands_listed))
    checks.append(("a catalog of another language gives the texts and the words", lambda: translated(program)))
    failed, count = checks_ran(checks), len(checks)
    if os.name == "posix" and not (os.environ.get("DISPLAY") or os.environ.get("WAYLAND_DISPLAY")):
        print("no display here, and thus no check of the window", flush=True)
    else:
        project = songs_written()
        studio = Studio(program, project)
        try:
            for name in names or LAYOUTS:
                studio.laid(name)
                checks = [("%s: %s" % (name, what), lambda check=check, name=name: check(studio, name)) for what, check in (
                    ("each key does its command", keys_checked), ("Space plays and stops", played),
                    ("the menus do their commands", menued), ("the buttons do their commands", buttoned),
                    ("the mixer follows the pointer", mixed), ("the keyboard plays", pianoed),
                    ("the step sequencer writes notes", stepped), ("a record writes the keys", recorded),
                    ("keys with no record go into the song later", remembered),
                    ("the door gives the beats as frames of a scene", timed),
                    ("the bars follow the time signatures", signed),
                    ("a tempo and a time signature go into each file", marked),
                    ("a record goes in and out at the locators", punched),
                    ("the song goes around in a cycle", cycled),
                    ("a session plays again", replayed),
                    ("the metronome counts before a record", counted))]
                failed, count = failed + checks_ran(checks), count + len(checks)
            checks = [("the layout stays in the settings", lambda: kept((names or LAYOUTS)[-1]))]
            failed, count = failed + checks_ran(checks), count + 1
            # the floating keyboard is open while the window closes
            studio.run("show-keyboard")
            studio.until("keyboard", 1)
        finally:
            studio.closed()
        ended = studio.process.returncode
        print("%s  the window closes with the exit %s" % ("FAIL" if ended else "pass", ended), flush=True)
        failed, count = failed + (ended != 0), count + 1
        if sys.platform == "linux":
            checks = [("a sound server that ends leaves no key down", lambda: lost_checked(program, project))]
            failed, count = failed + checks_ran(checks), count + 1
    print("%d checks, %d failed" % (count, failed), flush=True)
    return 1 if failed else 0

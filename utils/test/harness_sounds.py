# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""`reddo2d sounds`: a game of one minute whose music is one steady tone, for a recording of the output of a machine.

The command writes two WAV files and the game into build/harness/sounds, and it prints the time of each change. The music
is a tone of 440 hertz. Its file has a start of a quarter of a second, and its loop has a quarter of a second too. Each of
the two holds 110 whole waves. Thus the wave goes on over the end of the loop, and a jump in a recording is a fault. The
jingle is a tone of 880 hertz"""

import math
import os
import struct

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
FOLDER = os.path.join(ROOT, "build", "harness", "sounds")
RATE = 48000
PART = 12000

# each change of the game: the seconds of the wait before it, its action, and what a recording shows
CHANGES = [
    (0, "music.play(s hold 0.5 1 0 2)", "440 Hz comes from silence to a peak of 0.4 in 2 s"),
    (10, "music.volume(s 0.25 2)", "440 Hz goes down to a peak of 0.2 in 2 s"),
    (10, "music.volume(s 0.5 2)", "440 Hz goes up to a peak of 0.4 in 2 s"),
    (10, "jingle.play(ring 0.5)", "880 Hz alone for 2 s, then 440 Hz comes back in 0.5 s"),
    (10, "music.stop(s 2)", "440 Hz goes to silence in 2 s"),
    (5, "music.play(hold 0.5)", "440 Hz at a peak of 0.4 at once"),
    (5, "audio_play_sound(ring 0.25 0.5)", "a second 440 Hz with a peak of 0.2 over the music for 4 s"),
    (8, "music.stop", "silence"),
    (2, "game.end", "the end of the game"),
]


def wave_written(path, hertz, frames, loop):
    """One channel of `frames` frames at the peak 0.8, with a loop from the frame `loop` to the last one where it is
    not None"""
    data = b"".join(struct.pack("<h", round(0.8 * 32767 * math.sin(2 * math.pi * hertz * at / RATE)))
                    for at in range(frames))
    chunks = b"fmt " + struct.pack("<IHHIIHH", 16, 1, 1, RATE, RATE * 2, 2, 16)
    if loop is not None:
        chunks += b"smpl" + struct.pack("<I9I6I", 60, 0, 0, 0, 60, 0, 0, 0, 1, 0, 0, 0, loop, frames - 1, 0, 0)
    chunks += b"data" + struct.pack("<I", len(data)) + data
    with open(path, "wb") as handle:
        handle.write(b"RIFF" + struct.pack("<I", 4 + len(chunks)) + b"WAVE" + chunks)


def cmd_sounds(a):
    os.makedirs(FOLDER, exist_ok=True)
    wave_written(os.path.join(FOLDER, "hold.wav"), 440, 2 * PART, PART)
    wave_written(os.path.join(FOLDER, "ring.wav"), 880, 2 * RATE, None)
    steps = []
    at = 0
    print("sounds: the loop ends at 0.5 s of the music, and then each 0.25 s", flush=True)
    for wait, action, shows in CHANGES:
        at += wait
        steps += (["  wait(s %d)" % wait] if wait else []) + ["  " + action]
        print("sounds: %2d s  %-34s %s" % (at, action, shows), flush=True)
    game = ["game sounds", "view 160 90", "speed 60", "sound hold hold.wav", "sound ring ring.wav", "cutscene tones"]
    path = os.path.join(FOLDER, "sounds.game")
    with open(path, "w", encoding="utf-8", newline="\n") as handle:
        handle.write("\n".join(game + steps + ["end", "create cutscene.start(tones)"]) + "\n")
    print("sounds: play %s with reddo_player" % os.path.relpath(path, ROOT).replace(os.sep, "/"), flush=True)
    return 0


def add(reddo2d):
    p = reddo2d.add_parser("sounds", help="a game with one steady tone as its music, and the time of each change, for a recording")
    p.set_defaults(fn=cmd_sounds)

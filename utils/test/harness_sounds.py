# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""`reddo2d sounds`: a game of one minute whose music is one steady tone, for a recording of the output of a machine.

The command writes two WAV files and the game into build/harness/sounds, and it prints the time of each change. The music
is a tone of 440 hertz. Its file has a start of a quarter of a second, and its loop has a quarter of a second too. Each of
the two holds 110 whole waves. Thus the wave goes on over the end of the loop, and a jump in a recording is a fault. The
jingle is a tone of 880 hertz.

`reddo2d sounds --record FILE.wav` reads a recording of that game at 48000 hertz, and it writes no game. Each line has a
part of the recording, its number and its bound. The command fails where a number is past its bound. It takes numpy"""

import math
import os
import struct
import sys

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


# The levels: the seconds from the start of the music, and then the peaks of the 440 Hz and of the 880 Hz. The fades are
# in the middle of their way
LEVELS = [(1, 0.2, 0), (2.5, 0.4, 0), (9.5, 0.4, 0), (11, 0.3, 0), (12.5, 0.2, 0), (19, 0.2, 0), (21, 0.3, 0),
          (22.5, 0.4, 0), (29, 0.4, 0), (31, 0, 0.4), (33, 0.4, 0), (39.5, 0.4, 0), (41, 0.2, 0), (43, 0, 0),
          (46, 0.4, 0), (49, 0.4, 0), (55, 0.4, 0), (57.5, 0.4, 0), (59, 0, 0)]
# the parts with one steady tone or a fade of it, where each sample follows from the two before it
WAVES = [(0.05, 29.95), (33.0, 41.95), (45.1, 49.9), (50.1, 53.9), (54.1, 57.9)]
# the steady parts, where a frame too many or too few turns the phase
STEADY = [(2.5, 9.5), (12.5, 19.5), (22.5, 29.5), (33.0, 39.5), (45.5, 49.5), (54.5, 57.5)]
FADES = [(0.1, 1.9), (10.1, 11.9), (20.1, 21.9), (40.1, 41.9)]
# The silent parts that the game asks for. The music comes back over the jingle from silence, and the mixer begins it at
# its next pass, 512 frames at most
SILENT = [(42.0, 45.0), (58.0, 60.0)]
COMES_BACK = 32.0
PASS = 512
# The bounds. A level is off by 0.01 where a fade begins 50 ms late. 16 bits alone break the sine by 0.0001, and a step
# of a hundredth of the level breaks it by 0.004
LEVEL_OFF = 0.01
WAVE_BREAK = 0.002
PHASE_OFF = 0.001
FADE_OFF = 0.002
TIME_OFF = 0.05
SILENCE = 0.0002
HOLE = RATE // 1000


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


def recording_read(path, numpy):
    """The first channel of the WAV file `path` as numbers from -1 to 1, or the text of what is wrong with it"""
    with open(path, "rb") as handle:
        data = handle.read()
    if data[:4] != b"RIFF" or data[8:12] != b"WAVE":
        return "it is no WAV file"
    at = 12
    shape = None
    while at + 8 <= len(data):
        name, size = data[at:at + 4], struct.unpack_from("<I", data, at + 4)[0]
        if name == b"fmt " and size >= 16:
            kind, channels, rate, _, _, bits = struct.unpack_from("<HHIIHH", data, at + 8)
            # the extensible form has its kind in the first two bytes of its GUID
            shape = (struct.unpack_from("<H", data, at + 32)[0] if kind == 0xFFFE and size >= 26 else kind, bits)
            if rate != RATE or channels == 0:
                return "it has %d channels at %d Hz, and the check takes %d Hz" % (channels, rate, RATE)
        if name == b"data":
            # a recorder that stopped early leaves a size past the end of the file
            form = {(1, 16): ("<i2", 2 ** 15), (1, 32): ("<i4", 2 ** 31), (3, 32): ("<f4", 1)}.get(shape)
            if form is None:
                return "its samples are not of 16 bits, of 32 bits or of 32 bits with a point"
            body = data[at + 8:at + 8 + size]
            frame = channels * shape[1] // 8
            whole = numpy.frombuffer(body[:len(body) // frame * frame], dtype=form[0])
            return whole[::channels].astype(numpy.float64) / form[1]
        at += 8 + size + size % 2
    return "it has no samples"


def tone_levels(x, hertz, numpy):
    """The level and the phase of the tone `hertz` around each sample, in a smooth window of 50 ms, as one number of two
    parts"""
    half = RATE // 40
    window = numpy.hanning(2 * half + 3)[1:-1]
    size = 1 << (len(x) + 2 * half).bit_length()
    turned = x * numpy.exp(-2j * numpy.pi * hertz * numpy.arange(len(x)) / RATE)
    out = numpy.fft.ifft(numpy.fft.fft(turned, size) * numpy.fft.fft(window / window.sum(), size))
    return 2 * out[half:half + len(x)]


def off_line(values, numpy):
    """how far `values` go from the straight line through them"""
    at = numpy.arange(len(values)) / RATE
    return float(numpy.abs(values - numpy.polyval(numpy.polyfit(at, values, 1), at)).max())


def cmd_record(path):
    import numpy
    x = recording_read(path, numpy)
    if isinstance(x, str):
        print("sounds: %s: %s" % (path, x), file=sys.stderr, flush=True)
        return 1
    music, jingle = tone_levels(x, 440, numpy), tone_levels(x, 880, numpy)
    loud = numpy.flatnonzero(numpy.abs(jingle) > 0.2)
    # the level of the jingle is at its half where the jingle begins, and that place gives the time of each part
    start = int(loud[0]) - 30 * RATE if len(loud) else -1
    if start < 0 or start + 59.5 * RATE > len(x):
        print("sounds: %s has not the whole game, from the start of the music to its end" % path, file=sys.stderr, flush=True)
        return 1
    print("sounds: the music starts at %.2f s of the recording" % (start / RATE), flush=True)
    past = []

    def told(part, number, bound):
        past.extend([part] if number > bound else [])
        print("sounds: %-4s %-46s %.5f, %g at most" % ("FAIL" if number > bound else "ok", part, number, bound), flush=True)

    def part_of(values, first, last):
        return values[start + round(first * RATE):start + round(last * RATE)]

    for second, low, high in LEVELS:
        at = start + round(second * RATE)
        told("level at %.1f s, off by" % second, max(abs(abs(music[at]) - low), abs(abs(jingle[at]) - high)), LEVEL_OFF)
    for first, last in STEADY:
        turns = numpy.unwrap(numpy.angle(part_of(music, first, last))) / (2 * numpy.pi)
        told("phase from %.1f to %.1f s, turns off" % (first, last), off_line(turns, numpy), PHASE_OFF)
    # a tone has x[n + 1] + x[n - 1] = 2 cos(w) x[n]. A jump, a hole or a step of the level breaks that
    for first, last in WAVES:
        part = part_of(x, first, last)
        rest = numpy.abs(part[2:] + part[:-2] - 2 * math.cos(2 * math.pi * 440 / RATE) * part[1:-1])
        told("wave from %.2f to %.2f s, largest break" % (first, last), float(rest.max()), WAVE_BREAK)
    for first, last in FADES:
        told("fade from %.1f to %.1f s, off a line by" % (first, last), off_line(numpy.abs(part_of(music, first, last)), numpy), FADE_OFF)
    # each silence of 1 ms and more up to the end of the game
    quiet = numpy.abs(part_of(x, 0.1, 59.5)) < SILENCE
    edges = numpy.flatnonzero(numpy.diff(numpy.concatenate(([0], quiet.astype(numpy.int8), [0]))))
    asked = {first: None for first, _ in SILENT}
    for first, last in zip(edges[::2] / RATE + 0.1, edges[1::2] / RATE + 0.1):
        frames = round((last - first) * RATE)
        if frames < HOLE:
            continue
        own = [part for part in SILENT if abs(first - part[0]) < 0.5]
        if own:
            ends = min(own[0][1], 59.5)
            asked[own[0][0]] = max(abs(first - own[0][0]), abs(last - ends))
        else:
            told("silence at %.3f s, frames" % first, frames, PASS if abs(first - COMES_BACK) < TIME_OFF else 0)
    for first, last in SILENT:
        told("silence from %.0f to %.0f s, seconds off" % (first, last), 60 if asked[first] is None else asked[first], TIME_OFF)
    print("sounds: %s" % ("%d parts past their bound" % len(past) if past else "each part is in its bound"), flush=True)
    return 1 if past else 0


def cmd_sounds(a):
    if a.record:
        return cmd_record(a.record)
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
    p.add_argument("--record", metavar="FILE.wav", help="check a recording of that game at 48000 Hz, and write no game")
    p.set_defaults(fn=cmd_sounds)

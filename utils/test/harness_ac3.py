# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""harness.py reddo2d ac3: the AC-3 streams of the check ac3 read again and compared with their sound.

The reader here comes from the clauses on the reader in ETSI TS 102 366 V1.4.1, and shares only the tables with the
writer. It takes streams of two channels that do not couple, as the writer makes them. Each frame must have its two
check sums, and its bits must end inside it. Its first five eighths must hold its first two blocks. The sound is
AC3_DELAY samples late, and its error must stay below the one that its rate allows.

On Windows, the AVI of each stream goes through the converter of the system for receivers too, by media_frames.c. It reads
the head of each frame itself, and it must give each frame but the first one back.

The check soundtrack exports one skeleton twice as an AVI, with PCM and with AC-3. Both must have the same sound."""

import array
import cmath
import math
import os
import re
import struct
import subprocess
import sys

import harness_mp4
import harness_mpeg4

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
STREAMS = os.path.join(ROOT, "build", "reddo2d_test", "ac3")
TABLES = os.path.join(ROOT, "deps", "export", "includes", "formats", "ac3", "ac3_tables.c")
DELAY = 256
# the least decibels between the sound of an exported AVI and its error
EXPORT_LEAST = 25.0
SAMPLES = 1536
RATES = [48000, 44100, 32000]
SLOW_DECAY = [0x0f, 0x11, 0x13, 0x15]
FAST_DECAY = [0x3f, 0x53, 0x67, 0x7b]
SLOW_GAIN = [0x540, 0x4d8, 0x478, 0x410]
KNEE = [0x000, 0x700, 0x900, 0xb00]
FLOOR = [0x2f0, 0x2b0, 0x270, 0x230, 0x1f0, 0x170, 0x0f0, -2048]
BITS = [0, 0, 0, 3, 0, 4, 5, 6, 7, 8, 9, 10, 11, 12, 14, 16]
LEVELS = [0, 3, 5, 7, 11, 15]
PAIRS = [(13, 25), (25, 37), (37, 61), (61, 253)]


class Broken(Exception):
    """A stream that does not follow the standard."""


def tables(path):
    """The tables of the writer by their names, each as a flat list of numbers."""
    with open(path, encoding="utf-8") as handle:
        text = handle.read()
    found = {}
    for name, body in re.findall(r"const [a-z ]+ ac3_(\w+)(?:\[[^\]]*\])+ = \{(.*?)\};", text, re.S):
        found[name] = [float(word) if "." in word else int(word) for word in re.findall(r"\d+(?:\.\d+)?", body)]
    return found


class Bits:
    """The bits of a frame, the high bit of a byte first."""

    def __init__(self, data):
        self.value = int.from_bytes(data, "big")
        self.size = 8 * len(data)
        self.at = 0

    def take(self, count):
        self.at += count
        if self.at > self.size:
            raise Broken("the bits go past the end of the frame")
        return (self.value >> (self.size - self.at)) & ((1 << count) - 1)


def check_sum(data):
    """The register of clause 6.10.1 after the bits of `data`."""
    register = 0
    for byte in data:
        register ^= byte << 8
        for _ in range(8):
            register = ((register << 1) ^ 0x8005 if register & 0x8000 else register << 1) & 0xffff
    return register


def low_part(low, own, after, band):
    """calc_lowcomp of clause 6.2.2.4."""
    if band < 7:
        return 384 if own + 256 == after else (max(0, low - 64) if own > after else low)
    if band < 20:
        return 320 if own + 256 == after else (max(0, low - 64) if own > after else low)
    return max(0, low - 128)


def allocated(table, exponents, end, rate, codes, offset, gain):
    """The quantizer of each coefficient (clause 6.2.2)."""
    slow_decay, fast_decay, slow_gain, knee, floor = codes
    starts = table["bands"]
    levels = [3072 - (one << 7) for one in exponents[:end]]
    bands = []
    band = 0
    while band < 50 and starts[band] < end:
        total = levels[starts[band]]
        for one in levels[starts[band] + 1:min(starts[band + 1], end)]:
            total = max(total, one) + table["added"][min(abs(total - one) >> 1, 255)]
        bands.append(total)
        band += 1
    count = len(bands)
    excited = [0] * count
    low = low_part(0, bands[0], bands[1], 0)
    excited[0] = bands[0] - gain - low
    low = low_part(low, bands[1], bands[2], 1)
    excited[1] = bands[1] - gain - low
    begin = 7
    for band in range(2, 7):
        low = low_part(low, bands[band], bands[band + 1], band)
        fast = bands[band] - gain
        slow = bands[band] - slow_gain
        excited[band] = fast - low
        if bands[band] <= bands[band + 1]:
            begin = band + 1
            break
    for band in range(begin, count):
        if band < 22:
            low = low_part(low, bands[band], bands[band + 1], band)
        fast = max(fast - fast_decay, bands[band] - gain)
        slow = max(slow - slow_decay, bands[band] - slow_gain)
        excited[band] = max(fast - (low if band < 22 else 0), slow)
    pointers = []
    for band in range(count):
        if bands[band] < knee:
            excited[band] += (knee - bands[band]) >> 2
        mask = max(excited[band], table["hearing"][50 * rate + band])
        mask = (max(0, mask - offset - floor) & 0x1fe0) + floor
        for one in levels[starts[band]:min(starts[band + 1], end)]:
            pointers.append(table["pointers"][min(63, max(0, (one - mask) >> 5))])
    return pointers


def turned(lines, window, short):
    """The 512 samples of a block after the window (clause 6.9.4)."""
    out = [0.0] * 512
    count = 64 if short else 128
    parts = [lines[0::2], lines[1::2]] if short else [lines]
    turns = [-cmath.exp(2j * math.pi * (8 * at + 1) / (32 * count)) for at in range(count)]
    waves = [cmath.exp(2j * math.pi * at / count) for at in range(count)]
    done = []
    for part in parts:
        middle = [complex(part[2 * count - 2 * at - 1], part[2 * at]) * turns[at] for at in range(count)]
        done.append([sum(middle[wave] * waves[(wave * at) % count] for wave in range(count)) * turns[at]
                     for at in range(count)])
    for at in range(64):
        if short:
            one, two = done
            values = [-one[at].imag, one[63 - at].real, -one[at].real, one[63 - at].imag,
                      -two[at].real, two[63 - at].imag, two[at].imag, -two[63 - at].real]
        else:
            own = done[0]
            values = [-own[64 + at].imag, own[63 - at].real, -own[at].real, own[127 - at].imag,
                      -own[64 + at].real, own[63 - at].imag, own[at].imag, -own[127 - at].real]
        for quarter in range(2):
            out[128 * quarter + 2 * at] = values[2 * quarter] * window[128 * quarter + 2 * at]
            out[128 * quarter + 2 * at + 1] = values[2 * quarter + 1] * window[128 * quarter + 2 * at + 1]
            out[256 + 128 * quarter + 2 * at] = values[4 + 2 * quarter] * window[255 - 128 * quarter - 2 * at]
            out[256 + 128 * quarter + 2 * at + 1] = values[5 + 2 * quarter] * window[254 - 128 * quarter - 2 * at]
    return out


def exponents_taken(bits, way, end):
    """A set of exponents (clause 6.1.3)."""
    size = 1 << (way - 1)
    groups = (end - 1) // 3 if way == 1 else ((end + 2) // 6 if way == 2 else (end + 8) // 12)
    own = bits.take(4)
    out = [own]
    for _ in range(groups):
        group = bits.take(7)
        for step in (group // 25, group % 25 // 5, group % 5):
            own += step - 2
            if not 0 <= own <= 24:
                raise Broken("an exponent of %d" % own)
            out += [own] * size
    bits.take(2)
    return out


def mantissas_taken(bits, pointers):
    """The mantissas of the channels of a block, whose groups go from one channel into the next (clause 6.3)."""
    waits = {1: [], 2: [], 4: []}
    out = []
    for kinds in pointers:
        line = []
        for kind in kinds:
            if kind == 0:
                line.append(0.0)
            elif kind < 6:
                levels = LEVELS[kind]
                if kind in waits:
                    if not waits[kind]:
                        group = bits.take(5 if kind == 1 else 7)
                        codes = [group // levels, group % levels] if kind == 4 else [
                            group // (levels * levels), group // levels % levels, group % levels]
                        waits[kind] = codes
                    code = waits[kind].pop(0)
                else:
                    code = bits.take(BITS[kind])
                if code >= levels:
                    raise Broken("a mantissa past its levels")
                line.append((2 * code - levels + 1) / levels)
            else:
                code = bits.take(BITS[kind])
                half = 1 << (BITS[kind] - 1)
                line.append((code - 2 * half if code >= half else code) / half)
        out.append(line)
    return out


def frame_bytes(data):
    """The bytes of the frame at the start of `data`, from its head (table 4.13)."""
    rate, size = data[4] >> 6, data[4] & 63
    kbits = [32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 384, 448, 512, 576, 640][size >> 1]
    return 2 * (kbits * 96000 // RATES[rate] + ((size & 1) if rate == 1 else 0))


class Reader:
    """A stream in work: the second half of the last block of each channel."""

    def __init__(self, path=TABLES):
        self.table = tables(path)
        self.late = [[0.0] * 256, [0.0] * 256]
        self.seen = {"short": 0, "paired": 0, "ways": [0, 0, 0, 0], "offsets": [], "skipped": 0, "left": 0}

    def frame(self, data):
        """The samples of the frame at the start of `data`, its bytes and its rate."""
        if data[:2] != b"\x0b\x77":
            raise Broken("no sync word")
        rate = data[4] >> 6
        words = frame_bytes(data) // 2
        data = data[:2 * words]
        front = 2 * ((words >> 1) + (words >> 3))
        if len(data) != 2 * words or check_sum(data[2:front]) or check_sum(data[2:]):
            raise Broken("a check sum")
        bits = Bits(data)
        bits.take(40)
        if (bits.take(5), bits.take(3), bits.take(3)) != (8, 0, 2) or bits.take(2) != 0 or bits.take(1) != 0:
            raise Broken("the head")
        if bits.take(5) != 31 or bits.take(1) or bits.take(1) or bits.take(1):
            raise Broken("the head")
        bits.take(2)
        if bits.take(1) or bits.take(1) or bits.take(1):
            raise Broken("the head")
        sound = [[], []]
        exponents, ends, paired, codes, coarse, fine, gains = [None] * 2, [0, 0], None, None, 0, [0, 0], [0, 0]
        for block in range(6):
            short = [bits.take(1), bits.take(1)]
            bits.take(2)
            if bits.take(1):
                bits.take(8)
            if bits.take(1):
                if bits.take(1):
                    raise Broken("the channels couple")
            elif block == 0:
                raise Broken("the first block says nothing of coupling")
            if bits.take(1):
                paired = [bits.take(1) for _ in PAIRS]
            ways = [bits.take(2), bits.take(2)]
            for channel in range(2):
                if ways[channel]:
                    code = bits.take(6)
                    if code > 60:
                        raise Broken("a band past the last one")
                    ends[channel] = (code + 12) * 3 + 37
            for channel in range(2):
                if ways[channel]:
                    exponents[channel] = exponents_taken(bits, ways[channel], ends[channel])
                self.seen["ways"][ways[channel]] += 1
            if bits.take(1):
                codes = [SLOW_DECAY[bits.take(2)], FAST_DECAY[bits.take(2)], SLOW_GAIN[bits.take(2)],
                         KNEE[bits.take(2)], FLOOR[bits.take(3)]]
            if bits.take(1):
                coarse = bits.take(6)
                for channel in range(2):
                    fine[channel] = bits.take(4)
                    gains[channel] = 128 * (bits.take(3) + 1)
            if None in exponents or None in (paired, codes) or bits.take(1):
                raise Broken("the first block lacks a field, or the mask has changes")
            if bits.take(1):
                skipped = bits.take(9)
                bits.take(8 * skipped)
                self.seen["skipped"] += skipped
            if coarse == 0 and fine == [0, 0]:
                pointers = [[0] * end for end in ends]
            else:
                pointers = [allocated(self.table, exponents[channel], ends[channel], rate, codes,
                                      (((coarse - 15) << 4) + fine[channel]) << 2, gains[channel])
                            for channel in range(2)]
            if block == 5 and bits.at < 8 * front:
                raise Broken("the mantissas of the last block start before the last three eighths")
            lines = mantissas_taken(bits, pointers)
            if block == 1 and bits.at > 8 * front:
                raise Broken("the first two blocks go past five eighths")
            for channel in range(2):
                lines[channel] = [value / (1 << exponents[channel][at]) for at, value in enumerate(lines[channel])]
                lines[channel] += [0.0] * (256 - ends[channel])
            for pair, (first, end) in enumerate(PAIRS):
                for at in range(first, min(end, *ends)) if paired[pair] else ():
                    left, right = lines[0][at], lines[1][at]
                    lines[0][at], lines[1][at] = left + right, left - right
            for channel in range(2):
                samples = turned(lines[channel], self.table["window"], short[channel])
                sound[channel] += [2 * (one + other) for one, other in zip(samples, self.late[channel])]
                self.late[channel] = samples[256:]
            self.seen["short"] += sum(short)
            self.seen["paired"] += sum(paired)
        self.seen["offsets"].append(16 * coarse + fine[0])
        self.seen["left"] += 8 * len(data) - 18 - bits.at
        if bits.at + 18 > 8 * len(data):
            raise Broken("the last block goes over the check sum")
        return sound, len(data), RATES[rate]


def compared(stream, samples):
    """The decibels between the sound and its error, for the bytes of a stream and the samples of its source."""
    reader = Reader()
    sound, at, rate, frames = [[], []], 0, 0, 0
    while at < len(stream):
        part, size, rate = reader.frame(stream[at:])
        sound = [sound[channel] + part[channel] for channel in range(2)]
        at += size
        frames += 1
    count = len(samples) // 2
    if frames * SAMPLES < count + DELAY:
        raise Broken("the frames end before the sound")
    power = error = 0.0
    for channel in range(2):
        for place in range(count):
            own = samples[2 * place + channel] / 32768.0
            power += own * own
            error += (own - sound[channel][place + DELAY]) ** 2
    decibels = 99.0 if error == 0 else (10 * math.log10(power / error) if power else -10 * math.log10(error / count))
    return decibels, frames, rate, at, reader.seen


def system_read(program, name, stream):
    """The AVI of the stream `name` through the converter of Windows, which must give each frame of the stream back.

    The converter leaves out the first frame of each file. The next ones come one after another, and each has the room of
    its samples as PCM, with 8 bytes before the frame."""
    out = os.path.join(harness_mpeg4.PLAY, "sound.bin")
    done = subprocess.run([program, os.path.join(STREAMS, name + ".avi"), out, "sound"], stdin=subprocess.DEVNULL,
                          capture_output=True, text=True)
    if done.returncode != 0:
        raise Broken("windows: " + done.stdout.strip())
    rate, channels, _ = (int(word) for word in done.stdout.split())
    if channels != 2 or rate != int(name.split("_")[1]):
        raise Broken("windows: %d samples a second in %d channels" % (rate, channels))
    with open(out, "rb") as handle:
        # the converter puts the low byte of each word first
        words = array.array("H", handle.read())
    words.byteswap()
    packed = words.tobytes()
    at = frame_bytes(stream)
    place = 8
    while at < len(stream):
        size = frame_bytes(stream[at:])
        if packed[place:place + size] != stream[at:at + size]:
            raise Broken("windows: the frame at %d is not in its place" % at)
        place += 4 * SAMPLES
        at += size
    if len(packed) != place - 8:
        raise Broken("windows: more frames than the stream has")


def export_compared():
    """The sound of the AVI that the check soundtrack exports with AC-3, against that of its AVI with PCM."""
    paths = [os.path.join(ROOT, "build", "reddo2d_test", "soundtrack", name) for name in ("coded.avi", "move.avi")]
    if not all(os.path.isfile(path) for path in paths):
        raise Broken("the check soundtrack wrote no AVI")
    data = []
    for path in paths:
        with open(path, "rb") as handle:
            data.append(harness_mp4.avi_sound(handle.read()))
    return compared(data[0], struct.unpack("<%dh" % (len(data[1]) // 2), data[1]))[:4]


def cmd_ac3(args):
    """Each stream of the check read again. A name has the least decibels that its sound must keep: name_rate_least.ac3."""
    del args
    names = sorted(name for name in os.listdir(STREAMS) if name.endswith(".ac3")) if os.path.isdir(STREAMS) else []
    findings = 0 if names else 1
    program = harness_mpeg4.program_built() if sys.platform == "win32" else ""
    findings += sys.platform == "win32" and not program
    for name in names:
        with open(os.path.join(STREAMS, name), "rb") as handle:
            stream = handle.read()
        with open(os.path.join(STREAMS, name[:-4] + ".pcm"), "rb") as handle:
            source = handle.read()
        least = float(name[:-4].split("_")[-1])
        try:
            samples = struct.unpack("<%dh" % (len(source) // 2), source)
            decibels, frames, rate, size, seen = compared(stream, samples)
            if program:
                system_read(program, name[:-4], stream)
        except Broken as fault:
            print("ac3: %-28s broken: %s" % (name, fault))
            findings += 1
            continue
        findings += decibels < least
        print("ac3: %-28s %3d frames at %d, %6d bytes, %5.1f dB%s; short %d, joined %d, ways %s, offsets %d to %d, "
              "skipped %d, left %d bits" % (name, frames, rate, size, decibels, "" if decibels >= least else " TOO LOW",
                                            seen["short"], seen["paired"], seen["ways"], min(seen["offsets"]),
                                            max(seen["offsets"]), seen["skipped"], seen["left"]))
    try:
        decibels, frames, rate, size = export_compared()
        findings += decibels < EXPORT_LEAST
        print("ac3: the export %d frames at %d, %d bytes, %.1f dB" % (frames, rate, size, decibels))
    except Broken as fault:
        print("ac3: the export broken: %s" % fault)
        findings += 1
    print("ac3: %d streams, %d findings" % (len(names), findings))
    return 1 if findings else 0

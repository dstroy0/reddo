# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The magic that moves, marks, calls or heals. It has a tornado, a curse, the call of a demon and a lotus, the breath of a dragon, a trap
and a jump.

Each gives the layers of a frame at the part `t`. Its colors go from dark to light.
"""

import functools
import math
import random

from avatar import INK, Avatar, body_color, mixed
from macro_layers import both_sides, curve, ellipse, line, moved, painted, ribbon, shaded
from magic_parts import EDGE, GROUND, MIDDLE, SIDE, drawn, layer, part, puffs, put, ring, smooth, spark, sprung, stone, thrown

WIND = ("2a3440", "56687a", "8ea4b6", "c6d6e2", "f6fbff")
DUST = ("4a3c2c", "7c6850", "a8927a")


def turned(one, two, share):
    """Angles of the arms between two poses."""
    return tuple(tuple(a + (b - a) * share for a, b in zip(*pair)) for pair in zip(one, two))


HANGS = ((26, 14), (26, 14))


def on_lines(who, place):
    """A place on the lines of the figure, or in his head."""
    kind, number, share, aside = place
    if kind == "head":
        return who.on_head(number * 10.5 * math.sqrt(share), aside * 10.5 * math.sqrt(share))
    path = [who.at(0, 54), who.arms[0][0], who.on_head(0, -10)] if kind == "trunk" else (who.arms if kind == "arm" else who.legs)[number]
    share *= 2
    one, two = path[int(share)], path[int(share) + 1]
    return tuple(one[k] + (share % 1) * (two[k] - one[k]) + aside * who.thick for k in (0, 1))


def faded(name, lines, there, outline=None):
    """The layer of a figure that is there in part. The lines are solid, and all of them fade as one."""
    if not lines or there < 0.01:
        return layer(name, [])
    return layer(name, lines, outline=outline) + ["cel-opacity %d" % round(255 * there)]


def any_place(chance, number):
    """A place for on_lines(): the head, the trunk, an arm and a leg in turns."""
    kind, turn = ("head", "trunk", "arm", "leg")[number % 4], chance.uniform(0, 2 * math.pi)
    return (kind, math.cos(turn), chance.random(), math.sin(turn)) if kind == "head" else (kind, number // 4 % 2, 0.999 * chance.random(), chance.uniform(-1, 1))


def tornado(t, frame, wind=WIND, dust=DUST, bits="stone"):
    """A funnel of wind comes down, goes over the ground with all that it took, and comes apart."""
    there = smooth(part(t, 0.0, 0.20)) * (1 - smooth(part(t, 0.82, 1.0)))
    foot = GROUND + 2
    top = foot - 176

    def middle(high):
        """The middle of the funnel at a height from 0 to 1. Its lower end goes first, and its top comes after it."""
        return MIDDLE + 34 * math.sin(2 * math.pi * (t * 1.15 - 0.16 * high)) * (1 - 0.45 * high) + 7 * math.sin(7 * high - 15 * t)

    def wide(high):
        return (7 + 66 * high ** 1.45 + 2.5 * math.sin(11 * high - 20 * t)) * (0.25 + 0.75 * there)

    reach = smooth(part(t, 0.0, 0.16))
    levels = [step / 30 for step in range(31) if step / 30 >= 1 - reach]
    far_arcs, near_arcs, body = {tone: [] for tone in range(5)}, {tone: [] for tone in range(5)}, []
    if there > 0.03 and len(levels) > 2:
        left = [(middle(high) - wide(high), foot - 176 * high) for high in levels]
        right = [(middle(high) + wide(high), foot - 176 * high) for high in levels]
        body = painted(wind[0], left + right[::-1]) + painted(wind[1], [(x + 0.30 * (b - x), y) for (x, y), (b, _) in zip(left, right)] + [(x - 0.14 * (x - a), y) for (x, y), (a, _) in zip(right, left)][::-1])
        for number, high in enumerate(levels):
            for piece in range(3):
                chance = random.Random(31 * number + piece)
                start = chance.uniform(0, 2 * math.pi) + 2 * math.pi * t * (7.5 - 3.5 * high)
                long, x, y, size = chance.uniform(0.7, 1.9), middle(high), foot - 176 * high, wide(high) * chance.uniform(0.94, 1.07)
                arc, near = [], None
                for step in range(13):
                    a = start + long * step / 12
                    side = math.sin(a) > 0
                    if near is not None and side != near and len(arc) > 2:
                        (near_arcs if near else far_arcs)[(number + piece) % 3 + (2 if near else 0)].append(arc)
                        arc = []
                    near = side
                    arc.append((x + size * math.cos(a), y + 0.20 * size * math.sin(a)))
                if len(arc) > 2:
                    (near_arcs if near else far_arcs)[(number + piece) % 3 + (2 if near else 0)].append(arc)

    def arcs(groups):
        out = []
        for tone, shapes in groups.items():
            if shapes:
                out += painted(wind[tone], *[ribbon(arc, [0.3 + (1.5 + 0.9 * (tone % 2)) * math.sin(math.pi * (step + 0.5) / len(arc)) for step in range(len(arc))]) for arc in shapes])
        return out

    out = layer("dark of the ground", painted(wind[0], ellipse(middle(0), foot + 1, 46 * there, 10 * there, 28)) if there > 0.05 else [], 150)
    out += layer("far arcs", arcs(far_arcs), 200 * there) + layer("funnel", body, 120 * there)
    far_bits, near_bits = [], []
    for number in range(22):
        chance = random.Random(number + 400)
        high = (chance.random() + 0.9 * t) % 1.0
        if there < 0.3 or high < 1 - reach:
            continue
        a = 2 * math.pi * (t * (5.0 - 2.4 * high) + chance.random())
        size = wide(high) * chance.uniform(1.0, 1.28)
        x, y = middle(high) + size * math.cos(a), foot - 176 * high + 0.20 * size * math.sin(a)
        grain, turn = chance.uniform(2.0, 4.6) * there, 11 * t + number
        if bits == "stone":
            shape = put(stone(number, 6, 0.3), x, y, grain, turn)
        elif bits == "ember":
            shape = spark(x, y, grain * 0.9)
        elif bits == "drop":
            shape = put(((0, -1.6), (0.9, 0.2), (0, 1.0), (-0.9, 0.2)), x, y, grain, a)
        else:
            shape = put(((-1.9, 0), (-0.4, -0.8), (1.1, -0.6), (2.0, 0), (1.1, 0.6), (-0.4, 0.8)), x, y, grain, turn)
        (near_bits if math.sin(a) > 0 else far_bits).append(shape)
    out += layer("far things", painted(dust[0], *far_bits) if far_bits else [], 230)
    out += layer("near arcs", arcs(near_arcs), 245 * there)
    out += layer("near things", painted(dust[2] if bits != "ember" else wind[4], *near_bits) if near_bits else [], outline=dust[0] if near_bits and bits == "stone" else None)
    cloud = []
    for number in range(15):
        a = 2 * math.pi * number / 15 + 9 * t
        cloud.append((middle(0) + (20 + 22 * ((number * 0.618) % 1)) * math.cos(a), foot - 3 + 6 * math.sin(a) - 7 * ((number * 0.37 + 2.2 * t) % 1), (5 + 6 * ((number * 0.37 + 2.2 * t) % 1)) * there))
    out += layer("dust", puffs(cloud, dust), 205 * there)
    sky = [(middle(1) + 74 * there * math.cos(2 * math.pi * number / 13 + 2 * t), top - 2 + 7 * math.sin(2 * math.pi * number / 13 + 2 * t), (13 + 4 * math.sin(3 * number)) * there) for number in range(13)]
    return out + layer("cloud", puffs(sky, wind[:4]), 235 * there)


CURSE = ("12081c", "3c1450", "7a2a94", "c45ae0", "ffd0ff")


def skull(x, y, size, tones, jaw=0.0, glow="ffffff"):
    """A skull from the front. `jaw` is how far its mouth is open."""
    def at(*shape):
        return put(shape, x, y, size)

    low = at((-6.5, 7 + 5 * jaw), (-7.5, 10 + 6 * jaw), (-4, 15 + 7 * jaw), (4, 15 + 7 * jaw), (7.5, 10 + 6 * jaw), (6.5, 7 + 5 * jaw))
    top = at(*curve([(0, -14), (9, -12), (13.5, -4), (12, 4), (7.5, 7), (6.5, 11), (-6.5, 11), (-7.5, 7), (-12, 4), (-13.5, -4), (-9, -12), (0, -14)], 4))
    out = painted(tones[1], low) + painted(tones[3], *[line(at((a, 9 + 5 * jaw), (a, 11.5 + 5.5 * jaw))) for a in (-4, -1.4, 1.4, 4)])
    out += painted(tones[0], at((-6, 8), (6, 8), (5, 11 + 5 * jaw), (-5, 11 + 5 * jaw))) if jaw > 0.1 else []
    out += painted(tones[2], top) + painted(tones[3], at(*curve([(-3, -12.5), (-9, -9), (-11.5, -3), (-7, -6), (-3, -12.5)], 3)))
    for side in (-1, 1):
        out += painted(tones[0], at(*[(side * (5 + 3.7 * math.cos(a)), 0.5 + 3.9 * math.sin(a)) for a in (step * math.pi / 7 for step in range(14))])) + painted(glow, ellipse(*at((side * 5, 1))[0], 1.5 * size, 1.5 * size, 8))
    return out + painted(tones[0], at((0, 3.5), (1.8, 7), (-1.8, 7)), *[line(at((a, 8.5), (a, 11))) for a in (-3.6, -1.2, 1.2, 3.6)])


def cursed(x, feet, t, ends, size=1.0):
    """He sees the mark, he holds his chest as the curse goes through him, and his hands go up at the end."""
    holds, fears = smooth(part(t, 0.22, 0.34)), smooth(part(t, ends - 0.13, ends - 0.03))
    pain = holds * (1 - fears)
    shakes = (0.3 + pain + fears) * 0.7 * math.sin(150 * t) * (t > 0.24)
    arms = turned(turned(HANGS, ((46, -95), (40, -72)), holds), ((110, 166), (110, 166)), fears)
    eyes, mouth = ("wide", "open") if fears > 0.4 else ("pain", "grit") if pain > 0.4 else ("wide", "frown") if t > 0.10 else ("open", "flat")
    return Avatar(x + shakes, feet, size, arms=arms, lean=0.13 * pain + 0.02 * math.sin(20 * t) * pain, sink=3 * holds + 7 * pain, bow=0.5 * pain - 0.5 * fears, eyes=eyes, mouth=mouth, thick=2.1)


def curse(t, frame, tones=CURSE, flame=("7a2a94", "c45ae0", "ffd0ff")):
    """A mark goes on a person. Three small flames count the time, and with the last of them the skull bites and the person is dust."""
    x, feet, ends = MIDDLE, GROUND + 6, 0.76
    comes = smooth(part(t, 0.0, 0.10))
    bite = part(t, ends - 0.02, ends + 0.07)
    gone = part(t, ends + 0.03, 1.0)
    under = layer("ring on the ground", drawn((tones[2], [ring(x, feet, 62 * smooth(part(t, 0.10, 0.30)), 15 * smooth(part(t, 0.10, 0.30)), 1.6)]), (tones[3], [put([(-3, 0), (0, -1.5), (3, 0), (0, 1.5)], x + 53 * math.cos(a), feet + 12.5 * math.sin(a), 1.2) for a in (2 * math.pi * step / 12 - 1.5 * t for step in range(12))] if t > 0.26 else [])) if t > 0.12 else [], 230 * (1 - part(t, 0.88, 1.0)))
    held, colored, heart, field, full = [], [], [], [], mixed(tones[2], tones[3], 0.5)
    if gone <= 0:
        # his own size is that of the picture, and thus his face keeps its whole pixels
        who = cursed(x, feet, t, ends, 0.90)
        spread = smooth(part(t, 0.24, ends - 0.06))
        chest = who.at(0, 86)
        # the curse goes from the chest to all ends of his lines, with a bright edge
        far = 108 * spread
        field = [(tones[4], ellipse(*chest, far + 4, far + 4, 40)), (full, ellipse(*chest, far, far, 40))] if spread > 0.02 else []
        sick = drawn(*((tone, [shape]) for tone, shape in field))
        head = math.hypot(chest[0] - who.on_head(0, 0)[0], chest[1] - who.on_head(0, 0)[1])
        if sick:
            shade = full if far > head else INK
            sick += who.face(shade, mixed(shade, "0c0b10", 0.85))
        if far > 46:
            # the forearms keep their edges over the color
            for arm in who.arms:
                sick += who.sticks(mixed(full, "0c0b10", 0.85), 1.0, arm[1:]) + who.sticks(full, 0.0, arm)
        held, colored = who.lines(), who.lines(INK, sick) if sick else []
        if spread > 0.02:
            heart = painted(tones[4], spark(*chest, 3 + 5 * spread * (0.6 + 0.4 * math.sin(40 * t))))
    figure = faded("player", held, smooth(t / 0.06), EDGE) + faded("player in color", colored, 1.0, EDGE) + body_color(0.52, *field) + layer("heart of the curse", heart)
    grains = []
    if gone > 0:
        chance = random.Random(5)
        last = cursed(x, feet, ends, ends)
        for number in range(190):
            px, py = on_lines(last, any_place(chance, number))
            high = min(1.0, (feet - py) / 132)
            # it comes apart from the top, and the wind takes it to the right
            age = max(0.0, gone - 0.34 * (1 - high)) * 1.5
            px, py = px + 90 * age * age * chance.uniform(0.5, 1.3) + 4 * math.sin(9 * age + number), py - 22 * age * chance.random() + 26 * age * age
            size = chance.uniform(1.8, 4.2) * (1 - part(age, 0.35, 1.0))
            if size > 0.4:
                grains.append((number % 4, put(((-1, 0.2), (0, -1), (1, -0.1), (0.2, 0.9)), px, py, size, number + 5 * age)))
    out = layer("dust of the person", sum((painted((tones[1], tones[2], full, tones[3])[tone], *[each for which, each in grains if which == tone]) for tone in range(4) if any(which == tone for which, _ in grains)), []))
    place = feet - 158 + 3 * math.sin(7 * t) + (26 * math.sin(math.pi * min(1.0, bite * 1.2)) if bite > 0 else 0)
    size = 1.25 * sprung(part(t, 0.02, 0.16)) * (1 + 0.55 * math.sin(math.pi * bite)) * (1 - smooth(part(t, 0.88, 0.98)))
    mark = []
    if size > 0.06:
        mark = skull(x, place, size, tones, max(0.12 * abs(math.sin(9 * t)), math.sin(math.pi * min(1.0, bite * 1.5)) if bite > 0 else 0.0), tones[4])
    out += layer("halo of the skull", painted(tones[2], ellipse(x, place, 34 * size, 32 * size, 30), ellipse(x, place, 26 * size, 25 * size, 30)) if size > 0.2 else [], 44, True)
    round_it = []
    if size > 0.3:
        for number in range(8):
            a = 2 * math.pi * number / 8 + 2.2 * t
            px, py = x + 32 * size * math.cos(a), place + 2 + 9 * size * math.sin(a)
            round_it.append(line([(px - 2, py - 3), (px + 2, py), (px - 2, py + 3)]) if number % 2 else line([(px, py - 3), (px, py + 3)]))
    out += layer("letters", painted(tones[3], *round_it) if round_it else [], 235) + layer("skull", mark, outline=EDGE if mark else None)
    fires = []
    for number in range(3):
        px, py, end = x + 42 * (number - 1), feet - 196 + 9 * abs(number - 1), (0.36, 0.55, 0.74)[number]
        life = smooth(part(t, 0.10 + 0.03 * number, 0.16 + 0.03 * number)) * (1 - part(t, end, end + 0.02))
        if life > 0.05:
            sway = 1.5 * math.sin(26 * t + number)
            for tone, big in zip(flame, (1.0, 0.68, 0.36)):
                fires += painted(tone, curve([(px, py + 7 * big), (px - 6 * big * life, py + 2), (px - 3.5 * big * life + sway * 0.4, py - 6 * big * life), (px + sway, py - 15 * big * life), (px + 4 * big * life + sway * 0.4, py - 5 * big * life), (px + 6 * big * life, py + 2), (px, py + 7 * big)], 4))
        elif end < t < end + 0.12:
            age = part(t, end, end + 0.12)
            fires += painted(tones[1], ribbon([(px + 3 * math.sin(4 * far + 20 * age), py - 4 - 22 * age * far) for far in (0, 0.3, 0.6, 1)], [1.6 * (1 - age) + 0.2] * 4))
    flash = 1 - part(t, ends + 0.02, ends + 0.12)
    out += layer("flames that count", fires)
    out += layer("bite", drawn((tones[3], [ring(x, feet - 90, 88 * (1 - flash) + 8, 96 * (1 - flash) + 8, 3.5 * flash + 0.3)]), (tones[4], [spark(x, feet - 96, 46 * flash)])) if t > ends + 0.02 and flash > 0.03 else [], 235)

    def smaller(px, py):
        """All of it has room in the picture."""
        return x + (px - x) * 0.90, feet + (py - feet) * 0.90

    return moved(under, smaller) + figure + moved(out, smaller)


CALL = ("1c0606", "5c0e10", "b01e18", "f05a20", "ffd070")
HIDE = ("200a10", "4a1420", "7e2430", "b4443e", "e88a60")


def demon(x, y, size, wings, mouth, tones, glow):
    """The upper body of a demon with horns. `wings` is how far its wings are open, and `mouth` how far its mouth is."""
    def at(shape):
        return put(shape, x, y, size)

    out = []
    for side in (-1, 1):
        open_now = 0.25 + 0.75 * wings

        def wing(*shape):
            return at([(side * (14 + (a - 14) * open_now), b + (1 - open_now) * 26) for a, b in shape])

        out += painted(EDGE, wing((12, -62), (40, -108), (64, -116), (98, -88), (92, -56), (80, -66), (72, -40), (58, -56), (48, -28), (36, -44), (16, -26)))
        out += painted(tones[1], wing((14, -60), (41, -105), (63, -113), (95, -87), (90, -61), (79, -70), (71, -46), (57, -60), (47, -34), (36, -48), (17, -30)))
        out += painted(tones[2], *[ribbon(wing((20, -58), (46, -98), (a, b)), [2.4 * size, 1.9 * size, 0.6 * size]) for a, b in ((92, -66), (72, -48), (48, -36))]) + painted(tones[3], ribbon(wing((16, -56), (42, -104), (64, -112)), [2.6 * size, 2.2 * size, 1.2 * size]))
        # the arm, with a hand of claws on the ground
        shoulder, elbow, hand = (27, -66), (43, -36), (34, -7)
        for wide, tone in ((1.25, EDGE), (1.0, tones[2])):
            out += painted(tone, at(ribbon([(side * a, b) for a, b in curve([shoulder, elbow, hand], 6)], [10 * wide, 10.5 * wide, 10 * wide, 9 * wide, 8.5 * wide, 8 * wide, 7.4 * wide, 7 * wide, 7 * wide, 7 * wide, 7 * wide, 6.6 * wide, 6 * wide])))
        out += painted(tones[3], at(ribbon([(side * a, b) for a, b in ((22, -64), (37, -40), (31, -14))], [3, 3, 1.5])))
        out += painted(tones[4], *[at([(side * (28 + 5 * k), -7), (side * (30.5 + 5 * k), -7), (side * (28 + 5.4 * k), 3)]) for k in range(-1, 4)])
    body = both_sides(curve([(0, -84), (14, -80), (32, -74), (34, -58), (26, -38), (20, -20), (24, 6), (0, 8)], 4), 0)
    out += painted(EDGE, at([(a * 1.07, b * 1.02 - 1) for a, b in body])) + painted(tones[2], at(body)) + painted(tones[1], at([(4, -80), (32, -74), (34, -58), (26, -38), (20, -20), (24, 6), (6, 8), (10, -30)]))
    out += painted(tones[3], at(curve([(-4, -66), (-16, -66), (-24, -56), (-14, -48), (-4, -50), (-4, -66)], 4)), at(curve([(4, -66), (14, -66), (20, -58), (12, -49), (4, -51), (4, -66)], 4)))
    out += painted(tones[1], *[at(line([(-12, b), (0, b + 2), (12, b)])) for b in (-38, -30, -22)]) + painted(glow[1], at(ribbon([(0, -60), (0, -14)], (1.2, 0.5))))
    head = both_sides(curve([(0, -116), (9, -114), (14, -104), (12, -92), (6, -82 + 5 * mouth), (0, -79 + 6 * mouth)], 4), 0)
    for side in (-1, 1):
        horn = curve([(side * 9, -110), (side * 24, -118), (side * 30, -132), (side * 24, -146), (side * 23, -131), (side * 17, -124), (side * 5, -115)], 4)
        out += painted(EDGE, at([(a * 1.05, b - 0.6) for a, b in horn])) + painted("cabf9a", at(horn)) + painted("8a8064", *[at(line([(side * a, b), (side * c, d)])) for a, b, c, d in ((20, -118, 15, -123), (27, -125, 21, -128), (29, -134, 23, -135))])
        out += painted(tones[1], at([(side * 12, -104), (side * 25, -111), (side * 13, -96)]))
    out += painted(EDGE, at([(a * 1.10, (b + 98) * 1.07 - 98) for a, b in head])) + painted(tones[2], at(head)) + painted(tones[1], at([(3, -116), (9, -114), (14, -104), (12, -92), (6, -82), (2, -80), (5, -100)]))
    for side in (-1, 1):
        out += painted(EDGE, at([(side * 1.5, -99), (side * 11, -105), (side * 10, -97), (side * 4, -95.5)])) + painted(glow[1], at([(side * 3, -98.5), (side * 9.5, -102.5), (side * 8.6, -98), (side * 4.4, -96.8)])) + painted(glow[2], at([(side * 5, -98.6), (side * 8, -100.4), (side * 7.4, -98.2)]))
    jaw = 10 * mouth
    out += painted(EDGE, at([(-7, -91), (7, -91), (5.5, -86 + jaw), (-5.5, -86 + jaw)])) + (painted(glow[1], at([(-4, -87), (4, -87), (3, -86 + jaw * 0.8), (-3, -86 + jaw * 0.8)])) if mouth > 0.2 else [])
    return out + painted("f2ebd0", *[at([(a, -91.5), (a + 2.4, -91.5), (a + 1.2, -88 + 0.5 * abs(a))]) for a in (-6.4, -3.6, 1.2, 4.0)])


def summoning(t, frame, tones=CALL, hide=HIDE):
    """A circle draws itself on the ground, five candles burn, and a demon comes up out of it and cries out."""
    x, y = MIDDLE, GROUND
    drawn_to, fade = smooth(part(t, 0.02, 0.24)), 1 - smooth(part(t, 0.90, 1.0))
    wide, flat = 92, 25
    out, points = [], [(x + wide * 0.90 * math.cos(-math.pi / 2 + 2 * math.pi * 2 * step / 5), y + flat * 0.90 * math.sin(-math.pi / 2 + 2 * math.pi * 2 * step / 5)) for step in range(6)]
    lines = []
    if drawn_to > 0.02:
        lines = [ring(x, y, wide, flat, 1.9, -math.pi / 2, -math.pi / 2 + 2 * math.pi * drawn_to), ring(x, y, wide * 0.90, flat * 0.90, 0.8, math.pi / 2, math.pi / 2 + 2 * math.pi * drawn_to)]
        for step in range(5):
            share = part(part(t, 0.10, 0.28), step / 5, (step + 1) / 5)
            if share > 0.02:
                (ax, ay), (bx, by) = points[step], points[step + 1]
                lines.append(ribbon([(ax, ay), (ax + (bx - ax) * share, ay + (by - ay) * share)], (1.2, 1.2)))
    hot = part(t, 0.24, 0.34)
    out += layer("floor", painted(tones[0], ellipse(x, y, wide * 0.9 * hot, flat * 0.9 * hot, 36)) + painted(tones[1], ellipse(x, y, wide * 0.5 * hot, flat * 0.5 * hot, 32)) if hot > 0.05 else [], 215 * fade)
    out += layer("circle", painted(tones[3] if hot < 0.5 or math.sin(30 * t) < 0.4 else tones[4], *lines) if lines else [], 245 * fade)
    candles_far, candles_near = [], []
    for step in range(5):
        a = -math.pi / 2 + 2 * math.pi * step / 5
        cx, cy, lit = x + (wide + 9) * math.cos(a), y + (flat + 4) * math.sin(a), smooth(part(t, 0.05 + 0.035 * step, 0.09 + 0.035 * step))
        if lit < 0.05:
            continue
        sway = 1.3 * math.sin(23 * t + 2 * step)
        one = painted(EDGE, [(cx - 4.4, cy + 2), (cx - 4.2, cy - 15 * lit), (cx + 4.2, cy - 15 * lit), (cx + 4.4, cy + 2)]) + painted("d8ccb0", [(cx - 3.3, cy + 1), (cx - 3.2, cy - 14 * lit), (cx + 3.2, cy - 14 * lit), (cx + 3.3, cy + 1)]) + painted("a3967a", [(cx + 0.8, cy + 1), (cx + 0.8, cy - 14 * lit), (cx + 3.2, cy - 14 * lit), (cx + 3.3, cy + 1)])
        for tone, big in ((tones[2], 1.0), (tones[3], 0.7), (tones[4], 0.4)):
            one += painted(tone, [(cx - 3 * big, cy - 16 * lit), (cx - 2.2 * big + sway * 0.3, cy - 20 * lit), (cx + sway, cy - 16 - 11 * big * lit), (cx + 2.2 * big + sway * 0.3, cy - 20 * lit), (cx + 3 * big, cy - 16 * lit)])
        (candles_near if math.sin(a) > 0.1 else candles_far).append(one)
    out += layer("far candles", sum(candles_far, []), 255 * fade)
    light = smooth(part(t, 0.26, 0.36)) * (1 - smooth(part(t, 0.46, 0.62)))
    out += layer("light", painted(tones[3], [(x - 70 * light, y), (x - 84 * light, -6), (x + 84 * light, -6), (x + 70 * light, y)], [(x - 46 * light, y), (x - 56 * light, -6), (x + 56 * light, -6), (x + 46 * light, y)]) if light > 0.05 else [], 52, True)
    up = smooth(part(t, 0.32, 0.56)) - smooth(part(t, 0.86, 0.98)) * 1.05
    cry = smooth(part(t, 0.60, 0.65)) * (1 - smooth(part(t, 0.76, 0.82)))
    beast = []
    if up > 0.02:
        shake = 1.4 * math.sin(60 * t) * cry
        beast = ["select-box 0 0 240 %d" % int(y + 9)] + demon(x + shake, y + 8 + 158 * (1 - up), 1.02, smooth(part(t, 0.52, 0.64)) * (1 - smooth(part(t, 0.84, 0.90))), 0.12 + 0.88 * cry, hide, (tones[2], tones[3], tones[4])) + ["deselect-all"]
    out += layer("demon", beast)
    glow = [ring(x, y + 4, 60, 13, 3.0, 0.1 * math.pi, 0.9 * math.pi)] if 0.02 < up < 0.99 else []
    out += layer("edge of the hole", painted(tones[3], *glow) if glow else [], 230)
    waves = []
    for number in range(4):
        age = part(t, 0.61 + 0.04 * number, 0.75 + 0.04 * number)
        if 0 < age < 1:
            waves.append(ring(x, y - 82, 18 + 120 * age, 14 + 100 * age, 2.6 * (1 - age) + 0.3))
    out += layer("cry", painted(tones[4], *waves) if waves else [], 200) + layer("near candles", sum(candles_near, []), 255 * fade)
    embers = []
    for number in range(26):
        life = (1.9 * t + number * 0.173) % 1.0
        embers.append(spark(x + 84 * math.sin(2.4 * number) * (1 - 0.3 * life) + 4 * math.sin(7 * life + number), y - 4 - 150 * life, (1.0 + 1.8 * ((number * 0.37) % 1)) * math.sin(math.pi * life)))
    return out + layer("embers", painted(tones[3], *embers) if t > 0.22 else [], 235 * fade)


LIFE = ("0e3a24", "1f8a54", "62c47e", "b8f0b0", "fffbe0")
PETAL = ("8a2a5a", "d85a8c", "f8a0bc", "ffdce6")


def healing_lotus(t, frame, life=LIFE, petal=PETAL):
    """A lotus opens under a person. Rings of light go out from it, and light fills the person from the feet up."""
    x, y = MIDDLE, GROUND + 4
    opened, fade = smooth(part(t, 0.02, 0.30)), 1 - smooth(part(t, 0.86, 1.0))
    closes = smooth(part(t, 0.84, 0.98))
    opened *= 1 - closes
    waves = []
    for number in range(4):
        age = part(t, 0.22 + 0.15 * number, 0.52 + 0.15 * number)
        if 0 < age < 1:
            waves += [(age, ring(x, y, 24 + 92 * age, 6 + 25 * age, 2.6 * (1 - age) + 0.4))]
    out = layer("rings", drawn((life[2], [shape for age, shape in waves if age > 0.45]), (life[3], [shape for age, shape in waves if age <= 0.45])) if waves else [], 215 * fade)
    far, near = [], []
    for row, (count, long, wide, high, shift) in enumerate(((12, 74, 15, 22, 0.0), (9, 54, 14, 34, 0.35), (7, 34, 11, 40, 0.1))):
        late = smooth(part(t, 0.02 + 0.05 * (2 - row), 0.24 + 0.05 * (2 - row))) * (1 - closes)
        if late < 0.02:
            continue
        for step in range(count):
            a = 2 * math.pi * step / count + shift
            # a closed leaf stands up, and an open one lies down
            out_to, up_to = long * (0.20 + 0.80 * late) * smooth(t / 0.08), high * (1.5 - 0.9 * late) * smooth(t / 0.08)
            tip = (x + out_to * math.cos(a), y + 0.34 * out_to * math.sin(a) - up_to * 0.62)
            side = (-math.sin(a), 0.34 * math.cos(a))
            middle = (x + 0.58 * out_to * math.cos(a), y + 0.34 * 0.58 * out_to * math.sin(a) - up_to * 0.16)
            half = wide * (0.55 + 0.45 * late) * smooth(t / 0.08)
            shape = curve([(x, y), (middle[0] + side[0] * half, middle[1] + side[1] * half), tip, (middle[0] - side[0] * half, middle[1] - side[1] * half), (x, y)], 5)
            inner = [(middle[0] + (px - middle[0]) * 0.66, middle[1] + (py - middle[1]) * 0.66 - 1) for px, py in shape]
            one = painted(petal[0], shape) + painted(petal[1], [(middle[0] + (px - middle[0]) * 0.88, middle[1] + (py - middle[1]) * 0.88) for px, py in shape]) + painted(petal[2], inner) + painted(petal[3], line([(middle[0] + (tip[0] - middle[0]) * 0.1, middle[1] + (tip[1] - middle[1]) * 0.1), (middle[0] + (tip[0] - middle[0]) * 0.8, middle[1] + (tip[1] - middle[1]) * 0.8)]))
            (near if math.sin(a) > 0.05 else far).append((math.sin(a) + 2 * row * (1 if math.sin(a) <= 0.05 else -1), one))
    out += layer("far leaves", sum((one for _, one in sorted(far, key=lambda each: each[0])), []), 255 * fade)
    beam = smooth(part(t, 0.20, 0.40)) * (1 - smooth(part(t, 0.74, 0.90)))
    out += layer("light", painted(life[2], [(x - 34, y), (x - 44 * beam, y - 216 * beam), (x + 44 * beam, y - 216 * beam), (x + 34, y)], [(x - 22, y), (x - 28 * beam, y - 216 * beam), (x + 28 * beam, y - 216 * beam), (x + 22, y)]) if beam > 0.05 else [], 40, True)
    # he is hurt and bent, and he comes up straight as the light goes up in him
    filled = y - 2 - 142 * smooth(part(t, 0.26, 0.66))
    heals, rests = smooth(part(t, 0.34, 0.64)), smooth(part(t, 0.72, 0.85))
    there, breath = smooth(part(t, 0.0, 0.10)) * fade, math.sin(14 * t)
    arms = turned(turned(((42, -52), (27, 14 + 3 * breath)), ((50 + 2 * breath, 104 + 4 * breath),) * 2, heals), HANGS, rests)
    eyes, mouth = ("open", "smile") if rests > 0.5 else ("shut", "smile") if heals > 0.5 else ("pain", "frown")
    who = Avatar(x, y - 2, 1.0, arms=arms, lean=0.13 * (1 - heals), sink=(8 - breath) * (1 - heals), bow=0.7 * (1 - heals) - 0.4 * heals * (1 - rests), eyes=eyes, mouth=mouth, thick=2.1)
    # he is white as he comes and as he goes, and he has a color only while all of him is there
    worn = smooth(part(t, 0.10, 0.16)) * (1 - rests)
    dull, whole = mixed(INK, "8a90a2", worn), mixed(life[3], INK, rests)
    light, field = [], [(dull, [(-2, -2), (SIDE + 2, -2), (SIDE + 2, SIDE + 2), (-2, SIDE + 2)])]
    if filled < y - 4:
        for tone, edge in ((life[2], filled - 5), (life[4], filled), (whole, filled + 5)):
            field.append((tone, [(-2, SIDE + 2), (SIDE + 2, SIDE + 2), (SIDE + 2, edge), (-2, edge)]))
        light = drawn(*((tone, [shape]) for tone, shape in field[1:]))
        face = whole if filled < who.on_head(0, 0)[1] else dull
        light += who.face(face, mixed(face, "0c0b10", 0.85))
    thigh = tuple((who.legs[0][0][k] + who.legs[0][1][k]) / 2 for k in (0, 1))
    cuts = [put([(-7, 0), (0, -1.7), (7, 0), (0, 1.9)], *place, 1, turn) for place, turn in ((who.at(0, 86), 0.6), (who.at(0, 68), -0.5), (thigh, 0.3)) if place[1] < filled]
    out += faded("player", who.lines(), there, "0c1a14") + faded("player in color", who.lines(dull, light), float(worn > 0.01), "0c1a14") + body_color(0.55 * min(1.0, 1.6 * worn), *field) + layer("cuts", painted("c83040", *cuts) if cuts else [], 255 * there)
    out += layer("near leaves", sum((one for _, one in sorted(near, key=lambda each: each[0])), []), 255 * fade)
    crosses, motes = [], []
    for number in range(20):
        age = (1.5 * t + number * 0.177) % 1.0
        px, py, size = x + 62 * math.sin(2.4 * number) * (1 - 0.35 * age) + 5 * math.sin(6 * age + number), y - 10 - 150 * age, math.sin(math.pi * age) * min(1.0, opened * 1.4)
        if size < 0.15:
            continue
        if number % 3 == 0:
            s = 5.4 * size
            crosses.append([(px - s / 3, py - s), (px + s / 3, py - s), (px + s / 3, py - s / 3), (px + s, py - s / 3), (px + s, py + s / 3), (px + s / 3, py + s / 3), (px + s / 3, py + s), (px - s / 3, py + s), (px - s / 3, py + s / 3), (px - s, py + s / 3), (px - s, py - s / 3), (px - s / 3, py - s / 3)])
        else:
            motes.append(spark(px, py, 2.3 * size))
    return out + layer("motes", painted(life[3], *motes) if motes else [], 235) + layer("signs of life", painted(life[4], *crosses) if crosses else [], outline=life[1] if crosses else None)


BREATH = ("5a1208", "b8300c", "f0701a", "ffb838", "fff2b0")


def dragon_breath(t, frame, hot=BREATH, scales=("2a0c0c", "6e1c14", "b03420", "e07038")):
    """The head of a dragon comes out of the air, takes a breath, and breathes out to the right."""
    there = smooth(part(t, 0.0, 0.16)) * (1 - smooth(part(t, 0.86, 1.0)))
    takes, gives = smooth(part(t, 0.16, 0.34)) * (1 - smooth(part(t, 0.34, 0.38))), smooth(part(t, 0.36, 0.42)) * (1 - smooth(part(t, 0.78, 0.88)))
    mouth = 0.10 + 0.22 * takes + 0.90 * gives
    back = -9 * takes + 7 * smooth(part(t, 0.36, 0.41)) * (1 - part(t, 0.41, 0.7)) + (1.5 * math.sin(50 * t) if gives > 0.3 else 0)
    x, y = 62 + back - 40 * (1 - there), 106 - 3 * takes

    def up(shape):
        """A place of the upper part of the head, which turns up as the mouth opens."""
        return put([(a + 6, b) for a, b in shape], x - 6, y, 1.0, -0.20 * mouth)

    def low(shape):
        return put([(a + 14, b - 8) for a, b in shape], x - 14, y + 8, 1.0, 0.44 * mouth)

    head = []
    if there > 0.03:
        neck = curve([(-74, 62), (-52, 40), (-30, 16), (-16, -8), (8, 6), (-4, 28), (-26, 52), (-44, 80), (-74, 62)], 5)
        head += painted(EDGE, put([(a, b) for a, b in neck], x - 1, y, 1.05)) + painted(scales[2], put(neck, x, y)) + painted(scales[1], put([(-44, 78), (-26, 50), (-4, 26), (4, 10), (-12, 14), (-34, 42), (-56, 70)], x, y))
        head += painted(scales[1], *[put([(-60 + 9 * k, 46 - 9.5 * k), (-66 + 9 * k, 30 - 9.5 * k), (-50 + 9 * k, 38 - 9.5 * k)], x, y) for k in range(5)])
        jaw = [(-14, 8), (0, 17), (22, 20), (48, 16), (62, 9), (60, 5), (40, 8), (20, 8), (4, 4)]
        head += painted(EDGE, low([(a + (1.5 if a > 0 else -1.5), b + (1.6 if b > 9 else -1.2)) for a, b in jaw])) + painted(scales[1], low(jaw)) + painted(scales[2], low([(-8, 9), (4, 14), (24, 16), (46, 12), (40, 9), (20, 9)]))
        head += painted("f2ebd0", *[low([(12 + 10 * k, 8.5), (16.5 + 10 * k, 8.5), (15 + 10 * k, 1.0)]) for k in range(5)])
        if mouth > 0.2:
            head += painted(hot[1], [up([(6, 6)])[0], up([(54, 2)])[0], low([(54, 7)])[0], low([(6, 8)])[0]]) + painted(hot[3], [up([(8, 6)])[0], up([(36, 4)])[0], low([(36, 8)])[0], low([(8, 8)])[0]])
        for a, b in (((-16, -14), 1.0), ((-8, -20), 1.25)):
            horn = [(a[0], a[1] + 7), (a[0] - 18 * b, a[1] - 6 * b), (a[0] - 40 * b, a[1] - 9 * b), (a[0] - 20 * b, a[1] - 15 * b), (a[0] + 4, a[1] - 4)]
            head += painted(EDGE, up(put(horn, 0, 0))) + painted("cabf9a", up([(p * 0.95 - 0.6, q * 0.95) for p, q in horn])) + painted("8a8064", up([(horn[0][0], horn[0][1] - 2), (horn[1][0], horn[1][1] - 1), (horn[2][0] + 6, horn[2][1]), (horn[1][0], horn[1][1] - 4)]))
        skull_of = curve([(-22, 4), (-24, -10), (-10, -24), (8, -24), (20, -15), (38, -13), (52, -15), (64, -8), (66, 0), (56, 4), (30, 5), (8, 8), (-10, 10), (-22, 4)], 4)
        head += painted(EDGE, up([(a * 1.045 - 1, b * 1.10) for a, b in skull_of])) + painted(scales[2], up(skull_of)) + painted(scales[3], up(curve([(-10, -20), (6, -21), (20, -12), (38, -10), (52, -12), (36, -6), (16, -6), (0, -12), (-10, -20)], 4)))
        head += painted(scales[1], up([(-20, 4), (-10, 9), (8, 7), (30, 4), (56, 3), (60, 0), (30, 0), (6, 2), (-10, 2)])) + painted(scales[0], up(ellipse(56, -8, 2.6, 1.7, 8)), up([(4, -13), (20, -8), (18, -3), (6, -6)]))
        head += painted(hot[4], up([(7, -11), (17, -7.5), (15, -4.5), (8, -7)])) + painted(EDGE, up([(11, -10), (13, -9), (13, -5.4), (11, -6.4)])) + painted("f2ebd0", *[up([(14 + 9.5 * k, 4.6 - 0.4 * k), (18.5 + 9.5 * k, 4.2 - 0.4 * k), (17 + 9.5 * k, 12.5 - 0.4 * k)]) for k in range(5)])
        head += painted(scales[3], *[up(line([(-14 + 5 * k, -3 + (k % 2) * 4), (-11 + 5 * k, 0 + (k % 2) * 4), (-14 + 5 * k, 2 + (k % 2) * 4)])) for k in range(4)])
    gape = [(up([(50, 3)])[0][k] + low([(50, 8)])[0][k]) / 2 for k in (0, 1)]
    flood = {tone: [] for tone in range(5)}
    start, chance = 0.37, random.Random(8)
    for number in range(150):
        born, quick, aside, size = start + 0.43 * number / 150, chance.uniform(0.85, 1.15), chance.uniform(-1, 1), chance.uniform(0.7, 1.2)
        age = (t - born) / 0.17
        if not 0 < age < 1:
            continue
        way = 206 * (1 - (1 - age) ** 1.5) * quick
        px, py = gape[0] - 6 + way, gape[1] + aside * (3 + 0.34 * way) + 0.05 * way - 14 * age * age
        flood[min(4, int(4.9 * (1 - age) + 0.9 * (1 - abs(aside)) * (1 - age)))].append((px, py, (5 + 17 * age ** 0.7) * size * (1 - smooth((age - 0.62) / 0.38))))
    fire = []
    for tone in range(5):
        fire += painted(hot[max(0, tone - 1)], *[ellipse(a, b, s * 1.14 + 1, s * 1.14 + 1, 14) for a, b, s in flood[tone] if s > 0.8]) if any(s > 0.8 for _, _, s in flood[tone]) else []
    for tone in range(5):
        fire += painted(hot[tone], *[ellipse(a - 0.1 * s, b - 0.15 * s, s * 0.86, s * 0.86, 14) for a, b, s in flood[tone] if s > 0.8]) if any(s > 0.8 for _, _, s in flood[tone]) else []
    drawn_in = []
    if takes > 0.05:
        for number in range(18):
            age = (5 * t + number * 0.21) % 1.0
            far, a = 120 * (1 - age) ** 1.4 + 6, -0.75 + 1.5 * ((number * 0.618) % 1)
            drawn_in.append(ribbon([(gape[0] + far * math.cos(a), gape[1] + far * math.sin(a)), (gape[0] + (far + 13) * math.cos(a), gape[1] + (far + 13) * math.sin(a))], (1.9 * takes * age + 0.3, 0.3)))
    out = layer("glow", painted(hot[2], ellipse(gape[0] + 70 * gives, gape[1], 110 * gives, 66 * gives, 34), ellipse(gape[0] + 50 * gives, gape[1], 78 * gives, 44 * gives, 34)) if gives > 0.1 else [], 30, True)
    out += layer("breath that comes in", painted(hot[3], *drawn_in) if drawn_in else [], 220)
    out += layer("head", head, 255 * there) + layer("fire", fire)
    sparks = [spark(px, py, 2.6 * (1 - part(age, 0.1, 0.6)) + 0.3) for px, py, age, _ in thrown(random.Random(4), (t - 0.42) * 1.6, 0.0, 30, (110, 260), 190.0, 1.2, gape[0] + 104, gape[1] + 14)] if 0.42 < t < 0.95 else []
    out += layer("sparks", painted(hot[3], *sparks) if sparks else [], 235)
    # the fire has room at the right
    return moved(out, lambda px, py: (px * 0.80, 122 + (py - 112) * 0.80))


TRAP = ("2c1604", "8a4a10", "e89020", "ffd460", "fffbe0")


def rune_trap(t, frame, tones=TRAP):
    """A sign goes into the ground and hides. A stone rolls over it, and the sign throws the stone into the sky."""
    x, y, hit = MIDDLE, GROUND + 2, 0.56
    made, hides = smooth(part(t, 0.02, 0.22)), smooth(part(t, 0.24, 0.34))
    after = part(t, hit, 1.0)
    shown = (made * (1 - 0.86 * hides)) if t < hit else 1 - part(after, 0.45, 0.95)
    lines = []
    if made > 0.02:
        wide, flat = 62, 17
        lines = [ring(x, y, wide, flat, 1.9, 0, 2 * math.pi * made), ring(x, y, wide * 0.78, flat * 0.78, 1.0, math.pi, math.pi + 2 * math.pi * made)]
        sign = [(-22, 7), (0, -11), (22, 7), (-14, -2), (14, -2)]
        for step in range(4):
            share = part(part(t, 0.08, 0.22), step / 4, (step + 1) / 4)
            if share > 0.02:
                (ax, ay), (bx, by) = sign[step], sign[step + 1]
                lines.append(ribbon([(x + ax, y + ay), (x + ax + (bx - ax) * share, y + ay + (by - ay) * share)], (1.6, 1.6)))
        lines += [put([(-2.6, 0), (0, -1.5), (2.6, 0), (0, 1.5)], x + wide * 0.89 * math.cos(a), y + flat * 0.89 * math.sin(a), 1.1) for a in (2 * math.pi * step / 10 for step in range(int(10 * made)))]
    out = layer("sign", painted(tones[4] if 0 <= after < 0.14 and t >= hit else tones[2] if t < 0.24 else tones[1] if t < hit else tones[3], *lines) if lines and shown > 0.03 else [], 250 * shown)
    rolls = part(t, 0.34, hit)
    size, wait = 15, t < hit
    if wait:
        sx, sy, turn = 262 - (262 - x) * rolls, y - 13 - 3 * abs(math.sin(9 * rolls)), -(262 - x) * rolls / size
    else:
        age = (t - hit) * 2.3
        sx, sy, turn = x - 26 * age, y - 13 - 330 * age + 330 * age * age, 14 * age
    pillar = smooth(part(after, 0.0, 0.06)) * (1 - smooth(part(after, 0.24, 0.62))) if t >= hit else 0.0
    wall = []
    if pillar > 0.02:
        for wide, tone in ((56, tones[1]), (46, tones[2]), (32, tones[3]), (16, tones[4])):
            half, high = wide * (0.35 + 0.65 * pillar), 190 * smooth(part(after, 0.0, 0.10))
            edge = [(x + side * half * (1 - 0.05 * k + 0.06 * math.sin(3 * k + 40 * t)), y + 3 - high * k / 7) for side, steps in ((-1, range(8)), (1, range(7, -1, -1))) for k in steps]
            wall += painted(tone, edge + [(x, y + 8)])
    out += layer("light", wall, 205 * min(1.0, pillar * 1.5))
    rock = []
    if t > 0.33 and sy > -30 and sy < y + 10:
        shape = stone(3, 10, 0.14)
        rock = shaded(painted("6c565a", put(shape, sx, sy, size, turn)), painted("9a8280", put(shape, sx - 4, sy - 5, size * 0.66, turn)) + painted("43343a", *[put(ellipse(a, b, r, r * 0.8, 10), sx, sy, 1, turn) for a, b, r in ((-5, 5, 3.2), (6, -3, 2.6), (3, 8, 2))]) + (painted(tones[3], [(sx - 20, sy + 9), (sx + 20, sy + 9), (sx + 20, sy + 18), (sx - 20, sy + 18)]) if not wait else []))
    out += layer("stone", rock, outline=EDGE if rock else None)
    bars = []
    if t >= hit:
        for step in range(10):
            a, late = 2 * math.pi * step / 10, 0.02 * (step % 3)
            high = 84 * sprung(part(after, late, late + 0.16)) * (1 - smooth(part(after, 0.34, 0.60)))
            bx, by = x + 62 * math.cos(a), y + 17 * math.sin(a)
            if high > 3:
                bars.append([(bx - 3, by), (bx - 2, by - high * 0.8), (bx, by - high), (bx + 2, by - high * 0.8), (bx + 3, by)])
    out += layer("spears of light", drawn((tones[2], bars), (tones[4], [[(px + (bar[2][0] - px) * 0.5, py) for px, py in bar] for bar in bars])) if bars else [], 240)
    waves = [ring(x, y, 62 + 70 * smooth(part(after, 0, 0.26)), 17 + 19 * smooth(part(after, 0, 0.26)), 3 * (1 - part(after, 0, 0.26)) + 0.3)] if t >= hit and after < 0.26 else []
    bits = [put(stone(n, 5, 0.3), px, py, 1.6 + 1.7 * (n % 3), 9 * age) for px, py, age, n in thrown(random.Random(6), (t - hit) * 1.9, 0.0, 24, (130, 330), 620.0, 0.9, x, y)] if t >= hit else []
    out += layer("wave", painted(tones[3], *waves) if waves else [], 230) + layer("pieces of the ground", painted("86603e", *bits) if bits else [], outline="2e1e14" if bits else None)
    glints = [spark(x + 58 * math.cos(2.4 * n), y + 15 * math.sin(2.4 * n) - 30 * ((3 * t + 0.3 * n) % 1), 2.6 * math.sin(math.pi * ((3 * t + 0.3 * n) % 1)) + 0.2) for n in range(10)] if t < 0.30 else []
    return out + layer("glints", painted(tones[4], *glints) if glints else [], 220 * (1 - hides))


JUMP = ("0c2a4a", "1f6ac0", "58b4ff", "b8e8ff", "ffffff")


# when the feet begin to go, the time from the feet to the head, and the time of the flight of one piece
LEAVES, CLIMBS, FLIES = 0.15, 0.17, 0.27
COLUMN = 3


def ragged(aside):
    """How much later a narrow column of the body goes than the one at its middle. The edge of a body that comes apart is thus not a line."""
    return 0.050 * (random.Random(int(aside // COLUMN) * 31 + 7).random() - 0.5)


def jumper(where, feet, t, first):
    """The stick figure at a moment of the jump. He bends back, and the jump pulls him forward with his arms out.

    Where he comes out, he goes on a little, and his arms come down.
    """
    if first:
        back, pull = smooth(part(t, 0.03, 0.13)), part(t, 0.12, LEAVES + CLIMBS + 0.02) ** 2
        lean, sink, out = 0.11 * pull - 0.06 * back * (1 - pull), 8 * back * (1 - pull), 0.45 * back + 0.55 * pull
        eyes, mouth = ("shut", "flat") if back > 0.5 else ("open", "flat")
    else:
        rest = part(t, LEAVES + FLIES, 0.92)
        swing = math.exp(-4.2 * rest) * (1 - rest)
        lean, sink, out = 0.10 * swing * math.cos(7.5 * rest), 7 * math.sin(math.pi * part(rest, 0.25, 0.85)), 1 - smooth(part(rest, 0.20, 0.85))
        eyes, mouth = ("open", "smile") if rest > 0.62 else ("shut", "flat")
    arm = (26 + 46 * out, 14 + 82 * out)
    return Avatar(where, feet, 1.0, arms=(arm, arm), lean=lean, sink=sink, eyes=eyes, mouth=mouth, thick=2.1)


@functools.lru_cache(1)
def pieces(here, there, feet, count=330):
    """The pieces of light: where each begins and ends, when it goes, its grain, and its height in the stream."""
    chance, out = random.Random(13), []
    for number in range(count):
        place = any_place(chance, number)
        leaves = LEAVES
        # the height of the place says when it goes, and the pose at that time says the height
        for _ in range(3):
            begin = on_lines(jumper(here, feet, leaves, True), place)
            leaves = LEAVES + CLIMBS * (feet + 2 - begin[1]) / 134 + ragged(begin[0] - here)
        out.append((begin, on_lines(jumper(there, feet, leaves + FLIES, False), place), leaves, chance.uniform(1.0, 2.1), chance.uniform(-1, 1)))
    return out


def between(lines, left, right):
    """The strokes that have a part from `left` to `right`, each with its color."""
    out, color = [], None
    for each in lines:
        words = each.split()
        if words[0] == "foreground-color":
            color = each
        elif words[0] == "use-tool":
            across = [int(word) for word in words[1::2]]
            if min(across) < right and max(across) >= left:
                out += [color, each] if color else [each]
                color = None
    return out


def blink(t, frame, tones=JUMP):
    """A person comes apart into light from the feet up. The light goes to the right as one stream, and each piece comes to its own place."""
    here, there, feet = 50, 190, GROUND + 4
    out = []
    for where, name, opens, closes in ((here, "first", 0.03, 0.44), (there, "second", 0.34, 0.86)):
        wide = 40 * smooth(part(t, opens, opens + 0.14)) * (1 - smooth(part(t, closes - 0.16, closes)))
        out += layer("%s ring" % name, drawn((tones[1], [ring(where, feet, wide, wide * 0.26, 1.8)]), (tones[2], [ring(where, feet, wide * 0.72, wide * 0.19, 0.9)])) if wide > 2 else [], 225)
    # he is at one of the two places alone, and thus one layer has him
    player, field = [], []
    for where, first in ((here, True), (there, False)):
        on = smooth(part(t, 0.0, 0.05)) if first else 1 - smooth(part(t, 0.95, 1.0))
        begin = LEAVES if first else LEAVES + FLIES
        gone_to = (t - begin) / CLIMBS
        whole = gone_to < -0.2 if first else gone_to > 1.2
        nothing = gone_to > 1.2 if first else gone_to < -0.2
        figure = []
        if not nothing and on > 0.01:
            who = jumper(where, feet, t, first)

            def cut(lines):
                """The lines on the part of the body that is there, column by column."""
                if whole:
                    return between(lines, 0, 240)
                kept = []
                for column in range(-16, 19):
                    aside = column * COLUMN
                    edge = feet + 2 - 134 * min(1.1, max(-0.1, gone_to - ragged(aside) / CLIMBS))
                    top, low = (0, int(edge)) if first else (int(edge), 240)
                    # a column that is not in the picture is no selection, and that would show all of him
                    if low > top and 0 <= where + aside < 240 - COLUMN and top < 239:
                        kept += ["select-box %d %d %d %d" % (where + aside, top, COLUMN, low - top)] + between(lines, where + aside, where + aside + COLUMN)
                return kept + ["deselect-all"] if kept else []

            # the light comes up in him before he goes, and it goes down in him after he comes
            bright = smooth(part(t, 0.06, LEAVES + 0.06)) if first else 1 - smooth(part(t, LEAVES + FLIES + CLIMBS * 0.7, 0.82))
            figure = cut(who.lines())
            if figure and on >= 0.01:
                player = faded("player", figure, on) + faded("player in color", cut(who.lines(mixed(INK, tones[2], bright))), float(bright > 0.02))
                field = body_color(0.9 * bright, (tones[2], [(-2, -2), (SIDE + 2, -2), (SIDE + 2, SIDE + 2), (-2, SIDE + 2)]))
    out += (player or layer("player", []) + layer("player in color", [])) + (field or layer("body color", []))
    bits, places = {tone: [] for tone in (2, 3, 4)}, []
    middle = feet - 70
    for number, (begin, end, leaves, grain, rise) in enumerate(pieces(here, there, feet)):
        at = (t - leaves) / FLIES
        if not 0 <= at <= 1:
            continue
        # all pieces go through one narrow stream between the two places
        one, two = (begin[0] + 34, begin[1] + (middle + 9 * rise - begin[1]) * 0.75), (end[0] - 34, end[1] + (middle + 9 * rise - end[1]) * 0.75)

        def on_way(share):
            share = min(1.0, max(0.0, share))
            share, less = smooth(share), 1 - smooth(share)
            return tuple(less ** 3 * begin[k] + 3 * less * less * share * one[k] + 3 * less * share * share * two[k] + share ** 3 * end[k] for k in (0, 1))

        front, tail = on_way(at), on_way(at - 0.055)
        quick = math.hypot(front[0] - tail[0], front[1] - tail[1])
        tone = 4 if quick > 9 and number % 2 else 3 if quick > 4 or number % 3 else 2
        size = grain * (0.75 + 0.5 * math.sin(math.pi * at))
        bits[tone].append(ribbon([front, ((front[0] + tail[0]) / 2, (front[1] + tail[1]) / 2), tail], [size, size * 0.75, 0.25]) if quick > 2.5 else put(((-1, 0), (0, -1), (1, 0), (0, 1)), *front, size * 1.2))
        places.append(front)
    halo = []
    if len(places) > 12:
        count = len(places)
        cx, cy = sum(p[0] for p in places) / count, sum(p[1] for p in places) / count
        sx, sy = (sum(abs(p[0] - cx) for p in places) / count, sum(abs(p[1] - cy) for p in places) / count)
        strong = min(1.0, count / 120)
        halo = painted(tones[2], ellipse(cx, cy, (2.1 * sx + 12) * strong, (2.0 * sy + 10) * strong, 30), ellipse(cx, cy, (1.5 * sx + 8) * strong, (1.4 * sy + 7) * strong, 30))
    out += layer("halo of the stream", halo, 26, True)
    out += layer("stream", sum((painted(tones[tone], *shapes) for tone, shapes in bits.items() if shapes), []))
    age = part(t, LEAVES + FLIES + CLIMBS * 0.9, 0.90)
    wave = [ring(there, feet, 22 + 25 * smooth(age), 6 + 6.5 * smooth(age), 1.6 * (1 - age) + 0.2)] if 0 < age < 1 else []
    motes = []
    for number in range(12):
        life = part(t, LEAVES + FLIES + CLIMBS * 0.7 + 0.012 * number, 0.80 + 0.012 * number)
        if 0 < life < 1:
            motes.append(spark(there + 25 * math.sin(2.4 * number) * (1 + 0.3 * life), feet - 10 - 104 * ((number * 0.618) % 1) - 16 * life, 2.4 * math.sin(math.pi * life) + 0.2))
    return out + layer("wave on the ground", painted(tones[3], *wave) if wave else [], 210) + layer("motes", painted(tones[3], *motes) if motes else [], 230)

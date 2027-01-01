# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Auras that stand round a person, rifts that he walks through, and dashes.

An aura is a loop, and each speed in it is a whole number. A rift and a dash have a start and an end. In all of them the stick
figure is the layer "player", and a game puts its own person there.
"""

import math
import random

from avatar import INK, Avatar
from macro_layers import curve, ellipse, painted, ribbon
from magic_attack import DARK
from magic_elements import ARCANE, BLOOD, FIRE, HOLY, ICE, NATURE, STORM, WATER
from magic_parts import EDGE, drawn, layer, part, puffs, put, ring, smooth, spark, sprung
from magic_status import FEET, TURN, X, cycle, person, tongue

WIND = ("28485c", "5c94a8", "a0d4dc", "e0fbfa", "ffffff")


def wound(points, widths):
    """A band that goes round a body, as the parts behind it and the parts before it. A point has its depth as the third number."""
    sides, piece = {False: [], True: []}, []
    for at, (x, y, depth) in enumerate(points + [(0, 0, None)]):
        if depth is not None and (not piece or (depth > 0) == piece[0][2]):
            piece.append((x, y, depth > 0, widths[at]))
            continue
        if len(piece) > 1:
            sides[piece[0][2]].append(ribbon([(a, b) for a, b, _, _ in piece], [width for _, _, _, width in piece] if len(piece) > 2 else (piece[0][3], piece[1][3])))
        piece = [(*piece[-1][:2], depth > 0, widths[at]), (x, y, depth > 0, widths[at])] if depth is not None else []
    return sides[False], sides[True]


def banded(t, tones, turns, wide, half, count=2, speed=1, low=0, high=124):
    """Bands that go up round the body: the lines behind him, and the lines before him."""
    far, near = [], []
    for number in range(count):
        points, widths = [], []
        for step in range(61):
            share = step / 60
            a = TURN * (turns * share - speed * t + number / count)
            points.append((X + wide * (1 - 0.25 * share) * math.cos(a), FEET - low - (high - low) * share + 4 * math.sin(a), math.sin(a)))
            widths.append(0.3 + half * math.sin(math.pi * share) ** 0.7)
        for out, tone, size in ((0, tones[1], 1.0), (0, tones[2], 0.66), (0, tones[3], 0.28)):
            behind, before = wound(points, [width * size for width in widths])
            far += painted(tone if tone != tones[3] else tones[2], *behind) if behind else []
            near += painted(tone, *before) if before else []
    return far, near


def circle(t, tones):
    """The ring on the ground with its signs, as the half behind him and the half before him."""
    far, near = [], []
    for start, out in ((math.pi, far), (0.0, near)):
        out += painted(tones[1], ring(X, FEET + 1, 40, 10.5, 1.5, start, start + math.pi, 26)) + painted(tones[2], ring(X, FEET + 1, 32, 8, 0.8, start, start + math.pi, 26))
    for number in range(8):
        a = TURN * (t + number / 8)
        sign = put(((-2.6, 0), (0, -1.5), (2.6, 0), (0, 1.5)), X + 36 * math.cos(a), FEET + 1 + 9.3 * math.sin(a))
        (near if math.sin(a) > 0 else far).extend(painted(tones[3], sign))
    return far, near


def flames(t, frame, tones):
    far, near = [], []
    for number in range(11):
        a = TURN * number / 11 + 0.2
        x, y, before = X + 31 * math.cos(a), FEET + 2 + 8 * math.sin(a), math.sin(a) > 0.25
        tall = 24 + 8 * math.sin(2.4 * number) if before else 62 + 20 * math.sin(2.4 * number)
        (near if before else far).extend(tongue(x, y, tall, 5.5 if before else 9, t, number, tones, 3))
    bits = [spark(X + 34 * math.sin(2.4 * n) + 4 * math.sin(TURN * life + n), FEET - 6 - 138 * life, 2.6 * math.sin(math.pi * life)) for n, life in ((n, cycle(t, n, 2)) for n in range(12))]
    return far, near + painted(tones[3], *bits)


def frost(t, frame, tones):
    far, near = [], []
    for number in range(7):
        a = TURN * (t + number / 7)
        x, y, large = X + 37 * math.cos(a), FEET - 18 - 15 * number + 5 * math.sin(a + number), 1 + 0.25 * math.sin(a)
        shard = [(0, -11), (4, -2), (2, 8), (-2.4, 7), (-4, -3)]
        lines = painted(tones[1], put(shard, x, y, large * 1.15, 0.35 * math.cos(a))) + painted(tones[2], put(shard, x, y, large, 0.35 * math.cos(a))) + painted(tones[4], put([(0, -11), (-4, -3), (-2.4, 7), (-0.6, 0)], x, y, large, 0.35 * math.cos(a)))
        (near if math.sin(a) > 0 else far).extend(lines)
    mist = [(X + 36 * math.cos(TURN * (n / 9 + t)), FEET + 1 + 7 * math.sin(TURN * (n / 9 + t)), 6.5 + 1.5 * math.sin(TURN * t * 2 + n)) for n in range(9)]
    snow = [spark(X + 44 * math.sin(2.4 * n) + 4 * math.sin(TURN * life + n), FEET - 130 + 130 * life, 2.0 * math.sin(math.pi * life) + 0.2) for n, life in ((n, cycle(t, n)) for n in range(11))]
    return puffs([each for each in mist if each[1] < FEET + 2], (tones[1], tones[2]), 0.2) + far, near + puffs([each for each in mist if each[1] >= FEET + 2], (tones[2], tones[3]), 0.2) + painted(tones[4], *snow)


def storm(t, frame, tones):
    far, near = [], []
    for number in range(6):
        chance = random.Random(31 * number + frame // 2)
        a = TURN * (2 * t + number / 6)
        high, before = 12 + 20 * number, math.sin(a) > 0
        path = []
        for step in range(6):
            b = a + 0.34 * step
            path.append((X + 34 * math.cos(b) + chance.uniform(-3, 3), FEET - high + 7 * math.sin(b) + chance.uniform(-7, 7)))
        lines = painted(tones[1], ribbon(path, [0.5, 2.6, 2.8, 2.6, 2.0, 0.4])) + painted(tones[4] if before else tones[3], ribbon(path, [0.3, 1.1, 1.2, 1.1, 0.9, 0.3]))
        (near if before else far).extend(lines)
    for number in range(4):
        chance = random.Random(frame // 3 + 97 * number)
        x = X + chance.uniform(-36, 36)
        far += painted(tones[3], ribbon([(x, FEET), (x + chance.uniform(-6, 6), FEET - 14), (x + chance.uniform(-9, 9), FEET - 30)], [1.4, 1.1, 0.3]))
    return far, near + painted(tones[4], *[spark(X + 40 * math.cos(TURN * (t + n / 5)), FEET - 20 - 24 * n, 3.2 * abs(math.sin(TURN * (2 * t + n / 5))) + 0.2) for n in range(5)])


def light(t, frame, tones):
    """Wings of light are behind him, and a halo is over his head."""
    flap = 0.09 * math.sin(TURN * t)
    far = []
    for side in (-1, 1):
        for number in range(8):
            a = 0.62 + 0.235 * number + flap * (1 + 0.25 * number)
            long = (60, 62, 60, 55, 48, 41, 34, 27)[number]
            feather = [(0, 0), (0.18, -0.10), (0.70, -0.12), (1.0, 0.0), (0.74, 0.09), (0.2, 0.08)]
            shape = [(p * math.sin(a) * long * side + q * math.cos(a) * long * side, -p * math.cos(a) * long + q * math.sin(a) * long) for p, q in feather]
            place = (X + (5 + 1.2 * number) * side, FEET - 78 + 2.2 * number)
            far += painted(tones[2 if number % 2 else 3], [(place[0] + p, place[1] + q) for p, q in shape]) + painted(tones[4], ribbon([place, (place[0] + 0.86 * long * math.sin(a) * side, place[1] - 0.86 * long * math.cos(a))], (1.3, 0.3)))
    y = FEET - 124 + 1.5 * math.sin(TURN * t)
    near = painted(tones[2], ring(X, y, 14, 4.2, 1.9)) + painted(tones[4], ring(X, y, 14, 4.2, 0.8))
    rise = [[(px - 0.9, py), (px + 0.9, py), (px + 0.5, py - long), (px - 0.5, py - long)] for px, py, long in ((X + 40 * math.sin(2.4 * n), FEET - 118 * life, 16 * math.sin(math.pi * life)) for n, life in ((n, cycle(t, n)) for n in range(10))) if long > 2]
    return far, near + painted(tones[3], *rise)


def dark(t, frame, tones):
    far, near = [], []
    for number in range(9):
        a = TURN * number / 9 + 0.35
        before = math.sin(a) > 0.3
        root, tall = (X + 33 * math.cos(a), FEET + 1 + 8 * math.sin(a)), (26 if before else 74) + 12 * math.sin(2.4 * number)
        path = [(root[0] + (7 * share + 9 * share * share) * math.sin(TURN * t + 1.3 * number + 3.2 * share) - 10 * share * math.cos(a), root[1] - tall * share) for share in (k / 9 for k in range(10))]
        lines = painted(tones[2], ribbon(path, [5.2 * (1 - k / 9) ** 0.8 + 0.3 for k in range(10)])) + painted(tones[0], ribbon(path, [3.6 * (1 - k / 9) ** 0.8 + 0.1 for k in range(10)]))
        (near if before else far).extend(lines)
    for number in range(4):
        a = TURN * (t + number / 4)
        x, y, large = X + 42 * math.cos(a), FEET - 78 + 20 * math.sin(a + 1.2), 6 + 1.5 * math.sin(a)
        lines = painted(tones[3], ellipse(x, y, large + 1.6, large + 1.6, 18)) + painted(tones[0], ellipse(x, y, large, large, 18)) + painted(tones[3], spark(x - 1.5, y - 1.5, 1.8))
        (near if math.sin(a) > 0 else far).extend(lines)
    return far, near + painted(tones[3], *[spark(X + 46 * math.sin(2.4 * n), FEET - 130 * cycle(t, n), 2.2 * math.sin(math.pi * cycle(t, n)) + 0.1) for n in range(9)])


def growth(t, frame, tones):
    far, near = banded(t, tones, 1.8, 30, 2.6, 2, 1, 0, 116)
    for number in range(14):
        share = (number / 14 + t) % 1.0
        a = TURN * (1.8 * share - t + (number % 2) / 2)
        x, y = X + 30 * (1 - 0.25 * share) * math.cos(a), FEET - 116 * share + 4 * math.sin(a)
        large = 6.5 * math.sin(math.pi * share)
        if large < 1:
            continue
        leaf = put([(0, 0), (0.5, -0.55), (1.5, -0.35), (1.9, 0), (1.4, 0.4), (0.5, 0.45)], x, y, large, 0.6 * math.sin(a) + (0 if math.cos(a) > 0 else math.pi))
        lines = painted(tones[1], leaf) + painted(tones[3], ribbon([leaf[0], leaf[3]], (0.5, 0.3)))
        (near if math.sin(a) > 0 else far).extend(lines)
    for number in range(5):
        share = (number / 5 + t) % 1.0
        x, y, large = X + 42 * math.sin(2.4 * number + 0.5), FEET - 120 * share, 3.6 * math.sin(math.pi * share)
        if large > 1:
            near += painted("ff9cc0", *[ellipse(x + large * math.cos(TURN * k / 5 + 3 * share), y + large * math.sin(TURN * k / 5 + 3 * share), large * 0.62, large * 0.62, 10) for k in range(5)]) + painted("ffe890", ellipse(x, y, large * 0.5, large * 0.5, 9))
    return far, near


def gore(t, frame, tones):
    far, near = banded(t, tones, 1.35, 36, 4.2, 2, 1, 14, 122)
    drops = []
    for number in range(12):
        life = cycle(t, number)
        x, y, large = X + 42 * math.sin(2.4 * number), FEET - 8 - 128 * life, 2.6 * math.sin(math.pi * life)
        if large > 0.6:
            drops.append([(x, y - 2.4 * large), (x + large, y), (x, y + large), (x - large, y)])
    return far, near + painted(tones[3], *drops)


def stream(t, frame, tones):
    far, near = banded(t, tones, 1.0, 40, 6.0, 2, 1, 24, 112)
    drops = [ellipse(X + 44 * math.cos(TURN * (t + n / 11)) + 3 * math.sin(2.4 * n), FEET - 26 - 8.5 * n + 7 * math.sin(TURN * (2 * t) + n), 2.0 + 0.7 * math.sin(2.4 * n), 2.0 + 0.7 * math.sin(2.4 * n), 10) for n in range(11)]
    return far, near + painted(tones[3], *drops) + painted(tones[4], *[ellipse(*[sum(p[k] for p in drop) / len(drop) - 0.7 for k in (0, 1)], 0.7, 0.7, 6) for drop in drops])


def sizzle(t, frame, tones, rises=26.0, quick=(1, 2, 3), bends=3.0, zigzag=False):
    """The power that burns off a body, as what is behind him and what is before him.

    Thin flames leave the edge, and small lights are close together there and far apart near him. Each has a short life, and none of them
    is a flat color. `rises` is how far a light goes up in its life, and `quick` has the lives of the lights in one loop.
    """
    wide, high, middle = 42.0, 63.0, FEET - 56
    far, near = {tone: [] for tone in tones[1:]}, {tone: [] for tone in tones[1:]}
    for number in range(54):
        chance = random.Random(number * 53 + 9)
        a, late, side = TURN * (number + chance.random()) / 54, chance.random(), chance.choice((-1, 1))
        life = (quick[number % len(quick)] * t + late) % 1.0
        long = chance.uniform(9, 24) * math.sin(math.pi * life) * (1.0 if math.sin(a) < 0 else 0.8)
        if long < 3:
            continue
        # the foot of a flame goes up along the edge, and its point goes up and out
        x, y = X + wide * math.cos(a) * (1 + 0.05 * math.sin(7 * a)), middle + high * math.sin(a) - 0.32 * rises * life
        if y > FEET + 6:
            continue
        path = []
        for step in range(6):
            share = step / 5
            sway = (chance.uniform(-1, 1) * bends * 1.6 if zigzag else bends * math.sin(4.5 * share + TURN * 2 * t + number)) * share * side
            path.append((x + math.cos(a) * 7 * share + sway, y - long * share))
        thick = 1.9 * math.sin(math.pi * life)
        far[tones[2] if life < 0.6 else tones[1]].append(ribbon(path, [0.5 + thick * (1 - k / 5) for k in range(6)]))
        if life < 0.55:
            far[tones[3] if number % 3 else tones[4]].append(ribbon(path[:4], [0.3 + 0.45 * thick * (1 - k / 3) for k in range(4)]))
    for number in range(560):
        chance = random.Random(number * 101 + 3)
        a, late, turns = chance.uniform(0, TURN), chance.random(), quick[number % len(quick)]
        # most of the lights are at the edge
        reach = min(1.26, max(0.34, chance.gauss(0.94, 0.15)))
        life = (turns * t + late) % 1.0
        flicker = random.Random(frame * 1009 + number).random()
        if life > 0.72 or flicker < 0.24:
            continue
        x = X + wide * reach * math.cos(a) + 1.6 * math.sin(TURN * turns * t + number) + (2 * flicker - 1) * (1.6 if zigzag else 0.5)
        y = middle + high * reach * math.sin(a) - rises * life
        if y > FEET + 7 or y < 1:
            continue
        bright = math.sin(math.pi * life / 0.72)
        tone = tones[4] if bright > 0.86 and flicker > 0.6 else tones[3] if bright > 0.55 else tones[2] if bright > 0.25 else tones[1]
        size = 2 if bright > 0.7 and number % 4 == 0 else 1
        x, y = round(x), round(y)
        (near if number % 11 == 0 else far)[tone].append([(x, y), (x + size - 1, y), (x + size - 1, y + size - 1), (x, y + size - 1)])
    return tuple(sum((painted(tone, *shapes) for tone, shapes in side.items() if shapes), []) for side in (far, near))


def aura(t, frame, tones, kind, eyes="angry", mouth="flat", arms=((38, 26), (38, 26)), lifts=0.0, tone=None, burns=None):
    """A person with the power of an element round him."""
    breath = math.sin(TURN * t)
    who = Avatar(X, FEET - lifts * (1 + 0.35 * breath), arms=tuple((a + 2 * breath, b + 3 * breath) for a, b in arms), feet=((-12, 3), (12, 3)) if not lifts else ((-6, 1), (6, 1)), sink=2 + breath if not lifts else 0, shrug=breath, eyes=eyes, mouth=mouth)
    behind, before = circle(t, tones)
    far, near = kind(t, frame, tones)
    heat, sparks = sizzle(t, frame, tones, **(burns or {}))
    return (layer("power that burns off", heat, 225) + layer("far half of the ring", behind, 225) + layer("far power", far, 240)
            + person(who, tone, 0.35) + layer("near power", near, 245) + layer("near half of the ring", before, 225) + layer("lights before him", sparks, 235))


UP = ((60, 104), (60, 104))
AURAS = {
    "fire_aura": dict(tones=("7a1808", "d0400c", "f88020", "ffc040", "fff2b0"), kind=flames, tone="ffd8a8", burns=dict(rises=44.0, quick=(2, 3, 3))),
    "ice_aura": dict(tones=ICE, kind=frost, eyes="open", tone="d4ecff", burns=dict(rises=9.0, quick=(1, 1, 2), bends=1.2)),
    "storm_aura": dict(tones=STORM, kind=storm, mouth="grit", arms=((70, 118), (70, 118)), tone="dce4ff", burns=dict(rises=14.0, quick=(3, 4, 4), bends=4.0, zigzag=True)),
    "holy_aura": dict(tones=HOLY, kind=light, eyes="shut", mouth="smile", arms=((44, 84), (44, 84)), lifts=9.0, tone="fff4d0", burns=dict(rises=30.0, quick=(1, 2, 2), bends=1.6)),
    "void_aura": dict(tones=DARK, kind=dark, arms=((52, 30), (52, 30)), lifts=6.0, tone="c8b4f4", burns=dict(rises=30.0, quick=(1, 2, 2), bends=5.0)),
    "nature_aura": dict(tones=NATURE, kind=growth, eyes="shut", mouth="smile", arms=UP, tone="d8f4c0", burns=dict(rises=22.0, quick=(1, 1, 2), bends=3.5)),
    "blood_aura": dict(tones=BLOOD, kind=gore, arms=((58, 148), (58, 148)), tone="ffc8c4", burns=dict(rises=26.0, quick=(1, 2, 2), bends=4.0)),
    "water_aura": dict(tones=WATER, kind=stream, eyes="open", mouth="smile", arms=UP, tone="c8e8ff", burns=dict(rises=16.0, quick=(1, 2, 2), bends=4.5)),
}

# ---- rifts ----

RIFT_WIDE, RIFT_HIGH, SOIL = 400, 200, 178
IN, OUT, OVAL = 128, 282, (27, 72)


def rift(x, opened, now, tones, seed):
    """A rift that stands on the ground: its inside with the far part of its edge, and the near part of its edge."""
    if opened < 0.03:
        return [], []
    y = SOIL - OVAL[1] - 3
    wide, high = OVAL[0] * opened, OVAL[1] * (0.35 + 0.65 * min(1.0, opened * 1.3))

    def edge(grow, rough, steps=46):
        out = []
        for step in range(steps):
            a = TURN * step / steps
            wave = 1 + rough * math.sin(5 * a + 9 * now + seed) + 0.7 * rough * math.sin(9 * a - 13 * now)
            out.append((x + (wide + grow) * wave * math.cos(a), y + (high + grow) * wave * math.sin(a)))
        return out

    inside = painted(tones[1], edge(7, 0.07)) + painted(tones[2], edge(4, 0.05)) + painted(tones[4], edge(1.4, 0.03)) + painted(tones[0], edge(-0.6, 0.02))
    for number in range(4):
        a = TURN * (number / 4) - 7 * now
        path = [(x + wide * (1 - k / 13) * 0.94 * math.cos(a + 0.34 * k), y + high * (1 - k / 13) * 0.94 * math.sin(a + 0.34 * k)) for k in range(12)]
        inside += painted(tones[1], ribbon(path, [0.4 + 3.2 * math.sin(math.pi * (k + 0.5) / 12) * opened for k in range(12)])) + painted(tones[2], ribbon(path, [0.2 + 1.1 * math.sin(math.pi * (k + 0.5) / 12) * opened for k in range(12)]))
    inside += painted(tones[3], *[spark(x + wide * 0.75 * (1 - life) * math.cos(2.4 * n + 5 * life), y + high * 0.75 * (1 - life) * math.sin(2.4 * n + 5 * life), 2.6 * (1 - life) + 0.3) for n, life in ((n, (1.6 * now + n * 0.382) % 1.0) for n in range(9))])
    # the part of the edge at the ground is before the feet
    near = edge(2.6, 0.04)[6:18]
    thin = [math.sin(math.pi * (at + 0.5) / len(near)) ** 0.6 for at in range(len(near))]
    front = painted(tones[2], ribbon(near, [3.6 * each + 0.2 for each in thin])) + painted(tones[4], ribbon(near, [1.6 * each + 0.1 for each in thin]))
    return inside, front


def walker(x, step, strong, **words):
    """The stick figure as he walks to the right."""
    feet = [(13 * strong * math.cos(each), 3 + 9 * strong * max(0.0, -math.sin(each))) for each in (step + math.pi, step)]
    arms = [(26 * strong * math.cos(each), 16 + 32 * strong * math.cos(each)) for each in (step, step + math.pi)]
    return Avatar(x, SOIL, 1.0, arms=arms, feet=feet, lean=0.07 * strong, sink=2.5 + math.cos(2 * step) * strong, knees="right", look=2.0, thick=2.1, **words)


def kept(lines, left, right):
    """The lines between two columns alone."""
    return ["select-box %d 0 %d %d" % (left, right - left, RIFT_HIGH)] + lines + ["deselect-all"] if right > left else []


def rifts(t, frame, tones=ARCANE, bits="spark"):
    """Two rifts open. He walks into the first, and he comes out of the second."""
    first, second = sprung(part(t, 0.06, 0.24)) * (1 - smooth(part(t, 0.56, 0.68))), sprung(part(t, 0.24, 0.42)) * (1 - smooth(part(t, 0.78, 0.90)))
    inside, front = rift(IN, first, t, tones, 0)
    inside_2, front_2 = rift(OUT, second, t + 0.3, tones, 2)
    out = layer("glow of the rifts", (painted(tones[2], ellipse(IN, SOIL - 76, 44 * min(1.0, first), 92 * min(1.0, first), 30)) if first > 0.1 else []) + (painted(tones[2], ellipse(OUT, SOIL - 76, 44 * min(1.0, second), 92 * min(1.0, second), 30)) if second > 0.1 else []), 46, True)
    out += layer("light on the ground", painted(tones[2], *[ellipse(x, SOIL + 2, 44 * opened, 7 * opened, 26) for x, opened in ((IN, first), (OUT, second)) if opened > 0.1]) if max(first, second) > 0.1 else [], 90)
    out += layer("first rift", inside) + layer("second rift", inside_2)
    on = smooth(part(t, 0.0, 0.05)) * (1 - smooth(part(t, 0.95, 1.0)))
    figure = []
    if t < 0.26:
        # he sees the rift open, and he leans back
        sees = smooth(part(t, 0.08, 0.14)) * (1 - smooth(part(t, 0.20, 0.26)))
        figure = Avatar(44, SOIL, 1.0, arms=((26 + 30 * sees, 14 + 90 * sees),) * 2, lean=-0.10 * sees, sink=2 + 3 * sees, look=1.6, eyes="wide" if sees > 0.3 else "open", mouth="open" if sees > 0.5 else "flat", thick=2.1).lines()
    elif t < 0.52:
        share = part(t, 0.26, 0.52)
        x = 44 + (IN + 34 - 44) * share
        figure = kept(walker(x, 20 * (t - 0.26) * 2.2, min(1.0, 6 * share)).lines(), 0, IN)
    if t >= 0.50:
        share = part(t, 0.50, 0.80)
        x = OUT - 34 + (356 - OUT + 34) * smooth(0.5 * share + 0.5 * share ** 0.8) if share < 1 else 356
        strong = min(1.0, 5 * (1 - share))
        who = walker(x, 20 * (t - 0.26) * 2.2, strong) if share < 1 else Avatar(356, SOIL, 1.0, arms=((26, 14), (26 + 76 * smooth(part(t, 0.80, 0.86)) * (1 - smooth(part(t, 0.93, 0.97))), 14 + (150 + 16 * math.sin(60 * t)) * smooth(part(t, 0.80, 0.86)) * (1 - smooth(part(t, 0.93, 0.97))))), sink=2, eyes="open", mouth="smile", thick=2.1)
        figure = figure or (kept(who.lines(), OUT, RIFT_WIDE) if share < 0.72 else who.lines())
    out += (layer("player", figure, outline=EDGE) + ["cel-opacity %d" % round(255 * on)]) if figure and on > 0.01 else layer("player", [])
    out += layer("near edge of the rifts", front + front_2)
    loose = []
    for x, opened, begin in ((IN, first, 0.06), (OUT, second, 0.24)):
        for number in range(14):
            life = (2.2 * t + number * 0.382) % 1.0
            if opened > 0.3:
                a = 2.4 * number
                px, py, large = x + (OVAL[0] + 6 + 20 * life) * opened * math.cos(a), SOIL - 77 + (OVAL[1] + 4 + 14 * life) * opened * math.sin(a), 2.8 * math.sin(math.pi * life) + 0.2
                loose.append(put([(-1.9, 0), (-0.3, -0.9), (1.9, 0), (-0.3, 0.9)], px, py, large, a + 4 * life) if bits == "leaf" else put([(0, -1.6), (0.9, 0.3), (0, 1.0), (-0.9, 0.3)], px, py, large, 0.5 * math.sin(a)) if bits == "shard" else spark(px, py, large))
    flash = [(x, 1 - part(t, at, at + 0.07)) for x, at in ((IN, 0.44), (OUT, 0.52)) if at <= t < at + 0.07]
    return out + layer("loose light", painted(tones[3], *loose) if loose else [], 235) + layer("flash", painted(tones[4], *[ring(x, SOIL - 77, OVAL[0] + 26 * (1 - strong), OVAL[1] + 26 * (1 - strong), 3.4 * strong + 0.2) for x, strong in flash]) if flash else [], 230)


RIFTS = {
    "arcane_rift": dict(tones=("1c0838", "6a24b8", "a858f0", "d898ff", "fbf0ff")), "fire_rift": dict(tones=("2c0804", "c0380c", "f88020", "ffc040", "fff2b0")), "ice_rift": dict(tones=("0c2448", "3672b8", "6cb0e8", "aee0fa", "f4fdff"), bits="shard"),
    "void_rift": dict(tones=("040208", "2c1658", "6430b8", "b48cff", "f8f0ff")), "nature_rift": dict(tones=("0c2410", "2c7a30", "58b848", "b0e860", "f4ffd8"), bits="leaf"), "holy_rift": dict(tones=("5a4010", "c88c20", "ffd050", "fff0a0", "ffffff")),
}

# ---- dashes ----

DASH_WIDE, DASH_HIGH, FLOOR, FROM, TO = 400, 180, 158, 58, 326


def dash(t, frame, tones=WIND, kind="wind"):
    """He bends down, he goes to the right faster than the eye, and he stops with his feet before him."""
    goes, stops = 0.24, 0.44
    bends, flies, rests = smooth(part(t, 0.08, 0.22)), part(t, goes, stops), part(t, stops, 0.72)

    def at(time):
        """The figure at a time of the move."""
        fly, rest = part(time, goes, stops), part(time, stops, 0.72)
        if time < goes:
            down = smooth(part(time, 0.08, 0.22))
            return Avatar(FROM - 5 * down, FLOOR, 0.95, arms=((20 - 62 * down, 30 + 30 * down), (20 + 24 * down, 60 * down + 20)), feet=((-7 - 9 * down, 3), (7 + 8 * down, 3)), lean=0.34 * down, sink=3 + 15 * down, knees="right", look=2.0, eyes="angry", mouth="flat", thick=2.0)
        if time < stops:
            share = fly ** 0.8
            return Avatar(FROM - 5 + (TO + 5 - FROM) * share, FLOOR - 7 * math.sin(math.pi * fly), 0.95, arms=((-78, -60), (-62, -42)), feet=((-38, 16), (17, 12)), lean=0.62, sink=10, knees="right", look=2.0, eyes="angry", mouth="grit", thick=2.0)
        back = math.exp(-4.5 * rest) * math.cos(6 * rest) * (1 - rest)
        slide = 14 * (1 - (1 - min(1.0, 2.4 * rest)) ** 2)
        return Avatar(TO + slide, FLOOR, 0.95, arms=((20 + 52 * back, 14 + 90 * back), (20 - 40 * back, 14 - 20 * back)), feet=((-8 - 4 * back, 3), (8 + 14 * back, 3)), lean=-0.34 * back, sink=3 + 12 * abs(back), knees="right" if rest < 0.9 else "out", look=2.0 * (1 - rest), eyes="angry" if rest < 0.6 else "open", mouth="flat" if rest < 0.8 else "smile", thick=2.0)

    who = at(t)
    on = smooth(part(t, 0.0, 0.05)) * (1 - smooth(part(t, 0.94, 1.0)))
    fades = 1 - smooth(part(t, stops, 0.62))
    head, tail = who.x if t < stops else TO, FROM + (TO - FROM) * 0.72 * smooth(part(t, goes + 0.07, 0.62))
    middle = FLOOR - 62
    ground, trail, loose = [], [], []
    if t > goes and fades > 0.02 and head - tail > 6:
        if kind == "fire":
            for number in range(15):
                x = FROM + (TO - FROM) * number / 14
                age = part(t, goes + 0.2 * (number / 14) ** 1.25, goes + 0.2 * (number / 14) ** 1.25 + 0.42)
                if 0 < age < 1:
                    ground += tongue(x, FLOOR + 1, 40 * math.sin(math.pi * age ** 0.6) + 5, 7 * math.sin(math.pi * age ** 0.6) + 0.5, t, number, tones, 5)
        elif kind == "ice":
            for number in range(17):
                x = FROM + (TO - FROM) * number / 16
                up = sprung(part(t, goes + 0.2 * (number / 16) ** 1.25, goes + 0.2 * (number / 16) ** 1.25 + 0.10)) * (1 - smooth(part(t, 0.60, 0.80)))
                if up > 0.05:
                    tall, lean = (14 + 13 * abs(math.sin(2.4 * number))) * up, 5 + 3 * math.sin(number)
                    ground += painted(tones[1], [(x - 6, FLOOR + 2), (x + lean, FLOOR - tall), (x + 6, FLOOR + 2)]) + painted(tones[3], [(x - 6, FLOOR + 2), (x + lean, FLOOR - tall), (x, FLOOR + 2)])
        elif kind == "storm":
            chance = random.Random(frame // 2)
            for number in range(3):
                path = [(tail + (head - tail) * k / 12, middle + 24 * (number - 1) + (chance.uniform(-13, 13) if 0 < k < 12 else 0)) for k in range(13)]
                trail += painted(tones[1], ribbon(path, [4.2 * fades] * 13)) + painted(tones[4], ribbon(path, [1.7 * fades] * 13))
        if kind in ("wind", "void", "fire", "ice"):
            for number in range(9):
                y = FLOOR - 12 - 13 * number + (5 * math.sin(2.4 * number) if kind != "void" else 0)
                long = (head - tail) * (0.72 + 0.26 * ((number * 0.618) % 1))
                begin = head - 8 - 16 * ((number * 0.382) % 1)
                wave = [(begin - long * k / 8, y + 2.6 * math.sin(0.030 * (begin - long * k / 8) + number)) for k in range(9)]
                half = {"void": 7.0, "wind": 2.4}.get(kind, 1.8) * fades
                trail += painted(tones[0] if kind == "void" else tones[1 + number % 3], ribbon(wave, [half * (1 - k / 8) ** 0.7 + 0.2 for k in range(9)]))
                if kind == "void":
                    trail += painted(tones[2 + number % 2], ribbon([(x, y - half * 0.8) for x, y in wave], [1.1 * (1 - k / 8) + 0.2 for k in range(9)]))
    if t > goes:
        chance = random.Random(4)
        for number in range(34):
            x, high = FROM + (TO - FROM) * chance.random(), chance.uniform(-56, 52)
            born = goes + 0.2 * ((x - FROM) / (TO - FROM)) ** 1.25
            age = part(t, born, born + 0.34)
            if 0 < age < 1:
                rises = {"fire": -44, "ice": 22, "wind": -6, "storm": 10, "void": -26}[kind]
                loose.append(spark(x + 20 * age, middle + high + rises * age * age, chance.uniform(2.0, 3.8) * (1 - age)))
    out = layer("on the ground", ground) + layer("trail", trail, 215)
    for number in (4, 3, 2, 1):
        before = t - 0.034 * number
        shown = goes < before < stops and at(before).x < who.x - 30
        out += layer("player ghost %d" % number, at(before).lines(tones[2]) if shown else [], 150 - 28 * number)
    out += layer("player", who.lines(), outline=EDGE) + ["cel-opacity %d" % round(255 * on)] if on > 0.01 else layer("player", [])
    dust, chance = [], random.Random(9)
    for x, way, begin in ((FROM - 8, -1, goes), (TO + 16, 1, stops)):
        for _ in range(11):
            far, high, large, late = chance.random(), chance.random(), chance.uniform(4.0, 8.0), chance.uniform(0.0, 0.03)
            age = part(t, begin + late, begin + late + 0.25)
            if 0 < age < 1:
                dust.append((x + way * 44 * (1 - (1 - age) ** 2) * far, FLOOR - 1 - 20 * age * high * (1 - 0.5 * far), large * math.sin(math.pi * age ** 0.6)))
    push = part(t, goes, goes + 0.14)
    gate = [ring(FROM + 6 + 10 * push, middle, 8 + 20 * push, 30 + 38 * push, 3.2 * (1 - push) + 0.2), ring(FROM + 22 + 24 * push, middle, 5 + 11 * push, 18 + 24 * push, 2.2 * (1 - push) + 0.2)] if 0 < push < 1 else []
    gathers = [spark(FROM + (40 * math.cos(2.4 * n)) * (1 - life), middle + 46 * math.sin(2.4 * n) * (1 - life), 2.8 * math.sin(math.pi * life)) for n, life in ((n, part(t, 0.07 + 0.006 * n, 0.19 + 0.006 * n)) for n in range(12)) if 0 < life < 1]
    return out + layer("dust", puffs(dust, (tones[1], tones[2], tones[3])) if dust else [], 190) + layer("push", painted(tones[3], *gate) if gate else [], 225) + layer("loose light", painted(tones[3], *loose, *gathers) if loose or gathers else [], 240)


DASHES = {
    "wind_dash": dict(tones=WIND, kind="wind"), "fire_dash": dict(tones=FIRE, kind="fire"), "ice_dash": dict(tones=ICE, kind="ice"), "storm_dash": dict(tones=STORM, kind="storm"), "void_dash": dict(tones=DARK, kind="void"),
}

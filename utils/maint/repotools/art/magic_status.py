# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""What magic does to a person for a time: the good and the bad states, each as a loop round a person.

Each function gives the layers of a frame at the part `t` of the loop. The end of a loop goes into its start with no jump, and thus
each speed in it is a whole number. A game takes the layers without those of the figure, and it puts them on its own person.
"""

import math
import random

from avatar import CLOTH, Avatar
from macro_layers import curve, ellipse, line, painted, ribbon, shaded
from magic_parts import EDGE, drawn, layer, part, puffs, put, ring, smooth, spark

WIDE, HIGH = 128, 176
X, FEET = 64, 160
TURN = 2 * math.pi


def person(who, tones=CLOTH, tint=0.45, marks=()):
    """The layer of the person. His own clothes have no tint."""
    return layer("figure", who.lines(tones, 0.0 if tones is CLOTH else tint, marks), outline=EDGE)


def cycle(t, number, speed=1, shift=0.381966):
    """The life of a thing from 0 to 1. `speed` is how many lives it has in a loop."""
    return (speed * t + number * shift) % 1.0


FIRE = ("7a1808", "d0400c", "f88020", "ffc040", "fff2b0")


def tongue(x, y, tall, wide, t, number, tones, speed=3):
    """A flame with its foot at (x, y)."""
    out = []
    for tone, size in zip(tones, (1.25, 1.0, 0.72, 0.46, 0.22)):
        left, right = [], []
        for step in range(7):
            far = step / 6
            sway = 4.0 * far * math.sin(5 * far - TURN * speed * t + 1.9 * number)
            half = wide * size * (1 - far) ** 0.65 * (1 + 0.15 * math.sin(9 * far - TURN * (speed + 1) * t + number))
            high = y + 2 - tall * far * (0.4 + 0.6 * size / 1.25)
            left.append((x + sway - half, high))
            right.append((x + sway + half, high))
        # the foot of a flame is round
        out += painted(tone, left + right[::-1], ellipse(x, y + 1.5, wide * size * 0.98, wide * size * 0.62, 14))
    return out


def burning(t, frame, tones=FIRE):
    beat = math.sin(TURN * 2 * t)
    who = Avatar(X, FEET, hands=((-29, 112 + 9 * math.sin(TURN * 3 * t)), (29, 112 - 9 * math.sin(TURN * 3 * t))), feet=((-10, 3 + 8 * max(0.0, beat)), (10, 3 + 8 * max(0.0, -beat))), lean=0.07 * beat, tilt=0.10 * beat, sink=2, eyes="wide", mouth="open")
    behind = ((who.on_head(0, 8), 34, 10), (who.at(-14, 97), 32, 7), (who.at(14, 97), 34, 7), (who.arms[0][2], 22, 6), (who.arms[1][2], 22, 6))
    before = ((who.arms[0][1], 24, 6), (who.arms[1][1], 26, 6), (who.at(-9, 60), 22, 6), (who.at(9, 70), 24, 6), (who.legs[0][1], 20, 6), (who.legs[1][2], 20, 6))
    back = sum((tongue(*place, tall, wide, t, n, tones) for n, (place, tall, wide) in enumerate(behind)), [])
    front = sum((tongue(*place, tall, wide, t, n + 5, tones) for n, (place, tall, wide) in enumerate(before)), [])
    embers = [spark(X + 26 * math.sin(2.4 * n) + 5 * math.sin(TURN * life + n), FEET - 20 - 128 * life, 2.3 * math.sin(math.pi * life) + 0.2) for n, life in ((n, cycle(t, n, 2)) for n in range(12))]
    glow = 1 + 0.06 * math.sin(TURN * 3 * t)
    return (layer("glow", painted(tones[2], ellipse(X, FEET - 56, 42 * glow, 74 * glow, 30), ellipse(X, FEET - 56, 32 * glow, 60 * glow, 30)), 34, True) + layer("far flames", back)
            + person(who, ("3c1c1c", "7c3c2c", "c87840")) + layer("near flames", front, 245) + layer("embers", painted(tones[3], *embers)))


ICE = ("1c3c78", "3672b8", "6cb0e8", "aee0fa", "f4fdff")


def frozen(t, frame, tones=ICE):
    block = [(-27, 2), (-31, -40), (-28, -84), (-19, -116), (-4, -126), (14, -122), (26, -104), (31, -66), (29, -20), (25, 3)]
    shape = put(block, X, FEET, 0.97)
    shine = (2 * t) % 1.0
    who = Avatar(X, FEET, hands=((10, 82), (-10, 76)), feet=((-7, 3), (8, 3)), lean=-0.03, tilt=-0.08, shrug=3, sink=2, knees="in", eyes="wide", mouth="open")
    bar = -60 + 150 * shine
    inside = painted(tones[3], put([(-27, 2), (-31, -40), (-28, -84), (-19, -116), (-15, -60), (-17, 2)], X, FEET, 0.97)) + painted(tones[1], put([(14, -122), (26, -104), (31, -66), (29, -20), (25, 3), (16, 2), (19, -60)], X, FEET, 0.97))
    inside += painted(tones[4], *[line(put(each, X, FEET, 0.97)) for each in ([(-15, 0), (-14, -60), (-18, -114)], [(17, 0), (19, -60), (14, -120)], [(-15, -60), (-4, -84), (19, -60)], [(-4, -84), (-3, -124)], [(-12, -30), (2, -22), (17, -34)])])
    inside += painted("ffffff", [(X + bar - 9, FEET + 4), (X + bar + 30, FEET - 130), (X + bar + 37, FEET - 130), (X + bar - 2, FEET + 4)]) if shine < 0.6 else []
    spikes = [put([(-4.5, 2), (0, -15 - 5 * (n % 3)), (4.5, 2)], X - 33 + 11 * n, FEET + 3, 1.0, -0.35 + 0.117 * n) for n in range(7)]
    cold = [(X - 34 + 11 * n + 3 * math.sin(TURN * t + n), FEET + 4 - 9 * cycle(t, n), 6.5 * math.sin(math.pi * cycle(t, n))) for n in range(7)]
    glints = [spark(X + a, FEET - b, 5.5 * max(0.0, math.sin(TURN * (t + n / 5))) ** 2) for n, (a, b) in enumerate(((-22, 96), (20, 110), (-10, 30), (24, 44), (2, 118)))]
    return (person(who, ("183462", "3468a4", "70b0dc"), 0.6) + layer("ice", shaded(painted(tones[2], shape), inside), 165, outline=tones[0]) + layer("spikes", drawn((tones[3], spikes), (tones[4], [line([p[0], p[1]]) for p in spikes])), outline=tones[0])
            + layer("cold air", puffs(cold, (tones[3], tones[4])), 120) + layer("glints", painted("ffffff", *[each for each in glints if abs(each[0][0] - each[4][0]) > 1.5])))


VENOM = ("1e3408", "4a7a10", "86b81c", "c8f03c", "fbffd0")


def poisoned(t, frame, tones=VENOM):
    sway = math.sin(TURN * t)
    who = Avatar(X - 3, FEET, hands=((5, 69), (23 + sway, 50)), lean=0.10 + 0.04 * sway, sink=5 - sway, bow=0.8, tilt=0.06, eyes="sad", mouth="frown")
    far, near = [], []
    for n in range(14):
        life = cycle(t, n)
        size = (2.2 + 2.6 * ((n * 0.618) % 1)) * math.sin(math.pi * min(1.0, life * 1.25)) if life < 0.8 else 0
        x, y = X + 24 * math.sin(2.4 * n) + 4 * math.sin(TURN * life + n), FEET - 28 - 112 * life
        (near if n % 2 else far).append((x, y, size, life))

    def bubbles(group):
        full = [(x, y, s) for x, y, s, _ in group if s > 0.7]
        gone = [ring(x, y, 2 + 17 * (life - 0.8), 2 + 17 * (life - 0.8), 0.5, steps=10) for x, y, _, life in group if life >= 0.8]
        return drawn((tones[1], [ellipse(x, y, s + 0.9, s + 0.9, 12) for x, y, s in full]), (tones[2], [ellipse(x, y, s, s, 12) for x, y, s in full]), (tones[4], [ellipse(x - s * 0.35, y - s * 0.4, s * 0.3, s * 0.3, 7) for x, y, s in full]), (tones[3], gone))

    drips = [[(x, y - 4 - 5 * life), (x + 1.6, y), (x, y + 1.8), (x - 1.6, y)] for x, y, life in ((X - 15 + 10 * n, FEET - 74 + 9 * (n % 2) + 62 * max(0.0, cycle(t, n, 1, 0.27) - 0.35) ** 1.6, cycle(t, n, 1, 0.27)) for n in range(4))]
    cloud = [(X + 20 * math.cos(TURN * (t + n / 9)), FEET + 1 + 5 * math.sin(TURN * (t + n / 9)), 6.5 + 1.5 * math.sin(TURN * 2 * t + n)) for n in range(9)]
    return layer("far bubbles", bubbles(far)) + layer("cloud", puffs(cloud, (tones[0], tones[1], tones[2])), 150) + person(who, ("26381a", "4c6c2c", "84a844")) + layer("drips", painted(tones[3], *drips)) + layer("near bubbles", bubbles(near))


GOLD = ("7a5410", "d89a26", "ffd65c", "fff0ac", "ffffff")


def star_shape(x, y, size, turn=0.0):
    return [(x + size * (1.0 if k % 2 == 0 else 0.42) * math.cos(turn + math.pi * k / 5 - math.pi / 2), y + size * (1.0 if k % 2 == 0 else 0.42) * math.sin(turn + math.pi * k / 5 - math.pi / 2)) for k in range(10)]


def stunned(t, frame, tones=GOLD):
    sway = math.sin(TURN * t)
    who = Avatar(X, FEET, hands=((-24 - 2 * sway, 51), (24 - 2 * sway, 51)), lean=0.09 * sway, tilt=0.16 * sway, sink=4, knees="in", shrug=-2, eyes="dizzy", mouth="open")
    over, top = who.on_head(0, 30)
    lean = over - X
    far, near, trail_far, trail_near = [], [], [], []
    for n in range(4):
        a = TURN * (t + n / 4)
        x, y, depth = X + lean + 24 * math.cos(a), top + 7 * math.sin(a), math.sin(a)
        (near if depth > 0 else far).append(star_shape(x, y, 5.4 + 1.3 * depth, TURN * t + n))
        tail = [(X + lean + 24 * math.cos(a - 0.13 * k), top + 7 * math.sin(a - 0.13 * k)) for k in range(7)]
        (trail_near if depth > 0 else trail_far).append(ribbon(tail, [1.7 - 0.24 * k for k in range(7)]))
    swirl = [(X + lean + 1.15 * k * math.cos(0.75 * k + TURN * 2 * t), top + 2 + 0.5 * k * math.sin(0.75 * k + TURN * 2 * t)) for k in range(13)]
    return (layer("far trail", painted(tones[1], *trail_far) if trail_far else [], 160) + layer("far stars", painted(tones[1], *far) if far else [], outline=EDGE if far else None) + person(who) + layer("swirl", painted(tones[3], ribbon(swirl, [0.5] * 13)), 190)
            + layer("near trail", painted(tones[2], *trail_near) if trail_near else [], 190) + layer("near stars", painted(tones[2], *near) if near else [], outline=EDGE if near else None))


SLEEP = ("1c2448", "4454a0", "8c9cec", "ccd6ff", "ffffff")


def asleep(t, frame, tones=SLEEP):
    breath = 1.6 * math.sin(TURN * t)
    low = FEET + 37
    who = Avatar(X, FEET, hands=((-13, 63), (13, 63)), sink=42, sits=True, chest=1 + 0.02 * breath, shrug=0.5 * breath, head=(1, -3 - 0.5 * breath), tilt=0.16, bow=1.0, eyes="shut", mouth="open" if breath > 0.8 else "flat")
    letters = []
    for n in range(3):
        life = cycle(t, n, 1, 1 / 3)
        x, y, size = X + 12 + 34 * life + 4 * math.sin(TURN * life), low - 114 - 32 * life, (3.0 + 4.6 * life) * math.sin(math.pi * min(1.0, 0.12 + life * 0.96)) ** 0.5
        if size > 1.5:
            z = [(-1, -1.1), (1, -1.1), (1, -0.62), (-0.28, 0.62), (1, 0.62), (1, 1.1), (-1, 1.1), (-1, 0.62), (0.28, -0.62), (-1, -0.62)]
            letters += [put(z, x, y, size, -0.18)]
    bubble = 3 + 3.2 * (0.5 - 0.5 * math.cos(TURN * t))
    moon = [(X - 30 + 11 * math.cos(a), low - 138 + 11 * math.sin(a)) for a in (0.9 + 0.245 * k for k in range(20))] + [(X - 26 + 8.6 * math.cos(a), low - 140 + 8.6 * math.sin(a)) for a in (5.35 - 0.21 * k for k in range(20))]
    dots = [spark(X + 36 * math.sin(2.4 * n), low - 70 - 70 * ((n * 0.618) % 1), 2.4 * max(0.0, math.sin(TURN * (t + n / 7)))) for n in range(7)]
    return (layer("moon", painted(tones[3], moon), 220) + layer("dots", painted(tones[2], *[each for each in dots if abs(each[0][0] - each[4][0]) > 0.8])) + person(who) + layer("bubble", drawn((tones[2], [ellipse(X + 8 + bubble * 0.7, low - 102 + breath * 0.4, bubble, bubble, 14)]), (tones[4], [ellipse(X + 7 + bubble * 0.5, low - 103 - bubble * 0.3, bubble * 0.3, bubble * 0.3, 7)])), 190)
            + layer("letters", painted(tones[3], *letters) if letters else [], outline=tones[0] if letters else None))


RED = ("3a040a", "7a0e18", "b81c28", "e84850", "ffc0b8")


def bleeding(t, frame, tones=RED):
    breath = math.sin(TURN * 2 * t)
    who = Avatar(X - 3, FEET, hands=((8, 70), (24, 50 + breath)), feet=((-10, 3), (11, 3)), lean=0.10, sink=5 - breath, shrug=breath, bow=0.6, tilt=0.05, eyes="pain", mouth="grit")
    thigh = tuple((who.legs[0][0][k] + 2 * who.legs[0][1][k]) / 3 for k in (0, 1))
    cuts = ((*who.at(-8, 88), 0.6), (*who.at(10, 67), -0.5), (*thigh, 0.3))
    marks = painted(tones[2], *[put([(-9, 0), (0, -1.6), (9, 0), (0, 1.8)], a, b, 1, turn) for a, b, turn in cuts]) + painted(tones[1], *[ribbon([(a + k, b), (a + k + 0.6, b + 14 + 6 * math.sin(a))], (1.3, 0.5)) for a, b, _ in cuts for k in (-4, 3)])
    drops, splashes = [], []
    for n in range(6):
        life, (a, b, _) = cycle(t, n, 1, 0.1667), cuts[n % 3]
        x, y = a + (-4 if n % 2 else 4), b + (FEET + 4 - b) * min(1.0, life / 0.7) ** 2
        if life < 0.7:
            drops.append([(x, y - 5), (x + 2, y), (x + 1.3, y + 2), (x - 1.3, y + 2), (x - 2, y)])
        else:
            age = (life - 0.7) / 0.3
            splashes += [ring(x, FEET + 5, 3 + 7 * age, 1 + 2.4 * age, 0.8 * (1 - age) + 0.2, steps=14)] + [ellipse(x + 8 * age * k, FEET + 4 - 9 * age * (1 - age) * 3, 1.0, 1.0, 6) for k in (-1, 1)]
    pool = [(X + (26 + 1.5 * math.sin(3 * a + TURN * t)) * math.cos(a), FEET + 5 + 5.6 * math.sin(a)) for a in (TURN * k / 24 for k in range(24))]
    return layer("pool", drawn((tones[1], [pool]), (tones[2], [ellipse(X - 4, FEET + 4.5, 15, 3, 18)])), 235) + person(who, marks=marks) + layer("drops", painted(tones[2], *drops) if drops else []) + layer("splashes", painted(tones[3], *splashes) if splashes else [])


GREEN = ("0e3a24", "1f8a54", "52c070", "a8f0a0", "fffbe0")


def cross(x, y, s):
    return [(x - s / 3, y - s), (x + s / 3, y - s), (x + s / 3, y - s / 3), (x + s, y - s / 3), (x + s, y + s / 3), (x + s / 3, y + s / 3), (x + s / 3, y + s), (x - s / 3, y + s), (x - s / 3, y + s / 3), (x - s, y + s / 3), (x - s, y - s / 3), (x - s / 3, y - s / 3)]


def healed(t, frame, tones=GREEN):
    far, near = [], []
    for n in range(10):
        life = cycle(t, n)
        x, y, s = X + 29 * math.sin(2.4 * n), FEET - 6 - 126 * life, (3 + 2.6 * ((n * 0.618) % 1)) * math.sin(math.pi * life)
        if s > 1.2:
            (near if n % 2 else far).append(cross(x, y, s))
    rings = [ring(X, FEET + 2, 12 + 30 * life, 3 + 8 * life, 1.7 * (1 - life) + 0.3) for life in (cycle(t, n, 1, 0.5) for n in range(2))]
    spiral = [[(X + 27 * math.cos(TURN * (t + 1.6 * k / 24) + shift), FEET - 118 * k / 24, math.sin(TURN * (t + 1.6 * k / 24) + shift)) for k in range(25)] for shift in (0, math.pi)]
    parts = {False: [], True: []}
    for path in spiral:
        piece = []
        for x, y, depth in path + [(0, 0, None)]:
            if depth is not None and (not piece or (depth > 0) == piece[0][2]):
                piece.append((x, y, depth > 0))
                continue
            if len(piece) > 2:
                parts[piece[0][2]].append(ribbon([(a, b) for a, b, _ in piece], [0.4 + 1.5 * math.sin(math.pi * (k + 0.5) / len(piece)) for k in range(len(piece))]))
            piece = [(x, y, depth > 0)] if depth is not None else []
    return (layer("rings", painted(tones[2], *rings), 220) + layer("far band", painted(tones[1], *parts[False]) if parts[False] else [], 210) + layer("far signs", painted(tones[2], *far) if far else [], outline=tones[0] if far else None) + person(Avatar(X, FEET - 3 - 2 * math.sin(TURN * t), hands=((-38, 72 + 2 * math.sin(TURN * t)), (38, 72 + 2 * math.sin(TURN * t))), feet=((-7, 1), (7, 1)), bow=-0.5, eyes="shut", mouth="smile"), ("1e4838", "348060", "70c094"), 0.25)
            + layer("near band", painted(tones[3], *parts[True]) if parts[True] else [], 230) + layer("near signs", painted(tones[4], *near) if near else [], outline=tones[1] if near else None))


def arrows(t, tones, up, name):
    """Arrows that go up or down round a person, for a strength that is more or less."""
    out_far, out_near = [], []
    for n in range(8):
        life = cycle(t, n, 1, 0.381966)
        high = life if up else 1 - life
        x, y, s = X + 30 * math.sin(2.4 * n + 0.4), FEET - 4 - 118 * high, (4.5 + 2 * ((n * 0.618) % 1)) * math.sin(math.pi * life) ** 0.6
        if s > 1.5:
            shape = [(0, -1.5), (1.3, 0), (0.5, 0), (0.5, 1.4), (-0.5, 1.4), (-0.5, 0), (-1.3, 0)]
            (out_near if n % 2 else out_far).append([(x + s * a, y + s * b * (1 if up else -1)) for a, b in shape])
    return (layer("far %s" % name, painted(tones[1], *out_far) if out_far else [], outline=tones[0] if out_far else None), layer("near %s" % name, painted(tones[3], *out_near) if out_near else [], outline=tones[0] if out_near else None))


def stronger(t, frame, tones=("4a1008", "c03a10", "f48428", "ffc850", "fff4c0")):
    far, near = arrows(t, tones, True, "arrows")
    beat = 0.5 + 0.5 * math.sin(TURN * 2 * t)
    aura = []
    for tone, size in ((tones[1], 1.0), (tones[2], 0.84)):
        edge = []
        for k in range(36):
            a = TURN * k / 36
            jag = 1 + (0.10 if k % 2 else -0.05) + 0.05 * math.sin(TURN * 3 * t + 5 * k)
            edge.append((X + 35 * size * jag * math.cos(a), FEET - 54 + (68 * size * jag if math.sin(a) < 0 else 60 * size) * math.sin(a)))
        aura += painted(tone, edge)
    return layer("aura", aura, 70 + 40 * beat) + far + person(Avatar(X, FEET, hands=((-25, 117 + 3 * beat), (25, 117 + 3 * beat)), feet=((-14, 3), (14, 3)), sink=3 - beat, chest=1.08 + 0.03 * beat, eyes="angry", mouth="grit"), ("501c1c", "a04430", "e88c50"), 0.25) + near + layer("ring", painted(tones[3], ring(X, FEET + 2, 30 + 3 * beat, 8 + beat, 1.4)), 220)


def weaker(t, frame, tones=("14102a", "3c2c70", "6c58b0", "a898e0", "e0d8ff")):
    far, near = arrows(t, tones, False, "arrows")
    drag = [ribbon([(X - 22 + 11 * n, FEET - 92 + 14 * math.sin(2 * n)), (X - 23 + 11 * n, FEET - 50), (X - 24 + 11.5 * n, FEET - 4)], [0.4, 1.2 + 0.6 * math.sin(TURN * t + n), 0.4]) for n in range(5)]
    return layer("dark", painted(tones[1], ellipse(X, FEET + 2, 32 + 2 * math.sin(TURN * t), 9, 28), ellipse(X, FEET + 2, 22, 6, 24)), 170) + far + person(Avatar(X, FEET + 1.5, hands=((-20, 47), (22, 45)), lean=0.05 * math.sin(TURN * t), sink=9 + math.sin(TURN * t), shrug=-4, head=(0, -4), bow=1.0, tilt=0.10 * math.sin(TURN * t), knees="in", eyes="sad", mouth="frown"), ("24203c", "443c70", "6c62a4")) + layer("weight", painted(tones[2], *drag), 110) + near


WIND = ("1c4450", "3c94a4", "84dce0", "d4fbf4", "ffffff")


def hasted(t, frame, tones=WIND):
    lines_far, lines_near = [], []
    for n in range(16):
        life = cycle(t, n, 2)
        y = FEET - 4 - 120 * ((n * 0.618) % 1)
        x = X - 52 + 104 * life
        long = 20 * math.sin(math.pi * life)
        if long > 3:
            (lines_near if n % 3 == 0 else lines_far).append(ribbon([(x - long, y), (x, y + 0.6), (x + 4, y)], [0.2, 1.3, 0.3]))

    def runner(now, x):
        step = TURN * 3 * now
        feet = [(1 + 22 * math.cos(each), 3 + 20 * max(0.0, -math.sin(each))) for each in (step + math.pi, step)]
        return Avatar(x, FEET, hands=[(4 + 20 * math.cos(each), 76 + 10 * math.cos(each)) for each in (step, step + math.pi)], feet=feet, lean=0.25, sink=7 + 2.5 * math.cos(2 * step), knees="right", look=2.0, eyes="angry", mouth="flat")

    out = []
    for n in (3, 2, 1):
        out += layer("ghost %d" % n, runner(t - 0.02 * n, X - 8 * n).lines((tones[0], tones[1], tones[1]), 1.0), 95 - 24 * n)
    who, wings = runner(t, X + 2), []
    for leg in who.legs:
        flap = 0.25 * math.sin(TURN * 2 * t)
        for k in range(3):
            wings.append(put([(0, 0), (-8 - 2 * k, -6 + 1.5 * k), (-17 + 3 * k, -7 + 4 * k), (-9, 0.5 + 2 * k)], leg[2][0] - 3, leg[2][1] - 2, 1.0, flap + 0.2 * k))
    return layer("far lines", painted(tones[2], *lines_far), 200) + out + person(who) + layer("wings of the feet", painted(tones[3], *wings), outline=tones[0]) + layer("near lines", painted(tones[3], *lines_near) if lines_near else [], 230)


def slowed(t, frame, tones=("3a2c1a", "7a6038", "b89858", "e8d098", "fff6d8")):
    """Mud holds his feet, and a shell goes round his head."""
    mud = [(X + (34 + 2 * math.sin(4 * a + TURN * t)) * math.cos(a), FEET + 3 + 10 * math.sin(a)) for a in (TURN * k / 30 for k in range(30))]
    pull = [ribbon([(X + a, FEET + 4), (X + a * 0.9, FEET - 12 - 5 * math.sin(TURN * t + n)), (X + a * 0.72, FEET - 26 - 7 * math.sin(TURN * t + n))], [5, 2.4, 0.6]) for n, a in enumerate((-19, -9, 9, 19))]
    bubbles = [ellipse(X + 24 * math.sin(2.4 * n), FEET + 4 + 4 * math.cos(3 * n), 3.4 * math.sin(math.pi * cycle(t, n)), 2.4 * math.sin(math.pi * cycle(t, n)), 10) for n in range(5)]
    a = TURN * t
    sx, sy, face = X + 27 * math.cos(a), FEET - 132 + 6 * math.sin(a), -1 if math.sin(a) > 0 else 1
    shell = painted(tones[2], put([(-10, 5), (9, 5), (13, 1), (12.5, -4), (10.5, -4), (10, 0), (7, 2), (-4, 2.5)], sx, sy, 1)) if face > 0 else painted(tones[2], put([(10, 5), (-9, 5), (-13, 1), (-12.5, -4), (-10.5, -4), (-10, 0), (-7, 2), (4, 2.5)], sx, sy, 1))
    shell += painted("8c4c2c", ellipse(sx - face, sy - 3, 7.5, 7, 16)) + painted("d08850", ribbon([(sx - face + (6 - 0.5 * k) * math.cos(0.62 * k), sy - 3 + (5.6 - 0.46 * k) * math.sin(0.62 * k)) for k in range(12)], [0.8] * 12))
    behind = math.sin(a) <= 0
    return (layer("mud", drawn((tones[0], [mud]), (tones[1], [[(X + (x - X) * 0.84, FEET + 3 + (y - FEET - 3) * 0.78) for x, y in mud]]))) + layer("far snail", shell if behind else [], outline=EDGE if behind else None) + person(Avatar(X, FEET + 2, hands=((-41, 82 + 9 * math.sin(TURN * t)), (41, 82 - 9 * math.sin(TURN * t))), feet=((-10, 3 + 5 * max(0.0, math.sin(TURN * t))), (10, 3 + 5 * max(0.0, -math.sin(TURN * t)))), lean=0.12 * math.sin(TURN * t), sink=5, bow=0.3, eyes="pain", mouth="grit"), ("342e2c", "66584a", "988468"))
            + layer("pull", painted(tones[1], *pull)) + layer("bubbles", painted(tones[2], *[b for b in bubbles if b[0][0] - b[5][0] > 1]), 230) + layer("near snail", [] if behind else shell, outline=None if behind else EDGE))


SPARK = ("182050", "3a52c8", "7c9cff", "c8dcff", "ffffff")


def shocked(t, frame, tones=SPARK):
    dark, bright = [], []
    for n in range(5):
        chance = random.Random(97 * n + frame)
        y, side = FEET - 16 - 24 * n, 1 if (n + frame) % 2 else -1
        path = [(X + side * (-24 + 9.6 * k) + chance.uniform(-2, 2), y + chance.uniform(-9, 9)) for k in range(6)]
        dark.append(ribbon(path, [2.5, 2.3, 2.1, 1.9, 1.6, 0.5]))
        bright.append(ribbon(path, [1.1, 1.0, 1.0, 0.8, 0.7, 0.3]))
        end = path[-1]
        bright.append(spark(end[0], end[1], 2.6))
    on = frame % 4 < 2
    jerk = 1.3 if frame % 2 else -1.3
    who = Avatar(X + jerk, FEET, hands=((-35, 96 + 3 * jerk), (35, 96 - 3 * jerk)), feet=((-16, 3), (16, 3)), sink=3, tilt=0.04 * jerk, eyes="wide", mouth="open", wild=True)
    # the bones show as the shock goes through
    bones = painted(tones[3], ellipse(*who.on_head(0, 0), 7.5, 8.6, 18), ribbon([who.at(0, 104), who.at(0, 56)], (1.3, 1.3)), ribbon([who.at(-7, 56), who.at(0, 53), who.at(7, 56)], (2.0, 2.0)),
                    *[ribbon([who.at(-11 + k, 94 - 7 * k), who.at(0, 91 - 7 * k), who.at(11 - k, 94 - 7 * k)], (1.0, 1.0)) for k in range(4)], *[ribbon(each, (1.3, 1.3)) for limb in who.arms + who.legs for each in (limb[:2], limb[1:])],
                    *[ellipse(*joint, 2.2, 2.2, 10) for limb in who.arms + who.legs for joint in limb])
    bones += painted(tones[0], *[ellipse(*who.on_head(3.9 * s, 0), 2.1, 2.5, 10) for s in (-1, 1)], ellipse(*who.on_head(0, -4.5), 0.8, 1.1, 6), ribbon([who.on_head(-4, -7.5), who.on_head(4, -7.5)], (0.9, 0.9)))
    return layer("glow", painted(tones[1], ellipse(X, FEET - 54, 38, 70, 28)), 60 if on else 26, True) + person(who, ("10142c", "1c2448", "3a4c8c") if on else CLOTH, 0.9, bones if on else ()) + layer("bolts", drawn((tones[1], dark), (tones[4], bright)))


def shielded(t, frame, tones=("10305c", "2c74c0", "68b4f0", "b8e4ff", "ffffff")):
    far, near = [], []
    for n in range(3):
        a = TURN * (t + n / 3)
        x, y, wide = X + 37 * math.cos(a), FEET - 54 + 5 * math.sin(a), 0.35 + 0.65 * abs(math.sin(a))
        plate = curve([(0, -19), (8, -16), (14, -15), (13, 0), (8, 12), (0, 19), (-8, 12), (-13, 0), (-14, -15), (-8, -16), (0, -19)], 3)
        one = painted(tones[1], put([(p * wide, q) for p, q in plate], x, y)) + painted(tones[2], put([(p * wide * 0.78, q * 0.80) for p, q in plate], x, y)) + painted(tones[3], put([(0, -14), (-9 * wide, -11), (-9 * wide, 0), (0, 13)], x, y)) + painted(tones[4], put(cross(0, -1, 5.5), x, y, 1)if wide > 0.7 else line([(x, y - 8), (x, y + 7)]))
        (near if math.sin(a) > 0 else far).append(one)
    shell = ellipse(X, FEET - 54, 31, 68, 36)
    shine = 0.5 + 0.5 * math.sin(TURN * t)
    return layer("far shields", sum(far, []), 190, outline=tones[0] if far else None) + person(Avatar(X, FEET, hands=((-14, 59), (14, 59)), feet=((-11, 3), (11, 3)), chest=1.03 + 0.02 * math.sin(TURN * t), shrug=math.sin(TURN * t), bow=-0.3, mouth="smile")) + layer("shell", painted(tones[2], shell), 38 + 20 * shine) + layer("edge", painted(tones[3], ribbon(shell + shell[:1], [0.9] * 37)), 150 + 60 * shine) + layer("near shields", sum(near, []), 240, outline=tones[0] if near else None)


def silenced(t, frame, tones=("2c0a1c", "8c1c4c", "e04080", "ffa8c8", "ffffff")):
    pop = 1 + 0.06 * math.sin(TURN * 2 * t)
    x, y = X, FEET - 136
    bubble = curve([(-17, 0), (-15, -9), (0, -13), (15, -9), (17, 0), (14, 8), (4, 11), (0, 18), (-4, 11), (-14, 8), (-17, 0)], 4)
    mark = drawn((tones[4], [put(bubble, x, y, pop)]), ("2c3040", [ellipse(x + 7 * k, y - 1, 1.9 * (1 + 0.35 * math.sin(TURN * (t - 0.12 * k))), 1.9 * (1 + 0.35 * math.sin(TURN * (t - 0.12 * k))), 9) for k in (-1, 0, 1)]),
                 (tones[2], [ring(x, y - 1, 14 * pop, 14 * pop, 1.8), ribbon([(x - 10 * pop, y - 11 * pop), (x + 10 * pop, y + 9 * pop)], (1.9, 1.9))]))
    who = Avatar(X, FEET, hands=((-8, 97), (31, 104 + 5 * math.sin(TURN * 2 * t))), head=(1.5 * math.sin(TURN * 2 * t), 0), shrug=1.0, eyes="wide", mouth="none")
    over, mouth = who.on_head(0, -6.5)
    band = painted(tones[2], ribbon([(over - 8, mouth), (over + 8, mouth)], (2.4, 2.4))) + painted(tones[3], line([(over - 7, mouth - 1), (over + 5, mouth - 1)])) + painted(tones[1], *[ribbon([(over + k - 2, mouth - 2), (over + k + 2, mouth + 2)], (0.6, 0.6)) for k in (-5, 0, 5)])
    waves = [ring(X, FEET - 99, 13 + 15 * life, 9 + 11 * life, 1.1 * (1 - life) + 0.2, -0.5, 0.5, 10) for life in (cycle(t, n, 1, 0.5) for n in range(2))] + [ring(X, FEET - 99, 13 + 15 * life, 9 + 11 * life, 1.1 * (1 - life) + 0.2, math.pi - 0.5, math.pi + 0.5, 10) for life in (cycle(t, n, 1, 0.5) for n in range(2))]
    return person(who, marks=band) + layer("waves", painted(tones[2], *waves), 190) + layer("mark", mark, outline=tones[0])


def charmed(t, frame, tones=("5c0c34", "d02c70", "ff6ca0", "ffb8d4", "ffffff")):
    def heart(x, y, s, turn=0.0):
        return put(curve([(0, 1.1), (-1.05, 0.05), (-1.0, -0.72), (-0.45, -0.98), (0, -0.48), (0.45, -0.98), (1.0, -0.72), (1.05, 0.05), (0, 1.1)], 4), x, y, s, turn)

    far, near = [], []
    for n in range(9):
        life = cycle(t, n)
        s = (3.2 + 3.4 * ((n * 0.618) % 1)) * math.sin(math.pi * life) ** 0.7
        if s > 1.4:
            (near if n % 2 else far).append(heart(X + 30 * math.sin(2.4 * n) + 5 * math.sin(TURN * life), FEET - 18 - 112 * life, s, 0.25 * math.sin(TURN * life + n)))
    beat = 1 + 0.16 * max(0.0, math.sin(TURN * 2 * t)) ** 2
    sway = math.sin(TURN * t)
    who = Avatar(X, FEET, hands=((-3, 86), (3, 86)), lean=0.06 * sway, tilt=0.10 * sway, sink=2 + sway, knees="in", shrug=2, eyes="none", mouth="smile")
    eyes = [heart(*who.on_head(k, -0.5), 2.3 * beat) for k in (-4.7, 4.7)]
    return layer("far hearts", painted(tones[1], *far) if far else [], outline=tones[0] if far else None) + person(who, ("4c2440", "8c3c68", "d06c98"), 0.2) + layer("eyes", painted(tones[2], *eyes)) + layer("big heart", drawn((tones[2], [heart(X, FEET - 138, 10.5 * beat)]), (tones[3], [heart(X - 3.4, FEET - 141, 3.4 * beat)])), outline=tones[0]) + layer("near hearts", painted(tones[3], *near) if near else [], outline=tones[1] if near else None)


def petrified(t, frame, tones=("2c2a30", "5c5862", "8c8894", "c0bcc8", "e8e4f0")):
    cracks = painted("2c2a30", *[line([(X + a * 0.86, FEET - b * 0.86) for a, b in path]) for path in ([(-20, 92), (-8, 84), (-10, 70), (2, 62)], [(2, 62), (14, 66), (20, 58)], [(2, 62), (-2, 44), (4, 30), (8, 10)], [(-9, 118), (-2, 112), (3, 116), (8, 108)], [(-10, 40), (-6, 22)])])
    moss = painted("5c7c3c", *[ellipse(X + a, FEET - b, s, s * 0.6, 9) for a, b, s in ((-13, 82, 4), (-10, 84, 3), (12, 46, 3.5), (-8, 3, 4), (9, 2, 3.4))])
    fall = [[(x - s, y), (x, y - s), (x + s, y + 0.3 * s), (x, y + s)] for x, y, s in ((X + 19 * math.sin(2.4 * n), FEET - 84 + 88 * cycle(t, n) ** 2, 1.9 * (1 - 0.5 * cycle(t, n))) for n in range(7))]
    dust = [(X + 24 * math.sin(2.4 * n), FEET + 2, 4.5 * math.sin(math.pi * cycle(t, n))) for n in range(7)]
    shine = spark(X - 15, FEET - 90, 5.0 * max(0.0, math.sin(TURN * t)) ** 3)
    return person(Avatar(X, FEET, hands=((-40, 86), (27, 118)), feet=((-10, 3), (11, 3)), lean=-0.07, tilt=-0.10, sink=3, eyes="wide", mouth="open"), (tones[1], tones[2], tones[3]), 0.93, cracks + moss) + layer("pieces", painted(tones[3], *fall), outline=tones[0]) + layer("dust", puffs(dust, (tones[1], tones[2])), 130) + layer("glint", painted("ffffff", shine) if abs(shine[0][0] - shine[4][0]) > 1.5 else [])


def unseen(t, frame, tones=("10283c", "2c6c94", "70c4e0", "c8f4ff", "ffffff")):
    """The person is clear as glass, and a line of light goes over the body."""
    high = FEET + 8 - 140 * ((t * 1.0) % 1.0)
    lines = painted(tones[3], [(X - 40, high), (X + 40, high - 8), (X + 40, high - 2), (X - 40, high + 6)]) + painted(tones[2], [(X - 40, high + 9), (X + 40, high + 1), (X + 40, high + 3), (X - 40, high + 11)])
    step = math.sin(TURN * t)
    who = Avatar(X, FEET, hands=((-39, 72 + 3 * step), (4, 107)), feet=((-11, 3 + 7 * max(0.0, step)), (11, 3 + 7 * max(0.0, -step))), lean=0.07 * step, sink=9, look=1.5 * step)
    shape = who.lines((tones[0], tones[1], tones[2]), 0.85, lines)
    waves = []
    for n in range(6):
        y = FEET - 12 - 20 * n
        waves.append(ribbon([(X - 21 + 7 * k, y + 2.0 * math.sin(TURN * 2 * t + k + 2 * n)) for k in range(7)], [0.2, 0.6, 0.8, 0.9, 0.8, 0.6, 0.2]))
    dots = [spark(X + 30 * math.sin(2.4 * n), FEET - 118 * ((n * 0.618) % 1), 2.4 * max(0.0, math.sin(TURN * (t + n / 9)))) for n in range(9)]
    return layer("figure", shape, 125, outline=tones[2]) + layer("bends", painted(tones[3], *waves), 120) + layer("dots", painted(tones[3], *[d for d in dots if abs(d[0][0] - d[4][0]) > 0.8]))


def marked(t, frame, tones=("2c0606", "a01818", "f04030", "ffa880", "ffffff")):
    """The mark of a hunter: a sight that goes round him, and a skull of light over his head."""
    size = 1 + 0.10 * math.sin(TURN * 2 * t)
    x, y = X, FEET - 52
    sight = [ring(x, y, 33 * size, 33 * size, 1.6, TURN * (t + k / 4) * 1.0 + 0.25, TURN * (t + k / 4) * 1.0 + 1.32, 14) for k in range(4)] + [ring(x, y, 24 * size, 24 * size, 0.8)]
    ticks = [ribbon([(x + 34 * size * math.cos(a), y + 34 * size * math.sin(a)), (x + 27 * size * math.cos(a), y + 27 * size * math.sin(a))], (2.2, 0.4)) for a in (k * math.pi / 2 for k in range(4))]
    arrow = put([(0, 11), (-10, -3), (-4.5, -3), (-4.5, -13), (4.5, -13), (4.5, -3), (10, -3)], X, FEET - 134 + 4 * math.sin(TURN * 2 * t), 1)
    glance = max(-1.0, min(1.0, 1.8 * math.sin(TURN * t)))
    return person(Avatar(X, FEET, hands=((-29, 104), (29, 104)), feet=((-12, 3), (12, 3)), lean=-0.05 * glance, sink=4, shrug=2, look=2.0 * glance, eyes="wide", mouth="frown")) + layer("sight", drawn((tones[2], sight), (tones[3], ticks)), 225) + layer("middle", painted(tones[3], ellipse(x, y, 2.6, 2.6, 10)), outline=tones[0]) + layer("arrow", drawn((tones[2], [arrow]), (tones[3], [put([(-3, -11), (0, -11), (0, 5), (-3, 1)], X, FEET - 134 + 4 * math.sin(TURN * 2 * t), 1)])), outline=tones[0])


def doomed(t, frame, tones=("0c0814", "2c1c48", "5c3c90", "a080e0", "e8dcff")):
    """Shadows with eyes go round a person."""
    def shade(x, y, s, face):
        body = put([(-6 * face, -7), (3 * face, -10), (9 * face, -4), (8 * face, 4), (1 * face, 7), (-9 * face, 5), (-20 * face, 9 + 3 * math.sin(TURN * 2 * t)), (-13 * face, 0)], x, y, s)
        return painted(tones[2], body) + painted(tones[1], put([(-4 * face, -5), (3 * face, -7.5), (6.6 * face, -3), (6 * face, 3), (0, 5), (-12 * face, 4)], x, y, s)) + painted("ffe070", ellipse(x + 3.5 * face * s, y - 2.5 * s, 1.5 * s, 1.1 * s, 8), ellipse(x + 7 * face * s, y - 2 * s, 1.2 * s, 1.0 * s, 8))

    far, near = [], []
    for n in range(3):
        a = TURN * (t + n / 3)
        x, y = X + 34 * math.cos(a), FEET - 32 - 34 * n + 6 * math.sin(a)
        (near if math.sin(a) > 0 else far).extend(shade(x, y, 1.0 + 0.12 * math.sin(a), -1 if math.sin(a) > 0 else 1))
    smoke = [(X + 26 * math.sin(2.4 * n), FEET + 2 - 20 * cycle(t, n), 7 * math.sin(math.pi * cycle(t, n))) for n in range(9)]
    return layer("smoke", puffs(smoke, (tones[0], tones[1])), 190) + layer("far shades", far, 210) + person(Avatar(X + (0.5 if frame % 2 else -0.5), FEET, hands=((-14, 126), (14, 126)), sink=11 + math.sin(TURN * t), head=(0, -3), knees="in", bow=0.5, look=1.5 * math.sin(TURN * t), eyes="wide", mouth="frown"), ("241c38", "443868", "7464a4"), 0.35) + layer("near shades", near, 240)


STATES = {"burning": burning, "frozen": frozen, "poisoned": poisoned, "stunned": stunned, "asleep": asleep, "bleeding": bleeding, "healed": healed, "stronger": stronger, "weaker": weaker, "hasted": hasted, "slowed": slowed, "shocked": shocked,
          "shielded": shielded, "silenced": silenced, "charmed": charmed, "petrified": petrified, "unseen": unseen, "marked": marked, "doomed": doomed}

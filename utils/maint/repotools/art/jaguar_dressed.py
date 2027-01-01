# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the jaguar warrior: jaguar_dressed.py <out.macro>

He is a warrior of the Mexica in the year 1500. His suit is the coat of a jaguar, and his face looks out of its mouth. He has an
atlatl, which throws a long dart, and a shield with feathers. His macuahuitl is a club of wood with a core of bone. Its two edges
are blades of obsidian.
"""

import math
import random
import sys

from duelist_figure import ANKLE, side_foot, EDGE, FOREARM, HEAD, HIP_HIGH, HIPS, SHOULDER_HIGH, SHOULDERS, TALL, UPPER_ARM, grip, easy_elbow, hand, head_front, head_side, joint, limb, neck, shaft_arm, SKIN_HAND
from hero_parts import BARE, LEATHER, arm, coat_front, coat_side, leg, page, tan
from macro_layers import both_sides, curve, ellipse, layer, line, painted, ribbon, shaded, written

PELT = ("a5631c", "dd9a34", "f4c968")
SPOT, HEART, BELLY = "2c170c", "9a5216", "f6e6c0"
WOOD = ("4a2c16", "7e4e28", "b27c48")
BONE = ("9c8f6e", "e0d5b4", "fbf5e2")
GLASS = ("08080e", "1c1c2a", "8a90b8")
GREEN, BLUE, RED, GOLD, WHITE = ("0f4a30", "1f8a54", "62c47e"), ("123a6e", "2468b4", "62a4e0"), ("6e1414", "b8281e", "e86444"), ("946a18", "dca630", "f8dc80"), ("a8a08e", "e6dfce", "fffaf0")
SKIN = ("7c4a2c", "b2764a", "d8a272", "4a2818", ("120e0c", "2e2824"))
CLUB, THROWER, DART = 0.47 * TALL, 0.31 * TALL, 0.80 * TALL


def skin(lines):
    return tan(lines, *SKIN)


def spots(left, right, top, bottom, seed, step=8.0, size=1.0):
    """The marks of a jaguar: broken rings with a dark heart, in rows that are not even."""
    chance, dark, heart = random.Random(seed), [], []
    row, y = 0, top + step / 2
    while y < bottom:
        x = left + (step / 2 if row % 2 else 0)
        while x < right:
            px, py = x + chance.uniform(-1.4, 1.4), y + chance.uniform(-1.2, 1.2)
            heart.append(ellipse(px, py, 1.9 * size, 1.6 * size, 8))
            first = chance.uniform(0, 6.3)
            for part in range(3):
                a = first + part * 2.1
                dark.append(ribbon([(px + 2.7 * size * math.cos(a + bit), py + 2.3 * size * math.sin(a + bit)) for bit in (0, 0.5, 1.0, 1.4)], [0.75 * size] * 4))
            x += step
        y += step * 0.82
        row += 1
    return painted(HEART, *heart) + painted(SPOT, *dark)


def furred(lines, left, right, top, bottom, seed, size=0.8):
    """A limb of the suit with its marks. The marks stay on the limb, because its pixels alone take them."""
    return lines + ["ink-lock-alpha"] + spots(left, right, top, bottom, seed, 7.0, size) + ["ink-simple"]


def along(points, count):
    """Places at even steps along some bones."""
    out = []
    for (x, y), (to_x, to_y) in zip(points, points[1:]):
        out += [(x + (to_x - x) * step / count, y + (to_y - y) * step / count) for step in range(count)]
    return out


def marks(points, half, seed):
    """Small marks along a limb."""
    chance, dark = random.Random(seed), []
    for x, y in along(points, 6):
        for _ in range(2):
            px, py = x + chance.uniform(-half, half), y + chance.uniform(-2, 2)
            dark.append(ellipse(px, py, chance.uniform(0.9, 1.6), chance.uniform(0.8, 1.3), 7))
    return painted(SPOT, *dark)


def fur_arm(name, shoulder, wrist, way, elbow=None, seed=1, over=True):
    elbow = elbow or joint(shoulder, wrist, UPPER_ARM, FOREARM, way)
    out = arm(name, shoulder, wrist, way, elbow, upper=PELT, lower=PELT, trim=RED[1], over=over)
    return out + marks([shoulder, elbow, wrist], 3.0, seed)


def fur_leg(name, hip, ankle, way, toe, pitch=0.0, air=False, seed=3):
    """The suit goes to the shin. Below it are bare skin and a sandal."""
    out = leg(name, hip, ankle, way, toe, pitch, air, upper=PELT, lower=BARE, shoe=BARE)
    at = side_foot(ankle, toe, pitch, air)[2] if toe else lambda across, down, flat=ankle: (flat[0] + across, flat[1] + down)
    ankle = at(0, 0)
    knee = joint(hip, ankle, 48, 48.2, way)
    low = (knee[0] + (ankle[0] - knee[0]) * 0.52, knee[1] + (ankle[1] - knee[1]) * 0.52)
    out = skin(out) + limb(name + " of the suit", [hip, knee, low], ([9.6, 10.2, 9.4, 8.2, 7.8], [7.8, 8.2, 7.6, 7.0]), PELT) + marks([hip, knee, low], 4.6, seed)
    out += painted(RED[1], ribbon([(low[0] - 7, low[1]), (low[0] + 7, low[1])], (1.4, 1.4)))
    return out + painted(WHITE[1], ribbon([at(-5, -3), at(5, -3)], (1.2, 1.2)), ribbon([at(-5, 3), at(5, 3)], (1.0, 1.0)))


def suit_front(x, ground, back=False):
    top, hip = ground - SHOULDER_HIGH, ground - HIP_HIGH
    inside = spots(x - 22, x + 24, top - 4, hip - 4, 5)
    if not back:
        inside = painted(BELLY, [(x - 7, top + 2), (x + 7, top + 2), (x + 8, hip - 8), (x - 8, hip - 8)]) + spots(x - 22, x - 7, top, hip - 4, 5) + spots(x + 11, x + 25, top, hip - 4, 6)
    out = coat_front(x, ground, PELT, 8, 19, belt=None, inside=inside, name="suit")
    # the cloth at his hips, with its knot
    cloth = [(x - 8, hip - 8), (x + 8, hip - 8), (x + 10, hip + 30), (x, hip + 36), (x - 10, hip + 30)]
    lines = painted(WHITE[0], [(x + 3, hip - 8), (x + 12, hip - 8), (x + 12, hip + 38), (x + 3, hip + 38)]) + painted(RED[1], [(x - 12, hip + 20), (x + 12, hip + 20), (x + 12, hip + 24), (x - 12, hip + 24)]) + painted(GREEN[1], [(x - 12, hip + 26), (x + 12, hip + 26), (x + 12, hip + 28), (x - 12, hip + 28)])
    out += layer("cloth of the hips", shaded(painted(WHITE[1], cloth), lines), EDGE)
    return out + layer("sash", shaded(painted(RED[1], [(x - 18, hip - 14), (x, hip - 12), (x + 18, hip - 14), (x + 18.5, hip - 6), (x, hip - 4), (x - 18.5, hip - 6)]), painted(RED[2], line([(x - 17, hip - 13), (x, hip - 11)])) + painted(RED[0], line([(x, hip - 5), (x + 18, hip - 7)]))), EDGE)


def suit_side(x, top, hip):
    out = coat_side(x, top, hip, PELT, 8, belt=None, inside=spots(x - 12, x + 15, top - 2, hip - 4, 8), name="suit")
    tail = curve([(x + 11, hip - 2), (x + 21, hip + 14), (x + 19, hip + 36), (x + 27, hip + 50)], 5)
    out = layer("tail", shaded(painted(PELT[1], ribbon(tail, [3.2 - 0.06 * step for step in range(len(tail))])), painted(SPOT, *[ribbon([(px - 4, py), (px + 4, py)], (0.9, 0.9)) for px, py in tail[3::3]])), EDGE) + out
    cloth = [(x - 12, hip - 8), (x - 3, hip - 8), (x - 4, hip + 30), (x - 15, hip + 28)]
    out += layer("cloth of the hips", shaded(painted(WHITE[1], cloth), painted(RED[1], [(x - 18, hip + 17), (x, hip + 17), (x, hip + 21), (x - 18, hip + 21)]) + painted(GREEN[1], [(x - 18, hip + 23), (x, hip + 23), (x, hip + 25), (x - 18, hip + 25)])), EDGE)
    return out + layer("sash", shaded(painted(RED[1], [(x - 13, hip - 14), (x + 11.5, hip - 15), (x + 11.5, hip - 6), (x - 13, hip - 5)]), painted(RED[2], line([(x - 12, hip - 13), (x + 2, hip - 14)]))), EDGE)


def plume(x, y, lean, count=7, long=42):
    """Long green feathers of the quetzal behind the head."""
    out = []
    for number in range(count):
        part = number / (count - 1) - 0.5
        angle = -math.pi / 2 + lean + part * 1.5
        end = (x + long * (1 - 0.35 * abs(part)) * math.cos(angle), y + long * (1 - 0.35 * abs(part)) * math.sin(angle))
        bend = ((x + end[0]) / 2 + 3 * part, (y + end[1]) / 2 - 2)
        path = curve([(x + 5 * part, y), bend, (end[0] + 5 * lean, end[1] + 3 * abs(lean))], 5)
        wide = [1.0 + 2.3 * math.sin(math.pi * min(1.0, 0.15 + step / len(path))) for step in range(len(path))]
        tone = GREEN if number % 2 == 0 else BLUE
        out += layer("feather", shaded(painted(tone[1], ribbon(path, wide)), painted(tone[2], line(path)) + painted(tone[0], line([(px + 1.5, py + 1) for px, py in path]))), EDGE)
    return out


def jaguar_front(x, chin, back=False):
    """The head of the jaguar. His face is in its open mouth, below its teeth."""
    out = plume(x, chin - 36, 0.0)
    for side in (-1, 1):
        out += layer("ear of the jaguar", shaded(painted(PELT[1], ellipse(x + side * 15, chin - 42, 5.4, 5.6, 14)), painted(SPOT, ellipse(x + side * 15, chin - 41, 2.9, 3.2, 10))), EDGE)
    if back:
        shape = [(x + across, y) for across, y in both_sides(curve([(0, chin - 48), (12, chin - 45), (18, chin - 34), (17.5, chin - 18), (12.5, chin - 5), (13, chin + 3), (19, chin + 10), (9, chin + 14), (0, chin + 15)], 4), 0)]
        return out + layer("head of the jaguar", shaded(painted(PELT[1], shape), painted(PELT[0], [(x + 7, chin - 50), (x + 22, chin - 50), (x + 22, chin + 12), (x + 7, chin + 12)]) + spots(x - 17, x + 19, chin - 46, chin + 14, 9) + painted(SPOT, line([(x, chin - 46), (x, chin - 6)]))), EDGE)
    outer = curve([(0, chin - 47), (12, chin - 45), (18.5, chin - 34), (19, chin - 15), (17, chin + 2), (11, chin + 9), (0, chin + 12)], 4)
    inner = curve([(0, chin + 4), (8, chin + 2), (12, chin - 8), (12, chin - 20), (9, chin - 27), (0, chin - 28)], 4)
    shape = [(x + a, y) for a, y in outer] + [(x - a, y) for a, y in outer[::-1]] + [(x - a, y) for a, y in inner[::-1]] + [(x + a, y) for a, y in inner]
    lines = painted(PELT[0], [(x + 9, chin - 50), (x + 22, chin - 50), (x + 22, chin + 14), (x + 7, chin + 14), (x + 14, chin - 10)]) + spots(x - 18, x + 20, chin - 46, chin + 10, 9, 7.0, 0.75)
    lines += painted(BELLY, [(x - 8, chin - 34), (x + 8, chin - 34), (x + 10, chin - 27), (x - 10, chin - 27)]) + painted("3a1410", [(x - 3.4, chin - 37), (x + 3.4, chin - 37), (x, chin - 32.5)])
    for side in (-1, 1):
        lines += painted(SPOT, ellipse(x + side * 9, chin - 39, 3.6, 2.6, 12)) + painted("c8e05a", ellipse(x + side * 9, chin - 39, 2.4, 1.7, 10)) + painted("14100c", [(x + side * 9, chin - 40), (x + side * 9, chin - 38.4)])
    out += layer("head of the jaguar", shaded(painted(PELT[1], shape), lines), EDGE)
    teeth = [[(x + side * a - 1.3, chin - 28), (x + side * a + 1.3, chin - 28), (x + side * a, chin - 28 + long)] for side in (-1, 1) for a, long in ((2, 2.6), (5, 2.8), (8.5, 7.0))]
    low = [[(x + side * a - 1.2, chin + 4), (x + side * a + 1.2, chin + 4), (x + side * a, chin + 4 - long)] for side in (-1, 1) for a, long in ((2, 2.0), (6.5, 5.0))]
    return out + layer("teeth of the jaguar", painted(BONE[2], *teeth, *low), EDGE)


def jaguar_side(x, chin):
    """The head of the jaguar from the side, with its jaws before and under his face."""
    out = plume(x + 6, chin - 36, 0.55)
    shape = curve([(x - 23, chin - 30), (x - 22, chin - 37), (x - 13, chin - 42), (x - 6, chin - 48), (x + 6, chin - 48), (x + 16, chin - 40), (x + 19, chin - 24), (x + 18, chin - 4), (x + 14, chin + 9), (x + 2, chin + 11), (x - 1, chin + 3), (x + 4, chin - 6), (x + 5, chin - 20), (x, chin - 27), (x - 11, chin - 27), (x - 20, chin - 26)], 4)
    lines = painted(PELT[0], [(x + 8, chin - 50), (x + 22, chin - 46), (x + 22, chin + 14), (x + 7, chin + 14), (x + 11, chin - 20)]) + spots(x - 10, x + 20, chin - 47, chin + 9, 12, 7.0, 0.75)
    lines += painted(BELLY, [(x - 25, chin - 34), (x - 12, chin - 33), (x - 8, chin - 27), (x - 25, chin - 25)]) + painted("3a1410", [(x - 25, chin - 39), (x - 20, chin - 38), (x - 22, chin - 33), (x - 25, chin - 33)])
    lines += painted(SPOT, ellipse(x - 8, chin - 39, 3.4, 2.5, 12)) + painted("c8e05a", ellipse(x - 8.5, chin - 39, 2.2, 1.6, 10)) + painted("14100c", [(x - 9, chin - 40), (x - 9, chin - 38.4)])
    out += layer("head of the jaguar", shaded(painted(PELT[1], shape), lines), EDGE)
    out += layer("ear of the jaguar", shaded(painted(PELT[1], ellipse(x + 7, chin - 47, 4.6, 5.8, 14)), painted(SPOT, ellipse(x + 6.4, chin - 46, 2.3, 3.4, 10))), EDGE)
    jaw = curve([(x + 6, chin + 9), (x - 6, chin + 10), (x - 16, chin + 6), (x - 17, chin + 2), (x - 8, chin + 4), (x + 4, chin + 2)], 4)
    out += layer("jaw of the jaguar", shaded(painted(PELT[1], jaw), painted(BELLY, [(x - 18, chin + 5), (x + 4, chin + 7), (x + 4, chin + 13), (x - 18, chin + 12)])), EDGE)
    teeth = [[(x + a - 1.3, chin - 27), (x + a + 1.3, chin - 27), (x + a, chin - 27 + long)] for a, long in ((-20, 3.4), (-16.5, 7.4), (-12, 3.0), (-8, 2.6))] + [[(x + a - 1.2, chin + 3.5), (x + a + 1.2, chin + 3.5), (x + a, chin + 3.5 - long)] for a, long in ((-15, 5.0), (-11, 2.4))]
    return out + layer("teeth of the jaguar", painted(BONE[2], *teeth), EDGE)


def paint(x, chin, side=False):
    """The paint on his face: a dark band over the eyes, and a yellow one below it."""
    if side:
        return painted("2a1612", ribbon([(x - 10, chin - 13), (x - 2, chin - 13)], (1.2, 1.0)))
    return painted("2a1612", ribbon([(x - 10, chin - 13), (x - 3, chin - 12)], (1.1, 0.8)), ribbon([(x + 3, chin - 12), (x + 10, chin - 13)], (0.8, 1.1)))


def macuahuitl(foot, angle):
    """The club. `foot` is the end of its grip. A core of bone goes through the wood, and the blades are in its two edges."""
    def at(along, aside=0.0):
        return foot[0] + along * math.cos(angle) - aside * math.sin(angle), foot[1] + along * math.sin(angle) + aside * math.cos(angle)

    start, end = 30.0, CLUB
    blades, light = [], []
    for side in (-1, 1):
        for number in range(7):
            a = start + 3 + number * (end - start - 8) / 7
            b = a + (end - start - 8) / 7 - 1.0
            blades.append([at(a, side * 5), at(a + 0.6, side * 10.4), at((a + b) / 2, side * 11.4), at(b - 0.4, side * 10.2), at(b, side * 5)])
            light.append(line([at(a + 1.4, side * 9.6), at((a + b) / 2, side * 10.4)]))
    out = layer("blades of obsidian", shaded(painted(GLASS[1], *blades), painted(GLASS[0], *[[each[0], each[1], each[2]] for each in blades]) + painted(GLASS[2], *light)), EDGE)
    wood = [at(-2, -2.6), at(24, -2.4), at(31, -6.4), at(end - 3, -7.0), at(end + 1, -3.4), at(end + 1, 3.4), at(end - 3, 7.0), at(31, 6.4), at(24, 2.4), at(-2, 2.6)]
    lines = painted(WOOD[0], [at(-3, 1), at(end + 2, 1), at(end + 2, 8), at(-3, 8)]) + painted(WOOD[2], line([at(33, -5), at(end - 5, -5.4)]))
    core = [at(33, -1.9), at(end - 5, -2.4), at(end - 2, 0), at(end - 5, 2.4), at(33, 1.9), at(30, 0)]
    lines += painted(BONE[0], core) + painted(BONE[1], [at(33, -1.9), at(end - 5, -2.4), at(end - 2, 0), at(end - 5, 1.2), at(33, 0.9), at(30, 0)]) + painted(WOOD[0], *[line([at(a, -2.2), at(a + 2, 0), at(a, 2.2)]) for a in range(40, int(end) - 6, 9)])
    out += layer("macuahuitl", shaded(painted(WOOD[1], wood), lines), EDGE)
    wraps = [line([at(a, -2.8), at(a + 2.4, 2.8)]) for a in range(0, 22, 4)]
    out += layer("grip of the club", shaded(painted(RED[1], ribbon([at(-1), at(22)], (2.9, 2.7))), painted(RED[0], *wraps)), EDGE)
    return out + layer("cord of the club", painted(GREEN[1], ribbon([at(-2), at(-7, 2.4)], (1.1, 1.1)), ellipse(*at(-10, 3), 2.8, 2.8, 10)), EDGE)


def atlatl(hold, angle):
    """The thrower. `hold` is the hand, and `angle` the direction from the hand to the hook. It gives the layers and the hook."""
    def at(along, aside=0.0):
        return hold[0] + along * math.cos(angle) - aside * math.sin(angle), hold[1] + along * math.sin(angle) + aside * math.cos(angle)

    shape = [at(-9, -2.4), at(4, -3.2), at(THROWER - 8, -2.2), at(THROWER, -1.6), at(THROWER, 1.6), at(THROWER - 8, 2.2), at(4, 3.2), at(-9, 2.4)]
    lines = painted(WOOD[0], [at(-10, 0.6), at(THROWER + 1, 0.4), at(THROWER + 1, 4), at(-10, 4)]) + painted(GOLD[1], *[ribbon([at(a, -3), at(a, 3)], (0.9, 0.9)) for a in (12, 18, THROWER - 12)])
    out = layer("atlatl", shaded(painted(WOOD[1], shape), lines), EDGE) + layer("hook of the atlatl", painted(BONE[1], [at(THROWER - 6, -1.6), at(THROWER - 1, -5.4), at(THROWER + 1, -1.2)], [at(THROWER - 6, 1.6), at(THROWER - 1, 5.4), at(THROWER + 1, 1.2)]), EDGE)
    return out, at(THROWER - 3)


def dart(nock, angle, long=DART, name="dart"):
    """A long dart with a point of obsidian and with feathers at its end."""
    def at(along, aside=0.0):
        return nock[0] + along * math.cos(angle) - aside * math.sin(angle), nock[1] + along * math.sin(angle) + aside * math.cos(angle)

    out = layer(name, shaded(painted(WOOD[2], ribbon([at(0), at(long)], (1.5, 1.5))), painted(WOOD[1], line([at(0, 1), at(long, 1)])) + painted(RED[1], *[ribbon([at(a, -2), at(a, 2)], (1.2, 1.2)) for a in (26, 31)])), EDGE)
    for tone, first, wide in ((GREEN, 4, 5.0), (RED, 15, 4.2)):
        out += layer("feathers of the " + name, shaded(painted(tone[1], [at(first, 0), at(first + 2, -wide), at(first + 9, -wide * 0.8), at(first + 12, 0), at(first + 9, wide * 0.8), at(first + 2, wide)]), painted(tone[0], line([at(first), at(first + 12)])) + painted(tone[2], line([at(first + 3, -wide * 0.7), at(first + 9, -wide * 0.5)]))), EDGE)
    point = [at(long - 3, -1.6), at(long + 2, -3.6), at(long + 15, 0), at(long + 2, 3.6), at(long - 3, 1.6)]
    return out + layer("point of the " + name, shaded(painted(GLASS[1], point), painted(GLASS[0], [at(long - 3, 0), at(long + 15, 0), at(long + 2, 4), at(long - 3, 2)]) + painted(GLASS[2], line([at(long + 2, -2.4), at(long + 10, -0.6)]), line([at(long, -0.4), at(long + 5, -0.2)]))), EDGE)


def chimalli(x, y):
    """The round shield with a step pattern, and the feathers that hang from it."""
    out = []
    for number in range(9):
        across = -20 + 5 * number
        long = 19 - 0.018 * across * across
        tone = (GREEN, RED, BLUE)[number % 3]
        base = y + math.sqrt(max(0.0, 24 ** 2 - across ** 2)) - 3
        out += layer("feather of the shield", shaded(painted(tone[1], [(x + across - 2.6, base), (x + across + 2.6, base), (x + across + 2.2, base + long), (x + across, base + long + 3), (x + across - 2.2, base + long)]), painted(tone[2], line([(x + across - 0.8, base + 1), (x + across - 0.6, base + long)]))), EDGE)
    steps = [(x - 24, y + 4), (x - 15, y + 4), (x - 15, y - 3), (x - 8, y - 3), (x - 8, y - 10), (x + 8, y - 10), (x + 8, y - 3), (x + 15, y - 3), (x + 15, y + 4), (x + 24, y + 4), (x + 24, y + 11), (x - 24, y + 11)]
    lines = painted(GREEN[1], steps) + painted(GOLD[2], ellipse(x, y + 1, 5.4, 5.4, 16)) + painted(RED[1], ellipse(x, y + 1, 3.2, 3.2, 12)) + painted(BLUE[1], [(x - 20, y + 14), (x + 20, y + 14), (x + 20, y + 18), (x - 20, y + 18)])
    lines += painted(GOLD[0], [(x + 12, y - 26), (x + 27, y - 26), (x + 27, y - 12), (x + 14, y - 12)])
    face = ellipse(x, y, 25, 25, 40)
    rim = ribbon(face + face[:1], [2.4] * 41)
    return out + layer("shield", shaded(painted(GOLD[1], face), lines + painted(RED[1], rim) + painted(RED[2], line([(x + 24 * math.cos(a), y + 24 * math.sin(a)) for a in (3.4 + 0.2 * step for step in range(7))]))), EDGE)


def tied_shield(elbow, wrist):
    """The shield from its edge, tied to a forearm. Its back lies along the outer side of the arm, and two straps go round the arm."""
    long = math.hypot(wrist[0] - elbow[0], wrist[1] - elbow[1])
    along = (wrist[0] - elbow[0]) / long, (wrist[1] - elbow[1]) / long
    # the outer side of an arm that he holds up before him is the side away from him
    out_x, out_y = along[1], -along[0]
    middle = elbow[0] + 0.52 * long * along[0] + 8.0 * out_x, elbow[1] + 0.52 * long * along[1] + 8.0 * out_y

    def at(aside, down):
        """A place of the shield. `aside` is to his arm, and `down` is to his elbow."""
        return middle[0] - aside * out_x - down * along[0], middle[1] - aside * out_y - down * along[1]

    lines = []
    for number, tone in enumerate((GREEN, RED, BLUE)):
        # a feather hangs straight down from the lower edge
        x, y = at(-3 + 3 * number, 19)
        lines += layer("feather of the shield", painted(tone[1], [(x - 2, y), (x + 2, y), (x + 2.5, y + 21 - 2 * number), (x - 1.5, y + 21 - 2 * number)]), EDGE)
    shape = curve([at(*place) for place in ((2, -25), (-4, -16), (-6, 0), (-4, 16), (2, 25), (4, 16), (3, 0), (4, -16), (2, -25))], 4)
    lines += layer("shield", shaded(painted(GOLD[1], shape), painted(GREEN[1], [at(-8, -4), at(6, -4), at(6, 8), at(-8, 8)]) + painted(RED[1], line([at(2, -24), at(3.4, 0), at(2, 24)]))), EDGE)
    for part in (0.24, 0.80):
        # a strap comes from the back of the shield, goes round the arm, and goes back to the shield
        x, y = elbow[0] + part * long * along[0], elbow[1] + part * long * along[1]
        ends = (x + 5.5 * out_x, y + 5.5 * out_y), (x - 6.0 * out_x, y - 6.0 * out_y)
        lines += layer("strap of the shield", shaded(painted(LEATHER[1], ribbon(ends, (2.3, 2.3))), painted(LEATHER[2], line([(x + 4.5 * out_x + along[0], y + 4.5 * out_y + along[1]), (x - 5.0 * out_x + along[0], y - 5.0 * out_y + along[1])]))), EDGE)
    return lines


def tied_fist(elbow, wrist):
    """The left hand of the arm with the shield: a closed fist with its palm to himself.

    The back of the hand is on the side of the shield, and the thumb is on our side. We see the first finger go over the top and
    curl down to the palm, and the thumb lies across it.
    """
    long = math.hypot(wrist[0] - elbow[0], wrist[1] - elbow[1])
    up_x, up_y = (wrist[0] - elbow[0]) / long, (wrist[1] - elbow[1]) / long

    def at(up, palm):
        """A place of the fist. `up` is from the wrist to the knuckles, and `palm` is from the back of the hand to himself."""
        return wrist[0] + up * up_x - palm * up_y, wrist[1] + up * up_y + palm * up_x

    deep, dark, middle, bright = SKIN_HAND
    shape = curve([at(-1, -3.2), at(4, -4.0), at(9.4, -4.4), at(12.6, -2.4), at(13.2, 1.6), at(12.4, 6.0), at(9.4, 8.6), at(5.0, 8.4), at(2.0, 6.2), at(-1, 3.4)], 4)
    # the finger goes over the top, and its end is under the thumb. Below the thumb is the heel of the hand
    lines = painted(dark, [at(7.4, -5), at(7.4, 9), at(-1.5, 9), at(-1.5, 2.4), at(3.0, 1.0), at(4.0, -5)]) + painted(bright, line([at(10.4, -3.0), at(11.9, -1.4), at(12.0, 2.6), at(11.2, 5.2)]))
    lines += painted(middle, [at(7.2, -5), at(4.4, -2.0), at(-1.5, 0.6), at(-1.5, -5)]) + painted(deep, line([at(9.4, 5.2), at(11.0, 7.6)]))
    thumb = ribbon([at(2.4, -1.6), at(4.6, 0.8), at(6.0, 3.6), at(6.3, 6.6)], [1.8, 2.0, 1.8, 1.4])
    return skin(layer("left hand", shaded(painted(middle, shape), lines), EDGE) + layer("thumb of the fist", shaded(painted(middle, thumb), painted(bright, line([at(4.6, -0.2), at(6.8, 3.2), at(7.0, 6.0)]))), EDGE))


def darts_at_rest(x, y, angle):
    """Three darts and the atlatl, which the hand of the shield holds."""
    out = []
    for step in (-3, 0, 3):
        out += dart((x + step - 40 * math.cos(angle), y - 40 * math.sin(angle)), angle + 0.012 * step, 0.55 * TALL, "dart at rest")
    return out


def standing(x, ground, back=False):
    """The club is in his right hand. His left hand has the shield, and his darts are behind it."""
    top, hip, chin = ground - SHOULDER_HIGH, ground - HIP_HIGH, ground - TALL + HEAD
    right = 1 if back else -1
    out = []
    # the forearm lies along the back of the shield. It goes through one strap, and the fist holds the other
    elbow, left = (x - right * 30, top + 41), (x - right * 46, top + 62)
    shield = (x - right * 45, top + 60)
    if not back:
        out += darts_at_rest(shield[0], shield[1], -math.pi / 2 - 0.10)
    for side in (-1, 1):
        out += fur_leg("leg", (x + side * HIPS, hip), (x + side * (HIPS + 5), ground - ANKLE), -side, 0, seed=3 + side)
    out += skin(neck(x, chin)) + suit_front(x, ground, back)
    if back:
        out += layer("tail", shaded(painted(PELT[1], ribbon(curve([(x + 2, hip - 2), (x + 8, hip + 24), (x + 2, hip + 46), (x + 9, hip + 62)], 5), [3.4 - 0.08 * step for step in range(16)])), painted(SPOT, *[ribbon([(x - 2, hip + y), (x + 14, hip + y)], (0.9, 0.9)) for y in range(8, 60, 7)])), EDGE)
    hold, wrist = (x + right * 62, ground - 138), (x + right * 55, ground - 135)
    out += macuahuitl((hold[0], hold[1] + 12), -math.pi / 2 + right * 0.10)
    out += fur_arm("right arm", (x + right * (SHOULDERS + 1), top + 6), wrist, right, seed=11, over=not back) + skin(grip("right hand", wrist, hold, -math.pi / 2 + right * 0.10, not back))
    if back:
        out = chimalli_back(shield[0], shield[1]) + out
    out += fur_arm("left arm", (x - right * (SHOULDERS + 1), top + 6), left, right, elbow, seed=14)
    out += skin(grip("left hand", left, (left[0] - right * 6, left[1] + 3.5), -math.pi / 2 - right * 0.5, False))
    if back:
        # the strap over the forearm
        middle = ((elbow[0] + left[0]) / 2, (elbow[1] + left[1]) / 2)
        out += layer("strap of the shield", shaded(painted(LEATHER[1], ribbon([(middle[0] - 5, middle[1] + right * -6.5), (middle[0] + 5, middle[1] + right * 6.5)], (2.2, 2.2))), painted(LEATHER[2], line([(middle[0] - 4, middle[1] + right * -5.5), (middle[0] + 4, middle[1] + right * 4.5)]))), EDGE)
        return out + jaguar_front(x, chin, True)
    return out + skin(head_front(x, chin)) + paint(x, chin) + jaguar_front(x, chin) + chimalli(*shield)


def chimalli_back(x, y):
    """The back of the shield: cane, and two straps."""
    face = ellipse(x, y, 25, 25, 40)
    lines = painted(WOOD[1], *[line([(x - 25, y + step), (x + 25, y + step)]) for step in range(-24, 25, 5)], *[line([(x + step, y - 25), (x + step, y + 25)]) for step in range(-24, 25, 8)])
    return darts_at_rest(x, y, -math.pi / 2 + 0.10) + layer("back of the shield", shaded(painted(WOOD[2], face), lines + painted(RED[1], ribbon(face + face[:1], [2.0] * 41))), EDGE)


def profile(x, ground):
    top, hip, chin = ground - SHOULDER_HIGH, ground - HIP_HIGH, ground - TALL + HEAD
    hold, far = (x - 30, ground - 112), (x - 23, ground - 109)
    out = macuahuitl((hold[0] + 1, hold[1] + 12), -math.pi / 2 - 0.16)
    out += fur_arm("right arm", (x + 1, top + 6), far, -1, seed=11) + skin(grip("right hand", far, hold, -math.pi / 2 - 0.16, True))
    for across in (4, 0):
        out += fur_leg("leg", (x + across, hip), (x + across + 1, ground - ANKLE), 1, -1, seed=3 + across)
    out += skin(neck(x + 0.5, chin)) + suit_side(x, top, hip) + skin(head_side(x + 0.5, chin)) + paint(x, chin, True) + jaguar_side(x + 0.5, chin)
    near = (x - 2, top + 54)
    out += fur_arm("left arm", (x + 0.5, top + 6), near, -1, seed=14)
    return out + chimalli(x + 1, top + 62)


def ready(x, ground):
    """The throw in its first moment. The dart lies on the atlatl over his shoulder, and the shield is before him."""
    hip, top = ground - HIP_HIGH + 8, ground - SHOULDER_HIGH + 9
    chin = top - ((TALL - HEAD) - SHOULDER_HIGH)
    shoulder, hold = (x + 4, top + 6), (x + 31, top - 19)
    line_of = math.pi + 0.13
    # the atlatl goes back from the thumb side of his fist, and his palm is thus to us
    thumb = line_of + math.pi
    far, elbow, palm, _ = shaft_arm(shoulder, hold, thumb, easy_elbow(shoulder, hold), UPPER_ARM, FOREARM, True)
    thrower, hook = atlatl(hold, line_of + math.pi - 0.04)
    nock = (hook[0], hook[1] - 2.5)
    out = dart(nock, line_of) + thrower
    out += fur_arm("right arm", shoulder, far, 1, elbow, seed=11) + skin(grip("right hand", far, hold, thumb, palm))
    out += macuahuitl((x + 9, hip - 20), math.pi / 2 - 0.62)
    out += fur_leg("rear leg", (x + 4, hip), (x + 32, ground - ANKLE), 1, -1, seed=5) + fur_leg("lead leg", (x - 2, hip), (x - 27, ground - ANKLE), 1, -1, seed=7)
    out += skin(neck(x + 0.5, chin)) + suit_side(x, top, hip) + skin(head_side(x - 1, chin)) + paint(x - 1.5, chin, True) + jaguar_side(x - 1, chin)
    # two straps hold the shield on his forearm, which goes up before his chest
    elbow, near = (x - 27, top + 31), (x - 32, top + 3)
    out += fur_arm("left arm", (x - 1, top + 6), near, -1, elbow, seed=14) + tied_fist(elbow, near)
    return out + tied_shield(elbow, near)


def dressed():
    return page("jaguar", standing, profile, ready, 860, (96, 276, 456, 690), 326)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    written(sys.argv[1], dressed())

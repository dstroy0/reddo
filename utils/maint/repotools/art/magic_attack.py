# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The blows of a blade with magic on it, and the missiles of magic.

A slash gives the layers of its light alone, and a game puts it before a person who strikes. A missile comes together at the left, goes
to the right, and breaks. Each function gives the layers of a frame at the part `t`.
"""

import math
import random

from macro_layers import curve, ellipse, line, painted, ribbon
from magic_elements import ARCANE, BLOOD, FIRE, HOLY, ICE, NATURE, POISON, STORM, VOID, WATER
from magic_parts import drawn, layer, part, puffs, put, ring, smooth, spark, stone

SLASH = 200
LONG, LOW = 280, 120
STEEL = ("28303c", "5c6c80", "a8b8c8", "e0ecf4", "ffffff")


def crescent(middle, far, start, end, thick, flat=1.0, lean=0.0, steps=26):
    """The light that an edge leaves. It is thin where the blow began, and widest near its front."""
    outer, inner = [], []
    for step in range(steps + 1):
        share = step / steps
        a = start + (end - start) * share
        wide = thick * math.sin(math.pi * min(1.0, share ** 1.5 * 0.94 + 0.03)) ** 0.8
        for side, out in ((far, outer), (far - wide, inner)):
            x, y = side * math.cos(a), side * flat * math.sin(a)
            out.append((middle[0] + x * math.cos(lean) - y * math.sin(lean), middle[1] + x * math.sin(lean) + y * math.cos(lean)))
    return outer + inner[::-1], outer


def one_slash(t, tones, start, end, middle, far, flat, lean, seed, bits):
    """A blow from one angle to another: the light, its bright edge, and what flies off it."""
    goes, fades = smooth(part(t, 0.0, 0.34)), part(t, 0.30, 0.86)
    if t <= 0 or fades >= 1:
        return [], [], []
    front = start + (end - start) * goes
    back = start + (end - start) * smooth(part(t, 0.16, 0.80)) * 0.92
    light, edge = [], []
    for tone, size, wide in ((tones[0], 1.03, 1.14), (tones[1], 1.0, 1.0), (tones[2], 0.985, 0.74), (tones[3], 0.97, 0.46), (tones[4], 0.965, 0.20)):
        shape, outer = crescent(middle, far * size, back, front, 34 * wide * (1 - fades) ** 0.75, flat, lean)
        light += painted(tone, shape)
    shape, outer = crescent(middle, far * 1.02, back, front, 4, flat, lean)
    edge = painted(tones[4], ribbon(outer, [0.2 + 1.2 * (1 - fades) * math.sin(math.pi * (k + 0.5) / len(outer)) for k in range(len(outer))]))
    flying, chance = [], random.Random(seed)
    for n in range(22):
        share = chance.uniform(0.25, 1.0)
        born = 0.34 * share
        age = part(t, born, born + 0.50)
        if not 0 < age < 1:
            continue
        a, sign = start + (end - start) * share, 1 if end > start else -1
        x, y = far * math.cos(a), far * flat * math.sin(a)
        x, y = middle[0] + x * math.cos(lean) - y * math.sin(lean), middle[1] + x * math.sin(lean) + y * math.cos(lean)
        out_to = 30 * (1 - (1 - age) ** 2) * chance.uniform(0.5, 1.3)
        x += out_to * (math.cos(a) * 0.7 - sign * math.sin(a) * 0.8)
        y += out_to * (math.sin(a) * 0.7 + sign * math.cos(a) * 0.8) + {"drop": 26, "ember": -12, "shard": 22, "leaf": 8}.get(bits, 0) * age * age
        size = chance.uniform(1.4, 3.4) * (1 - age) ** 0.7
        if bits == "drop":
            flying.append((n % 2, [(x, y - 2 * size), (x + size, y), (x, y + size), (x - size, y)]))
        elif bits == "shard":
            flying.append((n % 2, put([(-1.3, 0.4), (0, -1.2), (1.4, 0.2)], x, y, size * 1.3, 6 * age + n)))
        elif bits == "leaf":
            flying.append((n % 2, put([(-1.9, 0), (-0.3, -0.9), (1.9, 0), (-0.3, 0.9)], x, y, size * 1.2, 5 * age + n)))
        else:
            flying.append((n % 2, spark(x, y, size)))
    return light, edge, flying


def slash(t, frame, tones=STEEL, kind="arc", bits="spark"):
    """A blow of the kind "arc", "rise", "round", "cross" or "three"."""
    blows = {
        "arc": ((0.0, 1.0, -2.3, 0.75, (88, 104), 78, 1.0, 0.0),),
        "rise": ((0.0, 1.0, 1.25, -1.75, (92, 112), 80, 1.0, 0.0),),
        "round": ((0.0, 1.0, -0.4, 5.6, (100, 108), 84, 0.34, -0.10),),
        "cross": ((0.0, 0.62, -2.2, 0.55, (80, 92), 76, 1.0, 0.0), (0.26, 0.74, 5.35, 2.55, (120, 92), 76, 1.0, 0.0)),
        "three": ((0.0, 0.54, -2.2, 0.55, (78, 96), 72, 1.0, 0.0), (0.22, 0.56, 1.20, -1.55, (86, 112), 74, 1.0, 0.0), (0.44, 0.56, -0.4, 5.6, (100, 108), 82, 0.34, -0.10)),
    }[kind]
    out = []
    for number in range(3):
        light, edge, flying = [], [], []
        if number < len(blows):
            begin, long, start, end, middle, far, flat, lean = blows[number]
            light, edge, flying = one_slash((t - begin) / long, tones, start, end, middle, far, flat, lean, 7 * number + 3, bits)
        out += layer("light %d" % (number + 1), light, 235) + layer("edge %d" % (number + 1), edge)
        out += layer("pieces %d" % (number + 1), drawn((tones[3], [shape for which, shape in flying if which]), (tones[2], [shape for which, shape in flying if not which])) if flying else [])
    return out


def orb(x, y, size, tones, frame, turn):
    """The head of a missile that is a ball of light."""
    out = painted(tones[1], ellipse(x, y, size * 1.28, size * 1.18, 20)) + painted(tones[2], ellipse(x + 0.5, y, size, size * 0.94, 20)) + painted(tones[3], ellipse(x + size * 0.18, y - size * 0.10, size * 0.66, size * 0.62, 16)) + painted(tones[4], ellipse(x + size * 0.3, y - size * 0.18, size * 0.34, size * 0.34, 12))
    return out + painted(tones[3], *[ribbon([(x + size * 1.5 * math.cos(a + 0.16 * k), y + size * 0.62 * 1.5 * math.sin(a + 0.16 * k)) for k in range(7)], [0.2, 0.8, 1.1, 1.3, 1.1, 0.7, 0.2]) for a in (turn, turn + math.pi)])


WEAPONS = ("arrow", "bola", "jaguar")


def weapon(kind, x, y, size, tones, frame, long):
    """A real weapon with magic on it: an arrow, a spear, a bola, or a dart with the head of a jaguar."""
    turn = 0.9 * frame
    wood, dark = "9c6c3c", "3a2416"
    if kind == "bola":
        out = painted(tones[2], *[ribbon([(x + 2.7 * size * math.cos(a - 0.16 * k), y + 2.7 * size * math.sin(a - 0.16 * k)) for k in range(9)], [2.0 * (1 - k / 9) + 0.2 for k in range(9)]) for a in (turn + 2.094 * n for n in range(3))])
        for n in range(3):
            a = turn + 2.094 * n
            far = (x + 2.2 * size * math.cos(a), y + 2.2 * size * math.sin(a))
            bend = (x + 1.2 * size * math.cos(a - 0.35), y + 1.2 * size * math.sin(a - 0.35))
            out += painted("d8bc88", ribbon([(x, y), bend, far], [1.0, 1.0, 1.0])) + painted(dark, ellipse(*far, 0.62 * size, 0.62 * size, 14)) + painted("8c5830", ellipse(*far, 0.48 * size, 0.48 * size, 14)) + painted("d09860", ellipse(far[0] - 0.15 * size, far[1] - 0.18 * size, 0.16 * size, 0.16 * size, 8))
        return out
    thin = 1.5 if long > 8 else 1.0
    out = []
    if kind == "arrow":
        for tone, large in ((tones[1], 1.25), (tones[2], 1.0), (tones[3], 0.62)):
            lick = 0.25 * math.sin(2.3 * frame + large)
            out += painted(tone, put([(-3.6 - lick, -0.2), (-2.2, -0.55 - lick), (-1.0, -0.95), (0.9, -0.8), (3.0, 0), (0.9, 0.8), (-1.0, 0.95), (-2.4, 0.5 + lick)], x, y, size * large))
    out += painted(dark, ribbon([(x - long * size, y), (x + 0.9 * size, y)], (thin + 0.9, thin + 0.9))) + painted(wood, ribbon([(x - long * size, y), (x + 0.9 * size, y)], (thin, thin)))
    # a long spear has no feathers
    if long <= 8:
        out += painted(tones[3], *[put([(0, 0), (-0.5, side * 0.65), (0.9, side * 0.65), (1.3, 0)], x - long * size, y, min(size, 9.5)) for side in (-1, 1)])
    if kind == "arrow":
        return out + painted(tones[1], put([(0.4, -0.58), (2.4, 0), (0.4, 0.58)], x, y, size)) + painted(tones[4], put([(0.6, -0.36), (2.1, 0), (0.6, 0.36)], x, y, size))
    # the head of the jaguar has its mouth open, and it comes out of the light of the dart
    wide = 0.14 * math.sin(1.4 * frame)
    head = curve([(-2.0, 0.1), (-1.7, -0.9), (-1.35, -1.25), (-1.15, -1.75), (-0.75, -1.3), (-0.2, -1.25), (0.5, -0.95), (1.2, -0.8), (1.65, -0.5), (1.6, -0.1), (1.1, 0.0), (0.35, 0.15), (0.5, 0.6 + wide), (1.25, 0.72 + wide), (1.2, 1.05 + wide), (0.3, 1.25 + wide), (-0.8, 1.15), (-1.6, 0.8), (-2.0, 0.1)], 3)
    out += painted(tones[1], put(head, x, y, size * 1.16)) + painted(tones[2], put(head, x, y, size))
    out += painted(tones[3], put([(-0.3, -1.05), (0.6, -0.8), (1.4, -0.55), (1.3, -0.35), (0.3, -0.5)], x, y, size), put([(0.0, 0.85), (1.05, 0.85 + wide), (1.0, 0.98 + wide), (0.1, 1.05)], x, y, size))
    out += painted(tones[0], *[put(ellipse(a, b, 0.17, 0.13, 8), x, y, size) for a, b in ((-1.3, -0.5), (-0.85, -0.85), (-0.9, -0.15), (-1.35, 0.15), (-0.5, 0.3), (-0.95, 0.6), (-0.35, 0.85))], put([(0.35, 0.15), (1.1, 0.02), (1.15, 0.72 + wide), (0.5, 0.6 + wide)], x, y, size), put([(1.42, -0.52), (1.68, -0.46), (1.6, -0.22)], x, y, size))
    out += painted(tones[4], put([(0.95, 0.0), (1.2, -0.04), (1.1, 0.42)], x, y, size), put([(0.95, 0.72 + wide), (1.18, 0.72 + wide), (1.08, 0.34 + wide)], x, y, size), put([(0.5, 0.12), (0.68, 0.08), (0.6, 0.32)], x, y, size))
    return out + painted(tones[4], put(ellipse(0.25, -0.62, 0.24, 0.17, 10), x, y, size)) + painted(tones[0], put(ellipse(0.32, -0.60, 0.07, 0.14, 6), x, y, size))


def head_of(kind, x, y, size, tones, frame, t):
    turn = 0.5 * frame
    if kind == "orb":
        return orb(x, y, size, tones, frame, turn)
    if kind == "lance":
        shape = [(-2.6, 0), (-1.3, -0.75), (0.9, -0.62), (2.9, 0), (0.9, 0.62), (-1.3, 0.75)]
        return painted(tones[1], put(shape, x, y, size * 1.14)) + painted(tones[2], put(shape, x, y, size)) + painted(tones[3], put([(-2.3, -0.05), (-1.2, -0.6), (0.9, -0.5), (2.6, -0.05)], x, y, size)) + painted(tones[4], line(put([(-1.1, -0.2), (2.0, -0.1)], x, y, size)))
    if kind == "skull":
        head = curve([(-1.25, 0.1), (-1.0, -0.85), (0.0, -1.15), (0.95, -0.8), (1.2, 0.05), (0.85, 0.55), (0.8, 1.0), (-0.1, 1.05), (-0.35, 0.6), (-1.0, 0.6), (-1.25, 0.1)], 4)
        out = painted(tones[1], put(head, x, y, size * 1.34)) + painted(tones[3], put(head, x, y, size * 1.18)) + painted(tones[0], put([(0.35, -0.35), (0.95, -0.3), (0.85, 0.12), (0.35, 0.15)], x, y, size * 1.18), put([(1.0, 0.25), (1.2, 0.5), (0.95, 0.5)], x, y, size * 1.18), *[line(put([(k, 0.62), (k, 0.98)], x, y, size * 1.18)) for k in (0.1, 0.35, 0.6)])
        return out + painted(tones[4], ellipse(x + 0.72 * size, y - 0.1 * size, 0.18 * size + 0.4, 0.18 * size + 0.4, 8))
    if kind == "leaf":
        out = []
        for k in range(3):
            a = turn * 0.9 + k * 2 * math.pi / 3
            shape = [(0.1, 0), (0.9, -0.5), (1.9, -0.35), (2.3, 0), (1.9, 0.4), (0.9, 0.5)]
            out += painted(tones[0], put([(p * 1.08, q * 1.3) for p, q in shape], x, y, size * 0.92, a)) + painted(tones[2], put(shape, x, y, size * 0.92, a)) + painted(tones[3], line(put([(0.3, 0), (2.1, 0)], x, y, size * 0.92, a)))
        return out + painted(tones[4], ellipse(x, y, size * 0.34, size * 0.34, 10))
    if kind == "bolt":
        chance, out = random.Random(frame), []
        for tone, wide in ((tones[1], 3.4), (tones[3], 2.0), (tones[4], 0.9)):
            chance = random.Random(frame)
            path = [(x + 15 - 7.5 * k, y + (chance.uniform(-8, 8) if 0 < k < 7 else 0)) for k in range(8)]
            out += painted(tone, ribbon(path, [0.4 if k in (0, 7) else wide for k in range(8)]))
        return out
    if kind == "crescent":
        shape = [(math.cos(a) * 1.0, math.sin(a) * 2.1) for a in (-1.5 + 0.25 * k for k in range(13))] + [(math.cos(a) * 0.25, math.sin(a) * 2.0) for a in (1.5 - 0.25 * k for k in range(13))]
        return painted(tones[1], put(shape, x, y, size * 1.2)) + painted(tones[2], put(shape, x, y, size)) + painted(tones[4], put([(p * 1.0, q * 0.86) for p, q in shape[:13]] + [(p * 0.82, q * 0.84) for p, q in reversed(shape[:13])], x, y, size))
    # a stone
    shape = stone(5, 9, 0.18)
    return painted(tones[0], put(shape, x, y, size * 1.22, turn)) + painted(tones[1], put(shape, x, y, size * 1.05, turn)) + painted(tones[2], put(shape, x - size * 0.2, y - size * 0.25, size * 0.7, turn)) + painted(tones[3], line(put([(-0.7, -0.2), (0, 0.1), (0.3, 0.7)], x, y, size, turn)), line(put([(0, 0.1), (0.8, -0.3)], x, y, size, turn)))


def missile(t, frame, tones=ARCANE, kind="orb", trail="puff", end=226, big=1.0, shaft=5.5):
    """It comes together at the left, goes to the right, and breaks at the end of its way.

    `big` is the size of its head, and `shaft` is the length of the shaft of a weapon, in sizes of the head.
    """
    made, hit = 0.20, 0.64
    y = LOW / 2
    size = 9.5 * big * smooth(part(t, 0.0, made)) * (1 + 0.05 * math.sin(2.1 * frame))
    way = part(t, made, hit) ** 1.25
    x = 34 + (end - 34) * way
    flies = t < hit
    comes = []
    if t < made:
        for n in range(16):
            life = (t / made * 1.4 + n * 0.0625) % 1.0
            far = 30 * (1 - life)
            comes.append(spark(34 + far * math.cos(2.4 * n), y + far * math.sin(2.4 * n), 2.2 * math.sin(math.pi * life) + 0.2))
    sign = []
    if t < 0.30:
        on = smooth(part(t, 0.0, 0.12)) * (1 - smooth(part(t, 0.18, 0.30)))
        sign = [ring(22, y, 7 * on, 25 * on, 1.4), ring(22, y, 5 * on, 18 * on, 0.7)] if on > 0.1 else []
    out = layer("sign", painted(tones[2], *sign) if sign else [], 220)
    tail = []
    if flies and t > made * 0.6:
        long = 12 + 74 * min(1.0, 3.2 * way)
        if trail == "puff":
            spots = []
            for n in range(13):
                far = long * n / 13
                spots.append((x - far, y + 4.0 * (n / 13) * math.sin(0.9 * n - 1.3 * frame), size * (1.05 - 0.9 * n / 13)))
            tail = puffs(spots[::-1], tones[:4], 0.1)
        elif trail == "ribbon":
            for tone, wide, share in ((tones[1], 1.0, 1.0), (tones[2], 0.66, 0.8), (tones[3], 0.34, 0.55)):
                tail += painted(tone, ribbon([(x - long * share * k / 9, y + 3.4 * (k / 9) * math.sin(0.8 * k - 1.2 * frame)) for k in range(10)], [size * wide * (1 - k / 9) ** 0.8 + 0.2 for k in range(10)]))
        elif trail == "twist":
            for shift, tone in ((0, tones[2]), (math.pi, tones[3])):
                tail += painted(tone, ribbon([(x - long * k / 15, y + size * 0.9 * math.sin(0.75 * k - 0.9 * frame + shift) * (0.4 + 0.6 * k / 15)) for k in range(16)], [2.3 * (1 - k / 15) + 0.2 for k in range(16)]))
        else:
            tail = painted(tones[2], *[ribbon([(x - 6 - 4 * abs(k), y + 3.2 * k), (x - 6 - 4 * abs(k) - long * (0.75 - 0.12 * abs(k)), y + 3.6 * k)], [1.3 - 0.2 * abs(k), 0.2]) for k in range(-3, 4)])
    out += layer("trail", tail, 225) + layer("glow", painted(tones[2], ellipse(x, y, size * 2.6, size * 2.4, 24), ellipse(x, y, size * 1.9, size * 1.8, 24)) if flies and size > 2 else [], 40, True)
    out += layer("what comes together", painted(tones[3], *comes) if comes else []) + layer("head", (weapon(kind, x, y, size, tones, frame, shaft) if t >= made else []) if kind in WEAPONS and flies else head_of(kind, x, y, size, tones, frame, t) if flies and size > 1.5 else [])
    loose = []
    if flies and way > 0:
        for n in range(12):
            age = (5 * t + n * 0.29) % 1.0
            if way * 200 > 60 * age:
                loose.append(spark(x - 8 - 62 * age, y + (4 + 14 * age) * math.sin(2.4 * n), 2.3 * (1 - age) + 0.2))
    out += layer("sparks", painted(tones[3], *loose) if loose else [], 235)
    age = part(t, hit, 1.0)
    burst, rings, bits = [], [], []
    if not flies and age < 1:
        chance = random.Random(2)
        grow = 1 - (1 - age) ** 2.6
        if kind in ("orb", "skull", "stone", "jaguar"):
            burst = puffs([(end + 34 * grow * math.cos(a) * r, y + 34 * grow * math.sin(a) * r, (13 - 5 * r) * (1 - smooth((age - 0.3) / 0.7))) for a, r in ((chance.uniform(0, 6.3), chance.uniform(0.2, 1.0)) for _ in range(16))], tones if age < 0.3 else tones[:4] if age < 0.55 else tones[:3])
        else:
            burst = painted(tones[2], *[ribbon([(end + 8 * grow * math.cos(a), y + 8 * grow * math.sin(a)), (end + (16 + 32 * r) * grow * math.cos(a), y + (16 + 32 * r) * grow * math.sin(a))], (4.4 * (1 - age), 0.2)) for a, r in ((2 * math.pi * k / 13, 0.45 + 0.55 * (k % 2)) for k in range(13))]) + painted(tones[4], spark(end, y, 30 * (1 - age)))
        rings = [ring(end, y, 8 + 38 * grow, 10 + 44 * grow, 2.8 * (1 - age) + 0.2)]
        for n in range(18):
            a, quick = chance.uniform(0, 6.3), chance.uniform(0.5, 1.3)
            px, py, s = end + 52 * grow * quick * math.cos(a), y + 48 * grow * quick * math.sin(a) + 16 * age * age, 3.0 * (1 - age) ** 0.8
            bits.append(put([(-1.4, 0), (-0.2, -0.8), (1.5, 0), (-0.2, 0.8)], px, py, s, a + 3 * age) if kind in ("leaf", "lance", "stone", "crescent") else spark(px, py, s))
    flash = 1 - part(age, 0.0, 0.16)
    out += layer("burst", burst, 245) + layer("ring", painted(tones[3], *rings) if rings else [], 220) + layer("pieces", painted(tones[3], *bits) if bits else [])
    return out + layer("flash", painted(tones[4], ellipse(end, y, 26 * flash, 24 * flash, 24), spark(end, y, 46 * flash)) if not flies and flash > 0.05 else [], 235)


WHITE_BONE = ("2a241c", "7a6c50", "c0b48c", "efe6c8", "fffdf2")
EARTH = ("2e1e14", "5c4028", "946c44", "ffb860", "fff0c8")
DARK = ("08050f", "2a1450", "5c2ca8", "b48cff", "f8f0ff")

SLASHES = {
    "slash": dict(tones=STEEL, kind="arc"), "rising_slash": dict(tones=STEEL, kind="rise"), "round_slash": dict(tones=STEEL, kind="round"), "cross_slash": dict(tones=STEEL, kind="cross"), "three_slashes": dict(tones=STEEL, kind="three"),
    "fire_slash": dict(tones=FIRE, kind="arc", bits="ember"), "ice_slash": dict(tones=ICE, kind="rise", bits="shard"), "storm_slash": dict(tones=STORM, kind="cross"), "blood_slash": dict(tones=BLOOD, kind="three", bits="drop"),
    "void_slash": dict(tones=DARK, kind="round"), "holy_slash": dict(tones=HOLY, kind="cross"), "poison_slash": dict(tones=POISON, kind="arc", bits="drop"), "leaf_slash": dict(tones=NATURE, kind="round", bits="leaf"), "water_slash": dict(tones=WATER, kind="rise", bits="drop"),
}
MISSILES = {
    "arcane_missile": dict(tones=ARCANE, kind="orb", trail="twist"), "fire_missile": dict(tones=FIRE, kind="orb", trail="puff"), "ice_missile": dict(tones=ICE, kind="lance", trail="line"), "storm_missile": dict(tones=STORM, kind="bolt", trail="line"),
    "death_missile": dict(tones=("0a1c12", "1f6a3c", "52c070", "d8f4c8", "ffffff"), kind="skull", trail="ribbon"), "void_missile": dict(tones=DARK, kind="orb", trail="ribbon"), "holy_missile": dict(tones=HOLY, kind="crescent", trail="line"), "leaf_missile": dict(tones=NATURE, kind="leaf", trail="twist"),
    "stone_missile": dict(tones=EARTH, kind="stone", trail="puff"), "blood_missile": dict(tones=BLOOD, kind="lance", trail="ribbon"), "water_missile": dict(tones=WATER, kind="orb", trail="ribbon"), "wind_missile": dict(tones=("28485c", "5c94a8", "a0d4dc", "e0fbfa", "ffffff"), kind="crescent", trail="twist"),
    "bone_missile": dict(tones=WHITE_BONE, kind="skull", trail="line"), "poison_missile": dict(tones=POISON, kind="orb", trail="puff"),
}

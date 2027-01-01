# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The mark of a blow, explosions that throw a person, and ground that does something to a person who stands on it.

A blow has no person in its picture, and a game puts it at the place of the hit. In an explosion and on the ground of a zone, the
stick figure is the layer "player". A zone is a loop, and each speed in it is a whole number.
"""

import math
import random

from avatar import INK, Avatar
from macro_layers import ellipse, line, painted, ribbon
from magic_attack import DARK, STEEL
from magic_casts import circling, thrown
from magic_elements import ARCANE, BLOOD, FIRE, HOLY, ICE, NATURE, POISON, STORM, WATER
from magic_parts import EDGE, drawn, layer, part, puffs, put, ring, smooth, spark, sprung, stone
from magic_status import TURN, cycle, tongue

# ---- blows ----

BLOW, AT = 160, 80
GOLD = ("7a3c08", "d88418", "ffc840", "fff0a0", "ffffff")
RUST = ("3c2418", "8c5430", "d89c60", "f8dca8", "ffffff")


def jagged(x, y, points, far, near, turn=0.0, seed=0, rough=0.0):
    """A star with sharp points."""
    chance = random.Random(seed)
    out = []
    for number in range(2 * points):
        a = turn + math.pi * number / points
        reach = (far if number % 2 == 0 else near) * (1 + chance.uniform(-rough, rough))
        out.append((x + reach * math.cos(a), y + reach * math.sin(a)))
    return out


PIECES = {
    "shard": [(-1.5, 0.5), (0, -1.0), (1.7, 0.1), (0.1, 0.8)], "leaf": [(-1.9, 0), (-0.3, -0.9), (1.9, 0), (-0.3, 0.9)], "drop": [(-2.2, 0), (0, -0.85), (1.0, 0), (0, 0.85)], "chip": [(-1, -0.8), (0.8, -1), (1, 0.7), (-0.7, 1)],
}


def blow(t, frame, tones=STEEL, kind="star", bits="spark", falls=0.0, count=18, points=8, rough=0.25):
    """The mark of a blow: a flash, its shape, and the pieces that fly off. `falls` is how strongly the pieces go down."""
    x = y = AT
    quick = 1 - (1 - t) ** 3
    gone = 1 - smooth(part(t, 0.45, 1.0))
    shape, rings, flying = [], [], []
    if kind == "cut":
        # a long thin light along the way of the blade
        for tone, half, long in ((tones[1], 9.0, 1.0), (tones[2], 6.4, 0.96), (tones[3], 3.8, 0.92), (tones[4], 1.9, 0.86)):
            reach = 70 * long * min(1.0, 0.35 + 1.5 * quick)
            thick = half * (1 - part(t, 0.10, 0.75))
            if thick > 0.25:
                shape += painted(tone, [(x - reach, y + 0.55 * reach), (x - 0.9 * thick * 0.5, y - thick * 0.9), (x + reach, y - 0.55 * reach), (x + 0.9 * thick * 0.5, y + thick * 0.9)])
    elif kind == "stab":
        for tone, size in ((tones[1], 1.0), (tones[2], 0.80), (tones[3], 0.56), (tones[4], 0.30)):
            long, thick = 72 * size * min(1.0, 0.4 + 1.3 * quick), 15 * size * gone
            if thick > 0.4:
                shape += painted(tone, [(x - 0.35 * long, y), (x, y - thick), (x + long, y), (x, y + thick)], [(x, y - 1.9 * thick), (x + 0.3 * thick, y), (x, y + 1.9 * thick), (x - 0.3 * thick, y)])
    elif kind == "star":
        for tone, size in ((tones[1], 1.0), (tones[2], 0.84), (tones[3], 0.60), (tones[4], 0.34)):
            far = 62 * size * min(1.0, 0.45 + 1.1 * quick) * (1 - part(t, 0.5, 0.95)) ** 0.7
            if far > 2:
                shape += painted(tone, jagged(x, y, points, far, far * 0.44, 0.2, 3, rough))
    elif kind == "cloud":
        chance = random.Random(6)
        shape = puffs([(x + 44 * quick * far * math.cos(a), y + 40 * quick * far * math.sin(a) - 12 * t * t, size * (0.5 + 0.7 * quick) * gone) for a, far, size in ((chance.uniform(0, TURN), chance.uniform(0.2, 1.0), chance.uniform(9, 17)) for _ in range(15))], tones if t < 0.35 else tones[:4] if t < 0.6 else tones[:3])
    elif kind == "arcs":
        for number in range(7):
            chance = random.Random(19 * number + frame)
            a, far = TURN * number / 7 + 0.4 * math.sin(number), 62 * min(1.0, 0.4 + quick) * chance.uniform(0.75, 1.1)
            path = [(x + far * k / 6 * math.cos(a) + chance.uniform(-7, 7) * (k > 0), y + far * k / 6 * math.sin(a) + chance.uniform(-7, 7) * (k > 0)) for k in range(7)]
            if gone > 0.06:
                shape += painted(tones[1], ribbon(path, [4.4 * gone * (1 - k / 7) + 0.3 for k in range(7)])) + painted(tones[4], ribbon(path, [1.9 * gone * (1 - k / 7) + 0.2 for k in range(7)]))
    elif kind == "hole":
        # it pulls in first, and then it lets go
        large = 40 * math.sin(math.pi * min(1.0, 0.12 + 1.02 * t)) ** 0.8
        if large > 1.5:
            thorns = [[(x + large * math.cos(a - 0.2), y + large * math.sin(a - 0.2)), (x + large * 1.75 * math.cos(a + 1.2 * t), y + large * 1.75 * math.sin(a + 1.2 * t)), (x + large * math.cos(a + 0.2), y + large * math.sin(a + 0.2))] for a in (TURN * k / 9 + 2.4 * t for k in range(9))]
            shape = painted(tones[2], *thorns) + drawn((tones[3], [ellipse(x, y, large + 3, large + 3, 30)]), (tones[0], [ellipse(x, y, large, large, 30)])) + painted(tones[2], *[ring(x, y, large * k, large * k, 1.3, 9 * t + 3 * k, 9 * t + 3 * k + 2.6, 16) for k in (0.35, 0.65)])
    elif kind == "splash":
        for number in range(9):
            a, high = -math.pi * (0.08 + 0.84 * number / 8), 34 + 22 * math.sin(2.4 * number)
            up = math.sin(math.pi * min(1.0, 1.25 * t))
            tip = (x + (20 + 46 * t) * math.cos(a) * 1.1, y + 26 + high * 1.5 * math.sin(a) * up)
            root = (x + 15 * math.cos(a) * (1 + t), y + 26)
            if up > 0.05:
                middle = ((root[0] + tip[0]) / 2 - 3 * math.cos(a), (root[1] + tip[1]) / 2)
                shape += painted(tones[1], ribbon([root, middle, tip], [7 * gone + 0.5, 5 * gone + 0.4, 1.2])) + painted(tones[2], ribbon([root, middle, tip], [4.6 * gone + 0.3, 3 * gone + 0.2, 0.6])) + painted(tones[3], ellipse(tip[0], tip[1], 3.6 * gone + 0.4, 3.6 * gone + 0.4, 10))
    if kind not in ("cut", "splash"):
        rings = [ring(x, y, 12 + 56 * quick, 12 + 56 * quick, 3.6 * (1 - t) ** 1.3 + 0.2)]
    elif kind == "splash":
        rings = [ring(x, y + 27, 14 + 54 * quick, 4 + 13 * quick, 2.6 * (1 - t) + 0.2)]
    chance = random.Random(12)
    for number in range(count):
        a, fast, large = chance.uniform(0, TURN), chance.uniform(0.35, 1.0), chance.uniform(2.0, 4.6)
        if kind in ("cut", "stab") and number % 3:
            # most pieces go along the blow
            a = (-0.50 if kind == "cut" else 0.0) + chance.uniform(-0.45, 0.45)
        px, py = x + 74 * quick * fast * math.cos(a), y + 70 * quick * fast * math.sin(a) + falls * 46 * t * t
        large *= (1 - t) ** 0.7
        flying.append(spark(px, py, large) if bits == "spark" else put(PIECES[bits], px, py, large, a + (0 if bits == "drop" else (5 - number % 10) * t)))
    flash = 1 - part(t, 0.0, 0.22)
    light = painted(tones[4], ellipse(x, y, 30 * flash, 30 * flash, 24), jagged(x, y, 4, 66 * flash, 11 * flash)) if flash > 0.05 and kind != "hole" else []
    return (layer("ring", painted(tones[3], *rings) if rings and t < 0.97 else [], 215) + layer("mark", shape, 248) + layer("pieces", painted(tones[2], *flying[::2]) + painted(tones[3], *flying[1::2]) if t < 0.97 else []) + layer("flash", light, 235))


BLOWS = {
    "cut_hit": dict(tones=STEEL, kind="cut"), "stab_hit": dict(tones=STEEL, kind="stab"), "blunt_hit": dict(tones=RUST, kind="star", bits="chip", falls=0.8, points=7), "strong_hit": dict(tones=GOLD, kind="star", count=28, points=11, rough=0.4),
    "fire_hit": dict(tones=FIRE, kind="cloud", falls=-0.5), "ice_hit": dict(tones=ICE, kind="star", bits="shard", falls=0.9, points=9, rough=0.35), "storm_hit": dict(tones=STORM, kind="arcs"), "holy_hit": dict(tones=HOLY, kind="star", points=4, rough=0.0),
    "void_hit": dict(tones=DARK, kind="hole"), "poison_hit": dict(tones=POISON, kind="splash", bits="drop", falls=1.0), "blood_hit": dict(tones=BLOOD, kind="stab", bits="drop", falls=0.9, count=30), "leaf_hit": dict(tones=NATURE, kind="star", bits="leaf", falls=0.3, points=6, count=24),
    "water_hit": dict(tones=WATER, kind="splash", bits="drop", falls=1.1, count=22), "arcane_hit": dict(tones=ARCANE, kind="star", points=6, rough=0.1),
}

# ---- explosions ----

BLAST_WIDE, BLAST_HIGH, GROUND, HOME, CENTER = 372, 240, 208, 134, 238
LANDS, LASTS = 420, 1250
SMOKE = ("1c1a20", "3a3640", "5c5864", "8a8692")


def falls(now, tones, kind):
    """What falls down and explodes."""
    if now >= LANDS:
        return []
    share = (now / LANDS) ** 1.6
    x, y = CENTER + 46 * (1 - share), -14 + (GROUND - 10 + 14) * share
    tail = [(x + 9 * k * 0.42, y - 9 * k) for k in range(8)]
    out = painted(tones[1], ribbon(tail, [7 * (1 - k / 8) + 0.3 for k in range(8)])) + painted(tones[2], ribbon(tail[:6], [4.4 * (1 - k / 6) + 0.2 for k in range(6)]))
    return out + drawn((tones[1], [ellipse(x, y, 10, 10, 20)]), (tones[2], [ellipse(x, y, 7.6, 7.6, 18)]), (tones[4], [ellipse(x - 1, y - 1.5, 4, 4, 12)]))


def explosion(t, frame, tones=FIRE, kind="fire"):
    """Something falls near a person, and the explosion throws him head over heels."""
    now = 3100 * t
    hit, age = now - LANDS, part(now, LANDS, LANDS + LASTS)
    quick = 1 - (1 - age) ** 3
    on = smooth(part(t, 0.0, 0.03)) * (1 - smooth(part(t, 0.965, 1.0)))
    dark = kind == "void"
    if dark and 0 < hit < 260:
        # the void pulls him before it throws him
        pull = smooth(hit / 260)
        who = Avatar(HOME + 26 * pull, GROUND, 1.0, arms=((-62 * pull, -84 * pull), (70 * pull, 92 * pull)), lean=0.42 * pull, sink=6 * pull, feet=((-9 - 8 * pull, 3), (9 - 14 * pull, 3)), eyes="wide", mouth="open", look=1.6, thick=2.1)
        x, figure, stars = who.x, who.lines(), None
    else:
        x, figure, stars = thrown(now, hit - (260 if dark else 0), HOME + (26 if dark and 260 <= hit < 820 else 0), GROUND, 1.0, 88 + (26 if dark and 260 <= hit < 820 else 0), INK)
    far, near, ground, glow = [], [], [], []
    shown = 0 < age < 1
    gone = 1 - smooth(part(age, 0.5, 1.0))
    chance = random.Random(21)
    if shown:
        glow = painted(tones[2], ellipse(CENTER, GROUND - 40, 112 * quick * gone + 2, 96 * quick * gone + 2, 34), ellipse(CENTER, GROUND - 40, 82 * quick * gone + 2, 70 * quick * gone + 2, 34))
        ground = painted(tones[2], ring(CENTER, GROUND + 2, 20 + 104 * quick, 4 + 17 * quick, 3.4 * (1 - age) + 0.3)) + painted("0c0a10" if kind != "holy" else tones[1], ellipse(CENTER, GROUND + 2, 44 * min(1.0, 3 * age) * gone + 1, 8 * min(1.0, 3 * age) * gone + 1, 30))
    if shown and kind in ("fire", "poison"):
        balls = []
        for _ in range(26):
            a, out_to, large = chance.uniform(0, TURN), chance.uniform(0.15, 1.0), chance.uniform(13, 26)
            rise = 46 * smooth(part(age, 0.15, 0.9)) * (1.2 - out_to)
            balls.append((CENTER + 64 * quick * out_to * math.cos(a), GROUND - 46 - 44 * quick * out_to * math.sin(a) - rise, large * (0.55 + 0.6 * quick) * gone))
        shades = (tones if age < 0.22 else tones[:4] if age < 0.40 else ((SMOKE[0], *tones[:3]) if age < 0.58 else SMOKE)) if kind == "fire" else (tones if age < 0.3 else tones[:4] if age < 0.6 else tones[:3])
        # a stem under the cap, as the heat pulls it up
        stem = [(CENTER + 12 * math.sin(2.4 * k), GROUND - 9 * k - 30 * smooth(part(age, 0.2, 0.8)) * k / 6, (15 - k) * gone * min(1.0, 4 * age)) for k in range(7)]
        far = puffs([each for each in stem + balls if each[2] > 0.6], shades)
    if shown and kind == "ice":
        for number in range(17):
            a = math.pi * (0.03 + 0.94 * number / 16)
            tall = (52 + 46 * abs(math.sin(2.4 * number))) * sprung(part(age, 0.02 * (number % 3), 0.22 + 0.02 * (number % 3))) * (1 - smooth(part(age, 0.58, 0.72)))
            if tall > 2:
                root, tip, wide = (CENTER - 20 * math.cos(a), GROUND), (CENTER - (20 + tall) * math.cos(a), GROUND - tall * math.sin(a) * 1.15 - 3), 8 + 3 * math.sin(number)
                sides = [(root[0] - wide * math.sin(a), root[1]), tip, (root[0] + wide * math.sin(a), root[1])]
                far += painted(tones[1], sides) + painted(tones[3], [sides[0], tip, root]) + painted(tones[4], line([root, tip]))
    if shown and kind == "storm":
        large = 62 * quick * gone
        far = painted(tones[1], ellipse(CENTER, GROUND - 46, large, large * 0.92, 34)) + painted(tones[2], ellipse(CENTER, GROUND - 46, large * 0.8, large * 0.74, 32)) + painted(tones[4], ellipse(CENTER, GROUND - 46, large * 0.42, large * 0.4, 26)) if large > 2 else []
        for number in range(13):
            rough = random.Random(frame // 2 * 31 + number)
            a, reach = TURN * number / 13 + rough.uniform(-0.2, 0.2), (72 + 40 * rough.random()) * min(1.0, 2.4 * quick)
            path = [(CENTER + reach * k / 7 * math.cos(a) + rough.uniform(-8, 8) * (k > 0), min(GROUND + 3, GROUND - 46 + reach * k / 7 * math.sin(a) + rough.uniform(-8, 8) * (k > 0))) for k in range(8)]
            if gone > 0.06:
                near += painted(tones[1], ribbon(path, [3.6 * gone * (1 - k / 8) + 0.3 for k in range(8)])) + painted(tones[4], ribbon(path, [1.6 * gone * (1 - k / 8) + 0.2 for k in range(8)]))
    if shown and kind == "holy":
        for tone, size in ((tones[1], 1.0), (tones[2], 0.93), (tones[3], 0.82), (tones[4], 0.60)):
            wide, high = 92 * size * quick, 104 * size * quick
            arc = [(CENTER + wide * gone ** 0.3 * math.cos(math.pi * k / 24), GROUND - high * gone * math.sin(math.pi * k / 24)) for k in range(25)]
            far += painted(tone, arc) if gone > 0.03 else []
        for number in range(9):
            at, up = CENTER + 20 * (number - 4), smooth(part(age, 0.05, 0.3)) * (1 - smooth(part(age, 0.55, 0.9)))
            wide = (4.4 - 0.5 * abs(number - 4)) * up
            near += painted(tones[3], [(at - wide, GROUND + 2), (at + wide, GROUND + 2), (at + wide * 0.7, GROUND - 190 * up), (at - wide * 0.7, GROUND - 190 * up)]) + painted(tones[4], [(at - wide * 0.4, GROUND + 2), (at + wide * 0.4, GROUND + 2), (at + wide * 0.3, GROUND - 190 * up), (at - wide * 0.3, GROUND - 190 * up)]) if up > 0.1 else []
    if shown and dark:
        burst = part(now, LANDS + 260, LANDS + LASTS)
        large = 34 * sprung(hit / 200) if burst <= 0 else 34 + 58 * (1 - (1 - burst) ** 3)
        large *= 1 - smooth(part(burst, 0.35, 0.95))
        if large > 1.5:
            turn, high = 7 * now / 1000, GROUND - max(52.0, large + 3)
            thorns = [[(CENTER + large * 0.96 * math.cos(a - 0.15), high + large * 0.96 * math.sin(a - 0.15)), (CENTER + large * (1.3 + 0.3 * (k % 2)) * math.cos(a + 0.35), min(GROUND + 2, high + large * (1.3 + 0.3 * (k % 2)) * math.sin(a + 0.35))), (CENTER + large * 0.96 * math.cos(a + 0.15), high + large * 0.96 * math.sin(a + 0.15))] for k, a in ((k, turn + TURN * k / 14) for k in range(14))]
            far = painted(tones[2], *thorns) + drawn((tones[3], [ellipse(CENTER, high, large + 4, large + 4, 36)]), (tones[2], [ellipse(CENTER, high, large + 1.5, large + 1.5, 36)]), (tones[0], [ellipse(CENTER, high, large, large, 36)]))
            far += painted(tones[2], *[ring(CENTER, high, large * k, large * k, 1.8, 1.4 * turn + 4 * k, 1.4 * turn + 4 * k + 2.7, 18) for k in (0.28, 0.52, 0.76)])
        if hit < 300:
            near = painted(tones[3], *[ribbon([(CENTER - (150 - 110 * life) * math.cos(a), GROUND - 52 - (150 - 110 * life) * 0.7 * math.sin(a)), (CENTER - (120 - 100 * life) * math.cos(a), GROUND - 52 - (120 - 100 * life) * 0.7 * math.sin(a))], (0.3, 1.6)) for a, life in ((2.4 * n, (hit / 300 + 0.382 * n) % 1.0) for n in range(16))])
    bits, chance = [], random.Random(5)
    for number in range(30):
        a, fast, large = -math.pi * chance.uniform(0.04, 0.96), chance.uniform(70, 190), chance.uniform(2.0, 5.0)
        time = max(0.0, (hit - (260 if dark else 0)) / 1000)
        px, py = CENTER + fast * 1.15 * time * math.cos(a) * 1.3, GROUND - 24 + fast * 1.5 * time * math.sin(a) + 190 * time * time
        if time > 0 and py < GROUND + 2 and time < 1.1:
            turn = a + 7 * time * (1 if number % 2 else -1)
            bits.append((number % 2, put(PIECES["shard"], px, py, large * 1.2, turn) if kind in ("ice", "void") else put(PIECES["drop"], px, py, large, a) if kind == "poison" else put(stone(number, 7, 0.25), px, py, large, turn) if kind == "fire" and number % 2 else spark(px, py, large * (1 - time * 0.7))))
    burst_at = LANDS + (260 if dark else 0)
    flash = 1 - part(now, burst_at, burst_at + 130) if now >= burst_at else 0
    warn = part(now, 60, LANDS) if now < LANDS else 0
    shadow = painted("1c1a26", ellipse(x, GROUND + 2, 24, 4.4, 24)) + (painted("1c1a26", ellipse(CENTER, GROUND + 2, 20 * warn, 4 * warn, 24)) if warn > 0.1 else [])
    out = layer("shadow", shadow, 170) + layer("glow", glow, 44 * gone, True) + layer("on the ground", ground, 220) + layer("what falls", falls(now, tones, kind)) + layer("explosion", far, 250)
    out += layer("player", figure, outline=EDGE) + ["cel-opacity %d" % round(255 * on)] if on > 0.01 else layer("player", [])
    over = circling(now, stars, 1.0)
    return (out + layer("stars", over, outline=EDGE if over else None) + layer("before the explosion", near, 240) + layer("pieces", drawn((tones[2] if kind != "fire" else SMOKE[1], [shape for which, shape in bits if which]), (tones[3], [shape for which, shape in bits if not which])) if bits else [])
            + layer("flash", painted(tones[4], ellipse(CENTER, GROUND - 40, 50 * flash, 46 * flash, 30), jagged(CENTER, GROUND - 40, 4, 128 * flash, 18 * flash)) if flash > 0.05 else [], 238))


EXPLOSIONS = {
    "fire_explosion": dict(tones=FIRE, kind="fire"), "ice_explosion": dict(tones=ICE, kind="ice"), "storm_explosion": dict(tones=STORM, kind="storm"), "holy_explosion": dict(tones=HOLY, kind="holy"), "void_explosion": dict(tones=DARK, kind="void"), "poison_explosion": dict(tones=POISON, kind="poison"),
}

# ---- zones ----

ZONE_WIDE, ZONE_HIGH, MID, FLOOR, ACROSS, DEEP = 224, 188, 112, 156, 94, 23


def pool(grow=0.0, rough=0.035, seed=1):
    """The edge of the zone."""
    out = []
    for step in range(64):
        a = TURN * step / 64
        wave = 1 + rough * math.sin(5 * a + seed) + rough * 0.8 * math.sin(11 * a + 2 * seed)
        out.append((MID + (ACROSS + grow) * wave * math.cos(a), FLOOR + (DEEP + 0.3 * grow) * wave * math.sin(a)))
    return out


def inside(number, far=0.9):
    """A place in the zone. Six places in a row are in six sectors of it, and thus they do not come together."""
    chance = random.Random(number * 7919 + 5)
    a, reach = TURN * ((number % 6) + chance.random()) / 6, far * math.sqrt(chance.uniform(0.06, 1.0))
    return MID + ACROSS * reach * math.cos(a), FLOOR + DEEP * reach * math.sin(a)


def lava(t, frame):
    hot = ("3a0c08", "b02c0c", "f0701c", "ffc040", "fff4b0")
    beat = math.sin(TURN * 2 * t)
    surface = painted("1e1214", pool(5)) + painted(hot[1], pool(1)) + painted(hot[2], pool(-5)) + painted(hot[3], *[ellipse(px, py, 9 + 2 * math.sin(TURN * t + n), 2.6, 16) for n, (px, py) in enumerate(inside(k, 0.8) for k in range(7))])
    for number in range(15):
        px, py = inside(number, 0.92)
        px += 2.5 * math.sin(TURN * t + number)
        shape = [(px + 1.9 * a, py + 0.48 * b) for a, b in put(stone(number, 8, 0.2), 0, 0, 7.5 + 2.5 * math.sin(2.4 * number))]
        surface += painted("2c1a1c", shape) + painted("54302c", [(a - 0.6, b - 1) for a, b in put([((a - px) * 0.72, (b - py) * 0.6) for a, b in shape], px, py)])
    far, near = [], []
    for number in range(8):
        px, py = inside(number + 3, 0.95)
        (near if py > FLOOR + 3 else far).extend(tongue(px, py, 20 + 9 * math.sin(2.4 * number), 4.2, t, number, hot, 3))
    for number in range(6):
        life, (px, py) = cycle(t, number, 2), inside(number + 11, 0.85)
        near += painted(hot[2], ellipse(px, py, 5.4 * life, 3.8 * life, 14)) + painted(hot[4], ellipse(px - 1, py - 1, 1.8 * life, 1.3 * life, 8)) if life < 0.8 else painted(hot[3], *[spark(px + 22 * (life - 0.8) * k, py - 60 * (life - 0.8) + 9, 2.4) for k in (-2, 0, 2)])
    who = Avatar(MID + 3 * beat, FLOOR, arms=((112 + 12 * math.sin(TURN * 4 * t), 164), (112 - 12 * math.sin(TURN * 4 * t), 164)), feet=((-10, 3 + 15 * max(0.0, beat)), (10, 3 + 15 * max(0.0, -beat))), lean=0.08 * beat, sink=3, eyes="wide", mouth="open")
    return surface, far, who, near, hot[2], None


def ice_field(t, frame):
    slips = math.sin(TURN * t)
    surface = painted("1c3c68", pool(4)) + painted(ICE[2], pool(0)) + painted(ICE[3], pool(-7, seed=3))
    for number in range(9):
        px, py = inside(number, 0.8)
        surface += painted(ICE[4], line([(px - 13, py + 1.5), (px - 3, py - 1), (px + 5, py + 1), (px + 14, py - 2)]))
    shine = -130 + 260 * ((2 * t) % 1.0)
    surface += painted("ffffff", *[[(MID + shine + d, FLOOR + 9), (MID + shine + d + 5, FLOOR + 9), (MID + shine + d + 17, FLOOR - 9), (MID + shine + d + 12, FLOOR - 9)] for d in (0, 11) if abs(shine + d) < 62])
    far, near = [], []
    for number in range(16):
        a = TURN * number / 16 + 0.1
        px, py, tall = MID + (ACROSS + 1) * math.cos(a), FLOOR + (DEEP + 1) * math.sin(a), 12 + 9 * abs(math.sin(2.4 * number))
        lean = 4 * math.cos(a)
        spike = painted(ICE[1], [(px - 5, py + 2), (px + lean, py - tall), (px + 5, py + 2)]) + painted(ICE[3], [(px - 5, py + 2), (px + lean, py - tall), (px, py + 2)])
        (near if math.sin(a) > 0 else far).extend(spike)
    near += painted(ICE[4], *[spark(MID + 92 * math.sin(2.4 * n), FLOOR - 100 + 110 * cycle(t, n), 2.2 * math.sin(math.pi * cycle(t, n)) + 0.1) for n in range(14)])
    quick = math.sin(TURN * 2 * t)
    who = Avatar(MID + 20 * slips, FLOOR, arms=((88 + 42 * quick, 104 + 50 * quick), (88 - 42 * quick, 104 - 50 * quick)), feet=((-15 - 8 * math.sin(TURN * 2 * t + 1), 3), (15 + 8 * math.sin(TURN * 2 * t + 2), 3)), lean=0.24 * math.sin(TURN * 2 * t + 0.6), sink=9, eyes="wide", mouth="open" if quick > 0 else "grit")
    return surface, far, who, near, ICE[2], None


def swamp(t, frame):
    tones = ("16280a", "2e5010", "4c7c18", "86b81c", "e4ff90")
    surface = painted(tones[0], pool(4)) + painted(tones[1], pool(0)) + painted(tones[2], pool(-9, seed=4)) + painted(tones[1], *[ring(px, py, 11 * life + 1, 3 * life + 0.4, 0.8) for px, py, life in ((*inside(n, 0.8), cycle(t, n)) for n in range(8))])
    far, near = [], []
    for number in range(13):
        life, (px, py) = cycle(t, number, 2 if number % 2 else 1), inside(number + 2, 0.9)
        large = (3.4 + 2.6 * ((number * 0.618) % 1)) * min(1.0, 1.5 * life)
        bubble = (painted(tones[2], ellipse(px, py - large * 0.5, large + 1, large + 1, 16)) + painted(tones[3], ellipse(px, py - large * 0.5, large, large, 16)) + painted(tones[4], ellipse(px - large * 0.35, py - large * 0.9, large * 0.3, large * 0.3, 8))) if life < 0.82 else painted(tones[4], ring(px, py - large * 0.5, large + 26 * (life - 0.82), large + 20 * (life - 0.82), 0.6))
        (near if py > FLOOR + 2 else far).extend(bubble)
    for number in range(9):
        a = TURN * number / 9 + 0.5
        px, py = MID + (ACROSS - 3) * math.cos(a), FLOOR + (DEEP - 1) * math.sin(a)
        sway = 2.5 * math.sin(TURN * t + number)
        reed = painted("3c5c20", *[ribbon([(px + d, py), (px + d * 1.3 + sway * 0.5, py - high * 0.6), (px + d * 1.8 + sway, py - high)], [1.2, 1.0, 0.4]) for d, high in ((-3, 20), (0, 30), (3, 17))]) + painted("6c4424", ellipse(px + sway, py - 31, 1.8, 4.6, 10))
        (near if math.sin(a) > 0 else far).extend(reed)
    smell = [ribbon([(px + 4 * math.sin(5 * k / 7 + TURN * t + n), FLOOR - 24 - 72 * life - 3.4 * k) for k in range(8)], [0.3, 0.9, 1.2, 1.3, 1.2, 1.0, 0.7, 0.2]) for n, px, life in ((n, MID + 84 * math.sin(2.4 * n), cycle(t, n)) for n in range(6)) if 0.08 < life < 0.9]
    near += painted(tones[3], *smell)
    step = math.sin(TURN * t)
    who = Avatar(MID, FLOOR + 17, arms=((66 + 10 * step, 96 + 12 * step), (92, -126)), feet=((-9, 3 + 5 * max(0.0, step)), (9, 3 + 5 * max(0.0, -step))), lean=0.05 * step, sink=2, eyes="pain", mouth="none")
    return surface, far, who, near, tones[2], (tones[1], tones[2])


def blessed(t, frame):
    surface = painted("5c4410", pool(3, 0.0)) + painted("a87c20", pool(0, 0.0)) + painted("e8bc48", pool(-3, 0.0)) + painted("a87c20", pool(-7, 0.0)) + painted("f4d878", pool(-9, 0.0))
    for number in range(12):
        a = TURN * (t + number / 12)
        surface += painted("fffbe0", put([(0, -2.2), (1.0, 0), (0, 2.2), (-1.0, 0)], MID + 74 * math.cos(a), FLOOR + 17.6 * math.sin(a), 2.4, 0.0, 0.5))
    points = [(MID + 54 * math.cos(-TURN * t + TURN * 2 * k / 5), FLOOR + 13 * math.sin(-TURN * t + TURN * 2 * k / 5)) for k in range(6)]
    surface += painted("fffbe0", *[line([points[k], points[k + 1]]) for k in range(5)])
    far, near = [], []
    for number in range(15):
        a = TURN * number / 15
        px, py, up = MID + 82 * math.cos(a), FLOOR + 20 * math.sin(a), 46 + 34 * (0.5 + 0.5 * math.sin(TURN * 2 * t + 2.4 * number))
        beam = painted("ffe488", [(px - 2.4, py), (px + 2.4, py), (px + 1.2, py - up), (px - 1.2, py - up)]) + painted("fffbe0", [(px - 0.8, py), (px + 0.8, py), (px + 0.4, py - up), (px - 0.4, py - up)])
        (near if math.sin(a) > 0.1 else far).extend(beam)
    for number in range(12):
        life = cycle(t, number)
        px, py, s = MID + 78 * math.sin(2.4 * number), FLOOR - 6 - 116 * life, 4.6 * math.sin(math.pi * life)
        if s > 1.2:
            near += painted("fffbe0", [(px - s / 3, py - s), (px + s / 3, py - s), (px + s / 3, py - s / 3), (px + s, py - s / 3), (px + s, py + s / 3), (px + s / 3, py + s / 3), (px + s / 3, py + s), (px - s / 3, py + s), (px - s / 3, py + s / 3), (px - s, py + s / 3), (px - s, py - s / 3), (px - s / 3, py - s / 3)])
    joy = abs(math.sin(TURN * t))
    who = Avatar(MID, FLOOR - 13 * joy, arms=((104 + 8 * joy, 152), (104 + 8 * joy, 152)), feet=((-8, 3 - 2 * joy), (8, 3 - 2 * joy)), sink=5 * (1 - joy), eyes="shut", mouth="smile")
    return surface, far, who, near, "ffd860", None


def charged(t, frame):
    surface = painted("101638", pool(4)) + painted("1c2a68", pool(0)) + painted("2c409c", pool(-8, seed=5))
    far, near = [], []
    for number in range(7):
        chance = random.Random(frame // 2 * 17 + number)
        (ax, ay), (bx, by) = inside(number + 11 * (frame // 4), 0.95), inside(number + 2 + 11 * (frame // 4), 0.95)
        path = [(ax + (bx - ax) * k / 6 + chance.uniform(-5, 5), ay + (by - ay) * k / 6 + chance.uniform(-2.4, 2.4)) for k in range(7)]
        surface += painted(STORM[2], ribbon(path, [1.9] * 7)) + painted(STORM[4], ribbon(path, [0.8] * 7))
    for number in range(8):
        chance = random.Random(frame // 2 * 29 + number)
        px, py = inside(number + 8 * (frame // 4), 0.9)
        path = [(px + chance.uniform(-7, 7) * (k > 0), py - 8.5 * k) for k in range(int(chance.uniform(3, 7)))]
        bolt = painted(STORM[1], ribbon(path, [2.3] * len(path))) + painted(STORM[4], ribbon(path, [1.0] * len(path)))
        (near if py > FLOOR + 3 else far).extend(bolt)
    shaken = (frame // 8) % 2 == 0
    jerk = (1.8 if frame % 2 else -1.8) * shaken
    who = Avatar(MID + jerk, FLOOR, arms=((86 + 3 * jerk, 130 - 6 * jerk), (86 - 3 * jerk, 130 + 6 * jerk)) if shaken else ((48, 26), (48, 26)), feet=((-15, 3), (15, 3)), sink=3 if shaken else 8, eyes="wide" if shaken else "dizzy", mouth="grit" if shaken else "open", wild=True)
    return surface, far, who, near, STORM[2], None


def brambles(t, frame):
    surface = painted("1c1c10", pool(4)) + painted("2c3418", pool(0)) + painted("3c4820", pool(-8, seed=6))
    far, near = [], []
    for number in range(21):
        a = TURN * number / 21 + 0.3 * math.sin(number)
        reach = 0.55 + 0.42 * ((number * 0.618) % 1)
        px, py = MID + ACROSS * reach * math.cos(a), FLOOR + DEEP * reach * math.sin(a)
        if abs(px - MID) < 20 and py > FLOOR - 5:
            px += 26 * (1 if px > MID else -1)
        tall = (26 if py > FLOOR + 3 else 46) + 11 * math.sin(2.4 * number) + 3 * math.sin(TURN * t + number)
        bend = 10 * math.sin(1.7 * number) + 2.5 * math.sin(TURN * t + number)
        path = [(px + bend * (k / 7) ** 1.5 + 3 * math.sin(k + number), py - tall * k / 7) for k in range(8)]
        lines = painted("2a2410", ribbon(path, [3.6 * (1 - k / 8) + 0.9 for k in range(8)])) + painted("5c7428", ribbon(path, [2.3 * (1 - k / 8) + 0.5 for k in range(8)]))
        thorns = [[(path[k][0], path[k][1] + 1.8), (path[k][0] + (6.5 if k % 2 else -6.5), path[k][1] - 2.4), (path[k][0], path[k][1] - 1.8)] for k in range(1, 7)]
        lines += painted("d8c890", *thorns)
        if number % 4 == 0:
            lines += painted("b01c38", ellipse(*path[7], 4.6, 4.2, 14)) + painted("f05c6c", ellipse(path[7][0] - 1, path[7][1] - 1, 2.2, 2.0, 10))
        (near if py > FLOOR + 3 else far).extend(lines)
    step = math.sin(TURN * t)
    who = Avatar(MID + 3 * step, FLOOR, arms=((64 + 12 * step, 118), (64 - 12 * step, 118)), feet=((-7, 4 + 20 * max(0.0, step)), (7, 4 + 20 * max(0.0, -step))), lean=0.09 * step, sink=1, eyes="pain", mouth="grit")
    return surface, far, who, near, NATURE[2], None


def quicksand(t, frame):
    tones = ("4a3418", "8c6a34", "b8904c", "dcb870", "f8e4b0")
    surface = painted(tones[0], pool(4)) + painted(tones[1], pool(0)) + painted(tones[2], pool(-6, seed=7))
    for number in range(6):
        size = ((number / 6 - t) % 1.0)
        surface += painted(tones[1] if number % 2 else tones[3], ring(MID, FLOOR + 1, 82 * size + 4, 19.5 * size + 1, 1.5 * size + 0.3))
    for number in range(3):
        path = []
        for k in range(22):
            size, a = 1 - k / 22, TURN * (number / 3 + t) + 0.24 * k
            path.append((MID + 84 * size * math.cos(a), FLOOR + 1 + 20 * size * math.sin(a)))
        surface += painted(tones[0], ribbon(path, [1.9 * (1 - k / 22) + 0.3 for k in range(22)]))
    near = []
    for number in range(16):
        life = cycle(t, number)
        a, size = 2.4 * number + 2.4 * life, 1 - life
        near += painted(tones[4], ellipse(MID + 86 * size * math.cos(a), FLOOR + 1 + 20 * size * math.sin(a), 1.3, 0.9, 6))
    quick = math.sin(TURN * 2 * t)
    sinks = 0.5 - 0.5 * math.cos(TURN * t)
    who = Avatar(MID + 3 * quick, FLOOR + 40 + 9 * sinks, arms=((132 + 18 * quick, 168 + 14 * quick), (132 - 18 * quick, 168 - 14 * quick)), lean=0.10 * quick, tilt=0.07 * quick, eyes="wide", mouth="open")
    return surface, [], who, near, tones[3], (tones[1], tones[2])


def depths(t, frame):
    surface = painted("5c2ca8", pool(5)) + painted("b48cff", pool(2.4)) + painted("08050f", pool(0))
    for number in range(4):
        path = [(MID + 86 * (1 - k / 20) * math.cos(TURN * (number / 4 - t) + 0.22 * k), FLOOR + 20 * (1 - k / 20) * math.sin(TURN * (number / 4 - t) + 0.22 * k)) for k in range(20)]
        surface += painted("2a1450", ribbon(path, [2.6 * (1 - k / 20) + 0.3 for k in range(20)]))
    surface += painted("b48cff", *[spark(*inside(n + 1, 0.85), 1.9 * abs(math.sin(TURN * t + n)) + 0.2) for n in range(13)])
    far, near = [], []
    for number in range(9):
        px, py = inside(number + 2, 0.9)
        before = py > FLOOR + 2
        if before and abs(px - MID) < 15:
            px += 24 * (1 if px > MID else -1)
        tall = (34 if before else 58) + 9 * math.sin(TURN * t + 2.4 * number)
        toward = 0.30 * (MID - px)
        path = [(px + toward * (k / 8) ** 2 + 4 * math.sin(0.9 * k + TURN * t + number), py - tall * k / 8) for k in range(9)]
        arm = painted("5c2ca8", ribbon(path, [5.0 - 0.3 * k for k in range(9)])) + painted("08050f", ribbon(path, [3.6 - 0.25 * k for k in range(9)]))
        tip, way = path[8], 1 if px < MID else -1
        for finger in range(4):
            a = -1.9 + 0.55 * finger + 0.25 * math.sin(TURN * 2 * t + finger + number)
            reach = [(tip[0], tip[1]), (tip[0] + 6 * math.cos(a) * way * -1, tip[1] + 6 * math.sin(a)), (tip[0] + 10.5 * math.cos(a + 0.5) * way * -1, tip[1] + 10 * math.sin(a + 0.35))]
            arm += painted("5c2ca8", ribbon(reach, [2.5, 2.1, 1.0])) + painted("08050f", ribbon(reach, [1.5, 1.2, 0.4]))
        (near if before else far).extend(arm)
    pull = math.sin(TURN * t)
    who = Avatar(MID, FLOOR + 13 + 3 * pull, arms=((70 + 16 * pull, 126), (70 - 16 * pull, 126)), feet=((-11, 3), (11, 3)), lean=0.13 * pull, sink=6 + 2 * pull, look=1.6 * pull, eyes="wide", mouth="grit")
    return surface, far, who, near, "7c48d8", ("08050f", "1c0e38")


def zone(t, frame, kind):
    """A person on ground that does something to him. In the deep kinds, what is under the surface does not show."""
    surface, far, who, near, light, over = kind(t, frame)
    glow = 1 + 0.04 * math.sin(TURN * 2 * t)
    front = []
    if over:
        # the rings that he makes in the surface
        for life in ((2 * t) % 1.0, (2 * t + 0.5) % 1.0):
            front += painted(over[0], ring(MID, FLOOR + 4, 12 + 20 * life, 2.8 + 4.6 * life, 1.4 * (1 - life) + 0.2)) + painted(over[1], ring(MID, FLOOR + 4, 9 + 18 * life, 2.0 + 4.0 * life, 0.9 * (1 - life) + 0.1))
    figure = ["select-box 0 0 %d %d" % (ZONE_WIDE, FLOOR + 5)] + who.lines() + ["deselect-all"] if over else who.lines()
    return (layer("glow", painted(light, ellipse(MID, FLOOR - 22, 104 * glow, 62 * glow, 34), ellipse(MID, FLOOR - 16, 84 * glow, 44 * glow, 34)), 26, True) + layer("surface", surface) + layer("behind him", far)
            + layer("player", figure, outline=EDGE) + layer("rings at his legs", front) + layer("before him", near))


ZONES = {
    "lava_zone": dict(kind=lava), "ice_zone": dict(kind=ice_field), "swamp_zone": dict(kind=swamp), "holy_zone": dict(kind=blessed), "storm_zone": dict(kind=charged), "thorn_zone": dict(kind=brambles), "sand_zone": dict(kind=quicksand), "void_zone": dict(kind=depths),
}

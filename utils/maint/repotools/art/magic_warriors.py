# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of a warrior whose weapon has magic, and who aims it at the stick figure: magic_warriors.py <warrior> <out.macro>

The warrior comes from his macro in examples/art/warriors. The magic leaves from the real place of his weapon, and the weapon that
he throws or shoots goes on as a weapon with magic.
"""

import math
import os
import random
import sys

from avatar import INK
from macro_layers import ellipse, frames_of, moved, painted, ribbon, written
from magic_attack import missile
from magic_casts import circling, composed, struck, targets, thrown, worn_after
from magic_elements import FIRE, HOLY, ICE, STORM
from magic_parts import EDGE, layer, part, ring, smooth, spark

FROM = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..", "..", "examples", "art", "warriors")
# how far the warrior goes to the right, the place of the figure, and the sizes of the figure and of the magic
LEFT, HOME, SIZE, LARGE = 430, 194, 1.45, 1.35
# the time of a missile, and the parts of it at which it leaves and at which it hits
LASTS, LEAVES, HITS = 1150, 0.20, 0.64
FLIES = (HITS - LEAVES) * LASTS

ROSE = ("4a0a20", "a01840", "e84878", "ffb0c8", "fff4f8")
WIND = ("28485c", "5c94a8", "a0d4dc", "e0fbfa", "ffffff")
SUN = ("5a2408", "b85c10", "f0a428", "ffe078", "fffbe0")

# Each warrior has the ground of his picture, his move, the frame at which the magic leaves, and its place. `frames` are those of the
# move, where he does not use all of them. `drop` has the layers of the weapon that he lets go. `swing` is the layer of a weapon that
# leaves a light, with its first and its last frame. `look` has the words of the missile
WARRIORS = {
    "duelist": dict(ground=296, move="lunge", leaves=4, at=(26, 168), look=dict(tones=ROSE, kind="lance", trail="twist", big=1.25)),
    "legionary": dict(ground=296, move="throw", leaves=7, at=(36, 106), drop=("pilum shaft", "pilum iron", "pilum block"), look=dict(tones=FIRE, kind="arrow", trail="puff", shaft=13.0), heavy=True),
    "viking": dict(ground=332, move="sweep", leaves=9, at=(40, 196), swing=("axe", 5, 11), look=dict(tones=STORM, kind="crescent", trail="line", big=2.5), heavy=True, above="bolt"),
    "paladin": dict(ground=368, move="sweep", leaves=9, at=(119, 240), swing=("head of the hammer", 5, 11), look=dict(tones=HOLY, kind="crescent", trail="line", big=2.5), heavy=True, above="light"),
    "longbowman": dict(ground=336, move="shoot", leaves=13, at=(152, 166), drop=("arrow", "feathers 6", "head of the arrow 6", "way of the arrow"), look=dict(tones=FIRE, kind="arrow", trail="puff")),
    "crossbowman": dict(ground=240, move="shoot", leaves=8, at=(176, 83), drop=("bolt", "feathers", "head of the arrow"), look=dict(tones=STORM, kind="arrow", trail="line", shaft=3.4), sparks=True),
    "shortbowman": dict(ground=276, move="shoot", frames=(*range(11), *range(31, 44)), leaves=8, at=(143, 108), drop=("arrow", "feathers 6", "head of the arrow 6", "way of the arrow"), look=dict(tones=ICE, kind="arrow", trail="line", big=0.85), count=3),
    "bolaman": dict(ground=284, move="throw", leaves=23, at=(225, 92), drop=("ball", "cord", "way"), look=dict(tones=WIND, kind="bola", trail="twist", big=1.1), ties=True),
    "jaguar": dict(ground=320, move="throw", leaves=13, at=(194, 122), drop=("dart", "feathers of the dart", "feathers of the dart 2", "point of the dart"), look=dict(tones=SUN, kind="jaguar", trail="ribbon", big=1.7, shaft=7.0), heavy=True),
}


def middle_of(lines):
    """The middle of the strokes of a layer."""
    numbers = [[int(word) for word in each.split()[1:]] for each in lines if each.startswith("use-tool")]
    across, down = [n for each in numbers for n in each[::2]], [n for each in numbers for n in each[1::2]]
    return LEFT + (min(across) + max(across)) / 2, (min(down) + max(down)) / 2


def light_of(way, now, ends, tones):
    """The light that a weapon leaves. `way` has the times and the places of the weapon."""
    first = way[0][0]
    if not first < now < ends + 260:
        return []

    def place(time):
        at = max(0, sum(each[0] <= time for each in way) - 1)
        near = [way[min(max(k, 0), len(way) - 1)] for k in (at - 1, at, at + 1, at + 2)]
        t = part(time, near[1][0], max(near[2][0], near[1][0] + 1))
        return tuple(0.5 * (2 * q + (r - p) * t + (2 * p - 5 * q + 4 * r - s) * t * t + (3 * q - p - 3 * r + s) * t ** 3) for p, q, r, s in zip(*(each[1] for each in near)))

    front, back = min(now, ends), first + (ends - first) * smooth(part(now, first + 120, ends + 260))
    if front - back < 6:
        return []
    path = [place(back + (front - back) * step / 26) for step in range(27)]
    return sum((painted(tone, ribbon(path, [0.3 + half * math.sin(math.pi * min(1.0, 0.03 + 0.92 * (step / 26) ** 1.5)) for step in range(27)])) for tone, half in ((tones[1], 21), (tones[2], 16), (tones[3], 9), (tones[4], 3.6))), [])


def from_above(kind, hit, x, ground, tones):
    """A bolt of a storm, or a beam of light, that comes down on the place of the blow."""
    if not 0 <= hit < 420:
        return [], []
    age = hit / 420
    rings = painted(tones[3], ring(x, ground, 16 + 74 * smooth(age), 4 + 15 * smooth(age), 2.6 * (1 - age) + 0.3))
    if kind == "light":
        wide = 34 * math.sin(math.pi * min(1.0, 0.22 + 0.78 * age)) ** 0.8
        beam = [(tone, [(x - wide * part_of, -4), (x + wide * part_of, -4), (x + wide * part_of, ground), (x, ground + 5 * part_of), (x - wide * part_of, ground)]) for tone, part_of in ((tones[2], 1.0), (tones[3], 0.66), (tones[4], 0.34))]
        lights = [spark(x + 40 * math.sin(2.4 * n), ground - ((n * 0.618 + 1.3 * age) % 1) * ground, 4.5 * (1 - age)) for n in range(12)]
        return sum((painted(tone, shape) for tone, shape in beam), []) + painted(tones[4], *lights), rings
    if age > 0.72:
        return [], rings
    chance = random.Random(int(hit / 45) + 11)
    path = [(x + (chance.uniform(-17, 17) if 0 < k < 8 else 0), -4 + (ground + 4) * k / 8) for k in range(9)]
    arms = [[path[k], (path[k][0] + side * 20, path[k][1] + 15), (path[k][0] + side * 31, path[k][1] + 38)] for k, side in ((2, 1), (4, -1), (6, 1))]
    out = []
    for tone, half in ((tones[1], 7.0), (tones[2], 4.8), (tones[4], 2.3)):
        out += painted(tone, ribbon(path, [half * (1 - 0.6 * age)] * 9), *[ribbon(arm, [half * 0.6, half * 0.4, 0.3]) for arm in arms])
    return out + painted(tones[4], spark(x, ground - 4, 26 * (1 - age))), rings


def cords(hit, who, ground):
    """The cord of the bolas round his body, with its balls. It falls off him, and the balls roll away."""
    if not 0 < hit < 1750:
        return []
    off = part(hit, 1000, 1180)
    out, balls = [], []
    if off < 1:
        for number, high in enumerate((68, 76, 84)):
            left, right = who.at(-9, high), who.at(9, high + 3)
            sag = 3 + 2 * math.sin(hit / 60 + number)
            down = off * off * 60
            out.append(ribbon([(left[0], left[1] + down), ((left[0] + right[0]) / 2, (left[1] + right[1]) / 2 + sag + down), (right[0], right[1] + down)], [1.5, 1.8, 1.5]))
            swing = math.exp(-hit / 420) * math.sin(hit / 55 + 2 * number)
            end = (left if number % 2 else right)
            ball = (end[0] + (-9 if number % 2 else 9) + 9 * swing, end[1] + 13 - 6 * abs(swing))
            out.append(ribbon([end, ball], [1.1, 1.1]) if off == 0 else [end, end, end])
            balls.append((ball[0], ball[1] + (ground - 5 - ball[1]) * off * off))
    else:
        rolls = 1 - (1 - part(hit, 1180, 1750)) ** 2
        balls = [(who.x + side * (10 + 42 * rolls), ground - 5) for side in (-1.2, 0.9, 1.5)]
    fades = 1 - part(hit, 1500, 1750)
    return (painted("d8bc88", *out) if out else []) + sum((painted("3a2416", ellipse(px, py, 7 * fades, 7 * fades, 14)) + painted("8c5830", ellipse(px, py, 5.4 * fades, 5.4 * fades, 14)) + painted("d09860", ellipse(px - 1.6, py - 1.8, 1.7 * fades, 1.7 * fades, 8)) for px, py in balls if fades > 0.15), [])


def macro(name):
    who = WARRIORS[name]
    path = os.path.join(FROM, name + ".macro")
    frames, ground, look = frames_of(path), who["ground"], who["look"]
    with open(path, encoding="utf-8") as file:
        tags = {words[1]: (int(words[2]), int(words[3])) for words in (each.split() for each in file if each.startswith("new-tag"))}
    with open(path, encoding="utf-8") as file:
        wide, high = (int(word) for word in next(each for each in file if each.startswith("new-sprite")).split()[1:3])
    first, last = tags[who["move"]]
    used = [first + number for number in who.get("frames", range(last - first + 1))]

    def time_of(number):
        return next(int(each.split()[1]) for _, lines in frames[number - 1] for each in lines if each.startswith("frame-duration"))

    # the weapon that leaves is a weapon with magic from then on, and his own one goes away
    leaves, drop = who["leaves"], who.get("drop", ())
    numbers = []
    for at, number in enumerate(used):
        if drop and leaves <= at <= leaves + 5:
            frames.append([(part_name, [] if part_name.startswith(drop) and not (part_name + " ").startswith("arrow of") else lines) for part_name, lines in frames[number - 1]])
            numbers.append((len(frames), time_of(number)))
        else:
            numbers.append((number, time_of(number)))
    goes = sum(time for _, time in numbers[:leaves])
    times = [(time, number, False) for number, time in numbers[:leaves]]
    for number, time in numbers[leaves:]:
        times += [(time // 2, number, again) for again in (False, True)] if time >= 60 else [(time, number, False)]
    rest = range(tags["guard"][0], tags["guard"][1] + 1)
    while sum(time for time, _, _ in times) < goes + FLIES + (2250 if who.get("heavy") else 1900):
        times += [(time_of(number) // 2, number, again) for number in rest for again in (False, True)]

    start, chest = (LEFT + who["at"][0], who["at"][1]), ground - 86 * SIZE
    end = HOME + 16
    length = (start[0] - end) / LARGE
    swing = []
    if "swing" in who:
        part_name, begin, stop = who["swing"]
        swing = [(sum(time for _, time in numbers[:at]), middle_of(dict(frames[used[at] - 1])[part_name])) for at in range(begin, stop + 1)]
    count = who.get("count", 1)
    names = [each[6:] for each in missile(0.5, 0, **look) if each.startswith("layer ")]

    def one(now, number):
        """The layers of one missile. Where there are three, they go in a fan and come together."""
        t = LEAVES + (now - goes - 70 * number) / LASTS
        title = "missile: " if count == 1 else "missile %d: " % (number + 1)
        if not (LEAVES if swing else 0) < t < 1:
            return sum((layer(title + each, []) for each in names if each != "sign"), [])

        def over(px, py):
            share = (px - 34) / length
            fan = (number - (count - 1) / 2) * 34 * math.sin(math.pi * min(1.0, max(0.0, share)))
            return start[0] - LARGE * (px - 34), start[1] + (chest - start[1]) * share + fan + LARGE * (py - 60)

        kept, on = [], True
        for each in moved(missile(t, round(now / 45), end=34 + length, **look), over):
            if each.startswith("layer "):
                on = each != "layer sign"
                each = "layer " + title + each[6:]
            if on:
                kept.append(each)
        return kept

    def effects(now):
        hit, tones, over_head, cord = now - goes - FLIES, look["tones"], None, []
        if who.get("heavy"):
            (x, lines, over_head), (_, white, _) = (thrown(now, hit, HOME, ground, SIZE, 98, each) for each in (tones[2], INK))
            worn = worn_after(hit, 900, 1500)
        else:
            figure, tone = struck(hit, tones, HOME, ground, (1 - part(hit, 1000, 1180)) * (hit > 0) if who.get("ties") else 0.0)
            white, worn = figure.lines(), worn_after(hit, 500, 1300)
            x, lines, cord = figure.x, figure.lines(tone), cords(hit, figure, ground) if who.get("ties") else []
        stars = circling(now, over_head, SIZE)
        out = layer("shadow of the target", painted("191a24", ellipse(x, ground + 1, 30, 5, 24)), 150) + targets(white, lines, tones[2], worn, (LEFT + wide, high)) + layer("stars", stars, outline=EDGE if stars else None)
        if who.get("ties"):
            out += layer("cord round the target", cord)
        if swing:
            out += layer("light of the weapon", light_of(swing, now, goes + 60, tones), 215)
        if "above" in who:
            beam, rings = from_above(who["above"], hit, HOME + 6, ground, tones)
            out += layer("from above", beam, 225) + layer("ring on the ground", rings, 220)
        if who.get("sparks"):
            chance = random.Random(int(now / 45))
            arcs = [ribbon([(x + chance.uniform(-20, 20), ground - 186 * k / 7 * 0.9 - 8) for k in range(at, at + 4)], [1.6, 1.3, 1.0, 0.4]) for at in (0, 2, 4)] if 0 < hit < 700 else []
            out += layer("sparks on the target", painted(tones[4], *arcs) if arcs else [])
        return out + sum((one(now, number) for number in range(count)), [])

    return composed(name + "_cast", (LEFT + wide, high), LEFT, frames, times, effects)


if __name__ == "__main__":
    if len(sys.argv) != 3 or sys.argv[1] not in WARRIORS:
        sys.exit(__doc__ + "\n" + " ".join(WARRIORS))
    written(sys.argv[2], macro(sys.argv[1]))

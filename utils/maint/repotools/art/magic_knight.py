# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the knight of the void, whose sweep sends a blade of the void at the stick figure: magic_knight.py <out.macro>

The knight comes from his macro in examples/art/warriors. The light follows the real way of his blade, and the blade of the void
leaves from its point.
"""

import math
import os
import random
import sys

import void_knight_animation as knight
from avatar import INK, Avatar, mixed
from macro_layers import ellipse, frames_of, moved, painted, ribbon, written
from magic_attack import DARK
from magic_casts import composed
from magic_parts import EDGE, drawn, layer, part, ring, smooth, spark
from magic_status import star_shape

FROM = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..", "..", "examples", "art", "warriors", "void_knight.macro")
WIDE, HIGH, LEFT, GROUND = 1720, 704, 620, 658
TARGET, SIZE, BLADE = 330, 2.3, 346
# the first frames of the sweep and of the guard in his macro. Then the frames of the sweep that begin the light and the blade
SWEEP, GUARD, LIGHTS, LEAVES = 60, 1, 6, 10
FLIES, THROWN = 400, 215


def blades():
    """The time of each frame of the sweep, and the place of his grip, the angle and the part of the blade that shows."""
    out, now, before = [], 0, None
    for time, pose in dict(knight.MOVES)["sweep"]:
        _, before = knight.drawn(pose, before)
        out.append((now, before["blade"]))
        now += time
    return out


WAY = blades()
BEGINS, GOES = WAY[LIGHTS][0], WAY[LEAVES][0]


def on_blade(now, along):
    """A place on the blade at a time. It goes smoothly through the blades of the frames."""
    at = max(0, next((number for number, (time, _) in enumerate(WAY) if time > now), len(WAY)) - 1)
    last = len(WAY) - 1
    after = min(at + 1, last)
    t = part(now, WAY[at][0], max(WAY[after][0], WAY[at][0] + 1))
    near = [(*hold, angle, away) for hold, angle, away in (WAY[each][1] for each in (max(at - 1, 0), at, after, min(at + 2, last)))]
    x, y, angle, away = (0.5 * (2 * q + (r - p) * t + (2 * p - 5 * q + 4 * r - s) * t * t + (3 * q - p - 3 * r + s) * t ** 3) for p, q, r, s in zip(*near))
    return LEFT + x + along * away * math.cos(angle), y + along * away * math.sin(angle)


def light_of_sweep(now):
    """A black light with a bright edge, where the point of the blade was."""
    if not BEGINS < now < GOES + 300:
        return []
    front, back = min(now, GOES + 40), BEGINS + (GOES + 40 - BEGINS) * smooth(part(now, BEGINS + 110, GOES + 300))
    if front - back < 8:
        return []
    path = [back + (front - back) * step / 30 for step in range(31)]
    out = []
    for tone, wide in ((DARK[2], 168), (DARK[1], 138), (DARK[0], 104)):
        outer = [on_blade(each, BLADE + 8) for each in path]
        inner = [on_blade(each, BLADE + 8 - wide * math.sin(math.pi * min(1.0, 0.04 + 0.90 * (step / 30) ** 1.4)) ** 0.8) for step, each in enumerate(path)]
        out += painted(tone, outer + inner[::-1])
    for tone, half in ((DARK[3], 7.0), (DARK[4], 2.6)):
        out += painted(tone, ribbon([on_blade(each, BLADE + 8) for each in path], [0.4 + half * math.sin(math.pi * (step + 0.5) / 31) for step in range(31)]))
    return out


def crescent(x, y, size, thick=1.0):
    """The blade of the void. Its edge is to the left."""
    edge = [(x - size * 62 * math.cos(a), y + size * 128 * math.sin(a) / math.sin(1.3)) for a in (-1.3 + 2.6 * step / 22 for step in range(23))]
    back = [(x - size * (62 - 46 * thick) * math.cos(a) + size * 10 * (1 - thick), y + size * 128 * math.sin(a) / math.sin(1.3)) for a in (1.3 - 2.6 * step / 22 for step in range(23))]
    return edge, edge + back


def wave(now):
    """The blade of the void on its way: what it leaves behind it, its glow and itself."""
    at = part(now, GOES, GOES + FLIES)
    if not 0 < at < 1:
        return [], [], []
    start, end = on_blade(GOES, BLADE), (TARGET + 50, GROUND - 84 * SIZE)

    def place(share):
        share = max(0.0, share) ** 1.15
        return start[0] + (end[0] - start[0]) * share, start[1] + (end[1] - start[1]) * share

    (x, y), size = place(at), 0.55 + 0.60 * smooth(part(at, 0.0, 0.45))
    left = []
    for number in range(5, 0, -1):
        px, py = place(at - 0.075 * number)
        if at > 0.075 * number * 0.6:
            left += painted(mixed(DARK[2], DARK[1], number / 6), crescent(px, py, size * (1 - 0.08 * number), 0.34 - 0.04 * number)[1])
    chance = random.Random(5)
    for number in range(16):
        high, age = chance.uniform(-1, 1), (at * 3.1 + chance.random()) % 1.0
        far = 40 + 190 * age
        if far < start[0] - x + 60:
            left += painted(DARK[3 if number % 3 else 4], ribbon([(x + far, y + 112 * size * high), (x + far + 50 * (1 - age), y + 112 * size * high)], (2.6 * (1 - age) + 0.4, 0.3)))
    edge, shape = crescent(x, y, size)
    blade = painted(DARK[2], crescent(x, y, size * 1.05, 1.12)[1]) + painted(DARK[0], shape)
    stars = [spark(x - size * 42 * math.cos(1.1 * high), y + size * 112 * high, 2.2 + 1.6 * math.sin(14 * at + 5 * high)) for high in (-0.72, -0.44, -0.15, 0.12, 0.37, 0.66)]
    blade += painted(DARK[3], *stars) + painted(DARK[3], ribbon(edge, [0.5 + 6.5 * size * math.sin(math.pi * (step + 0.5) / 23) for step in range(23)])) + painted(DARK[4], ribbon(edge, [0.3 + 2.8 * size * math.sin(math.pi * (step + 0.5) / 23) for step in range(23)]))
    return left, painted(DARK[2], ellipse(x - 10, y, 105 * size, 150 * size, 30), ellipse(x - 10, y, 78 * size, 122 * size, 30)), blade


def burst(now):
    """The void opens where the blade hits, and it closes again."""
    age = part(now, GOES + FLIES, GOES + FLIES + 480)
    if not 0 < age < 1:
        return [], []
    x, y = TARGET + 10, GROUND - 84 * SIZE
    big = math.sin(math.pi * min(1.0, 0.18 + age)) ** 0.7
    chance = random.Random(3)
    thorns = []
    for number in range(15):
        a, far = 2 * math.pi * number / 15 + chance.uniform(-0.12, 0.12), chance.uniform(95, 185) * (1 - (1 - age) ** 3)
        root = 52 * big
        thorns.append([(x + root * math.cos(a - 0.16), y + root * math.sin(a - 0.16)), (x + far * math.cos(a), y + far * math.sin(a)), (x + root * math.cos(a + 0.16), y + root * math.sin(a + 0.16))])
    out = []
    if big > 0.1 and age < 0.85:
        shown = [[(x + (px - x) * (1 - smooth(part(age, 0.35, 0.85))), y + (py - y) * (1 - smooth(part(age, 0.35, 0.85)))) for px, py in thorn] for thorn in thorns]
        out = painted(DARK[2], *shown) + drawn((DARK[3], [ellipse(x, y, 66 * big, 66 * big, 34)]), (DARK[2], [ellipse(x, y, 61 * big, 61 * big, 34)]), (DARK[0], [ellipse(x, y, 54 * big, 54 * big, 34)]))
        out += painted(DARK[3], *[ring(x, y, (16 + 13 * k) * big, (16 + 13 * k) * big, 1.5, 9 * age + 2.1 * k, 9 * age + 2.1 * k + 2.4, 16) for k in range(3)])
    grow = 1 - (1 - age) ** 2.4
    far = painted(DARK[3], ring(x, y, 60 + 120 * grow, 60 + 120 * grow, 6 * (1 - age) + 0.4))
    bits = [spark(x + (60 + 190 * grow * quick) * math.cos(a), y + (60 + 170 * grow * quick) * math.sin(a), 7 * (1 - age)) for a, quick in ((chance.uniform(0, 6.3), chance.uniform(0.4, 1.0)) for _ in range(18))]
    flash = 1 - part(age, 0.0, 0.2)
    return out, far + painted(DARK[4], *bits) + (painted(DARK[4], spark(x, y, 190 * flash)) if flash > 0.05 else [])


def target(now):
    """The stick figure, whom the blade throws head over heels. He sits, he gets up, and he walks to his place again."""
    hit = now - GOES - FLIES
    breath, words = math.sin(now / 260), dict(size=SIZE, thick=4.4)
    tone = mixed(INK, "a070f0", 0.85 * (1 - smooth(part(hit, 900, 1500))) * (hit > 0))
    if hit < 0:
        comes = smooth(part(hit, -640, -330))
        up = (26 + 34 * comes, 14 + 146 * comes)
        who = Avatar(TARGET, GROUND, arms=(up, up), lean=-0.10 * comes, sink=2 + breath + 5 * comes, look=1.6, eyes="wide" if comes > 0.1 else "open", mouth="open" if comes > 0.5 else "flat", **words)
        return who.x, who.lines(tone), None
    if hit < 560:
        share = hit / 560
        x, high, turn = TARGET - THROWN * (1 - (1 - share) ** 1.5), 105 * math.sin(math.pi * share), -2 * math.pi * smooth(share)
        who = Avatar(x, GROUND - high, arms=((104, 128), (96, 110)), feet=((-15, 6), (13, 4)), sink=5, eyes="pain", mouth="open", **words)
        cx, cy = x, GROUND - high - 62 * SIZE
        rolled = moved(who.lines(tone), lambda px, py: (cx + (px - cx) * math.cos(turn) - (py - cy) * math.sin(turn), cy + (px - cx) * math.sin(turn) + (py - cy) * math.cos(turn)))
        return x, rolled, None
    gone = TARGET - THROWN
    if hit < 1180:
        lands = math.exp(-5 * part(hit, 560, 900)) * math.sin(22 * part(hit, 560, 900))
        who = Avatar(gone, GROUND, arms=((40, 20), (40, 20)), sits=True, sink=42 + 3 * lands, tilt=0.16 * math.sin(now / 120), lean=0.05 * math.sin(now / 120 + 1), eyes="dizzy", mouth="open", **words)
        return gone, who.lines(tone), who.on_head(0, 24)
    if hit < 1400:
        rises = smooth(part(hit, 1180, 1400))
        who = Avatar(gone, GROUND, arms=((40 - 14 * rises, 20 - 6 * rises),) * 2, sink=36 * (1 - rises), lean=0.20 * math.sin(math.pi * rises), eyes="shut", mouth="flat", **words)
        return gone, who.lines(tone), None
    walks = part(hit, 1400, 2150)
    if walks < 1:
        x, step, strong = gone + THROWN * smooth(walks), 5 * math.pi * walks, math.sin(math.pi * walks) ** 0.5
        feet = [(15 * strong * math.cos(each), 3 + 9 * strong * max(0.0, -math.sin(each))) for each in (step + math.pi, step)]
        arms = [(26 * strong * math.cos(each), 14 + 30 * strong * math.cos(each)) for each in (step, step + math.pi)]
        who = Avatar(x, GROUND, arms=arms, feet=feet, lean=0.08 * strong, sink=3, knees="right", look=2.0, eyes="angry", mouth="flat", **words)
        return x, who.lines(tone), None
    who = Avatar(TARGET, GROUND, sink=2 + breath, look=1.6, **words)
    return TARGET, who.lines(tone), None


def effects(now):
    x, lines, dizzy = target(now)
    out = layer("shadow of the target", painted("5a5862", ellipse(x, GROUND + 2, 50, 8, 28)), 190) + layer("target", lines, outline=EDGE)
    stars = []
    if dizzy:
        stars = painted("ffd65c", *[star_shape(dizzy[0] + 46 * math.cos(a), dizzy[1] + 12 * math.sin(a), 9 + 2 * math.sin(a), a) for a in (now / 150 + 2 * math.pi * k / 3 for k in range(3))])
    left, glow, blade = wave(now)
    hole, pieces = burst(now)
    return (out + layer("stars", stars, outline=EDGE if stars else None) + layer("light of the sweep", light_of_sweep(now), 225) + layer("what the blade leaves", left, 190) + layer("glow of the blade", glow, 46)
            + layer("blade of the void", blade) + layer("hole", hole, 245) + layer("pieces", pieces, 235))


def schedule():
    """The sweep, and then his guard. After the blade leaves, each of his frames is two frames of the picture."""
    out = []
    for number, (time, _) in enumerate(dict(knight.MOVES)["sweep"]):
        out += [(time, SWEEP + number, False)] if number < LEAVES else [(time // 2, SWEEP + number, again) for again in (False, True)]
    return out + [(time // 2, GUARD + number, again) for number, (time, _) in enumerate(dict(knight.MOVES)["guard"]) for again in (False, True)]


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    written(sys.argv[1], composed("void_knight_cast", (WIDE, HIGH), LEFT, frames_of(FROM), schedule(), effects))

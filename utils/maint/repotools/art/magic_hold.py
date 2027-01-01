# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The magic that holds or keeps away: a wall of ice, a ward, hands from a grave, chains, a storm and a stop of time.

Each gives the layers of a frame at the part `t`.
"""

import math
import random

from macro_layers import curve, ellipse, line, painted, ribbon, shaded
from nova_surfaces import Wall, spread
from magic_parts import EDGE, GROUND, MIDDLE, drawn, layer, part, puffs, put, ring, smooth, spark, sprung, stone, thrown

ICE = ("1c3c78", "3672b8", "6cb0e8", "aee0fa", "f4fdff")


def wall_piece(kind, x, y, tall, half, lean, tones, t, number, up):
    """One piece of a wall that is not of ice: a flame, a stem with thorns, or a bone."""
    out = []
    if kind == "flame":
        for tone, size in zip(tones, (1.35, 1.12, 0.84, 0.56, 0.30)):
            left, right = [], []
            for step in range(9):
                far = step / 8
                sway = (1 + 7 * far) * math.sin(7 * far - 26 * t + 1.9 * number)
                wide = half * 1.5 * size * (1 - far) ** 0.62 * (1 + 0.16 * math.sin(11 * far - 34 * t + number)) * (0.75 + 0.25 * up)
                high = y + 5 - tall * 1.08 * far * (0.45 + 0.55 * size / 1.35) * (1 + 0.08 * math.sin(30 * t + 3 * number))
                left.append((x + lean * tall * far + sway - wide, high))
                right.append((x + lean * tall * far + sway + wide, high))
            out += painted(tone, left + right[::-1])
        return out
    if kind == "thorn":
        path = [(x + lean * tall * far + 7 * math.sin(6.5 * far + 1.7 * number) * (0.4 + 0.6 * far), y + 3 - tall * far) for far in (step / 14 for step in range(15))]
        widths = [half * (0.62 - 0.44 * step / 14) for step in range(15)]
        out = painted(tones[1], ribbon(path, widths)) + painted(tones[2], ribbon([(a - 1.4, b) for a, b in path], [wide * 0.55 for wide in widths])) + painted(tones[3], ribbon([(a - 2.4, b) for a, b in path], [wide * 0.16 for wide in widths]))
        for step in range(1, 14):
            (a, b), side = path[step], 1 if step % 2 else -1
            out += painted(tones[3], [(a + side * widths[step] * 0.7, b + 3.5), (a + side * (widths[step] + 9 - 0.3 * step), b - 5), (a + side * widths[step] * 0.7, b - 2.5)])
        if number % 3 == 0:
            a, b = path[11]
            out += painted("a8203c", *[ellipse(a + 4.4 * math.cos(k * 1.2566), b + 4.4 * math.sin(k * 1.2566), 3.4, 3.4, 9) for k in range(5)]) + painted("e85a70", ellipse(a, b, 3.0, 3.0, 9))
        return out
    # a bone stands on its end, and each second one has a skull on it
    shaft = [(x - half * 0.42, y + 3), (x - half * 0.32 + lean * tall * 0.5, y - tall * 0.5), (x - half * 0.44 + lean * tall, y - tall * 0.94), (x + half * 0.44 + lean * tall, y - tall * 0.94), (x + half * 0.32 + lean * tall * 0.5, y - tall * 0.5), (x + half * 0.42, y + 3)]
    top = (x + lean * tall, y - tall * 0.95)
    out = painted(tones[2], shaft, ellipse(top[0] - half * 0.38, top[1], half * 0.46, half * 0.46, 12), ellipse(top[0] + half * 0.38, top[1], half * 0.46, half * 0.46, 12))
    out += painted(tones[1], [shaft[3], shaft[4], shaft[5], (x + half * 0.1, y + 3), (x + half * 0.08 + lean * tall * 0.5, y - tall * 0.5), (x + half * 0.1 + lean * tall, y - tall * 0.9)]) + painted(tones[3], line([(x - half * 0.2, y), (x - half * 0.12 + lean * tall * 0.5, y - tall * 0.5), (x - half * 0.2 + lean * tall, y - tall * 0.9)]))
    if number % 2:
        a, b, size = top[0], top[1] - half * 0.5, half * 0.095
        out += painted(tones[2], put(curve([(0, -14), (9, -12), (13.5, -4), (12, 4), (7.5, 7), (6.5, 13), (-6.5, 13), (-7.5, 7), (-12, 4), (-13.5, -4), (-9, -12), (0, -14)], 4), a, b, size)) + painted(tones[3], put(curve([(-3, -12), (-9, -9), (-11, -3), (-6, -6), (-3, -12)], 3), a, b, size))
        out += painted(tones[0], *[ellipse(a + side * 5 * size, b + 0.5 * size, 3.8 * size, 4 * size, 10) for side in (-1, 1)], put([(0, 4), (1.8, 7.5), (-1.8, 7.5)], a, b, size), *[line(put([(k, 9.5), (k, 13)], a, b, size)) for k in (-3.4, 0, 3.4)])
    return out


def ice_wall(t, frame, ice=ICE, edge="122850", kind="crystal"):
    """Crystals of ice come up side by side, from the middle to both ends. They hold, and then the wall breaks."""
    crystals, chance = [], random.Random(21)
    for number in range(11):
        from_middle = abs(number - 5)
        crystals.append((MIDDLE + 17.5 * (number - 5), GROUND + (3 if number % 2 else -3), (112 - 7.5 * from_middle + chance.uniform(-16, 16)) * (1.0 if number % 2 else 0.84), 11.5 + chance.uniform(-1.5, 2), 0.030 * (number - 5) + chance.uniform(-0.05, 0.05), 0.03 + 0.045 * from_middle, number))
    breaks, out = 0.76, []
    out += layer("frost on the ground", drawn((ice[1], [ellipse(MIDDLE, GROUND + 4, 112 * smooth(t / 0.30), 15 * smooth(t / 0.30), 36)]), (ice[3], [ring(MIDDLE, GROUND + 4, 112 * smooth(t / 0.30), 15 * smooth(t / 0.30), 0.8)] + [
        line([(MIDDLE + 112 * smooth(t / 0.3) * far * math.cos(a), GROUND + 4 + 15 * smooth(t / 0.3) * far * math.sin(a)) for far in (0.55, 0.95)]) for a in (2 * math.pi * step / 16 for step in range(16))])), 190 * (1 - part(t, 0.88, 1.0)))
    shards = []
    for side in (0, 1):
        for x, y, high, half, lean, start, number in crystals:
            if number % 2 != side:
                continue
            up = sprung(part(t, start, start + 0.17))
            gone = t >= breaks + 0.016 * abs(number - 5)
            if kind == "flame":
                # a fire burns down, and it does not break
                up, gone = up * (1 - smooth(part(t, breaks - 0.06 + 0.01 * abs(number - 5), 0.97))), False
            lines = []
            if up > 0.02 and not gone:
                tall = high * up
                shake = 1.3 * math.sin(40 * t + number) * part(t, breaks - 0.07, breaks)

                def at(aside, along):
                    return x + shake + aside * half * (1 - 0.10 * along) + lean * tall * along, y - tall * along

                shape = [at(-0.9, -0.02), at(-1.0, 0.62), at(-0.55, 0.88), at(0.05, 1.0), at(0.7, 0.84), at(1.0, 0.58), at(0.9, -0.02)]
                inside = painted(ice[3], [at(-1.1, -0.1), at(-1.1, 0.62), at(-0.55, 0.9), at(0.05, 1.05), at(-0.35, 0.70), at(-0.42, -0.1)])
                inside += painted(ice[1], [at(0.42, -0.1), at(0.46, 0.62), at(0.05, 1.02), at(0.8, 0.9), at(1.2, 0.6), at(1.2, -0.1)]) + painted(ice[4], line([at(-0.35, 0.02), at(-0.35, 0.70), at(0.04, 0.98)]), line([at(-0.35, 0.70), at(0.46, 0.62)]))
                inside += painted(ice[3], line([at(0.0, 0.30), at(0.22, 0.42)]), line([at(-0.05, 0.20), at(0.30, 0.38)])) + painted(ice[4], [at(-0.84, 0.20), at(-0.70, 0.20), at(-0.76, 0.56), at(-0.88, 0.52)])
                # the cracks of its last moment
                inside += painted(ice[4], line([at(-0.9, 0.30), at(-0.2, 0.44), at(0.1, 0.36), at(0.9, 0.52)]), line([at(0.1, 0.36), at(0.3, 0.12)]), line([at(-0.2, 0.44), at(-0.1, 0.74)])) if t > breaks - 0.06 else []
                lines = shaded(painted(ice[2], shape), inside) if kind == "crystal" else wall_piece(kind, x + shake, y, tall, half, lean, ice, t, number, up)
            out += layer("crystal %d" % (number + 1), lines, outline=edge if lines and kind != "flame" else None)
            if gone:
                age = (t - breaks - 0.016 * abs(number - 5)) * 2.6
                for step in range(7):
                    along, quick = (step + 0.5) / 7, random.Random(100 * number + step)
                    px, py = x + lean * high * along + quick.uniform(-46, 46) * age, y - high * along + quick.uniform(-44, 6) * age + 210 * age * age
                    if py < GROUND + 8:
                        shards.append((put(((-1.5, 0.35), (-0.2, -0.7), (1.7, -0.25), (0.1, 0.55)) if step % 2 else ((-1.1, 0.7), (0.1, -1.4), (0.9, 0.5)), px, py, quick.uniform(4, 9) * (1 - 0.5 * part(age, 0, 0.6)), 7 * age + step), step))
    mist = [(MIDDLE + 20 * (number - 5) + 5 * math.sin(7 * t + number), GROUND + 3 - 4 * math.sin(3 * t + 2 * number), 9 * smooth(part(t, 0.05 + 0.02 * abs(number - 5), 0.35)) * (1 - part(t, 0.85, 1.0))) for number in range(11)]
    out += layer("shards", sum((painted(ice[2 + step % 3], shape) for shape, step in shards), []), 255 * (1 - part(t, 0.93, 1.0)), outline=edge if shards and kind != "flame" else None)
    out += layer("mist", puffs(mist, (ice[3], ice[4])), 105)
    glints = [] if kind != "crystal" else [spark(x + lean * high * 0.9, y - high * 0.9, 7 * max(0.0, math.sin(math.pi * part((t * 2.1 + 0.37 * number) % 1.0, 0.0, 0.35)))) for x, y, high, _, lean, start, number in crystals if start + 0.2 < t < breaks - 0.05]
    return out + layer("glints", painted("ffffff", *[each for each in glints if abs(each[0][0] - each[4][0]) > 2]) if glints else [], 235)


SPELL = ("2a0e4e", "6a2ab0", "a050e8", "d898ff", "fff2ff")


def arcane_ward(t, frame, glow=SPELL, sides=6, shot_tones=("b8300c", "ffb838", "fff2b0", "f0701a")):
    """A dome of plates with six sides closes round a person. A bolt strikes it, and the light goes round the dome."""
    size, middle, spin = 84, (112, 124), 0.9 * t
    hit, where = 0.52, (0.88, -0.22, 0.42)

    def place(at, far=None, turn=None):
        x, y, z = at
        turn, far = spin if turn is None else turn, far or size
        x, z = x * math.cos(turn) + z * math.sin(turn), z * math.cos(turn) - x * math.sin(turn)
        y, z = y * math.cos(0.24) + z * math.sin(0.24), z * math.cos(0.24) - y * math.sin(0.24)
        return middle[0] + far * x, middle[1] + far * 0.96 * y, z

    lights = {}
    for near in (False, True):
        wall = Wall(place, t, near, frame)
        tones = {tone: [] for tone in range(4)}
        for number, at in enumerate(spread(104)):
            # the plates close from the ground to the top, and they open from the top
            there = smooth(part(t, 0.04 + 0.13 * (1 - at[1]), 0.13 + 0.13 * (1 - at[1]))) * (1 - smooth(part(t, 0.84 + 0.05 * (1 + at[1]), 0.90 + 0.05 * (1 + at[1]))))
            if there < 0.05:
                continue
            x, y, z = place(at)
            direct = place(where, None, 0.0)
            far = math.hypot(x - direct[0], y - direct[1]) / size
            wave = math.exp(-((far - 2.6 * (t - hit) / 0.30) ** 2) / 0.05) * (1 - part(t, hit + 0.02, hit + 0.34)) if t >= hit else 0.0
            new = 1 - part(t, 0.10 + 0.13 * (1 - at[1]), 0.24 + 0.13 * (1 - at[1]))
            tone = 3 if wave > 0.55 or new > 0.7 else 2 if wave > 0.2 or new > 0.25 or math.sin(3.7 * number + 9 * t) > 0.93 else 1 if number % 3 else 0
            tones[tone] += wall.shape(at, [(0.155 * there * math.cos(a), 0.155 * there * math.sin(a)) for a in (math.pi / 6 + step * 2 * math.pi / sides for step in range(sides))], 0.0, 0.02)
        lights[near] = tones
    colors = (glow[1], glow[2], glow[3], glow[4])
    there = smooth(part(t, 0.02, 0.22)) * (1 - smooth(part(t, 0.86, 0.99)))
    out = layer("circle on the ground", drawn((glow[2], [ring(middle[0], GROUND + 2, 88 * there, 22 * there, 1.7)]), (glow[3], [ring(middle[0], GROUND + 2, 74 * there, 18 * there, 0.8)] + [
        put([(-3, 0), (0, -1.4), (3, 0), (0, 1.4)], middle[0] + 81 * there * math.cos(a), GROUND + 2 + 20 * there * math.sin(a), 1.2) for a in (2 * math.pi * step / 14 + 1.4 * t for step in range(14))])) if there > 0.05 else [], 230)
    out += layer("far plates", drawn(*[(colors[tone], lights[False][tone]) for tone in range(4)]), 80)
    out += layer("glow of the dome", painted(glow[2], ellipse(*middle, size * 1.10, size * 1.06, 40), ellipse(*middle, size * 1.03, size * 0.99, 40)) if there > 0.5 else [], 26 * there, True)
    out += layer("near plates", drawn(*[(colors[tone], lights[True][tone]) for tone in range(4)]), 150)
    edge_end = 2 * math.pi * smooth(part(t, 0.05, 0.36))
    edge_gone = smooth(part(t, 0.86, 0.98))
    out += layer("edge", drawn((glow[3], [ring(*middle, size, size * 0.96, 1.5, math.pi / 2, math.pi / 2 + edge_end)]), (glow[4], [ring(*middle, size, size * 0.96, 0.6, math.pi / 2, math.pi / 2 + edge_end)])) if edge_end > 0.1 and edge_gone < 0.97 else [], 240 * (1 - edge_gone))
    spot = place(where, None, 0.0)
    bolt = part(t, hit - 0.13, hit)
    shot = []
    if 0 < bolt < 1:
        x, y = 262 + (spot[0] + 8 - 262) * bolt, 60 + (spot[1] - 60) * bolt
        shot = drawn((shot_tones[0], [ribbon([(x, y), (x + 30, y - 17), (x + 52, y - 30)], [7, 4, 0.4])]), (shot_tones[1], [ribbon([(x, y), (x + 20, y - 11), (x + 32, y - 18)], [4.6, 2.4, 0.3]), ellipse(x, y, 6, 6, 14)]), (shot_tones[2], [ellipse(x - 1, y, 3.2, 3.2, 12)]))
    out += layer("bolt", shot)
    age = part(t, hit, hit + 0.16)
    burst = []
    if t >= hit and age < 1:
        burst = drawn((shot_tones[1], [spark(*spot[:2], 34 * (1 - age))]), ("ffffff", [spark(*spot[:2], 20 * (1 - age)), ring(spot[0], spot[1], 30 * smooth(age), 36 * smooth(age), 1.8 * (1 - age) + 0.3)]),
                      (shot_tones[-1], [spark(spot[0] + 52 * age * math.cos(a), spot[1] + 52 * age * math.sin(a) + 20 * age * age, 3 * (1 - age) + 0.5) for a in (-1.5 + 0.42 * step for step in range(8))]))
    return out + layer("hit", burst, 245)


GRAVE = ("0a1c12", "174a2c", "3c9a50", "86f08c", "e6f6d2")
BONES = ("3a3428", "8a8064", "cabf9a", "f2ebd0")


def bone_hand(x, y, size, lean, close, face, bones=BONES):
    """A hand of bone on its arm. Its wrist is at (x, y), `close` is how far its fingers are in, and `face` is the side of its thumb."""
    def at(a, b):
        return put([(a * face, b)], x, y, size, lean)[0]

    out = []
    for aside, tone in ((3.0, 1), (-2.6, 2)):
        out += painted(bones[tone], ribbon([at(aside, 64), at(aside * 0.75, 32), at(aside, 2)], [2.1 * size, 1.3 * size, 2.2 * size]))
    out += painted(bones[0], ribbon([at(0.3, 62), at(0.2, 32), at(0.3, 4)], [0.7 * size, 1.0 * size, 0.6 * size]))
    palm = [at(-6, 0), at(-7.6, -12), at(-4, -15.5), at(5, -15), at(7.4, -11), at(5.4, 0)]
    out += painted(bones[1], palm) + painted(bones[2], *[ribbon([at(a * 0.55, 0), at(a, -13.5)], [1.0 * size, 1.5 * size]) for a in (-5.8, -2, 1.8, 5.4)])
    for number, (start, long, open_at) in enumerate(((-6.2, 15, -0.34), (-2.2, 18, -0.10), (2.0, 17, 0.12), (5.8, 13.5, 0.34))):
        joint, angle = (start, -14.5), open_at * (1 - 0.6 * close)
        # a finger that closes comes to us, and it looks shorter and then goes down over the palm
        for bone, share in enumerate((0.46, 0.32, 0.24)):
            bend = close * (0.55, 1.5, 2.5)[bone]
            step = long * share
            end = (joint[0] + step * math.sin(angle) * max(0.2, math.cos(bend) * 0.4 + 0.6), joint[1] - step * math.cos(bend) * math.cos(angle))
            out += painted(bones[2 + (bone == 2)], ribbon([at(*joint), at((joint[0] + end[0]) / 2, (joint[1] + end[1]) / 2), at(*end)], [1.9 * size, 1.25 * size, 1.7 * size])) + painted(bones[3], ellipse(*at(*joint), 1.5 * size, 1.5 * size, 8))
            joint = end
    thumb = [(7, -4), (13 - 5 * close, -10), (13.5 - 9 * close, -17 + 3 * close)]
    return out + painted(bones[2], ribbon([at(*each) for each in thumb], [2.0 * size, 1.7 * size, 1.1 * size])) + painted(bones[3], ellipse(*at(*thumb[1]), 1.6 * size, 1.6 * size, 8))


def grave_hands(t, frame, grave=GRAVE, bones=BONES):
    """The ground opens in a green light. Hands of bone come out, take hold, and go back down with what they have."""
    wide = smooth(part(t, 0.0, 0.16)) * (1 - smooth(part(t, 0.86, 0.98)))
    out, pool = [], []
    if wide > 0.03:
        edge = [(MIDDLE + 92 * wide * (1 + 0.07 * math.sin(5 * a + 6 * t)) * math.cos(a), GROUND + 24 * wide * (1 + 0.07 * math.sin(4 * a - 5 * t)) * math.sin(a)) for a in (2 * math.pi * step / 40 for step in range(40))]
        small = [(MIDDLE + (x - MIDDLE) * 0.86, GROUND + 1.5 + (y - GROUND) * 0.80) for x, y in edge]
        pool = drawn((grave[2], [edge]), (grave[1], [small]), (grave[0], [[(MIDDLE + (x - MIDDLE) * 0.72, GROUND + 3 + (y - GROUND) * 0.62) for x, y in edge]]),
                     (grave[3], [ring(MIDDLE, GROUND + 3, 60 * wide * share, 14 * wide * share, 0.7, 5 * t + 2 * share, 5 * t + 2 * share + 2.4) for share in (0.4, 0.7, 1.0)]))
    out += layer("pool", pool)
    glow = [ellipse(MIDDLE, GROUND - 16 * wide, 104 * wide * far, 62 * wide * far, 40) for far in (1.0, 0.8, 0.6)]
    out += layer("light of the pool", painted(grave[2], *glow) if wide > 0.1 else [], 20, True)
    for number, (x, y, size, lean, start, face) in enumerate(((-58, -8, 1.10, 0.34, 0.13, 1), (52, -10, 1.06, -0.32, 0.17, -1), (-4, -13, 1.28, 0.03, 0.10, 1), (-32, 7, 1.34, 0.20, 0.21, 1), (30, 9, 1.40, -0.20, 0.25, -1))):
        up = sprung(part(t, start, start + 0.22)) * 1.0 - 1.12 * smooth(part(t, 0.72, 0.90)) ** 1.3
        close = smooth(part(t, 0.50 + 0.02 * number, 0.64 + 0.02 * number)) * 0.95 + 0.10 * math.sin(20 * t + 2 * number) * part(t, start + 0.1, start + 0.2) * (1 - part(t, 0.46, 0.5))
        lines = []
        if up > 0.03 and t < 0.91:
            reach = 62 * size * up
            px, py = MIDDLE + x + 24 * math.sin(lean) * up, GROUND + y + 20 * size - reach
            lines = ["select-box 0 0 240 %d" % int(GROUND + y + 7)] + bone_hand(px, py, size, lean * (1 - 0.5 * close) + 0.05 * math.sin(13 * t + number), max(0.0, close), face, bones) + ["outline " + EDGE, "deselect-all"]
        out += layer("hand %d" % (number + 1), lines)
    wisps = []
    for number in range(14):
        life = (t * 1.7 + number * 0.137) % 1.0
        x = MIDDLE + 78 * math.sin(number * 2.4)
        long = [step / 9 for step in range(10)]
        wisps.append(ribbon([(x + 6 * math.sin(4 * life + number + far * 3.2), GROUND - 4 - 92 * life - 24 * far) for far in long], [2.3 * wide * math.sin(math.pi * life) * math.sin(math.pi * (0.12 + 0.88 * far)) + 0.2 for far in long]))
    return out + layer("wisps", painted(grave[3], *wisps) if wide > 0.1 else [], 150 * wide)


CHAIN = ("10071e", "3a1a66", "6c35c4", "a873ff", "efe2ff")


def links(path, size, glow, tones=CHAIN, kind="chain"):
    """A chain along a path. Each second link has its narrow side to us. A chain of the kind "vine" is a stem with thorns and leaves."""
    out, far, at = [], [0.0], 0
    if kind == "vine" and len(path) > 2:
        out = painted(tones[0], ribbon(path, [size * 0.62] * len(path))) + painted(tones[2 + glow], ribbon(path, [size * 0.38] * len(path))) + painted(tones[3 + glow], ribbon([(x - 0.8, y - 0.8) for x, y in path], [size * 0.12] * len(path)))
    for a, b in zip(path, path[1:]):
        far.append(far[-1] + math.hypot(b[0] - a[0], b[1] - a[1]))
    count = int(far[-1] / (size * 1.55))
    for number in range(count):
        goal = (number + 0.5) * size * 1.55
        while at + 2 < len(far) and far[at + 1] < goal:
            at += 1
        share = (goal - far[at]) / max(0.01, far[at + 1] - far[at])
        (ax, ay), (bx, by) = path[at], path[at + 1]
        x, y, turn = ax + (bx - ax) * share, ay + (by - ay) * share, math.atan2(by - ay, bx - ax)
        if kind == "vine":
            side = 1 if number % 2 else -1
            out += painted(tones[3], put([(-1.5, 0), (0.4, side * 1.5 * size * 0.62), (1.8, 0)], x, y, 1, turn))
            if number % 4 == 1:
                leaf = [(0, 0), (4, -3.4), (10, -3), (13, 0), (10, 2.4), (4, 2.6)]
                out += painted(tones[0], put([(a * 1.15, b * 1.3) for a, b in leaf], x, y, 0.8, turn + side * 1.2)) + painted(tones[3], put(leaf, x, y, 0.8, turn + side * 1.2)) + painted(tones[4], line(put([(1, 0), (11, 0)], x, y, 0.8, turn + side * 1.2)))
            continue
        if number % 2:
            shape = put(ellipse(0, 0, size * 1.18, size * 0.30, 14), x, y, 1, turn)
            out += painted(tones[0], put(ellipse(0, 0, size * 1.34, size * 0.52, 14), x, y, 1, turn)) + painted(tones[3 + glow], shape)
        else:
            oval = put(ellipse(0, 0, size * 0.98, size * 0.62, 18), x, y, 1, turn)
            closed = oval + oval[:1]
            out += painted(tones[0], ribbon(closed, [size * 0.42] * 19)) + painted(tones[2 + glow], ribbon(closed, [size * 0.22] * 19)) + painted(tones[4], line(oval[10:15]))
    return out


def void_chains(t, frame, chain=CHAIN, kind="chain", body_tone="1c0d34"):
    """Chains come out of four holes, go round a person, and pull tight. Then they break."""
    holes = ((34, GROUND - 6, -1), (206, GROUND - 6, 1), (70, GROUND + 14, -1), (170, GROUND + 14, 1))
    middle, breaks = (MIDDLE, 112), 0.80
    open_now = smooth(part(t, 0.0, 0.12)) * (1 - smooth(part(t, 0.86, 0.98)))
    out = layer("holes", drawn((chain[3], [ellipse(x, y, 19 * open_now, 6.4 * open_now, 24) for x, y, _ in holes]), (chain[2], [ellipse(x, y, 16.5 * open_now, 5.2 * open_now, 24) for x, y, _ in holes]), ("04020a", [ellipse(x, y + 0.6, 13.5 * open_now, 3.9 * open_now, 22) for x, y, _ in holes])) if open_now > 0.05 else [])
    tight = smooth(part(t, 0.50, 0.60))
    pulse = 1 if t > 0.58 and math.sin(34 * t) > 0 else 0
    far_chains, near_chains, broken = [], [], []
    for number, (x, y, side) in enumerate(holes):
        out_at = part(t, 0.10 + 0.035 * number, 0.34 + 0.035 * number)
        if out_at <= 0:
            continue
        high, size = (-34, -34, 10, 10)[number] + (number % 2) * 17, 5.2 if number < 2 else 6.0
        sag = 34 * (1 - tight)
        first = (middle[0] + side * 31, middle[1] + high + 20)
        # from the hole up to his side, and then once round him
        path = curve([(x, y)] + [(x + (first[0] - x) * far + side * sag * 0.22 * math.sin(math.pi * far), y + (first[1] - y) * far + sag * 0.34 * math.sin(math.pi * far)) for far in (0.3, 0.65)] + [first], 9)
        loops = 2 * math.pi * 1.25 * smooth(part(t, 0.28 + 0.035 * number, 0.52 + 0.02 * number))
        wide = 31 + 9 * (1 - tight) + (1.2 * math.sin(50 * t) if t > 0.6 else 0)
        round_him = [(middle[0] + side * wide * math.cos(a), middle[1] + high + 20 - 9 * math.sin(a) - 9 * a / (2 * math.pi), math.sin(a)) for a in (loops * step / 30 for step in range(31))]
        if t < breaks:
            keep = max(3, int(len(path) * smooth(out_at)))
            near_chains += links(path[:keep], size, pulse, chain, kind)
            if smooth(out_at) < 1:
                tip, last = path[keep - 1], path[keep - 2]
                near_chains += painted(chain[4], put([(12, 0), (-2, -5.5), (1, 0), (-2, 5.5)], *tip, 1, math.atan2(tip[1] - last[1], tip[0] - last[0])))
            if loops > 0.1:
                for near in (False, True):
                    piece = []
                    for px, py, depth in round_him + [(0, 0, None)]:
                        if depth is not None and (depth <= 0.02) == near:
                            piece.append((px, py))
                            continue
                        if len(piece) > 2:
                            (near_chains if near else far_chains).extend(links(piece, size, pulse, chain, kind))
                        piece = []
        else:
            age = (t - breaks) * 2.4
            for step, (px, py) in enumerate((path + [each[:2] for each in round_him])[::4]):
                chance = random.Random(40 * number + step)
                qx, qy = px + chance.uniform(-110, 110) * age, py + chance.uniform(-120, 20) * age + 240 * age * age
                if qy < GROUND + 20:
                    oval = put(ellipse(0, 0, size, size * 0.62, 14), qx, qy, 1 - 0.5 * part(age, 0, 0.48), 9 * age + step)
                    broken += painted(chain[0], ribbon(oval + oval[:1], [2.2] * 15)) + painted(chain[2 + step % 2], ribbon(oval + oval[:1], [1.2] * 15))
    held = smooth(part(t, 0.20, 0.45)) * (1 - part(t, breaks, breaks + 0.05))
    out += layer("far chains", far_chains, 235)
    half = curve([(4, -33), (6, -28), (18, -24), (23, -14), (24, 8), (21, 24), (16, 22), (15, 34), (14, 78), (4, 78), (2, 40), (0, 38)], 4)
    body = half + [(-a, b) for a, b in reversed(half)]
    out += layer("one who is held", drawn((chain[1], [put(body, *middle), ellipse(middle[0], middle[1] - 42, 10.5, 12.5, 20)]), (body_tone, [put(body, middle[0] + 1.5, middle[1] + 2, 0.94), ellipse(middle[0] + 1.5, middle[1] - 41, 9, 11, 20)])) if held > 0.02 else [], 215 * held)
    out += layer("near chains", near_chains)
    out += layer("light of the chains", painted(chain[3], ellipse(*middle, 56, 72, 30), ellipse(*middle, 42, 58, 30)) if t > 0.56 and t < breaks else [], 26 + 20 * pulse, True)
    out += layer("broken links", broken, 255 * (1 - part(t, 0.92, 1.0)))
    flash = 1 - part(t, breaks, breaks + 0.10)
    return out + layer("flash", drawn((chain[3], [ring(*middle, 84 * (1 - flash) + 20, 92 * (1 - flash) + 24, 3 * flash + 0.3)]), (chain[4], [spark(*middle, 64 * flash)])) if t >= breaks and flash > 0.03 else [], 235)


STORM = ("181c2c", "2c3450", "4c5878", "7c8aa8", "b4c0d4")
BOLT = ("3a52c8", "a8c8ff", "ffffff")


def storm_cloud(t, frame, storm=STORM, bolt_tones=BOLT, flare=("4a5cac", "8ea8ec", "c8dcff", "ffffff"), wet=("6c8cc8", "a4bce8"), falls="drop", strikes_with="bolt"):
    """A cloud comes together, rain falls out of it, and three bolts strike the ground."""
    full = smooth(part(t, 0.0, 0.24)) * (1 - smooth(part(t, 0.84, 1.0)))
    strikes = ((0.34, 84, 5), (0.52, 158, 8), (0.68, 116, 13))
    light = max([max(0.0, 1 - abs(t - at - 0.02) / 0.06) for at, _, _ in strikes])
    clouds = []
    for number in range(21):
        chance = random.Random(number + 3)
        row = number % 3
        home = (-88 + 176 * ((number * 0.618) % 1.0), (-10, 4, 15)[row] + chance.uniform(-5, 5))
        from_far = (1 - smooth(part(t, 0.0, 0.10 + 0.14 * chance.random()))) * (1 if home[0] > 0 else -1) * 70
        clouds.append((MIDDLE + home[0] * (1 - 0.16 * row) + from_far + 3 * math.sin(5 * t + number), 52 + home[1] + 2 * math.sin(7 * t + 2 * number), (21 - 3 * row + chance.uniform(-3, 4)) * (0.25 + 0.75 * full) if full > 0.02 else 0))
    clouds.sort(key=lambda each: each[1])
    tones = storm[1:5] if light < 0.4 else flare
    out = layer("dark of the cloud", puffs([(x, y + 7, size * 1.04) for x, y, size in clouds], (storm[0], storm[1])), 255 * min(1.0, full * 2.2))
    rain = []
    if 0.18 < t < 0.95:
        for number in range(46):
            chance = random.Random(number * 7)
            way = (chance.random() + 2.9 * t) % 1.0
            x = 40 + 160 * chance.random() - 16 * way
            y = 72 + (GROUND - 72) * way
            if way * 1.0 < part(t, 0.18, 0.34) * 1.2:
                if falls == "drop":
                    rain.append(line([(x + 2.6, y - 11), (x, y)]))
                elif falls == "snow":
                    rain.append(spark(x + 7 * math.sin(9 * way + number), y, 1.3 + 1.5 * (number % 3) / 2))
                elif falls == "fire":
                    rain += [ribbon([(x, y), (x + 2.4, y - 8), (x + 4.6, y - 16)], [2.6, 1.7, 0.2])]
                else:
                    rain.append(put(((-3.2, 0.8), (-0.6, -1.0), (3.4, -0.6), (0.6, 1.2)), x + 9 * math.sin(7 * way + number), y, 1.5, math.sin(6 * way + number)))
    splashes = [ring(40 + 160 * random.Random(frame * 50 + number).random(), GROUND + 6 * math.sin(number * 3), 4.5, 1.5, 0.5, steps=12) for number in range(9)] if 0.30 < t < 0.95 else []
    out += layer("rain", drawn((wet[0], rain), (wet[1], splashes)) if rain else [], 190 * (1 - part(t, 0.84, 0.95)))
    bolts, fire = [], []
    for at, x, seed in strikes:
        age = t - at
        if not 0 <= age < 0.10:
            continue
        if strikes_with != "bolt":
            # a thing falls out of the cloud, and it breaks on the ground
            way, thick = min(1.0, age / 0.045), 1.0 - 0.6 * age / 0.10
            if way < 1:
                y = 70 + (GROUND - 70) * way ** 1.4
                if strikes_with == "icicle":
                    bolts += drawn((bolt_tones[0], [put(((-8, -38), (8, -38), (5, -12), (0, 8), (-5, -12)), x, y)]), (bolt_tones[1], [put(((-6.5, -37), (6.5, -37), (4, -12), (0, 5), (-4, -12)), x, y)]), (bolt_tones[2], [put(((-5, -36), (-1, -36), (-0.5, 0), (-3, -12)), x, y)]))
                else:
                    for tone, size in zip(bolt_tones, (1.0, 0.72, 0.42)):
                        bolts += painted(tone, ribbon([(x, y), (x + 3, y - 18), (x + 8, y - 44)], [12 * size, 8 * size, 0.4]), ellipse(x, y, 12 * size, 12 * size, 18))
            else:
                broke = (age - 0.045) / 0.055
                fire += [spark(x, GROUND - 4, 26 * (1 - broke)), ring(x, GROUND + 1, 8 + 34 * broke, 2 + 9 * broke, 2.4 * (1 - broke) + 0.3)] + [put(((-1, 0.4), (0, -1.2), (1, 0.5)), x + 40 * broke * math.cos(a), GROUND - 4 - 34 * broke * math.sin(a) + 20 * broke * broke, 4 * (1 - 0.7 * broke), 7 * broke + a) for a in (0.3 + 0.32 * step for step in range(9))]
            continue
        chance = random.Random(seed + frame)
        path = [(x + (MIDDLE - x) * 0.25, 70)]
        for step in range(1, 9):
            path.append((path[0][0] + (x - path[0][0]) * step / 9 + chance.uniform(-11, 11), 70 + (GROUND - 70) * step / 9))
        path.append((x, GROUND))
        thick = 1.0 - 0.6 * age / 0.10
        forks = []
        for start in (2, 4, 5, 7):
            px, py = path[start]
            side = chance.choice((-1, 1))
            forks.append([(px, py), (px + side * 11, py + 9), (px + side * 16, py + 20), (px + side * 29, py + 27)])
        bolts += drawn((bolt_tones[0], [ribbon(path, [4.6 * thick] * 10)] + [ribbon(each, [2.4 * thick, 1.8 * thick, 1.2 * thick, 0.3]) for each in forks]), (bolt_tones[1], [ribbon(path, [2.8 * thick] * 10)] + [ribbon(each, [1.3 * thick, 1.0, 0.7, 0.3]) for each in forks]), (bolt_tones[2], [ribbon(path, [1.3 * thick] * 10)]))
        fire += [spark(x, GROUND, 24 * thick), ring(x, GROUND + 1, 10 + 260 * age, 3 + 74 * age, 1.6 * thick)] + [spark(x + 320 * age * math.cos(a), GROUND - 2 - 220 * age * math.sin(a) + 1500 * age * age, 2.2) for a in (0.3 + 0.36 * step for step in range(8))]
    scorch = [ellipse(x, GROUND + 2, 13, 3.4, 18) for at, x, _ in strikes if t > at]
    out += layer("burnt ground", painted("0e0c14", *scorch) if scorch else [], 150 * (1 - part(t, 0.9, 1.0)))
    out += layer("lightning", bolts) + layer("strike", drawn((bolt_tones[1], fire), (bolt_tones[2], fire[:1])) if fire else [], 245)
    return out + layer("cloud", puffs(clouds, tones), 255 * min(1.0, full * 2.2))


CLOCK = ("3a2408", "8a5a16", "d8a032", "ffdc7c", "fff8dc")
STILL = ("12303c", "2c7484", "62c4cc", "c0f4f0")


def wheel(x, y, size, teeth, turn):
    """A wheel with teeth."""
    shape = []
    for step in range(teeth):
        a = 2 * math.pi * step / teeth + turn
        quarter = 2 * math.pi / teeth / 4
        shape += [(x + far * math.cos(a + k * quarter), y + far * math.sin(a + k * quarter)) for far, k in ((size * 0.84, 0), (size, 0.5), (size, 1.5), (size * 0.84, 2))]
    return shape


def time_stop(t, frame, clock_tones=CLOCK, still_tones=STILL, faces=("15121e", "0c2028")):
    """A clock of light comes, and its hands go fast and then stop. All that falls stays in the air, and then time goes on."""
    there = smooth(part(t, 0.0, 0.14)) * (1 - smooth(part(t, 0.88, 1.0)))
    middle, size = (MIDDLE, 112), 82 * (0.4 + 0.6 * sprung(part(t, 0.0, 0.18))) if t < 0.18 else 82
    stop, goes = 0.46, 0.80
    # the hours go round fast, and they come to a stop at twelve
    left = 1 - part(t, 0.06, stop)
    hour = -2 * math.pi * 1.0 * left ** 2.2 + 2 * math.pi * 0.6 * part(t, goes, 1.0) ** 2
    minute = -2 * math.pi * 5.0 * left ** 2.2 + 2 * math.pi * 3.0 * part(t, goes, 1.0) ** 2
    still = smooth(part(t, stop, stop + 0.05)) * (1 - smooth(part(t, goes, goes + 0.06)))
    warm = [still_tones[max(0, number - 1)] if still > 0.5 else clock_tones[number] for number in range(5)]
    wheels = []
    for x, y, far, teeth, way in ((-26, 20, 25, 14, 1), (22, 30, 17, 10, -1.5), (30, -14, 20, 12, 1.3)):
        shape = wheel(middle[0] + x, middle[1] + y, far * there, teeth, way * minute * 0.5)
        hub = ellipse(middle[0] + x, middle[1] + y, far * 0.56 * there, far * 0.56 * there, 18)
        wheels += painted(warm[1], shape) + painted(faces[0], hub) + painted(warm[1], ellipse(middle[0] + x, middle[1] + y, far * 0.2 * there, far * 0.2 * there, 12), *[ribbon([(middle[0] + x, middle[1] + y), (middle[0] + x + far * 0.7 * there * math.cos(a), middle[1] + y + far * 0.7 * there * math.sin(a))], (1.6, 1.6)) for a in (way * minute * 0.5 + step * math.pi / 2 for step in range(4))])
    out = layer("face", painted(faces[0] if still < 0.5 else faces[1], ellipse(*middle, size, size, 48)) if there > 0.03 else [], 150 * there)
    out += layer("wheels", wheels if there > 0.1 else [], 130 * there)
    rim = []
    if there > 0.03:
        rim = drawn((warm[1], [ring(*middle, size, size, 5.0)]), (warm[2], [ring(*middle, size, size, 3.2)]), (warm[3], [ring(*middle, size + 1.5, size + 1.5, 0.8), ring(*middle, size - 15, size - 15, 0.7)]))
        for step in range(60):
            a, long = 2 * math.pi * step / 60, 9 if step % 5 == 0 else 3.5
            mark = ribbon([(middle[0] + (size - 5) * math.sin(a), middle[1] - (size - 5) * math.cos(a)), (middle[0] + (size - 5 - long) * math.sin(a), middle[1] - (size - 5 - long) * math.cos(a))], (1.5, 1.5) if step % 5 == 0 else (0.5, 0.5))
            rim += painted(warm[4 if step % 15 == 0 else 3], mark)
    out += layer("rim", rim, 245 * there)
    turned = []
    if there > 0.1:
        for angle, long, wide in ((hour, 42, 4.2), (minute, 62, 3.0)):
            shape = [(-wide * 0.5, 9), (-wide, -long * 0.30), (-wide * 0.45, -long * 0.78), (0, -long), (wide * 0.45, -long * 0.78), (wide, -long * 0.30), (wide * 0.5, 9)]
            turned += painted(clock_tones[0] if still < 0.5 else still_tones[0], put([(1.3 * a, 1.03 * b) for a, b in shape], *middle, 1, angle)) + painted(warm[3], put(shape, *middle, 1, angle)) + painted(warm[4], line(put([(0, 4), (0, -long * 0.9)], *middle, 1, angle)))
        turned += painted(warm[2], ellipse(*middle, 5.5, 5.5, 16)) + painted(warm[4], ellipse(middle[0] - 1, middle[1] - 1, 2.4, 2.4, 10))
    # the trail of a hand that goes fast
    quick = abs(left ** 1.2) * 2.6 if t < stop else part(t, goes, 1.0) * 2.0
    fan = [[middle] + [(middle[0] + 58 * math.sin(minute - quick * 0.5 * step / 8), middle[1] - 58 * math.cos(minute - quick * 0.5 * step / 8)) for step in range(9)]] if quick > 0.15 and there > 0.3 else []
    out += layer("way of the hand", painted(clock_tones[2], *fan) if fan else [], 70) + layer("hands", turned, 255 * there)
    # what falls: with the time that this thing has, it stays in its place as the clock stands
    clock = min(t, stop) + max(0.0, t - goes) * 1.6
    falling = []
    for number in range(30):
        chance = random.Random(number + 50)
        way = (chance.random() + 1.9 * clock) % 1.0
        x, y = 16 + 208 * chance.random(), -6 + 214 * way
        shape = put([(-1.2, 0), (0, -1.0), (1.2, 0), (0, 1.0)], x, y, 2.0 + 2.2 * chance.random(), 7 * clock + number)
        falling.append(shape)
        if still > 0.5:
            falling.append(spark(x, y, 1.2 + 2.2 * abs(math.sin(9 * t + number))))
    out += layer("things in the air", painted(still_tones[3] if still > 0.5 else clock_tones[3], *falling) if there > 0.05 else [], 230 * min(1.0, there * 1.5))
    waves = []
    for start, tone in ((stop, still_tones[3]), (goes, clock_tones[3])):
        age = part(t, start, start + 0.16)
        if 0 < age < 1:
            waves += painted(tone, ring(*middle, 24 + 130 * smooth(age), 24 + 130 * smooth(age), 4 * (1 - age) + 0.4), ring(*middle, 14 + 100 * smooth(age), 14 + 100 * smooth(age), 2 * (1 - age) + 0.3))
    return out + layer("wave of time", waves, 225)

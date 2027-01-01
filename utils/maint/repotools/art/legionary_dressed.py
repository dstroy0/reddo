# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the legionary of Rome of about the year 100: legionary_dressed.py <out.macro>

The bones are those of duelist_figure.py. He has the scutum, the pilum, the gladius at his right hip and the pugio at his
left hip. His armor has bands of iron.
"""

import math
import sys

from duelist_figure import (ANKLE, EDGE, FOREARM, HEAD, HIP_HIGH, HIPS, SHIN, SHOULDER_HIGH, SHOULDERS, SKIN, SKIN_COLORS, SKIN_DARK,
                            SKIN_LIGHT, TALL, THIGH, UPPER_ARM, easy_elbow, front_foot, grip, head_front, head_side, joint, limb, neck, shaft_arm, side_foot)
from macro_layers import both_sides, curve, ellipse, layer, line, painted, ribbon, shaded, written

RED_DARK, RED, RED_LIGHT = "5e1418", "9c2424", "cf4a3c"
IRON_DARK, IRON, IRON_LIGHT = "444c5a", "8d97a6", "dde4ec"
BRASS_DARK, BRASS, BRASS_LIGHT = "7a5416", "c8962e", "f4d67c"
LEATHER_DARK, LEATHER, LEATHER_LIGHT = "3b2415", "70462a", "a06c44"
WOOD_DARK, WOOD, WOOD_LIGHT = "4c3220", "866040", "b48a5e"

# a scutum is six tenths of the height of the man, and a pilum is a little longer than he is
SHIELD_HIGH, SHIELD_WIDE = 0.59 * TALL, 0.35 * TALL
PILUM = 1.14 * TALL
GLADIUS = 0.30 * TALL
LEG = ([7.6, 8.2, 7.2, 5.8, 5.4], [5.4, 6.3, 5.8, 4.0, 3.2])
ARM = ([5.2, 5.4, 5.0, 4.0], [4.2, 4.6, 3.8, 2.8])


def leg(name, hip, ankle, way, toe, pitch=0.0, air=False):
    """A bare leg with a caliga, the boot of straps, which shows the toes. `toe` is the way of the foot, and 0 is a foot
    from the front. `pitch` is how far the heel is up."""
    if toe == 0:
        x, y = ankle
        sole = y + ANKLE
        shape, toes = front_foot(ankle)
        lines = painted(SKIN_LIGHT, *[ellipse(px, py, 1.1, 1.0, 8) for px, py in toes]) + painted(SKIN_DARK, *[line([((a[0] + b[0]) / 2, a[1] - 1), ((a[0] + b[0]) / 2, a[1] + 1)]) for a, b in zip(toes, toes[1:])])
        lines += painted(LEATHER, line([(x - 6, sole - 2), (x + 6, sole - 2)]), line([(x - 5, sole - 5), (x + 5, sole - 5)]), line([(x, y - 2), (x, sole - 2)]))
    else:
        ankle, shape, at = side_foot(ankle, toe, pitch, air)
        x, y = ankle
        # the toes come out past the last strap, each with its end
        lines = painted(SKIN_LIGHT, line([at(18, 4), at(22, 5)])) + painted(SKIN_DARK, line([at(16, 6), at(20, 6.2)]), line([at(18.6, 3.4), at(18.8, 6)]), line([at(21, 4.4), at(21, 6)]))
        lines += painted(LEATHER, *[line([at(step, 0.4 if step > 4 else -2), at(step + 2.5, 6.6)]) for step in (1, 6, 11)], line([at(-6, 3), at(4, 0)])) + painted(LEATHER_DARK, line([at(-7, 7.4), at(14, 7.4), at(21, 7.4)]))
    out = limb(name, [hip, joint(hip, ankle, THIGH, SHIN, way), ankle], LEG, SKIN_COLORS)
    out += layer(name + " foot", shaded(painted(SKIN, shape), lines), EDGE)
    knee = joint(hip, ankle, THIGH, SHIN, way)
    long = math.hypot(knee[0] - x, knee[1] - y)
    across, up = (knee[0] - x) / long, (knee[1] - y) / long
    return out + painted(LEATHER, *[line([(x + across * at - up * 2.6, y + up * at + across * 2.6), (x + across * at + up * 2.6, y + up * at - across * 2.6)]) for at in (3, 7, 11)])


def arm(name, shoulder, wrist, way, elbow=None):
    """A bare arm with the short sleeve of the tunic."""
    elbow = elbow or joint(shoulder, wrist, UPPER_ARM, FOREARM, way)
    out = limb(name, [shoulder, elbow, wrist], ARM, SKIN_COLORS)
    end = (shoulder[0] + (elbow[0] - shoulder[0]) * 0.62, shoulder[1] + (elbow[1] - shoulder[1]) * 0.62)
    return out + limb(name + " sleeve", [shoulder, end], ([7.4, 7.6, 7.8],), (RED_DARK, RED, RED_LIGHT))


def bands(x, top, wide, count, step, drop):
    """Bands of iron one below the other. `wide` gives half the width at a height."""
    lines = []
    for at in range(count):
        y = top + at * step
        half = wide(y)
        edge = [(x - half - 2, y), (x - half / 2, y + drop * 0.75), (x, y + drop), (x + half / 2, y + drop * 0.75), (x + half + 2, y)]
        lines += painted(IRON_DARK, line(edge)) + painted(IRON_LIGHT, line([(px, py + 1) for px, py in edge[:3]]))
    return lines


def shoulder_plates(x, y, side):
    """Four bands over a shoulder."""
    out = []
    for at, (across, down, wide, high) in enumerate(((9, 7, 7.5, 5), (5, 4, 8, 5), (0, 1.5, 8, 4.5), (-5, 0, 7.5, 4))):
        plate = ellipse(x + side * across, y + down, wide, high, 18)
        out += layer("shoulder plate", shaded(painted(IRON, plate), painted(IRON_DARK, ellipse(x + side * across + 2, y + down + 2.5, wide, high - 1, 16))
                                              + painted(IRON_LIGHT, line([(x + side * across - 4, y + down - 2), (x + side * across + 2, y + down - 3)]))
                                              + (painted(BRASS, [(x + side * across, y + down)]) if at > 1 else [])), EDGE)
    return out


def armor(x, ground, back=False):
    """The tunic, the bands, the belt and its straps, from the front or from the back."""
    top, hip = ground - SHOULDER_HIGH, ground - HIP_HIGH
    skirt = [(x + across, y) for across, y in both_sides([(0, hip - 14), (17, hip - 14), (20, hip), (23, hip + 27), (12, hip + 30), (0, hip + 28)], 0)]
    lines = painted(RED_DARK, [(x + 8, hip - 15), (x + 26, hip - 15), (x + 26, hip + 32), (x + 10, hip + 32)], *[ribbon([(x + step * 0.7, hip - 8), (x + step, hip + 30)], (0.5, 1.6)) for step in (-17, -8, 3)])
    lines += painted(RED_LIGHT, line([(x - 13, hip - 4), (x - 15, hip + 26)]), line([(x - 3, hip), (x - 3, hip + 26)]))
    out = layer("tunic", shaded(painted(RED, skirt), lines), EDGE)
    half = curve([(4.5, top - 8), (8, top - 4), (17, top - 2.5), (SHOULDERS + 2, top + 2), (21, top + 13), (19, top + 26), (17, top + 37), (17.5, hip - 13), (0, hip - 10)], 4)
    shape = [(x + across, y) for across, y in both_sides(half, 0)]
    lines = painted(IRON_LIGHT, [(x - 13, top), (x - 7, top), (x - 6, hip - 12), (x - 11, hip - 12)])
    lines += painted(IRON_DARK, [(x + 10, top - 5), (x + 30, top), (x + 24, hip), (x + 11, hip)])
    lines += painted("6b7482", [(x + 7, top + 2), (x + 11, top + 2), (x + 11, hip - 10), (x + 7, hip - 10)])
    lines += bands(x, top + 14, lambda y: 19, 6, 5.4, 2.4)
    lines += painted(IRON_DARK, line([(x, top - 4), (x, hip - 10)]))
    if back:
        lines += painted(BRASS, *[[(x - 2, top + y), (x + 2, top + y), (x + 2, top + y + 1), (x - 2, top + y + 1)] for y in (4, 11)])
    else:
        lines += painted(BRASS, *[[(x - 3, top + y), (x + 3, top + y), (x + 3, top + y + 1), (x - 3, top + y + 1)] for y in range(3, 42, 6)])
    out += layer("bands", shaded(painted(IRON, shape), lines), EDGE)
    belt = [(x - 18, hip - 16), (x, hip - 13), (x + 18, hip - 16), (x + 18, hip - 11), (x, hip - 8), (x - 18, hip - 11)]
    out += layer("belt", shaded(painted(LEATHER, belt), painted(BRASS, *[[(x + step - 2, hip - 15), (x + step + 2, hip - 15), (x + step + 2, hip - 9), (x + step - 2, hip - 9)] for step in (-14, -7, 0, 7, 14)])), EDGE)
    if not back:
        straps = [[(x + step - 1.4, hip - 9), (x + step + 1.4, hip - 9), (x + step + 1.4, hip + 18), (x + step, hip + 21), (x + step - 1.4, hip + 18)] for step in (-7.5, -2.5, 2.5, 7.5)]
        out += layer("straps of the belt", painted(LEATHER, *straps) + painted(BRASS_LIGHT, *[[(x + step, hip + down)] for step in (-7.5, -2.5, 2.5, 7.5) for down in (-4, 1, 6, 11, 16)]), EDGE)
    return out


def sheath(x, y, angle, long, name):
    """A short blade in its sheath, with a ball at the end of its grip."""
    def at(along, aside=0.0):
        return x + along * math.cos(angle) - aside * math.sin(angle), y + along * math.sin(angle) + aside * math.cos(angle)

    case = [at(0, -3), at(0, 3), at(long - 6, 2.6), at(long, 0), at(long - 6, -2.6)]
    lines = painted(BRASS, [at(0, -3.5), at(0, 3.5), at(4, 3.5), at(4, -3.5)], [at(long - 8, -3.5), at(long - 8, 3.5), at(long + 1, 0)]) + painted(LEATHER_LIGHT, line([at(5, -1.5), at(long - 9, -1.5)]))
    out = layer(name, shaded(painted(LEATHER, case), lines), EDGE)
    grip = painted(WOOD_LIGHT, ribbon([at(-2), at(-9)], (1.5, 1.5)), ellipse(*at(-11), 2.5, 2.5, 12)) + painted(WOOD, ribbon([at(-1.5, -3.6), at(-1.5, 3.6)], (1.3, 1.3)))
    return out + layer(name + " grip", grip, EDGE)


def pilum(at_x, at_y, angle, held):
    """The pilum through a hand at (at_x, at_y). `held` is the part of its length behind the hand."""
    def at(along, aside=0.0):
        along -= held * PILUM
        return at_x + along * math.cos(angle) - aside * math.sin(angle), at_y + along * math.sin(angle) + aside * math.cos(angle)

    wood, block = 0.58 * PILUM, 0.63 * PILUM
    out = layer("pilum shaft", shaded(painted(WOOD, ribbon([at(4), at(wood)], (1.7, 1.7))), painted(WOOD_LIGHT, line([at(5, -0.8), at(wood, -0.8)])) + painted(WOOD_DARK, line([at(5, 1), at(wood, 1)]))), EDGE)
    iron = [ribbon([at(block), at(PILUM - 7)], (1.0, 0.8)), [at(PILUM - 9, -2.2), at(PILUM), at(PILUM - 9, 2.2)], [at(5, -1.6), at(0), at(5, 1.6)]]
    out += layer("pilum iron", painted(IRON, *iron) + painted(IRON_LIGHT, line([at(block, -0.4), at(PILUM - 1)])), EDGE)
    return out + layer("pilum block", shaded(painted(WOOD, [at(wood - 2, -1.8), at(block - 3, -3.6), at(block + 2, -2), at(block + 2, 2), at(block - 3, 3.6), at(wood - 2, 1.8)]), painted(BRASS, [at(block - 1, -4), at(block + 2, -3), at(block + 2, 3), at(block - 1, 4)])), EDGE)


def to_head(place, angle, head):
    """The direction of a shaft at `place` that goes to the head. The thumb of a hand on the shaft is on this side."""
    return angle if (head[0] - place[0]) * math.cos(angle) + (head[1] - place[1]) * math.sin(angle) >= 0 else angle + math.pi


def scutum_face(x, y):
    """The shield from its front: a part of a barrel, with a boss, wings and bolts."""
    wide, high = SHIELD_WIDE / 2, SHIELD_HIGH / 2
    bow = [(-1 + step / 6, 4 * math.cos((-1 + step / 6) * math.pi / 2)) for step in range(13)]
    shape = [(x + wide * across, y - high - lift) for across, lift in bow] + [(x + wide * across, y + high - lift) for across, lift in bow[::-1]]

    def strip(left, right):
        return [(x + wide * left, y - high - 6), (x + wide * right, y - high - 6), (x + wide * right, y + high + 2), (x + wide * left, y + high + 2)]

    lines = painted(RED_LIGHT, strip(-0.55, -0.25)) + painted("7e1a1e", strip(0.45, 0.78)) + painted(RED_DARK, strip(0.78, 1.1), strip(-1.1, -0.86))
    wings, bolts = [], []
    for side in (-1, 1):
        for up in (-1, 1):
            for feather, (out_to, rise) in enumerate(((0.78, 10), (0.70, 18), (0.56, 26), (0.38, 33))):
                wings.append(ribbon(curve([(x + side * wide * 0.20, y + up * (8 + 2 * feather)), (x + side * wide * out_to * 0.7, y + up * (9 + 0.7 * rise)), (x + side * wide * out_to, y + up * (rise + 9))], 4), (2.0, 0.6)))
    for up in (-1, 1):
        bolts.append([(x - 2.5, y + up * 13), (x + 3, y + up * 28), (x - 0.5, y + up * 28), (x + 3.5, y + up * 42), (x - 5, y + up * 42), (x, y + up * 54), (x + 7, y + up * 41), (x + 4.5, y + up * 40),
                      (x + 1.5, y + up * 26), (x + 5, y + up * 26), (x + 2.5, y + up * 13)])
    lines += painted(BRASS_LIGHT, *wings, *bolts)
    edge = ribbon([(px, py + 1) for px, py in shape[:13]], (1.6, 1.6))
    lines += painted(BRASS, edge, ribbon([(px, py - 1) for px, py in shape[13:]], (1.6, 1.6)), strip(-1.0, -0.94), strip(0.95, 1.0))
    out = layer("face of the scutum", shaded(painted(RED, shape), lines), EDGE)
    plate = [(x - 11, y - 10), (x + 11, y - 10), (x + 11, y + 10), (x - 11, y + 10)]
    lines = painted(IRON, ellipse(x, y, 7.6, 7.6, 24)) + painted(IRON_DARK, ellipse(x + 2, y + 2.4, 5.6, 5.2, 18)) + painted(IRON, ellipse(x + 0.6, y + 0.8, 5.2, 5, 18)) + painted(IRON_LIGHT, ellipse(x - 2.4, y - 2.6, 2.2, 1.8, 12))
    return out + layer("boss of the face", shaded(painted(BRASS, plate), painted(BRASS_DARK, line([(x - 11, y + 9), (x + 11, y + 9)]), *[[(x + a, y + b)] for a in (-9, 9) for b in (-8, 7)]) + lines), EDGE)


def scutum_side(x, y, turn=0.0):
    """The shield from his left. The curve of the barrel goes to the front, which is at the left."""
    high, deep = SHIELD_HIGH / 2, 21

    def place(across, down):
        return x + across * math.cos(turn) - down * math.sin(turn), y + across * math.sin(turn) + down * math.cos(turn)

    shape = [place(-deep * 0.62, -high), place(deep * 0.38, -high), place(deep * 0.38, high), place(-deep * 0.62, high)]
    lines = painted(RED_LIGHT, [place(-deep * 0.62, -high), place(-deep * 0.3, -high), place(-deep * 0.3, high), place(-deep * 0.62, high)])
    lines += painted(RED_DARK, [place(deep * 0.06, -high), place(deep * 0.4, -high), place(deep * 0.4, high), place(deep * 0.06, high)])
    for up in (-1, 1):
        lines += painted(BRASS_LIGHT, *[ribbon([place(-deep * 0.45, up * (8 + 6 * at)), place(-deep * 0.05, up * (14 + 8 * at)), place(deep * 0.18 - at, up * (17 + 9 * at))], (1.6, 0.6)) for at in range(3)])
    lines += painted(BRASS, [place(-deep * 0.62, -high), place(deep * 0.38, -high), place(deep * 0.38, -high + 3), place(-deep * 0.62, -high + 3)],
                     [place(-deep * 0.62, high - 3), place(deep * 0.38, high - 3), place(deep * 0.38, high), place(-deep * 0.62, high)], [place(deep * 0.26, -high), place(deep * 0.38, -high), place(deep * 0.38, high), place(deep * 0.26, high)])
    boss = [place(-deep * 0.6, -7), place(-deep * 0.85, -5), place(-deep * 1.0, 0), place(-deep * 0.85, 5), place(-deep * 0.6, 7)]
    return layer("boss", shaded(painted(IRON, boss), painted(IRON_LIGHT, line([place(-deep * 0.8, -4), place(-deep * 0.92, 0)]))), EDGE) + layer("scutum", shaded(painted(RED, shape), lines), EDGE)


def scutum_inside(x, y):
    """The shield from behind: planks, a brace, and the grip across the hole of the boss."""
    wide, high = SHIELD_WIDE / 2, SHIELD_HIGH / 2
    shape = [(x - wide, y - high), (x, y - high + 3), (x + wide, y - high), (x + wide, y + high), (x, y + high + 3), (x - wide, y + high)]
    lines = painted(WOOD_DARK, [(x - wide, y - high), (x - wide * 0.5, y - high), (x - wide * 0.5, y + high + 3), (x - wide, y + high)], *[line([(x + step, y - high), (x + step, y + high + 3)]) for step in (-6, 6, 18, 28)])
    lines += painted(WOOD_LIGHT, line([(x + 12, y - high), (x + 12, y + high + 3)])) + painted(LEATHER_DARK, *[ribbon([(x - wide, y + row), (x + wide, y + row)], (1.8, 1.8)) for row in (-38, 0, 38)])
    lines += painted(BRASS, line([(x - wide, y - high + 1), (x, y - high + 4), (x + wide, y - high + 1)]), line([(x - wide + 1, y - high), (x - wide + 1, y + high)]), line([(x + wide - 1, y - high), (x + wide - 1, y + high)]))
    return layer("scutum", shaded(painted(WOOD, shape), lines), EDGE)


def crest_front(x, y):
    hair = [(x - 4, y), (x - 5, y - 9), (x - 3, y - 13), (x, y - 14), (x + 3, y - 13), (x + 5, y - 9), (x + 4, y)]
    return layer("crest", shaded(painted(RED, hair), painted(RED_DARK, line([(x + 2, y), (x + 3, y - 12)])) + painted(RED_LIGHT, line([(x - 2, y - 1), (x - 2, y - 12)]))), EDGE)


def helmet_front(x, chin, back=False):
    """The helmet with its brow of brass and its cheeks, or with its guard of the neck from the back."""
    out = crest_front(x, chin - 34)
    dome = curve([(x - 13.5, chin - 19), (x - 13.5, chin - 27), (x - 9, chin - 34), (x, chin - 37), (x + 9, chin - 34), (x + 13.5, chin - 27), (x + 13.5, chin - 19)], 4)
    lines = painted(IRON_DARK, [(x + 5, chin - 38), (x + 15, chin - 32), (x + 15, chin - 18), (x + 8, chin - 18)]) + painted(IRON_LIGHT, line([(x - 8, chin - 31), (x - 10, chin - 24)]), line([(x - 6, chin - 33), (x - 2, chin - 35)]))
    if back:
        guard = [(x - 13, chin - 12), (x + 13, chin - 12), (x + 18, chin - 1), (x + 9, chin + 2), (x - 9, chin + 2), (x - 18, chin - 1)]
        shell = dome[:-1] + [(x + 13.5, chin - 10), (x - 13.5, chin - 10)]
        out += layer("helmet", shaded(painted(IRON, shell), lines + painted(IRON_DARK, [(x + 6, chin - 38), (x + 15, chin - 32), (x + 15, chin - 9), (x + 8, chin - 9)], line([(x - 13, chin - 14), (x + 13, chin - 14)]))), EDGE)
        return out + layer("guard of the neck", shaded(painted(IRON, guard), painted(IRON_DARK, line([(x - 15, chin - 5), (x + 15, chin - 5)]), [(x + 6, chin - 12), (x + 18, chin - 1), (x + 8, chin + 2)]) + painted(BRASS, line([(x - 17, chin - 1), (x - 9, chin + 1), (x + 9, chin + 1), (x + 17, chin - 1)]))), EDGE)
    out += layer("helmet", shaded(painted(IRON, dome), lines), EDGE)
    for side in (-1, 1):
        cheek = [(x + side * 13.5, chin - 20), (x + side * 9.5, chin - 20), (x + side * 9, chin - 14), (x + side * 10, chin - 11), (x + side * 6, chin - 4), (x + side * 5, chin - 1), (x + side * 9, chin - 1), (x + side * 13, chin - 8)]
        tone = IRON if side < 0 else "6b7482"
        out += layer("cheek", shaded(painted(tone, cheek), painted(BRASS, line([(x + side * 11, chin - 17), (x + side * 11, chin - 17)]), line([(x + side * 13, chin - 9), (x + side * 9, chin - 2)]))), EDGE)
    brow = [(x - 14.5, chin - 23), (x, chin - 25), (x + 14.5, chin - 23), (x + 15, chin - 20), (x, chin - 21.5), (x - 15, chin - 20)]
    return out + layer("brow", shaded(painted(BRASS, brow), painted(BRASS_LIGHT, line([(x - 12, chin - 23), (x, chin - 24)])) + painted(BRASS_DARK, line([(x + 2, chin - 22), (x + 14, chin - 21)]))), EDGE)


def helmet_side(x, chin):
    crest = curve([(x - 9, chin - 35), (x - 12, chin - 44), (x - 2, chin - 51), (x + 12, chin - 47), (x + 22, chin - 34), (x + 22, chin - 22), (x + 17, chin - 24), (x + 11, chin - 34), (x + 1, chin - 38)], 4)
    hairs = [line([(x + 1 + 12 * math.cos(at), chin - 26 + 12 * math.sin(at)), (x + 1 + 25 * math.cos(at), chin - 26 + 25 * math.sin(at))]) for at in (-2.2 + 0.28 * step for step in range(9))]
    out = layer("crest", shaded(painted(RED, crest), painted(RED_DARK, *hairs) + painted(RED_LIGHT, line([(x - 9, chin - 44), (x - 1, chin - 49), (x + 8, chin - 47)]))), EDGE)
    guard = [(x + 11, chin - 12), (x + 15, chin - 13), (x + 24, chin - 3), (x + 21, chin), (x + 11, chin - 6)]
    out += layer("guard of the neck", shaded(painted(IRON, guard), painted(BRASS, line([(x + 23, chin - 3), (x + 21, chin - 1)])) + painted(IRON_LIGHT, line([(x + 14, chin - 11), (x + 21, chin - 4)]))), EDGE)
    dome = curve([(x - 11, chin - 21), (x - 10, chin - 30), (x - 3, chin - 37), (x + 7, chin - 37), (x + 14, chin - 30), (x + 15.5, chin - 20), (x + 14, chin - 11)], 4) + [(x + 7, chin - 10), (x + 6, chin - 19)]
    out += layer("helmet", shaded(painted(IRON, dome), painted(IRON_DARK, [(x + 7, chin - 38), (x + 17, chin - 32), (x + 17, chin - 9), (x + 9, chin - 9), (x + 11, chin - 24)], line([(x + 7, chin - 15), (x + 14, chin - 16)])) + painted(IRON_LIGHT, line([(x - 6, chin - 31), (x, chin - 35), (x + 5, chin - 35)]))), EDGE)
    cheek = [(x + 1, chin - 20), (x + 8, chin - 20), (x + 8, chin - 9), (x + 4, chin - 3), (x - 3, chin - 1), (x - 5, chin - 4), (x - 2, chin - 9), (x - 1, chin - 13)]
    out += layer("cheek", shaded(painted(IRON, cheek), painted(BRASS, line([(x - 4, chin - 3), (x + 3, chin - 4), (x + 7, chin - 9)]), [(x + 4, chin - 16)]) + painted(IRON_LIGHT, line([(x + 2, chin - 18), (x + 1, chin - 12)]))), EDGE)
    brow = [(x - 13.5, chin - 23), (x - 2, chin - 24), (x + 7, chin - 23), (x + 7, chin - 20), (x - 2, chin - 21), (x - 13.5, chin - 20)]
    return out + layer("brow", shaded(painted(BRASS, brow), painted(BRASS_LIGHT, line([(x - 12, chin - 23), (x + 4, chin - 23)]))), EDGE)


def scarf(x, chin):
    shape = [(x - 9, chin + 3), (x, chin + 7), (x + 9, chin + 3), (x + 11, chin + 9), (x, chin + 14), (x - 11, chin + 9)]
    return layer("scarf", shaded(painted(RED, shape), painted(RED_DARK, line([(x - 8, chin + 8), (x, chin + 11), (x + 8, chin + 8)]), [(x + 3, chin + 6), (x + 11, chin + 3), (x + 11, chin + 10), (x + 4, chin + 13)])), EDGE)


def standing(x, ground, back=False):
    """The soldier at rest. The pilum is in his right hand, and the foot of the scutum is on the ground at his left."""
    top, hip, chin = ground - SHOULDER_HIGH, ground - HIP_HIGH, ground - TALL + HEAD
    right = 1 if back else -1
    out = scutum_inside(x - 36, ground - SHIELD_HIGH / 2) if back else []
    for side in (-1, 1):
        out += leg("leg", (x + side * HIPS, hip), (x + side * (HIPS + 3), ground - ANKLE), -side, 0)
    out += neck(x, chin) + armor(x, ground, back)
    out += sheath(x + right * 20, hip - 10, math.pi / 2 - right * 0.06, GLADIUS * 0.82, "gladius")
    if not back:
        out += sheath(x + 20, hip - 10, math.pi / 2 - 0.1, GLADIUS * 0.45, "pugio")
    # the elbow is away from his side, and the forearm goes up to the pilum
    hold, wrist = (x + right * 58, ground - 142), (x + right * 53, ground - 136)
    out += pilum(hold[0], hold[1], -math.pi / 2, 142 / PILUM)
    out += arm("right arm", (x + right * (SHOULDERS - 1), top + 6), wrist, right) + grip("right hand", wrist, hold, -math.pi / 2, not back)
    # the left hand is on the grip behind the scutum
    left_wrist = (x - right * 33, top + 5 + UPPER_ARM + FOREARM - 11)
    if back:
        bar = ribbon([(x - 49, left_wrist[1] + 7), (x - 20, left_wrist[1] + 7)], (1.8, 1.8))
        out += layer("grip of the scutum", shaded(painted(WOOD_LIGHT, bar), painted(WOOD, line([(x - 48, left_wrist[1] + 8), (x - 21, left_wrist[1] + 8)]))), EDGE)
    out += arm("left arm", (x - right * (SHOULDERS - 1), top + 6), left_wrist, right) + grip("left hand", left_wrist, (x - right * 34, left_wrist[1] + 7), 0.0, False)
    out += shoulder_plates(x - 17, top + 1, -1) + shoulder_plates(x + 17, top + 1, 1) + scarf(x, chin) + head_front(x, chin, back) + helmet_front(x, chin, back)
    if back:
        return out
    return out + scutum_face(x + 40, ground - SHIELD_HIGH / 2)


def body_side(x, top, hip):
    """The tunic and the bands from his left side."""
    skirt = [(x - 10, hip - 14), (x + 9, hip - 14), (x + 15, hip + 4), (x + 16, hip + 27), (x + 3, hip + 30), (x - 13, hip + 27), (x - 12, hip)]
    out = layer("tunic", shaded(painted(RED, skirt), painted(RED_DARK, [(x + 4, hip - 14), (x + 17, hip), (x + 18, hip + 31), (x + 6, hip + 31)], ribbon([(x - 4, hip - 6), (x - 6, hip + 28)], (0.5, 1.6))) + painted(RED_LIGHT, line([(x - 9, hip - 4), (x - 10, hip + 25)]))), EDGE)
    shape = curve([(x - 2, top - 8), (x - 8, top), (x - 13.5, top + 13), (x - 13.5, top + 26), (x - 12, top + 37), (x - 11, hip - 12), (x + 10, hip - 13), (x + 9.5, top + 30), (x + 12, top + 14), (x + 10.5, top + 2), (x + 5, top - 7)], 4)
    lines = painted(IRON_DARK, [(x + 4, top - 8), (x + 16, top), (x + 14, hip), (x + 4, hip)]) + painted(IRON_LIGHT, [(x - 11, top + 4), (x - 7, top + 4), (x - 6, hip - 12), (x - 10, hip - 12)]) + bands(x - 1, top + 14, lambda y: 13, 6, 5.4, 1.2)
    out += layer("bands", shaded(painted(IRON, shape), lines), EDGE)
    return out + layer("belt", shaded(painted(LEATHER, [(x - 12, hip - 16), (x + 10.5, hip - 17), (x + 10.5, hip - 12), (x - 12, hip - 11)]), painted(BRASS, *[[(x + step - 2, hip - 16), (x + step + 2, hip - 16), (x + step + 2, hip - 11), (x + step - 2, hip - 11)] for step in (-8, -1, 6)])), EDGE)


def profile(x, ground):
    """His left side at rest, with the scutum before him."""
    top, hip, chin = ground - SHOULDER_HIGH, ground - HIP_HIGH, ground - TALL + HEAD
    hold, far = (x - 36, ground - 142), (x - 30, ground - 137)
    out = pilum(hold[0], hold[1], -math.pi / 2, 142 / PILUM)
    out += arm("right arm", (x + 1, top + 6), far, -1) + grip("right hand", far, hold, -math.pi / 2, True)
    for across in (4, 0):
        out += leg("leg", (x + across, hip), (x + across + 1, ground - ANKLE), 1, -1)
    out += neck(x + 0.5, chin) + body_side(x, top, hip) + sheath(x + 2, hip - 9, math.pi / 2 - 0.15, GLADIUS * 0.45, "pugio")
    wrist = (x - 46, top + 36)
    out += arm("left arm", (x + 0.5, top + 6), wrist, -1) + grip("left hand", wrist, (wrist[0] - 7, wrist[1]), -math.pi / 2, False) + shoulder_plates(x + 1, top + 1, 1)
    return out + scutum_side(x - 60, ground - SHIELD_HIGH / 2 - 3) + scarf(x, chin) + head_side(x + 0.5, chin) + helmet_side(x + 0.5, chin)


def ready(x, ground):
    """The throw in its first moment: the scutum is forward, and the pilum is back over the shoulder."""
    hip, top = ground - HIP_HIGH + 7, ground - SHOULDER_HIGH + 8
    chin = top - ((TALL - HEAD) - SHOULDER_HIGH)
    hold, angle = (x + 29, top - 19), math.pi + 0.05
    thumb, shoulder = to_head(hold, angle, (x, chin - 17)), (x + 3, top + 6)
    far, elbow, palm, _ = shaft_arm(shoulder, hold, thumb, easy_elbow(shoulder, hold), UPPER_ARM, FOREARM, True)
    out = leg("rear leg", (x + 4, hip), (x + 31, ground - ANKLE), 1, -1)
    out += pilum(hold[0], hold[1], angle, 0.40) + arm("right arm", shoulder, far, 1, elbow) + grip("right hand", far, hold, thumb, palm)
    out += leg("lead leg", (x - 2, hip), (x - 25, ground - ANKLE), 1, -1)
    out += neck(x + 0.5, chin) + body_side(x, top, hip) + sheath(x + 2, hip - 9, math.pi / 2 - 0.15, GLADIUS * 0.45, "pugio")
    wrist = (x - 46, top + 36)
    out += arm("left arm", (x + 0.5, top + 6), wrist, -1) + grip("left hand", wrist, (wrist[0] - 7, wrist[1]), -math.pi / 2, False) + shoulder_plates(x + 1, top + 1, 1)
    return out + scutum_side(x - 61, top + 59, 0.06) + scarf(x, chin) + head_side(x - 0.5, chin) + helmet_side(x - 0.5, chin)


def dressed():
    wide, high, ground = 760, 300, 276
    out = ["; legionary_dressed: drawn by rpx", "new-sprite %d %d" % (wide, high), "contour"] + painted("cdc7c0", [(0, 0), (wide, 0), (wide, high), (0, high)])
    for x, half in ((88, 46), (234, 50), (372, 46), (620, 56)):
        out += painted("97908b", ellipse(x, ground + 1, half, 5, 28))
    return out + standing(74, ground) + profile(246, ground) + standing(376, ground, True) + ready(624, ground)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    written(sys.argv[1], dressed())

# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the paladin: paladin_dressed.py <out.macro>

The paladin has plate of steel with edges of gold, a white tabard with a sun, a blue cape, and a helmet with wings. The
weapon is a great hammer, and light comes out of its head.
"""

import math
import sys

from duelist_figure import (ANKLE, EDGE, FOREARM, HEAD, HIP_HIGH, HIPS, SHIN, SHOULDER_HIGH, SHOULDERS, TALL, THIGH, UPPER_ARM, easy_elbow, front_foot, grip, hand, joint,
                            limb, shaft_arm, side_foot)
from macro_layers import both_sides, curve, ellipse, layer, line, painted, ribbon, shaded, written

STEEL_DEEP, STEEL_DARK, STEEL, STEEL_LIGHT, STEEL_SHINE = "39414f", "5d6879", "94a0b2", "c6d0dc", "f4f8fc"
GOLD_DARK, GOLD, GOLD_LIGHT = "8a5f1a", "d8a232", "fbe08a"
WHITE_DARK, WHITE, WHITE_LIGHT = "a9a5b4", "e4e0e2", "fbf9f4"
BLUE_DARK, BLUE, BLUE_LIGHT = "1b2c5c", "2f4f9c", "5c84d2"
WOOD_DARK, WOOD, WOOD_LIGHT = "3c2616", "6e4828", "a2744a"
LIGHT, LIGHT_WARM = "fffbe0", "ffd45a"
PLATES = (STEEL_DARK, STEEL, STEEL_LIGHT)
STEEL_HAND = (STEEL_DEEP, STEEL_DARK, STEEL, STEEL_LIGHT)
HAMMER = 0.80 * TALL
LEG = ([9.6, 10.2, 9.2, 7.6, 7.0], [7.0, 7.8, 7.2, 5.6, 4.8])
ARM = ([6.8, 7.0, 6.4, 5.4], [5.6, 6.2, 5.6, 4.4])


def leg(name, hip, ankle, way, toe, pitch=0.0, air=False):
    """A leg in plate. `toe` is 0 for a foot that points to us."""
    flat = ankle
    if toe:
        ankle, foot, at = side_foot(flat, toe, pitch, air)
        bends = [[at(step, 7), at(step, 0 if step < 10 else 1.5)] for step in (4, 9, 14, 18)]
    else:
        foot, toes = front_foot(flat, 1.06)
        x, y = flat
        bends = [[(x - 6, y + row), (x, y + row + 2), (x + 6, y + row)] for row in (1, 4)]
    knee = joint(hip, ankle, THIGH, SHIN, way)
    lines = painted(STEEL_DEEP, *[line(each) for each in bends]) + painted(STEEL_LIGHT, line([foot[0], foot[1]]))
    out = layer(name + ": foot", shaded(painted(STEEL, foot), lines), EDGE)
    out += limb(name + ": shin", [knee, ankle], LEG[1:], PLATES)
    x, y = ankle[0] + (knee[0] - ankle[0]) * 0.10, ankle[1] + (knee[1] - ankle[1]) * 0.10
    out += painted(GOLD, ribbon([(x - 5, y), (x + 5, y)], (1.1, 1.1)))
    out += limb(name + ": thigh", [hip, knee], LEG[:1], PLATES)
    for step in (0.62, 0.78):
        x, y = hip[0] + (knee[0] - hip[0]) * step, hip[1] + (knee[1] - hip[1]) * step
        out += painted(STEEL_DEEP, line([(x - 8, y - 1), (x, y + 2), (x + 8, y - 1)]))
    cap = curve([(knee[0], knee[1] - 10), (knee[0] + 8, knee[1] - 4), (knee[0] + 7, knee[1] + 5), (knee[0], knee[1] + 10), (knee[0] - 7, knee[1] + 5), (knee[0] - 8, knee[1] - 4), (knee[0], knee[1] - 10)], 4)
    lines = painted(STEEL_DARK, [(knee[0] + 2, knee[1] - 11), (knee[0] + 10, knee[1] - 5), (knee[0] + 9, knee[1] + 7), (knee[0] + 2, knee[1] + 11)]) + painted(STEEL_SHINE, line([(knee[0] - 5, knee[1] - 3), (knee[0] - 1, knee[1] - 7)]))
    lines += painted(GOLD, line([(knee[0] - 7, knee[1] + 3), (knee[0], knee[1] + 6), (knee[0] + 7, knee[1] + 3)]))
    return out + layer(name + ": knee", shaded(painted(STEEL, cap), lines), EDGE)


def arm(name, shoulder, wrist, way, elbow=None):
    """An arm in plate, with a cap on the elbow and a cuff with an edge of gold."""
    elbow = elbow or joint(shoulder, wrist, UPPER_ARM, FOREARM, way)
    out = limb(name, [shoulder, elbow], ARM[:1], PLATES) + limb(name + ": forearm", [elbow, wrist], ARM[1:], PLATES)
    cap = ellipse(elbow[0], elbow[1], 6.6, 6.6, 18)
    out += layer(name + ": elbow", shaded(painted(STEEL, cap), painted(STEEL_DARK, ellipse(elbow[0] + 2, elbow[1] + 2, 5, 5, 16)) + painted(GOLD, ellipse(elbow[0], elbow[1], 1.8, 1.8, 10)) + painted(STEEL_SHINE, line([(elbow[0] - 4, elbow[1] - 2), (elbow[0] - 1, elbow[1] - 5)]))), EDGE)
    across, down = wrist[0] - elbow[0], wrist[1] - elbow[1]
    long = math.hypot(across, down)
    across, down = across / long, down / long

    def at(along, aside):
        return elbow[0] + across * along - down * aside, elbow[1] + down * along + across * aside

    cuff = [at(long * 0.38, -8.6), at(long * 0.38, 8.6), at(long - 1, 5.2), at(long - 1, -5.2)]
    lines = painted(STEEL_DARK, [at(long * 0.38, 2), at(long * 0.38, 10), at(long, 7), at(long, 2)]) + painted(STEEL_SHINE, line([at(long * 0.48, -5.6), at(long - 4, -3.4)]))
    return out + layer(name + ": cuff", shaded(painted(STEEL, cuff), lines + painted(GOLD, ribbon([at(long * 0.40, -9), at(long * 0.40, 9)], (1.2, 1.2)))), EDGE)


def pauldron(x, y, side):
    """Three plates of a shoulder, each with an edge of gold. `side` is away from the neck."""
    out = []
    for across, down, wide, high in ((8, 13, 10, 7), (6, 8, 12, 8), (3, 1, 15, 10)):
        middle = x + side * across
        plate = curve([(middle - side * wide, y + down + 3), (middle - side * wide * 0.7, y + down - high * 0.6), (middle, y + down - high), (middle + side * wide * 0.8, y + down - high * 0.4),
                       (middle + side * wide, y + down + 5), (middle, y + down + 6), (middle - side * wide, y + down + 3)], 4)
        lines = painted(STEEL_DARK, [(middle + 3, y + down - high - 1), (middle + wide + 3, y + down - high), (middle + wide + 3, y + down + 7), (middle + 4, y + down + 7)])
        lines += painted(STEEL_SHINE, line(curve([(middle - wide * 0.6, y + down - high * 0.3), (middle - wide * 0.2, y + down - high * 0.8), (middle + wide * 0.2, y + down - high * 0.8)], 3)))
        lines += painted(GOLD, ribbon([(middle - side * wide, y + down + 2.4), (middle, y + down + 5), (middle + side * wide, y + down + 4)], (1.1, 1.1)))
        out += layer("pauldron", shaded(painted(STEEL, plate), lines), EDGE)
    return out


def sun(x, y, size):
    """The sign on the tabard: a round sun with eight rays."""
    rays = []
    for step in range(8):
        angle = step * math.pi / 4
        long = size * (2.1 if step % 2 == 0 else 1.65)
        rays.append([(x + size * 0.9 * math.cos(angle - 0.34), y + size * 0.9 * math.sin(angle - 0.34)), (x + long * math.cos(angle), y + long * math.sin(angle)), (x + size * 0.9 * math.cos(angle + 0.34), y + size * 0.9 * math.sin(angle + 0.34))])
    return painted(GOLD, *rays) + painted(GOLD_DARK, ellipse(x, y, size, size, 20)) + painted(GOLD_LIGHT, ellipse(x - 0.4, y - 0.4, size * 0.72, size * 0.72, 18))


def body(x, ground, back=False):
    """The plate of the chest, and the tabard over it with a belt."""
    top, hip = ground - SHOULDER_HIGH, ground - HIP_HIGH
    out = []
    for side in (-1, 1):
        plate = [(x + side * 4, hip - 10), (x + side * 19, hip - 10), (x + side * 23, hip + 12), (x + side * 16, hip + 22), (x + side * 5, hip + 18)]
        out += layer("plate of the hip", shaded(painted(STEEL, plate), painted(STEEL_DARK, [(x + side * 13 + 2, hip - 12), (x + side * 13 + 14, hip - 12), (x + side * 13 + 14, hip + 24), (x + side * 13 + 2, hip + 24)])
                                                + painted(STEEL_DEEP, line([(x + side * 4, hip + 2), (x + side * 21, hip + 3)])) + painted(GOLD, line([plate[2], plate[3], plate[4]]))), EDGE)
    half = curve([(6, top - 7), (15, top - 5), (22, top + 5), (22.5, top + 17), (19, top + 32), (16.5, top + 42), (18, hip - 6), (0, hip - 2)], 4)
    shape = [(x + across, y) for across, y in both_sides(half, 0)]
    lines = painted(STEEL_DARK, [(x + 8, top - 8), (x + 26, top), (x + 24, top + 40), (x + 20, hip), (x + 8, hip)]) + painted(STEEL_SHINE, line(curve([(x - 19, top + 6), (x - 19, top + 18), (x - 16, top + 30)], 4)))
    out += layer("cuirass", shaded(painted(STEEL, shape), lines), EDGE)
    cloth = [(x - 12, top - 4), (x + 12, top - 4), (x + 13.5, top + 20), (x + 11.5, top + 40), (x + 12, hip), (x + 15, hip + 46), (x + 7, hip + 52), (x - 7, hip + 52), (x - 15, hip + 46), (x - 12, hip), (x - 11.5, top + 40), (x - 13.5, top + 20)]
    lines = painted(WHITE_DARK, [(x + 6, top - 5), (x + 16, top - 5), (x + 18, hip + 54), (x + 8, hip + 54), (x + 7, hip - 4)], ribbon([(x - 4, hip + 2), (x - 6, hip + 52)], (0.4, 1.6)), ribbon([(x + 3, hip + 2), (x + 3, hip + 52)], (0.4, 1.3)))
    lines += painted(WHITE_LIGHT, line([(x - 9, top + 4), (x - 10, top + 30)]), line([(x - 9, hip + 4), (x - 11, hip + 42)]))
    lines += painted(GOLD, ribbon([(x - 15, hip + 44.5), (x - 7, hip + 50), (x + 7, hip + 50), (x + 15, hip + 44.5)], (1.5, 1.5, 1.5, 1.5)))
    out += layer("tabard", shaded(painted(WHITE, cloth), lines), EDGE)
    if not back:
        out += sun(x, top + 19, 5.6)
    belt = [(x - 18, hip - 15), (x + 18, hip - 15), (x + 18.5, hip - 8), (x - 18.5, hip - 8)]
    out += layer("belt", shaded(painted(WOOD, belt), painted(WOOD_LIGHT, line([(x - 17, hip - 14), (x + 17, hip - 14)]))), EDGE)
    if not back:
        out += layer("buckle", painted(GOLD, [(x - 5, hip - 16.5), (x + 5, hip - 16.5), (x + 5, hip - 6.5), (x - 5, hip - 6.5)]) + painted(GOLD_LIGHT, ellipse(x, hip - 11.5, 2.4, 2.4, 10)), EDGE)
    collar = [(x - 11, top - 4), (x - 8.5, top - 12), (x + 8.5, top - 12), (x + 11, top - 4), (x, top + 2)]
    return out + layer("collar", shaded(painted(STEEL, collar), painted(STEEL_DARK, [(x + 2, top - 13), (x + 12, top - 12), (x + 12, top), (x + 2, top + 3)]) + painted(GOLD, line([(x - 11, top - 4), (x, top + 1), (x + 11, top - 4)]))), EDGE)


def body_side(x, top, hip):
    """The plate and the tabard from the left side."""
    plate = [(x - 9, hip - 10), (x + 10, hip - 10), (x + 14, hip + 12), (x + 4, hip + 22), (x - 11, hip + 14)]
    front = [(x - 10, hip - 12), (x - 3, hip - 12), (x - 4, hip + 48), (x - 17, hip + 46), (x - 13, hip + 4)]
    behind = [(x + 5, hip - 12), (x + 10, hip - 12), (x + 16, hip + 6), (x + 19, hip + 46), (x + 9, hip + 48)]
    out = []
    for name, cloth in (("tabard behind", behind), ("tabard before", front)):
        lines = painted(WHITE_DARK, [(cloth[1][0] - 3, hip - 13), (cloth[1][0] + 8, hip - 13), (cloth[2][0] + 8, hip + 52), (cloth[2][0] - 5, hip + 52)]) + painted(GOLD, ribbon([(cloth[2][0] + 3, hip + 45), (cloth[3][0] - 3, hip + 45)], (1.5, 1.5)))
        out += layer(name, shaded(painted(WHITE, cloth), lines), EDGE)
    out += layer("plate of the hip", shaded(painted(STEEL, plate), painted(STEEL_DARK, [(x + 3, hip - 11), (x + 15, hip - 11), (x + 16, hip + 23), (x + 5, hip + 23)]) + painted(STEEL_DEEP, line([(x - 10, hip + 3), (x + 12, hip + 2)])) + painted(GOLD, line([plate[2], plate[3], plate[4]]))), EDGE)
    shape = curve([(x - 2, top - 8), (x - 10, top), (x - 16.5, top + 13), (x - 15.5, top + 26), (x - 12, top + 40), (x - 11, hip - 6), (x + 11, hip - 6), (x + 11, top + 34), (x + 14, top + 15), (x + 12, top + 2), (x + 6, top - 7)], 4)
    lines = painted(WHITE, [(x - 20, top + 2), (x - 8, top - 2), (x - 8, hip), (x - 20, hip)]) + painted(STEEL_DARK, [(x + 4, top - 8), (x + 18, top), (x + 16, hip), (x + 4, hip)]) + painted(STEEL_SHINE, line([(x - 5, top + 8), (x - 5, top + 34)])) + painted(GOLD, line([(x - 8, top - 2), (x - 8, hip)]))
    out += layer("cuirass", shaded(painted(STEEL, shape), lines), EDGE)
    belt = [(x - 12.5, hip - 15), (x + 12, hip - 15), (x + 12, hip - 8), (x - 12.5, hip - 8)]
    out += layer("belt", shaded(painted(WOOD, belt), painted(WOOD_LIGHT, line([(x - 11, hip - 14), (x + 11, hip - 14)]))), EDGE)
    collar = [(x - 10, top - 1), (x - 9, top - 11), (x + 7, top - 11), (x + 9, top - 2), (x, top + 3)]
    return out + layer("collar", shaded(painted(STEEL, collar), painted(STEEL_DARK, [(x + 2, top - 12), (x + 10, top - 12), (x + 11, top), (x + 2, top + 4)]) + painted(GOLD, line([(x - 10, top - 1), (x, top + 2), (x + 9, top - 2)]))), EDGE)


def cape(points, folds):
    return layer("cape", shaded(painted(BLUE, points), painted(BLUE_DARK, *[ribbon(each, (0.8, 3.0)) for each in folds]) + painted(BLUE_LIGHT, *[line([(px - 3, py) for px, py in each]) for each in folds])), EDGE)


def wing(x, y, side, size=1.0):
    """A wing of gold on the side of the helmet. `side` is the way that its feathers go."""
    def at(across, up):
        return x + side * across * size, y - up * size

    out = []
    for feather in ([at(0, -4), at(12, 1), at(19, 9), at(8, 6), at(0, 2)], [at(0, 0), at(11, 8), at(17, 18), at(6, 12), at(0, 6)], [at(0, 3), at(8, 14), at(11, 27), at(2, 17), at(-2, 7)]):
        out += layer("wing", shaded(painted(GOLD, feather), painted(GOLD_DARK, line([feather[0], feather[3], feather[2]])) + painted(GOLD_LIGHT, line([feather[1], feather[2]]))), EDGE)
    return out


def helmet(x, chin, back=False):
    """A closed helmet with a cross of gold on its face, whose arms are the opening for the eyes."""
    out = []
    for side in (-1, 1):
        out += wing(x + side * 13, chin - 20, side)
    shell = [(x + across, y) for across, y in both_sides(curve([(0, chin - 38), (8, chin - 36), (14, chin - 28), (15, chin - 16), (13.5, chin - 3), (8, chin + 3), (0, chin + 5)], 4), 0)]
    lines = painted(STEEL_DARK, [(x + 4, chin - 39), (x + 17, chin - 30), (x + 17, chin + 2), (x + 4, chin + 6)]) + painted(STEEL_SHINE, line(curve([(x - 11, chin - 24), (x - 9, chin - 31), (x - 4, chin - 35)], 4)))
    if back:
        lines += painted(GOLD, ribbon([(x, chin - 38), (x, chin + 4)], (1.4, 1.4)), ribbon([(x - 15, chin - 3), (x, chin + 1), (x + 15, chin - 3)], (1.3, 1.3, 1.3)))
        return out + layer("helmet", shaded(painted(STEEL, shell), lines), EDGE)
    lines += painted(GOLD, ribbon([(x, chin - 38), (x, chin + 5)], (2.0, 2.0)), ribbon([(x - 15, chin - 18), (x + 15, chin - 18)], (3.6, 3.6)))
    lines += painted("14161e", [(x - 11, chin - 19.5), (x - 2, chin - 19), (x - 2, chin - 16.5), (x - 11, chin - 16)], [(x + 11, chin - 19.5), (x + 2, chin - 19), (x + 2, chin - 16.5), (x + 11, chin - 16)])
    lines += painted(LIGHT_WARM, line([(x - 8, chin - 18), (x - 5, chin - 18)]), line([(x + 5, chin - 18), (x + 8, chin - 18)]))
    lines += painted(STEEL_DEEP, *[[(x + side * step, chin - 9 + row)] for side in (-1, 1) for step in (5, 8) for row in (0, 3, 6)]) + painted(GOLD_LIGHT, line([(x - 1, chin - 35), (x - 1, chin - 24)]))
    return out + layer("helmet", shaded(painted(STEEL, shell), lines), EDGE)


def helmet_side(x, chin):
    """The helmet from the left side. It looks to the left."""
    shell = curve([(x - 2, chin - 38), (x + 9, chin - 36), (x + 15, chin - 26), (x + 15, chin - 10), (x + 12, chin + 3), (x + 2, chin + 5), (x - 11, chin + 4), (x - 14, chin - 4), (x - 15, chin - 18), (x - 13, chin - 30), (x - 2, chin - 38)], 4)
    lines = painted(STEEL_DARK, [(x + 5, chin - 40), (x + 18, chin - 30), (x + 18, chin + 5), (x + 5, chin + 6)]) + painted(STEEL_SHINE, line(curve([(x - 9, chin - 25), (x - 8, chin - 31), (x - 2, chin - 35)], 4)))
    lines += painted(GOLD, ribbon([(x - 15, chin - 18), (x + 3, chin - 18)], (3.6, 3.0)), ribbon([(x - 14, chin - 30), (x - 15, chin - 18), (x - 12, chin + 4)], (1.6, 1.8, 1.6)))
    lines += painted("14161e", [(x - 13, chin - 19.5), (x - 3, chin - 19), (x - 3, chin - 16.5), (x - 13, chin - 16)]) + painted(LIGHT_WARM, line([(x - 11, chin - 18), (x - 8, chin - 18)]))
    lines += painted(STEEL_DEEP, *[[(x + step, chin - 9 + row)] for step in (-9, -6, -3) for row in (0, 3, 6)])
    return layer("helmet", shaded(painted(STEEL, shell), lines), EDGE) + wing(x + 4, chin - 19, 1, 1.05)


def hammer(foot, angle, away=1.0, light=1.0):
    """The great hammer. `foot` is the end of its haft, `angle` is the direction to its head, and `light` the size of its light."""
    def at(along, aside=0.0):
        return foot[0] + away * along * math.cos(angle) - aside * math.sin(angle), foot[1] + away * along * math.sin(angle) + aside * math.cos(angle)

    middle = HAMMER - 13
    glow = ["new-layer light of the hammer", "tool-opacity 44", "ink-alpha-compositing"]
    for size in (34, 27, 21):
        glow += painted(LIGHT_WARM, ellipse(*at(middle), size * light, size * light, 30))
    out = glow + ["tool-opacity 255", "ink-simple", "layer-blend-mode addition"]
    haft = ribbon([at(0), at(HAMMER - 4)], (2.1, 2.3))
    wraps = [line([at(along, -2.4), at(along + 3, 2.4)]) for along in range(12, 60, 5)]
    out += layer("haft", shaded(painted(WOOD, haft), painted(WOOD_LIGHT, line([at(3, -1), at(HAMMER - 24, -1)])) + painted(WOOD_DARK, *wraps)), EDGE)
    out += layer("foot of the haft", painted(GOLD, [at(-4, 0), at(-1, -3.4), at(5, -3), at(5, 3), at(-1, 3.4)]), EDGE)
    block = [at(middle - 11, -19), at(middle - 13, -25), at(middle + 13, -25), at(middle + 11, -19), at(middle + 11, 19), at(middle + 13, 25), at(middle - 13, 25), at(middle - 11, 19)]
    lines = painted(STEEL_DARK, [at(middle - 14, -26), at(middle - 3, -26), at(middle - 3, 26), at(middle - 14, 26)]) + painted(STEEL_SHINE, line([at(middle + 9, -17), at(middle + 9, 17)]))
    lines += painted(GOLD, ribbon([at(middle - 12, -18), at(middle + 12, -18)], (1.7, 1.7)), ribbon([at(middle - 12, 18), at(middle + 12, 18)], (1.7, 1.7)))
    lines += painted(STEEL_LIGHT, line([at(middle - 12, -23), at(middle + 12, -23)]), line([at(middle - 12, 23), at(middle + 12, 23)]))
    out += layer("head of the hammer", shaded(painted(STEEL, block), lines), EDGE)
    # the sun of light in the middle of the head
    x, y = at(middle)
    rays = [line([(x + 4 * math.cos(a), y + 4 * math.sin(a)), (x + 9 * math.cos(a), y + 9 * math.sin(a))]) for a in (angle + step * math.pi / 4 for step in range(8))]
    out += painted(LIGHT_WARM, *rays, ellipse(x, y, 5.4, 5.4, 18)) + painted(LIGHT, ellipse(x, y, 3.6, 3.6, 14))
    point = [at(HAMMER - 3, -4), at(HAMMER + 9), at(HAMMER - 3, 4)]
    return out + layer("point of the hammer", shaded(painted(GOLD, point), painted(GOLD_LIGHT, line([at(HAMMER - 2, -1), at(HAMMER + 6)]))), EDGE)


def standing(x, ground, back=False):
    """The paladin at rest, with the foot of the hammer on the ground."""
    top, hip, chin = ground - SHOULDER_HIGH, ground - HIP_HIGH, ground - TALL + HEAD
    right = 1 if back else -1
    folds = [[(x + step * 0.6, top + 10), (x + step, ground - 20)] for step in (-26, -9, 10, 27)]
    cloth = curve([(x - 20, top), (x + 20, top), (x + 31, top + 50), (x + 38, ground - 16), (x + 20, ground - 12), (x, ground - 16), (x - 20, ground - 12), (x - 38, ground - 16), (x - 31, top + 50), (x - 20, top)], 4)
    out = [] if back else cape(cloth, folds)
    for side in (-1, 1):
        out += leg("leg", (x + side * HIPS, hip), (x + side * (HIPS + 5), ground - ANKLE), -side, 0)
    out += body(x, ground, back)
    hold, wrist = (x + right * 68, ground - 131), (x + right * 61, ground - 128)
    free = (x - right * (SHOULDERS + 10), top + 5 + UPPER_ARM + FOREARM - 3)
    if back:
        # the arms are beside the cape, and the cape is nearer to us
        out += hand("left hand", free, thumb=0, colors=STEEL_HAND) + arm("left arm", (x - right * (SHOULDERS + 1), top + 6), free, right) + cape(cloth, folds)
    else:
        out += hand("left hand", free, thumb=1, colors=STEEL_HAND) + arm("left arm", (x - right * (SHOULDERS + 1), top + 6), free, right)
    out += hammer((hold[0], ground - 3), -math.pi / 2)
    out += arm("right arm", (x + right * (SHOULDERS + 1), top + 6), wrist, right) + grip("right hand", wrist, hold, -math.pi / 2, not back, STEEL_HAND, 1.06)
    return out + pauldron(x - 20, top + 1, -1) + pauldron(x + 20, top + 1, 1) + helmet(x, chin, back)


def profile(x, ground):
    """The left side at rest."""
    top, hip, chin = ground - SHOULDER_HIGH, ground - HIP_HIGH, ground - TALL + HEAD
    hold, far = (x - 50, ground - 131), (x - 43, ground - 128)
    out = hammer((hold[0], ground - 3), -math.pi / 2) + arm("right arm", (x + 1, top + 6), far, -1) + grip("right hand", far, hold, -math.pi / 2, True, STEEL_HAND, 1.06)
    cloth = curve([(x, top - 4), (x + 12, top), (x + 24, top + 44), (x + 36, ground - 16), (x + 22, ground - 12), (x + 6, ground - 17), (x + 4, top + 60), (x, top - 4)], 4)
    out += cape(cloth, [[(x + 10, top + 14), (x + 17, ground - 18)], [(x + 15, top + 30), (x + 28, ground - 18)]])
    for across in (4, 0):
        out += leg("leg", (x + across, hip), (x + across + 1, ground - ANKLE), 1, -1)
    out += body_side(x, top, hip)
    free = (x - 8, top + 5 + UPPER_ARM + FOREARM - 7)
    return out + hand("left hand", free, 1.72, colors=STEEL_HAND) + arm("left arm", (x + 0.5, top + 6), free, -1) + pauldron(x + 1, top + 1, 1) + helmet_side(x, chin)


def ready(x, ground):
    """The hammer is back over the shoulder, with both hands on its haft."""
    hip, top = ground - HIP_HIGH + 9, ground - SHOULDER_HIGH + 10
    chin = top - ((TALL - HEAD) - SHOULDER_HIGH)
    foot, angle = (x - 41, top + 26), -0.64
    low = (foot[0] + 14 * math.cos(angle), foot[1] + 14 * math.sin(angle))
    high = (foot[0] + 84 * math.cos(angle), foot[1] + 84 * math.sin(angle))
    far_shoulder, near_shoulder = (x + 2, top + 6), (x + 0.5, top + 7)
    far, far_elbow, far_palm, _ = shaft_arm(far_shoulder, high, angle, easy_elbow(far_shoulder, high), UPPER_ARM, FOREARM, True)
    near, near_elbow, near_palm, _ = shaft_arm(near_shoulder, low, angle, easy_elbow(near_shoulder, low), UPPER_ARM, FOREARM, False)
    cloth = curve([(x, top - 4), (x + 12, top), (x + 34, top + 40), (x + 62, ground - 40), (x + 50, ground - 30), (x + 34, ground - 34), (x + 14, top + 62), (x, top - 4)], 4)
    out = cape(cloth, [[(x + 12, top + 14), (x + 40, ground - 40)], [(x + 18, top + 26), (x + 53, ground - 40)]])
    out += hammer(foot, angle) + arm("right arm", far_shoulder, far, 1, far_elbow)
    out += leg("rear leg", (x + 4, hip), (x + 33, ground - ANKLE), 1, -1) + leg("lead leg", (x - 2, hip), (x - 29, ground - ANKLE), 1, -1)
    out += body_side(x, top, hip) + grip("right hand", far, high, angle, far_palm, STEEL_HAND, 1.06) + helmet_side(x - 1, chin)
    return out + arm("left arm", near_shoulder, near, -1, near_elbow) + grip("left hand", near, low, angle, near_palm, STEEL_HAND, 1.06) + pauldron(x + 1, top + 2, 1)


def dressed():
    wide, high, ground = 800, 300, 276
    out = ["; paladin_dressed: drawn by rpx", "new-sprite %d %d" % (wide, high), "contour"] + painted("cdc7c0", [(0, 0), (wide, 0), (wide, high), (0, high)])
    for x, half in ((114, 56), (286, 48), (440, 56), (640, 60)):
        out += painted("97908b", ellipse(x, ground + 1, half, 5, 28))
    return out + standing(120, ground) + profile(290, ground) + standing(432, ground, True) + ready(640, ground)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    written(sys.argv[1], dressed())

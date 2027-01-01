# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the Dane of about the year 970: viking_dressed.py <out.macro>

The bones are those of duelist_figure.py, and his limbs are thicker. He has the broad axe for two hands. A sword is at his
left hip, a seax is at his belt, and a round shield is on his back.
"""

import math
import sys

import duelist_figure as figure
from duelist_figure import (ANKLE, EDGE, FOREARM, HEAD, HIP_HIGH, HIPS, SHIN, SHOULDER_HIGH, SHOULDERS, TALL, THIGH, UPPER_ARM, easy_elbow, grip, joint, limb,
                            shaft_arm)
from legionary_dressed import (BRASS, BRASS_DARK, BRASS_LIGHT, IRON, IRON_DARK, IRON_LIGHT, LEATHER, LEATHER_DARK, LEATHER_LIGHT, WOOD, WOOD_DARK, WOOD_LIGHT)
from macro_layers import both_sides, curve, ellipse, layer, line, painted, ribbon, shaded, written

BLUE_DARK, BLUE, BLUE_LIGHT = "1a2f48", "2f5378", "5585ac"
CREAM_DARK, CREAM = "b3a487", "e9dfc6"
CLOTH_DARK, CLOTH, CLOTH_LIGHT = "43382c", "6d5d49", "94826a"
MAIL_DARK, MAIL, MAIL_LIGHT = "3c424e", "6a727f", "b3bcc8"
BEARD_DARK, BEARD, BEARD_LIGHT = "7a4a1c", "b87c34", "e6b865"
# the tones of the duelist, and those of a fair man
FAIR = {figure.HAIR: BEARD, figure.HAIR_LIGHT: BEARD_LIGHT, figure.SKIN_DEEP: "7c4c3c", figure.SKIN_DARK: "a8735c", figure.SKIN: "e0ae90", figure.SKIN_LIGHT: "f8d6c0"}

# the haft of the axe is three quarters of the height of the man, and the shield is half of it
AXE, SHIELD, SWORD, SEAX = 0.74 * TALL, 0.24 * TALL, 0.40 * TALL, 0.15 * TALL
LEG = ([10.2, 11.2, 10.6, 9.0, 8.4], [7.0, 7.6, 6.8, 5.2, 4.4])
ARM = ([8.0, 8.2, 7.4, 6.0], [6.0, 6.2, 5.0, 3.8])


def fair(lines):
    """The lines with the tones of a fair man."""
    out = []
    for each in lines:
        words = each.split(" ")
        out.append("%s %s" % (words[0], FAIR.get(words[1], words[1])) if words[0] == "foreground-color" else each)
    return out


def leg(name, hip, ankle, way, toe, pitch=0.0, air=False):
    """Wide trousers to the knee, bands of wool round the shin, and a soft shoe that bends with the foot."""
    flat = ankle
    if toe:
        ankle, shape, at = figure.side_foot(ankle, toe, pitch, air)
    knee = joint(hip, ankle, THIGH, SHIN, way)
    out = limb(name + " shin", [knee, ankle], LEG[1:], (CREAM_DARK, "cfc1a4", CREAM))
    across, down = ankle[0] - knee[0], ankle[1] - knee[1]
    wraps = []
    for step in range(1, 9):
        x, y = knee[0] + across * step / 9, knee[1] + down * step / 9
        half = 6.6 - 0.28 * step
        wraps.append(line([(x - half, y + 2), (x + half, y - 2)]))
    out += painted("94846a", *wraps)
    if toe == 0:
        shape, toes = figure.front_foot(flat, 1.1)
        x, y = flat
        lines = painted(LEATHER_DARK, line([(px, py + 1) for px, py in toes]), line([(x, y), (x, y + ANKLE)])) + painted(LEATHER_LIGHT, line([(x - 4, y - 1), (x + 4, y - 1)]))
    else:
        # the sole, the seam along the top, and the fold where the toes bend
        lines = painted(LEATHER_DARK, line([at(-7, 7), at(14, 7), at(23, 7)]), line([at(12.5, 2.2), at(13.5, 5)])) + painted(LEATHER_LIGHT, line([at(-3, -1), at(4, -1)]), line([at(16, 3.4), at(21, 4.8)]))
    out += layer(name + " shoe", shaded(painted(LEATHER, shape), lines), EDGE)
    end = (hip[0] + (knee[0] - hip[0]) * 1.04, hip[1] + (knee[1] - hip[1]) * 1.04)
    return out + limb(name + " trousers", [hip, end], LEG[:1], (CLOTH_DARK, CLOTH, CLOTH_LIGHT))


def rings(shape_left, shape_right, top, bottom):
    """The rings of the mail as small marks in rows."""
    light, dark = [], []
    for row, y in enumerate(range(int(top), int(bottom), 3)):
        for x in range(int(shape_left) + 2 * (row % 2), int(shape_right), 4):
            light.append([(x, y)])
            dark.append([(x + 2, y + 1)])
    return painted(MAIL_LIGHT, *light) + painted(MAIL_DARK, *dark)


def arm(name, shoulder, wrist, way, elbow=None):
    """A sleeve of blue wool with a border, and the short sleeve of the mail over it."""
    elbow = elbow or joint(shoulder, wrist, UPPER_ARM, FOREARM, way)
    out = limb(name, [shoulder, elbow, wrist], ARM, (BLUE_DARK, BLUE, BLUE_LIGHT))
    across, down = wrist[0] - elbow[0], wrist[1] - elbow[1]
    long = math.hypot(across, down)
    across, down = across / long, down / long
    for back in (1.5, 5.5):
        x, y = wrist[0] - across * back, wrist[1] - down * back
        out += painted(BRASS_LIGHT if back < 3 else CREAM, ribbon([(x + down * 4.4, y - across * 4.4), (x - down * 4.4, y + across * 4.4)], (1.0, 1.0)))
    end = (shoulder[0] + (elbow[0] - shoulder[0]) * 0.72, shoulder[1] + (elbow[1] - shoulder[1]) * 0.72)
    sleeve = [ribbon([shoulder, end], (9.4, 9.0)), ellipse(shoulder[0], shoulder[1], 9.4, 9.0, 18)]
    lines = painted(MAIL_DARK, ribbon([(shoulder[0] + 4, shoulder[1]), (end[0] + 4, end[1])], (5, 5)))
    lines += rings(min(shoulder[0], end[0]) - 10, max(shoulder[0], end[0]) + 10, min(shoulder[1], end[1]) - 9, max(shoulder[1], end[1]) + 9)
    return out + layer(name + " mail", shaded(painted(MAIL, *sleeve), lines), EDGE)


def body(x, ground, back=False):
    """The tunic, the shirt of mail over it, and the belt, from the front or from the back."""
    top, hip = ground - SHOULDER_HIGH, ground - HIP_HIGH
    skirt = [(x + across, y) for across, y in both_sides([(0, hip), (20, hip), (25, hip + 31), (12, hip + 34), (0, hip + 33)], 0)]
    lines = painted(BLUE_DARK, [(x + 9, hip), (x + 28, hip), (x + 28, hip + 36), (x + 12, hip + 36)], *[ribbon([(x + step * 0.8, hip + 10), (x + step, hip + 34)], (0.5, 1.7)) for step in (-18, -8, 4)])
    border = [(x - 26, hip + 28), (x - 12, hip + 31), (x, hip + 30), (x + 12, hip + 31), (x + 26, hip + 28)]
    lines += painted(CREAM, ribbon(border, (2.2, 2.2))) + painted(BRASS, *[[(x + step, hip + 30 - abs(step) * 0.06)] for step in range(-24, 25, 4)])
    out = layer("tunic", shaded(painted(BLUE, skirt), lines), EDGE)
    half = curve([(5, top - 8), (9, top - 4), (18, top - 2.5), (SHOULDERS + 4, top + 2), (23, top + 14), (20.5, top + 28), (19.5, top + 42), (21, hip), (23, hip + 13), (11, hip + 16), (0, hip + 15)], 4)
    shape = [(x + across, y) for across, y in both_sides(half, 0)]
    lines = painted("868f9c", [(x - 17, top), (x - 7, top), (x - 8, hip + 16), (x - 18, hip + 16)]) + painted("4d5562", [(x + 10, top - 5), (x + 32, top), (x + 28, hip + 18), (x + 11, hip + 18)])
    out += layer("mail", shaded(painted(MAIL, shape), lines + rings(x - 27, x + 28, top - 6, hip + 18)), EDGE)
    strap = [(x - 18, top - 3), (x - 12, top - 5), (x + 20, hip - 16), (x + 17, hip - 11)] if not back else [(x + 18, top - 3), (x + 12, top - 5), (x - 20, hip - 16), (x - 17, hip - 11)]
    out += layer("strap of the shield", shaded(painted(LEATHER, strap), painted(LEATHER_LIGHT, line([strap[1], strap[2]]))), EDGE)
    belt = [(x - 20, hip - 14), (x, hip - 11), (x + 20, hip - 14), (x + 20.5, hip - 9), (x, hip - 6), (x - 20.5, hip - 9)]
    out += layer("belt", shaded(painted(LEATHER_DARK, belt), painted(LEATHER_LIGHT, line([(x - 19, hip - 13), (x, hip - 10), (x + 19, hip - 13)]))), EDGE)
    if not back:
        out += layer("buckle", painted(BRASS, [(x - 11, hip - 14), (x - 5, hip - 13), (x - 5, hip - 6), (x - 11, hip - 7)]) + painted(LEATHER_DARK, [(x - 9, hip - 11), (x - 7, hip - 11), (x - 7, hip - 9), (x - 9, hip - 9)]), EDGE)
    return out


def seax(x, y, angle=0.12):
    def at(along, aside=0.0):
        return x + along * math.cos(angle) - aside * math.sin(angle), y + along * math.sin(angle) + aside * math.cos(angle)

    case = [at(0, -2.6), at(SEAX - 7, -2.6), at(SEAX, 2.6), at(0, 2.6)]
    out = layer("seax", shaded(painted(LEATHER, case), painted(BRASS, [at(0, -3), at(3, -3), at(3, 3), at(0, 3)], [at(SEAX - 9, -3), at(SEAX, 3), at(SEAX - 9, 3)]) + painted(LEATHER_LIGHT, line([at(4, -1), at(SEAX - 10, -1)]))), EDGE)
    return out + layer("seax grip", painted("d9ccb0", ribbon([at(-1), at(-10)], (1.8, 1.8))) + painted(WOOD_DARK, line([at(-3, -1), at(-3, 1)]), line([at(-7, -1), at(-7, 1)])), EDGE)


def sword(x, y, angle, empty=False):
    """The scabbard, with the hilt of the sword in it where it is not empty."""
    def at(along, aside=0.0):
        return x + along * math.cos(angle) - aside * math.sin(angle), y + along * math.sin(angle) + aside * math.cos(angle)

    case = [at(0, -3.2), at(SWORD - 5, -2.5), at(SWORD), at(SWORD - 5, 2.5), at(0, 3.2)]
    lines = painted(LEATHER_LIGHT, line([at(4, -1.4), at(SWORD - 8, -1.2)])) + painted(BRASS, [at(0, -3.6), at(4, -3.6), at(4, 3.6), at(0, 3.6)], [at(SWORD - 8, -3), at(SWORD), at(SWORD - 8, 3)])
    out = layer("scabbard", shaded(painted(LEATHER, case), lines), EDGE)
    return out if empty else out + hilt("hilt", x, y, angle)


def hilt(name, x, y, angle):
    """A straight guard and a pommel of lobes. The blade begins at (x, y)."""
    def at(along, aside=0.0):
        return x + along * math.cos(angle) - aside * math.sin(angle), y + along * math.sin(angle) + aside * math.cos(angle)

    parts = painted(LEATHER_DARK, ribbon([at(-3), at(-12)], (1.5, 1.5))) + painted(IRON, ribbon([at(-2, -6.5), at(-2, 6.5)], (1.4, 1.4)), ribbon([at(-12.5, -4), at(-12.5, 4)], (1.2, 1.2)), ellipse(*at(-15, -2.6), 1.9, 1.9, 10), ellipse(*at(-16, 0), 2.5, 2.5, 10), ellipse(*at(-15, 2.6), 1.9, 1.9, 10))
    return layer(name, parts + painted(BRASS_LIGHT, line([at(-2, -5), at(-2, 4)]), [at(-16)]), EDGE)


def axe(foot, angle, side, away=1.0):
    """The broad axe. `foot` is the end of its haft, and `side` is the side of the edge. `away` is the part of the haft
    that shows where the axe points to us."""
    def at(along, aside=0.0):
        along *= away
        return foot[0] + along * math.cos(angle) - aside * side * math.sin(angle), foot[1] + along * math.sin(angle) + aside * side * math.cos(angle)

    shaft = layer("haft", shaded(painted(WOOD, ribbon([at(0), at(AXE)], (1.9, 1.7))), painted(WOOD_LIGHT, line([at(1, -0.8), at(AXE, -0.8)])) + painted(WOOD_DARK, line([at(1, 1), at(AXE, 1)]), *[line([at(along, -2), at(along + 2, 2)]) for along in (8, 12, 16)])), EDGE)
    neck = AXE - 7
    blade = curve([at(neck + 4, 1), at(neck + 4, 9), at(neck + 9, 17), at(neck + 15, 24), at(neck + 5, 28), at(neck - 7, 28.5), at(neck - 18, 24), at(neck - 11, 17), at(neck - 4.5, 9), at(neck - 4, 1)], 4)
    lines = painted(IRON_DARK, [at(neck - 20, 10), at(neck - 5, 2), at(neck - 2, 9), at(neck - 6, 27), at(neck - 20, 25)])
    lines += painted(IRON_LIGHT, ribbon(curve([at(neck + 15, 23.5), at(neck + 5, 27.5), at(neck - 7, 28), at(neck - 18, 23.5)], 5), (1.5, 1.5)))
    lines += painted(BRASS_LIGHT, line(curve([at(neck + 3, 7), at(neck + 5, 13), at(neck, 17), at(neck - 4, 13), at(neck + 1, 10)], 4)), line([at(neck - 1, 18), at(neck - 6, 21)]))
    socket = [at(neck - 5, -3.4), at(neck + 5, -3.4), at(neck + 5, 3), at(neck - 5, 3)]
    return shaft + layer("axe", shaded(painted(IRON, blade), lines), EDGE) + layer("socket", shaded(painted(IRON, socket), painted(IRON_DARK, line([at(neck - 4, 2), at(neck + 4, 2)])) + painted(IRON_LIGHT, line([at(neck - 4, -2), at(neck + 4, -2)]))), EDGE)


def shield_face(x, y):
    """The painted side: eight parts that turn round the boss."""
    shape = ellipse(x, y, SHIELD, SHIELD, 48)
    lines = []
    for part in range(0, 8, 2):
        start = part * math.pi / 4
        inner = [(x + SHIELD * r * math.cos(start + 1.1 * r), y + SHIELD * r * math.sin(start + 1.1 * r)) for r in (step / 8 for step in range(9))]
        outer = [(x + SHIELD * r * math.cos(start + math.pi / 4 + 1.1 * r), y + SHIELD * r * math.sin(start + math.pi / 4 + 1.1 * r)) for r in (step / 8 for step in range(8, -1, -1))]
        rim = [(x + 1.03 * SHIELD * math.cos(start + 1.1 + step * math.pi / 24), y + 1.03 * SHIELD * math.sin(start + 1.1 + step * math.pi / 24)) for step in range(7)]
        lines += painted(CREAM, inner + rim + outer)
    lines += painted(CREAM_DARK, *[line([(x + step, y - SHIELD), (x + step, y + SHIELD)]) for step in (-36, -24, -12, 12, 24, 36)])
    lines += painted(LEATHER, *[ribbon([(x + r * SHIELD * math.cos(a), y + r * SHIELD * math.sin(a)) for a in (step * math.pi / 24 for step in range(49))], (1.9, 1.9)) for r in (0.965,)])
    lines += painted(BRASS, *[[(x + 0.96 * SHIELD * math.cos(step * math.pi / 12), y + 0.96 * SHIELD * math.sin(step * math.pi / 12))] for step in range(24)])
    boss = painted(IRON, ellipse(x, y, 11, 11, 26))
    marks = painted(IRON_DARK, ellipse(x + 1, y + 1.5, 8.4, 8.2, 22)) + painted(IRON, ellipse(x, y, 7.4, 7.2, 20)) + painted(IRON_LIGHT, ellipse(x - 2.6, y - 2.8, 2.6, 2, 12)) + painted(BRASS, *[[(x + 9.6 * math.cos(a), y + 9.6 * math.sin(a))] for a in (step * math.pi / 3 for step in range(6))])
    return layer("shield", shaded(painted(BLUE, shape), lines), EDGE) + layer("boss", shaded(boss, marks), EDGE)


def shield_rim(x, y):
    """The shield behind him, from the front: its planks and its edge."""
    shape = ellipse(x, y, SHIELD, SHIELD, 48)
    lines = painted(WOOD_DARK, *[line([(x + step, y - SHIELD), (x + step, y + SHIELD)]) for step in (-36, -24, 24, 36)]) + painted(WOOD_LIGHT, *[line([(x + step + 1, y - SHIELD), (x + step + 1, y + SHIELD)]) for step in (-36, 24)])
    lines += painted(LEATHER, ribbon([(x + 0.965 * SHIELD * math.cos(a), y + 0.965 * SHIELD * math.sin(a)) for a in (step * math.pi / 24 for step in range(49))], (1.9, 1.9)))
    return layer("shield", shaded(painted(WOOD, shape), lines), EDGE)


def shield_side(x, y, turn=0.0):
    """The shield on his back from the side: a thin edge, with the boss away from him."""
    def at(across, down):
        return x + across * math.cos(turn) - down * math.sin(turn), y + across * math.sin(turn) + down * math.cos(turn)

    board = curve([at(-2, -SHIELD), at(3, -SHIELD * 0.96), at(4.5, 0), at(3, SHIELD * 0.96), at(-2, SHIELD)], 5)
    boss = [at(3, -10), at(8, -7.5), at(11, 0), at(8, 7.5), at(3, 10)]
    return layer("boss", shaded(painted(IRON, boss), painted(IRON_DARK, [at(3, 1), at(11, 1), at(8, 8), at(3, 11)])), EDGE) + \
        layer("shield", shaded(painted(BLUE, board), painted(CREAM, [at(0, -30), at(5, -30), at(5, -12), at(0, -12)], [at(0, 14), at(5, 14), at(5, 32), at(0, 32)]) + painted(LEATHER, ribbon([at(-1.4, -SHIELD), at(-1.4, SHIELD)], (1.2, 1.2)))), EDGE)


def beard_front(x, chin):
    shape = curve([(x - 11, chin - 14), (x - 10.5, chin - 5), (x - 8, chin + 6), (x - 4, chin + 15), (x, chin + 18), (x + 4, chin + 15), (x + 8, chin + 6), (x + 10.5, chin - 5), (x + 11, chin - 14), (x + 7, chin - 9), (x + 3, chin - 7.5), (x - 3, chin - 7.5), (x - 7, chin - 9), (x - 11, chin - 14)], 3)
    lines = painted(BEARD_DARK, [(x + 4, chin - 8), (x + 12, chin - 14), (x + 12, chin), (x + 4, chin + 18), (x + 2, chin + 18)], line([(x - 5, chin - 3), (x - 3, chin + 12)]), line([(x, chin), (x, chin + 15)]))
    lines += painted(BEARD_LIGHT, line([(x - 8, chin - 6), (x - 6, chin + 6)]), line([(x - 3, chin - 2), (x - 2, chin + 9)]))
    out = layer("beard", shaded(painted(BEARD, shape), lines), EDGE)
    out += painted("7c3f38", line([(x - 3, chin - 4), (x + 3, chin - 4)])) + painted(BEARD_LIGHT, ribbon(curve([(x, chin - 7), (x - 5, chin - 6), (x - 8, chin + 1)], 4), (1.4, 0.6)), ribbon(curve([(x, chin - 7), (x + 5, chin - 6), (x + 8, chin + 1)], 4), (1.4, 0.6)))
    return out + layer("ring of the beard", painted(BRASS, [(x - 3, chin + 12), (x + 3, chin + 12), (x + 3, chin + 14), (x - 3, chin + 14)]), EDGE)


def helmet_front(x, chin, back=False):
    dome = curve([(x - 13.5, chin - 20), (x - 13, chin - 28), (x - 8, chin - 36), (x, chin - 41), (x + 8, chin - 36), (x + 13, chin - 28), (x + 13.5, chin - 20)], 4)
    lines = painted(IRON_DARK, [(x + 4, chin - 42), (x + 15, chin - 34), (x + 15, chin - 19), (x + 8, chin - 19)]) + painted(IRON_LIGHT, line([(x - 9, chin - 30), (x - 5, chin - 36)]))
    lines += painted(BRASS_DARK, ribbon([(x, chin - 41), (x, chin - 20)], (1.5, 1.5))) + painted(BRASS, line([(x - 1, chin - 40), (x - 1, chin - 21)]))
    fall = [(x - 13, chin - 20), (x + 13, chin - 20), (x + 16, chin - 2), (x + 8, chin + 3), (x - 8, chin + 3), (x - 16, chin - 2)]
    if back:
        out = layer("mail of the neck", shaded(painted(MAIL, fall), painted("4d5562", [(x + 6, chin - 21), (x + 15, chin - 21), (x + 17, chin), (x + 7, chin + 4)]) + rings(x - 17, x + 18, chin - 19, chin + 4)), EDGE)
        return out + layer("helmet", shaded(painted(IRON, dome), lines + painted(BRASS, ribbon([(x - 14, chin - 21), (x + 14, chin - 21)], (1.3, 1.3)))), EDGE)
    out = layer("helmet", shaded(painted(IRON, dome), lines), EDGE)
    # the guard goes round the eyes as a pair of rings, with a piece over the nose
    guard = []
    for side in (-1, 1):
        ring = [(x + side * 5.4 + 5.6 * math.cos(a), chin - 16.5 + 4.8 * math.sin(a)) for a in (step * math.pi / 9 for step in range(19))]
        guard.append(ribbon(ring, (1.25, 1.25)))
    band = ribbon([(x - 14, chin - 21.5), (x + 14, chin - 21.5)], (1.9, 1.9))
    nose = [(x - 1.6, chin - 18), (x + 1.6, chin - 18), (x + 2, chin - 10), (x, chin - 8.5), (x - 2, chin - 10)]
    return out + painted(EDGE, *[ribbon([(px, py + 1) for px, py in each], (0.6, 0.6)) for each in (nose,)]) + painted(BRASS_DARK, *guard) + painted(BRASS, band, nose, *[[(px, py - 1) for px, py in each] for each in guard]) + painted(BRASS_LIGHT, line([(x - 12, chin - 23), (x + 2, chin - 23)]), line([(x - 1, chin - 17), (x - 1, chin - 11)]))


def head_front(x, chin, back=False):
    return fair(([] if back else figure.neck(x, chin)) + figure.head_front(x, chin, back))


def head_side(x, chin):
    """The head to the left, with the beard, the helmet, its guard and the mail of the neck."""
    out = fair(figure.head_side(x, chin))
    beard = curve([(x + 2, chin - 15), (x - 3, chin - 9), (x - 9, chin - 8), (x - 12, chin - 3), (x - 12, chin + 6), (x - 8, chin + 16), (x - 4, chin + 13), (x + 1, chin + 4), (x + 5, chin - 5), (x + 6, chin - 14)], 4)
    out += layer("beard", shaded(painted(BEARD, beard), painted(BEARD_DARK, [(x, chin - 8), (x + 8, chin - 14), (x + 2, chin + 6), (x - 5, chin + 15)], line([(x - 8, chin - 3), (x - 8, chin + 10)])) + painted(BEARD_LIGHT, line([(x - 11, chin - 3), (x - 10, chin + 8)]))), EDGE)
    out += painted(BEARD_LIGHT, ribbon(curve([(x - 11, chin - 7), (x - 7, chin - 6.5), (x - 4, chin - 1)], 4), (1.4, 0.6)))
    fall = [(x + 4, chin - 20), (x + 15, chin - 20), (x + 19, chin - 3), (x + 14, chin + 3), (x + 5, chin + 2), (x + 6, chin - 10)]
    out += layer("mail of the neck", shaded(painted(MAIL, fall), rings(x + 3, x + 20, chin - 19, chin + 4)), EDGE)
    dome = curve([(x - 11.5, chin - 20), (x - 10.5, chin - 29), (x - 4, chin - 37), (x + 2, chin - 41), (x + 9, chin - 36), (x + 14.5, chin - 28), (x + 15.5, chin - 20)], 4)
    out += layer("helmet", shaded(painted(IRON, dome), painted(IRON_DARK, [(x + 6, chin - 42), (x + 17, chin - 34), (x + 17, chin - 19), (x + 9, chin - 19)]) + painted(IRON_LIGHT, line([(x - 7, chin - 30), (x - 2, chin - 37)])) + painted(BRASS, ribbon(curve([(x + 2, chin - 41), (x + 4, chin - 30), (x + 3, chin - 21)], 4), (1.3, 1.3)))), EDGE)
    ring = [(x - 7.5 + 4.6 * math.cos(a), chin - 16.5 + 4.8 * math.sin(a)) for a in (step * math.pi / 9 for step in range(19))]
    nose = [(x - 12, chin - 20), (x - 10, chin - 20), (x - 12, chin - 9), (x - 14, chin - 10)]
    return out + painted(BRASS_DARK, ribbon(ring, (1.25, 1.25))) + painted(BRASS, ribbon([(x - 12.5, chin - 21.5), (x + 16, chin - 21.5)], (1.9, 1.9)), ribbon([(px, py - 1) for px, py in ring], (0.9, 0.9)), nose) + painted(BRASS_LIGHT, line([(x - 11, chin - 23), (x + 6, chin - 23)]))


def standing(x, ground, back=False):
    """The Dane at rest. The foot of the axe is on the ground, and his left hand is on the sword."""
    top, hip, chin = ground - SHOULDER_HIGH, ground - HIP_HIGH, ground - TALL + HEAD
    right = 1 if back else -1
    out = [] if back else shield_rim(x, top + 26)
    for side in (-1, 1):
        out += leg("leg", (x + side * HIPS, hip), (x + side * (HIPS + 5), ground - ANKLE), -side, 0)
    out += body(x, ground, back)
    out += sword(x - right * 23, hip - 7, math.pi / 2 + right * 0.22)
    # the elbow is away from his side, and the forearm goes up to the axe
    hold, wrist = (x + right * 59, ground - 139), (x + right * 54, ground - 134)
    out += axe((hold[0], ground), -math.pi / 2, right)
    out += arm("right arm", (x + right * (SHOULDERS - 1), top + 6), wrist, right) + fair(grip("right hand", wrist, hold, -math.pi / 2, not back))
    left = (x - right * 27, hip - 21)
    out += arm("left arm", (x - right * (SHOULDERS - 1), top + 6), left, right) + fair(grip("left hand", left, (x - right * 21.5, hip - 15), math.pi / 2 + right * 0.22, False))
    if back:
        return out + shield_face(x, top + 27) + head_front(x, chin, True) + helmet_front(x, chin, True)
    out += seax(x - 2, hip - 4)
    return out + head_front(x, chin) + beard_front(x, chin) + helmet_front(x, chin)


def body_side(x, top, hip):
    skirt = [(x - 12, hip), (x + 11, hip), (x + 18, hip + 30), (x + 3, hip + 34), (x - 15, hip + 31)]
    lines = painted(BLUE_DARK, [(x + 5, hip), (x + 18, hip), (x + 20, hip + 35), (x + 7, hip + 35)], ribbon([(x - 4, hip + 10), (x - 6, hip + 33)], (0.5, 1.7))) + painted(CREAM, ribbon([(x - 16, hip + 28), (x + 3, hip + 30.5), (x + 19, hip + 27)], (2.2, 2.2))) + painted(BRASS, *[[(x + step, hip + 30)] for step in range(-13, 17, 4)])
    out = layer("tunic", shaded(painted(BLUE, skirt), lines), EDGE)
    shape = curve([(x - 2, top - 8), (x - 9, top), (x - 15, top + 14), (x - 15, top + 28), (x - 14, top + 42), (x - 13, hip), (x - 14, hip + 13), (x + 2, hip + 16), (x + 15, hip + 12), (x + 13, hip - 4), (x + 11, top + 32), (x + 13.5, top + 15), (x + 12, top + 2), (x + 6, top - 7)], 4)
    lines = painted("868f9c", [(x - 12, top + 4), (x - 6, top + 4), (x - 6, hip + 16), (x - 12, hip + 16)]) + painted("4d5562", [(x + 5, top - 8), (x + 18, top), (x + 18, hip + 17), (x + 5, hip + 17)])
    out += layer("mail", shaded(painted(MAIL, shape), lines + rings(x - 17, x + 18, top - 6, hip + 18)), EDGE)
    return out + layer("belt", shaded(painted(LEATHER_DARK, [(x - 14.5, hip - 14), (x + 13, hip - 15), (x + 13, hip - 9), (x - 14, hip - 8)]), painted(LEATHER_LIGHT, line([(x - 13, hip - 13), (x + 12, hip - 14)]))), EDGE)


def profile(x, ground):
    """His left side at rest."""
    top, hip, chin = ground - SHOULDER_HIGH, ground - HIP_HIGH, ground - TALL + HEAD
    far = (x - 39, ground - 130)
    out = axe((x - 45, ground), -math.pi / 2, -1) + arm("right arm", (x + 1, top + 6), far, -1) + fair(grip("right hand", far, (x - 45, far[1] - 5), -math.pi / 2, True))
    out += shield_side(x + 17, top + 27, 0.05)
    for across in (5, 0):
        out += leg("leg", (x + across, hip), (x + across + 1, ground - ANKLE), 1, -1)
    out += fair(figure.neck(x + 0.5, chin)) + body_side(x, top, hip) + sword(x - 3, hip - 7, math.pi / 2 - 0.5)
    left = (x - 8, hip - 20)
    return out + arm("left arm", (x + 0.5, top + 6), left, -1) + fair(grip("left hand", left, (x - 7, hip - 14), math.pi / 2 - 0.5, False)) + head_side(x + 0.5, chin)


def ready(x, ground):
    """The axe back over the shoulder, with both hands on its haft."""
    hip, top = ground - HIP_HIGH + 9, ground - SHOULDER_HIGH + 10
    chin = top - ((TALL - HEAD) - SHOULDER_HIGH)
    foot, angle = (x - 41, top + 26), -0.62
    low = (foot[0] + 14 * math.cos(angle), foot[1] + 14 * math.sin(angle))
    high = (foot[0] + 84 * math.cos(angle), foot[1] + 84 * math.sin(angle))
    out = shield_side(x + 18, top + 28, 0.09)
    far_shoulder, near_shoulder = (x + 2, top + 6), (x + 0.5, top + 7)
    far, far_elbow, far_palm, _ = shaft_arm(far_shoulder, high, angle, easy_elbow(far_shoulder, high), UPPER_ARM, FOREARM, True)
    near, near_elbow, near_palm, _ = shaft_arm(near_shoulder, low, angle, easy_elbow(near_shoulder, low), UPPER_ARM, FOREARM, False)
    out += arm("right arm", far_shoulder, far, 1, far_elbow) + leg("rear leg", (x + 4, hip), (x + 33, ground - ANKLE), 1, -1) + leg("lead leg", (x - 2, hip), (x - 29, ground - ANKLE), 1, -1)
    out += fair(figure.neck(x + 0.5, chin)) + body_side(x, top, hip) + sword(x + 2, hip - 7, math.pi / 2 - 0.55)
    out += axe(foot, angle, 1) + fair(grip("right hand", far, high, angle, far_palm)) + head_side(x - 1, chin)
    return out + arm("left arm", near_shoulder, near, -1, near_elbow) + fair(grip("left hand", near, low, angle, near_palm))


def dressed():
    wide, high, ground = 760, 290, 266
    out = ["; viking_dressed: drawn by rpx", "new-sprite %d %d" % (wide, high), "contour"] + painted("cdc7c0", [(0, 0), (wide, 0), (wide, high), (0, high)])
    for x, half in ((94, 52), (260, 44), (418, 52), (612, 58)):
        out += painted("97908b", ellipse(x, ground + 1, half, 5, 28))
    return out + standing(100, ground) + profile(266, ground) + standing(412, ground, True) + ready(612, ground)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    written(sys.argv[1], dressed())

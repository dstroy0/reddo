# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the plain figure of the duelist: duelist_figure.py <out.macro>

The front, the side and the back at rest, then the guard with the rapier and the dirk. The figure is six heads tall.
Each bone has a length, and the knees and the elbows come from the two ends of the limb.
"""

import math
import sys

from macro_layers import both_sides, curve, ellipse, layer, line, painted, ribbon, shaded, written

EDGE = "0c0b10"
SUIT_DARK, SUIT, SUIT_LIGHT = "5b6170", "858c9c", "aeb5c2"
SKIN_DARK, SKIN, SKIN_LIGHT = "9a6a52", "cf9c7c", "edc6a8"
HAIR, HAIR_LIGHT = "2e211d", "54402f"
STEEL_DARK, STEEL, STEEL_LIGHT = "4a5260", "9aa4b2", "eef3f8"
GRIP = "3a2a22"

# the height of the figure and of its head, then the height whose real proportions the body below the head has
TALL, HEAD = 204, 34
REAL = (TALL - HEAD) / 0.867
UPPER_ARM, FOREARM, HAND = 0.186 * REAL, 0.146 * REAL, 0.108 * REAL
THIGH, SHIN, ANKLE, FOOT = 0.245 * REAL, 0.246 * REAL, 0.039 * REAL, 0.152 * REAL
SHOULDERS, HIPS = 0.118 * REAL, 0.052 * REAL
HIP_HIGH = THIGH + SHIN + ANKLE
SHOULDER_HIGH = 0.812 * REAL
# a rapier has a blade of six tenths of the height of the man, and a dirk has a third of that blade
RAPIER, DIRK = 0.58 * TALL, 0.21 * TALL


def joint(start, end, first, second, way):
    """The knee or the elbow between two ends. `way` is 1 or -1, the side to which it bends."""
    across, down = end[0] - start[0], end[1] - start[1]
    far = min(math.hypot(across, down), first + second - 0.01)
    along = (first ** 2 - second ** 2 + far ** 2) / (2 * far)
    aside = math.sqrt(max(first ** 2 - along ** 2, 0)) * way
    long = math.hypot(across, down) or 1.0
    across, down = across / long, down / long
    return start[0] + along * across - aside * down, start[1] + along * down + aside * across


def limb(name, points, widths, colors, light=-1):
    """A limb through its joints, with a width at each tenth of each bone."""
    path, wide = [], []
    for bone in range(len(points) - 1):
        (x, y), (to_x, to_y) = points[bone], points[bone + 1]
        for step in range(9 if bone < len(points) - 2 else 10):
            at = step / 9
            path.append((x + (to_x - x) * at, y + (to_y - y) * at))
            place = at * (len(widths[bone]) - 1)
            low = min(int(place), len(widths[bone]) - 2)
            wide.append(widths[bone][low] + (widths[bone][low + 1] - widths[bone][low]) * (place - low))
    dark, middle, bright = colors
    shapes = [ribbon(path, wide)] + [ellipse(x, y, wide[min(9 * at, len(wide) - 1)], wide[min(9 * at, len(wide) - 1)], 16)
                                     for at, (x, y) in enumerate(points)]
    shade = ribbon([(x - 0.5 * light * half, y + 0.1 * half) for (x, y), half in zip(path, wide)], [0.55 * half for half in wide])
    shine = ribbon([(x + 0.45 * light * half, y) for (x, y), half in zip(path, wide)][2:-2], [0.22 * half for half in wide][2:-2])
    return layer(name, shaded(painted(middle, *shapes), painted(dark, shade) + painted(bright, shine)), EDGE)


SUIT_COLORS, SKIN_COLORS = (SUIT_DARK, SUIT, SUIT_LIGHT), (SKIN_DARK, SKIN, SKIN_LIGHT)
LEG = ([8.6, 9.0, 8.0, 6.6, 6.0], [6.0, 6.8, 6.4, 4.6, 3.6])
ARM = ([5.6, 5.4, 5.2, 4.2], [4.3, 4.7, 4.0, 2.9])


def leg(name, hip, ankle, way):
    return limb(name, [hip, joint(hip, ankle, THIGH, SHIN, way), ankle], LEG, SUIT_COLORS)


def arm(name, shoulder, wrist, way):
    return limb(name, [shoulder, joint(shoulder, wrist, UPPER_ARM, FOREARM, way), wrist], ARM, SUIT_COLORS)


def foot(name, ankle, toe):
    """A foot from the side. `toe` is the way that it points, and 0 is a foot from the front."""
    x, y = ankle
    sole = y + ANKLE
    if toe == 0:
        shape = [(x - 3.5, y - 2), (x + 3.5, y - 2), (x + 5.5, sole - 3), (x + 5, sole), (x - 5, sole), (x - 5.5, sole - 3)]
    else:
        shape = [(x + 4 * toe, y - 3), (x - 4 * toe, y - 3), (x - 7 * toe, sole - 3), (x - 7 * toe, sole), (x + (FOOT - 7) * toe, sole),
                 (x + (FOOT - 7) * toe, sole - 2.5), (x + (FOOT - 12) * toe, sole - 5), (x + 8 * toe, sole - 7)]
    return layer(name, shaded(painted(SUIT_DARK, shape), painted(SUIT, line([(shape[0][0], shape[0][1] + 2), (shape[-1][0], shape[-1][1] + 1)]))), EDGE)


def hand(name, wrist, angle=math.pi / 2):
    """A hand at rest. It goes on in the line of the forearm."""
    def at(along, aside):
        return (wrist[0] + along * math.cos(angle) - aside * math.sin(angle), wrist[1] + along * math.sin(angle) + aside * math.cos(angle))

    shape = curve([at(-1, -2.6), at(5, -3.6), at(11, -3.4), at(17, -2.6), at(HAND - 1, -0.6), at(17, 2), at(10, 3), at(4, 3), at(-1, 2.6)], 3)
    thumb = ribbon([at(3, 2.5), at(8, 4.4), at(12, 4)], (1.5, 1.1))
    return layer(name, shaded(painted(SKIN, shape, thumb), painted(SKIN_DARK, line([at(11, -1), at(18, -0.6)]), line([at(11, 1), at(17, 0.8)]))
                              + painted(SKIN_LIGHT, line([at(3, -2), at(9, -2)]))), EDGE)


def fist(name, wrist, angle):
    """A hand closed round a grip. Its middle is half a hand from the wrist."""
    def at(along, aside):
        return (wrist[0] + along * math.cos(angle) - aside * math.sin(angle), wrist[1] + along * math.sin(angle) + aside * math.cos(angle))

    shape = curve([at(-1, -3), at(4, -5), at(9, -4.6), at(11, 0), at(9, 4.6), at(4, 5), at(-1, 3), at(-1, -3)], 4)
    folds = [line([at(5.5, aside), at(10.5, aside)]) for aside in (-2.2, 0.2, 2.6)]
    return layer(name, shaded(painted(SKIN, shape), painted(SKIN_DARK, *folds) + painted(SKIN_LIGHT, line([at(1, -2.5), at(4, -3)]))), EDGE)


def head_front(x, y, back=False):
    """The head with its chin at y. From the back it shows the hair alone."""
    half = curve([(0, -34), (6, -33), (10.5, -28), (11.6, -21), (11, -14), (9, -7), (5, -1.5), (0, 0)], 4)
    skull = [(x + across, y + down) for across, down in both_sides(half, 0)]
    ears = painted(SKIN, ellipse(x - 12, y - 15, 1.8, 3.6, 10)) + painted(SKIN_DARK, ellipse(x + 12, y - 15, 1.8, 3.6, 10))
    lines = painted(SKIN_DARK, [(x + 5, y - 34), (x + 13, y - 30), (x + 13, y), (x + 3, y), (x + 8, y - 8), (x + 8, y - 24)])
    if back:
        hair = [(x - 13, y - 35), (x + 13, y - 35), (x + 13, y - 10), (x + 7, y - 5), (x, y - 4), (x - 7, y - 5), (x - 13, y - 10)]
        lines += painted(HAIR, hair) + painted(HAIR_LIGHT, line([(x - 6, y - 30), (x - 7, y - 14)]), line([(x - 1, y - 31), (x - 2, y - 12)]))
        return layer("ears", ears, EDGE) + layer("head", shaded(painted(SKIN, skull), lines), EDGE)
    lines += painted(SKIN_LIGHT, ellipse(x - 5, y - 11, 2.4, 1.8, 10), line([(x - 1, y - 16), (x - 1, y - 11)]))
    for side in (-1, 1):
        lines += painted(HAIR, line([(x + 2.5 * side, y - 19), (x + 8 * side, y - 20)])) + painted("f4ece4", line([(x + 3 * side, y - 17), (x + 7 * side, y - 17)]))
        lines += painted("241a1c", line([(x + 5 * side, y - 17), (x + 5 * side, y - 17)]))
    lines += painted(SKIN_DARK, line([(x - 2, y - 9), (x + 2, y - 9)])) + painted("7c3f38", line([(x - 4, y - 5), (x + 4, y - 5)]))
    lines += painted(HAIR, [(x - 13, y - 35), (x + 13, y - 35), (x + 13, y - 20), (x + 10, y - 24), (x + 4, y - 27), (x - 4, y - 26), (x - 10, y - 23), (x - 13, y - 19)])
    lines += painted(HAIR_LIGHT, line([(x - 7, y - 30), (x + 1, y - 31)]))
    return layer("ears", ears, EDGE) + layer("head", shaded(painted(SKIN, skull), lines), EDGE)


def head_side(x, y):
    """The head that looks to the left. Its parts have the heights of the front view."""
    skull = curve([(-9, -22), (-8, -29), (-2, -33.5), (6, -33), (12, -28), (13.5, -20), (11, -12), (6, -7)], 4)
    face = [(4, -4), (-2, -1), (-7, 0), (-9, -2), (-8.5, -4), (-10, -5.5), (-9.5, -8), (-12.5, -10), (-10, -16), (-10.5, -18)]
    shape = [(x + across, y + down) for across, down in skull + face]
    hair = [(-9, -24), (-5, -36), (15, -36), (16, -8), (8, -7), (6, -12), (4, -19), (-2, -24)]
    lines = painted(SKIN_DARK, [(x + 1, y - 7), (x + 8, y - 12), (x + 8, y), (x - 6, y + 1)]) + painted(SKIN_LIGHT, [(x - 7, y - 12), (x - 3, y - 13), (x - 3, y - 10)])
    lines += painted(HAIR, *[[(x + across, y + down) for across, down in hair]], line([(x - 10, y - 19), (x - 5, y - 20)]))
    lines += painted(HAIR_LIGHT, line([(x, y - 31), (x + 8, y - 27), (x + 11, y - 18)]))
    lines += painted("f4ece4", line([(x - 9, y - 17), (x - 6, y - 17)])) + painted("241a1c", [(x - 8, y - 17)])
    lines += painted("7c3f38", line([(x - 9, y - 5), (x - 5, y - 5)])) + painted(SKIN, ellipse(x + 4, y - 15, 2, 3.5, 12)) + painted(SKIN_DARK, ellipse(x + 4, y - 15, 0.8, 2, 8))
    return layer("head", shaded(painted(SKIN, shape), lines), EDGE)


def torso_front(x, ground, back=False):
    top = ground - SHOULDER_HIGH
    hip = ground - HIP_HIGH
    half = curve([(4.5, top - 8), (7, top - 4), (16, top - 2.5), (SHOULDERS + 2, top + 2), (20, top + 12), (17.5, top + 24), (14.5, top + 37),
                  (15.5, hip - 9), (18.5, hip), (18, hip + 8), (1.5, hip + 11)], 4)
    shape = [(x + across, down) for across, down in both_sides(half, 0)]
    lines = painted(SUIT_DARK, [(x + 9, top - 4), (x + 30, top), (x + 24, hip + 12), (x + 8, hip + 11), (x + 11, hip - 12), (x + 10, top + 30), (x + 14, top + 14)])
    if back:
        lines += painted(SUIT_DARK, line([(x, top + 2), (x, hip - 4)]), line([(x - 14, top + 8), (x - 7, top + 17)]), line([(x + 7, top + 17), (x + 14, top + 8)]))
    else:
        lines += painted(SUIT_DARK, line([(x, top + 8), (x, hip - 6)]), line([(x - 15, top + 17), (x - 8, top + 20), (x - 1, top + 17)]), line([(x + 1, top + 17), (x + 8, top + 20)]))
    lines += painted(SUIT_LIGHT, line([(x - 18, top + 1), (x - 10, top)]), line([(x - 15, top + 8), (x - 13, top + 14)]))
    return layer("torso", shaded(painted(SUIT, shape), lines), EDGE)


def neck(x, chin):
    shape = [(x - 5.5, chin - 7), (x + 5.5, chin - 7), (x + 5.5, chin + 7), (x + 9, chin + 11), (x - 9, chin + 11), (x - 5.5, chin + 7)]
    return layer("neck", shaded(painted(SKIN, shape), painted(SKIN_DARK, [(x - 6, chin - 7), (x + 6, chin - 7), (x + 8, chin + 11), (x + 3, chin + 9), (x + 1, chin + 3), (x - 6, chin + 1)])), EDGE)


def standing(x, ground, back=False):
    """The figure at rest from the front or from the back."""
    top, hip, chin = ground - SHOULDER_HIGH, ground - HIP_HIGH, ground - TALL + HEAD
    out = []
    for side in (-1, 1):
        ankle = (x + side * (HIPS + 2.5), ground - ANKLE)
        out += foot("foot", ankle, 0) + leg("leg", (x + side * HIPS, hip), ankle, -side)
    out += neck(x, chin) + torso_front(x, ground, back)
    for side in (-1, 1):
        shoulder = (x + side * (SHOULDERS - 1), top + 5)
        wrist = (x + side * (SHOULDERS + 6), top + 5 + UPPER_ARM + FOREARM - 1)
        out += hand("hand", wrist) + arm("arm", shoulder, wrist, -side)
    return out + head_front(x, chin, back)


def profile(x, ground):
    """The figure at rest from its left side."""
    top, hip, chin = ground - SHOULDER_HIGH, ground - HIP_HIGH, ground - TALL + HEAD
    out = []
    for across in (4, 0):
        ankle = (x + across + 1, ground - ANKLE)
        out += foot("foot", ankle, -1) + leg("leg", (x + across, hip), ankle, 1)
    body = curve([(x - 2, top - 8), (x - 7, top), (x - 12, top + 13), (x - 11, top + 24), (x - 8, top + 37), (x - 8, hip - 4), (x - 8, hip + 8),
                  (x + 9, hip + 8), (x + 11.5, hip), (x + 7.5, hip - 14), (x + 7, top + 30), (x + 10.5, top + 14), (x + 9, top + 2), (x + 5, top - 7)], 4)
    lines = painted(SUIT_DARK, [(x + 2, top - 6), (x + 14, top), (x + 14, hip + 9), (x + 2, hip + 9), (x + 4, hip - 14), (x + 3, top + 28)]) + painted(SUIT_LIGHT, line([(x - 9, top + 8), (x - 10, top + 16)]))
    out += neck(x + 0.5, chin) + layer("torso", shaded(painted(SUIT, body), lines), EDGE)
    wrist = (x - 3, top + 5 + UPPER_ARM + FOREARM - 1.5)
    return out + hand("hand", wrist, 1.68) + arm("arm", (x + 0.5, top + 5), wrist, -1) + head_side(x + 0.5, chin)


def blade(name, hand_at, angle, long, rapier):
    """A sword with its grip in the hand at `hand_at`."""
    def at(along, aside=0.0):
        return hand_at[0] + along * math.cos(angle) - aside * math.sin(angle), hand_at[1] + along * math.sin(angle) + aside * math.cos(angle)

    wide = 1.5 if rapier else 2.1
    steel = [at(6, -wide), at(6 + long * 0.9, -0.6), at(6 + long), at(6 + long * 0.9, 0.6), at(6, wide)]
    out = layer(name, shaded(painted(STEEL, steel), painted(STEEL_DARK, line([at(6, wide), at(6 + long, 0.5)])) + painted(STEEL_LIGHT, line([at(6, -0.5), at(6 + long)]))), EDGE)
    grip = ribbon([at(-8), at(6)], (1.5, 1.5))
    cross = 11 if rapier else 6
    guard = [ribbon([at(6, -cross), at(6, cross)], (1.1, 1.1)), ellipse(*at(-9), 2.4, 2.4, 12)]
    return out + layer(name + " grip", painted(GRIP, grip) + painted(STEEL, *guard) + painted(STEEL_LIGHT, [at(-10, -1)]), EDGE)


def knuckle_bow(hand_at, angle):
    """The cup and the bow of the rapier, which go over the hand."""
    def at(along, aside):
        return hand_at[0] + along * math.cos(angle) - aside * math.sin(angle), hand_at[1] + along * math.sin(angle) + aside * math.cos(angle)

    cup = curve([at(7, -7.5), at(3.5, -6), at(2, 0), at(3.5, 6), at(7, 7.5)], 4) + [at(8, 0)]
    bow = ribbon(curve([at(5, 7), at(0, 8), at(-6, 5), at(-9, 1)], 5), (0.8, 0.8))
    return layer("cup", shaded(painted(STEEL, cup, bow), painted(STEEL_DARK, [at(3, 1), at(8, 1), at(8, 8), at(3, 7)]) + painted(STEEL_LIGHT, line([at(4, -4), at(3.5, -1)]))), EDGE)


def guard(x, ground):
    """The guard to the left. The right foot and the rapier are forward, and the chest thus faces us."""
    hip, top = ground - HIP_HIGH + 13, ground - SHOULDER_HIGH + 14
    chin = top - ((TALL - HEAD) - SHOULDER_HIGH)
    front_hip, back_hip = (x - HIPS + 1, hip), (x + HIPS, hip)
    front_ankle, back_ankle = (x - 37, ground - ANKLE), (x + 31, ground - ANKLE)
    out = foot("rear foot", back_ankle, 0) + leg("rear leg", back_hip, back_ankle, -1)
    out += foot("lead foot", front_ankle, -1) + leg("lead leg", front_hip, front_ankle, 1)
    lean = 3
    out += neck(x + lean, chin)
    shift_down = top + SHOULDER_HIGH
    body = torso_front(x + lean * 0.6, shift_down)
    out += body
    lead, rear = (x - SHOULDERS + 4, top + 5), (x + SHOULDERS + 1, top + 4)
    # the rapier arm is not straight, and a feint can thus still go out
    wrist = (x - 70, top + 20)
    angle = math.pi + 0.10
    middle = (wrist[0] + 5.5 * math.cos(angle), wrist[1] + 5.5 * math.sin(angle))
    out += arm("rapier arm", lead, wrist, -1) + blade("rapier", middle, angle, RAPIER, True) + fist("rapier hand", wrist, angle) + knuckle_bow(middle, angle)
    out += head_side(x + lean, chin)
    dirk_wrist = (x - 22, top + 17)
    dirk_angle = math.pi + 0.8
    dirk_middle = (dirk_wrist[0] - 5.5, dirk_wrist[1] - 1)
    out += arm("dirk arm", rear, dirk_wrist, -1) + blade("dirk", dirk_middle, dirk_angle, DIRK, False) + fist("dirk hand", dirk_wrist, math.pi + 0.2)
    return out


def figure():
    wide, high, ground = 700, 260, 236
    out = ["; duelist_figure: drawn by rpx", "new-sprite %d %d" % (wide, high), "contour"]
    out += painted("cdc7c0", [(0, 0), (wide, 0), (wide, high), (0, high)])
    # a line at each head of the height
    for heads in range(7):
        y = ground - heads * HEAD
        out += painted("a39c96" if heads else "6d6663", line([(8, y), (wide - 8, y)]))
    for x in (64, 164, 264, 590):
        out += painted("97908b", ellipse(x, ground + 1, 52 if x == 590 else 30, 5, 28))
    return out + standing(64, ground) + profile(164, ground) + standing(264, ground, True) + guard(590, ground)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    written(sys.argv[1], figure())

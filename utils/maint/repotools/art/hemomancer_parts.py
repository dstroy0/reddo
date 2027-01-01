# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The colors of the hemomancer, and the parts that the other wizards do not have."""

import math

from macro_layers import (both_sides, curve, drop, ellipse, layer, line, mirrored, moved, painted, ribbon, shaded)

EDGE = "050508"
BLOOD_DARK, BLOOD, BLOOD_LIGHT, BLOOD_WET = "3a050c", "7c0c18", "c01828", "ff6a62"
RIM = "a01824"
CLOTH_DEEP, CLOTH_DARK, CLOTH, CLOTH_LIGHT = "0b0c10", "13141a", "22242d", "3f434f"
BONE, BONE_DARK = "ddd4bc", "8f8770"
SKIN_DARK, SKIN, SKIN_LIGHT, SKIN_DEEP = "8c7a7c", "cdbdb6", "efe4dc", "4a3a42"
METAL_DARK, METAL, METAL_LIGHT = "14151a", "30333c", "747a88"
GLASS, GLASS_LIGHT = "4a5260", "dfe8f0"

# the colors of the clothes, the hands and the staff of wizard 5, and those of the cloak of wizard 2
NEW_COLORS = {
    "08060f": EDGE, "1c0810": EDGE,
    "6af08a": RIM, "ffa040": RIM,
    "1c1430": CLOTH_DARK, "543c74": CLOTH_LIGHT, "34244e": CLOTH, "221838": CLOTH_DARK,
    "161026": CLOTH_DEEP, "171028": CLOTH_DEEP, "110c1e": CLOTH_DEEP,
    "5a1018": CLOTH_DARK, "cc3c2c": CLOTH_LIGHT, "9a1c20": CLOTH, "6a131a": CLOTH_DARK,
    "1c1c24": "26262c", "4a4a58": "5a5a64", "30303c": "3c3c45", "15141d": "1a1a1f",
    "8a6ab0": BONE, "5a4572": BONE_DARK,
    "2c2030": "2a2626", "615864": "5c5650", "1a131d": "16130f",
    "a4b4a0": SKIN, "6a7a70": SKIN_DARK, "ccd8c0": SKIN_LIGHT, "394040": SKIN_DEEP,
    "2c2430": METAL_DARK, "706078": METAL_LIGHT, "4c4050": METAL,
    "55cc6e": BLOOD_LIGHT, "45a65a": RIM,
}
# the flames on the cloak of wizard 2
FLAMES = ("d8481c", "ffb030")

MIDDLE = 124


# The strokes of the head go from y 39 to y 92, with the eyes at y 69. The head on the body goes from CROWN to CHIN, and
# the eyes are at its middle
CROWN, EYES, CHIN = 48, 69, 90
HEAD_WIDE = 0.84


def on_body(x, y):
    """The place on the body of a point of the strokes of the head."""
    down = CROWN + (y - 39) * (EYES - CROWN) / 30 if y < 69 else EYES + (y - 69) * (CHIN - EYES) / 23
    return MIDDLE + (x - MIDDLE) * HEAD_WIDE, down


def round_head(x, y):
    """The place of a point of the collar, which goes round the head."""
    return MIDDLE + (x - MIDDLE) * 0.9, 116 - (116 - y) * 0.86


def collar_back():
    half = curve([(124, 84), (140, 78), (152, 64), (164, 50), (176, 38)], 6) + \
        curve([(176, 38), (175, 56), (170, 76), (162, 94), (146, 110), (124, 116)], 6)
    inside = curve([(124, 88), (141, 82), (153, 69), (164, 56), (172, 47)], 6) + \
        curve([(172, 47), (170, 62), (165, 78), (157, 92), (143, 106), (124, 112)], 6)
    folds = [line([(146, 80), (150, 104)]), line([(154, 71), (159, 92)]), line([(162, 61), (165, 80)])]
    edge = ribbon(curve([(140, 79), (152, 65), (164, 51), (175, 40)], 6), (1.0, 1.0))
    lines = painted(CLOTH_DARK, both_sides(half, MIDDLE))
    lines += painted(CLOTH, both_sides(inside, MIDDLE))
    lines += painted(CLOTH_DEEP, ellipse(MIDDLE, 92, 25, 22))
    lines += painted(CLOTH_LIGHT, *[mirrored(fold, MIDDLE) for fold in folds])
    lines += painted(CLOTH_DARK, *folds)
    lines += painted(BONE, mirrored(edge, MIDDLE))
    lines += painted(BONE_DARK, edge)
    lines += painted(RIM, line(curve([(176, 41), (175, 56), (170, 76), (162, 94)], 6)))
    return layer("collar", moved(lines, round_head), EDGE)


def neck():
    lines = shaded(painted(SKIN_DARK, [(115, 82), (133, 82), (132, 98), (135, 108), (124, 116), (113, 108), (116, 98)]),
                   painted(SKIN_DEEP, [(114, 82), (134, 82), (132, 93), (124, 97), (116, 93)])
                   + painted(SKIN, line([(118, 97), (122, 110)])))
    return layer("neck", moved(lines, lambda x, y: (MIDDLE + (x - MIDDLE) * HEAD_WIDE, y)), EDGE)


def lapels():
    left = [(94, 88), (100, 92), (110, 101), (124, 117), (120, 124), (106, 117), (94, 106), (89, 96)]
    right = mirrored(left, MIDDLE)
    lines = painted(CLOTH, left) + painted(CLOTH_DARK, right)
    lines += painted(CLOTH_LIGHT, line([(95, 94), (106, 105), (117, 117)]), line([(94, 99), (104, 110)]))
    lines += painted(CLOTH, line([(152, 96), (142, 106), (131, 117)]))
    lines += painted(BONE, line([(94, 89), (100, 93), (110, 102), (122, 116)]))
    lines += painted(BONE_DARK, line([(154, 89), (148, 93), (138, 102), (126, 116)]))
    clasp = painted(BONE, ellipse(MIDDLE, 119, 5, 5, 16)) + painted(BONE_DARK, ellipse(125, 120, 4, 4, 16))
    clasp += painted(EDGE, ellipse(MIDDLE, 119, 3, 3, 12))
    clasp += painted(BLOOD, ellipse(MIDDLE, 119, 2, 2, 10)) + painted(BLOOD_WET, [(123, 118)])
    return layer("lapels", lines, EDGE) + layer("clasp", clasp, EDGE)


def eye(middle, side, mood):
    """One eye. `side` is 1 for the eye at the left of the picture and -1 for the other."""
    if mood in ("laughing", "closed"):
        lift = 2 if mood == "laughing" else -1
        lid = [(middle - 4 * side, 71), (middle, 71 - lift), (middle + 4 * side, 71)]
        return painted(SKIN_DEEP, line([(x, y - 1) for x, y in lid])) + painted("1a0c12", line(lid))
    if mood == "shocked":
        white = ellipse(middle, 69.5, 4, 3, 14)
        return painted("1a0c12", ellipse(middle, 69.5, 5, 4, 16)) + painted("f0e4e0", white) + \
            painted(BLOOD_LIGHT, [(middle - 1, 69), (middle + 1, 69), (middle + 1, 71), (middle - 1, 71)]) + \
            painted("1a0c12", [(middle, 70)])
    out = painted(SKIN_DEEP, [(middle - 5 * side, 68), (middle + 4 * side, 68), (middle + 3 * side, 72),
                              (middle - 3 * side, 72)])
    if mood == "casting":
        out += painted(BLOOD, [(middle - 5 * side, 69), (middle, 67), (middle + 5 * side, 70), (middle, 72)])
        return out + painted(BLOOD_WET, line([(middle - 3, 69), (middle + 3, 69)]), line([(middle - 2, 70), (middle + 2, 70)])) + \
            painted("ffe8e0", line([(middle - 1, 69), (middle + 1, 69)]))
    out += painted("1a0c12", line([(middle - 4 * side, 69), (middle + 4 * side, 70)]),
                   line([(middle - 4 * side, 70), (middle + 3 * side, 71)]))
    out += painted(BLOOD_LIGHT, line([(middle - 1, 69), (middle + 1, 69)]), line([(middle - 1, 70), (middle + 1, 70)]))
    return out + painted(BLOOD_WET, [(middle, 69)])


def brows(mood):
    left = {"angry": [(111, 62), (116, 64), (122, 69)], "casting": [(111, 62), (116, 64), (122, 69)],
            "shocked": [(111, 63), (116, 59), (122, 61)], "laughing": [(111, 65), (116, 61), (122, 64)]}
    points = left.get(mood, [(111, 65), (116, 64), (122, 68)])
    out = painted("3a2c34", *[ribbon(each, (1.1, 1.3)) for half in (points, mirrored(points, MIDDLE)) for each in (half[:2], half[1:])])
    out += painted("3a2c34", line(points), line(mirrored(points, MIDDLE)))
    if mood in ("angry", "casting"):
        out += painted(SKIN_DEEP, line([(123, 63), (123, 67)]), line([(125, 63), (125, 67)]))
    return out


def mouth(mood):
    dark, teeth = "35141e", "e8dcc8"
    if mood == "shocked":
        return painted(dark, ellipse(124, 85.5, 3, 4, 14)) + painted("7a2c38", ellipse(124, 87.5, 1.6, 1.2, 8))
    if mood == "laughing":
        out = painted(dark, [(116, 82), (124, 84), (132, 82), (129, 87), (124, 89), (119, 87)])
        return out + painted(teeth, [(118, 83), (124, 85), (130, 83), (128, 85), (120, 85)]) + painted("7a2c38", line([(122, 88), (126, 88)]))
    if mood == "angry":
        out = painted(dark, [(118, 86), (121, 83), (127, 83), (130, 86), (126, 86), (122, 86)])
        return out + painted(teeth, line([(120, 85), (128, 85)])) + painted(dark, [(122, 85)], [(124, 85)], [(126, 85)])
    if mood == "casting":
        return painted(dark, ellipse(124, 85, 3.6, 2.4, 14)) + painted(teeth, line([(122, 83), (126, 83)]))
    return painted(dark, line([(119, 85), (129, 85)])) + \
        painted(SKIN_DARK, line([(121, 87), (127, 87)]))


def head_outline(below):
    """The outline of the head at its size on the body, from the top to the places in `below`."""
    return both_sides(curve([(124, 47), (130, 48), (135, 51.5), (138, 57), (138, 65), (137, 73)] + below, 5), MIDDLE)


def ears():
    left = [(110, 65), (108, 65), (107, 67), (108, 72), (110, 75)]
    lines = painted(SKIN_LIGHT, left) + painted(SKIN_DARK, mirrored(left, MIDDLE), line([(109, 68), (109, 71)]))
    return layer("ears", lines, EDGE)


def head(mood="calm"):
    half = curve([(124, 39), (132, 41), (138, 47), (140, 56), (139, 65), (138, 73), (135, 81), (130, 89), (124, 92)], 5)
    skull = both_sides(half, MIDDLE)
    lit = [(x - 3, y - 1) for x, y in skull]
    bright = curve([(113, 52), (116, 45), (123, 42), (128, 44), (126, 50), (121, 55), (114, 58)], 5)
    lines = painted(SKIN_DARK, [(x - 1, y) for x, y in skull])
    lines += painted(SKIN, lit)
    lines += painted(SKIN_LIGHT, bright)
    lines += painted(SKIN_LIGHT, [(109, 72), (113, 75), (115, 78), (111, 77)])
    # the bones of the face: temples, cheeks and jaw
    lines += painted(SKIN_DARK, [(133, 50), (139, 52), (140, 66), (135, 64), (132, 57)],
                     [(108, 57), (110, 56), (111, 64), (108, 66)])
    hollow = [(111, 77), (116, 79), (119, 85), (119, 90), (115, 86)]
    lines += painted(SKIN_DARK, hollow, mirrored(hollow, MIDDLE))
    lines += painted("6c5a60", [(113, 80), (116, 81), (118, 86), (116, 85)], [(135, 79), (132, 81), (130, 86), (134, 83)])
    lines += painted(SKIN_LIGHT, [(121, 89), (126, 89), (125, 91), (122, 91)])
    # the veins at the temple
    lines += painted("a894a0", line([(112, 50), (114, 53), (113, 57)]), line([(114, 53), (117, 55)]))
    lines += painted("7a686e", line([(135, 48), (133, 52), (135, 56)]))
    # the lines of the forehead
    lines += painted("b0a09c", line([(117, 59), (121, 60), (127, 60), (131, 59)]), line([(119, 56), (128, 56)]))
    for middle, side in ((117, 1), (131, -1)):
        socket = [(middle - 6 * side, 66), (middle - 2 * side, 65), (middle + 4 * side, 67), (middle + 5 * side, 71),
                  (middle + 2 * side, 74), (middle - 3 * side, 74), (middle - 6 * side, 71)]
        lines += painted(SKIN_DARK, socket)
        lines += eye(middle, side, mood)
    lines += brows(mood)
    # the nose, then the mouth
    lines += painted(SKIN_DARK, [(125, 67), (127, 76), (128, 79), (124, 80), (124, 72)])
    lines += painted(SKIN_LIGHT, line([(123, 68), (122, 77)]))
    lines += painted(SKIN_DEEP, line([(121, 80), (122, 80)]), line([(125, 80), (127, 80)]))
    lines += mouth(mood)
    outline = head_outline([(134, 80), (129, 87), (124, 90)])
    lines = moved(lines, on_body) + painted(RIM, line([(137, 54), (138, 58), (138, 65), (137, 73), (135, 78)]))
    return ears() + layer("face", shaded(painted(SKIN, outline), lines), EDGE)


def helix(middle, bottom, top, wide, turns, phase, thick, steps=80):
    """The blood that rises from the hand, as its far side and its near side. Each is a list of ribbons."""
    far, near = [], []
    run, side = [], None
    for step in range(steps + 1):
        t = step / steps
        angle = 2 * math.pi * turns * t + phase
        reach = wide * (0.25 + 0.75 * math.sin(math.pi * min(t * 1.15, 1.0)))
        point = (middle + reach * math.cos(angle), bottom + (top - bottom) * t + 0.28 * reach * math.sin(angle))
        width = thick * (0.55 + 0.45 * math.sin(math.pi * t)) * (1 - 0.75 * t ** 3)
        now = math.sin(angle) >= 0
        if side is None or now == side:
            run.append((point, width))
        else:
            run.append((point, width))
            (near if side else far).append(run)
            run = [(point, width)]
        side = now
    (near if side else far).append(run)
    return far, near


def spell_strokes(phase=0.4, t=0.0, size=0.9, x=60, y=131):
    """The blood over the hand. `t` is the part of the loop, and the drops go up and down with it."""
    far, near = helix(x, y, y - 40 * size, 15 * size, 2.4, phase, 3.2 * size)

    def along(runs, share, shift=0.0):
        out = []
        for run in runs:
            if len(run) > 1:
                out.append(ribbon([(x, y + shift * width) for (x, y), width in run], [width * share for _, width in run]))
        return out

    lines = painted(BLOOD_DARK, *along(far, 1.0)) + painted(BLOOD, *along(near, 1.0))
    lines += painted(BLOOD_LIGHT, *along(near, 0.5, -0.3))
    wet = []
    for run in near:
        if len(run) > 6:
            middle = len(run) // 2
            wet.append(line([(x, y - 0.5 * width) for (x, y), width in run[middle - 2:middle + 1]]))
    if wet:
        lines += painted(BLOOD_WET, *wet)
    drops = []
    for at, (across, down, big) in enumerate(((-16, -34, 1.6), (16, -29, 2.0), (11, -44, 1.5), (-6, -47, 1.8), (2, -54, 1.2))):
        bob = 2.5 * (math.sin(2 * math.pi * (t + at * 0.21)) - math.sin(2 * math.pi * at * 0.21))
        drops.append((x + across * size, y + down * size + bob, big * (0.5 + 0.5 * size)))
    lines += painted(BLOOD, *[drop(*each) for each in drops])
    return lines + painted(BLOOD_LIGHT, *[[(x - 1, y)] for x, y, _ in drops])


def cut_of_hand():
    cut = painted(BLOOD_DARK, ribbon([(58, 134), (62, 136), (66, 134)], (0.8, 1.0)))
    cut += painted(BLOOD_LIGHT, line([(59, 134), (62, 135), (65, 134)]))
    # blood that goes down over the edge of the hand
    cut += painted(BLOOD, ribbon([(60, 136), (59, 142), (59, 149)], (1.0, 0.6)), drop(59, 155, 1.6))
    cut += painted(BLOOD_LIGHT, line([(59, 137), (58, 142)]))
    return layer("cut of the hand", cut)


def spell():
    return cut_of_hand() + layer("spell", spell_strokes(), "1c0206")


def vessel(tilt=0.0):
    """The head of the staff: a glass with blood in it, and a claw of metal round the glass."""
    x, y = 186, 33
    glass = curve([(x, 15), (x + 7, 18), (x + 12, 27), (x + 13, 36), (x + 9, 45), (x, 49)], 5)
    shape = both_sides(glass, x)
    level = 27
    wave = [(x - 14 + 2 * step, level + 1.6 * math.sin(step * 0.38 + tilt)) for step in range(15)]
    fill = wave + [(x + 14, 52), (x - 14, 52)]
    low = [(at, down + 5) for at, down in wave] + [(x + 14, 52), (x + 2, 52), (x - 14, 40)]
    lines = painted("2b303a", [(at, down) for at, down in shape])
    lines += painted(BLOOD, fill) + painted(BLOOD_DARK, [(x + 3, 34), (x + 14, 28), (x + 14, 52), (x - 8, 52), (x + 1, 46)])
    lines += painted(BLOOD_LIGHT, [(x - 10, 31), (x - 2, 32), (x - 3, 40), (x - 9, 40)])
    lines += painted(BLOOD_LIGHT, line(wave))
    lines += painted(BLOOD_WET, line(wave[3:7]), [(x + 3, 41)], [(x + 6, 36)], [(x - 2, 44)])
    lines += painted(GLASS, line(both_sides(glass, x) + [glass[0]]))
    lines += painted(GLASS_LIGHT, ribbon(curve([(x - 9, 35), (x - 9, 27), (x - 5, 20)], 5), (0.5, 1.0)), [(x - 8, 39)])
    body = layer("vessel", shaded(painted(GLASS, shape), lines), EDGE)

    left = curve([(x - 2, 57), (x - 12, 52), (x - 18, 40), (x - 16, 26), (x - 9, 15), (x - 5, 11)], 6)
    right = mirrored(left, x)
    front = curve([(x, 58), (x + 2, 50), (x + 1, 42), (x - 1, 37)], 5)
    spurs = [[(x - 17, 45), (x - 28, 37), (x - 17, 35)], [(x + 17, 45), (x + 28, 37), (x + 17, 35)]]
    claw = painted(METAL, ribbon(left, (4.0, 0.5)), ribbon(right, (4.0, 0.5)), ribbon(front, (3.2, 0.5)), *spurs)
    claw += painted(METAL, ellipse(x, 57, 7, 4, 20))
    shine = painted(METAL_DARK, ribbon([(at + 1.5, down) for at, down in right], (2.0, 0.3)),
                    ellipse(x + 2, 59, 6, 3, 18), ribbon([(at + 1.5, down) for at, down in front], (1.5, 0.2)))
    shine += painted(METAL_LIGHT, line([(at - 1, down) for at, down in left[4:24]]), line([(x - 5, 55), (x, 54)]),
                     line([(at - 1, down) for at, down in front[2:12]]), line([(at - 1, down) for at, down in right[14:24]]))
    return body + layer("head of the staff", shaded(claw, shine), EDGE)


def drips():
    places = [(178, 70, 1.5), (194, 66, 2.0), (193, 82, 1.3), (179, 92, 1.1)]
    return layer("drips", painted(BLOOD_LIGHT, *[drop(*each) for each in places])
                 + painted(BLOOD_WET, *[[(x, y)] for x, y, _ in places]))

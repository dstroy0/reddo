# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the duelist in the dress of Portugal of about 1600: duelist_dressed.py <out.macro>

The bones and the poses are those of duelist_figure.py. The clothes go on the joints, and thus each pose has them.
"""

import math
import sys

import duelist_figure as figure
from duelist_figure import (ANKLE, DIRK, EDGE, FOREARM, HAIR, HAIR_LIGHT, HEAD, HIP_HIGH, HIPS, RAPIER, SHIN, SHOULDER_HIGH, SHOULDERS,
                            SKIN, SKIN_DARK, STEEL, STEEL_DARK, STEEL_LIGHT, TALL, THIGH, UPPER_ARM, blade, grip, hand, head_front, head_side,
                            joint, knuckle_bow, limb, neck)
from macro_layers import both_sides, curve, ellipse, layer, line, moved, painted, ribbon, shaded, written

GREEN_DARK, GREEN, GREEN_LIGHT = "16301f", "27533a", "478058"
GOLD_DARK, GOLD, GOLD_LIGHT = "8a5f1e", "cf9a34", "f4d27a"
WINE_DARK, WINE, WINE_LIGHT = "3c1020", "6b1f33", "96374a"
BLACK_DARK, BLACK, BLACK_LIGHT = "17161c", "2a2932", "474654"
LEATHER_DARK, LEATHER, LEATHER_LIGHT = "3a2216", "68412a", "976443"
LINEN_DARK, LINEN = "b6b0ae", "f3eee6"


def boot_and_hose(hip, ankle, way, toe, pitch=0.0, air=False, turned_to_us=False):
    """A leg with a full breech down to the knee, and a boot with a wide top."""
    flat = ankle
    if toe:
        ankle, shape, at_foot = figure.side_foot(ankle, toe, pitch, air, turned_to_us)
    knee = joint(hip, ankle, THIGH, SHIN, way)
    out = limb("hose", [hip, knee, ankle], figure.LEG, (BLACK_DARK, BLACK, BLACK_LIGHT))
    if toe == 0:
        shape, toes = figure.front_foot(flat, 1.05)
        x, y = flat
        lines = painted(LEATHER_LIGHT, ribbon([(x - 3, y + ANKLE - 3), (x, y + ANKLE - 1), (x + 2, y + ANKLE - 2)], (0.8, 0.8))) + painted(LEATHER_DARK, line([(px, py + 1) for px, py in toes]))
    else:
        # the sole, the fold where the toes bend, and the cap of the toes
        lines = painted(LEATHER_DARK, line([at_foot(-7, 7), at_foot(14, 7), at_foot(23, 7)]), line([at_foot(13, 2.4), at_foot(13.5, 5)])) + painted(LEATHER_LIGHT, line([at_foot(16, 3.4), at_foot(21, 4.8)]))
    out += layer("foot of the boot", shaded(painted(LEATHER, shape), lines), EDGE)
    top = (knee[0] + (ankle[0] - knee[0]) * 0.1, knee[1] + (ankle[1] - knee[1]) * 0.1)
    out += limb("boot", [top, ankle], ([7.6, 7.8, 7.0, 5.6, 5.0],), (LEATHER_DARK, LEATHER, LEATHER_LIGHT))
    # the top of the boot folds down
    across, down = ankle[0] - knee[0], ankle[1] - knee[1]
    long = math.hypot(across, down)
    across, down = across / long, down / long

    def at(along, aside):
        return top[0] + across * along - down * aside, top[1] + down * along + across * aside

    fold = [at(-5, -9), at(-5, 9), at(5, 10.5), at(8, 6), at(7, 0), at(8, -6), at(5, -10.5)]
    out += layer("top of the boot", shaded(painted(LEATHER_LIGHT, fold), painted(LEATHER, [at(-5, -9), at(-5, -1), at(7, -1), at(8, -6), at(5, -10.5)])
                                           + painted(LEATHER_DARK, line([at(-3, -8), at(-3, 8)]))), EDGE)
    end = (hip[0] + (knee[0] - hip[0]) * 0.86, hip[1] + (knee[1] - hip[1]) * 0.86)
    out += limb("breech", [hip, end], ([10.5, 12.5, 12.8, 11.6, 8.4],), (BLACK_DARK, BLACK, BLACK_LIGHT))
    for share in (-0.45, 0.1, 0.55):
        path = [(hip[0] + (end[0] - hip[0]) * step / 6 + share * (10 + 3 * math.sin(math.pi * step / 6)), hip[1] + (end[1] - hip[1]) * step / 6) for step in range(1, 6)]
        out += painted(WINE, line(path))
    return out


def sleeve(shoulder, wrist, way):
    """A sleeve with cuts that show gold, a roll at the shoulder and a cuff of linen."""
    elbow = joint(shoulder, wrist, UPPER_ARM, FOREARM, way)
    out = limb("sleeve", [shoulder, elbow, wrist], ([7.4, 7.8, 7.0, 5.6], [5.6, 5.6, 4.8, 3.8]), (GREEN_DARK, GREEN, GREEN_LIGHT))

    def cuts(start, stop, places, half):
        across, down = stop[0] - start[0], stop[1] - start[1]
        long = math.hypot(across, down)
        across, down = across / long, down / long
        shapes = []
        for place in places:
            x, y = start[0] + across * long * place, start[1] + down * long * place
            for aside in (-0.35, 0.35):
                mx, my = x - down * half * aside, y + across * half * aside
                shapes.append(ribbon([(mx - across * 3, my - down * 3), (mx, my), (mx + across * 3, my + down * 3)], [0.3, 1.1, 0.3]))
        return painted(GOLD, *shapes)

    out += cuts(shoulder, elbow, (0.34, 0.62), 7) + cuts(elbow, wrist, (0.3, 0.6), 5)
    across, down = wrist[0] - elbow[0], wrist[1] - elbow[1]
    long = math.hypot(across, down)
    across, down = across / long, down / long
    cuff = [(wrist[0] - across * 3 - down * 4.6, wrist[1] - down * 3 + across * 4.6), (wrist[0] + across * 4 - down * 5.4, wrist[1] + down * 4 + across * 5.4),
            (wrist[0] + across * 4 + down * 5.4, wrist[1] + down * 4 - across * 5.4), (wrist[0] - across * 3 + down * 4.6, wrist[1] - down * 3 - across * 4.6)]
    out += layer("cuff", shaded(painted(LINEN, cuff), painted(LINEN_DARK, line([cuff[1], cuff[2]]))), EDGE)
    roll = ellipse(shoulder[0], shoulder[1] - 1, 8.8, 6, 20)
    return out + layer("roll of the shoulder", shaded(painted(GREEN, roll), painted(GREEN_DARK, ellipse(shoulder[0] + 2, shoulder[1] + 2, 7.5, 4, 18))
                                                      + painted(GOLD, *[line([(shoulder[0] + step, shoulder[1] - 6), (shoulder[0] + 1.3 * step, shoulder[1] + 4)]) for step in (-5, 0, 5)])), EDGE)


def doublet(x, ground, back=False):
    """The doublet with its point at the waist, its skirt and its belt, from the front or from the back."""
    top, hip = ground - SHOULDER_HIGH, ground - HIP_HIGH
    skirt = [(x + across, y) for across, y in both_sides([(0, hip - 15), (15, hip - 15), (21, hip - 2), (22.5, hip + 5), (12, hip + 6.5), (0, hip + 8)], 0)]
    lines = painted(GREEN_DARK, [(x + 8, hip - 16), (x + 25, hip - 16), (x + 25, hip + 8), (x + 10, hip + 8)])
    lines += painted(GOLD, *[line([(x + step * 0.7, hip - 14), (x + step, hip + 7)]) for step in (-16, -8, 8, 16)], line([(x - 22, hip + 4), (x - 12, hip + 5.5), (x, hip + 7), (x + 12, hip + 5.5), (x + 22, hip + 4)]))
    out = layer("skirt of the doublet", shaded(painted(GREEN, skirt), lines), EDGE)
    half = curve([(4.5, top - 8), (8, top - 4), (17, top - 2.5), (SHOULDERS + 3, top + 2), (21, top + 13), (18.5, top + 25), (15.5, top + 36), (14.5, hip - 16), (0, hip - 10)], 4)
    shape = [(x + across, y) for across, y in both_sides(half, 0)]
    lines = painted(GREEN_DARK, [(x + 9, top - 5), (x + 30, top), (x + 24, hip), (x + 8, hip), (x + 9, top + 30), (x + 13, top + 14)])
    lines += painted(GREEN_LIGHT, line([(x - 17, top + 4), (x - 15, top + 18), (x - 12, top + 32)]))
    if back:
        lines += painted(GOLD_DARK, line([(x, top), (x, hip - 12)]), line([(x - 15, top + 4), (x - 5, hip - 14)]), line([(x + 15, top + 4), (x + 5, hip - 14)]))
    else:
        lines += painted(GOLD_DARK, line([(x - 13, top + 2), (x - 5, hip - 13)]), line([(x + 13, top + 2), (x + 5, hip - 13)]), line([(x, top), (x, hip - 11)]))
        lines += painted(GOLD_LIGHT, *[line([(x - 1, top + down), (x, top + down)]) for down in range(3, 43, 5)])
    out += layer("doublet", shaded(painted(GREEN, shape), lines), EDGE)
    belt = [(x - 15.5, hip - 18), (x, hip - 13), (x + 15.5, hip - 18), (x + 15.5, hip - 14), (x, hip - 9), (x - 15.5, hip - 14)]
    return out + layer("belt", painted(LEATHER, belt) + painted(LEATHER_LIGHT, line([(x - 14, hip - 17), (x, hip - 12)]))
                       + ([] if back else painted(GOLD, [(x - 3, hip - 14), (x + 3, hip - 14), (x + 3, hip - 8), (x - 3, hip - 8)]) + painted(LEATHER_DARK, line([(x - 1, hip - 11), (x + 1, hip - 11)]))), EDGE)


def ruff(x, chin, wide=14.5):
    """The collar of linen in folds."""
    edge = [(x + (wide + 1.2 * (-1) ** step) * math.cos(step * math.pi / 14), chin + 4 + (5 + 0.9 * (-1) ** step) * math.sin(step * math.pi / 14)) for step in range(28)]
    lines = painted(LINEN_DARK, *[line([(x + 0.4 * wide * math.cos(at), chin + 3 + 2 * math.sin(at)), (x + 0.92 * wide * math.cos(at), chin + 4 + 4.8 * math.sin(at))])
                                  for at in (step * math.pi / 7 for step in range(14))])
    return layer("ruff", shaded(painted(LINEN, edge), lines), EDGE)


def beard_front(x, chin):
    out = painted(HAIR, line([(x - 5, chin - 7), (x - 2, chin - 8), (x + 2, chin - 8), (x + 5, chin - 7)]), line([(x - 6, chin - 8), (x - 5, chin - 7)]), line([(x + 5, chin - 7), (x + 6, chin - 8)]))
    return out + painted(HAIR, [(x - 2.5, chin - 3), (x + 2.5, chin - 3), (x + 1.5, chin + 1), (x, chin + 3), (x - 1.5, chin + 1)]) + painted(HAIR_LIGHT, line([(x - 1, chin - 2), (x - 1, chin)]))


def beard_side(x, chin):
    out = painted(HAIR, line([(x - 11, chin - 7), (x - 7, chin - 7), (x - 4, chin - 6)]), line([(x - 12, chin - 8), (x - 11, chin - 7)]))
    return out + painted(HAIR, [(x - 9, chin - 3), (x - 5, chin - 3), (x - 6, chin + 1), (x - 10, chin + 3)])


def hat(x, chin, way):
    """A wide hat with its brim turned up at one side, and a plume that goes back. `way` is -1 for a face to the left."""
    y = chin - HEAD + 8
    plume = curve([(x + 7, y - 7), (x + 15, y - 17), (x + 27, y - 16), (x + 34, y - 5)] if way else [(x + 8, y - 7), (x + 15, y - 16), (x + 25, y - 14), (x + 30, y - 3)], 7)
    wide = [1.2 + 3.4 * math.sin(math.pi * min(at / (len(plume) - 1) * 0.9 + 0.1, 1)) for at in range(len(plume))]
    feather = painted(WINE, ribbon(plume, wide))
    barbs = painted(WINE_LIGHT, ribbon([(px, py - 1) for px, py in plume[2:-3]], [0.35 * each for each in wide[2:-3]])) + painted(WINE_DARK, line(plume[1:-1]))
    out = layer("plume", shaded(feather, barbs), EDGE)
    crown = curve([(x - 11, y), (x - 10.5, y - 9), (x - 6, y - 14), (x + 3, y - 14.5), (x + 9, y - 11), (x + 11.5, y)], 4)
    lines = painted(BLACK_DARK, [(x + 3, y - 16), (x + 13, y - 12), (x + 13, y + 1), (x + 5, y + 1)]) + painted(BLACK_LIGHT, line([(x - 7, y - 11), (x - 1, y - 13)]))
    lines += painted(GOLD, ribbon([(x - 12, y - 2.5), (x, y - 1.5), (x + 12, y - 2.5)], (1.1, 1.1)))
    out += layer("crown of the hat", shaded(painted(BLACK, crown), lines), EDGE)
    low = 2 if way else 0
    brim = curve([(x - 22 - low, y + 1), (x - 12, y - 2.5), (x + 2, y - 1.5), (x + 15, y - 4), (x + 22, y - 6), (x + 18, y + 1.5), (x + 4, y + 4.5), (x - 12, y + 4.5), (x - 22 - low, y + 1)], 4)
    return out + layer("brim of the hat", shaded(painted(BLACK, brim), painted(BLACK_LIGHT, line([(x - 19, y + 1), (x - 10, y - 1), (x + 3, y)])) + painted(BLACK_DARK, line([(x - 14, y + 4), (x + 5, y + 4), (x + 17, y + 1)]))), EDGE)


def cape(path, folds, light):
    """A short cape from its outline. `folds` are its dark lines, and `light` are its light ones."""
    return layer("cape", shaded(painted(WINE, path), painted(WINE_DARK, *[ribbon(each, (0.6, 2.2)) for each in folds]) + painted(WINE_LIGHT, *light)), EDGE)


def sheathed(hip, angle, long):
    """The rapier at the hip: its scabbard, its cross and its cup."""
    def at(along, aside=0.0):
        return hip[0] + along * math.cos(angle) - aside * math.sin(angle), hip[1] + along * math.sin(angle) + aside * math.cos(angle)

    case = layer("scabbard", shaded(painted(LEATHER_DARK, ribbon([at(0), at(long)], (2.0, 1.2))), painted(LEATHER, line([at(2, -0.6), at(long - 2, -0.5)])) + painted(GOLD, ribbon([at(long - 6), at(long)], (1.3, 1.0)))), EDGE)
    grip = painted(figure.GRIP, ribbon([at(-13), at(-2)], (1.4, 1.4))) + painted(STEEL, ellipse(*at(-14), 2.3, 2.3, 12), ribbon([at(-1, -9), at(-1, 9)], (1.0, 1.0)), curve([at(0, -5.5), at(-3.5, -4), at(-4.5, 0), at(-3.5, 4), at(0, 5.5)], 3))
    return case + layer("hilt at the hip", grip + painted(STEEL_LIGHT, line([at(-3, -3), at(-4, 0)])) + painted(STEEL_DARK, line([at(-3, 2), at(-1, 4)])), EDGE)


def standing(x, ground, back=False):
    top, hip, chin = ground - SHOULDER_HIGH, ground - HIP_HIGH, ground - TALL + HEAD
    # the cape is on his left shoulder, which is at the right from the front and at the left from the back
    side = -1 if back else 1
    out = []
    if not back:
        out += cape(curve([(x + 2, top - 6), (x + 24, top - 1), (x + 36, top + 22), (x + 41, top + 58), (x + 39, hip + 24), (x + 24, hip + 27), (x + 8, hip + 20)], 4),
                    [[(x + 27, top + 14), (x + 33, hip + 20)], [(x + 34, top + 30), (x + 38, hip + 18)]], [line([(x + 30, top + 14), (x + 37, top + 50), (x + 36, hip + 20)])])
        out += sheathed((x + 24, hip - 9), 1.25, RAPIER * 0.82)
    for leg_side in (-1, 1):
        out += boot_and_hose((x + leg_side * HIPS, hip), (x + leg_side * (HIPS + 3), ground - ANKLE), -leg_side, 0)
    out += neck(x, chin) + doublet(x, ground, back)
    for arm_side in (-1, 1):
        shoulder, wrist = (x + arm_side * (SHOULDERS - 1), top + 5), (x + arm_side * (SHOULDERS + 9), top + 5 + UPPER_ARM + FOREARM - 3.2)
        out += hand("hand", wrist, thumb=0 if back else arm_side) + sleeve(shoulder, wrist, -arm_side)
    if back:
        out += sheathed((x - 22, hip - 9), math.pi - 1.25, RAPIER * 0.82)
        out += cape(curve([(x - 27, top + 1), (x - 8, top - 6), (x + 10, top - 4), (x + 17, top + 14), (x + 15, hip), (x + 11, hip + 24), (x - 12, hip + 29), (x - 38, hip + 24), (x - 40, top + 50), (x - 36, top + 18)], 4),
                    [[(x - 22, top + 8), (x - 29, hip + 24)], [(x - 9, top + 4), (x - 14, hip + 27)], [(x + 4, top + 6), (x + 2, hip + 25)]], [line([(x - 16, top + 6), (x - 22, hip + 22)]), line([(x - 3, top + 5), (x - 6, hip + 25)])])
    else:
        # the cord of the cape goes over the chest
        out += painted(GOLD, line([(x + 21, top - 1), (x + 4, top + 5), (x - 14, top + 1)]))
    out += ruff(x, chin) + head_front(x, chin, back)
    return out + (moved(hat(x, chin, 0), lambda px, py: (2 * x - px, py)) if back else beard_front(x, chin) + hat(x, chin, 0))


def profile(x, ground):
    """The left side, where the cape and the rapier hang."""
    top, hip, chin = ground - SHOULDER_HIGH, ground - HIP_HIGH, ground - TALL + HEAD
    out = []
    for across in (4, 0):
        out += boot_and_hose((x + across, hip), (x + across + 1, ground - ANKLE), 1, -1)
    skirt = [(x - 9, hip - 15), (x + 8, hip - 15), (x + 13.5, hip + 2), (x + 13, hip + 6), (x - 11, hip + 7), (x - 11.5, hip)]
    out += neck(x + 0.5, chin) + layer("skirt of the doublet", shaded(painted(GREEN, skirt), painted(GREEN_DARK, [(x + 2, hip - 16), (x + 15, hip - 16), (x + 15, hip + 8), (x + 3, hip + 8)])
                                                                  + painted(GOLD, line([(x - 11, hip + 5), (x + 13, hip + 4)]), line([(x - 3, hip - 14), (x - 4, hip + 6)]))), EDGE)
    body = curve([(x - 2, top - 8), (x - 8, top), (x - 13, top + 13), (x - 13, top + 26), (x - 11, top + 37), (x - 9, hip - 13), (x + 8, hip - 14), (x + 8, top + 30), (x + 11.5, top + 14), (x + 10, top + 2), (x + 5, top - 7)], 4)
    lines = painted(GREEN_DARK, [(x + 3, top - 7), (x + 15, top), (x + 15, hip), (x + 2, hip), (x + 2, top + 28)]) + painted(GREEN_LIGHT, line([(x - 10, top + 8), (x - 11, top + 24)])) + painted(GOLD_DARK, line([(x - 4, top), (x - 6, hip - 14)]))
    out += layer("doublet", shaded(painted(GREEN, body), lines), EDGE)
    out += layer("belt", painted(LEATHER, [(x - 10.5, hip - 17), (x + 8.5, hip - 18), (x + 8.5, hip - 13.5), (x - 10.5, hip - 12)]), EDGE)
    out += sheathed((x - 3, hip - 9), 0.95, RAPIER * 0.9)
    out += cape(curve([(x - 4, top - 5), (x + 8, top - 6), (x + 17, top + 12), (x + 24, top + 46), (x + 29, hip + 22), (x + 15, hip + 28), (x + 5, hip + 22), (x + 7, top + 40), (x + 2, top + 14)], 4),
                [[(x + 10, top + 8), (x + 16, hip + 26)], [(x + 16, top + 22), (x + 25, hip + 22)]], [line([(x + 7, top + 4), (x + 11, hip + 20)])])
    wrist = (x - 7, top + 5 + UPPER_ARM + FOREARM - 6)
    out += hand("hand", wrist, 1.72) + sleeve((x + 0.5, top + 5), wrist, -1)
    return out + ruff(x, chin, 12.5) + head_side(x + 0.5, chin) + beard_side(x + 0.5, chin) + hat(x + 1, chin, -1)


def guard(x, ground):
    """The guard. He stands side-on, with the rapier forward to parry, and the dirk beside the chest to wound."""
    hip, top = ground - HIP_HIGH + 8, ground - SHOULDER_HIGH + 9
    chin, lean = top - ((TALL - HEAD) - SHOULDER_HIGH), 2
    out = cape(curve([(x + 2, top - 5), (x + 24, top), (x + 42, top + 18), (x + 58, top + 46), (x + 62, top + 66), (x + 48, top + 66), (x + 40, top + 76), (x + 26, top + 70), (x + 14, top + 60)], 4),
               [[(x + 26, top + 10), (x + 46, top + 66)], [(x + 34, top + 18), (x + 57, top + 62)], [(x + 20, top + 16), (x + 30, top + 68)]], [line([(x + 30, top + 12), (x + 52, top + 60)])])
    out += boot_and_hose((x + HIPS, hip), (x + 30, ground - ANKLE), -1, 1, 0.0, False, True) + boot_and_hose((x - HIPS + 1, hip), (x - 30, ground - ANKLE), 1, -1)
    down = top + SHOULDER_HIGH
    out += neck(x + lean, chin) + doublet(x + lean * 0.6, down)
    lead, rear = (x - SHOULDERS + 4, top + 5), (x + SHOULDERS + 1, top + 4)
    wrist, angle = (x - 72, top + 14), math.pi + 0.06
    middle = (wrist[0] + 5.5 * math.cos(angle), wrist[1] + 5.5 * math.sin(angle))
    out += sleeve(lead, wrist, -1) + blade("rapier", middle, angle, RAPIER, True) + grip("rapier hand", wrist, middle, angle, True) + knuckle_bow(middle, angle)
    out += painted(GOLD, line([(x + 22, top - 1), (x + 6, top + 6), (x - 14, top + 2)]))
    out += ruff(x + lean, chin, 12.5) + head_side(x + lean, chin) + beard_side(x + lean, chin) + hat(x + lean + 1, chin, -1)
    dirk_wrist, dirk_angle = (x + 7, top + 25), math.pi + 0.55
    dirk_middle = (dirk_wrist[0] - 5.5, dirk_wrist[1] - 1)
    return out + sleeve(rear, dirk_wrist, -1) + blade("dirk", dirk_middle, dirk_angle, DIRK, False) + grip("dirk hand", dirk_wrist, dirk_middle, dirk_angle, False)


def dressed():
    wide, high, ground = 740, 260, 236
    out = ["; duelist_dressed: drawn by rpx", "new-sprite %d %d" % (wide, high), "contour"] + painted("cdc7c0", [(0, 0), (wide, 0), (wide, high), (0, high)])
    for x in (70, 185, 325, 610):
        out += painted("97908b", ellipse(x, ground + 1, 56 if x == 610 else 34, 5, 28))
    return out + standing(70, ground) + profile(185, ground) + standing(325, ground, True) + guard(610, ground)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    written(sys.argv[1], dressed())

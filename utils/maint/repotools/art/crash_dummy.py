# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the sheet of the crash test dummy: crash_dummy.py <out.macro>

The dummy shows which way each part of a body looks. Each limb has a white stripe on its front and a black one on its
back. Red marks his right limbs, and blue marks his left ones. A knee has its cap on the front, and an elbow on the back.

Each part is on the joints of `warrior_body.skeleton`, and thus the sheet needs no pose. Each layer has the name of one
part, and `reddo rig` puts it on its bone by `--on`. The side looks to the left.
"""

import math
import sys

from macro_layers import ellipse, painted, ribbon, written

INK, PAPER, GRID = "15161c", "cfd3d6", "b4babf"
SKIN, SKIN_LIGHT, SKIN_DARK = "e8b23c", "ffd76a", "b07a22"
WHITE, BLACK, JOINT, JOINT_LIGHT = "f4f4ee", "23242c", "5b6070", "8a90a2"
RED = ("d8452e", "ff7a5c", "96261c")
BLUE = ("2f76d2", "6caaf5", "1d4b93")
GROUND = 273
PLACES = {"front": 120, "side": 300, "back": 480}
# the joints of warrior_body.skeleton from the front, from the ground under his middle. The first one is the high one
ARM = ((22.1, -154.2), (36.3, -120.6), (32.1, -92.3))
LEG = ((10.2, -103.9), (12.4, -55.9), (13.2, -7.7))


def target(x, y, size, wide=1.0):
    """The marker of a crash test: a disc of four quarters. `wide` makes it narrow where it looks to a side."""
    out = painted(INK, ellipse(x, y, (size + 1.2) * wide + 0.3, size + 1.2)) + painted(SKIN_LIGHT, ellipse(x, y, size * wide, size))
    for first in (0, 2):
        turns = [math.pi / 2 * (first + step / 6) for step in range(7)]
        out += painted(BLACK, [(x, y)] + [(x + size * wide * math.cos(turn), y + size * math.sin(turn)) for turn in turns])
    return out


def between(one, two, part):
    return one[0] + (two[0] - one[0]) * part, one[1] + (two[1] - one[1]) * part


def tube(one, two, widths, tones, view):
    """A part of a limb: its tube, with the stripe of the side that the view shows."""
    base, light, dark = tones
    points = [between(one, two, step / 6) for step in range(7)]
    sizes = [widths[0] + (widths[1] - widths[0]) * step / 6 + 1.1 * math.sin(math.pi * step / 6) for step in range(7)]
    out = painted(base, ribbon(points, sizes))

    def stripe(tone, place, size):
        return painted(tone, ribbon([(x + place * wide, y) for (x, y), wide in zip(points, sizes)][1:6], [size] * 5))

    if view == "side":
        # the front of him is to the left
        return out + stripe(light, -0.2, 1.2) + stripe(WHITE, -0.72, 1.4) + stripe(BLACK, 0.74, 1.4)
    out += stripe(light, -0.62, 1.0) + stripe(dark, 0.7, 1.2)
    return out + stripe(WHITE if view == "front" else BLACK, 0.0, 1.7)


def ball(x, y, size):
    return painted(JOINT, ellipse(x, y, size, size)) + painted(JOINT_LIGHT, ellipse(x - size * 0.3, y - size * 0.3, size * 0.4, size * 0.4, 12))


def put(name, view, lines, x):
    """A layer at the place of its view."""
    out = ['new-layer "%s: %s"' % (view, name)]
    for each in lines:
        words = each.split()
        if words[0] == "use-tool":
            numbers = [int(word) for word in words[1:]]
            each = "use-tool " + " ".join("%d %d" % (a + x, b + GROUND) for a, b in zip(numbers[::2], numbers[1::2]))
        out.append(each)
    return out + ["outline " + INK]


def limbs(view, side):
    """The parts of the arm and of the leg on one side of the page. `side` is -1 for the left side of the page."""
    # the left side of the page from the front is his right side
    his = "right" if (side < 0) == (view != "back") else "left"
    flat = 0.0 if view == "side" else side
    arm = [(x * flat, y) for x, y in ARM]
    leg = [(x * flat, y) for x, y in LEG]
    if view == "side":
        his = "left" if side > 0 else "right"
    tones = RED if his == "right" else BLUE
    parts = {}
    parts["upper arm"] = ball(*arm[0], 6.2) + tube(between(arm[0], arm[1], 0.1), arm[1], (5.4, 4.6), tones, view)
    parts["forearm"] = ball(*arm[1], 4.8) + tube(between(arm[1], arm[2], 0.14), arm[2], (4.6, 3.4), tones, view)
    parts["thigh"] = ball(*leg[0], 7.4) + tube(between(leg[0], leg[1], 0.1), leg[1], (8.2, 6.0), tones, view)
    parts["shin"] = ball(*leg[1], 6.0) + tube(between(leg[1], leg[2], 0.12), leg[2], (6.0, 4.2), tones, view)
    (ex, ey), (kx, ky), (hx, hy), (ax, ay) = arm[1], leg[1], arm[2], leg[2]
    if view == "front":
        parts["shin"] += painted(WHITE, ellipse(kx, ky, 4.6, 5.2)) + target(kx, ky, 2.6)
    elif view == "back":
        parts["forearm"] += painted(BLACK, ellipse(ex, ey, 3.4, 4.0)) + painted(SKIN_LIGHT, ellipse(ex, ey, 1.4, 1.6, 12))
        parts["shin"] += painted(BLACK, ribbon([(kx - 4, ky), (kx + 4, ky)], (1.0, 1.0)))
    else:
        parts["shin"] += painted(WHITE, ellipse(kx - 4.6, ky, 2.4, 5.0)) + target(kx, ky, 2.6)
        parts["forearm"] += painted(BLACK, ellipse(ex + 4.0, ey, 1.8, 3.8))
    # the hand has its thumb to the front
    hand = ball(hx, hy, 3.4) + painted(SKIN, [(hx - 4, hy + 2), (hx + 4, hy + 2), (hx + 4.4, hy + 9), (hx + 2.6, hy + 15), (hx - 2.6, hy + 15), (hx - 4.4, hy + 9)])
    thumb = -4.6 if view == "side" else -flat * 4.6
    hand += painted(SKIN_LIGHT if view != "back" else SKIN_DARK, ribbon([(hx + thumb * 0.7, hy + 4), (hx + thumb * 1.3, hy + 10)], (1.7, 1.3)))
    hand += painted(SKIN_DARK, *[ribbon([(hx + place, hy + 10), (hx + place, hy + 14)], (0.3, 0.3)) for place in (-1.4, 1.4)])
    parts["hand"] = hand
    if view == "side":
        foot = painted(BLACK, [(ax + 6, ay - 1), (ax - 3, ay - 2), (ax - 15, ay + 3), (ax - 17, ay + 7.6), (ax + 6.5, ay + 7.6)]) + painted(WHITE, [(ax - 11, ay + 2), (ax - 16, ay + 4.4), (ax - 17, ay + 7.0), (ax - 11, ay + 7.0)])
    else:
        foot = painted(BLACK, [(ax - 4.6, ay - 1), (ax + 4.6, ay - 1), (ax + 6.2, ay + 7.6), (ax - 6.2, ay + 7.6)])
        foot += painted(WHITE, [(ax - 5, ay + 3), (ax + 5, ay + 3), (ax + 6, ay + 7.0), (ax - 6, ay + 7.0)]) if view == "front" else painted(JOINT, ellipse(ax, ay + 3, 2.6, 2.6, 12))
    parts["foot"] = foot
    return {"%s %s" % (his, name): lines for name, lines in parts.items()}


def trunk(view):
    """The chest with its front plate or its spine, and the hips."""
    if view == "side":
        chest = painted(SKIN, [(-8, -163), (4, -164), (10, -156), (11, -140), (8, -124), (7, -112), (-6, -112), (-10, -124), (-14, -142), (-13, -154)])
        chest += painted(WHITE, [(-10, -160), (-7, -161), (-9, -142), (-6, -114), (-8, -114), (-11, -126), (-14, -142), (-13, -154)])
        chest += painted(BLACK, [(5, -162), (10, -156), (11, -140), (8, -124), (7, -113), (4, -113), (5, -126), (7, -142), (6, -154)]) + target(-1, -136, 4.4)
        hips = painted(JOINT, [(-8, -114), (8, -114), (10, -104), (7, -96), (-7, -96), (-9, -104)]) + painted(WHITE, [(-8, -113), (-6, -113), (-6, -98), (-8, -99), (-9, -104)]) + painted(BLACK, [(8, -113), (6, -113), (6, -98), (8, -98), (10, -104)])
        return hips, chest
    half = [(-7, -164), (-20, -161), (-22, -150), (-18, -134), (-13, -120), (-12, -112)]
    chest = painted(SKIN, half + [(-x, y) for x, y in half][::-1])
    chest += painted(SKIN_DARK, [(20, -160), (22, -150), (18, -134), (13, -120), (12, -112), (9, -112), (11, -122), (15, -136), (18, -150)])
    hips_half = [(-12, -114), (-15, -106), (-13, -97), (-4, -94)]
    hips = painted(JOINT, hips_half + [(-x, y) for x, y in hips_half][::-1]) + painted(JOINT_LIGHT, [(-12, -113), (-14, -106), (-11, -106), (-9, -113)])
    if view == "front":
        chest += painted(WHITE, [(-12, -157), (12, -157), (10, -136), (6, -126), (-6, -126), (-10, -136)]) + target(0, -145, 7.6)
        chest += painted(SKIN_DARK, *[ribbon([(-8 + step, -122 + 4 * step), (8 - step, -122 + 4 * step)], (0.6, 0.6)) for step in range(3)])
        hips += painted(WHITE, [(-5, -110), (5, -110), (3, -99), (-3, -99)])
    else:
        chest += painted(BLACK, [(-3, -163), (3, -163), (3, -113), (-3, -113)], ribbon([(-16, -156), (16, -128)], (1.8, 1.8)), ribbon([(16, -156), (-16, -128)], (1.8, 1.8)))
        chest += painted(JOINT_LIGHT, *[ellipse(0, -158 + 7 * step, 1.6, 1.6, 12) for step in range(7)])
        hips += painted(BLACK, ribbon([(0, -112), (0, -96)], (2.2, 2.2)))
    return hips, chest


def head(view):
    neck = painted(JOINT, [(-5, -176), (5, -176), (6, -161), (-6, -161)]) + painted(JOINT_LIGHT, *[ribbon([(-5, -173 + 4 * step), (5, -173 + 4 * step)], (0.5, 0.5)) for step in range(3)])
    if view == "side":
        shape = [(2, -205), (-7, -203), (-12, -196), (-13, -190), (-17, -184), (-13, -182), (-13, -176), (-9, -172), (2, -172), (9, -178), (13, -188), (11, -198)]
        skull = painted(SKIN, shape) + painted(WHITE, [(-7, -202), (-12, -196), (-13, -190), (-17, -184), (-13, -182), (-13, -176), (-9, -173), (-8, -182), (-8, -192)])
        skull += painted(INK, [(-12, -193), (-9, -193), (-9, -189), (-12, -189)], ribbon([(-13, -178), (-9, -178)], (0.5, 0.5)))
        return neck, skull + painted(BLACK, [(8, -201), (11, -198), (13, -188), (9, -178), (6, -176), (9, -188)]) + target(0, -189, 5.4)
    skull = painted(SKIN, ellipse(0, -189, 12.6, 16.4))
    skull += painted(SKIN_DARK, [(9, -200), (12.4, -189), (9, -178), (5, -174), (8, -183), (9.5, -190)])
    if view == "back":
        return neck, skull + painted(BLACK, ribbon([(0, -205), (0, -174)], (1.6, 1.6))) + target(0, -190, 7.4)
    skull += painted(WHITE, [(-9, -198), (9, -198), (10, -188), (7, -177), (0, -174), (-7, -177), (-10, -188)])
    skull += painted(INK, [(-7, -193), (-3, -193), (-3, -188), (-7, -188)], [(3, -193), (7, -193), (7, -188), (3, -188)], ribbon([(-4, -179), (4, -179)], (0.6, 0.6)))
    return neck, skull + painted(SKIN, [(-1.6, -190), (1.6, -190), (2.8, -182), (-2.8, -182)]) + painted(SKIN_DARK, ribbon([(-2.4, -182), (2.4, -182)], (0.4, 0.4)))


def viewed(view):
    """The layers of a view, from the farthest to the nearest."""
    x = PLACES[view]
    hips, chest = trunk(view)
    neck, skull = head(view)
    one, two = limbs(view, -1), limbs(view, 1)
    low, high = ("foot", "shin", "thigh"), ("upper arm", "forearm", "hand")
    order = []
    if view == "side":
        # his right limbs are on the far side
        order += [(name, one[name]) for part in high + low for name in one if name.endswith(" " + part)]
        order += [(name, two[name]) for part in low for name in two if name.endswith(" " + part)]
    else:
        order += [(name, group[name]) for group in (one, two) for part in low for name in group if name.endswith(" " + part)]
    order += [("hips", hips), ("neck", neck), ("chest", chest), ("head", skull)]
    for group in (two,) if view == "side" else (one, two):
        order += [(name, group[name]) for part in high for name in group if name.endswith(" " + part)]
    out = []
    for name, lines in order:
        out += put(name, view, lines, x)
    return out


def sheet():
    out = ["; crash_dummy: drawn by rpx", "new-sprite 600 300", "contour", "new-layer paper"]
    out += painted(PAPER, [(0, 0), (599, 0), (599, 299), (0, 299)])
    out += painted(GRID, *[[(0, GROUND - 20 * step), (599, GROUND - 20 * step)] for step in range(13)])
    return out + viewed("front") + viewed("side") + viewed("back")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    written(sys.argv[1], sheet())

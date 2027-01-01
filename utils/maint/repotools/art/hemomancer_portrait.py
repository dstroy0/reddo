# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the portrait of the hemomancer: hemomancer_portrait.py <out.macro>

The body comes from the macros of wizard 5 and wizard 2. All the other parts are new.
"""

import os
import random
import sys

import hemomancer_arms as arms
import hemomancer_hands as hands
import hemomancer_parts as parts
from macro_layers import (color, curve, ellipse, layer, layers_of, line, moved, painted, recolored, shift, stroke, written)

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", "..", ".."))
SOURCES = os.path.join(os.path.dirname(os.path.abspath(__file__)), "wizard_sources")

GROUND = 214
# the staff and the blood of wizard 5 come nearer to the body, to the hands of the shorter arms
STAFF_IN, BLOOD_IN = shift(-12, 0), shift(13, 3)


def arch(middle, half, top, bottom):
    """A window with a pointed top."""
    spring = top + 1.5 * half
    right = curve([(middle, top), (middle + 0.62 * half, top + 0.55 * half), (middle + half, spring)], 6)
    left = [(2 * middle - x, y) for x, y in right][::-1]
    return right + [(middle + half, bottom), (middle - half, bottom)] + left


def window(middle, half, top, bottom):
    lines = painted("14161c", arch(middle, half + 4, top - 6, bottom + 4))
    lines += painted("474c59", arch(middle, half + 2, top - 3, bottom + 2))
    lines += painted("7d8795", arch(middle, half, top, bottom))
    lines += painted("9ca7b4", arch(middle - 2, half - 4, top + 8, bottom - 26))
    lines += painted("b9c3cd", arch(middle - 3, half - 8, top + 18, bottom - 54))
    lines += painted("1b1e26", line([(middle, top), (middle, bottom)]), line([(middle + 1, top + 1), (middle + 1, bottom)]))
    for down in range(int(top + 1.5 * half), bottom, 19):
        lines += painted("1b1e26", line([(middle - half, down), (middle + half, down)]))
    return lines + painted("2c303a", [(middle - half - 6, bottom + 3), (middle + half + 6, bottom + 3),
                                      (middle + half + 6, bottom + 7), (middle - half - 6, bottom + 7)])


def column(middle):
    shaft = [(middle - 7, 14), (middle + 7, 14), (middle + 7, GROUND), (middle - 7, GROUND)]
    lines = painted("20232c", shaft)
    lines += painted("3a3f4c", [(middle - 6, 14), (middle - 2, 14), (middle - 2, GROUND), (middle - 6, GROUND)])
    lines += painted("525968", line([(middle - 5, 16), (middle - 5, GROUND)]))
    lines += painted("14161c", line([(middle + 3, 16), (middle + 3, GROUND)]))
    for top, bottom, wide in ((4, 9, 12), (9, 14, 9), (GROUND - 9, GROUND - 4, 9), (GROUND - 4, GROUND + 3, 12)):
        lines += painted("343945", [(middle - wide, top), (middle + wide, top), (middle + wide, bottom), (middle - wide, bottom)])
        lines += painted("565d6c", line([(middle - wide, top), (middle + wide, top)]))
        lines += painted("14161c", line([(middle - wide, bottom), (middle + wide, bottom)]))
    return lines


def hall():
    chance = random.Random(10)
    lines = ["gradient", "dither-bayer-4", "gradient-linear"] + color("12141a") + ["background-color 3b404d"]
    lines += ["use-tool 128 0 128 %d" % GROUND, "contour"]
    # a few stones of the wall show
    for _ in range(46):
        x, y = chance.randrange(0, 250), 16 * chance.randrange(1, 13)
        wide = chance.randrange(7, 15)
        lines += painted(chance.choice(("20232c", "434957")), line([(x, y), (x + wide, y)]))
        lines += painted("20232c", line([(x + wide, y), (x + wide, y + 7)]))
    for middle in (28, 232):
        lines += window(middle, 15, 24, 168)
    for middle in (58, 176):
        lines += column(middle)
    # the floor has slabs that go to one point
    lines += painted("1c1f26", [(-2, GROUND), (258, GROUND), (258, 258), (-2, 258)])
    lines += painted("3d4350", line([(0, GROUND), (255, GROUND)]))
    for down in (219, 227, 239, 254):
        lines += painted("111318", line([(0, down), (255, down)]))
    for foot in range(-420, 680, 44):
        lines += painted("111318", line([(128 + (foot - 128) * 0.42, GROUND + 1), (foot, 256)]))
    # the light of the windows on the floor
    for left, right, low_left, low_right in ((20, 46, 2, 44), (214, 240, 214, 252)):
        lines += painted("2c313b", [(left, 220), (right, 220), (low_right, 238), (low_left, 238)])
        lines += painted("111318", line([(left, 227), (low_right, 227)]))
    lines += painted("0c0d11", ellipse(124, 241, 74, 9, 36))
    return lines


WIZARD = layers_of(os.path.join(SOURCES, "5_necromancer_portrait.macro"))
CLOAK = dict(layers_of(os.path.join(SOURCES, "2_pyromancer_portrait.macro")))["cloak"]


def body_layer(name):
    """Each layer of wizard 5 with this name, in the colors of the hemomancer."""
    out = []
    for each, lines in WIZARD:
        if each == name:
            out += layer(name, recolored(lines, parts.NEW_COLORS))
    return out


def staff_shaft():
    return moved(body_layer("staff"), STAFF_IN)


def portrait(still=False):
    """The portrait. With `still`, the parts that move are not there."""
    lines = ["; 10_hemomancer: drawn by rpx", "new-sprite 256 256", "contour"] + hall()
    lines += layer("cloak", recolored(CLOAK, parts.NEW_COLORS, parts.FLAMES))
    for name in ("robe", "trim of the opening"):
        lines += body_layer(name)
    lines += arms.other_arm(hands.open_hand()) + moved(body_layer("light of the spell"), BLOOD_IN)
    lines += parts.cut_of_hand() if still else parts.spell()
    lines += moved(body_layer("light of the staff"), STAFF_IN)
    lines += arms.front_arm(hands.front_palm() + ([] if still else staff_shaft() + hands.front_fingers()))
    lines += parts.collar_back() + body_layer("mantle") + parts.neck() + parts.lapels() + parts.head()
    # the glass is in front of the collar
    return lines if still else lines + parts.vessel() + parts.drips()


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    written(sys.argv[1], portrait())

# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The hands of the hemomancer: one round the staff, and one open.

The front view and the back view have the places of the portrait, where the middle of the staff is at x 186.5. The side
view has those of the character sheet, where it is at x 342. From the front, the palm is behind the staff, and the
fingers come round the staff to the front. From the back and from the side, the back of the hand is over the staff.
"""

from hemomancer_parts import EDGE, SKIN, SKIN_DARK, SKIN_DEEP, SKIN_LIGHT
from macro_layers import curve, layer, line, painted, ribbon, shaded

NAIL = "f8ece6"


def front_palm():
    """The wrist and the palm, which are behind the staff."""
    palm = [(168, 134), (177, 133), (181, 131), (190, 131), (193, 133), (193, 143), (189, 145), (181, 145), (177, 142), (168, 141)]
    lines = painted(SKIN_DARK, [(168, 139), (177, 140), (181, 142), (193, 142), (193, 146), (180, 146), (168, 142)])
    lines += painted(SKIN_LIGHT, line([(172, 135), (177, 135)])) + painted(SKIN_DARK, line([(181, 134), (181, 141)]))
    return layer("palm", shaded(painted(SKIN, palm), lines), EDGE)


def front_fingers():
    """The thumb and the fingers over the staff. The fingers come round its outer edge, and the thumb round its inner edge."""
    path = curve([(179, 138), (179.5, 134), (182.5, 130.5), (187, 129.5)], 5)
    lines = painted(SKIN_LIGHT, line([(180, 131), (183, 129)])) + painted(NAIL, line([(186, 129), (187, 129)])) + painted(SKIN_DARK, line([(181, 136), (182, 133), (186, 131)]))
    thumb = layer("thumb", shaded(painted(SKIN, ribbon(path, (1.5, 1.3))), lines), EDGE)
    # no edge is between the thumb and the palm
    thumb += painted(SKIN, line([(177, 136), (177, 138)]), line([(178, 138), (180, 138)]), line([(178, 139), (180, 139)]), line([(181, 137), (181, 138)]))
    shape = [(185, 132), (193, 132), (195, 133), (196, 135), (196, 140), (195, 142), (193, 143), (186, 143), (184, 141), (184, 133)]
    lines = []
    for top, end in ((132, 184), (135, 184), (138, 184), (141, 185)):
        lines += painted(SKIN_LIGHT, line([(188, top), (193, top)])) + painted(NAIL, [(end + 1, top), (end + 1, top + 1)])
        lines += painted(SKIN_DARK, line([(195, top), (196, top + 1)]))
    lines += painted(SKIN_DEEP, *[line([(183, y), (196, y)]) for y in (134, 137, 140)])
    return thumb + layer("fingers", shaded(painted(SKIN, shape), lines), EDGE)


def back_hand(start=168):
    """The back of the hand over the staff, before the mirror of the view from the back. The fingers go round the outer edge."""
    wrist = painted(SKIN, [(start, 134), (180, 133), (180, 142), (start, 141)])
    wrist += painted(SKIN_DARK, [(start, 139), (180, 140), (180, 142), (start, 141)])
    base = painted(SKIN, [(178, 134), (180, 132), (192, 132), (194, 133), (195, 135), (195, 141), (193, 144), (181, 144), (178, 142)])
    lines = painted(SKIN_DARK, [(178, 141), (184, 142), (192, 142), (192, 145), (179, 145)])
    for top in (132, 135, 138):
        lines += painted(SKIN_LIGHT, line([(185, top + 1), (191, top + 1)])) + painted(SKIN_DEEP, line([(184, top + 2), (195, top + 2)]))
    lines += painted(SKIN_LIGHT, [(182, 134)], [(182, 137)], [(182, 140)])
    hand = layer("wrist", wrist, EDGE) + layer("hand", shaded(base, lines), EDGE)
    # no edge is between the wrist and the palm
    return hand + painted(SKIN, *[line([(x, 135), (x, 138)]) for x in (176, 177, 178)]) + \
        painted(SKIN_DARK, *[line([(x, 139), (x, 141)]) for x in (176, 177, 178)])


def side_thumb():
    """The thumb goes round the far side of the staff. From the outer side of the hand, its knuckle alone shows."""
    path = curve([(349, 167), (349, 165), (346, 164), (343, 164)], 5)
    return layer("thumb", shaded(painted(SKIN, ribbon(path, (1.3, 1.2))), painted(SKIN_LIGHT, [(349, 164)])), EDGE)


def side_hand():
    """The back of the hand. The fingers go round the front edge of the staff and out of sight."""
    wrist = painted(SKIN, [(348, 166), (361, 166), (361, 173), (348, 174)]) + painted(SKIN_DARK, [(348, 172), (361, 171), (361, 173), (348, 174)])
    shape = curve([(350, 166), (345, 165), (339, 165), (336, 166), (335, 169), (335, 174), (337, 177), (342, 178), (347, 176), (350, 174)], 4)
    lines = painted(SKIN_DARK, [(335, 175), (342, 175), (351, 172), (351, 176), (345, 179), (336, 179)])
    lines += painted(SKIN_LIGHT, [(341, 166), (346, 167), (345, 168), (341, 167)], *[line([(336, y), (338, y)]) for y in (166, 169, 172)])
    lines += painted(SKIN_DEEP, *[line([(334, y), (339, y)]) for y in (168, 171, 174)]) + painted(SKIN_DARK, line([(341, 169), (341, 173)]))
    hand = layer("wrist", wrist, EDGE) + layer("hand", shaded(painted(SKIN, shape), lines), EDGE)
    return hand + painted(SKIN, *[line([(x, 167), (x, 171)]) for x in (350, 351, 352)]) + \
        painted(SKIN_DARK, *[line([(x, 172), (x, 173)]) for x in (350, 351, 352)])


def open_hand():
    """The open hand of the other arm, with its palm up and its fingers to the left. The thumb is on its far side."""
    def near(points):
        return [(60 + (x - 47) * 0.8, 135 + (y - 135) * 0.8) for x, y in points]

    thumb = ribbon(curve(near([(55, 136), (53, 131), (50, 127), (47.5, 125)]), 5), (1.9, 1.1))
    out = layer("other thumb", shaded(painted(SKIN, thumb), painted(SKIN_DARK, line(near([(55, 131), (52, 127), (49, 124)])))), EDGE)
    palm = near([(70, 133), (70, 141), (55, 143), (48, 143), (43, 140), (42, 136), (45, 133), (52, 132)])
    fingers = [near(path) for path in ([(46, 134), (40, 132.5), (35, 127.5)], [(45, 136.5), (38, 135.5), (33, 130.5)],
                                       [(45, 139.5), (38, 139), (33.5, 134.5)], [(47, 142), (41, 142), (36.5, 138.5)])]
    lines = painted(SKIN_DARK, near([(70, 139), (70, 144), (48, 145), (42, 142), (43, 140), (50, 140)]))
    for path in fingers:
        lines += painted(SKIN_LIGHT, line([(path[1][0], path[1][1] - 0.6), (path[2][0], path[2][1] - 0.6)]))
    # a line is between each two fingers
    for path, below in zip(fingers, fingers[1:]):
        lines += painted(SKIN_DEEP, line([((a[0] + b[0]) / 2, (a[1] + b[1]) / 2) for a, b in zip(path, below)]))
    shapes = [ribbon(curve(path, 4), (1.6, 1.1)) for path in fingers]
    return out + layer("other hand", shaded(painted(SKIN, palm, *shapes), lines), EDGE)

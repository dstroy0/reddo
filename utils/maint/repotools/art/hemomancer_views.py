# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The head and the collar of the hemomancer from the side and from the back.

The side view has the places of the character sheet. The back view has those of the portrait, before its mirror.
"""

from hemomancer_parts import (BLOOD, BLOOD_LIGHT, BLOOD_WET, BONE, BONE_DARK, CLOTH, CLOTH_DARK, CLOTH_DEEP, CLOTH_LIGHT,
                              EDGE, MIDDLE, RIM, SKIN, SKIN_DARK, SKIN_DEEP, SKIN_LIGHT, ears,
                              head_outline, on_body, round_head)
from macro_layers import both_sides, curve, ellipse, layer, line, mirrored, moved, painted, ribbon, shaded


def side_place(x, y):
    """The place on the body of a point of the strokes of the side view, with the heights of the front view."""
    return 387 + (x - 387) * 0.69, lower(on_body(MIDDLE, y - 32)[1]) + 32


def lower(y):
    """A height on the head in the views that show no whole face. The chin stays, and the top comes down by 3 pixels."""
    return 90 - (90 - y) * 0.93


def back_place(x, y):
    """The place of a point of the head, at its size on the body, in the view from the back."""
    return MIDDLE + (x - MIDDLE) * 0.84, lower(y)


def side_collar_place(x, y):
    return 393 + (x - 393) * 0.9, round_head(MIDDLE, y - 32)[1] + 32


def side_neck():
    shape = [(376, 116), (394, 108), (396, 130), (388, 148), (364, 150), (364, 146), (368, 137), (372, 128)]
    lines = painted(SKIN_DARK, shape) + painted(SKIN_DEEP, [(374, 116), (396, 108), (396, 120), (386, 124), (376, 126)])
    return layer("neck", lines + painted(SKIN, line([(376, 129), (370, 144)])), EDGE)


def side_head():
    """The head that looks to the left. Each part of the face is at its height in the front view."""
    skull = curve([(369, 94), (370, 85), (374, 77), (381, 72), (389, 71), (397, 73), (403, 80), (405, 89), (403, 99), (398, 108)], 5)
    face = [(396, 112), (390, 116), (383, 121), (376, 125), (371, 125), (369, 123), (370, 120), (368, 118), (369, 117), (368, 116),
            (368, 113), (365, 112), (364, 110), (367, 104), (369, 100), (368, 97)]
    shape = skull + face
    lines = painted(SKIN_DARK, shape) + painted(SKIN, [(x - 3, y - 1) for x, y in shape])
    lines += painted(SKIN_LIGHT, curve([(372, 88), (374, 80), (380, 74), (387, 73), (386, 79), (381, 86), (375, 91)], 5))
    # the lines of the forehead, and the veins at the temple
    lines += painted("b0a09c", line([(371, 92), (377, 91)]), line([(371, 88), (375, 88)]))
    lines += painted("a894a0", line([(387, 82), (389, 85), (388, 89)]), line([(389, 85), (392, 87)]))
    # the bone of the cheek has light, and the cheek below it is hollow
    lines += painted(SKIN_LIGHT, [(375, 107), (381, 105), (385, 106), (379, 109)])
    lines += painted(SKIN_DARK, [(379, 111), (388, 107), (387, 113), (381, 120), (378, 118)])
    lines += painted("6c5a60", [(382, 112), (385, 110), (384, 113), (381, 117)])
    # the eye and the brow of the front view
    lines += painted(SKIN_DARK, [(370, 99), (378, 97), (382, 101), (379, 106), (372, 106)])
    lines += painted(SKIN_DEEP, [(371, 100), (379, 100), (380, 103), (373, 104)])
    lines += painted("1a0c12", line([(371, 101), (379, 101)]), line([(372, 102), (378, 102)]))
    lines += painted(BLOOD_LIGHT, line([(372, 101), (374, 101)]), line([(372, 102), (374, 102)])) + painted(BLOOD_WET, [(373, 101)])
    lines += painted("3a2c34", ribbon([(369, 99), (375, 96), (381, 97)], (1.0, 0.6)))
    # the nose is straight, with its light on the ridge
    lines += painted(SKIN_LIGHT, line([(368, 104), (366, 109)])) + painted(SKIN_DEEP, line([(367, 112), (369, 112)]))
    lines += painted("35141e", line([(368, 117), (372, 117), (376, 116)])) + painted(SKIN_DARK, line([(370, 120), (373, 120)]))
    lines += painted(SKIN_LIGHT, line([(371, 122), (373, 123)]))
    # the ear
    lines += painted(SKIN_DARK, ellipse(392, 102, 3.5, 6, 16)) + painted(SKIN_LIGHT, ellipse(391.4, 101.4, 2.6, 5, 14))
    lines += painted(SKIN_DARK, ellipse(392, 102, 1.2, 3, 10))
    lines += painted(RIM, line([(369, 93), (370, 85), (374, 77), (381, 72)]))
    return layer("face", shaded(painted(SKIN, [side_place(x, y) for x, y in shape]), moved(lines, side_place)), EDGE)


def side_collar():
    """The collar stands behind the jaw, as in the front view, and the fold at the throat is in front of it."""
    front = curve([(390, 124), (394, 114), (398, 102), (403, 87), (409, 70)], 6)
    back = curve([(409, 70), (415, 88), (418, 108), (416, 128), (409, 146)], 6)
    lines = painted(CLOTH_DARK, front + back + [(392, 150), (386, 138)])
    lines += painted(CLOTH, curve([(392, 126), (397, 114), (402, 101), (407, 86)], 6) + [(412, 104), (411, 126), (403, 144), (390, 146)])
    lines += painted(CLOTH_LIGHT, line(curve([(397, 138), (403, 120), (407, 100)], 6)))
    lines += painted(CLOTH_DEEP, line(curve([(402, 142), (410, 126), (413, 106)], 6)))
    lines += painted(BONE, ribbon(front, (1.1, 1.1)))
    out = layer("collar", moved(lines, side_collar_place), EDGE)
    fold = [(365, 152), (370, 145), (378, 136), (387, 126), (393, 119), (401, 126), (402, 138), (394, 148), (380, 156), (368, 158)]
    lines = painted(CLOTH, fold) + painted(CLOTH_DARK, [(372, 156), (388, 145), (400, 128), (402, 138), (394, 148), (380, 156)])
    lines += painted(CLOTH_LIGHT, line([(373, 149), (383, 138), (392, 127)]))
    lines += painted(BONE, line([(366, 151), (371, 145), (379, 136), (388, 126), (393, 120)]))
    out += layer("lapels", lines, EDGE)
    clasp = painted(BONE, ellipse(365, 152, 3, 4.5, 14)) + painted(BLOOD, ellipse(364, 152, 1.2, 2, 8)) + painted(BLOOD_WET, [(364, 151)])
    return out + layer("clasp", clasp, EDGE)


def back_head():
    half = curve([(124, 39), (132, 41), (138, 47), (140, 56), (139, 65), (137, 74), (134, 84)], 5) + [(124, 90)]
    skull = both_sides(half, MIDDLE)
    lines = painted(SKIN_DARK, skull) + painted(SKIN, [(x - 3, y - 1) for x, y in skull])
    lines += painted(SKIN_LIGHT, curve([(113, 52), (116, 45), (123, 42), (128, 44), (126, 51), (119, 58), (113, 60)], 5))
    lines += painted(SKIN_DARK, line([(119, 76), (124, 79), (129, 76)]), line([(124, 80), (124, 88)]),
                     [(134, 50), (139, 54), (139, 68), (135, 70), (133, 60)])
    lines += painted("a894a0", line([(114, 62), (117, 66), (116, 71)]), line([(117, 66), (120, 68)]))
    lines += painted(RIM, line([point for point in half if 46 < point[1] < 80]))
    head = shaded(painted(SKIN, [back_place(x, y) for x, y in head_outline([(135, 82), (124, 88)])]),
                  moved(lines, lambda x, y: back_place(*on_body(x, y))))
    return moved(ears(), back_place) + layer("head", head, EDGE)


def back_collar():
    top = curve([(124, 64), (138, 63), (151, 56), (164, 47), (176, 38)], 6)
    half = top + curve([(176, 38), (175, 56), (170, 76), (162, 94), (146, 110), (124, 116)], 6)
    folds = [line(curve([(132, 80), (134, 96), (133, 112)], 5)), line(curve([(146, 73), (149, 90), (144, 108)], 5)),
             line(curve([(159, 61), (161, 78), (154, 99)], 5))]
    edge = ribbon(top, (1.0, 1.0))
    lines = painted(CLOTH, both_sides(half, MIDDLE))
    lines += painted(CLOTH_DARK, [(124, 78), (140, 75), (152, 64), (164, 53), (173, 45), (168, 76), (158, 96), (146, 108), (124, 114)])
    lines += painted(CLOTH_LIGHT, *[mirrored(fold, MIDDLE) for fold in folds]) + painted(CLOTH_DEEP, *folds)
    lines += painted(BONE, mirrored(edge, MIDDLE)) + painted(BONE_DARK, edge)
    lines += painted(RIM, line(curve([(176, 41), (175, 56), (170, 76), (162, 94)], 6)))
    return layer("collar", moved(lines, round_head), EDGE)

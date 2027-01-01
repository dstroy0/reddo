# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The arms of the hemomancer: two bones of a fixed length, and the sleeve on them.

The head is large for the body, and arms from the whole height are too long for it. The body below the head sets the
arms: 136 pixels of height, with 0.186 of it in the upper arm and 0.146 of it in the forearm. The elbow comes from the
shoulder and the wrist, and thus the bones keep their length in each view and in each frame.
"""

import math

from hemomancer_parts import (BONE, BONE_DARK, CLOTH, CLOTH_DARK, CLOTH_DEEP, CLOTH_LIGHT, EDGE, RIM)
from macro_layers import curve, layer, line, painted, ribbon, shaded

BODY = 136
UPPER, FOREARM = 0.186 * BODY, 0.146 * BODY

# the joints in the portrait, and those of the side view on the character sheet
SHOULDER, WRIST = (152, 113), (176, 138)
OTHER_SHOULDER, OTHER_WRIST = (96, 113), (71, 137)
SIDE_SHOULDER, SIDE_WRIST = (389, 145), (353, 169.5)


def elbow_of(shoulder, wrist):
    """The elbow below the line from the shoulder to the wrist. A wrist out of reach takes the shoulder with it."""
    across, down = wrist[0] - shoulder[0], wrist[1] - shoulder[1]
    far = math.hypot(across, down)
    most = UPPER + FOREARM - 0.5
    if far > most:
        shoulder = (wrist[0] - across * most / far, wrist[1] - down * most / far)
        across, down, far = across * most / far, down * most / far, most
    along = (UPPER ** 2 - FOREARM ** 2 + far ** 2) / (2 * far)
    aside = math.sqrt(max(UPPER ** 2 - along ** 2, 0))
    across, down = across / far, down / far
    side = (-down, across) if across > 0 else (down, -across)
    return shoulder, (shoulder[0] + along * across + aside * side[0], shoulder[1] + along * down + aside * side[1])


DROP = 34


def cuff_line(out, wrist):
    """The edge of the cuff, from the top of the wrist to its lowest place."""
    places = ((-1, -6), (-2, 0.3 * DROP), (-4.5, 0.68 * DROP), (-7, DROP))
    return curve([(wrist[0] + across * out, wrist[1] + down) for across, down in places], 5)


def inside(name, shoulder, wrist):
    """The inside of the sleeve, which the hand covers."""
    out = 1 if wrist[0] > elbow_of(shoulder, wrist)[1][0] else -1
    edge = cuff_line(out, wrist)
    open_edge = curve([edge[0], (wrist[0] + 1.5 * out, wrist[1] + 2), (wrist[0] + out, wrist[1] + 0.36 * DROP),
                       (wrist[0] - 3 * out, wrist[1] + 0.75 * DROP), edge[-1]], 5)
    return layer("inside of the " + name, painted(CLOTH_DEEP, open_edge + edge[::-1]), EDGE)


def sleeve(name, shoulder, wrist, lit, drop=DROP):
    """The sleeve on the arm. `lit` is the color of its upper edge, and `drop` is how far the cuff hangs."""
    shoulder, elbow = elbow_of(shoulder, wrist)
    out = 1 if wrist[0] > elbow[0] else -1

    def by(point, across, down):
        """A place beside a joint, where `across` goes away from the body."""
        return point[0] + across * out, point[1] + down

    top, low = by(wrist, -1, -6), by(wrist, -7, drop)
    bend = [(elbow[0] + 8 * math.cos(at * math.pi / 8), elbow[1] + 8 * math.sin(at * math.pi / 8)) for at in range(16)]
    under = curve([low, by(wrist, -12, 0.78 * drop), by(elbow, 2, 17), by(elbow, -6, 5)], 6)
    shapes = (ribbon([shoulder, elbow], (10, 8)), bend, ribbon([elbow, by(wrist, -1, 0)], (8, 6)), [top, by(wrist, -1, 6)] + under + [elbow])
    lines = painted(CLOTH, *shapes)
    # the lower side of each bone is dark, and the cloth that hangs has folds
    lines += painted(CLOTH_DARK, ribbon([by(shoulder, -5, 3), by(elbow, -4, 1)], (4, 4)))
    lines += painted(CLOTH_DARK, [by(elbow, -7, 3), by(elbow, 2, 6), by(wrist, -4, 7)] + under)
    for at, foot in ((0.3, 0.45), (0.7, 0.85)):
        start = (elbow[0] + (wrist[0] - elbow[0]) * at, elbow[1] + (wrist[1] - elbow[1]) * at + 6)
        end = (elbow[0] + (low[0] - elbow[0]) * foot, elbow[1] + 14 + (low[1] - elbow[1] - 17) * foot)
        lines += painted(CLOTH, ribbon([start, end], (1.8, 0.6))) + painted(CLOTH_DEEP, line([(start[0] - 2 * out, start[1] + 2), (end[0] - 2 * out, end[1])]))
    # the folds in the bend of the elbow
    crook = by(elbow, 4, -7)
    lines += painted(CLOTH_DEEP, line([crook, by(crook, -7, 3)]), line([crook, by(crook, -4, 8)]))
    # light on the upper arm and along the forearm
    lines += painted(CLOTH_LIGHT, ribbon([by(shoulder, 6, 1), by(elbow, 4, -9)], (1.3, 0.8)), ribbon([by(elbow, 6, -5), by(wrist, -5, -3)], (1.3, 0.9)))
    if lit != CLOTH_LIGHT:
        lines += painted(lit, line([by(elbow, 5, -8), by(wrist, -4, -6)]))
    trim = cuff_line(out, wrist)
    lines += painted(BONE_DARK, ribbon([(x - out, y) for x, y in trim], (1.7, 1.1))) + painted(BONE, ribbon(trim, (1.4, 0.9)))
    return layer(name, shaded(painted(CLOTH, *shapes), lines), EDGE)


def arm(name, shoulder, wrist, lit, hand):
    """The inside of the sleeve, the hand in it, and the sleeve over the hand."""
    return inside(name, shoulder, wrist) + hand + sleeve(name, shoulder, wrist, lit)


def front_arm(hand, down=0, wrist_down=0):
    """The arm at the staff, with its shoulder and its wrist moved down."""
    return arm("sleeve", (SHOULDER[0], SHOULDER[1] + down), (WRIST[0], WRIST[1] + wrist_down), RIM, hand)


def other_arm(hand, down=0, wrist_down=0):
    return arm("other sleeve", (OTHER_SHOULDER[0], OTHER_SHOULDER[1] + down), (OTHER_WRIST[0], OTHER_WRIST[1] + wrist_down), CLOTH_LIGHT, hand)


def side_arm(hand, shoulder=SIDE_SHOULDER, wrist=SIDE_WRIST):
    return arm("sleeve", shoulder, wrist, RIM, hand)

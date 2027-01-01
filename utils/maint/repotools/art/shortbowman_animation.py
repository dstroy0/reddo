# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the moves of the shortbowman: shortbowman_animation.py <out.macro>

The moves are a guard, a walk, three quick shots, and a retreat in which he steps back and shoots.
"""

import math
import sys

from archer_moves import ARCHER, Kit, drawn
from duelist_animation import frames_macro
from duelist_figure import head_side, neck
from hero_moves import breath, dip, steps
from hero_parts import LEATHER, arm, coat_side, leg
from macro_layers import written
from shortbowman_dressed import DARK, FEATHER, GOLD, HORN, LIMB, TEAL, hat, moustache, quiver, sash, skin
from thrown_arm import Arm
from walk_frames import LEAN, walk

WIDE, HIGH, GROUND, MIDDLE = 430, 292, 276, 244


def pose(base=None, **changes):
    return dict(base or ARCHER, **changes)


def torso(body):
    x, top, hip = body.x, body.top, body.hip
    return body.upper(skin(neck(x + 0.5, body.chin)) + coat_side(x, top, hip, TEAL, 44, belt=None, name="long coat") + sash(x, hip, True))


def head(x, chin):
    return skin(head_side(x - 0.5, chin)) + moustache(x - 0.5, chin, True) + hat(x - 0.5, chin, side=True)


KIT = Kit(lambda name, hip, ankle, way, toe, pitch, air: leg(name, hip, ankle, way, toe, pitch, air, upper=DARK, lower=DARK, shoe=LEATHER, boot=0.72), torso, head,
          lambda name, shoulder, wrist, elbow: arm(name, shoulder, wrist, -1, elbow, upper=TEAL, trim=GOLD[1]),
          lambda name, shoulder, wrist, elbow: arm(name, shoulder, wrist, -1, elbow, upper=TEAL, trim=GOLD[1]),
          lambda body: body.waist(quiver(body.x + 15, body.hip - 4, -0.4), True), skin, LIMB, 61.0, 86.0, HORN, 0.95, 2.7, FEATHER)

GUARD = pose(drop=8, hold=(-36, 30), aim=-0.42, draw=0.30)
RAISED = pose(drop=8, up=1.0, aim=0.10, draw=0.34, lean=-1)
FULL = pose(drop=9, up=1.0, aim=0.10, draw=1.0, lean=-4, twist=-0.6, lead=(-28, 0), rear=(33, 0))
SHOT = pose(FULL, string="loose", hand=(18, -12), shake=2.2)
# he has more arrows in the hand of the bow, and thus the next one is on the string at once
NEXT = pose(drop=8, up=0.94, aim=0.04, string="take", hand=(-22, 2), dart=3.0, lean=-1)


def quick(loose=SHOT, last=False):
    back = loose["hand"]
    out = [(dict(loose, fly=40.0), 1, 32, "fast"), (dict(loose, fly=170.0, shake=-1.7, hand=(back[0] + 4, back[1])), 1, 34, "fast"), (dict(loose, fly=420.0, shake=1.0, hand=(back[0] + 2, back[1] + 4)), 1, 44, "fast")]
    return out + ([(dict(loose, fly=900.0, shake=0.0, hand=(back[0] + 4, back[1] + 2)), 2, 105, "soft")] if last else [])


def retreat():
    """He faces to the left, steps back to the right, draws as he goes, and shoots with his two feet on the ground."""
    base = pose(lean=-1, up=1.0, aim=0.06)
    frames = []
    going = walk(base, 78, back=True, frames=12)
    going = (going[3:] + going[:3]) * 2
    for number, (time, where) in enumerate(going):
        at = number % 12
        new = dict(where, drop=where["drop"] + 4)
        if at < 3:
            new.update(string="take", hand=(4 - 9 * at, 30 - 10 * at), dart=2.0 + 0.45 * at, up=0.55 + 0.15 * at, aim=-0.05)
        elif at < 8:
            new.update(string="on", draw=0.32 + 0.68 * ((at - 3) / 4) ** 0.9, aim=0.02 + 0.012 * at, twist=where["twist"] * 0.6 - 0.3)
        elif at == 8:
            new.update(string="on", draw=1.0, aim=0.10)
        else:
            new.update(string="loose", hand=((18, -10), (22, 6), (14, 22))[at - 9], fly=(50.0, 210.0, 520.0)[at - 9], shake=(2.2, -1.6, 0.8)[at - 9], aim=0.10, up=(1.0, 0.9, 0.72)[at - 9])
        frames.append((34 if at == 9 else time, new))
    return frames


FREE_ARM = Arm(16 * 62)

MOVES = (
    ("guard", breath(GUARD, hold=(0.4, 1.0), aim=0.014)),
    ("walk", walk(pose(lean=LEAN, string="off", hold=(-12, 48), aim=-1.15), 62, hold=lambda t: (-12 - 3 * math.cos(6.283 * t), 48 + dip(t)), aim=lambda t: -1.15 + 0.03 * dip(t), hand=lambda t: FREE_ARM.wrist(t + 0.5), wrist=lambda t: FREE_ARM.turn(t + 0.5))),
    ("shoot", steps(GUARD, (RAISED, 3, 60, "soft"), (FULL, 4, 58, "soft"), (pose(FULL, drop=9.4), 1, 90, "soft"), *quick(),
                    (NEXT, 2, 50, "soft"), (RAISED, 1, 45, "soft"), (FULL, 3, 50, "soft"), (pose(FULL, drop=9.4), 1, 60, "soft"), *quick(),
                    (NEXT, 2, 50, "soft"), (RAISED, 1, 45, "soft"), (FULL, 3, 50, "soft"), (pose(FULL, drop=9.4), 1, 90, "soft"), *quick(last=True),
                    (pose(drop=8, up=0.3, aim=-0.2, string="off", hand=(14, 40)), 3, 70, "soft"), (pose(drop=8, up=0.2, aim=-0.3, string="take", hand=(8, 28), dart=1.3), 2, 70, "soft"),
                    (pose(drop=8, up=0.1, aim=-0.4, string="take", hand=(-16, 24), dart=2.6), 3, 65, "soft"), (GUARD, 3, 75, "soft"))),
    ("retreat", retreat()),
)


def macro():
    return frames_macro("shortbowman", (WIDE, HIGH), MOVES, drawn(KIT, MIDDLE, GROUND), "1f6066", ordered=True)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    written(sys.argv[1], macro())

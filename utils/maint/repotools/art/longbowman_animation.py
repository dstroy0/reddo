# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the moves of the longbowman: longbowman_animation.py <out.macro>

The moves are a guard, a walk, a shot, and a volley of two high shots.
"""

import math
import sys

from archer_moves import ARCHER, Kit, drawn
from duelist_animation import frames_macro
from duelist_figure import head_side, neck
from hero_moves import breath, dip, steps
from hero_parts import LEATHER, arm, coat_side, leg, sheaf
from longbowman_dressed import HOSE, LIMB, LINEN, RED, YEW, buckler, helmet, hood
from macro_layers import line, painted, written
from thrown_arm import Arm
from walk_frames import LEAN, walk

WIDE, HIGH, GROUND, MIDDLE = 470, 352, 336, 262


def pose(base=None, **changes):
    return dict(base or ARCHER, **changes)


def torso(body):
    x, top, hip = body.x, body.top, body.hip
    seams = painted(LINEN[0], *[line([(x + step, top + 2), (x + step * 0.9, hip - 10)]) for step in (-9, -4, 1, 6)])
    return body.upper(neck(x + 0.5, body.chin) + coat_side(x, top, hip, LINEN, 24, inside=seams, name="jack")) + body.waist(buckler(x + 4, hip + 4))


def head(x, chin):
    return head_side(x - 0.5, chin) + hood(x, chin, True) + helmet(x - 0.5, chin, side=True)


KIT = Kit(lambda name, hip, ankle, way, toe, pitch, air: leg(name, hip, ankle, way, toe, pitch, air, upper=HOSE, lower=HOSE, boot=0.34), torso, head,
          lambda name, shoulder, wrist, elbow: arm(name, shoulder, wrist, -1, elbow, upper=LINEN, guard=LEATHER),
          lambda name, shoulder, wrist, elbow: arm(name, shoulder, wrist, -1, elbow, upper=LINEN, trim=RED[1]),
          lambda body: body.waist(sheaf(body.x + 13, body.hip - 24, math.pi / 2 - 0.35, 5, 58), True), lambda lines: lines, LIMB, 65.0, 94.0, YEW, 0.0, 2.5, ("b8b2a8", "f0ece2"))

GUARD = pose()
RAISED = pose(drop=5, up=1.0, aim=0.08, draw=0.20, lean=-2)
FULL = pose(drop=6, up=1.0, aim=0.08, draw=1.0, lean=-4, twist=-0.6, lead=(-28, 0), rear=(32, 0))
SHOT = pose(FULL, string="loose", hand=(19, -12), shake=2.6, lean=-5)
# the hand goes to the arrows in his belt, takes one, and brings it to the string
DOWN = pose(drop=7, up=0.35, aim=-0.20, string="off", hand=(13, 42), lean=1)
TAKEN = pose(drop=7, up=0.25, aim=-0.30, string="take", hand=(15, 36), dart=1.25, lean=1)
OVER = pose(drop=6, up=0.15, aim=-0.45, string="take", hand=(-14, 26), dart=2.6)

HIGH_UP = pose(drop=6, up=1.0, aim=0.80, draw=0.20, lean=-9, nod=-0.30)
HIGH_FULL = pose(drop=9, up=1.0, aim=0.80, draw=1.0, lean=-13, nod=-0.40, twist=-0.6, lead=(-28, 0), rear=(36, 0))
HIGH_SHOT = pose(HIGH_FULL, string="loose", hand=(20, -2), shake=2.6)
HIGH_TAKE = pose(drop=7, up=0.75, aim=0.45, string="take", hand=(15, 36), dart=1.25, lean=-5, nod=-0.15)
HIGH_OVER = pose(drop=6, up=0.80, aim=0.55, string="take", hand=(-16, 12), dart=2.9, lean=-7, nod=-0.25)


def shot(full, loose):
    """The moment of a shot: the arrow goes, the string shakes, and the hand opens beside his ear."""
    back = loose["hand"]
    return [(dict(loose, fly=34.0), 1, 34, "fast"), (dict(loose, fly=150.0, shake=-2.0, hand=(back[0] + 4, back[1] - 1)), 1, 36, "fast"),
            (dict(loose, fly=330.0, shake=1.3, hand=(back[0] + 5, back[1])), 1, 46, "fast"), (dict(loose, fly=620.0, shake=-0.6, hand=(back[0] + 5, back[1] + 1)), 1, 90, "soft"),
            (dict(loose, fly=900.0, shake=0.0, hand=(back[0] + 4, back[1] + 3)), 2, 110, "soft")]


FREE_ARM = Arm(16 * 62)

MOVES = (
    ("guard", breath(GUARD, hold=(0.4, 1.0), aim=0.012)),
    ("walk", walk(pose(lean=LEAN, string="off", hold=(-10, 52), aim=-math.pi / 2), 62, hold=lambda t: (-10 - 2 * math.cos(6.283 * t), 52 + dip(t)), aim=lambda t: -math.pi / 2 + 0.02 * dip(t), hand=lambda t: FREE_ARM.wrist(t + 0.5), wrist=lambda t: FREE_ARM.turn(t + 0.5))),
    ("shoot", steps(GUARD, (RAISED, 4, 70, "soft"), (FULL, 6, 75, "soft"), (pose(FULL, lean=-4.5, drop=6.4), 3, 120, "soft"), *shot(FULL, SHOT),
                    (DOWN, 3, 75, "soft"), (TAKEN, 2, 80, "soft"), (OVER, 4, 75, "soft"), (GUARD, 3, 80, "soft"))),
    ("volley", steps(GUARD, (HIGH_UP, 4, 70, "soft"), (HIGH_FULL, 6, 70, "soft"), (pose(HIGH_FULL, drop=9.5), 2, 110, "soft"), *shot(HIGH_FULL, HIGH_SHOT)[:4],
                     (pose(HIGH_TAKE, string="off"), 2, 60, "soft"), (HIGH_TAKE, 1, 60, "soft"), (HIGH_OVER, 3, 60, "soft"), (HIGH_UP, 2, 60, "soft"), (HIGH_FULL, 5, 64, "soft"), (pose(HIGH_FULL, drop=9.5), 1, 100, "soft"),
                     *shot(HIGH_FULL, HIGH_SHOT), (DOWN, 3, 80, "soft"), (TAKEN, 2, 80, "soft"), (OVER, 4, 75, "soft"), (GUARD, 3, 80, "soft"))),
)


def macro():
    return frames_macro("longbowman", (WIDE, HIGH), MOVES, drawn(KIT, MIDDLE, GROUND), "a82428", ordered=True)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    written(sys.argv[1], macro())

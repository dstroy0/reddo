# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the moves of the jaguar warrior: jaguar_animation.py <out.macro>

The moves are a guard, a walk, a throw with the atlatl, a chop and a sweep with the macuahuitl.
"""

import math
import sys

from duelist_animation import TURN, frames_macro
from duelist_figure import easy_elbow, grip, head_side, neck
from hero_moves import BODY, Stand, breath, dip, steps
from jaguar_dressed import atlatl, dart, fur_arm, fur_leg, jaguar_side, macuahuitl, paint, skin, suit_side, tied_fist, tied_shield
from macro_layers import moved, written
from weapon_weight import carried, driven, flowing, recovered
from walk_frames import LEAN, walk

WIDE, HIGH, GROUND, MIDDLE = 480, 336, 320, 310

# `hold` is the right hand from its shoulder, and `angle` the direction of the club from it. `away` is the part of the club that
# shows. `near` is the left hand from its shoulder, with the shield on its forearm
#
# In a throw, `line` turns the dart up from the line to the left. `flick` turns the atlatl from its place under the dart, and
# `fly` is the way of the dart in the air. `whip` is the part of the throw in which the elbow goes before the hand, at `elbow`
#
# `palm` is above 0 where his palm must be to us
#
# `state` is "club", "throw" with a dart on the atlatl, or "thrown" with the atlatl alone
GUARD = dict(BODY, drop=10.0, hold=(17.0, 2.0), angle=-1.05, away=1.0, near=(-29.0, 0.0), line=1.25, flick=0.0, fly=0.0, whip=0.0, elbow=(-20.0, -14.0), palm=0.0, state="club")


def pose(base=None, **changes):
    return dict(base or GUARD, **changes)


def club_middle(where):
    """The middle of the club in a pose, from the middle of the picture."""
    far = 42 * where["away"]
    return (-where["body"] - where["lean"] + where["hold"][0] + far * math.cos(where["angle"]), where["drop"] + where["hold"][1] + far * math.sin(where["angle"]))


def heavy(frames):
    frames = flowing(recovered(driven(carried(frames, club_middle, "hold", 0.085, 0.9)), GUARD), GUARD, ("hold", "angle", "away", "near"))
    # the hand turns over on the club as the club goes up behind him
    return frames[:-7] + [(time, dict(where, palm=1.0)) for time, where in frames[-7:]]


# the place of the club in his sash, from his right shoulder
SASH = {"hold": (13.0, 49.0), "angle": 0.95}
COCKED = pose(body=-9, drop=13, lean=-7, state="throw", hold=(28, -24), line=0.13, lead=(-22, 9), near=(-32, -5))

MOVES = (
    ("guard", breath(GUARD, hold=(0.3, 1.0), angle=0.03, near=(0.0, 0.9))),
    ("walk", walk(pose(lean=LEAN, hold=(-17, 17), angle=-0.72), 62, hold=lambda t: (-17 - 2 * math.cos(TURN * t), 17 + dip(t)), angle=lambda t: -0.72 + 0.025 * dip(t), near=lambda t: (-29 + 2 * math.cos(TURN * t), 1 + 0.6 * dip(t)))),
    ("throw", steps(
        GUARD,
        (pose(drop=11, lean=1, **SASH), 4, 70, "soft"),
        (pose(drop=11, lean=-1, state="throw", hold=(18, 34), line=1.25), 1, 70, "soft"),
        (COCKED, 4, 75, "soft"), (pose(COCKED, body=-11, drop=14, lean=-8, hold=(30, -23), line=0.15, lead=(-24, 10)), 2, 75, "soft"),
        (pose(COCKED, body=8, drop=13, lean=2, hold=(8, -37), line=0.10, flick=-0.10, whip=1.0, elbow=(-16, -18), lead=(-52, 0), near=(-29, 0)), 2, 48, "fast"),
        # the elbow is before the hand, and the atlatl turns over the hand and throws
        (pose(COCKED, body=19, drop=14, lean=9, hold=(-28, -40), line=0.08, flick=-0.55, whip=1.0, elbow=(-25, -14), lead=(-56, 0), near=(-25, 3)), 1, 42, "fast"),
        (pose(COCKED, body=24, drop=16, lean=13, hold=(-50, -18), line=0.07, flick=-1.75, fly=70, whip=1.0, elbow=(-33, -10), lead=(-56, 0), near=(-22, 5)), 1, 40, "fast"),
        (pose(COCKED, body=27, drop=17, lean=15, hold=(-50, 10), line=0.07, flick=-2.70, fly=230, whip=1.0, elbow=(-31, 0), lead=(-56, 0), near=(-21, 6)), 1, 46, "fast"),
        (pose(COCKED, body=27, drop=17, lean=15, state="thrown", hold=(-36, 34), line=0.07, flick=-3.30, lead=(-56, 0), near=(-22, 5)), 2, 75, "soft"),
        (pose(COCKED, body=17, drop=13, lean=7, state="thrown", hold=(-12, 52), line=0.07, flick=-4.5, lead=(-46, 3), near=(-26, 2)), 2, 75, "soft"),
        (pose(drop=11, lean=1, state="thrown", hold=(13, 49), line=0.07, flick=0.92 - TURN), 2, 75, "soft"),
        (pose(drop=11, lean=1, **SASH), 1, 80, "soft"), (GUARD, 4, 70, "soft"))),
    ("chop", heavy(steps(
        GUARD,
        (pose(body=-6, drop=14, lean=-5, hold=(22, -18), angle=-0.55, lead=(-24, 6)), 3, 75, "soft"),
        (pose(body=-7, drop=14, lean=-6, hold=(22, -22), angle=-0.42, lead=(-24, 8)), 1, 110, "soft"),
        (pose(body=6, drop=12, lean=2, hold=(0, -42), angle=-1.15, lead=(-46, 6), near=(-28, 1)), 1, 70, "fast"),
        (pose(body=15, drop=15, lean=8, hold=(-32, -38), angle=-1.95, lead=(-58, 0), near=(-25, 3)), 1, 48, "fast"),
        (pose(body=22, drop=20, lean=13, hold=(-56, -8), angle=-2.95, lead=(-60, 0), near=(-22, 5)), 1, 42, "fast"),
        (pose(body=26, drop=24, lean=16, hold=(-50, 28), angle=-3.85, lead=(-60, 0), near=(-21, 6)), 1, 46, "fast"),
        (pose(body=26, drop=25, lean=16, hold=(-34, 48), angle=-4.35, lead=(-60, 0), near=(-21, 6)), 3, 75, "soft"),
        (pose(body=12, drop=15, lean=6, hold=(2, 50), angle=-5.10, lead=(-44, 4), near=(-27, 1)), 3, 75, "soft"),
        (pose(angle=-1.05 - TURN), 4, 75, "soft")))),
    ("sweep", heavy(steps(
        GUARD,
        (pose(body=-8, drop=16, lean=-4, hold=(24, 20), angle=0.10, lead=(-26, 0)), 3, 75, "soft"),
        (pose(body=-9, drop=17, lean=-5, hold=(25, 20), angle=0.16, lead=(-26, 0)), 1, 120, "soft"),
        (pose(body=2, drop=18, lean=0, hold=(14, 24), angle=0.60, away=0.72, lead=(-42, 5), near=(-28, 1)), 1, 72, "fast"),
        (pose(body=12, drop=19, lean=6, hold=(-20, 20), angle=1.50, away=0.45, lead=(-58, 0), near=(-25, 3)), 1, 48, "fast"),
        (pose(body=20, drop=19, lean=11, hold=(-50, 10), angle=2.55, away=0.75, lead=(-60, 0), near=(-22, 5)), 1, 42, "fast"),
        (pose(body=25, drop=18, lean=13, hold=(-58, 2), angle=3.15, lead=(-60, 0), near=(-21, 6)), 1, 44, "fast"),
        # the club goes on round before him, and it turns his chest
        (pose(body=26, drop=17, lean=13, hold=(-48, -2), angle=3.45, away=0.62, lead=(-60, 0), near=(-21, 6)), 2, 75, "soft"),
        (pose(body=14, drop=14, lean=5, hold=(-26, -4), angle=4.10, away=0.85, lead=(-46, 4), near=(-28, 1)), 3, 75, "soft"),
        (pose(angle=-1.05 + TURN), 4, 75, "soft")))),
)


def drawn(p, before):
    body = Stand(p, MIDDLE, GROUND, before)
    hold = body.far[0] + p["hold"][0], body.far[1] + p["hold"][1]
    easy = easy_elbow(body.far, hold)
    if p["state"] == "club":
        thumb = p["angle"]
        club = macuahuitl((hold[0] - 12 * math.cos(thumb), hold[1] - 12 * math.sin(thumb)), thumb)
        out = moved(club, shorter(hold, thumb, p["away"]))
    else:
        line_of, thumb = math.pi + p["line"], p["line"] - 0.04 + p["flick"]
        thrower, hook = atlatl(hold, thumb)
        out = []
        if p["state"] == "throw":
            out += dart((hook[0] + p["fly"] * math.cos(line_of), hook[1] - 2.5 + p["fly"] * math.sin(line_of)), line_of)
        out += thrower
        easy = tuple(a + (body.far[at] + p["elbow"][at] - a) * p["whip"] for at, a in enumerate(easy))
        if p["whip"] > 0.05:
            body.before = {key: value for key, value in body.before.items() if key != "right"}
    far, elbow, palm = body.shaft("right", body.far, hold, thumb, True, easy=easy, sides=(-1,) if p["palm"] > 0.5 else (-1, 1))
    out += fur_arm("right arm", body.far, far, 1, elbow, seed=11) + skin(grip("right hand", far, hold, thumb, palm))
    if p["state"] != "club":
        out += body.upper(macuahuitl((body.x + 9, body.hip - 20), SASH["angle"]))
    out += body.legs(lambda name, *rest: fur_leg(name, *rest, seed=5 if name == "rear leg" else 7))
    out += body.upper(skin(neck(body.x + 0.5, body.chin)) + suit_side(body.x, body.top, body.hip))
    head_x, head_y = body.head
    out += body.turned(skin(head_side(head_x - 1, head_y)) + paint(head_x - 1.5, head_y, True) + jaguar_side(head_x - 1, head_y))
    # two straps hold the shield on his forearm, and it turns with the arm
    near = body.near[0] + p["near"][0], body.near[1] + p["near"][1]
    elbow = body.free("left", body.near, near)
    return out + fur_arm("left arm", body.near, near, -1, elbow, seed=14) + tied_fist(elbow, near) + tied_shield(elbow, near), body.kept


def shorter(hold, angle, part):
    """The move of a place on a shaft that points a little to us or away from us. `part` is how much of its length shows."""
    across, down = math.cos(angle), math.sin(angle)

    def place(x, y):
        along = (x - hold[0]) * across + (y - hold[1]) * down
        return x - (1 - part) * along * across, y - (1 - part) * along * down
    return place


def macro():
    return frames_macro("jaguar", (WIDE, HIGH), MOVES, drawn, "dca630", ordered=True)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    written(sys.argv[1], macro())

# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the moves of the bolaman: bolaman_animation.py <out.macro>

The moves follow one another. He stands and walks with the bolas. He turns them over his head and throws them, and his hand is then
empty. He draws his knife, thrusts, cuts, and puts it back.
"""

import math
import sys

from bolaman_dressed import CORD, LINEN, beard, belt, bolas, facon, gaucho_leg, hat, knife, orbit, poncho, shirt_arm, skin, wrap
from duelist_animation import TURN, frames_macro, trailed
from duelist_figure import grip, hand, head_side, neck
from hero_moves import BODY, Stand, breath, dip, point, steps
from hero_parts import coat_side
from macro_layers import painted, ribbon, written
from thrown_arm import Arm
from walk_frames import LEAN, walk

WIDE, HIGH, GROUND, MIDDLE = 430, 300, 284, 290

# `hand` is the right hand from its shoulder, and `near` the left one. `edge` is the direction of the knife in the right hand
#
# `lift` is 0 with the bolas below his hand, and 1 with the bolas in a circle over his head. `turn` is their place on the circle,
# and `sway` how far they hang from the vertical. `fly` is their way in the air. `swing` moves the poncho
#
# `state` is "bolas", "flight", "empty" or "knife"
GUARD = dict(BODY, drop=8.0, hand=(-22.0, 46.0), near=(-34.0, 34.0), lift=0.0, turn=3.3, sway=0.0, fly=0.0, edge=2.9, swing=0.0, state="bolas")
# the circle of the balls, and how far the second ball is before the first
WIDE_TURN, HIGH_TURN, NEXT = 84.0, 25.0, 0.62
# the balls go to the left where they pass between him and us
LOOSE = math.pi / 2 - 0.3 + 3 * TURN


def pose(base=None, **changes):
    return dict(base or GUARD, **changes)


OVER = pose(drop=9, hand=(7, -52), lift=1.0, near=(-44, 18), lead=(-28, 0), rear=(32, 0))
EMPTY = pose(state="empty", hand=(-18, 46), turn=LOOSE, lift=0.0)
FIGHT = pose(EMPTY, state="knife", drop=14, lean=3, hand=(-31, 40), edge=3.42, near=(-43, 6), lead=(-32, 0), rear=(33, 0))

FREE_ARM = Arm(16 * 62)

MOVES = (
    ("guard", breath(GUARD, hand=(0.3, 1.0), near=(0.2, 0.9), sway=0.05)),
    ("walk", trailed(walk(pose(lean=LEAN), 62, hand=lambda t: FREE_ARM.wrist(t + 0.5), wrist=lambda t: FREE_ARM.turn(t + 0.5), near=FREE_ARM.wrist, left_wrist=FREE_ARM.turn,
                         sway=lambda t: 0.16 * math.sin(TURN * t + 2.2) + 0.01 * dip(t)))),
    ("throw", trailed(steps(
        GUARD,
        (pose(drop=10, lean=-2, hand=(-2, 52), sway=-0.35), 2, 70, "soft"),
        (pose(drop=9, hand=(-46, 2), lift=0.35, turn=4.2, sway=0.9, near=(-40, 26)), 3, 60, "fast"),
        (pose(OVER, turn=6.6), 3, 55, "fast"),
        # two turns, and each is faster
        (pose(OVER, hand=(4, -53), turn=6.6 + 4.6, drop=10), 6, 52, "fast"),
        (pose(OVER, hand=(9, -51), turn=LOOSE - 4.1, drop=10, body=-4, lean=-4), 5, 48, "fast"),
        (pose(OVER, hand=(14, -46), turn=LOOSE - 1.1, body=-8, drop=12, lean=-7, lead=(-24, 8)), 3, 46, "fast"),
        (pose(OVER, hand=(-22, -50), turn=LOOSE, body=10, drop=12, lean=5, lead=(-52, 0), near=(-30, 34)), 1, 46, "fast"),
        (pose(OVER, state="flight", hand=(-54, -26), turn=LOOSE + 1.0, lift=0.6, fly=60, body=20, drop=14, lean=11, lead=(-54, 0), near=(-14, 44)), 1, 44, "fast"),
        (pose(OVER, state="flight", hand=(-58, 6), turn=LOOSE + 2.2, lift=0.2, fly=150, body=24, drop=16, lean=14, lead=(-54, 0), near=(-6, 48)), 1, 48, "fast"),
        (pose(OVER, state="flight", hand=(-46, 32), turn=LOOSE + 4.6, lift=0.0, fly=330, body=25, drop=16, lean=14, lead=(-54, 0), near=(-8, 48)), 2, 52, "fast"),
        (pose(EMPTY, hand=(-38, 38), body=22, drop=14, lean=11, lead=(-54, 0), near=(-14, 46)), 2, 90, "soft"),
        (pose(EMPTY, hand=(-24, 44), body=8, drop=10, lean=3, lead=(-38, 5)), 2, 75, "soft"),
        (EMPTY, 3, 75, "soft")))),
    ("knife", trailed(steps(
        EMPTY,
        (pose(EMPTY, hand=(15, 38), drop=10, lean=2, near=(-42, 16)), 3, 65, "soft"),
        (pose(FIGHT, hand=(18, 28), edge=3.9), 1, 60, "fast"),
        (FIGHT, 3, 70, "soft"), (pose(FIGHT, drop=15, hand=(-30, 41)), 2, 90, "soft"),
        # a thrust under the guard of the other man
        (pose(FIGHT, body=-5, drop=16, lean=-1, hand=(-12, 42), edge=3.25), 2, 65, "soft"),
        (pose(FIGHT, body=18, drop=17, lean=10, hand=(-50, 16), edge=3.20, lead=(-58, 0), near=(-30, 24)), 1, 46, "fast"),
        (pose(FIGHT, body=28, drop=19, lean=14, hand=(-63, 6), edge=3.22, lead=(-60, 0), near=(-16, 34)), 1, 46, "fast"),
        (pose(FIGHT, body=28, drop=19, lean=14, hand=(-62, 7), edge=3.22, lead=(-60, 0), near=(-16, 34)), 1, 130, "soft"),
        # then a cut down across his face
        (pose(FIGHT, body=14, drop=14, lean=4, hand=(-14, -28), edge=4.95, lead=(-54, 0), near=(-38, 12)), 3, 60, "soft"),
        (pose(FIGHT, body=20, drop=15, lean=9, hand=(-46, -24), edge=3.95, lead=(-56, 0), near=(-30, 20)), 1, 46, "fast"),
        (pose(FIGHT, body=25, drop=17, lean=12, hand=(-58, 6), edge=2.95, lead=(-58, 0), near=(-24, 26)), 1, 44, "fast"),
        (pose(FIGHT, body=26, drop=18, lean=13, hand=(-38, 36), edge=2.10, lead=(-58, 0), near=(-22, 28)), 2, 70, "soft"),
        (FIGHT, 4, 75, "soft"), (pose(FIGHT, hand=(18, 28), edge=3.9), 3, 70, "soft"),
        (pose(EMPTY, hand=(15, 38), drop=10, lean=2), 1, 80, "soft"), (EMPTY, 3, 75, "soft")))),
)


def soft(at):
    at = min(1.0, max(0.0, at))
    return at * at * (3 - 2 * at)


def light(held, turn, part, near):
    """The way of the two balls on their circle, in the half that is near to us or in the far half."""
    shapes = []
    for start, less in ((0.0, 0), (NEXT, 1)):
        run = []
        for step in range(36):
            angle = turn + start - 0.06 * step
            if (math.sin(angle) > 0) == near:
                run.append((orbit(held, (WIDE_TURN - 6 * less) * part, (HIGH_TURN - 2 * less) * part, angle), 4.2 * (1 - step / 36) ** 0.8 + 0.2))
            elif len(run) > 2:
                shapes.append(run)
                run = []
        if len(run) > 2:
            shapes.append(run)
    if not shapes:
        return []
    return (["new-layer way of the bolas", "tool-opacity 120", "ink-alpha-compositing"] + painted("fbf3dc", *[ribbon([place for place, _ in run], [wide for _, wide in run]) for run in shapes])
            + ["tool-opacity 255", "ink-simple"])


def turned(p, held, near):
    """The bolas in his hand. It gives those balls that are near to us, or those that are behind him."""
    out, balls = [], []
    part = soft(p["lift"])
    for number, (start, less, aside) in enumerate(((0.0, 0, -0.09), (NEXT, 1, 0.11))):
        angle = p["turn"] + start
        if (math.sin(angle) > 0 and part > 0.5) != near:
            continue
        low = held[0] - CORD * math.sin(p["sway"] + aside), held[1] + CORD * math.cos(p["sway"] + aside) - 3 * number
        high = orbit(held, WIDE_TURN - 6 * less, HIGH_TURN - 2 * less, angle)
        balls.append((low[0] + (high[0] - low[0]) * part, low[1] + (high[1] - low[1]) * part, 5.7))
    if part > 0.9:
        out += light(held, p["turn"], part, near)
    elif not near:
        balls.append((held[0] - 27 * math.sin(p["sway"]), held[1] + 27 * math.cos(p["sway"]), 4.6))
    out += bolas(held, balls, -0.18 * part)
    # the part before him has layers of its own
    return [line.replace("of the bolas", "of the near bolas") if near and line.startswith("new-layer ") else line for line in out]


def drawn(p, before):
    body = Stand(p, MIDDLE, GROUND, before)
    x, top, hip, state = body.x, body.top, body.hip, p["state"]
    far = body.far[0] + p["hand"][0], body.far[1] + p["hand"][1]
    up = soft((-18 - p["hand"][1]) / 24) * soft((p["hand"][0] + 30) / 30)
    low = body.free("right", body.far, far, 1 if p["hand"][0] > 8 and p["hand"][1] < 30 else -1)
    # with the hand over his head, the elbow goes out behind him
    elbow = body.keep("right", body.far, tuple(a + (body.far[at] + (22, -20)[at] - a) * up for at, a in enumerate(low)))
    way = point(far, elbow) + p["wrist"]
    out, front = [], []
    if state == "knife":
        # the thumb is at the guard of the knife
        edge = p["edge"]
        hold = far[0] + 5.5 * math.cos(way), far[1] + 5.5 * math.sin(way)
        out += facon(hold, edge) + shirt_arm("right arm", body.far, far, 1, elbow) + skin(grip("right hand", far, hold, edge, True))
    else:
        out += shirt_arm("right arm", body.far, far, 1, elbow)
        # the cords are in his fist until he throws them
        fist = state == "bolas"
        if fist:
            reach = 6.5
            held = far[0] + reach * math.cos(way), far[1] + reach * math.sin(way)
            out += turned(p, held, False)
            front = turned(p, held, True) if p["lift"] > 0.5 else []
        out += skin(grip("right hand", far, held, way + math.pi / 2, True) if fist else hand("right hand", far, way, -1 if up > 0.5 else 1))
    out += body.legs(gaucho_leg)
    out += body.upper(skin(neck(x + 0.5, body.chin)) + coat_side(x, top, hip, LINEN, 4, belt=None, name="shirt") + wrap(x, hip, True) + belt(x, hip, True) + knife(x + 6, hip - 22, 0.9, state != "knife"))
    near = body.near[0] + p["near"][0], body.near[1] + p["near"][1]
    elbow = body.free("left", body.near, near)
    out += skin(hand("left hand", near, point(near, elbow) + p["left_wrist"], -1 if p["near"][0] < -28 and p["near"][1] < 30 else 1)) + shirt_arm("left arm", body.near, near, -1, elbow)
    out += body.upper(poncho(x, top, side=True, swing=max(-6.0, min(9.0, 0.5 * p["swing"]))))
    head_x, head_y = body.head
    out += body.turned(skin(head_side(head_x - 0.5, head_y)) + beard(head_x - 0.5, head_y, True) + hat(head_x - 0.5, head_y, side=True))
    if state == "flight":
        # the three balls go round their middle, and the cords are open
        middle = MIDDLE - 44 - p["fly"], GROUND - 196 + 0.10 * p["fly"]
        wide = min(1.0, 0.5 + p["fly"] / 160)
        front = bolas(middle, [(middle[0] + 46 * wide * math.cos(1.6 * p["turn"] + part * TURN / 3), middle[1] + 34 * wide * math.sin(1.6 * p["turn"] + part * TURN / 3), 5.7 if part else 4.8) for part in range(3)], 0.25)
        front = [line.replace("of the bolas", "of the near bolas") if line.startswith("new-layer ") else line for line in front]
    return out + front, body.kept


def macro():
    return frames_macro("bolaman", (WIDE, HIGH), MOVES, drawn, "a3242c", ordered=True)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    written(sys.argv[1], macro())

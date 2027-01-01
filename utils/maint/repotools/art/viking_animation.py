# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the moves of the Dane: viking_animation.py <out.macro>

He stands with the axe over his shoulder and walks with it. The axe comes down from above, goes round at the height of the
legs, and pulls a shield down with its corner. Then he lets it fall, and takes the shield and the sword.
"""

import math
import sys

from duelist_animation import TURN, frames_macro, played
from duelist_figure import ANKLE, EDGE, FOREARM, HEAD, HIP_HIGH, SHOULDER_HIGH, TALL, UPPER_ARM, easy_elbow, grip, hand, joint, neck, raised_elbow, roll, shaft_arm, steady, stride_weight
from hero_parts import farther
from legionary_dressed import IRON, IRON_DARK, IRON_LIGHT
from macro_layers import layer, line, moved, painted, shaded, written
from weapon_weight import bent, carried, driven, ended, flowing, nodded, recovered, swung
from viking_dressed import AXE, SWORD, arm, axe, body_side, fair, head_side, hilt, leg, shield_face, shield_side, sword
from thrown_arm import Arm
from walk_frames import LEAN, STILL, Hips, walk

WIDE, HIGH, GROUND, MIDDLE = 440, 348, 332, 264

# `foot` is the end of the haft from his shoulders, and `angle` is its direction. `near` and `far` are the places of the left
# and the right hand on the haft, and `away` is the part of the haft that shows. A foot of his is a place from MIDDLE with
# its height. `turn` takes the shield from his back at 0 to his front at 1
# `twist` turns the left hip forward and the left shoulder back, and `nod` turns the head. `hit` is above 0 with the axe in
# the ground
#
# `wrist` turns the left hand forward from the line of its forearm
GUARD = {"body": 0.0, "drop": 9.0, "lean": 0.0, "twist": 0.0, "foot": (-41.0, 20.0), "angle": -0.62, "near": 14.0, "far": 84.0, "away": 1.0, "lead": (-29.0, 0.0), "rear": (33.0, 0.0),
         "turn": 0.0, "left": (-20.0, 40.0), "right": (-10.0, 44.0), "blade": 0.0, "nod": 0.0, "hit": 0.0, "wrist": 0.0, "state": "axe"}
GUARD.update(STILL)


def pose(base=None, **changes):
    return dict(base or GUARD, **changes)


def steps(first, *moves):
    """A move from the pose `first`. The state of a step is there from its first frame."""
    numbers = [({key: value for key, value in to.items() if key != "state"}, count, time, way) for to, count, time, way in moves]
    start = {key: value for key, value in first.items() if key != "state"}
    words = [to["state"] for to, count, _, _ in moves for _ in range(count)]
    return [(time, dict(where, state=word)) for (time, where), word in zip(played(numbers, start), words)]


def rest():
    out = []
    for frame in range(8):
        t = TURN * frame / 8
        out.append((115, pose(drop=9 + 1.3 * math.sin(t), foot=(-41, 20 + 0.9 * math.sin(t)), angle=-0.62 + 0.018 * math.sin(t))))
    return out


def strolled():
    """Two steps. His right hand has the axe on his shoulder, and his left arm goes with the steps."""
    swung_arm = Arm(16 * 62)
    return walk(pose(lean=LEAN, far=16.0, state="walk"), 62, foot=lambda t: (-41 - 3 * math.cos(TURN * t), 24 + stride_weight(t)), angle=lambda t: -0.70 + 0.014 * stride_weight(t),
                left=swung_arm.wrist, wrist=swung_arm.turn)


def heavy(frames, hit=None, pull=False):
    """A move with the weight of the axe in it. `hit` is the key of a blow on the ground. With `pull` his weight goes back with the axe."""
    def middle(where):
        along = 0.82 * AXE * where["away"]
        return (-where["body"] - where["lean"] + where["foot"][0] + along * math.cos(where["angle"]), where["drop"] + where["foot"][1] + along * math.sin(where["angle"]))

    frames = driven(carried(frames if hit is None else ended(frames, hit), middle, "foot", 0.11, 1.0, hit), 1.0, hit)
    return flowing(frames if pull else recovered(frames, GUARD), GUARD, ("foot", "angle", "near", "far", "away"), pull=pull)


HIGH_BACK = pose(body=-9, drop=9, lean=-9, **swung(40, -1.107, -0.42, 12), lead=(-22, 8))
DOWN = pose(body=26, drop=29, lean=18, **swung(59, -3.70, -3.77), lead=(-64, 0), rear=(37, 0))
# the moment at which the axe leaves his hands
LET_GO = pose(body=3, drop=12, lean=3, foot=(-30, 40), angle=-2.0, near=14, far=40, left=(-36, 27), right=(-47, 4), state="fall")
SHIELDED = pose(drop=11, state="sword", turn=1.0, left=(-47, 28), right=(13, 30), blade=0.35)

MOVES = (
    ("guard", rest()),
    ("walk", strolled()),
    ("chop", heavy(steps(
        GUARD,
        (pose(body=-5, drop=12, lean=-4, foot=(-34, 0), angle=-0.62, near=14, far=54), 2, 80, "soft"),
        (HIGH_BACK, 3, 75, "soft"), (dict(HIGH_BACK, angle=-0.36, lead=(-24, 9)), 1, 130, "soft"),
        # the axe starts near him and slow. Its weight pulls his arms out as it becomes fast
        (pose(body=-2, drop=8, lean=-4, **swung(47, -1.75, -1.20), lead=(-46, 9)), 1, 75, "fast"),
        (pose(body=10, drop=12, lean=5, **swung(57, -2.30, -2.05), lead=(-60, 4)), 1, 52, "fast"),
        (pose(body=21, drop=20, lean=13, **swung(62, -3.08, -2.90), lead=(-64, 0), rear=(37, 0)), 1, 42, "fast"),
        (dict(DOWN, hit=0.12), 1, 44, "fast"), (dict(DOWN, drop=31, hit=0.34), 1, 60, "soft"), (dict(DOWN, drop=30, hit=0.95), 4, 65, "soft"),
        (pose(body=14, drop=17, lean=8, foot=(-2, 34), angle=-3.0, near=14, far=36, lead=(-56, 0), rear=(36, 0)), 2, 80, "soft"),
        (pose(body=3, drop=11, lean=1, foot=(-26, 16), angle=-1.7, near=14, far=40, lead=(-36, 5)), 2, 80, "soft"),
        (GUARD, 4, 75, "soft")), "hit")),
    ("sweep", heavy(steps(
        GUARD,
        (pose(body=-8, drop=17, lean=-4, foot=(-8, 44), angle=0.16, near=10, far=40, lead=(-26, 0)), 4, 65, "soft"),
        (pose(body=-9, drop=18, lean=-5, foot=(-7, 44), angle=0.20, near=10, far=40, lead=(-26, 0)), 1, 110, "soft"),
        (pose(body=-3, drop=19, lean=-1, **swung(48, 1.35, 0.55, away=0.80), lead=(-38, 5)), 1, 72, "fast"),
        (pose(body=7, drop=21, lean=5, **swung(54, 1.85, 1.30, away=0.50), lead=(-56, 0)), 1, 50, "fast"),
        (pose(body=17, drop=22, lean=11, **swung(60, 2.35, 2.10, away=0.62), lead=(-60, 0)), 1, 42, "fast"),
        (pose(body=24, drop=21, lean=15, **swung(63, 2.75, 2.82), lead=(-60, 0)), 1, 42, "fast"),
        # it goes on and up, and it pulls him with it
        (pose(body=27, drop=18, lean=17, **swung(60, 3.10, 3.32), lead=(-60, 0)), 2, 65, "soft"),
        (pose(body=24, drop=18, lean=13, **swung(56, 2.95, 3.18), lead=(-60, 0)), 2, 95, "soft"),
        (pose(body=8, drop=14, lean=4, foot=(-16, 30), angle=3.9, near=14, far=40, lead=(-42, 4)), 3, 75, "soft"),
        (pose(angle=-0.62 + TURN), 4, 75, "soft")))),
    ("hook", heavy(steps(
        GUARD,
        (pose(body=4, drop=11, lean=2, foot=(-20, 4), angle=-1.7, near=14, far=40, lead=(-36, 4)), 2, 75, "soft"),
        # the corner of the blade goes over the edge of a shield
        (pose(body=24, drop=16, lean=12, foot=(-20, 14), angle=-2.98, near=14, far=34, lead=(-60, 0)), 2, 60, "fast"),
        (pose(body=25, drop=17, lean=12, foot=(-20, 20), angle=-3.12, near=14, far=34, lead=(-60, 0)), 1, 120, "soft"),
        # he pulls it down and to him
        (pose(body=-6, drop=20, lean=-8, foot=(16, 40), angle=-3.40, near=14, far=46, lead=(-58, 0), rear=(36, 0)), 3, 55, "fast"),
        (pose(body=-7, drop=21, lean=-9, foot=(17, 41), angle=-3.42, near=14, far=46, lead=(-58, 0), rear=(36, 0)), 1, 130, "soft"),
        (pose(body=0, drop=13, lean=-1, foot=(-20, 16), angle=-1.9, near=14, far=40, lead=(-38, 5)), 2, 75, "soft"),
        (GUARD, 3, 75, "soft")), pull=True)),
    ("sword", steps(
        GUARD,
        # he brings the axe down before him with his two hands, and then he lets it go
        (pose(body=1, drop=11, lean=1, foot=(-26, 14), angle=-1.35, near=14, far=40, left=(-36, 27), right=(-47, 4)), 4, 75, "soft"),
        (pose(LET_GO, state="axe"), 2, 75, "soft"),
        (pose(LET_GO, left=(-33, 32), right=(-40, 16), blade=-0.24), 1, 60, "fast"),
        (pose(LET_GO, left=(-26, 37), right=(-26, 30), blade=-0.96), 1, 60, "fast"),
        (pose(LET_GO, left=(-16, 38), right=(-11, 41), blade=-2.0), 1, 60, "fast"),
        (pose(body=1, drop=12, left=(-4, 37), right=(4, 44), state="fall", blade=-2.0), 2, 65, "soft"),
        # the shield comes round his left side
        (pose(body=-2, drop=11, left=(-10, 34), right=(2, 46), state="turn", turn=0.5), 2, 65, "soft"),
        (pose(body=0, drop=11, left=(-45, 28), right=(-6, 47), state="turn", turn=1.0), 2, 65, "soft"),
        (pose(body=0, drop=11, left=(-47, 28), right=(-8, 46), state="turn", turn=1.0), 1, 80, "soft"),
        (pose(SHIELDED, lean=1, right=(-18, 20), blade=-0.75), 2, 50, "fast"),
        (pose(SHIELDED, lean=-2, right=(24, -14), blade=0.95), 2, 60, "fast"),
        (SHIELDED, 3, 75, "soft"),
        (pose(SHIELDED, drop=12.5, right=(13, 31)), 2, 110, "soft"))),
)


def drawn_sword(hand, angle):
    """The blade of the sword from the hand, with a groove along it."""
    def at(along, aside=0.0):
        return hand[0] + along * math.cos(angle) - aside * math.sin(angle), hand[1] + along * math.sin(angle) + aside * math.cos(angle)

    steel = [at(6, -2.6), at(SWORD - 4, -2.0), at(SWORD + 5), at(SWORD - 4, 2.0), at(6, 2.6)]
    lines = painted(IRON_DARK, line([at(8), at(SWORD * 0.75)]), line([at(8, 2), at(SWORD - 2, 1.6)])) + painted(IRON_LIGHT, line([at(8, -1.8), at(SWORD, -1.2)]))
    start = at(7)
    return layer("sword", shaded(painted(IRON, steel), lines), EDGE) + hilt("hilt of the sword", start[0], start[1], angle)


def turned_shield(x, top, turn, left):
    """The shield on its way from his back, round his left side, to his left hand."""
    if turn <= 0.05:
        return shield_side(x + 18, top + 28, 0.05)
    if turn >= 0.95:
        # its edge is to us, and the boss is away from him
        middle = left[0] - 7
        return moved(shield_side(middle, left[1] + 2, -0.04), lambda px, py: (2 * middle - px, py))
    middle = x + 18 + (left[0] - 9 - x - 18) * turn
    wide = math.sin(math.pi * turn)
    return moved(shield_face(middle, top + 30), lambda px, py: (middle + (px - middle) * max(wide, 0.2), py))


def stepped(name, hip, foot):
    """A leg to a foot of a pose. The third number of a foot is the turn of its heel. With no such number, the heel comes up
    where the foot is behind him, and the toes where it lands."""
    place, up = (MIDDLE + foot[0], GROUND - ANKLE - foot[1]), foot[1]
    return leg(name, hip, place, 1, -1, foot[2] if len(foot) > 2 else roll(hip, place, up), up > 0.5)


def drawn(p, before):
    # the elbows of the frame before, from the shoulders
    kept, before = {}, before or {}
    x = MIDDLE - p["body"]
    hip, top = GROUND - HIP_HIGH + p["drop"], GROUND - SHOULDER_HIGH + p["drop"] + 1
    chin = top - ((TALL - HEAD) - SHOULDER_HIGH)
    state = p["state"]
    shoulder_x, sag = x - p["lean"], 0.10 * abs(p["lean"])
    far_shoulder, near_shoulder = (shoulder_x + 2 - 3 * p["twist"], top + 6 + sag), (shoulder_x + 0.5 + 4 * p["twist"], top + 7 + sag)

    leaned = bent(p["lean"], hip, top)

    hips = Hips(p, x, hip)

    def upper(lines):
        return moved(lines, lambda px, py: leaned(*hips.clothes(px, py)))

    foot, angle = (shoulder_x + p["foot"][0], top + 6 + sag + p["foot"][1]), p["angle"]

    def on_haft(along):
        return foot[0] + along * p["away"] * math.cos(angle), foot[1] + along * p["away"] * math.sin(angle)

    near, far = (near_shoulder[0] + p["left"][0], near_shoulder[1] + p["left"][1]), (far_shoulder[0] + p["right"][0], far_shoulder[1] + p["right"][1])
    near_grip, far_grip = on_haft(p["near"]), on_haft(p["far"])

    def held(name, shoulder, place, turned, right, lowest=None):
        """An arm on a shaft. Its elbow goes on from the frame before."""
        easy = steady(easy_elbow(shoulder, place), before.get(name) and (shoulder[0] + before[name][0], shoulder[1] + before[name][1]))
        found = shaft_arm(shoulder, place, turned, easy, UPPER_ARM, FOREARM, right, lowest or 12)
        kept[name] = (found[1][0] - shoulder[0], found[1][1] - shoulder[1])
        return found[:3]

    near_elbow = far_elbow = None
    if state == "sword":
        turned = math.pi + p["blade"]
        sword_grip = (far[0] + 5.5 * math.cos(turned), far[1] + 5.5 * math.sin(turned))
        sword_from = far
        far, far_elbow, far_palm = held("right", far_shoulder, sword_grip, turned, True, 10)
    if state in ("axe", "walk"):
        far, far_elbow, far_palm = held("right", far_shoulder, far_grip, angle, True)
    if state == "axe":
        near, near_elbow, near_palm = held("left", near_shoulder, near_grip, angle, False)
    if state == "walk":
        near_elbow = joint(near_shoulder, near, UPPER_ARM, FOREARM, -1)

    def way(shoulder, hand):
        # a hand behind the shoulder or above it has the elbow behind it. Each other hand has the elbow below it
        return 1 if hand[0] > shoulder[0] + 6 and hand[1] < shoulder[1] + 14 else -1

    left, shield = [], turned_shield(shoulder_x if p["turn"] < 0.05 else x, top, p["turn"], near)
    out = [] if p["turn"] >= 0.5 else shield
    out += arm("right arm", far_shoulder, far, way(far_shoulder, far), far_elbow or raised_elbow(far_shoulder, far, UPPER_ARM, FOREARM, way(far_shoulder, far)))
    if state == "sword":
        out += drawn_sword(sword_from, turned) + fair(grip("hand on the sword", far, sword_grip, turned, far_palm))
    if state == "fall":
        out += fair(hand("open right hand", far))
    if state == "turn":
        out += fair(grip("hand on the sword", far, (far[0] - 3, far[1] + 6), math.pi / 2 - 0.55, True))
    out += farther(stepped("rear leg", hips.far, p["rear"])) + stepped("lead leg", hips.near, p["lead"])
    head_x, head_y = leaned(x, chin)
    out += upper(fair(neck(x + 0.5, chin)) + body_side(x, top, hip)) + moved(sword(x + 2, hip - 7, math.pi / 2 - 0.55, state == "sword"), hips.belt)
    if state == "axe":
        out += axe(foot, angle, 1 if 0 < p["angle"] < 3.3 else -1, p["away"]) + fair(grip("right hand", far, far_grip, angle, far_palm))
    elif state == "walk":
        out += axe(foot, angle, -1) + fair(grip("right hand", far, far_grip, angle, far_palm))
    elif state == "fall":
        # the axe goes down before him
        gone = -p["blade"] / 2
        out += axe((MIDDLE - 36 + 2 * gone, GROUND - SHOULDER_HIGH + 59 + (SHOULDER_HIGH - 63) * gone), -2.0 - (math.pi - 2.0) * gone, -1 if gone < 0.95 else 1)
    elif state in ("turn", "sword"):
        out += axe((MIDDLE - 34, GROUND - 4), -math.pi, 1)
    out += moved(head_side(head_x - 0.5, head_y), nodded(p["nod"], head_x, head_y))
    if state == "axe":
        left_hand = grip("left hand", near, near_grip, angle, near_palm)
    elif state == "walk":
        left_hand = hand("left hand", near, math.atan2(near[1] - near_elbow[1], near[0] - near_elbow[0]) + p["wrist"])
    elif state == "fall":
        left_hand = hand("left hand", near)
    else:
        left_hand = grip("left hand", near, (near[0] - 6.5, near[1]), -math.pi / 2, False)
    out += arm("left arm", near_shoulder, near, way(near_shoulder, near), near_elbow) + fair(left_hand)
    return out + left + (shield if p["turn"] >= 0.5 else []), kept


def macro():
    return frames_macro("viking", (WIDE, HIGH), MOVES, drawn, "2f5378")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    written(sys.argv[1], macro())

# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the moves of the legionary: legionary_animation.py <out.macro>

The moves follow one another. He stands with the pilum and marches with it. He throws it, and his hand is then empty. He
draws the gladius, strikes with the shield and the blade, and goes down behind the shield.
"""

import math
import sys

from duelist_animation import TURN, frames_macro, played
from duelist_figure import ANKLE, FOREARM, HEAD, HIP_HIGH, SHOULDER_HIGH, TALL, UPPER_ARM, blade, easy_elbow, grip, hand, head_side, neck, raised_elbow, roll, shaft_arm, steady, stride, stride_drop, stride_surge, stride_weight
from legionary_dressed import (GLADIUS, PILUM, SHIELD_HIGH, arm, body_side, helmet_side, leg, pilum, scarf, scutum_face, scutum_side, sheath, shoulder_plates, to_head)
from macro_layers import moved, written

WIDE, HIGH, GROUND, MIDDLE = 400, 312, 296, 244

# `far` is the right hand from its shoulder, and `near` the left hand, which has the shield. `point` turns the weapon up
# from the line to the left, and `held` is the part of the pilum behind the hand. `turn` tilts the shield. A foot is a
# place from MIDDLE with its height. `fly` is how far the pilum is from the hand that threw it, and `duck` lowers the head.
#
# `whip` is the part of a throw in which the elbow goes before the hand. `elbow` is its place from the shoulder
# `twist` turns the left hip forward and the left shoulder back
GUARD = {"body": 0.0, "drop": 7.0, "lean": 0.0, "twist": 0.0, "far": (26.0, -19.0), "near": (-46.5, 30.0), "point": 0.05, "held": 0.40, "turn": 0.06,
         "lead": (-25.0, 0.0), "rear": (31.0, 0.0), "fly": 0.0, "duck": 0.0, "whip": 0.0, "elbow": (-4.0, -15.0), "weapon": "pilum"}


def pose(base=None, **changes):
    return dict(base or GUARD, **changes)


EMPTY = pose(far=(12, 38), point=0.0, weapon="none")
ARMED = pose(far=(15, 35), point=0.10, weapon="gladius")


def steps(first, *moves):
    """A move from the pose `first`. The weapon of a step is there from its first frame."""
    numbers = [({key: value for key, value in to.items() if key != "weapon"}, count, time, way) for to, count, time, way in moves]
    start = {key: value for key, value in first.items() if key != "weapon"}
    words = [to["weapon"] for to, count, _, _ in moves for _ in range(count)]
    return [(time, dict(where, weapon=word)) for (time, where), word in zip(played(numbers, start), words)]


def rest():
    out = []
    for frame in range(8):
        t = TURN * frame / 8
        out.append((110, pose(drop=7 + 1.2 * math.sin(t), point=0.05 + 0.02 * math.sin(t), far=(26, -19 + 0.8 * math.sin(t)), near=(-46.5, 30 + 0.8 * math.sin(t + 0.6)))))
    return out


def march():
    """Two steps. The pilum is on his shoulder, and the face of the shield is at his side."""
    out = []
    for frame in range(12):
        t = frame / 12
        feet = stride(t), stride(t + 0.5)
        out.append((78, pose(body=stride_surge(t), drop=stride_drop(t), lean=-1, twist=math.cos(TURN * t), lead=feet[0], rear=feet[1], far=(-29 - 3 * math.cos(TURN * t), 22 + stride_weight(t)), point=math.pi - 0.72 - 0.012 * stride_weight(t),
                             held=0.24, near=(-5, 58 + 0.8 * stride_weight(t)), turn=0.02 * math.sin(TURN * t), weapon="march")))
    return out


MOVES = (
    ("guard", rest()),
    ("march", march()),
    ("throw", steps(
        GUARD,
        (pose(body=-9, drop=11, lean=-6, far=(36, -21), point=0.20, near=(-50, 22), turn=0.0, lead=(-22, 9)), 3, 75, "soft"),
        (pose(body=-10, drop=12, lean=-7, far=(38, -20), point=0.24, near=(-51, 20), turn=-0.02, lead=(-24, 10)), 1, 120, "soft"),
        (pose(body=10, drop=12, lean=3, far=(4, -36), point=0.16, near=(-45, 30), lead=(-54, 0), whip=1.0), 2, 45, "fast"),
        (pose(body=20, drop=14, lean=10, far=(-34, -40), point=0.06, near=(-42, 34), lead=(-56, 0), fly=6, whip=1.0, elbow=(-22, -14)), 1, 45, "fast"),
        (pose(body=25, drop=16, lean=14, far=(-54, -6), point=0.03, near=(-40, 36), lead=(-56, 0), fly=95, whip=1.0, elbow=(-33, -10)), 1, 45, "fast"),
        (pose(body=27, drop=17, lean=15, far=(-46, 24), point=0.0, near=(-40, 36), lead=(-56, 0), fly=230, whip=1.0, elbow=(-30, 1)), 1, 60, "fast"),
        (pose(EMPTY, body=27, drop=17, lean=14, far=(-30, 38), near=(-42, 35), lead=(-56, 0)), 2, 80, "soft"),
        (EMPTY, 4, 75, "soft"))),
    ("draw", steps(
        EMPTY,
        (pose(EMPTY, far=(-3, 47), lean=1, near=(-47, 29)), 2, 70, "soft"),
        (pose(ARMED, far=(0, 30), lean=1, near=(-47, 28), point=-1.45), 2, 60, "fast"),
        (pose(ARMED, far=(20, -6), lean=-2, point=-0.95, near=(-47, 28)), 2, 60, "fast"),
        (pose(ARMED, far=(33, 4), lean=-1, point=0.45, near=(-46.5, 30)), 2, 60, "soft"),
        (ARMED, 2, 80, "soft"))),
    ("strike", steps(
        ARMED,
        (pose(ARMED, body=-5, drop=11, lean=-3, far=(24, 26), near=(-38, 34), turn=0.10), 2, 65, "soft"),
        # the boss goes first, and the blade comes past the edge of the shield
        (pose(ARMED, body=16, drop=12, lean=8, far=(26, 22), near=(-60, 18), turn=-0.06, lead=(-50, 0)), 2, 45, "fast"),
        (pose(ARMED, body=17, drop=12, lean=8, far=(26, 22), near=(-61, 18), turn=-0.07, lead=(-50, 0)), 1, 90, "soft"),
        (pose(ARMED, body=27, drop=16, lean=12, far=(-59, 12), point=0.02, near=(-43, 34), turn=0.12, lead=(-58, 0)), 2, 45, "fast"),
        (pose(ARMED, body=28, drop=16, lean=12, far=(-59.5, 12), point=0.02, near=(-43, 34), turn=0.12, lead=(-58, 0)), 1, 170, "soft"),
        (pose(ARMED, body=12, drop=11, lean=4, far=(0, 34), near=(-46, 30), lead=(-42, 4)), 2, 70, "soft"),
        (ARMED, 2, 75, "soft"))),
    ("brace", steps(
        ARMED,
        (pose(ARMED, body=4, drop=47, lean=10, far=(18, 30), near=(-42, 16), turn=0.0, lead=(-28, 0), rear=(36, 0), duck=9), 3, 55, "fast"),
        (pose(ARMED, body=4, drop=48, lean=10, far=(18, 30), near=(-42, 15), turn=0.0, lead=(-28, 0), rear=(36, 0), duck=10), 2, 130, "soft"),
        # something strikes the shield
        (pose(ARMED, body=-5, drop=50, lean=6, far=(18, 29), near=(-36, 13), turn=0.07, lead=(-28, 0), rear=(36, 0), duck=12), 1, 50, "fast"),
        (pose(ARMED, body=3, drop=48, lean=10, far=(18, 30), near=(-42, 15), turn=0.0, lead=(-28, 0), rear=(36, 0), duck=10), 3, 80, "soft"),
        (ARMED, 4, 75, "soft"))),
)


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
    chin = top - ((TALL - HEAD) - SHOULDER_HIGH) + p["duck"]
    slope = p["lean"] / (hip - top)
    shoulder_x = x - p["lean"]

    def leaned(px, py):
        return (px - slope * (hip - py), py) if py < hip else (px, py)

    far_shoulder, near_shoulder = (shoulder_x + 3 - 3 * p["twist"], top + 6), (shoulder_x + 0.5 + 4 * p["twist"], top + 6)
    far = (far_shoulder[0] + p["far"][0], far_shoulder[1] + p["far"][1])
    near = (near_shoulder[0] + p["near"][0], near_shoulder[1] + p["near"][1])
    angle = math.pi + p["point"]
    head_x = x - slope * (hip - chin)
    weapon, marches = p["weapon"], p["weapon"] == "march"
    out = stepped("rear leg", (x + 4 + 3 * p["twist"], hip), p["rear"])
    way = 1 if p["far"][0] > 8 and p["far"][1] < 12 else -1
    elbow = raised_elbow(far_shoulder, far, UPPER_ARM, FOREARM, way, p["whip"], p["elbow"])
    hold = (far[0] - 1, far[1] - 6)

    def held(place, turned, easy, lowest=None):
        """The right arm on a shaft. Its elbow goes on from the frame before, except in the whip of a throw."""
        old = before.get("right") if p["whip"] < 0.05 else None
        found = shaft_arm(far_shoulder, place, turned, steady(easy, old and (far_shoulder[0] + old[0], far_shoulder[1] + old[1])), UPPER_ARM, FOREARM, True, lowest)
        kept["right"] = (found[1][0] - far_shoulder[0], found[1][1] - far_shoulder[1])
        return found[:3]

    if (weapon == "pilum" and p["fly"] < 20) or marches:
        thumb = to_head(hold, angle, (head_x, chin - 17))
        easy = easy_elbow(far_shoulder, hold)
        easy = tuple(a + (far_shoulder[at] + p["elbow"][at] - a) * p["whip"] for at, a in enumerate(easy))
        far, elbow, palm = held(hold, thumb, easy)
    if weapon == "pilum":
        # the pilum that flies goes on in its own line. The thumb is on the side of the head
        gone = p["fly"]
        out += pilum(hold[0] + gone * math.cos(angle), hold[1] + gone * math.sin(angle), angle, p["held"])
        out += arm("right arm", far_shoulder, far, way, elbow)
        # the hand opens as the pilum leaves it
        out += grip("right hand", far, hold, thumb, palm) if gone < 20 else hand("right hand", far, math.atan2(far[1] - elbow[1], far[0] - elbow[0]) - 0.25)
    elif marches:
        out += arm("right arm", far_shoulder, far, way, elbow) + pilum(hold[0], hold[1], angle, p["held"]) + grip("right hand", far, hold, thumb, palm)
    elif weapon == "gladius":
        middle = (far[0] + 5.5 * math.cos(angle), far[1] + 5.5 * math.sin(angle))
        far, elbow, palm = held(middle, angle, easy_elbow(far_shoulder, middle), 10)
        out += arm("right arm", far_shoulder, far, way, elbow) + blade("gladius", middle, angle, GLADIUS * 0.86, False) + grip("right hand", far, middle, angle, palm)
    else:
        out += arm("right arm", far_shoulder, far, way, elbow) + hand("right hand", far, 2.0)
    out += stepped("lead leg", (x - 2 - 3 * p["twist"], hip), p["lead"])
    out += moved(neck(x + 0.5, chin) + body_side(x, top, hip), leaned) + sheath(x + 2, hip - 9, math.pi / 2 - 0.15, GLADIUS * 0.45, "pugio")
    out += arm("left arm", near_shoulder, near, -1) + (hand("left hand", near) if marches else grip("left hand", near, (near[0] - 7, near[1]), -math.pi / 2, False))
    plates = moved(shoulder_plates(x + 1, top + 1, 1), leaned)
    out += plates if marches else scutum_side(near[0] - 15, near[1] + 23, p["turn"]) + plates
    out += scarf(head_x, chin) + head_side(head_x - 0.5, chin) + helmet_side(head_x - 0.5, chin)
    # on the march the shield is nearer to us than his head and his shoulders
    return out + (scutum_face(near[0] + 3, near[1] + 4) if marches else []), kept


def macro():
    return frames_macro("legionary", (WIDE, HIGH), MOVES, drawn, "9c2424")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    written(sys.argv[1], macro())

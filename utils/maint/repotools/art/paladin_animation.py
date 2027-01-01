# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the moves of the paladin: paladin_animation.py <out.macro>

He looks to the left. The moves are a guard, a walk, a blow from above, a sweep, and a call of the light.
"""

import math
import sys

from duelist_animation import TURN, frames_macro, trailed
from duelist_figure import ANKLE, FOREARM, HEAD, HIP_HIGH, SHOULDER_HIGH, TALL, UPPER_ARM, easy_elbow, grip, hand, joint, roll, shaft_arm, steady, stride_weight
from hero_parts import farther
from macro_layers import curve, ellipse, moved, painted, ribbon, written
from weapon_weight import bent, carried, driven, ended, flowing, nodded, recovered, struck, swung
from paladin_dressed import HAMMER, LIGHT, LIGHT_WARM, STEEL_HAND, arm, body_side, cape, hammer, helmet_side, leg, pauldron
from viking_animation import steps
from thrown_arm import Arm
from walk_frames import LEAN, STILL, Hips, walk

WIDE, HIGH, GROUND, MIDDLE = 570, 384, 368, 352
# the size of a hand in plate, and the smallest angle of a wrist in a swing
BIG, SWING_LOW = 1.06, 12

# `foot` is the end of the haft from his shoulders, and `angle` its direction. `near` and `far` are the places of the left and
# the right hand on the haft, and `away` is the part of the haft that shows. A foot of his is a place from MIDDLE with its
# height. `light` is the size of the light of the hammer. `burst` is the part of a burst of light at the ground, and `at` is
# its place from MIDDLE. `swing` moves the cape
#
# `twist` turns the left hip forward and the left shoulder back, and `nod` turns the head
#
# `wrist` turns the left hand forward from the line of its forearm
GUARD = {"body": 0.0, "drop": 9.0, "lean": 0.0, "twist": 0.0, "foot": (-41.0, 20.0), "angle": -0.64, "near": 14.0, "far": 84.0, "away": 1.0, "lead": (-29.0, 0.0), "rear": (33.0, 0.0),
         "left": (-4.0, 55.0), "light": 1.0, "burst": 0.0, "at": -200.0, "swing": 0.0, "nod": 0.0, "wrist": 0.0, "state": "hammer"}
GUARD.update(STILL)


def pose(base=None, **changes):
    return dict(base or GUARD, **changes)


def rest():
    out = []
    for frame in range(8):
        t = TURN * frame / 8
        out.append((115, pose(drop=9 + 1.3 * math.sin(t), foot=(-41, 20 + 0.9 * math.sin(t)), angle=-0.64 + 0.016 * math.sin(t), light=1 + 0.13 * math.sin(t), swing=2 * math.sin(t - 0.9))))
    return out


def strolled():
    """Two steps. His right hand has the hammer on his shoulder, and his left arm goes with the steps."""
    swung_arm = Arm(16 * 63)
    return walk(pose(lean=LEAN, far=16.0, state="walk"), 63, foot=lambda t: (-41 - 3 * math.cos(TURN * t), 24 + stride_weight(t)), angle=lambda t: -0.70 + 0.014 * stride_weight(t),
                left=swung_arm.wrist, wrist=swung_arm.turn, swing=lambda t: 7 + 4 * math.sin(2 * TURN * t))


def heavy(frames, hit=None):
    """A move with the weight of the hammer in it. `hit` is the key of a blow on the ground."""
    def at(where, along):
        return (-where["body"] - where["lean"] + where["foot"][0] + along * where["away"] * math.cos(where["angle"]),
                where["drop"] + where["foot"][1] + along * where["away"] * math.sin(where["angle"]))

    frames = recovered(driven(carried(frames if hit is None else ended(frames, hit), lambda where: at(where, HAMMER - 25), "foot", 0.15, 1.0, hit), 1.0, hit), GUARD)
    frames = flowing(frames, GUARD, ("foot", "angle", "near", "far", "away"))
    return trailed(frames if hit is None else struck(frames, lambda where: at(where, HAMMER - 13), hit))


HIGH_BACK = pose(body=-9, drop=9, lean=-9, **swung(40, -1.107, -0.42, 12), lead=(-22, 8), light=1.25)
DOWN = pose(body=24, drop=29, lean=17, **swung(59, -3.70, -3.72), lead=(-62, 0), rear=(37, 0), light=1.7)
ALOFT = pose(drop=3, foot=(-38, -4), angle=-1.57, near=14, far=40, lead=(-27, 0), rear=(27, 0), light=1.9, at=-46.0)
PLANTED = pose(drop=15, lean=3, foot=(-46, 133), angle=-1.57, near=98, far=124, lead=(-30, 0), rear=(33, 0), light=1.5, at=-49.0)

MOVES = (
    ("guard", rest()),
    ("walk", strolled()),
    ("smash", heavy(steps(
        GUARD,
        (pose(body=-5, drop=12, lean=-4, foot=(-34, 0), angle=-0.62, near=14, far=54), 2, 85, "soft"),
        (HIGH_BACK, 3, 85, "soft"), (dict(HIGH_BACK, angle=-0.34, lead=(-24, 9), light=1.5), 1, 150, "soft"),
        # the hammer starts near him and slow. Its weight pulls his arms out as it becomes fast
        (pose(body=-2, drop=8, lean=-4, **swung(47, -1.75, -1.20), lead=(-44, 9), light=1.5), 1, 85, "fast"),
        (pose(body=9, drop=12, lean=5, **swung(57, -2.30, -2.05), lead=(-58, 4), light=1.5), 1, 58, "fast"),
        (pose(body=19, drop=20, lean=13, **swung(62, -3.08, -2.90), lead=(-62, 0), rear=(37, 0), light=1.6), 1, 46, "fast"),
        (dict(DOWN, burst=0.12), 1, 48, "fast"), (dict(DOWN, drop=31, burst=0.34), 1, 60, "soft"), (dict(DOWN, drop=30, burst=0.95, light=1.2), 5, 65, "soft"),
        (pose(body=14, drop=17, lean=8, foot=(-2, 34), angle=-3.0, near=14, far=36, lead=(-56, 0), rear=(36, 0)), 2, 85, "soft"),
        (pose(body=3, drop=11, lean=1, foot=(-26, 16), angle=-1.7, near=14, far=40, lead=(-36, 5)), 2, 85, "soft"),
        (GUARD, 4, 80, "soft")), "burst")),
    ("sweep", heavy(steps(
        GUARD,
        (pose(body=-8, drop=17, lean=-4, foot=(-8, 44), angle=0.16, near=10, far=40, lead=(-26, 0)), 4, 70, "soft"),
        (pose(body=-9, drop=18, lean=-5, foot=(-7, 44), angle=0.20, near=10, far=40, lead=(-26, 0), light=1.4), 1, 120, "soft"),
        (pose(body=-3, drop=19, lean=-1, **swung(48, 1.35, 0.55, away=0.80), lead=(-38, 5), light=1.4), 1, 80, "fast"),
        (pose(body=7, drop=21, lean=5, **swung(54, 1.85, 1.30, away=0.50), lead=(-56, 0), light=1.5), 1, 55, "fast"),
        (pose(body=17, drop=22, lean=11, **swung(60, 2.35, 2.10, away=0.62), lead=(-60, 0), light=1.5), 1, 46, "fast"),
        (pose(body=24, drop=21, lean=15, **swung(63, 2.75, 2.82), lead=(-60, 0), light=1.4), 1, 45, "fast"),
        # it goes on and up, and it pulls him with it
        (pose(body=27, drop=18, lean=17, **swung(60, 3.10, 3.32), lead=(-60, 0)), 2, 70, "soft"),
        (pose(body=24, drop=18, lean=13, **swung(56, 2.95, 3.18), lead=(-60, 0)), 2, 100, "soft"),
        (pose(body=8, drop=14, lean=4, foot=(-16, 30), angle=3.9, near=14, far=40, lead=(-42, 4)), 3, 80, "soft"),
        (pose(angle=-0.64 + TURN), 4, 80, "soft")))),
    ("light", ended(steps(
        GUARD,
        (pose(drop=12, foot=(-36, 14), angle=-1.35, near=14, far=42, light=1.2, at=-46.0), 2, 80, "soft"),
        # he holds the hammer up, and its light becomes larger
        (ALOFT, 3, 90, "soft"), (pose(ALOFT, drop=2, light=2.6), 3, 100, "soft"),
        # the foot of the hammer strikes the ground, and the light goes out from it
        (pose(PLANTED, burst=0.08, light=2.0), 2, 50, "fast"), (pose(PLANTED, drop=16, burst=0.95, light=1.2, swing=10), 6, 70, "soft"),
        (pose(PLANTED, drop=14, light=1.0), 1, 120, "soft"),
        (pose(drop=11, foot=(-40, 40), angle=-1.50, near=30, far=66), 2, 85, "soft"),
        (GUARD, 3, 85, "soft")), "burst")),
)


def burst(x, ground, part):
    """A burst of light at the ground. `part` goes from 0 to 1: rings go out on the ground, and rays go up and become thin."""
    if part <= 0.01 or part >= 0.94:
        return []
    fade = 1 - part
    out = ["new-layer burst of light", "tool-opacity %d" % max(30, int(235 * fade)), "ink-alpha-compositing"]
    for start, color in ((0.0, LIGHT_WARM), (0.22, LIGHT)):
        size = 128 * max(0.0, part - start) ** 0.6
        if size > 8:
            ring = ellipse(x, ground - 1, size, size * 0.17, 40)
            out += painted(color, ribbon(ring + ring[:1], [1.0 + 3.4 * fade] * (len(ring) + 1)))
    for number in range(-4, 5):
        root = x + number * (9 + 17 * part)
        long = (104 - 13 * abs(number)) * math.sin(math.pi * min(1.0, 0.18 + 0.8 * part)) * (0.8 if number % 2 else 1.0)
        wide = (5.2 - 0.5 * abs(number)) * fade + 0.5
        out += painted(LIGHT if number % 2 == 0 else LIGHT_WARM, [(root - wide, ground), (root + number * 2.5, ground - long), (root + wide, ground)])
    sparks = [[(x + step * 23 * (0.5 + part), ground - 14 - (70 + 9 * (step * step % 5)) * part)] for step in range(-4, 5)]
    out += painted(LIGHT, *[[(px - 1, py), (px, py - 2), (px + 1, py), (px, py + 2)] for ((px, py),) in sparks])
    return out + ["tool-opacity 255", "ink-simple"]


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
    state, swing = p["state"], p["swing"]
    shoulder_x, sag = x - p["lean"], 0.10 * abs(p["lean"])
    far_shoulder, near_shoulder = (shoulder_x + 2 - 3 * p["twist"], top + 6 + sag), (shoulder_x + 0.5 + 4 * p["twist"], top + 7 + sag)

    leaned = bent(p["lean"], hip, top)
    foot, angle = (shoulder_x + p["foot"][0], top + 6 + sag + p["foot"][1]), p["angle"]

    def on_haft(along):
        return foot[0] + along * p["away"] * math.cos(angle), foot[1] + along * p["away"] * math.sin(angle)

    def held(name, shoulder, place, right):
        """An arm on a shaft. Its elbow goes on from the frame before."""
        easy = steady(easy_elbow(shoulder, place), before.get(name) and (shoulder[0] + before[name][0], shoulder[1] + before[name][1]))
        found = shaft_arm(shoulder, place, angle, easy, UPPER_ARM, FOREARM, right, SWING_LOW)
        kept[name] = (found[1][0] - shoulder[0], found[1][1] - shoulder[1])
        return found[:3]

    low, high = on_haft(p["near"]), on_haft(p["far"])
    hem = GROUND - 26 - 0.5 * abs(swing)
    edge = curve([(shoulder_x, top - 4), (shoulder_x + 12, top), (x + 22 + 0.5 * swing, top + 44), (x + 42 + 1.6 * swing, hem - 6), (x + 28 + 1.4 * swing, hem), (x + 12 + swing, hem - 4), (x + 8, top + 62), (shoulder_x, top - 4)], 4)
    folds = [[(shoulder_x + 10, top + 14), (x + 20 + 1.2 * swing, hem - 8)], [(shoulder_x + 15, top + 28), (x + 33 + 1.4 * swing, hem - 9)]]
    out = burst(MIDDLE + p["at"], GROUND + 2, p["burst"]) + cape(edge, folds)
    far, far_elbow, far_palm = held("right", far_shoulder, high, True)
    out += arm("right arm", far_shoulder, far, 1, far_elbow)
    hips = Hips(p, x, hip)
    out += farther(stepped("rear leg", hips.far, p["rear"])) + stepped("lead leg", hips.near, p["lead"])
    out += moved(body_side(x, top, hip), lambda px, py: leaned(*hips.clothes(px, py)))
    out += hammer(foot, angle, p["away"], p["light"]) + grip("right hand", far, high, angle, far_palm, STEEL_HAND, BIG)
    head_x, head_y = leaned(x, chin)
    out += moved(helmet_side(head_x - 0.5, head_y), nodded(p["nod"], head_x, head_y))
    if state == "walk":
        near = (near_shoulder[0] + p["left"][0], near_shoulder[1] + p["left"][1])
        elbow = joint(near_shoulder, near, UPPER_ARM, FOREARM, -1)
        out += hand("left hand", near, math.atan2(near[1] - elbow[1], near[0] - elbow[0]) + p["wrist"], colors=STEEL_HAND) + arm("left arm", near_shoulder, near, -1, elbow)
    else:
        near, elbow, palm = held("left", near_shoulder, low, False)
        out += arm("left arm", near_shoulder, near, -1, elbow) + grip("left hand", near, low, angle, palm, STEEL_HAND, BIG)
    return out + pauldron(shoulder_x + 1 + 4 * p["twist"], top + 2 + sag, 1), kept


def macro():
    return frames_macro("paladin", (WIDE, HIGH), MOVES, drawn, "d8a232")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    written(sys.argv[1], macro())

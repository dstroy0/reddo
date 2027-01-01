# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the moves of the knight of the void: void_knight_animation.py <out.macro>

He looks to the left, and he is slow. The moves are a guard, a walk, a cleave from above, a sweep, and a stab into the ground
that brings the void up.
"""

import math
import random
import sys

from duelist_animation import TURN, frames_macro, trailed
from duelist_figure import easy_elbow, grip, hand, joint, roll, shaft_arm, steady, stride_weight
from hero_parts import farther
from macro_layers import ellipse, layer, line, moved, painted, ribbon, shaded, written
from weapon_weight import bent, carried, driven, ended, flowing, nodded, recovered, struck
from viking_animation import steps
from void_knight_dressed import (ANKLE, CHIN, FOREARM, HAND_SIZE, HIP_HIGH, IRON_HAND, SHOULDER_HIGH, UPPER_ARM, VOID, VOID_DARK, VOID_LIGHT, VOID_MID,
                                 VOID_WHITE, body_side, cape, gauntlet, greave, helmet_side, pauldron, throat_side, torn, void_sword)
from thrown_arm import Arm
from walk_frames import HIP_WALK, LEAN, STILL, Hips, walk

WIDE, HIGH, GROUND, MIDDLE = 1140, 704, 656, 680
# his size beside the other fighters, for the parts that take their bones
SIZE, STRIDE = 1.57, 1.42
# the places of his near hip and of his far hip from the middle of the body
PLACES = 0, 8

# `hold` is the place of his right hand on the grip from his shoulder, and `angle` the direction of the blade. `low` is the
# place of his left hand along the grip. `away` is the part of the blade that shows. A foot is a place from MIDDLE with its
# height. `tear` is the part of a tear of the void at the ground, and `at` is its place from MIDDLE. `pool` is the size of the void
# round the blade in the ground, and `swing` moves the cape.
#
# `twist` turns the left hip forward and the left shoulder back, and `nod` turns the head
#
# `wrist` turns the left hand forward from the line of its forearm
GUARD = {"body": 0.0, "drop": 12.0, "lean": 0.0, "hold": (-50.0, 15.0), "angle": -0.60, "low": -27.0, "away": 1.0, "lead": (-38.0, 0.0), "rear": (44.0, 0.0),
         "left": (-12.0, 88.0), "tear": 0.0, "at": -400.0, "pool": 0.0, "swing": 0.0, "twist": 0.0, "nod": 0.0, "stars": 0.0, "wrist": 0.0, "state": "one"}
GUARD.update(STILL)


def pose(base=None, **changes):
    return dict(base or GUARD, **changes)


def rest():
    out = []
    for frame in range(8):
        t = TURN * frame / 8
        out.append((140, pose(drop=12 + 1.9 * math.sin(t), hold=(-50, 15 + 1.3 * math.sin(t)), angle=-0.60 + 0.012 * math.sin(t), left=(-12, 88 + 1.5 * math.sin(t + 0.6)), swing=4 * math.sin(t - 0.9), stars=frame / 8)))
    return out


def strolled():
    """Two long steps. The hip comes down as each foot lands."""
    swung_arm = Arm(16 * 81, STRIDE)
    return walk(pose(lean=STRIDE * LEAN), 81, size=STRIDE, sole=SIZE / STRIDE, places=PLACES, hold=lambda t: (-48 - 5 * math.cos(TURN * t), 15 + 1.6 * stride_weight(t)), angle=lambda t: -0.60 + 0.012 * stride_weight(t),
                left=lambda t: swung_arm.wrist(t, UPPER_ARM, FOREARM), wrist=swung_arm.turn, swing=lambda t: 12 + 7 * math.sin(2 * TURN * t), stars=lambda t: t)


def both(**changes):
    """A pose with both hands on the grip. The sword lies farther back on his shoulder."""
    return pose(dict(GUARD, state="both", hold=(-28.0, 0.0)), **changes)


BACK = both(body=-12, drop=10, lean=-10, hold=(-32, -42), angle=-0.50, lead=(-32, 12), rear=(46, 0), swing=-8)
CLEFT = both(body=46, drop=44, lean=30, hold=(-80, 42), angle=-3.51, lead=(-98, 0), rear=(56, 0), at=-440.0)
# the point comes to us as he lifts the sword, and the blade looks shorter
LIFTED = both(drop=6, hold=(-58, -34), away=0.70, angle=TURN / 4, lead=(-34, 0), rear=(38, 0), at=-62.0)
STABBED = both(drop=34, lean=10, hold=(-54, 26), angle=TURN / 4, lead=(-52, 0), rear=(48, 0), at=-64.0, pool=1.0)


def handed(frames, take=3, leave=6):
    """The frames with a left hand that comes up to the grip at the start, and that goes down to his side at the end."""
    def on_grip(where):
        along = where["away"] * where["low"]
        # the two shoulders are not at one place
        return (where["hold"][0] + along * math.cos(where["angle"]) - 3 - 11 * where["twist"], where["hold"][1] + along * math.sin(where["angle"]))

    def between(grip, part):
        """The hand goes round his shoulder, and thus his arm keeps its length."""
        (far, turn), (home_far, home_turn) = ((math.hypot(*place), math.atan2(place[1], -place[0])) for place in (grip, GUARD["left"]))
        far, turn = far + (home_far - far) * part, turn + (home_turn - turn) * part
        return -far * math.cos(turn), far * math.sin(turn)

    out = list(frames)
    for number in range(take):
        part = 1 - (number + 1) / (take + 1)
        time, where = out[number]
        out[number] = time, dict(where, state="one", left=between(on_grip(where), part * part * (3 - 2 * part)))
    for number in range(leave):
        part = (number + 1) / leave
        time, where = out[number - leave]
        # it goes a little past his side, and then it comes to rest
        part = part * part * (3 - 2 * part) + 0.10 * math.sin(math.pi * max(0.0, 2 * part - 1))
        out[number - leave] = time, dict(where, state="one", left=between(on_grip(where), part))
    return out


def heavy(frames, hit=None, mass=0.17, swing=True):
    """A move with the weight of the sword in it, and with the stars of the blade on their way. `hit` is the key of a blow on
    the ground."""
    def at(where, along):
        return (-where["body"] - where["lean"] + where["hold"][0] + along * where["away"] * math.cos(where["angle"]),
                where["drop"] + where["hold"][1] + along * where["away"] * math.sin(where["angle"]))

    frames = carried(frames if hit is None else ended(frames, hit), lambda where: at(where, 150), "hold", mass, STRIDE, hit)
    frames = recovered(driven(frames, STRIDE, hit), GUARD, STRIDE) if swing else frames
    frames = handed(flowing(frames, GUARD, ("hold", "angle", "away", "low"), STRIDE, not swing, 6))
    frames = trailed(frames if hit is None else struck(frames, lambda where: at(where, 306), hit), 46.0, 620.0)
    return [(time, dict(where, stars=(number / 12) % 1.0)) for number, (time, where) in enumerate(frames)]


MOVES = (
    ("guard", rest()),
    ("walk", strolled()),
    ("cleave", heavy(steps(
        both(hold=GUARD["hold"]),
        (both(body=-4, drop=16, lean=-4, hold=(-34, -14), angle=-0.62), 3, 100, "soft"),
        (BACK, 4, 100, "soft"), (dict(BACK, angle=-0.42, lead=(-36, 14)), 2, 130, "soft"),
        # the sword starts near him and slow. Its speed pulls his arms out and his body after it, and each part of its way is
        # longer than the last
        (both(body=-2, drop=9, lean=-4, hold=(-42, -58), angle=-1.12, lead=(-60, 14), rear=(50, 0)), 1, 85, "fast"),
        (both(body=14, drop=14, lean=8, hold=(-70, -50), angle=-1.98, lead=(-92, 6), rear=(54, 0)), 1, 62, "fast"),
        (both(body=32, drop=28, lean=22, hold=(-90, -10), angle=-2.84, lead=(-98, 0), rear=(56, 0)), 1, 48, "fast"),
        (dict(CLEFT, tear=0.10), 1, 48, "fast"), (dict(CLEFT, drop=49, lean=33, angle=-3.53, tear=0.30), 1, 70, "soft"), (dict(CLEFT, drop=46, tear=0.97), 6, 75, "soft"),
        (both(body=22, drop=26, lean=12, hold=(-46, 34), angle=-3.0, lead=(-78, 0), rear=(52, 0)), 3, 100, "soft"),
        (both(body=4, drop=16, lean=2, hold=(-50, 8), angle=-1.6, lead=(-52, 7)), 3, 100, "soft"),
        (both(), 3, 100, "soft")), "tear")),
    ("sweep", heavy(steps(
        pose(),
        (pose(body=-6, drop=18, lean=-3, hold=(-35, 24), angle=-0.26, left=(-14, 66), lead=(-36, 0), swing=-6), 2, 95, "soft"),
        # both hands are at his hip, and the blade is behind him
        (both(body=-12, drop=24, lean=-6, hold=(12, 54), angle=0.14, lead=(-34, 0), swing=-10), 2, 95, "soft"),
        (both(body=-14, drop=26, lean=-8, hold=(14, 54), angle=0.18, lead=(-34, 0), swing=-6), 2, 110, "soft"),
        # the arc is near his hip first, and it is as long as his arms and the blade as it passes before him
        (both(body=-6, drop=27, lean=-2, hold=(4, 57), angle=0.52, away=0.80, lead=(-52, 5)), 1, 85, "fast"),
        (both(body=10, drop=30, lean=8, hold=(-22, 60), angle=1.24, away=0.40, lead=(-88, 0)), 1, 60, "fast"),
        (both(body=26, drop=32, lean=16, hold=(-62, 54), angle=2.06, away=0.48, lead=(-96, 0)), 1, 48, "fast"),
        (both(body=40, drop=31, lean=24, hold=(-87, 36), angle=2.78, lead=(-98, 0)), 1, 46, "fast"),
        # he cannot stop it at once. It goes on and up, and it pulls him forward before he holds it
        (both(body=50, drop=26, lean=27, hold=(-84, 4), angle=3.34, lead=(-98, 0), rear=(48, 0)), 2, 75, "soft"),
        (both(body=46, drop=27, lean=22, hold=(-80, 8), angle=3.22, lead=(-98, 0), rear=(48, 0)), 2, 110, "soft"),
        (both(body=18, drop=20, lean=8, hold=(-50, 14), angle=3.95, lead=(-72, 7)), 3, 95, "soft"),
        (both(angle=-0.60 + TURN), 4, 95, "soft")))),
    ("void", heavy(steps(
        both(hold=GUARD["hold"]),
        (both(drop=14, hold=(-56, 6), angle=-1.57), 2, 100, "soft"),
        # the point turns down before him
        (both(drop=12, hold=(-62, -8), angle=-3.30, away=0.84, at=-62.0), 2, 90, "soft"), (dict(LIFTED, angle=TURN / 4 - TURN), 3, 90, "soft"),
        (dict(LIFTED, drop=3, hold=(-58, -40), angle=TURN / 4 - TURN), 2, 110, "soft"),
        (dict(STABBED, angle=TURN / 4 - TURN), 2, 55, "fast"), (dict(STABBED, angle=TURN / 4 - TURN, drop=37, tear=0.97, swing=20), 8, 85, "soft"),
        (dict(STABBED, angle=TURN / 4 - TURN, drop=34), 2, 110, "soft"),
        (both(drop=10, hold=(-58, -36), away=0.70, angle=TURN / 4 - TURN, at=-62.0), 3, 90, "soft"),
        (both(drop=13, hold=(-60, 2), angle=-1.9), 3, 90, "soft"), (both(), 3, 95, "soft")), "tear", 0.08, False)),
)


def flat_hole(name, x, y, wide, high):
    """A hole of the void on the ground, with light at its edge."""
    return layer(name, painted(VOID_MID, ellipse(x, y, wide + 6, high + 3, 40)) + painted(VOID_LIGHT, ellipse(x, y, wide + 3, high + 1.6, 40)) + painted(VOID, ellipse(x, y, wide, high, 40)))


def tear(x, ground, part):
    """The void comes up through the ground. `part` goes from 0 to 1: the spikes come up fast, and then they go down."""
    if part <= 0.01 or part >= 0.96:
        return []
    up = math.sin(math.pi * min(1.0, part / 0.35) / 2) if part < 0.35 else 1 - ((part - 0.35) / 0.65) ** 1.6
    chance = random.Random(23)
    out = flat_hole("hole in the ground", x, ground, 40 + 118 * min(1.0, part * 2.2) * (1 if part < 0.6 else 1 - (part - 0.6)), 4 + 5 * up)
    places = sorted(range(-5, 6), key=lambda number: -abs(number))
    for number in places:
        long = (150 - 17 * abs(number)) * up * chance.uniform(0.72, 1.0)
        root, lean, wide = x + number * 25 + chance.uniform(-5, 5), number * 5 + chance.uniform(-6, 6), chance.uniform(9, 14) * (0.5 + 0.5 * up)
        if long < 6:
            continue
        # a spike with breaks in its sides
        shape = [(root - wide, ground), (root - wide * 0.5 + lean * 0.3, ground - long * 0.34), (root - wide * 0.7 + lean * 0.4, ground - long * 0.40), (root + lean, ground - long),
                 (root + wide * 0.3 + lean * 0.5, ground - long * 0.52), (root + wide * 0.75 + lean * 0.4, ground - long * 0.45), (root + wide, ground)]
        star = (root + lean * 0.3, ground - long * 0.3)
        out += layer("spike of the void", shaded(painted(VOID, shape), painted(VOID_DARK, ribbon([(root, ground), (root + lean * 0.6, ground - long * 0.6)], (wide * 0.4, 0.6))) + painted(VOID_LIGHT, line(shape[:4])) + painted(VOID_MID, line(shape[3:])) + painted(VOID_WHITE, [star])), VOID_DARK)
    bits = []
    for number in range(20):
        px, py, size = x + chance.uniform(-150, 150), ground - chance.uniform(30, 190) * (0.35 + part), chance.uniform(2, 5.5) * (1 - part)
        if size > 0.9:
            bits.append([(px - size, py), (px, py - 1.5 * size), (px + 0.8 * size, py), (px, py + size)])
    return out + layer("pieces of the ground", painted(VOID_DARK, *bits) + painted(VOID_LIGHT, *[line(each[:3]) for each in bits]))


def arc_of(now, last):
    """The light that the blade leaves between two frames. A fast blade leaves a wide and bright arc, and a slow one none.

    A blade is the place of its grip, its angle, and the part of it that shows.
    """
    out = ["new-layer arc of the blade"]
    speed = abs(now[1] - last[1]) if last else 0.0
    if not 0.30 < speed < 2.0:
        return out
    strong = min(1.0, speed / 0.85)
    outer, inner, edge = [], [], []
    for step in range(13):
        at = step / 12
        angle, away = last[1] + (now[1] - last[1]) * at, last[2] + (now[2] - last[2]) * at
        hold = [a + (b - a) * at for a, b in zip(last[0], now[0])]
        for line_of, along in ((outer, 346), (edge, 346 - (4 + 20 * strong * at)), (inner, 346 - (26 + 190 * strong * at))):
            line_of.append((hold[0] + along * away * math.cos(angle), hold[1] + along * away * math.sin(angle)))
    out += ["tool-opacity %d" % int(60 + 90 * strong), "ink-alpha-compositing"] + painted(VOID_MID, outer + inner[::-1])
    return out + ["tool-opacity %d" % int(110 + 110 * strong)] + painted(VOID_LIGHT, outer + edge[::-1]) + ["tool-opacity 255", "ink-simple"]


def stepped(hip, foot):
    """A leg to a foot of a pose."""
    place, up = (MIDDLE + foot[0], GROUND - ANKLE - foot[1]), foot[1]
    rolled = roll((hip[0] / SIZE, hip[1] / SIZE), (place[0] / SIZE, place[1] / SIZE), up)
    return greave(hip, place, 1, -1, foot[2] if len(foot) > 2 else rolled, up > 0.5)


def drawn(p, before):
    # the elbows of the frame before, from the shoulders
    kept, before = {}, before or {}
    x = MIDDLE - p["body"]
    top, hip, chin = GROUND - SHOULDER_HIGH + p["drop"], GROUND - HIP_HIGH + p["drop"], GROUND - CHIN + p["drop"]
    swing, angle = p["swing"], p["angle"]
    shoulder_x, sag = x - p["lean"], 0.10 * abs(p["lean"])
    far_shoulder, near_shoulder = (shoulder_x - 2 - 5 * p["twist"], top + 14 + sag), (shoulder_x + 1 + 6 * p["twist"], top + 14 + sag)

    leaned = bent(p["lean"], hip, top)
    hold = (shoulder_x + p["hold"][0], top + 14 + sag + p["hold"][1])
    low = (hold[0] + p["away"] * p["low"] * math.cos(angle), hold[1] + p["away"] * p["low"] * math.sin(angle))

    def held(name, shoulder, place, right):
        """An arm on a shaft. Its elbow goes on from the frame before."""
        easy = easy_elbow((0.0, 0.0), ((place[0] - shoulder[0]) / SIZE, (place[1] - shoulder[1]) / SIZE))
        easy = steady((shoulder[0] + SIZE * easy[0], shoulder[1] + SIZE * easy[1]), before.get(name) and (shoulder[0] + before[name][0], shoulder[1] + before[name][1]))
        found = shaft_arm(shoulder, place, angle, easy, UPPER_ARM, FOREARM, right, 15, HAND_SIZE)
        kept[name] = (found[1][0] - shoulder[0], found[1][1] - shoulder[1])
        return found[:3]

    out = tear(MIDDLE + p["at"], GROUND + 3, p["tear"])
    if p["pool"] > 0.02:
        out += flat_hole("hole of the blade", hold[0], GROUND + 3, 52 * p["pool"], 7 * p["pool"])
    kept["blade"] = hold, angle, p["away"]
    out += arc_of(kept["blade"], before.get("blade"))
    sword = void_sword(hold, angle, -1, p["stars"], p["away"])
    # the part of the blade that is below the ground does not show.
    # A blade that comes to us in a sweep is nearer to us than his legs
    near_us = p["away"] < 0.97 and 0.3 < angle < 2.9
    if p["pool"] > 0.02:
        out += ["select-box 0 0 %d %d" % (WIDE, GROUND + 4)] + sword + ["deselect-all"]
    elif not near_us:
        out += sword
    hem = GROUND - 30 - 0.4 * abs(swing)
    edge = [(shoulder_x + 2, top), (shoulder_x + 24, top + 2), (x + 44 + 0.6 * swing, top + 80), (x + 64 + 1.7 * swing, hem - 24)] + torn(x + 14 + swing, x + 66 + 1.8 * swing, hem, 5, 24, 5) + [(x + 12, top + 110)]
    out += cape(edge, [[(shoulder_x + 22, top + 30), (x + 38 + 1.3 * swing, hem - 18)], [(shoulder_x + 32, top + 60), (x + 54 + 1.5 * swing, hem - 18)]])
    far, far_elbow, far_palm = held("right", far_shoulder, hold, True)
    out += gauntlet(far_shoulder, far, -1, far_elbow) + grip("sword hand", far, hold, angle, far_palm, IRON_HAND, HAND_SIZE)
    hips = Hips(p, x, hip, STRIDE, PLACES, (4.0, STRIDE * HIP_WALK))
    out += farther(stepped(hips.far, p["rear"])) + stepped(hips.near, p["lead"])
    out += moved(body_side(x, top, hip) + throat_side(x, top), lambda px, py: leaned(*hips.clothes(px, py)))
    head_x, head_y = leaned(x, chin)
    out += moved(helmet_side(head_x - 5, head_y), nodded(p["nod"], head_x, head_y))
    if near_us:
        out += [each.replace("new-layer ", "new-layer near: ", 1) if each.startswith("new-layer ") else each for each in sword]
        out += [each.replace("new-layer ", "new-layer near: ", 1) if each.startswith("new-layer ") else each for each in grip("sword hand", far, hold, angle, far_palm, IRON_HAND, HAND_SIZE)]
    if p["state"] == "both":
        near, elbow, palm = held("left", near_shoulder, low, False)
        out += gauntlet(near_shoulder, near, -1, elbow) + grip("near hand", near, low, angle, palm, IRON_HAND, HAND_SIZE)
    else:
        near = (near_shoulder[0] + p["left"][0], near_shoulder[1] + p["left"][1])
        elbow = joint(near_shoulder, near, UPPER_ARM, FOREARM, -1)
        out += gauntlet(near_shoulder, near, -1, elbow) + hand("near hand", near, math.atan2(near[1] - elbow[1], near[0] - elbow[0]) + p["wrist"], 1, IRON_HAND, HAND_SIZE)
    # the skulls go with the chest, and then they come after it
    side = (shoulder_x + 4 + 6 * p["twist"], top + 10 + sag)
    return out + moved(pauldron(side[0], side[1], 1, -1, True), nodded(0.7 * p["nod"], *side)), kept


def macro():
    return frames_macro("void_knight", (WIDE, HIGH), MOVES, drawn, "5a21b0")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    written(sys.argv[1], macro())

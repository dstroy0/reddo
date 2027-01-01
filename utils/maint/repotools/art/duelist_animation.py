# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the moves of the duelist: duelist_animation.py <out.macro>

The moves are the guard, the advance, the walk, the feint, the parry and the lunge. A pose has the places of the hands, of the feet
and of the blades. A move is a list of poses, and each pose has the frames that lead to it. Each move begins and ends at
the guard, and thus one move can follow another.
"""

import math
import sys

from duelist_dressed import (GOLD, beard_side, boot_and_hose, cape, doublet, hat, ruff, sleeve)
from duelist_figure import (ANKLE, DIRK, HEAD, HIP_HIGH, HIPS, RAPIER, SHOULDER_HIGH, SHOULDERS, STEEL_LIGHT, TALL, blade, grip, head_side,
                            knuckle_bow, neck, roll, stride_weight)
from hero_parts import farther
from macro_layers import curve, layer, line, moved, painted, written
from walk_frames import FAR_HIP, HIP_WALK, LEAN, NEAR_HIP, STILL, Hips, walk

WIDE, HIGH, GROUND, MIDDLE = 400, 312, 296, 304
TURN = 2 * math.pi

# The guard. `body` is how far the body goes forward, `drop` how far it goes down, and `lean` how far the chest is before
# the hips. `twist` brings the rear shoulder forward. A hand is a place from its shoulder, and a foot is a place from
# MIDDLE with its height above the ground. An angle turns a blade up from the line to the left
GUARD = {"body": 0.0, "drop": 8.0, "lean": 2.0, "twist": 0.0, "hand": (-53.0, 9.0), "point": 0.06, "dirk": (-13.0, 21.0), "edge": 0.55,
         "lead": (-30.0, 0.0), "rear": (30.0, 0.0), "swing": 0.0}
GUARD.update(STILL)


def pose(**changes):
    return dict(GUARD, **changes)


# the thrust that the feint shows goes to the face, and the true one goes under the parry
SHOWN = pose(body=10, drop=9, lean=6, hand=(-63, -9), point=0.20, dirk=(-14, 18), lead=(-38, 0), swing=4)
TRUE_LOW = pose(body=45, drop=28, lean=12, twist=0.1, hand=(-64, 3), point=-0.07, dirk=(-12, 24), edge=0.9, lead=(-94, 0), swing=16)
REACH = pose(body=52, drop=31, lean=13, twist=0.0, hand=(-64.5, -3), point=0.03, dirk=(36, 44), edge=2.6, lead=(-106, 0), swing=20)
BESIDE = pose(body=4, drop=11, lean=0, hand=(-46, -2), point=1.05, dirk=(-12, 22), edge=0.35, swing=-3)
WOUND = pose(body=46, drop=17, lean=12, twist=1.0, hand=(-30, -20), point=1.30, dirk=(-63.5, 1), edge=0.02, lead=(-82, 0), rear=(-4, 0), swing=18)

# each step: the pose, its frames, the time of a frame, and the way to it: "soft" starts and stops slowly, "fast" strikes
MOVES = (
    ("feint", (
        # two light beats test the other blade
        (pose(hand=(-56, 5), point=0.30), 2, 70, "soft"), (pose(hand=(-55, 9), point=-0.02), 1, 60, "fast"),
        (pose(hand=(-56, 5), point=0.26), 1, 60, "fast"), (SHOWN, 2, 50, "fast"), (dict(SHOWN, body=11), 1, 150, "soft"),
        (pose(body=12, drop=16, lean=6, hand=(-54, 4), point=-0.42, lead=(-46, 3), swing=6), 2, 50, "soft"),
        (TRUE_LOW, 2, 45, "fast"), (dict(TRUE_LOW, body=46), 1, 190, "soft"), (GUARD, 4, 75, "soft"))),
    ("parry", (
        (BESIDE, 2, 50, "fast"), (dict(BESIDE, point=1.16, hand=(-44, -5)), 1, 110, "soft"),
        (pose(body=26, drop=13, lean=6, twist=0.45, hand=(-36, -14), point=1.25, dirk=(-38, 6), edge=0.2, lead=(-72, 6), rear=(22, 0), swing=8), 2, 55, "soft"),
        (WOUND, 2, 45, "fast"), (dict(WOUND, body=47), 1, 190, "soft"),
        (pose(body=20, drop=11, lean=3, twist=0.3, hand=(-46, 0), point=0.5, dirk=(-24, 14), edge=0.4, lead=(-50, 4), rear=(20, 0), swing=-6), 2, 75, "soft"),
        (GUARD, 2, 80, "soft"))),
    ("lunge", (
        (pose(body=-7, drop=14, lean=-1, hand=(-44, 11), point=0.02, dirk=(-14, 20), swing=-5), 3, 70, "soft"),
        (pose(body=10, drop=18, lean=8, hand=(-64, -3), point=0.02, dirk=(-2, 28), edge=1.4, lead=(-66, 8), swing=8), 1, 45, "fast"),
        (REACH, 1, 45, "fast"), (dict(REACH, body=53, swing=14), 2, 110, "soft"),
        (pose(body=14, drop=15, lean=3, hand=(-56, 6), point=0.08, dirk=(-8, 26), edge=0.9, lead=(-54, 4), swing=-7), 2, 70, "soft"), (GUARD, 2, 80, "soft"))),
)


def rest():
    """The guard with its breath, and with a small circle of the point."""
    out = []
    for frame in range(8):
        t = TURN * frame / 8
        out.append((100, pose(drop=8 + 1.3 * math.sin(t), lean=2 + 0.5 * math.sin(t), point=0.06 + 0.035 * math.sin(t), hand=(-53 + 1.2 * math.cos(t), 9 + 1.0 * math.sin(t)),
                              dirk=(-13, 21 + 1.0 * math.sin(t + 0.8)), edge=0.55 + 0.05 * math.cos(t), swing=1.5 * math.sin(t - 0.9))))
    return out


def advance():
    """A step of the fence: the lead foot goes, then the rear foot comes after it. The ground goes by below him."""
    out = []
    for frame in range(8):
        t = frame / 8
        # a foot in the air goes forward, and a foot on the ground goes back with the ground
        def foot(start, home):
            part = (t - start) % 1.0
            return (home + 7 - 14 * part / 0.35, 5 * math.sin(math.pi * part / 0.35)) if part < 0.35 else (home - 7 + 14 * (part - 0.35) / 0.65, 0.0)

        out.append((75, pose(drop=8 + 1.5 * math.cos(2 * TURN * t), lean=4, lead=foot(0.0, -30), rear=foot(0.4, 30), point=0.06 + 0.02 * math.sin(TURN * t),
                             hand=(-55, 8 + 1.2 * math.cos(2 * TURN * t)), swing=6 + 3 * math.sin(TURN * t))))
    return out


def strolled():
    """Two steps of a walk with the two blades before him. He is not in a fight yet, and his feet pass each other."""
    return walk(pose(lean=LEAN), 62, hand=lambda t: (-48 - 1.5 * math.cos(TURN * t), 20 + stride_weight(t)), point=lambda t: 0.16 + 0.02 * stride_weight(t),
                dirk=lambda t: (-12 + 2 * math.cos(TURN * t), 30 + stride_weight(t)), edge=lambda t: 0.50 + 0.02 * stride_weight(t), swing=lambda t: 8 + 3 * math.sin(2 * TURN * t))


def speeds(places, times, ways):
    """The speed of one number as it comes to each pose, and as it goes from it.

    It keeps its speed through a pose where it goes on the same way, and it stops where it turns back. A "fast" step that
    ends its way comes to its pose with its full speed, as a blow does.
    """
    slopes = [(b - a) / time for a, b, time in zip(places, places[1:], times)]
    into, out = [0.0] * len(places), [0.0] * len(places)
    for at in range(1, len(places) - 1):
        before, after = slopes[at - 1], slopes[at]
        through = 2 * before * after / (before + after) if before * after > 0 else 0.0
        into[at] = out[at] = through
        if ways[at - 1] == "fast" and abs(through) < 0.5 * abs(before):
            into[at] = 0.9 * before
    return into, out


def played(steps, last=GUARD):
    """The frames of a move as (time, pose). `last` is the pose before its first step."""
    poses, times, ways = [last] + [to for to, *_ in steps], [count * time for _, count, time, _ in steps], [way for *_, way in steps]
    lines = {}
    for key, value in last.items():
        for part in range(len(value)) if isinstance(value, tuple) else (None,):
            places = [each[key] if part is None else each[key][part] for each in poses]
            lines[key, part] = (places,) + speeds(places, times, ways)
    out = []
    for number, (_, count, time, _) in enumerate(steps):
        for frame in range(1, count + 1):
            at, long, pose_now = frame / count, times[number], {}
            for (key, part), (places, into, going) in lines.items():
                first, end = places[number], places[number + 1]
                value = (first * (1 + 2 * at) * (1 - at) ** 2 + end * at * at * (3 - 2 * at)
                         + long * (going[number] * at * (1 - at) ** 2 - into[number + 1] * at * at * (1 - at)))
                if part is None:
                    pose_now[key] = value
                else:
                    pose_now[key] = pose_now.get(key, ()) + (value,)
            out.append((time, pose_now))
    return out


def trailed(frames, gain=34.0, swing_time=430.0):
    """The frames with a cape that comes after the body. It hangs as a weight on a spring. It stays behind as the
    body goes. As the body stops it swings past it, and then it comes to rest."""
    out, place, speed, pull = [], 0.0, 0.0, (TURN / swing_time) ** 2
    last = frames[-1][1]["body"] + frames[-1][1]["lean"]
    for time, where in frames:
        now = where["body"] + where["lean"]
        behind = max(-34.0, min(34.0, gain * (now - last) / time))
        for _ in range(int(time / 5)):
            speed += 5 * (pull * (behind - place) - 2 * 0.28 * math.sqrt(pull) * speed)
            place += 5 * speed
        last = now
        out.append((time, dict(where, swing=place)))
    return out


def drawn(p, before):
    """The layers of a pose. `before` is the line of the rapier in the frame before, for the light that its speed leaves."""
    x = MIDDLE - p["body"]
    hip, top = GROUND - HIP_HIGH + p["drop"], GROUND - SHOULDER_HIGH + p["drop"] + 1
    chin = top - ((TALL - HEAD) - SHOULDER_HIGH)
    lean, swing = p["lean"], p["swing"]
    slope = lean / (hip - top)

    def leaned(px, py):
        return px - slope * (hip - py) if py < hip else px, py

    shoulder_x, going = x - lean, p["hips"]
    # in a walk the chest turns a little against the hips
    twist = p["twist"] * (1 - 1.12 * going)
    lead = (shoulder_x - SHOULDERS + 4 + 9 * twist, top + 5)
    rear = (shoulder_x + SHOULDERS + 1 - 25 * twist, top + 4)
    wrist = (lead[0] + p["hand"][0], lead[1] + p["hand"][1])
    angle = math.pi + p["point"]
    middle = (wrist[0] + 5.5 * math.cos(angle), wrist[1] + 5.5 * math.sin(angle))
    now = (middle, (middle[0] + (RAPIER + 6) * math.cos(angle), middle[1] + (RAPIER + 6) * math.sin(angle)))

    light = ["new-layer trail"]
    if before and math.hypot(now[1][0] - before[1][0], now[1][1] - before[1][1]) > 14:
        # the way of the point from its last place, and the blade below it: wide at the blade and thin at the last place
        old_angle, new_angle = (math.atan2(b[1] - a[1], b[0] - a[0]) % TURN for a, b in (before, now))
        way = []
        for step in range(9):
            at = step / 8
            turned = old_angle + (new_angle - old_angle) * at
            hilt = [a + (b - a) * at for a, b in zip(before[0], now[0])]
            way.append((hilt, turned, at))
        outer = [(hilt[0] + (RAPIER + 6) * math.cos(turned), hilt[1] + (RAPIER + 6) * math.sin(turned)) for hilt, turned, _ in way]
        inner = [(hilt[0] + (RAPIER + 6) * (1 - 0.55 * at) * math.cos(turned), hilt[1] + (RAPIER + 6) * (1 - 0.55 * at) * math.sin(turned)) for hilt, turned, at in way]
        light += ["tool-opacity 80", "ink-alpha-compositing"] + painted(STEEL_LIGHT, outer + inner[::-1]) + ["tool-opacity 255", "ink-simple"]

    def hung(along, down):
        """A place of the cape. Its lower part swings more."""
        return shoulder_x + along + swing * (max(down, 0) / 40) ** 1.3, top + down - 0.25 * max(swing, 0) * (max(down, 0) / 60)

    edge = curve([hung(*place) for place in ((2, -5), (24, 0), (40, 18), (53, 46), (56, 66), (44, 66), (37, 76), (26, 70), (14, 60))], 4)
    folds = [[hung(26, 10), hung(43, 66)], [hung(33, 18), hung(52, 62)], [hung(20, 16), hung(29, 68)]]
    out = light + cape(edge, folds, [line([hung(30, 12), hung(48, 60)])])

    # in the guard his hips are to us, and in a walk they are to the left
    hips = Hips(p, x, hip, 1.0, [a + (b - a) * going for a, b in ((-HIPS + 1, NEAR_HIP), (HIPS, FAR_HIP))], (0.0, HIP_WALK))

    def leg(start, foot, way, toe):
        place, up = (MIDDLE + foot[0], GROUND - ANKLE - foot[1]), foot[1]
        if len(foot) > 2:
            # the third number is the turn of the heel in a walk
            return boot_and_hose(start, place, 1, -1, foot[2], up > 0.5)
        # the rear foot turns out to us below its knee. It stays flat as the leg pushes, and the leg becomes straight
        rear = way < 0
        return boot_and_hose(start, place, way, toe, (0.4 if rear else 0.62) * roll(start, place, up) if up > 0.5 else 0.0, up > 0.5, rear)

    out += farther(leg(hips.far, p["rear"], -1, 1)) + leg(hips.near, p["lead"], 1, -1)
    down = top + SHOULDER_HIGH
    out += moved(neck(x, chin) + doublet(x, down), lambda px, py: leaned(*hips.clothes(px, py)))
    out += sleeve(lead, wrist, -1) + blade("rapier", middle, angle, RAPIER, True) + grip("rapier hand", wrist, middle, angle, True) + knuckle_bow(middle, angle)
    out += painted(GOLD, line([(shoulder_x + 22, top - 1), (shoulder_x + 6, top + 6), (shoulder_x - 14, top + 2)]))
    head_x = x - slope * (hip - chin)
    out += ruff(head_x, chin, 12.5) + head_side(head_x, chin) + beard_side(head_x, chin) + hat(head_x + 1, chin, -1)
    dirk_wrist, dirk_angle = (rear[0] + p["dirk"][0], rear[1] + p["dirk"][1]), math.pi + p["edge"]
    hold = math.pi + 0.35 * p["edge"] if p["edge"] < 1.2 else dirk_angle
    dirk_middle = (dirk_wrist[0] + 5.5 * math.cos(hold), dirk_wrist[1] + 5.5 * math.sin(hold))
    out += sleeve(rear, dirk_wrist, -1) + blade("dirk", dirk_middle, dirk_angle, DIRK, False) + grip("dirk hand", dirk_wrist, dirk_middle, dirk_angle, False)
    return out, now


def layer_order(frames):
    """The names of the layers of all frames, from the lowest to the highest. `frames` has the names of each frame in their order.

    A name that is new goes directly above all those that are below it in its frame.
    """
    order = []
    for names in frames:
        place = 0
        for name in names:
            if name in order:
                place = max(place, order.index(name) + 1)
            else:
                order.insert(place, name)
                place += 1
    return order


def frames_macro(name, size, moves, draw, color, ordered=False):
    """The macro of some moves. Each is a name with its frames, and a frame is a time and a pose.

    `draw` gives the layers of a pose, and what the next frame needs of it. `color` is that of the tags. With `ordered` all
    layers are there from the first frame, and a part that comes later is thus not above all others.
    """
    out = ["; %s: drawn by rpx" % name, "new-sprite %d %d" % size, "contour"]
    there, tags, number = set(), [], 0
    if ordered:
        named = []
        for _, frames in moves:
            before = None
            for _, each in frames:
                lines, before = draw(each, before)
                seen, names = {}, []
                for part in (entry[len("new-layer "):] for entry in lines if entry.startswith("new-layer ")):
                    seen[part] = seen.get(part, 0) + 1
                    names.append('"%s"' % (part if seen[part] == 1 else "%s %d" % (part, seen[part])))
                named.append(names)
        there.update(layer_order(named))
        out += ["new-layer " + part for part in layer_order(named)]
    for move, frames in moves:
        tags.append("new-tag %s %d %d" % (move, number + 1, number + len(frames)))
        before = None
        for time, each in frames:
            out += (["new-empty-frame"] if number else []) + ["frame-duration %d" % time]
            number += 1
            lines, before = draw(each, before)
            seen = {}
            for entry in lines:
                if entry.startswith("new-layer "):
                    # two parts can have one name in a frame, and each then has its own layer
                    part = entry[len("new-layer "):]
                    seen[part] = seen.get(part, 0) + 1
                    part = '"%s"' % (part if seen[part] == 1 else "%s %d" % (part, seen[part]))
                    out.append(("select-layer " if part in there else "new-layer ") + part)
                    there.add(part)
                else:
                    out.append(entry)
    return out + ["foreground-color " + color] + tags


def macro():
    moves = [("guard", rest()), ("advance", advance()), ("walk", strolled())] + [(name, played(steps)) for name, steps in MOVES]
    return frames_macro("duelist", (WIDE, HIGH), moves, drawn, "27533a")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    written(sys.argv[1], macro())

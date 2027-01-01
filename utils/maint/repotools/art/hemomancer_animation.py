# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the idle, the cast and the walk of the hemomancer: hemomancer_animation.py <out.macro>

The body, its motion and the times are those of wizard 5, and the cloak is that of wizard 2. Each new part goes
with the part of wizard 5 at its place. The head goes with the ear or the hood, the blood with the hand, and the glass
with the staff.
"""

import math
import os
import sys

import hemomancer_arms as arms
import hemomancer_hands as hands
import hemomancer_parts as parts
import hemomancer_views as views
from blood_burst import burst
from hemomancer_portrait import BLOOD_IN, ROOT, STAFF_IN
from macro_layers import drop, ellipse, frames_of, line, moved, painted, recolored, ribbon, shift, written

SOURCES = os.path.join(os.path.dirname(os.path.abspath(__file__)), "wizard_sources")
TURN = 2 * math.pi
IDLE, CAST_END = 12, 32
STRIKE = 24

# the size of the blood over the hand in the cast, by its frame
SPELL_SIZE = {13: 1.0, 14: 0.92, 15: 0.8, 16: 0.66, 17: 0.55, 18: 0.5, 19: 0.62, 20: 0.8, 21: 1.0, 22: 1.18, 23: 1.34,
              31: 0.4, 32: 0.72}
# the frame of the blood burst that the hand shows
BURST = {24: 9, 25: 10, 26: 12, 27: 14, 28: 16, 29: 19, 30: 21}
MOOD = {17: "closed", 18: "closed", 19: "angry", 20: "angry", 21: "casting", 22: "casting", 23: "casting", 24: "casting",
        25: "casting", 26: "casting", 27: "angry", 28: "angry", 9: "closed"}
COLORS = dict(parts.NEW_COLORS, **{
    "1e1c2a": "17181d", "1e1623": "141518", "130e17": "0c0d10", "3d3742": "3a3c44",
    "6aff8a": parts.BLOOD_LIGHT, "c8ffd4": parts.BLOOD_WET, "ffffff": "ffe8e0",
})

def first_points(lines):
    """The points of the first stroke of a layer."""
    numbers = [int(word) for word in next(each for each in lines if each.startswith("use-tool")).split()[1:]]
    return list(zip(numbers[::2], numbers[1::2]))


def box_middle(points):
    xs, ys = [x for x, _ in points], [y for _, y in points]
    return (min(xs) + max(xs)) / 2, (min(ys) + max(ys)) / 2


def staff_ends(lines):
    """The middle of the top and of the bottom of the staff."""
    points = sorted(first_points(lines), key=lambda each: each[1])
    return box_middle(points[:2]), box_middle(points[-2:])


def on_staff(ends, mirror):
    """A move from the staff of the portrait to this staff, with its turn."""
    (top_x, top_y), (foot_x, foot_y) = ends
    length = math.hypot(foot_x - top_x, foot_y - top_y)
    down_x, down_y = (foot_x - top_x) / length, (foot_y - top_y) / length

    def move(x, y):
        across, down = (186.5 - x if mirror else x - 186.5), y - 54
        return top_x + down * down_x + across * down_y, top_y + down * down_y - across * down_x

    return move


def falling(base, t, foot):
    """Drops that come from the claw and fall."""
    out = []
    for across, start, size in ((-7, 0.0, 1.6), (6, 0.45, 2.0), (2, 0.75, 1.2)):
        part = (t + start) % 1.0
        x, y = base(186 + across, 62)
        if part < 0.3:
            shape = drop(x, y + 2 * part, size * (0.4 + 2 * part))
        else:
            shape = drop(x, min(y + 130 * (part - 0.3) ** 2, foot), size * min(1.0, 5 * (1 - part)))
        out += painted(parts.BLOOD_LIGHT, shape)
    return out


def flare(frame, base):
    """Blood that leaves the glass in lines while the cast gets its power, and a star of blood at the strike."""
    x, y = base(186, 33)
    out = []
    if 18 <= frame <= 23:
        power = (frame - 17) / 6
        for at in range(10):
            angle = TURN * at / 10 + 0.35 * frame
            near, far = 24 + 2 * (frame + at) % 5, 26 + 16 * power * (0.6 + 0.4 * ((at * 7 + frame) % 3) / 2)
            points = [(x + r * math.cos(angle + 0.02 * (r - near)), y + r * math.sin(angle + 0.02 * (r - near)))
                      for r in (near, (near + far) / 2, far)]
            out += painted(parts.BLOOD if at % 2 else parts.BLOOD_LIGHT, ribbon(points, (1.5, 0.3)))
    elif 24 <= frame <= 27:
        power = {24: 1.0, 25: 0.8, 26: 0.5, 27: 0.25}[frame]
        for at in range(8):
            angle = TURN * at / 8
            long = (44 if at % 2 == 0 else 28) * power + 10
            points = [(x + r * math.cos(angle), y + r * math.sin(angle)) for r in (6, long / 2, long)]
            out += painted(parts.BLOOD_LIGHT, ribbon(points, (4.5 * power + 0.5, 0.2)))
        if power > 0.4:
            out += painted(parts.BLOOD_WET, ellipse(x, y, 14 * power, 14 * power, 24))
            out += painted("ffe8e0", ellipse(x, y, 8 * power, 8 * power, 18))
    return out


def strokes(lines):
    """Parts of some layers, each as (name, lines without the line of its name)."""
    out = []
    for each in lines:
        if each.startswith("new-layer "):
            out.append((each[len("new-layer "):], []))
        else:
            out[-1][1].append(each)
    return out


def motion(frame):
    """The part of its loop that the blood is at. A cast has two turns, and thus it leads back into the idle."""
    return ((frame - 1) / IDLE if frame <= IDLE else 2 * (frame - IDLE - 1) / (CAST_END - IDLE) if frame <= CAST_END
            else (frame - CAST_END - 1) / 12) % 1.0


def front(frame, old, cloak):
    t = motion(frame)
    down_of = {name: box_middle(first_points(old[name]))[1] - box_middle(first_points(FIRST[name]))[1]
               for name in ("ear", "collar", "other hand")}
    head, body = round(47.5 + down_of["ear"]), round(47.5 + down_of["collar"])
    hand = round(47.5 + down_of["other hand"])
    old = dict(old, **{name: moved(old[name], STAFF_IN) for name in ("staff", "light of the staff", "ring") if name in old})
    (top_x, top_y), _ = staff_ends(old["staff"])
    base, grip = on_staff(staff_ends(old["staff"]), False), shift(round(top_x - 186.5), round(top_y - 54))

    def kept(name):
        return [(name, recolored(old[name], COLORS))]

    def new(lines, move):
        return strokes(moved(lines, move))

    out = kept("shadow") + [("cloak", recolored(cloak, COLORS, parts.FLAMES))] + kept("robe") + kept("trim of the opening")
    # the shoulders go with the body, and the wrists with the hands. Each hand is in its sleeve
    out += strokes(moved(arms.other_arm(moved(hands.open_hand(), shift(0, hand - 48)), body - 48, hand - 48), shift(0, 48)))
    out += new(parts.cut_of_hand(), shift(0, hand))
    if frame in BURST:
        out += [("burst", burst(BURST[frame], 60, 106 + hand, 0.52))]
    else:
        out += [("light of the spell", moved(recolored(old["light of the spell"], COLORS), BLOOD_IN))]
        size = 0.9 * SPELL_SIZE.get(frame, 1.0)
        out += [("spell", parts.spell_strokes(0.4 - TURN * t, t, size, 60, 131 + hand) + ["outline 1c0206"])]
    shaft = ["new-layer staff"] + recolored(old["staff"], COLORS)
    wrist_down = round(top_y - 54) - 48
    sleeve = arms.front_arm(["new-layer held"], body - 48, wrist_down)
    at = sleeve.index("new-layer held")
    out += kept("light of the staff") + new(sleeve[:at], shift(0, 48)) + new(hands.front_palm(), grip) + strokes(shaft)
    out += new(hands.front_fingers(), grip) + new(sleeve[at + 1:], shift(0, 48))
    out += new(parts.collar_back(), shift(0, body)) + kept("mantle") + new(parts.neck(), shift(0, body)) + new(parts.lapels(), shift(0, body))
    out += new(parts.head(MOOD.get(frame, "calm")), shift(0, head))
    # the glass is in front of the collar
    out += new(parts.vessel(TURN * t), base) + [("drips", falling(base, t, 284)), ("flare", flare(frame, base))]
    return out + (kept("ring") if "ring" in old else [])


def side(frame, old, cloak):
    t = motion(frame)
    first = SIDE_FIRST
    head = round(17.5 + box_middle(first_points(old["hood"]))[1] - box_middle(first_points(first["hood"]))[1])
    body = round(17.5 + box_middle(first_points(old["collar 2"]))[1] - box_middle(first_points(first["collar 2"]))[1])
    old = dict(old, **{name: moved(old[name], shift(7, 0)) for name in ("staff", "light of the staff", "hand")})
    (top_x, top_y), (foot_x, foot_y) = staff_ends(old["staff"])
    base = on_staff(staff_ends(old["staff"]), True)
    # the hand is on the staff at the height of the hand of wizard 5
    _, high = box_middle(first_points(old["hand"]))
    grip = shift(round(top_x + (foot_x - top_x) * (high - top_y) / (foot_y - top_y)) - 342, round(high) - 171)
    shoulder = arms.SIDE_SHOULDER[0] - 254, arms.SIDE_SHOULDER[1] + body
    out = []
    # the staff is in the near hand, and thus in front of the robe
    for name in ("shadow", "far shoe", "near shoe", "robe", "cloak", "trim of the opening", "light of the staff", "staff", "sleeve", "mantle"):
        if name == "sleeve":
            out += strokes(arms.side_arm(moved(hands.side_hand(), grip), shoulder, grip(*arms.SIDE_WRIST)))
            continue
        out += strokes(moved(hands.side_thumb(), grip)) if name == "staff" else []
        out += [(name, recolored(cloak if name == "cloak" else old[name], COLORS, parts.FLAMES if name == "cloak" else ()))]
        out += strokes(moved(parts.vessel(TURN * t), base)) if name == "staff" else []
    out += strokes(moved(views.side_neck(), shift(-254, body))) + strokes(moved(views.side_head(), shift(-254, head)))
    return out + strokes(moved(views.side_collar(), shift(-254, body))) + [("drips", falling(base, t, 284))]


def view(frame, which):
    """The layers of one view in a frame, by their names with no view before them."""
    return {name[len(which) + 1:]: lines for name, lines in frame if name.startswith(which + " ")}


OLD = frames_of(os.path.join(SOURCES, "5_necromancer_moves.macro"))
CLOAKS = frames_of(os.path.join(SOURCES, "2_pyromancer_moves.macro"))
FIRST, SIDE_FIRST = view(OLD[0], "front"), view(OLD[CAST_END], "side")


def macro():
    out = ["; 10_hemomancer: drawn by rpx", "new-sprite 256 304", "contour"]
    there = set()
    for at, frame in enumerate(OLD):
        number = at + 1
        out += ["new-empty-frame"] if at else []
        out += [each for _, lines in frame for each in lines if each.startswith("frame-duration")]
        which = "front" if number <= CAST_END else "side"
        draw = front if which == "front" else side
        for name, lines in draw(number, view(frame, which), view(CLOAKS[at], which)["cloak"]):
            lines = [each for each in lines if not each.startswith("frame-duration")]
            full = '"%s %s"' % (which, name)
            out += [("select-layer " if full in there else "new-layer ") + full] + lines
            there.add(full)
    return out + ["new-tag idle 1 12", "new-tag cast 13 32", "new-tag walk 33 44"]


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    written(sys.argv[1], macro())

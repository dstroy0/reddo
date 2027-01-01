# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write a skeleton with the bones of the stick figure, and with motions that go on top of each other.

    motion_rig.py library <out.skeleton>
    motion_rig.py person <out.skeleton>
    motion_rig.py mixes <in.skeleton> <out.skeleton>

A picture and an effect take more words:

    motion_rig.py picture <out.skeleton> <image.png> <width> <height>
    motion_rig.py effect <in.skeleton> <out.skeleton> <folder> <name> <frames> <seconds>

The word `library` gives the stick figure with each motion on its own. The word `person` gives a person with clothes on the same bones,
and `picture` gives one picture on the bones that travel. Those two have no motions yet. The word `effect` puts a skeleton into an effect
of the magic, and `mixes` adds animations that play many motions at one time.

Each motion moves only what it is about: the legs and the body, the way through the room, the arms, the face, or the color. Thus one
of each can play at one time. A motion for a layer has `layered true`, and a track or a slider puts it over the others.

The names of the bones are the contract. A character with the same bones takes each motion with `reddo import --merge`.
"""

import math
import sys

from avatar import HEAD, HIPS, INK, LEG, SHOULDERS, Avatar
from macro_layers import written

TRUNK, NECK, MIDDLE = SHOULDERS - HIPS, HEAD - SHOULDERS, 62
EDGE, DARK = "0c0b10ff", "2e2d33ff"
SIDES = ("left", "right")
ROOT, SPIN = "root", "root.spin"
BODY = SPIN + ".hips"
CHEST = BODY + ".trunk"
SKULL = CHEST + ".head"
FACE = SKULL + ".face"
UPPER = {side: "%s.arm_%s" % (CHEST, side) for side in SIDES}
FORE = {side: "%s.fore" % UPPER[side] for side in SIDES}
THIGH = {side: "%s.leg_%s" % (BODY, side) for side in SIDES}
SHIN = {side: "%s.shin" % THIGH[side] for side in SIDES}
LIMBS = [THIGH["left"], SHIN["left"], THIGH["right"], SHIN["right"], CHEST, UPPER["left"], UPPER["right"], FORE["left"], FORE["right"]]
LONG = {**{THIGH[s]: LEG for s in SIDES}, **{SHIN[s]: LEG for s in SIDES}, CHEST: TRUNK, **{UPPER[s]: 23.0 for s in SIDES}, **{FORE[s]: 21.0 for s in SIDES}}
# the parts that take the color of the body
PAINTED = [*["%s.fill" % limb for limb in LIMBS], SKULL + ".fill"]


def number(value):
    text = ("%.2f" % value).rstrip("0").rstrip(".")
    return "0" if text in ("-0", "") else text


# ---- the rig ----

def bones():
    """The bones. Each limb points along its x, and the setup pose is a person who stands."""
    still = turns(Avatar(0, 0, 1.0))
    out = ["bone root", "bone root.spin y %d" % -MIDDLE, "bone %s y %d" % (BODY, MIDDLE - HIPS), "bone %s rotation -90 length %d" % (CHEST, TRUNK), "bone %s x %d length %d" % (SKULL, TRUNK, NECK), "bone %s x %d" % (FACE, NECK)]
    for side in SIDES:
        out += ["bone %s x %d rotation %s length 23" % (UPPER[side], TRUNK, number(180 + still[UPPER[side]])), "bone %s x 23 rotation %s length 21" % (FORE[side], number(still[FORE[side]]))]
    for side in SIDES:
        out += ["bone %s rotation %s length %s" % (THIGH[side], number(90 + still[THIGH[side]]), LEG), "bone %s x %s rotation %s length %s inherit noScale" % (SHIN[side], LEG, number(still[SHIN[side]]), LEG)]
    return out


EYES = {
    "open": ["line {u}-1.0 {s} {u}1.0 {s} stroke 2"], "wide": ["circle {u}0 {s} 2.7", "circle {u}0 {s} 1.1 color eef0f6ff"], "shut": ["line {u}-0.6 {s}-1.8 {u}-1.2 {s} stroke 1.2", "line {u}-1.2 {s} {u}-0.6 {s}1.8 stroke 1.2"],
    "pain": ["line {u}2.0 {o}-1.5 {u}0 {o}1.3 stroke 1.2", "line {u}0 {o}1.3 {u}-2.0 {o}-1.5 stroke 1.2"], "dizzy": ["line {u}-1.5 {s}-1.5 {u}1.5 {s}1.5 stroke 1.2", "line {u}-1.5 {s}1.5 {u}1.5 {s}-1.5 stroke 1.2"],
    "sad": ["line {u}-1.0 {s} {u}0.2 {s} stroke 2.2", "line {u}2.2 {o}-1.6 {u}3.4 {o}1.4 stroke 1.1"], "angry": ["line {u}-1.0 {s} {u}0.2 {s} stroke 2.2", "line {u}3.6 {o}-1.8 {u}1.8 {o}1.6 stroke 1.2"],
}
MOUTHS = {
    "flat": ["line -5 -1.6 -5 1.6 stroke 1.2"], "smile": ["line -4.6 -3 -5.8 -1.2 stroke 1.2", "line -5.8 -1.2 -5.8 1.2 stroke 1.2", "line -5.8 1.2 -4.6 3 stroke 1.2"], "frown": ["line -6.4 -2.6 -5.2 -1 stroke 1.2", "line -5.2 -1 -5.2 1 stroke 1.2", "line -5.2 1 -6.4 2.6 stroke 1.2"],
    "open": ["circle -5.4 0 2.3"], "grit": ["line -5 -2.4 -5 2.4 stroke 3.2", "line -5 -1.8 -5 1.8 color eef0f6ff stroke 1"],
}


def eye_shapes(kind):
    """The two eyes. In the bone of the face, x goes up and y goes to the right."""
    out = []
    for side in (-1, 1):
        for shape in EYES[kind]:
            words = []
            for word in shape.split():
                for mark, value in (("{u}", 1.5), ("{s}", 4.1 * side), ("{o}", 4.1 * side)):
                    if word.startswith(mark):
                        part = word[len(mark):] or "0"
                        # a place from the nose turns over for the other eye
                        word = number(value + float(part) * (-side if mark == "{o}" else 1))
                words.append(word)
            out.append(" ".join(words) if "color" in words else with_color(words, DARK))
    return out


def with_color(words, color):
    """The color goes before the stroke of a line, and at the end of a circle."""
    at = words.index("stroke") if "stroke" in words else len(words)
    return " ".join(words[:at] + ["color", color] + words[at:])


def slots_and_skin(look):
    """The slots from the back to the front, and the shapes of a figure. `look` has the thickness and the shapes of each limb."""
    order = ["%s.edge" % limb for limb in LIMBS[:5]] + ["%s.fill" % limb for limb in LIMBS[:5]] + [SKULL + ".edge", SKULL + ".fill", FACE + ".eyes", FACE + ".mouth"]
    for side in SIDES:
        order += [UPPER[side] + ".edge", UPPER[side] + ".fill", FORE[side] + ".edge", FORE[side] + ".fill"]
    order = look.get("slots", order)
    out = ["slot %s attachment %s" % (each, {"eyes": "open", "mouth": "flat"}.get(each.rsplit(".", 1)[1], "shape")) for each in order]
    out += ["skin default"]
    for each in order:
        limb, part = each.rsplit(".", 1)
        if part in ("eyes", "mouth"):
            table = EYES if part == "eyes" else MOUTHS
            for kind in table:
                shapes = eye_shapes(kind) if part == "eyes" else [shape if "color" in shape else with_color(shape.split(), DARK) for shape in MOUTHS[kind]]
                out += ["attachment %s.%s region" % (each, kind), *shapes, "end"]
            continue
        out += ["attachment %s.shape region" % each, *look[part](limb), "end"]
    return out + ["end"]


def stick_edge(limb):
    return ["circle %d 0 12.5 color %s" % (NECK, DARK), "line 0 0 %d 0 color %s stroke 5.4" % (NECK, DARK)] if limb == SKULL else [] + (["line 0 0 %s 0 color %s stroke 5.4" % (LONG[limb], DARK)] if limb not in UPPER.values() else ["line 6 0 %s 0 color %s stroke 5.4" % (LONG[limb], DARK)])


def stick_fill(limb):
    return ["line 0 0 %d 0 color %sff stroke 3.4" % (NECK - 8, INK), "circle %d 0 11.5 color %sff" % (NECK, INK)] if limb == SKULL else ["line 0 0 %s 0 color %sff stroke 3.4" % (LONG[limb], INK)]


STICK = {"edge": stick_edge, "fill": stick_fill}

SKIN_TONE, HAIR, TUNIC, TUNIC_DARK, HOSE, BOOT, BELT = "e8ac84ff", "5a3420ff", "3c62b0ff", "28468aff", "4a4a5cff", "6c4428ff", "5c3a20ff"


def dressed_edge(limb):
    wide = {CHEST: 29, **{THIGH[s]: 14 for s in SIDES}, **{SHIN[s]: 13 for s in SIDES}, **{UPPER[s]: 12 for s in SIDES}, **{FORE[s]: 11 for s in SIDES}}
    if limb == SKULL:
        return ["circle %d 0 14 color %s" % (NECK, DARK), "line 0 0 %d 0 color %s stroke 9" % (NECK, DARK)]
    return ["line %s 0 %s 0 color %s stroke %s" % (4 if limb == CHEST else 0, LONG[limb] - (9 if limb == CHEST else 0), DARK, wide[limb])]


def dressed_fill(limb):
    if limb == SKULL:
        return ["line 0 0 %d 0 color %s stroke 7" % (NECK - 8, SKIN_TONE), "circle %d 0 12.6 color %s" % (NECK + 1.5, HAIR), "circle %s 0 11 color %s" % (NECK - 1.4, SKIN_TONE), "line %s -8 %s 8 color %s stroke 6" % (NECK + 8.4, NECK + 8.4, HAIR), "line %s -10.6 %s -10.6 color %s stroke 3.6" % (NECK + 1, NECK + 7, HAIR), "line %s 10.6 %s 10.6 color %s stroke 3.6" % (NECK + 1, NECK + 7, HAIR)]
    if limb == CHEST:
        return ["line -3 0 6 0 color %s stroke 25" % TUNIC_DARK, "line 4 0 35 0 color %s stroke 26" % TUNIC, "line 8 -9 32 -9 color 5c84d4ff stroke 3", "line 9 -12 9 12 color %s stroke 4" % BELT, "line 9 -1.5 9 1.5 color e0b850ff stroke 4"]
    if limb in THIGH.values():
        return ["line 0 0 %s 0 color %s stroke 11" % (LEG, HOSE)]
    if limb in SHIN.values():
        return ["line 0 0 8 0 color %s stroke 10" % HOSE, "line 9 0 %s 0 color %s stroke 10.4" % (LEG - 2, BOOT)]
    if limb in UPPER.values():
        return ["line 0 0 23 0 color %s stroke 9.4" % TUNIC]
    return ["line 0 0 13 0 color %s stroke 8.4" % TUNIC, "line 14 0 15 0 color %s stroke 7" % TUNIC_DARK, "circle 20 0 4.6 color %s" % SKIN_TONE]


DRESSED = {"edge": dressed_edge, "fill": dressed_fill}


def head_of_file(name, size=(-150, -190, 300, 210)):
    return ["; %s: the bones of the stick figure, by motion_rig.py" % name, "skeleton %s" % name, "x %d" % size[0], "y %d" % size[1], "size %d %d" % size[2:], "fps 30"]


# ---- the motions ----

def way(one, two):
    """The turn and the length of a line."""
    return math.degrees(math.atan2(two[1] - one[1], two[0] - one[0])), math.hypot(two[0] - one[0], two[1] - one[1])


def turns(who):
    """The turn of each limb in a pose of the stick figure, from a limb that goes on from the one before it. The first ones hang down."""
    lean, out = math.degrees(who.lean), {}
    for side, arm, leg in zip(SIDES, who.arms, who.legs):
        upper, fore, thigh, shin = (way(one, two)[0] for one, two in ((arm[0], arm[1]), (arm[1], arm[2]), (leg[0], leg[1]), (leg[1], leg[2])))
        out.update({UPPER[side]: upper - (lean - 90) - 180, FORE[side]: fore - upper, THIGH[side]: thigh - 90, SHIN[side]: shin - thigh})
    return {limb: value - 360 * round(value / 360) for limb, value in out.items()}


def angles(who):
    """The turns and the places of the bones in a pose of the stick figure, from the setup pose."""
    lean, still = math.degrees(who.lean), turns(Avatar(0, 0, 1.0))
    out = {CHEST + ".rotate": lean, SKULL + ".rotate": math.degrees(who.turn) - lean, BODY + ".translatey": (HIPS - who.hips[1]), FACE + ".translatex": -3.0 * who.bow, FACE + ".translatey": 1.3 * who.look}
    out.update({limb + ".rotate": value - still[limb] for limb, value in turns(who).items()})
    for side, leg in zip(SIDES, who.legs):
        out[THIGH[side] + ".scalex"], out[SHIN[side] + ".scalex"] = way(leg[0], leg[1])[1] / (LEG * who.size), way(leg[1], leg[2])[1] / (LEG * who.size)
    return out


LEGS = tuple("%s.%s" % (table[side], key) for table in (THIGH, SHIN) for side in SIDES for key in ("rotate", "scalex")) + (BODY + ".translatey",)
ARMS = {side: (UPPER[side] + ".rotate", FORE[side] + ".rotate") for side in SIDES}
BOTH = ARMS["left"] + ARMS["right"]
HEADS = (SKULL + ".rotate", FACE + ".translatex", FACE + ".translatey")
WHOLE = LEGS + (CHEST + ".rotate",) + BOTH + HEADS


def unwound(values):
    """Turns with no jump of a whole round from key to key. The first one is the nearest to 0."""
    out = []
    for value in values:
        near = out[-1] if out else 0.0
        out.append(value - 360 * round((value - near) / 360))
    return out


def thinned(times, values, near):
    """The keys that a straight line between the others does not give."""
    keep = {0, len(values) - 1}

    def split(first, last):
        worst, at = 0.0, None
        for k in range(first + 1, last):
            straight = values[first] + (values[last] - values[first]) * (times[k] - times[first]) / (times[last] - times[first])
            if abs(values[k] - straight) > worst:
                worst, at = abs(values[k] - straight), k
        if at is not None and worst > near:
            keep.add(at)
            split(first, at)
            split(at, last)

    split(0, len(values) - 1)
    return sorted(keep)


class Motion:
    """A motion as its keys: for each timeline, its times and its values."""

    def __init__(self, name, seconds, about, layered=False, steps=()):
        self.name, self.seconds, self.about, self.layered = name, seconds, about, layered
        self.lines, self.steps = {}, list(steps)

    def sampled(self, values_at, names=None, rate=30):
        """Keys from a function that gives a value for each timeline at a time from 0 to 1."""
        count = max(1, round(self.seconds * rate))
        rows = [values_at(k / count) for k in range(count + 1)]
        for name in names or rows[0]:
            values = [row[name] for row in rows]
            values = unwound(values) if name.endswith(".rotate") and not name.startswith(SPIN + ".rotate") else values
            kept = thinned([k * self.seconds / count for k in range(count + 1)], values, 0.01 if "scale" in name else 0.35)
            self.lines[name] = [(k * self.seconds / count, values[k]) for k in kept]
        return self

    def text(self):
        units = {"rotate": "deg ", "translatex": "", "translatey": "", "scalex": "", "scaley": ""}
        keys = {}
        for name, line in self.lines.items():
            bone, kind = name.rsplit(".", 1)
            for time, value in line:
                keys.setdefault(round(time, 4), []).append("%s.%s(%s%s)" % (bone, kind, units[kind], number(value) if "scale" not in kind else ("%.3f" % value).rstrip("0").rstrip(".")))
        for time, key in self.steps:
            keys.setdefault(round(time, 4), []).append(key)
        out = ["; %s" % self.about, "animation %s%s" % (self.name, " layered true" if self.layered else "")]
        for time in sorted(keys):
            out += ["time %s" % (("%.4f" % time).rstrip("0").rstrip(".") or "0"), *keys[time]]
        return out + ["end"]


def faces(eyes, mouth, time=0.0):
    return [(time, "%s.eyes.attachment(%s)" % (FACE, eyes)), (time, "%s.mouth.attachment(%s)" % (FACE, mouth))]


TURN = 2 * math.pi


def smooth(at):
    at = min(1.0, max(0.0, at))
    return at * at * (3 - 2 * at)


def posed(name, seconds, about, pose, names=WHOLE, **words):
    """A motion of a pose of the stick figure, which `pose` gives at a time from 0 to 1. It has the timelines `names` alone."""
    return Motion(name, seconds, about, **words).sampled(lambda t: {key: value for key, value in angles(Avatar(0, 0, 1.0, **pose(t))).items() if key in names}, names)


def stepping(t, far, lifts, low, lean, arm, bend, beat=1):
    """A pose of a walk or of a run to the right, in its place."""
    step = TURN * beat * t
    return dict(feet=[(far * math.cos(each), 3 + lifts * max(0.0, -math.sin(each))) for each in (step + math.pi, step)], arms=[(arm * math.cos(each), bend + (arm + 6) * math.cos(each)) for each in (step, step + math.pi)], lean=lean, sink=low + 1.6 * math.cos(2 * step), knees="right", look=1.6)


def motions():
    out = []
    # the whole body, in its place
    out.append(posed("stand", 1.6, "He stands and breathes.", lambda t: dict(sink=1 + math.sin(TURN * t), shrug=0.6 * math.sin(TURN * t), arms=((26 + math.sin(TURN * t), 14), (26 + math.sin(TURN * t), 14)))))
    out.append(posed("walk", 0.9, "He walks in his place, to the right.", lambda t: stepping(t, 14, 9, 2.5, 0.06, 25, 16)))
    out.append(posed("run", 0.56, "He runs in his place, to the right.", lambda t: stepping(t, 22, 20, 7, 0.25, 44, 72)))
    out.append(posed("sneak", 1.6, "He goes on the tips of his feet, low and slow.", lambda t: dict(stepping(t, 15, 15, 12, 0.22, 12, 0), arms=((54 + 6 * math.sin(TURN * t), 118), (62 - 6 * math.sin(TURN * t), 126)))))
    out.append(posed("crouch", 1.2, "He stays low, and he is ready.", lambda t: dict(sink=14 + math.sin(TURN * t), lean=0.16, feet=((-14, 3), (14, 3)), arms=((40, 74), (40, 74)))))
    out.append(posed("sit", 2.0, "He sits on the ground with his legs crossed.", lambda t: dict(sits=True, sink=42, arms=((40, 20), (40, 20)), lean=0.02 * math.sin(TURN * t), tilt=0.03 * math.sin(TURN * t))))
    out.append(posed("get_up", 0.4, "He gets up from the ground.", lambda t: dict(sink=36 * (1 - smooth(t)) + 1, lean=0.20 * math.sin(math.pi * t), arms=((40 - 14 * t, 20 - 6 * t),) * 2)))
    out.append(posed("jump", 0.9, "He bends down, he jumps, and his knees take the landing. The way up is in the motion `hop`.",
                     lambda t: dict(sink=15 * math.sin(math.pi * min(1.0, t / 0.24)) * (t < 0.24) + 12 * math.sin(math.pi * min(1.0, max(0.0, (t - 0.78) / 0.22))), feet=((-9, 3 + 12 * math.sin(math.pi * min(1.0, max(0.0, (t - 0.24) / 0.54)))), (9, 3 + 20 * math.sin(math.pi * min(1.0, max(0.0, (t - 0.24) / 0.54))))),
                                    arms=tuple((26 - 46 * math.sin(math.pi * min(1.0, t / 0.24)) * (t < 0.24) + 120 * math.sin(math.pi * min(1.0, max(0.0, (t - 0.2) / 0.62))), 14 + 120 * math.sin(math.pi * min(1.0, max(0.0, (t - 0.2) / 0.62)))) for _ in SIDES))))
    out.append(posed("tumble", 0.56, "His arms and legs fly out, as of a person who turns over in the air.", lambda t: dict(feet=((-15 - 3 * math.sin(TURN * t), 6), (13 + 3 * math.sin(TURN * t), 4)), sink=5, arms=((104 + 14 * math.sin(TURN * t), 128), (96 - 14 * math.sin(TURN * t), 110)))))
    out.append(posed("stagger", 1.0, "He goes back from a blow, and he sways until he has his feet.",
                     lambda t: dict(lean=-0.34 * math.exp(-3.4 * t) * math.cos(9 * t) + 0.10 * math.sin(14 * t) * (1 - t), tilt=0.12 * math.sin(14 * t + 1) * (1 - t), sink=8 * math.sin(math.pi * t) + 1, feet=((-9 - 8 * (1 - t), 3), (9 + 8 * (1 - t), 3)), arms=((26 + 50 * math.exp(-3.4 * t) * math.cos(9 * t), 14 + 60 * math.exp(-3.4 * t)), (26 + 74 * math.exp(-3.4 * t) * math.cos(9 * t), 14 + 92 * math.exp(-3.4 * t))))))

    # the way through the room: the root and the turn of the whole person alone
    def travel(name, seconds, about, way, **words):
        names = (ROOT + ".translatex", ROOT + ".translatey", SPIN + ".rotate")
        rows = lambda t: dict(zip(names, (*way(t), 0, 0, 0)[:3]))
        used = [each for k, each in enumerate(names) if any(abs(rows(at / 60)[each]) > 0.01 for at in range(61))]
        out.append(Motion(name, seconds, about, layered=True, **words).sampled(rows, used))

    travel("hop", 0.9, "The way up and down of a jump of 46 pixels.", lambda t: (0, -46 * math.sin(math.pi * min(1.0, max(0.0, (t - 0.24) / 0.54)))))
    travel("pushed", 0.26, "A blow pushes him 46 pixels to the left.", lambda t: (-46 * (1 - (1 - t) ** 2), -22 * math.sin(math.pi * t)))
    travel("thrown", 0.56, "A heavy blow throws him 100 pixels to the left, and he turns over one time.", lambda t: (-100 * (1 - (1 - t) ** 1.5), -46 * math.sin(math.pi * t), -360 * smooth(t)))
    travel("rolled", 0.7, "He rolls 110 pixels to the right.", lambda t: (110 * smooth(t), 24 * math.sin(math.pi * t) ** 0.5, 360 * smooth(t)))
    travel("dashed", 0.22, "He goes 120 pixels to the right, faster than the eye.", lambda t: (120 * smooth(t) ** 0.8, -6 * math.sin(math.pi * t)))
    travel("walked", 0.9, "The way of one turn of `walk`: 56 pixels to the right.", lambda t: (56 * t, 0))
    travel("floats", 2.0, "He floats over the ground.", lambda t: (0, -12 - 3 * math.sin(TURN * t)))
    travel("circles", 2.4, "He goes round a place, as in a wind.", lambda t: (34 * math.sin(TURN * t), -30 + 9 * math.cos(TURN * t), 9 * math.sin(TURN * t)))

    # the arms alone
    def arms(name, seconds, about, left, right):
        names = (BOTH if left and right else ARMS["left"] if left else ARMS["right"])
        out.append(posed(name, seconds, about, lambda t: dict(arms=((left or (lambda _: (26, 14)))(t), (right or (lambda _: (26, 14)))(t))), names, layered=True))

    arms("wave", 0.5, "His right arm waves.", None, lambda t: (100, 160 + 20 * math.sin(TURN * t)))
    arms("point", 1.0, "His right arm points to the right.", None, lambda t: (92 + math.sin(TURN * t), 90))
    arms("hands_up", 1.0, "His hands are up.", lambda t: (60 + 2 * math.sin(TURN * t), 164), lambda t: (60 + 2 * math.sin(TURN * t), 164))
    arms("flail", 0.4, "His arms go about over his head.", lambda t: (112 + 16 * math.sin(TURN * t), 168 + 22 * math.sin(TURN * t)), lambda t: (112 - 16 * math.sin(TURN * t), 168 - 22 * math.sin(TURN * t)))
    arms("flex", 1.0, "He shows how strong his arms are.", lambda t: (90 + 5 * math.sin(TURN * t), 186 + 6 * math.sin(TURN * t)), lambda t: (90 + 5 * math.sin(TURN * t), 186 + 6 * math.sin(TURN * t)))
    arms("clap", 0.4, "He claps.", lambda t: (44 + 10 * math.cos(TURN * t), -104 + 66 * (0.5 + 0.5 * math.cos(TURN * t))), lambda t: (44 + 10 * math.cos(TURN * t), -104 + 66 * (0.5 + 0.5 * math.cos(TURN * t))))
    arms("hold_head", 1.0, "His hands are on his head.", lambda t: (114, -152), lambda t: (114, -152))
    arms("hold_chest", 1.0, "His hands are on his chest.", lambda t: (46, -95), lambda t: (40, -72))
    arms("on_hips", 1.0, "His hands are on his hips.", lambda t: (46, -40), lambda t: (46, -40))

    # what adds to the motions under it
    def adds(name, seconds, about, values):
        out.append(Motion(name, seconds, about, layered=True).sampled(values))

    adds("breathe", 2.0, "Additive: his chest goes up and down.", lambda t: {BODY + ".translatey": math.sin(TURN * t), UPPER["left"] + ".rotate": 2 * math.sin(TURN * t), UPPER["right"] + ".rotate": -2 * math.sin(TURN * t)})
    adds("sway", 1.6, "Additive: he sways from side to side.", lambda t: {CHEST + ".rotate": 7 * math.sin(TURN * t), SKULL + ".rotate": 5 * math.sin(TURN * t - 0.7)})
    adds("nod", 0.6, "Additive: his head says yes.", lambda t: {FACE + ".translatex": -1.6 + 1.6 * math.cos(TURN * t), SKULL + ".rotate": 3 * math.sin(TURN * t)})
    shiver = (0, 1, -1, 1, -1, 0)
    out.append(Motion("shake", 0.2, "Additive: he shakes with cold, with fear or with a shock.", layered=True))
    out[-1].lines = {SPIN + ".translatex": [(k * 0.04, 1.6 * v) for k, v in enumerate(shiver)], CHEST + ".rotate": [(k * 0.04, -1.5 * v) for k, v in enumerate(shiver)]}

    # the face, and the color of the body
    for name, eyes, mouth in (("happy", "open", "smile"), ("angry", "angry", "flat"), ("scared", "wide", "open"), ("dizzy", "dizzy", "open"), ("pain", "pain", "grit"), ("asleep", "shut", "flat"), ("glad", "shut", "smile"), ("sad", "sad", "frown")):
        out.append(Motion("face_" + name, 0.0, "The face alone.", layered=True, steps=faces(eyes, mouth)))
    for name, color in (("fire", "ffc088"), ("ice", "b8e0ff"), ("storm", "a8bcff"), ("poison", "c0e888"), ("blood", "ffa0a0"), ("void", "bca4ff"), ("light", "fff0a8"), ("stone", "a8a4b0")):
        out.append(Motion("color_" + name, 0.0, "The color of the body alone.", layered=True, steps=[(0.0, "%s.rgba(%sff)" % (slot, color)) for slot in PAINTED]))
    return out


# the animations of the mixes: their seconds, and the motions from the lowest to the highest. A mark + is for one that adds
MIXES = {
    "run_and_wave": (2.24, "run", "wave", "face_happy"),
    "walk_in_fear": (1.8, "walk", "hold_head", "+shake", "face_scared"),
    "power_of_fire": (2.0, "crouch", "flex", "+shake", "face_angry", "color_fire"),
    "jump_for_joy": (0.9, "jump", "hop", "clap", "face_glad"),
    "float_in_light": (2.0, "stand", "floats", "hands_up", "+sway", "face_glad", "color_light"),
    "thrown_by_storm": (0.56, "tumble", "thrown", "+shake", "face_pain", "color_storm"),
    "sit_and_wave": (2.0, "sit", "wave", "+sway", "face_happy"),
    "sneak_with_poison": (1.6, "sneak", "hold_chest", "+sway", "face_sad", "color_poison"),
    "run_from_ghosts": (2.24, "run", "flail", "+nod", "face_scared", "color_void"),
    "walk_in_fire": (3.6, "walk", "flex", "face_angry", "color_fire", "effect_fire_aura"),
    "thrown_in_fire": (0.56, "tumble", "thrown", "face_pain", "effect_fire_aura"),
}


def library():
    return head_of_file("stick") + bones() + slots_and_skin(STICK) + [line for motion in motions() for line in motion.text()]


def mixes(path):
    """A skeleton with its motions, and a slider for each motion of the mixes. An animation of a mix gives its sliders their time."""
    with open(path, encoding="utf-8") as file:
        lines = file.read().splitlines()
    seconds, name = {}, None
    for line in lines:
        words = line.split()
        if words and words[0] == "animation":
            name = words[1]
            seconds[name] = 0.0
        elif words and words[0] == "time" and name:
            seconds[name] = float(words[1])
    used = []
    for _, *parts in MIXES.values():
        used += [part for part in parts if part not in used]
    # a motion of the whole body is the lowest, and one that adds is the highest
    layered = {line.split()[1] for line in lines if line.startswith("animation ") and "layered true" in line}
    used.sort(key=lambda part: (part.startswith("+"), part in layered))
    first = next(at for at, line in enumerate(lines) if line.startswith("animation "))
    first -= lines[first - 1].startswith(";")
    names = {part: "mix_" + part.strip("+") for part in used}
    sliders = ["slider %s animation %s%s loop true mix 0" % (names[part], part.strip("+"), " additive true" if part.startswith("+") else "") for part in used if part.strip("+") in seconds]
    out = lines[:first] + sliders + lines[first:]
    for mix, (long, *parts) in MIXES.items():
        if any(part.strip("+") not in seconds for part in parts):
            # the skeleton does not have a motion of this mix
            continue
        out += ["; %s" % ", ".join(parts), "animation mix_%s" % mix, "time 0"]
        for part in parts:
            out += ["slider %s.mix(1)" % names[part], "slider %s.time(0)" % names[part]]
        moving = [part for part in parts if seconds[part.strip("+")] > 0]
        out += ["time %s" % number(long)] + ["slider %s.time(%s)" % (names[part], number(long)) for part in moving] + ["end"]
    return out


# a frame of the effects with a person: its size, the place of the feet in it, and the height of its figure
EFFECT = (128, 176, 64, 160, 114)


def effect(path, folder, name, count, seconds):
    """The skeleton in an effect of the magic. The images of the effect are a layer behind him and a layer before him.

    The bone of the effect is the root, and thus the effect goes where he goes and it does not turn with him.
    """
    with open(path, encoding="utf-8") as file:
        lines = file.read().splitlines()
    wide, high, x, y, tall = EFFECT
    scale = (HEAD + 13) / tall
    place = "x %s y %s width %s height %s" % (number((wide / 2 - x) * scale), number((high / 2 - y) * scale), number(wide * scale), number(high * scale))
    first = next(at for at, line in enumerate(lines) if line.startswith("slot "))
    last = max(at for at, line in enumerate(lines) if line.startswith("slot "))
    skin = next(at for at, line in enumerate(lines) if line.startswith("skin "))
    art = ["attachment root.%s_%s.%s region path %s/%s_%s_ count %d start 1 digits 2 %s" % (name, side, name, folder, name, side, count, place) for side in ("behind", "front")]
    images = [] if any(line.startswith("images ") for line in lines) else ["images ."]
    at = next(at for at, line in enumerate(lines) if line.startswith("bone "))
    plays = ["; The effect %s. Its images are the layers of the sheets." % name, "animation effect_%s layered true" % name, "time 0"]
    for side in ("behind", "front"):
        plays += ["root.%s_%s.attachment(%s)" % (name, side, name), "root.%s_%s.sequence(%s loop 0 %s)" % (name, side, name, number(seconds / count) if seconds / count >= 0.01 else "0.01")]
    plays += ["time %s" % number(seconds), "root.%s_front.attachment(%s)" % (name, name), "end"]
    return lines[:at] + images + lines[at:first] + ["slot root.%s_behind" % name] + lines[first:last + 1] + ["slot root.%s_front" % name] + lines[last + 1:skin + 1] + art + lines[skin + 1:] + plays


def picture(image, wide, high):
    """One picture on the two bones that travel. It takes each motion of the way through the room."""
    name = image.replace("\\", "/").rsplit("/", 1)[1].rsplit(".", 1)[0]
    return head_of_file(name + "_on_bones") + ["images ."] + bones()[:2] + ["slot root.spin.picture attachment %s" % name, "skin default", "attachment root.spin.picture.%s region y %s width %d height %d" % (name, number(MIDDLE - high / 2), wide, high), "end"]


if __name__ == "__main__":
    words = sys.argv[1:]
    if words[:1] == ["library"] and len(words) == 2:
        written(words[1], library())
    elif words[:1] == ["person"] and len(words) == 2:
        written(words[1], head_of_file("person") + bones() + slots_and_skin(DRESSED))
    elif words[:1] == ["picture"] and len(words) == 5:
        written(words[1], picture(words[2], int(words[3]), int(words[4])))
    elif words[:1] == ["effect"] and len(words) == 7:
        written(words[2], effect(words[1], words[3], words[4], int(words[5]), float(words[6])))
    elif words[:1] == ["mixes"] and len(words) == 3:
        written(words[2], mixes(words[1]))
    else:
        sys.exit(__doc__)

# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the walk, the run and the toes of the stick fighters: fighter_moves.py <raze.skeleton>

The legs of the walk come from thrown_leg.py, the leg of the warriors. The toes press the ground, and then the leg swings by
its own weight. In the run the thigh pulls the leg ahead with the knee bent. Each foot on the ground goes back as fast as the
body goes ahead. The toes bend at the ball of the foot, and they
stay flat on the ground as the heel goes up. Each animation of the file gets the keys of its toes from the turn of its feet.

A place is in the units of the skeleton: ahead of the hip, and up from the ground. A turn is in degrees of the screen, and
a turn above 0 puts the lower end of a bone behind its upper end.
"""

import math
import re
import sys

import thrown_leg

# the bones of a leg, and the hip over the ground in the setup
THIGH, SHIN, HIP = 13.0, 10.0, 26.0
# the ball of the foot from the ankle, and its height over the ground. Then the heel from the ankle
BALL, UNDER_BALL = (4.34, 3.4), 2.0
HEEL = (-1.5, 5.4)
# the turns of the thigh, of the shin and of the foot in the setup
SETUP = {"back": (10.84, 40.82, -25.35), "front": (-33.31, 50.56, -14.94)}
LEGS = ("front", "back")
# the most that the toes bend, and the height of the ball at which they let go of the bend
BEND, CLEAR = 72.0, 5.0
RATE = 60.0

# how far the heel is up, at each seventh of the time of a foot on the ground in a run
RUN_HEEL = (0, 0, 0, 2, 12, 28, 46, 62)
# the run of the chase. First come the way of the body in a step, the steps of a cycle, and the steps of a foot on the ground.
# Then come the ankle ahead of the hip as the foot lands, and the lean of the body. Last is the leg in the air: the part of its
# time, then the turns of the thigh, of the shin and of the foot
CHASE = (3.6, 26, 7, 9.0, 6, ((0.21, -12, 94, 88), (0.42, -48, 74, 62), (0.63, -66, 26, 26), (0.84, -55, -8, -8)))
# the run of the fight, slower. One foot is always on the ground, as the foot on the ground moves the fighter
FIGHT = (1.34, 36, 18, 9.0, 1, ((0.21, -6, 86, 80), (0.42, -36, 70, 58), (0.63, -52, 30, 26), (0.84, -50, -4, -6)))
# the walk: the steps of a cycle, and how far the knees stay bent
WALK_STEPS, WALK_LOW = 40, 1.2

SHOES = re.compile(r"(attachment raze\.hip\.leg\.(back|front)\.shin\.foot\.art\.shoe region\n)((?:line .*\n)+)")


def number(value, places=3):
    text = ("%.*f" % (places, value)).rstrip("0").rstrip(".")
    return "0" if text in ("-0", "") else text


def turned(place, degrees):
    """A place on the foot after a turn, across and down."""
    cos, sin = math.cos(math.radians(degrees)), math.sin(math.radians(degrees))
    return place[0] * cos - place[1] * sin, place[0] * sin + place[1] * cos


def ankle_of(ahead, heel):
    """The ankle of a foot on the ground: how far ahead it is, and its height. `ahead` is the place of the ball."""
    if heel >= 0:
        across, down = turned(BALL, heel)
        return ahead - across, down + UNDER_BALL
    across, down = turned(HEEL, heel)
    return ahead - BALL[0] + HEEL[0] - across, down


def leg_turns(ankle, hip):
    """The turns of the thigh and of the shin that put the ankle at its place. The knee bends ahead."""
    ahead, drop = ankle[0], hip - ankle[1]
    far = math.hypot(ahead, drop)
    if far > THIGH + SHIN - 0.01:
        raise ValueError("the leg is too short by %.2f" % (far - THIGH - SHIN))
    line = math.atan2(ahead, drop)
    return (-math.degrees(line + math.acos((THIGH ** 2 + far ** 2 - SHIN ** 2) / (2 * THIGH * far))),
            -math.degrees(line - math.acos((SHIN ** 2 + far ** 2 - THIGH ** 2) / (2 * SHIN * far))))


def smooth(points, at):
    """The turns at a step, on a line through points of turns. The line has at each point the speed of the points beside it."""
    for low in range(1, len(points) - 2):
        before, one, two, after = points[low - 1:low + 3]
        if one[0] <= at <= two[0]:
            long = two[0] - one[0]
            part = (at - one[0]) / long
            return tuple((2 * part ** 3 - 3 * part ** 2 + 1) * one[axis] + (3 * part ** 2 - 2 * part ** 3) * two[axis] +
                         (part ** 3 - 2 * part ** 2 + part) * (two[axis] - before[axis]) / (two[0] - before[0]) * long +
                         (part ** 3 - part ** 2) * (after[axis] - one[axis]) / (after[0] - one[0]) * long for axis in range(1, len(one)))
    raise ValueError(at)


class Run:
    """A run."""

    def __init__(self, speed, steps, down, lands, lean, air):
        self.speed, self.steps, self.time, self.lands, self.lean = speed, steps, down, lands, lean
        ground = [(step + late,) + self.stood(step) for late, at in ((0, (down - 1, down)), (steps, (0, 1))) for step in at]
        self.air = ground[:2] + [(down + each[0] * (steps - down),) + each[1:] for each in air] + ground[2:]

    def hip(self, at):
        """The hip over the ground. It is lowest in the middle of a step, and highest between two steps."""
        return HIP - 1.2 - 1.3 * math.cos(4 * math.pi * (at - 0.5 * self.time) / self.steps)

    def heel(self, at):
        place = at / self.time * (len(RUN_HEEL) - 1)
        low = min(int(place), len(RUN_HEEL) - 2)
        return RUN_HEEL[low] + (RUN_HEEL[low + 1] - RUN_HEEL[low]) * (place - low)

    def stood(self, at):
        """The three turns of a leg whose foot is on the ground, `at` steps after it lands."""
        return leg_turns(ankle_of(self.lands + BALL[0] - self.speed * at, self.heel(at)), self.hip(at)) + (self.heel(at),)

    def leg(self, at):
        """The turns of the thigh, of the shin and of the foot, `at` steps after the foot lands."""
        at %= self.steps
        return self.stood(at) if at <= self.time else smooth(self.air, at)

    def body(self, at):
        """The turns of the parts over the hip. Each arm goes ahead with the leg of the other side."""
        turn, twice = math.cos(2 * math.pi * at / self.steps), math.cos(4 * math.pi * (at - 0.5 * self.time) / self.steps)
        late = math.cos(2 * math.pi * (at / self.steps - 0.06))
        return {"body": self.lean + 1.5 * twice, "chest": 4 + 1.2 * twice, "head": -3 - self.lean - 2 * twice, "arm.front": 16 + 46 * turn,
                "arm.front.fore": 8 + 20 * late, "arm.back": -8 - 46 * turn, "arm.back.fore": 23 - 20 * late}


class Walk:
    """The walk of the warriors, with the legs and the foot of a stick fighter."""

    steps = WALK_STEPS

    def __init__(self):
        self.size = (THIGH + SHIN) / (thrown_leg.THIGH + thrown_leg.SHIN)
        self.thrown = thrown_leg.Walk(0.0, lambda t: 0.0, 1.10, 4.0, WALK_STEPS / RATE * 1000)

    def hip(self, at):
        return THIGH + SHIN + BALL[1] + UNDER_BALL - WALK_LOW - self.size * thrown_leg.stride_drop(at / WALK_STEPS)

    def leg(self, at):
        t = at / WALK_STEPS
        ahead, up, pitch = self.thrown.foot(t)
        heel = math.degrees(pitch)
        ankle = ankle_of(self.size * (ahead - thrown_leg.stride_surge(t) - 4.0) + BALL[0], heel)
        return leg_turns((ankle[0], ankle[1] + self.size * up), self.hip(at)) + (heel,)

    def body(self, at):
        """The turns of the parts over the hip. Each arm goes ahead with the leg of the other side, and the forearm comes after."""
        turn = math.cos(2 * math.pi * (at / WALK_STEPS - 0.02))
        late, twice = math.cos(2 * math.pi * (at / WALK_STEPS - 0.10)), math.cos(4 * math.pi * (at / WALK_STEPS - 0.05))
        return {"body": -3 + 0.8 * twice, "chest": 1 + 0.8 * turn, "head": 0.6 - 0.9 * twice, "arm.front": 28 + 24 * turn, "arm.front.fore": 44 + 12 * late,
                "arm.back": 3 - 24 * turn, "arm.back.fore": 59 - 12 * late}


PARTS = {"body": "body", "chest": "body.chest", "head": "body.chest.neck.head", "arm.front": "body.chest.neck.arm.front",
         "arm.front.fore": "body.chest.neck.arm.front.fore", "arm.back": "body.chest.neck.arm.back", "arm.back.fore": "body.chest.neck.arm.back.fore"}


def animation(name, move, face):
    """The text of an animation, with a key of each bone at each step."""
    lines = ["animation " + name]
    for step in range(move.steps + 1):
        lines.append("time %s" % number(step / RATE, 5))
        if step == 0:
            neck = "raze.hip.body.chest.neck."
            lines += [neck + "head.look.face.attachment(%s)" % face, neck + "head.sway.hair.attachment(hair)", neck + "arm.front.fore.hand.attachment(fist)",
                      neck + "arm.back.fore.hand.attachment(fist)"] + ["raze.hip.leg.%s.shin.foot.ball.attachment(foot)" % leg for leg in LEGS]
        lines += ["raze.hip.%s.rotate(deg %s)" % (PARTS[part], number(turn)) for part, turn in move.body(step).items()]
        lines.append("raze.hip.translate(px 0 %s)" % number(HIP - move.hip(step)))
        for leg, late in zip(LEGS, (0, move.steps / 2)):
            thigh, shin, foot = move.leg((step + late) % move.steps)
            one, two, three = SETUP[leg]
            bone = "raze.hip.leg." + leg
            lines += ["%s.rotate(deg %s)" % (bone, number(thigh - one)), "%s.shin.rotate(deg %s)" % (bone, number(shin - thigh - two)),
                      "%s.shin.foot.rotate(deg %s)" % (bone, number(foot - shin - three))]
    return "\n".join(lines + ["end", ""])


def toes_bend(foot, ball):
    """The turn of the toes on the foot. `foot` is the turn of the foot, and `ball` is the height of its ball."""
    near = min(1.0, max(0.0, 1.0 - (ball - UNDER_BALL) / CLEAR))
    return -min(BEND, max(0.0, foot)) * near


def value_at(track, time, rest):
    """The value of a bone at a time, on a straight line between two keys."""
    if not track:
        return rest
    if time <= track[0][0]:
        return track[0][1]
    for (start, one), (end, two) in zip(track, track[1:]):
        if time <= end:
            return tuple(a + (b - a) * (time - start) / (end - start) for a, b in zip(one, two))
    return track[-1][1]


KEY = re.compile(r"raze\.(hip(?:\.leg\.\w+(?:\.shin(?:\.foot)?)?)?)\.(rotate|translate)\((?:deg|px) ([-\d. ]+)\)")


def with_toes(text):
    """The text of an animation with the keys of its toes."""
    lines = [line for line in text.split("\n") if ".foot.toes.rotate(" not in line]
    tracks, time, times = {}, 0.0, {}
    for at, line in enumerate(lines):
        if line.startswith("time "):
            time = float(line.split()[1])
            times[time] = at
        met = KEY.match(line)
        if met:
            tracks.setdefault((met[1], met[2]), []).append((time, tuple(map(float, met[3].split()))))
    after = {}
    for leg in LEGS:
        names = ["hip", "hip.leg." + leg, "hip.leg.%s.shin" % leg, "hip.leg.%s.shin.foot" % leg]
        keyed = sorted({time for name in names for kind in ("rotate", "translate") for time, _ in tracks.get((name, kind), [])} | set(list(times)[:1]))
        keys = []
        for time in keyed:
            turn, down = value_at(tracks.get(("hip", "rotate")), time, (0.0,))[0], HIP * -1 + value_at(tracks.get(("hip", "translate")), time, (0.0, 0.0))[1]
            for name, rest, long in zip(names[1:], SETUP[leg], (THIGH, SHIN, 0.0)):
                turn += rest + value_at(tracks.get((name, "rotate")), time, (0.0,))[0]
                down += turned((0.0, long), turn)[1]
            keys.append((time, number(toes_bend(turn, -down - turned(BALL, turn)[1]) - toes_rest(leg), 2)))
        for at, (time, turn) in enumerate(keys):
            # a key between two keys with its value says nothing
            if 0 < at < len(keys) - 1 and keys[at - 1][1] == turn == keys[at + 1][1]:
                continue
            if at == len(keys) - 1 and at > 0 and keys[at - 1][1] == turn:
                continue
            after.setdefault(times[time], []).append("raze.hip.leg.%s.shin.foot.toes.rotate(deg %s)" % (leg, turn))
    out = []
    for at, line in enumerate(lines):
        if at - 1 in after:
            out += after.pop(at - 1)
        out.append(line)
    return "\n".join(out)


def toes_rest(leg):
    """The turn of the toes in the setup."""
    return -max(0.0, sum(SETUP[leg]))


def shoe_parted(met):
    """A shoe as a foot that ends at its ball, and its toes."""
    lines = [line.split() for line in met[3].splitlines()]
    colors = [line[line.index("color") + 1] for line in lines]
    ink, suit, light, sole = colors[0], colors[3], colors[5], colors[9]
    lines[2][3] = lines[9][3] = number(BALL[0])
    toes = ((0.7, 0.54, 1.9, 0.84, ink, 2.68), (0.5, 1.34, 2.5, 1.34, ink, 1.68), (-0.3, 0.3, 1.8, 0.74, suit, 2.04), (0.2, 0.02, 1.6, 0.4, light, 1.1),
            (0.1, 1.5, 2.5, 1.5, sole, 1.12))
    return (met[1] + "".join(" ".join(line) + "\n" for line in lines) + "end\n" + "attachment raze.hip.leg.%s.shin.foot.toes.art.cap region\n" % met[2] +
            "".join("line %s %s %s %s color %s stroke %s\n" % (*map(number, line[:4]), line[4], number(line[5])) for line in toes))


def toes_added(text):
    """The skeleton with a bone for the toes of each foot, and with the point of the root motion on the ball of the foot."""
    text = text.replace(".shin.toe", ".shin.foot.ball").replace(".foot.ball.foot point y 14", ".foot.ball.foot point x %s y %s" % tuple(map(number, BALL)))
    for leg in LEGS:
        foot = "raze.hip.leg.%s.shin.foot" % leg
        text = re.sub(r"(bone %s .*\n)" % re.escape(foot), lambda met: met[1] + "bone %s.toes x %s y %s rotation %s\n" % (foot, *map(number, BALL), number(toes_rest(leg))), text)
        text = text.replace("slot %s.art attachment shoe\n" % foot, "slot %s.art attachment shoe\nslot %s.toes.art attachment cap\n" % (foot, foot))
    return SHOES.sub(shoe_parted, text)


def main():
    path = sys.argv[1]
    with open(path, encoding="utf-8", newline="") as file:
        text = file.read()
    if ".shin.foot.toes" not in text:
        text = toes_added(text)
    for name, move, face in (("walk", Walk(), "glare"), ("run", Run(*CHASE), "grit"), ("advance", Run(*FIGHT), "glare")):
        made = animation(name, move, face)
        place = re.compile(r"^animation %s\n.*?^end\n" % name, re.M | re.S)
        text = place.sub(lambda _: made, text) if place.search(text) else text.replace("animation walk\n", made + "animation walk\n")
    text = re.sub(r"^animation .*?^end$", lambda met: with_toes(met[0]), text, flags=re.M | re.S)
    with open(path, "w", encoding="utf-8", newline="") as file:
        file.write(text)


if __name__ == "__main__":
    main()

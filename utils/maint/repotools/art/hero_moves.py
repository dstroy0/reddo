# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""What the moves of the heroes share: a body in a pose, its arms, its legs, and the steps of a move.

A hero looks to the left. A pose has numbers, places and words. A number and a place go on a smooth line from step to step.
A word is there from the first frame of its step.
"""

import math

from duelist_animation import TURN, played
from duelist_figure import (ANKLE, FOREARM, HEAD, HIP_HIGH, SHOULDER_HIGH, TALL, UPPER_ARM, easy_elbow, joint, roll, shaft_arm, steady, stride_weight)
from hero_parts import farther
from macro_layers import moved
from walk_frames import STILL, Hips
from weapon_weight import bent, nodded

# the body of a pose: how far it is forward, down and bent, the turn of its chest and head, and its feet.
# `wrist` and `left_wrist` turn a free hand forward from the line of its forearm
BODY = {"body": 0.0, "drop": 7.0, "lean": 0.0, "twist": 0.0, "nod": 0.0, "lead": (-26.0, 0.0), "rear": (30.0, 0.0), "wrist": 0.0, "left_wrist": 0.0}
BODY.update(STILL)


def steps(first, *moves):
    """A move from the pose `first`. Each step is a pose, its frames, the time of a frame, and the way to it."""
    words = {key for key, value in first.items() if isinstance(value, str)}
    numbers = [({key: value for key, value in to.items() if key not in words}, count, time, way) for to, count, time, way in moves]
    start = {key: value for key, value in first.items() if key not in words}
    spoken = [{key: to[key] for key in words} for to, count, _, _ in moves for _ in range(count)]
    return [(time, dict(where, **said)) for (time, where), said in zip(played(numbers, start), spoken)]


def breath(pose, time=115, **lines):
    """Eight frames at rest. Each name in `lines` is a number or a place that goes with the breath, by this much."""
    out = []
    for frame in range(8):
        t = TURN * frame / 8
        new = {"drop": pose["drop"] + 1.2 * math.sin(t)}
        for key, far in lines.items():
            old = pose[key]
            new[key] = tuple(a + b * math.sin(t + 0.6) for a, b in zip(old, far)) if isinstance(old, tuple) else old + far * math.sin(t + 0.6)
        out.append((time, dict(pose, **new)))
    return out


class Stand:
    """A body in one frame: its hips, its shoulders, its head, and the elbows of the frame before."""

    def __init__(self, p, middle, ground, before):
        self.p, self.middle, self.ground, self.before, self.kept = p, middle, ground, before or {}, {}
        self.x = middle - p["body"]
        self.hip, self.top = ground - HIP_HIGH + p["drop"], ground - SHOULDER_HIGH + p["drop"] + 1
        self.chin = self.top - ((TALL - HEAD) - SHOULDER_HIGH)
        sag = 0.10 * abs(p["lean"])
        self.chest = self.x - p["lean"]
        self.far = self.chest + 3 - 3 * p["twist"], self.top + 6 + sag
        self.near = self.chest + 0.5 + 4 * p["twist"], self.top + 6 + sag
        self.leaned = bent(p["lean"], self.hip, self.top)
        self.head = self.leaned(self.x, self.chin)
        self.hips = Hips(p, self.x, self.hip)

    def upper(self, lines):
        return moved(lines, lambda x, y: self.leaned(*self.hips.clothes(x, y)))

    def waist(self, lines, far=False):
        """The lines of a thing that hangs at his belt, on the near side or on the far side."""
        return moved(lines, lambda x, y: self.hips.belt(x, y, far))

    def turned(self, lines):
        """The lines of the head, which are for a head at `head`."""
        return moved(lines, nodded(self.p["nod"], *self.head))

    def keep(self, name, shoulder, elbow):
        self.kept[name] = elbow[0] - shoulder[0], elbow[1] - shoulder[1]
        return elbow

    def was(self, name, shoulder):
        old = self.before.get(name)
        return old and (shoulder[0] + old[0], shoulder[1] + old[1])

    def shaft(self, name, shoulder, place, thumb, right, low=12, easy=None, sides=(-1, 1)):
        """An arm with its hand on a shaft at `place`: the wrist, the elbow, and the side of the hand that we see."""
        found = shaft_arm(shoulder, place, thumb, steady(easy or easy_elbow(shoulder, place), self.was(name, shoulder)), UPPER_ARM, FOREARM, right, low, sides=sides)
        self.keep(name, shoulder, found[1])
        return found[:3]

    def free(self, name, shoulder, wrist, way=-1, easy=None):
        """The elbow of an arm with an open hand. `way` is the side to which it bends."""
        across, down = wrist[0] - shoulder[0], wrist[1] - shoulder[1]
        far = math.hypot(across, down)
        if far < 12:
            wrist = (shoulder[0] + 12 * across / (far or 1), shoulder[1] + 12 * down / (far or 1))
        elbow = easy or joint(shoulder, wrist, UPPER_ARM, FOREARM, way)
        return self.keep(name, shoulder, steady(elbow, self.was(name, shoulder)) if self.before.get(name) and not self.p["hips"] else elbow)

    def legs(self, leg):
        out = []
        for name, hip, foot in (("rear leg", self.hips.far, self.p["rear"]), ("lead leg", self.hips.near, self.p["lead"])):
            up = foot[1]
            place = (self.middle + foot[0], self.ground - ANKLE - up)
            pitch = foot[2] if len(foot) > 2 else roll(hip, place, up)
            lines = leg(name, hip, place, 1, -1, pitch, up > 0.5)
            out += farther(lines) if name == "rear leg" else lines
        return out


def point(wrist, elbow):
    """The direction of a forearm."""
    return math.atan2(wrist[1] - elbow[1], wrist[0] - elbow[0])


def dip(t):
    return stride_weight(t)

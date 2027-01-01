# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""What the moves of the heroes share: a body in a pose, its arms, its legs, and the steps of a move.

A hero looks to the left. A pose has numbers, places and words. A number and a place go on a smooth line from step to step.
A word is there from the first frame of its step.
"""

import math

from duelist_animation import TURN, played
from duelist_figure import (ANKLE, FOREARM, HEAD, HIP_HIGH, SHOULDER_HIGH, TALL, UPPER_ARM, easy_elbow, joint, roll, shaft_arm, steady, stride_drop, stride_hand,
                            stride_surge, stride_weight)
from hero_parts import farther
from macro_layers import moved
from thrown_leg import Walk
from weapon_weight import bent, nodded

# the body of a pose: how far it is forward, down and bent, the turn of its chest and head, and its feet
BODY = {"body": 0.0, "drop": 7.0, "lean": 0.0, "twist": 0.0, "nod": 0.0, "lead": (-26.0, 0.0), "rear": (30.0, 0.0), "hips": 0.0, "low": (0.0, 0.0)}
# `hips` is how much the hips turn with the legs, and `low` how far down the far hip and the near hip are

# the places of the far hip and of the near hip from the middle of the body
FAR_HIP, NEAR_HIP = 4, -2
# how far a hip goes forward with its leg, at rest and in a walk. Then how much longer that makes a step, and how far the feet are
# before the hips. A step backward is shorter
HIP_TURN, HIP_WALK, LONGER, AHEAD, LONG_BACK = 3.0, 5.5, 1.10, 4.0, 0.72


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


def low_hip(t):
    """How far down a hip is in a walk. It is lowest as its foot is in the air, and highest as its leg holds the body."""
    return 1.3 * (1 - math.cos(TURN * (t - 0.2)))


def walk(pose, time=62, back=False, frames=16, **lines):
    """The frames of two steps. The toes throw each leg, and it swings with its own weight.

    Each foot goes from its own hip, and the two legs thus do the same. Each name in `lines` is a function of the part of two steps.
    With `back` he faces to the left and steps to the right. The legs then do a shorter walk in the opposite order of time.
    """
    out, thrown = [], Walk(HIP_WALK, low_hip, LONG_BACK if back else LONGER, AHEAD, frames * time)
    for frame in range(frames):
        t = (-frame % frames if back else frame) / frames
        feet = [(hip - ahead, up, pitch) for (ahead, up, pitch), hip in ((thrown.foot(t), NEAR_HIP), (thrown.foot(t + 0.5), FAR_HIP))]
        new = {"body": stride_surge(t), "drop": stride_drop(t), "twist": math.cos(TURN * t), "lead": feet[0], "rear": feet[1], "hips": 1.0, "low": (low_hip(t + 0.5), low_hip(t))}
        out.append((time, dict(pose, **dict(new, **{key: value(t) for key, value in lines.items()}))))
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
        self.turn = (HIP_TURN + (HIP_WALK - HIP_TURN) * p["hips"]) * p["twist"]

    def below(self, y):
        """How much a place goes with the hips: 0 above the waist, and 1 from the hips down."""
        part = min(1.0, max(0.0, (y - self.hip + 24) / 24))
        return self.p["hips"] * part * part * (3 - 2 * part)

    def with_hips(self, x, y):
        """The move of a place of the clothes. Their middle goes with the near hip, and their two edges go out over both hips."""
        part, side = self.below(y), min(1.0, max(-1.0, (x - self.x) / 12))
        across = 1.05 * abs(self.turn) * side - 0.8 * self.turn * (1 - abs(side))
        return x + across * part, y + self.p["low"][1] * part

    def upper(self, lines):
        return moved(lines, lambda x, y: self.leaned(*self.with_hips(x, y)))

    def waist(self, lines, far=False):
        """The lines of a thing that hangs at his belt, on the near side or on the far side."""
        across, down = (0.8 if far else -0.8) * self.turn, self.p["low"][0 if far else 1]
        return moved(lines, lambda x, y: (x + across * self.below(y), y + down * self.below(y)))

    def turned(self, lines):
        """The lines of the head, which are for a head at `head`."""
        return moved(lines, nodded(self.p["nod"], *self.head))

    def keep(self, name, shoulder, elbow):
        self.kept[name] = elbow[0] - shoulder[0], elbow[1] - shoulder[1]
        return elbow

    def was(self, name, shoulder):
        old = self.before.get(name)
        return old and (shoulder[0] + old[0], shoulder[1] + old[1])

    def shaft(self, name, shoulder, place, thumb, right, low=12, easy=None):
        """An arm with its hand on a shaft at `place`: the wrist, the elbow, and the side of the hand that we see."""
        found = shaft_arm(shoulder, place, thumb, steady(easy or easy_elbow(shoulder, place), self.was(name, shoulder)), UPPER_ARM, FOREARM, right, low)
        self.keep(name, shoulder, found[1])
        return found[:3]

    def free(self, name, shoulder, wrist, way=-1, easy=None):
        """The elbow of an arm with an open hand. `way` is the side to which it bends."""
        across, down = wrist[0] - shoulder[0], wrist[1] - shoulder[1]
        far = math.hypot(across, down)
        if far < 12:
            wrist = (shoulder[0] + 12 * across / (far or 1), shoulder[1] + 12 * down / (far or 1))
        elbow = easy or joint(shoulder, wrist, UPPER_ARM, FOREARM, way)
        return self.keep(name, shoulder, steady(elbow, self.was(name, shoulder)) if self.before.get(name) else elbow)

    def legs(self, leg):
        out = []
        for name, across, low, foot in (("rear leg", FAR_HIP + self.turn, self.p["low"][0], self.p["rear"]), ("lead leg", NEAR_HIP - self.turn, self.p["low"][1], self.p["lead"])):
            hip, up = (self.x + across, self.hip + low), foot[1]
            place = (self.middle + foot[0], self.ground - ANKLE - up)
            pitch = foot[2] if len(foot) > 2 else roll(hip, place, up)
            lines = leg(name, hip, place, 1, -1, pitch, up > 0.5)
            out += farther(lines) if name == "rear leg" else lines
        return out


def point(wrist, elbow):
    """The direction of a forearm."""
    return math.atan2(wrist[1] - elbow[1], wrist[0] - elbow[0])


def free_hand(t):
    return stride_hand(t, UPPER_ARM + FOREARM)


def dip(t):
    return stride_weight(t)

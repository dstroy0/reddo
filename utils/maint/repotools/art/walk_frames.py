# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The walk of all fighters, and the hips that go with it.

A fighter looks to the left. His lead leg is the near one, and his rear leg is the far one. Two numbers of a pose are for the hips.
`hips` is how much the hips and the clothes go with the legs. `sink` is how far down the far hip and the near hip are.
"""

import math

from duelist_figure import stride_drop, stride_surge
from thrown_leg import TURN, Walk

# the two numbers of a pose for a body that does not walk
STILL = {"hips": 0.0, "sink": (0.0, 0.0)}
# the places of the near hip and of the far hip from the middle of the body
NEAR_HIP, FAR_HIP = -2, 4
# how far a hip goes forward with its leg, at rest and in a walk. Then how much longer that makes a step, and how far the feet are
# before the hips. A step backward is shorter
HIP_TURN, HIP_WALK, LONGER, AHEAD, LONG_BACK = 3.0, 5.5, 1.10, 4.0, 0.72
# how far the shoulders are before the hips of a person who walks forward. It is about 5 degrees
LEAN = 6.0


def low_hip(t):
    """How far down a hip is in a walk. It is lowest as its foot is in the air, and highest as its leg holds the body."""
    return 1.3 * (1 - math.cos(TURN * (t - 0.2)))


def walk(pose, time=62, back=False, frames=16, size=1.0, sole=1.0, places=(NEAR_HIP, FAR_HIP), **lines):
    """The frames of two steps. The toes throw each leg, and it swings with its own weight.

    Each foot goes from its own hip, and the two legs thus do the same. Each name in `lines` is a function of the part of two steps.
    With `back` he faces to the left and steps to the right. The legs then do a shorter walk in the opposite order of time.
    `size` is the size of his legs, `sole` is that of his foot beside his legs, and `places` has his near hip and his far hip.
    """
    out, thrown = [], Walk(HIP_WALK, low_hip, LONG_BACK if back else LONGER, AHEAD, frames * time, size, sole)
    for frame in range(frames):
        t = (-frame % frames if back else frame) / frames
        feet = [(hip - size * ahead, size * up, pitch) for (ahead, up, pitch), hip in zip((thrown.foot(t), thrown.foot(t + 0.5)), places)]
        new = {"body": size * stride_surge(t), "drop": size * stride_drop(t), "twist": math.cos(TURN * t), "lead": feet[0], "rear": feet[1], "hips": 1.0,
               "sink": (size * low_hip(t + 0.5), size * low_hip(t))}
        out.append((time, dict(pose, **dict(new, **{key: value(t) for key, value in lines.items()}))))
    return out


class Hips:
    """The two hips in one frame, and the clothes that go with them. `x` and `y` are the middle of the hips.

    `turn` is how far a hip goes forward with its leg at rest and in a walk.
    """

    def __init__(self, p, x, y, size=1.0, places=(NEAR_HIP, FAR_HIP), turn=(HIP_TURN, HIP_WALK)):
        self.part, self.x, self.y, self.size, self.low = p["hips"], x, y, size, p["sink"]
        self.turn = (turn[0] + (turn[1] - turn[0]) * p["hips"]) * p["twist"]
        self.near, self.far = (x + places[0] - self.turn, y + self.low[1]), (x + places[1] + self.turn, y + self.low[0])

    def below(self, y):
        """How much a place goes with the hips: 0 above the waist, and 1 from the hips down."""
        part = min(1.0, max(0.0, (y - self.y + 24 * self.size) / (24 * self.size)))
        return self.part * part * part * (3 - 2 * part)

    def clothes(self, x, y):
        """The move of a place of the clothes. Their middle goes with the near hip, and their two edges go out over both hips."""
        part, side = self.below(y), min(1.0, max(-1.0, (x - self.x) / (12 * self.size)))
        across = 1.05 * abs(self.turn) * side - 0.8 * self.turn * (1 - abs(side))
        return x + across * part, y + self.low[1] * part

    def belt(self, x, y, far=False):
        """The move of a place of a thing that hangs at his belt, on the near side or on the far side."""
        part = self.below(y)
        return x + (0.8 if far else -0.8) * self.turn * part, y + self.low[0 if far else 1] * part

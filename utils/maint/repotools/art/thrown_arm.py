# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The free arm of a person who walks, as weights that hang from the shoulder.

The shoulder moves the upper arm only. The forearm hangs from the elbow and the hand from the wrist, and each of them has its own weight.
They thus come late, go past their place, and turn back after the part above them. An angle is from the vertical, and it is
above 0 where the lower end is before the upper end.
"""

import math

from duelist_figure import FOREARM, UPPER_ARM

TURN = 2 * math.pi
# the lengths in meters: the upper arm, the forearm, and the weight of the forearm and of the hand from their upper joints
UPPER, LOWER, LOWER_WEIGHT, HAND_WEIGHT = 0.30, 0.25, 0.20, 0.085
# the middle of the swing of the upper arm, and how far it goes to each side
MIDDLE, WIDE = math.radians(-9), math.radians(23)
# the bend that the elbow and the wrist have at rest. Then how hard the muscles pull to it, and how fast they stop a swing
ELBOW, WRIST = (math.radians(32), 22.0, 4.5), (math.radians(6), 230.0, 22.0)
# the smallest bend of an elbow, and the largest bend of a wrist to each side
STRAIGHT, WRIST_MOST = math.radians(12), math.radians(42)
STEPS, TURNS = 800, 8


def hung(angle, speed, above, long, fall, rest, least, most):
    """How an angle changes its speed. `above` has the angle and the speed of the part above it, and the pull of its upper joint."""
    over, over_speed, (ahead, down) = above
    bend, (home, tone, damp) = angle - over, rest
    push = -(fall * math.sin(angle) + ahead * math.cos(angle) - down * math.sin(angle)) / long
    # a joint at its end stops the part softly
    past = min(0.0, bend - least) + max(0.0, bend - most)
    return push + tone * (home - bend) - damp * (speed - over_speed) - 260.0 * past - (9.0 * (speed - over_speed) if past else 0.0)


class Arm:
    """The swing of an arm in two steps of `time` milliseconds. `size` is the size of the arm beside that of a man."""

    def __init__(self, time, size=1.0):
        long, fall, step = time / 1000, 9.81 / size, time / 1000 / STEPS
        rate = TURN / long
        low, low_speed, hand, hand_speed = 0.3, 0.0, 0.3, 0.0
        self.way = []
        for number in range(STEPS * TURNS):
            part = TURN * number / STEPS
            # the arm goes back as the leg on its side goes forward
            up, up_speed, up_push = MIDDLE - WIDE * math.cos(part), WIDE * rate * math.sin(part), WIDE * rate * rate * math.cos(part)
            elbow = UPPER * (up_push * math.cos(up) - up_speed ** 2 * math.sin(up)), -UPPER * (up_push * math.sin(up) + up_speed ** 2 * math.cos(up))
            low_push = hung(low, low_speed, (up, up_speed, elbow), LOWER_WEIGHT, fall, ELBOW, STRAIGHT, 2.4)
            wrist = (elbow[0] + LOWER * (low_push * math.cos(low) - low_speed ** 2 * math.sin(low)), elbow[1] - LOWER * (low_push * math.sin(low) + low_speed ** 2 * math.cos(low)))
            hand_push = hung(hand, hand_speed, (low, low_speed, wrist), HAND_WEIGHT, fall, WRIST, -WRIST_MOST, WRIST_MOST)
            if number >= STEPS * (TURNS - 1):
                self.way.append((up, low, hand))
            low_speed, hand_speed = low_speed + step * low_push, hand_speed + step * hand_push
            low, hand = low + step * low_speed, hand + step * hand_speed

    def angles(self, t):
        return self.way[int(round((t % 1.0) * STEPS)) % STEPS]

    def wrist(self, t, upper=UPPER_ARM, lower=FOREARM):
        """The place of the wrist from the shoulder. He looks to the left."""
        up, low, _ = self.angles(t)
        return -upper * math.sin(up) - lower * math.sin(low), upper * math.cos(up) + lower * math.cos(low)

    def turn(self, t):
        """The angle of the hand before the line of the forearm."""
        _, low, hand = self.angles(t)
        return hand - low

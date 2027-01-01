# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The leg of a person who walks, as a weight that the foot throws.

The toes press the ground, and the press gives the thigh and the shin their speed. In the air no muscle moves the leg. Its weight
and the move of the hip alone do. The thigh goes first, the shin stays behind, and then it swings past the knee. The
model is that of Mochon and McMahon, Journal of Biomechanics 13 (1980).

A place is from the middle of the body: how far forward, and how high above the ankle of a flat foot. An angle is from the vertical,
and it is above 0 where the lower end is before the upper end.
"""

import math

from duelist_figure import ANKLE, GAIT_DOWN, GAIT_FOOT, GAIT_LANDS, GAIT_WAY, HIP_HIGH, SHIN, THIGH, gait_angle, side_foot, stride_drop, stride_surge

TURN = 2 * math.pi
# the parts of the weight of the body in the thigh, and in the shin with its foot. Then the middle of each weight from its upper
# joint, and how far the weight is spread about it, as parts of the bone
THIGH_MASS, SHIN_MASS = 0.100, 0.061
THIGH_MIDDLE, SHIN_MIDDLE = 0.433 * THIGH, 0.606 * SHIN
THIGH_SPREAD, SHIN_SPREAD = 0.323 * THIGH, 0.416 * SHIN
# a leg of 0.9 meters is as long as the two bones of the picture
FALL = 9.81 * (THIGH + SHIN) / 0.9
STEPS = 240


def solved(start, end, hip_move, long, fall):
    """The angles of a thrown leg at each step of its flight. `start` and `end` are its angles at the two ends.

    `hip_move` gives how the hip changes its speed, forward and up, at a part of the flight. `long` is the time in seconds,
    and `fall` is how fast a weight falls.
    """
    step = long / STEPS
    one, both = THIGH_MASS * (THIGH_SPREAD ** 2 + THIGH_MIDDLE ** 2) + SHIN_MASS * THIGH ** 2, SHIN_MASS * THIGH * SHIN_MIDDLE
    two = SHIN_MASS * (SHIN_SPREAD ** 2 + SHIN_MIDDLE ** 2)
    first, second = THIGH_MASS * THIGH_MIDDLE + SHIN_MASS * THIGH, SHIN_MASS * SHIN_MIDDLE
    pulls = [hip_move(number / (2 * STEPS)) for number in range(2 * STEPS + 1)]

    def change(state, pull):
        thigh, shin, fast, shin_fast = state
        ahead, up = pull
        bend = thigh - shin
        mixed = both * math.cos(bend)
        push = -both * math.sin(bend) * shin_fast ** 2 - first * ((fall + up) * math.sin(thigh) + ahead * math.cos(thigh))
        low_push = both * math.sin(bend) * fast ** 2 - second * ((fall + up) * math.sin(shin) + ahead * math.cos(shin))
        whole = one * two - mixed * mixed
        return fast, shin_fast, (two * push - mixed * low_push) / whole, (one * low_push - mixed * push) / whole

    def flown(fast, shin_fast):
        state, out = (start[0], start[1], fast, shin_fast), [start]
        for number in range(STEPS):
            a = change(state, pulls[2 * number])
            b = change([x + 0.5 * step * dx for x, dx in zip(state, a)], pulls[2 * number + 1])
            c = change([x + 0.5 * step * dx for x, dx in zip(state, b)], pulls[2 * number + 1])
            d = change([x + step * dx for x, dx in zip(state, c)], pulls[2 * number + 2])
            state = [x + step / 6 * (p + 2 * q + 2 * r + s) for x, p, q, r, s in zip(state, a, b, c, d)]
            out.append((state[0], state[1]))
        return out

    # the press gives the two speeds that bring the heel to its place in time
    fast, shin_fast = 3.0, -1.0
    for _ in range(40):
        way = flown(fast, shin_fast)
        miss = [way[-1][at] - end[at] for at in (0, 1)]
        if max(map(abs, miss)) < 1e-6:
            return way
        side, other = flown(fast + 1e-4, shin_fast)[-1], flown(fast, shin_fast + 1e-4)[-1]
        a, b = ((side[at] - way[-1][at]) / 1e-4 for at in (0, 1))
        c, d = ((other[at] - way[-1][at]) / 1e-4 for at in (0, 1))
        whole = a * d - b * c
        fast -= max(-3.0, min(3.0, (d * miss[0] - c * miss[1]) / whole))
        shin_fast -= max(-3.0, min(3.0, (a * miss[1] - b * miss[0]) / whole))
    raise ValueError("no press of the toes brings the heel to its place")


class Walk:
    """Two steps of a walk. `turn` is how far a hip goes forward with its leg, and `low` gives how far down a hip is at a part of them.

    `longer` is how much longer the steps are, `ahead` how far the feet are before the hips, and `time` the time of two steps.
    `size` is the size of the legs, and a large leg falls slower for its size. `heel` is the size of the foot beside the legs.
    """

    def __init__(self, turn, low, longer, ahead, time, size=1.0, heel=1.0):
        self.turn, self.low, self.longer, self.ahead, self.heel = turn, low, longer, ahead, heel
        long = time * (1 - GAIT_DOWN) / 1000

        def hip_move(part):
            at, near = GAIT_DOWN + part * (1 - GAIT_DOWN), 1e-3
            before, now, after = (self.hip(at + side * near) for side in (-1, 0, 1))
            return tuple((after[way] - 2 * now[way] + before[way]) / (near * time / 1000) ** 2 for way in (0, 1))

        self.way = solved(self.bones(GAIT_DOWN), self.bones(1.0), hip_move, long, FALL / size)

    def hip(self, t):
        return stride_surge(t) + self.turn * math.cos(TURN * t), HIP_HIGH - ANKLE - stride_drop(t) - self.low(t)

    def bones(self, t):
        """The angles of the thigh and of the shin of a leg whose foot is on the ground."""
        hip, pitch = self.hip(t), gait_angle(GAIT_FOOT, t)
        across, down = (self.heel * far for far in side_foot((0.0, 0.0), -1, pitch)[0])
        part = t if t <= GAIT_DOWN else t - 1.0
        ahead, fall = self.ahead - self.longer * (GAIT_WAY * part - GAIT_LANDS) - across - hip[0], hip[1] + down
        far = min(math.hypot(ahead, fall), 0.9995 * (THIGH + SHIN))
        bend = math.acos((THIGH ** 2 + far ** 2 - SHIN ** 2) / (2 * THIGH * far))
        thigh = math.atan2(ahead, fall) + bend
        return thigh, math.atan2(far * math.sin(thigh - bend) - THIGH * math.sin(thigh), far * math.cos(thigh - bend) - THIGH * math.cos(thigh))

    def foot(self, t):
        """A foot at a part of two steps: how far forward its flat place is, its height, and the turn of its heel."""
        t %= 1.0
        pitch = gait_angle(GAIT_FOOT, t)
        if t <= GAIT_DOWN:
            return self.ahead - self.longer * (GAIT_WAY * t - GAIT_LANDS), 0.0, pitch
        place = (t - GAIT_DOWN) / (1 - GAIT_DOWN) * STEPS
        low = min(STEPS - 1, int(place))
        thigh, shin = (a + (b - a) * (place - low) for a, b in zip(self.way[low], self.way[low + 1]))
        hip, (across, down) = self.hip(t), (self.heel * far for far in side_foot((0.0, 0.0), -1, pitch, True)[0])
        return (hip[0] + THIGH * math.sin(thigh) + SHIN * math.sin(shin) + across,
                max(0.6, hip[1] - THIGH * math.cos(thigh) - SHIN * math.cos(shin) + down), pitch)

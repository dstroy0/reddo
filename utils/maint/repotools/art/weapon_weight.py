# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The weight of a weapon on the body that swings it.

A weapon that changes its speed or its direction pulls on the hands. The pull moves the hips, bends the back, turns the chest
and throws the head. Each part is a weight on a spring: it comes late, it goes past its place, and then it comes to rest.
"""

import math


class Spring:
    """A part of the body that a pull moves from its place. `time` is the time of one swing of it, in milliseconds."""

    def __init__(self, time, damp):
        self.pull, self.damp, self.place, self.speed = (2 * math.pi / time) ** 2, damp, 0.0, 0.0

    def moved(self, push, time, to=0.0):
        """Its place after `time` under a push. `to` is the place that it goes to."""
        for _ in range(max(1, int(time / 4))):
            self.speed += 4 * (push + self.pull * (to - self.place) - 2 * self.damp * math.sqrt(self.pull) * self.speed)
            self.place += 4 * self.speed
        return self.place


def soft(value, most):
    """A value that comes near to `most`, and does not go past it."""
    return most * math.tanh(value / most)


def carried(frames, weapon, hands, mass, size=1.0, hit=None):
    """The frames with the weight of the weapon in the body.

    `weapon` gives the middle of the weapon in a pose, from the middle of the picture. `hands` is the key of the place of the
    weapon from the shoulder. `mass` is the part of the weight of the body that the weapon has. `hit` is the key
    of the effect of a blow on the ground. From the blow on, the ground holds the weapon, and the body goes on without it.
    """
    places, times = [weapon(where) for _, where in frames], [time for time, _ in frames]
    speeds = [(0.0, 0.0)] + [((b[0] - a[0]) / time, (b[1] - a[1]) / time) for a, b, time in zip(places, places[1:], times[1:])]
    hips, chest, down = Spring(760 * math.sqrt(size), 0.42), Spring(520 * math.sqrt(size), 0.34), Spring(460 * math.sqrt(size), 0.40)
    turn, head = Spring(380 * math.sqrt(size), 0.42), Spring(300 * math.sqrt(size), 0.30)
    out, held, chest_was, chest_speed = [], None, 0.0, 0.0
    for number, (time, where) in enumerate(frames):
        after = speeds[min(number + 1, len(frames) - 1)]
        across, fall = ((after[at] - speeds[number][at]) / time for at in (0, 1))
        ground = hit is not None and where[hit] > 0.0
        if ground or (hit is not None and number + 1 < len(frames) and frames[number + 1][1][hit] > 0.0):
            # the ground stops the weapon, and not his hands
            across = fall = 0.0
        # the weapon goes forward faster, and he goes back. It slows or it turns, and it takes him with it
        pull = soft(across * mass, 0.011 * size)
        press = soft(-fall * mass, 0.008 * size)
        forward = soft(hips.moved(0.55 * pull, time), 20 * size)
        bend = soft(chest.moved(1.10 * pull, time), 26 * size)
        low = soft(down.moved(press + (0.004 * size if ground and held is None else 0.0), time), 13 * size)
        reach = -where[hands][0] / (62.0 * size)
        twist = turn.moved(0.0, time, max(-1.3, min(1.9, 1.5 * reach - 0.35)))
        # the head stays behind as the chest starts, and it goes on as the chest stops
        now_at = where["body"] + where["lean"] + forward + bend
        speed = (now_at - chest_was) / time if number else 0.0
        nod = head.moved(-0.42 * (speed - chest_speed) / time / (22.0 * size), time, 0.004 * bend / size)
        chest_was, chest_speed = now_at, speed
        new = dict(where, body=where["body"] + forward, lean=where["lean"] + bend, drop=max(0.0, where["drop"] + low), twist=where["twist"] + twist, nod=soft(nod, 0.42))
        # a rear leg that is at its full length drags its foot
        far = new["rear"][0] + new["body"] - 78 * size
        if far > 0:
            new["rear"] = (new["rear"][0] - far,) + tuple(new["rear"][1:])
        if ground:
            # the weapon stays where its pose puts it in the ground. His arms give way first, and then his body does
            now = new["body"] + new["lean"], new["drop"]
            held = held or (where["body"] + where["lean"], where["drop"], where[hands])
            give = soft(now[0] - held[0], 4 * size), soft(now[1] - held[1], 2.5 * size)
            new[hands] = (held[2][0] + give[0], held[2][1] - give[1])
            new["body"] -= (now[0] - held[0] - give[0]) * 0.5
            new["lean"] -= (now[0] - held[0] - give[0]) * 0.5
            new["drop"] -= now[1] - held[1] - give[1]
        out.append((time, new))
    return out


def ended(frames, *keys):
    """The frames with each effect of `keys` off from the moment that it becomes smaller. It does not go back to its start."""
    out, last = [], {key: 0.0 for key in keys}
    for time, where in frames:
        off = {key: 0.0 for key in keys if where[key] < last[key]}
        last = {key: where[key] for key in keys}
        out.append((time, dict(where, **off)))
    return out


def struck(frames, weapon_end, effect, at="at"):
    """The frames with an effect at the place where the end of the weapon comes to the ground."""
    first = next((weapon_end(where)[0] for _, where in frames if where[effect] > 0.0), None)
    return frames if first is None else [(time, dict(where, **{at: first})) for time, where in frames]


def bent(lean, hip, top):
    """The move of a place of the upper body. The back bends, and the chest thus goes farther than the belt."""
    def place(x, y):
        if y >= hip:
            return x, y
        high = (hip - y) / (hip - top)
        # the neck goes on from the chest, and the head stays more upright
        far = 0.45 * high + 0.55 * high * high if high < 1 else 1 + 0.55 * (high - 1)
        return x - lean * far, y + 0.10 * abs(lean) * min(1.0, high) ** 2
    return place


def nodded(nod, x, y):
    """The move of a place of the head, which turns on the neck at (x, y). A head that looks to the left nods forward."""
    def place(px, py):
        across, down = px - x, py - y
        return x + across * math.cos(-nod) - down * math.sin(-nod), y + across * math.sin(-nod) + down * math.cos(-nod)
    return place


def swung(reach, aim, angle, near=14.0, far=38.0, away=1.0):
    """The foot of a haft for a far hand at `reach` from the shoulder in the direction `aim`. Angles are in radians."""
    return {"foot": (reach * math.cos(aim) - far * away * math.cos(angle), reach * math.sin(aim) - far * away * math.sin(angle)), "angle": angle, "near": near, "far": far, "away": away}

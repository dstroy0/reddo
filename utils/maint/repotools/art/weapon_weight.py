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


def driven(frames, size=1.0, hit=None, early=20.0):
    """The frames of a swing whose power comes from the weight of the body.

    His hips go back before the swing, and then they go forward over the front foot. They start `early` milliseconds before the arms.
    The chest tilts into the swing and goes past the front foot. His rear leg pushes him, and its heel comes up. `hit` is the key of
    a blow on the ground, and from the blow on the weapon stays where it is.
    """
    starts, now = [], 0.0
    for time, _ in frames:
        starts.append(now)
        now += time
    home = frames[-1][1]["lead"][0]
    # the front foot lands near enough for the weight to go past it
    feet = [home + 0.62 * (where["lead"][0] - home) for _, where in frames]
    old = [where["body"] + where["lean"] for _, where in frames]
    blow = next(number for number, (_, where) in enumerate(frames) if (where[hit] > 0.0 if hit else old[number] >= 0.85 * max(old)))
    # as the blow lands, the chest is this far before the front foot
    goal = 13 * size - feet[blow]
    added, more = [], 0.0
    for number, (_, where) in enumerate(frames):
        if hit is None or where[hit] <= 0.0 or number <= blow:
            part = max(0.0, old[number]) / old[blow]
            more = (goal - old[blow]) * part if part < 1 else (goal - old[blow]) / part
        added.append(more)
    # he falls into the blow from the frames before it
    for number in range(blow - 1, -1, -1):
        added[number] = max(added[number], 0.55 * added[number + 1])
    chests = [a + b for a, b in zip(old, added)]
    # the hips have most of the way of the chest, and the tilt of the back has the remainder
    goals = [(0.68 if chest > 0 else 0.80) * chest for chest in chests]
    out = []
    for number, (time, where) in enumerate(frames):
        at, next_one = starts[number] + early, number
        while next_one + 1 < len(frames) and starts[next_one + 1] <= at:
            next_one += 1
        hips = goals[next_one]
        if next_one + 1 < len(frames):
            hips += (goals[next_one + 1] - hips) * (at - starts[next_one]) / (starts[next_one + 1] - starts[next_one])
        hips = min(hips, chests[number] + 3 * size)
        lean = chests[number] - hips
        # the knees take the change in the height of the shoulders
        drop = where["drop"] + 0.10 * (abs(where["lean"]) - abs(lean))
        lead = (feet[number],) + tuple(where["lead"][1:])
        # the rear foot is on its ball, and it goes after him
        rear = (min(where["rear"][0], 72 * size - hips),) + tuple(where["rear"][1:])
        out.append((time, dict(where, body=hips, lean=lean, drop=drop, lead=lead, rear=rear)))
    return out


def eased(places, at):
    """A number on a smooth way through `places`, each of them a moment with its number."""
    for (start, first), (end, last) in zip(places, places[1:]):
        if at <= end:
            part = max(0.0, (at - start) / (end - start))
            return first + (last - first) * part * part * (3 - 2 * part)
    return places[-1][1]


def recovered(frames, rest, size=1.0, leg=96.0):
    """The frames of a swing, with a way back to the guard on which he never stands on a foot that is in the air.

    The rear foot has no weight on it, and it goes back to its place first. Then he pushes from the front foot and sits back on the
    rear leg. The front foot is now free, and it steps back. At the end his weight comes to the middle. `rest` is the pose of the guard, and `leg` is
    the length of a leg.
    """
    chests = [where["body"] + where["lean"] for _, where in frames]
    first = max(number for number, chest in enumerate(chests) if chest >= 0.92 * max(chests))
    start, home = frames[first][1], rest
    whole, now, out = sum(time for time, _ in frames[first + 1:]), 0.0, list(frames[:first + 1])
    for time, where in frames[first + 1:]:
        now += time
        at = now / whole
        hips = eased(((0.0, start["body"]), (0.52, -8 * size), (0.72, -8 * size), (1.0, home["body"])), at)
        chest = eased(((0.0, chests[first]), (0.60, -8 * size), (0.75, -8 * size), (1.0, home["body"] + home["lean"])), at)
        rear = eased(((0.0, start["rear"][0]), (0.24, home["rear"][0])), at), 3.5 * size * math.sin(math.pi * at / 0.24) if at < 0.24 else 0.0
        lead = eased(((0.0, start["lead"][0]), (0.50, start["lead"][0]), (0.86, home["lead"][0])), at), 7 * size * math.sin(math.pi * (at - 0.50) / 0.36) if 0.50 < at < 0.86 else 0.0
        drop = where["drop"]
        for foot, hip in ((lead, -2 * size), (rear, 4 * size)):
            # the hips go down as far as the leg needs to come to its foot
            across = foot[0] + hips - hip
            drop = max(drop, leg * size - math.sqrt(max(0.0, (0.975 * leg * size) ** 2 - across ** 2)) - foot[1])
        out.append((time, dict(where, body=hips, lean=chest - hips, drop=drop, lead=lead, rear=rear)))
    # the hips go down and up one time, with no step between two frames
    for _ in range(3):
        drops = [where["drop"] for _, where in out]
        for number in range(first + 1, len(out) - 1):
            out[number][1]["drop"] = max(drops[number], (drops[number - 1] + drops[number + 1]) / 2)
    return out


def flowing(frames, rest, hands, size=1.0, pull=False, more=4):
    """The frames of a swing whose hands come back to the guard in one motion.

    The weapon and the hands on it are a weight on a spring, and the spring goes along the way of the poses. They thus keep their
    speed from pose to pose, go a little past the guard, and come to rest in it. `hands` are the keys of their places, and `rest` is the
    pose of the guard. `more` is the number of frames in which they come to rest. With `pull` the way back starts after the pull.
    """
    chests = [where["body"] + where["lean"] for _, where in frames]
    first = max(number for number, chest in enumerate(chests) if chest >= 0.92 * max(chests))
    if pull:
        first = min(range(first, len(frames)), key=lambda number: chests[number])
    end, turn = dict(rest), 2 * math.pi
    end["angle"] += turn * round((frames[-1][1]["angle"] - rest["angle"]) / turn)
    frames = list(frames) + [(80, dict(end, state=frames[-1][1]["state"]))] * more
    whole, now, moments = sum(time for time, _ in frames[first + 1:len(frames) - more]), 0.0, [0.0]
    for time, _ in frames[first + 1:]:
        now += time
        moments.append(now)
    last = frames[len(frames) - more - 1][1]

    def parts(value):
        return value if isinstance(value, tuple) else (value,)

    new = [dict(where) for _, where in frames]
    # what the weight of the weapon did to the body goes away on the way back
    for key in ("body", "lean", "drop", "twist", "nod"):
        for number in range(first + 1, len(frames) - more):
            new[number][key] += (end[key] - last[key]) * (moments[number - first] / whole) ** 2
    for key in hands:
        tracks = []
        for part in range(len(parts(rest[key]))):
            way = [parts(where[key])[part] for _, where in frames[first:]]
            before = parts(frames[first - 1][1][key])[part]
            place, speed, at, track = way[0], (way[0] - before) / frames[first][0], 0, [way[0]]
            pull_back, step, steps = (turn / (430.0 * math.sqrt(size))) ** 2, 4.0, int(moments[-1] / 4.0)
            for number in range(1, steps + 1):
                moment = number * step
                while at + 2 < len(moments) and moments[at + 1] < moment:
                    at += 1
                goal = way[at] + (way[at + 1] - way[at]) * min(1.0, (moment - moments[at]) / (moments[at + 1] - moments[at]))
                speed += step * (pull_back * (goal - place) - 2 * 0.74 * math.sqrt(pull_back) * speed)
                place += step * speed
                while len(track) < len(moments) and moment >= moments[len(track)] - step / 2:
                    track.append(place)
            track += [place] * (len(moments) - len(track))
            # the last frame is the guard
            for back, share in ((3, 0.25), (2, 0.6), (1, 1.0)):
                track[-back] += share * (way[-1] - track[-back])
            tracks.append(track)
        for number in range(first, len(frames)):
            value = tuple(track[number - first] for track in tracks)
            new[number][key] = value if isinstance(rest[key], tuple) else value[0]
    return [(time, where) for (time, _), where in zip(frames, new)]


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

# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the plain figure of the duelist: duelist_figure.py <out.macro>

The front, the side and the back at rest, then the guard with the rapier and the dirk. The figure is six heads tall.
Each bone has a length, and the knees and the elbows come from the two ends of the limb.
"""

import math
import sys

from macro_layers import both_sides, curve, ellipse, layer, line, painted, ribbon, shaded, written

EDGE = "0c0b10"
SUIT_DARK, SUIT, SUIT_LIGHT = "5b6170", "858c9c", "aeb5c2"
SKIN_DARK, SKIN, SKIN_LIGHT = "9a6a52", "cf9c7c", "edc6a8"
# the line between two fingers, and the colors of a hand
SKIN_DEEP = "6e4434"
SKIN_HAND = (SKIN_DEEP, SKIN_DARK, SKIN, SKIN_LIGHT)
HAIR, HAIR_LIGHT = "2e211d", "54402f"
STEEL_DARK, STEEL, STEEL_LIGHT = "4a5260", "9aa4b2", "eef3f8"
GRIP = "3a2a22"

# the height of the figure and of its head, then the height whose real proportions the body below the head has
TALL, HEAD = 204, 34
REAL = (TALL - HEAD) / 0.867
UPPER_ARM, FOREARM, HAND = 0.186 * REAL, 0.146 * REAL, 0.108 * REAL
THIGH, SHIN, ANKLE, FOOT = 0.245 * REAL, 0.246 * REAL, 0.039 * REAL, 0.152 * REAL
SHOULDERS, HIPS = 0.118 * REAL, 0.052 * REAL
HIP_HIGH = THIGH + SHIN + ANKLE
SHOULDER_HIGH = 0.812 * REAL
# a rapier has a blade of six tenths of the height of the man, and a dirk has a third of that blade
RAPIER, DIRK = 0.58 * TALL, 0.21 * TALL


def joint(start, end, first, second, way):
    """The knee or the elbow between two ends. `way` is 1 or -1, the side to which it bends."""
    across, down = end[0] - start[0], end[1] - start[1]
    if math.hypot(across, down) < abs(first - second) + 1:
        raise ValueError("the two ends of a limb are too near for its bones: %.1f" % math.hypot(across, down))
    far = min(math.hypot(across, down), first + second - 0.01)
    along = (first ** 2 - second ** 2 + far ** 2) / (2 * far)
    aside = math.sqrt(max(first ** 2 - along ** 2, 0)) * way
    long = math.hypot(across, down) or 1.0
    across, down = across / long, down / long
    return start[0] + along * across - aside * down, start[1] + along * down + aside * across


def raised_elbow(shoulder, wrist, first, second, way, whip=0.0, lead=(0.0, 0.0)):
    """The elbow of an arm from the side. He looks to the left.

    With the hand behind the head, the elbow swings out to the height of the shoulder. The two bones then point away from
    us, and they look shorter. In a throw the elbow goes before the hand: `whip` is the part of `lead`, the place of that
    elbow from the shoulder.
    """
    across, down = wrist[0] - shoulder[0], wrist[1] - shoulder[1]
    low = joint(shoulder, wrist, first, second, way)
    out = min(1.0, max(0.0, (across - 4) / 10)) * min(1.0, max(0.0, (14 - down) / 10))
    place = (0.55 * across, 0.25 * down + 4)
    far = math.hypot(across - place[0], down - place[1])
    if far > second:
        place = (across - (across - place[0]) * second / far, down - (down - place[1]) * second / far)
    elbow = [a + (shoulder[at] + place[at] - a) * out for at, a in enumerate(low)]
    return tuple(a + (shoulder[at] + lead[at] - a) * whip for at, a in enumerate(elbow))


# the angle between a forearm and the thumb end of a shaft in its hand. A wrist goes 35 degrees to the small finger and 20
# degrees to the thumb, and the shaft is at 80 degrees to the hand
SHAFT_ANGLE, SHAFT_LOW, SHAFT_HIGH = 80, 45, 100


def easy_elbow(shoulder, place):
    """The elbow that a hand at `place` likes, from the side. He looks to the left.

    With the hand before him, it hangs below the line from the shoulder to the hand. With a hand over the head it points
    forward, and with a hand behind him it goes behind him.
    """
    across, down = place[0] - shoulder[0], place[1] - shoulder[1]
    high, behind = min(1.0, max(0.0, (4 - down) / 24)), min(1.0, max(0.0, (across + 4) / 16))
    far = max(1.0, min(math.hypot(across, down), UPPER_ARM + FOREARM - 0.5))
    along = (UPPER_ARM ** 2 - FOREARM ** 2 + far ** 2) / (2 * far)
    hang = math.sqrt(max(0.0, UPPER_ARM ** 2 - along ** 2))
    across, down = across / far, down / far
    before = (across * along + down * hang - 7 * (1 - far / (UPPER_ARM + FOREARM)), down * along - across * hang)
    after = (22 + 4 * high, 20 - 18 * high)
    return tuple(shoulder[at] + before[at] + (after[at] - before[at]) * behind for at in (0, 1))


def steady(place, before):
    """A place that a joint likes, pulled to where it was in the frame before."""
    return place if before is None else (0.45 * place[0] + 0.55 * before[0], 0.45 * place[1] + 0.55 * before[1])


def shaft_arm(shoulder, middle, thumb, near_to, first, second, right, low=None, size=1.0):
    """An arm whose hand is on a shaft: the wrist, the elbow, and the side of the hand that we see. The last number is
    how far the elbow is from a place that the two bones permit.

    `middle` is the place of the hand on the shaft, and `thumb` the direction of the shaft to the thumb. The elbow is as
    near to `near_to` as the wrist permits. A bone that points to us or away from us looks shorter. `right` is the right
    hand. Its palm is to us where the thumb is clockwise from the hand, and for a left hand it is the opposite. `low` is
    the smallest angle, which a sword permits to be less, and `size` is that of the hand.
    """
    def tried(side, degrees, part):
        across, turned = thumb + side * math.radians(SHAFT_ANGLE), thumb + side * math.radians(degrees)
        wrist = (middle[0] - 6.5 * size * math.cos(across), middle[1] - 6.5 * size * math.sin(across))
        elbow = (wrist[0] - part * second * math.cos(turned), wrist[1] - part * second * math.sin(turned))
        upper = math.hypot(elbow[0] - shoulder[0], elbow[1] - shoulder[1])
        wrong = max(0.0, upper - first) + max(0.0, 0.3 * first - upper)
        # an elbow that is farther before him than the hand is hard to hold
        hard = max(0.0, wrist[0] - elbow[0]) if wrist[0] < shoulder[0] else 0.0
        # the elbow of a hand before him does not go over the line from the shoulder to the hand
        long = math.hypot(wrist[0] - shoulder[0], wrist[1] - shoulder[1]) or 1.0
        over = ((elbow[1] - shoulder[1]) * (wrist[0] - shoulder[0]) - (elbow[0] - shoulder[0]) * (wrist[1] - shoulder[1])) / long
        hard += 9.0 * max(0.0, over) if wrist[0] < shoulder[0] - 8 * size else 0.0
        # a wrist becomes straight in a blow, but it does not stay so
        hard += 0.22 * max(0.0, SHAFT_LOW - degrees)
        cost = math.hypot(elbow[0] - near_to[0], elbow[1] - near_to[1]) + 18 * (1 - part) + 100 * wrong + hard
        return cost, side, degrees, part, wrist, elbow, (side < 0) == right, wrong

    low = low or SHAFT_LOW
    best = min(tried(side, degrees, part / 10) for side in (-1, 1) for degrees in range(low, SHAFT_HIGH + 1, 5) for part in range(6, 11))
    # small steps round the best place, and thus the arm of the next frame does not jump
    for step in (2.0, 0.7, 0.25, 0.08):
        _, side, degrees, part = best[:4]
        best = min([best] + [tried(side, min(SHAFT_HIGH, max(low, degrees + step * a)), min(1.0, max(0.6, part + 0.02 * step * b))) for a in range(-3, 4) for b in range(-3, 4)])
    return best[4:]


# a foot from the side, from its ankle: the top of the ankle, the heel, the sole, the toes and the top of the foot
FOOT_SIDE = ((-4, -3), (-6.5, 2), (-7.5, 5), (-7, 7.6), (14, 7.6), (21, 7.6), (23.5, 6.6), (23, 4.6), (19, 3.0), (14, 2.0), (8, 0.0), (4, -3))
BALL, HEEL = (14.0, 7.6), (-7.0, 7.6)


def side_foot(ankle, toe, pitch=0.0, air=False, turned_to_us=False):
    """A foot from the side: the place of its ankle, its outline, and the move of a point of FOOT_SIDE.

    With `pitch` above 0 the heel is up, and the foot bends at its ball. The toes stay on the ground, or hang a little in
    the air. With `pitch` below 0 the foot stands on its heel, and the toes are up. `toe` is the way that it points. A
    foot that turns to us is shorter, and its toes are lower in the picture.
    """
    def turned(point, about, angle):
        across, down = point[0] - about[0], point[1] - about[1]
        return about[0] + across * math.cos(angle) - down * math.sin(angle), about[1] + across * math.sin(angle) + down * math.cos(angle)

    def at(across, down):
        if pitch < 0:
            across, down = turned((across, down), HEEL, pitch)
        else:
            across, down = turned((across, down), BALL, pitch if across <= BALL[0] else (0.45 * pitch if air else 0.0))
        if turned_to_us:
            across, down = across * 0.66, down + 0.17 * max(across, 0)
        return ankle[0] + toe * across, ankle[1] + down

    return at(0, 0), [at(*point) for point in FOOT_SIDE], at


def front_foot(ankle, wide=1.0):
    """A foot from the front: its outline, and the places of its five toes. The toes are nearer to us than the ankle."""
    x, y = ankle
    sole = y + ANKLE
    shape = curve([(x - 3.8, y - 3), (x - 5 * wide, sole - 4), (x - 6.6 * wide, sole - 0.5), (x - 5.4 * wide, sole + 2.4), (x, sole + 3.4), (x + 5.4 * wide, sole + 2.4), (x + 6.6 * wide, sole - 0.5),
                   (x + 5 * wide, sole - 4), (x + 3.8, y - 3)], 3)
    return shape, [(x + step * 2.6 * wide, sole + 1.9 - 0.22 * step * step) for step in (-2, -1, 0, 1, 2)]


def roll(hip, ankle, up):
    """How far the heel of a foot is up, from the place of the foot to the hip. He looks to the left."""
    behind = ankle[0] - hip[0]
    if ankle[1] - hip[1] < 56:
        # he kneels on this leg
        return 1.05 if behind > 10 else 0.0
    if up > 0.5:
        return min(0.95, 0.30 + behind / 30) if behind > 0 else -0.36 * min(1.0, -behind / 18)
    return min(0.80, max(0.0, (behind - 17) / 30))


# a person who walks, at each tenth of two steps. The first is the moment that the heel lands. The tables are in degrees:
# the thigh before the vertical, the bend of the knee, and the heel over the toes
GAIT_THIGH = (25, 21, 12, 3, -7, -16, -12, 6, 22, 29)
GAIT_KNEE = (4, 15, 15, 9, 5, 12, 38, 62, 52, 20)
GAIT_FOOT = (-20, 0, 0, 0, 7, 28, 60, 54, 20, -14)
# the part of the time of a foot on the ground, where its heel lands before the hip, and the way of two steps
GAIT_DOWN, GAIT_LANDS, GAIT_WAY = 0.60, 40.0, 162.0


def gait_angle(table, t):
    """An angle of a table at the part `t` of two steps, on a smooth line through its places."""
    place = (t % 1.0) * len(table)
    low = int(place)
    at = place - low
    before, first, last, after = (table[(low + step) % len(table)] for step in (-1, 0, 1, 2))
    return math.radians(first + 0.5 * at * (last - before + at * (2 * before - 5 * first + 4 * last - after + at * (3 * (first - last) + after - before))))


def stride(t, bones=1.0, foot=1.0):
    """A foot of a walk to the left: its place from the hip, its height, and the turn of its heel. The place is that of a flat
    foot.

    The ground takes a foot back with one speed. In the air, the angles of the thigh and of the knee give its place. `bones`
    is the size of the legs, and `foot` that of the foot.
    """
    part, pitch = t % 1.0, gait_angle(GAIT_FOOT, t)
    if part <= GAIT_DOWN:
        return bones * (GAIT_WAY * part - GAIT_LANDS), 0.0, pitch
    thigh = gait_angle(GAIT_THIGH, t)
    shin = thigh - gait_angle(GAIT_KNEE, t)
    across = -bones * (THIGH * math.sin(thigh) + SHIN * math.sin(shin))
    down = bones * (THIGH * math.cos(thigh) + SHIN * math.cos(shin))
    turned = side_foot((0.0, 0.0), -1, pitch, True)[0]
    up = bones * (THIGH + SHIN - stride_drop(t)) - down + foot * turned[1]
    return across - foot * turned[0], max(0.6, up), pitch


def stride_drop(t):
    """How far down the hip goes. It is lowest as a heel lands, and highest over a straight leg."""
    return 3.3 + 3.1 * math.cos(4 * math.pi * (t - 0.01))


def stride_surge(t):
    """How far the body is before its middle place. It goes fast as the toes push, and slow as the next heel lands."""
    return 2.2 * math.sin(4 * math.pi * (t - 0.06))


def stride_weight(t):
    """How far down a weight on the shoulder is from its place. It comes after the hip."""
    return 2.4 * math.cos(4 * math.pi * (t - 0.10))


def stride_hand(t, reach):
    """The free hand of a walk, from its shoulder. It goes against the leg on its side, and its elbow bends before him."""
    turned, far = math.radians(26) * math.cos(2 * math.pi * t) - 0.05, reach * (0.945 + 0.035 * math.cos(2 * math.pi * t))
    return far * math.sin(turned), far * math.cos(turned)


def limb(name, points, widths, colors, light=-1):
    """A limb through its joints, with a width at each tenth of each bone."""
    path, wide = [], []
    for bone in range(len(points) - 1):
        (x, y), (to_x, to_y) = points[bone], points[bone + 1]
        for step in range(9 if bone < len(points) - 2 else 10):
            at = step / 9
            path.append((x + (to_x - x) * at, y + (to_y - y) * at))
            place = at * (len(widths[bone]) - 1)
            low = min(int(place), len(widths[bone]) - 2)
            wide.append(widths[bone][low] + (widths[bone][low + 1] - widths[bone][low]) * (place - low))
    dark, middle, bright = colors
    shapes = [ribbon(path, wide)] + [ellipse(x, y, wide[min(9 * at, len(wide) - 1)], wide[min(9 * at, len(wide) - 1)], 16)
                                     for at, (x, y) in enumerate(points)]
    shade = ribbon([(x - 0.5 * light * half, y + 0.1 * half) for (x, y), half in zip(path, wide)], [0.55 * half for half in wide])
    shine = ribbon([(x + 0.45 * light * half, y) for (x, y), half in zip(path, wide)][2:-2], [0.22 * half for half in wide][2:-2])
    return layer(name, shaded(painted(middle, *shapes), painted(dark, shade) + painted(bright, shine)), EDGE)


SUIT_COLORS, SKIN_COLORS = (SUIT_DARK, SUIT, SUIT_LIGHT), (SKIN_DARK, SKIN, SKIN_LIGHT)
LEG = ([8.6, 9.0, 8.0, 6.6, 6.0], [6.0, 6.8, 6.4, 4.6, 3.6])
ARM = ([5.6, 5.4, 5.2, 4.2], [4.3, 4.7, 4.0, 2.9])


def leg(name, hip, ankle, way):
    return limb(name, [hip, joint(hip, ankle, THIGH, SHIN, way), ankle], LEG, SUIT_COLORS)


def arm(name, shoulder, wrist, way):
    return limb(name, [shoulder, joint(shoulder, wrist, UPPER_ARM, FOREARM, way), wrist], ARM, SUIT_COLORS)


def foot(name, ankle, toe):
    """A foot from the side. `toe` is the way that it points, and 0 is a foot from the front."""
    x, y = ankle
    sole = y + ANKLE
    if toe == 0:
        shape = [(x - 3.5, y - 2), (x + 3.5, y - 2), (x + 5.5, sole - 3), (x + 5, sole), (x - 5, sole), (x - 5.5, sole - 3)]
    else:
        shape = [(x + 4 * toe, y - 3), (x - 4 * toe, y - 3), (x - 7 * toe, sole - 3), (x - 7 * toe, sole), (x + (FOOT - 7) * toe, sole),
                 (x + (FOOT - 7) * toe, sole - 2.5), (x + (FOOT - 12) * toe, sole - 5), (x + 8 * toe, sole - 7)]
    return layer(name, shaded(painted(SUIT_DARK, shape), painted(SUIT, line([(shape[0][0], shape[0][1] + 2), (shape[-1][0], shape[-1][1] + 1)]))), EDGE)


def hand(name, wrist, angle=math.pi / 2, thumb=1, colors=SKIN_HAND, size=1.0):
    """A hand at rest, with its fingers a little bent. `thumb` is the side of the thumb, and 0 is a hand that hides it."""
    deep, dark, middle, bright = colors
    side = thumb or 1

    def at(along, aside):
        along, aside = along * size, aside * size * side
        return (wrist[0] + along * math.cos(angle) - aside * math.sin(angle), wrist[1] + along * math.sin(angle) + aside * math.cos(angle))

    shapes = [curve([at(-1, -2.8), at(3, -3.4), at(8, -4.9), at(11, -4.9), at(11, 4.9), at(8, 4.9), at(3, 3.4), at(-1, 2.8)], 3)]
    lines = painted(dark, [at(-1, -4), at(3, -4.4), at(8, -6), at(20, -6), at(20, -2.6), at(10, -2.6), at(3, -1.6), at(-1, -1.4)])
    fingers = ((3.8, 17.6), (1.3, 19.6), (-1.3, 19.0), (-3.8, 16.4))
    for place, long in fingers:
        shapes.append(ribbon([at(9, place), at(14, place * 0.97), at(long, place * 0.88 + 0.7)], [1.5 * size, 1.45 * size, 1.2 * size]))
    for (place, long), (other, short) in zip(fingers, fingers[1:]):
        between = (place + other) / 2
        lines += painted(deep, line([at(10.5, between), at(14, between), at(min(long, short) + 1, between * 0.94 + 0.6)]))
    lines += painted(bright, line([at(3, 1), at(8, 1.6)]), line([at(11.5, 1.3), at(14, 1.3)]))
    if thumb:
        shapes.append(ribbon([at(2, 2.4), at(5.5, 5.4), at(9.5, 7.2), at(13, 7.0)], [2.0 * size, 2.0 * size, 1.6 * size, 1.2 * size]))
        lines += painted(deep, line([at(9, 5.2), at(14, 5.4)])) + painted(bright, line([at(6, 6.2), at(9, 7.6)]))
    return layer(name, shaded(painted(middle, *shapes), lines), EDGE)


def grip(name, wrist, middle, angle, palm, colors=SKIN_HAND, size=1.0):
    """A hand closed on a grip at `middle`. `angle` is the direction of the grip to the thumb.

    With `palm` its palm is to us. The fingers come round the grip, their tips are on the side of the wrist, and the thumb
    goes over the grip. Without it, the back of the hand is to us, and the fingers go round the far edge out of sight.
    """
    deep, dark, skin, bright = colors
    aside = -(wrist[0] - middle[0]) * math.sin(angle) + (wrist[1] - middle[1]) * math.cos(angle)
    # a forearm in the line of the grip has the tips of the fingers above it
    side = (1 if aside > 0 else -1) if abs(aside) > 2.5 * size else (1 if math.cos(angle) < 0 else -1)

    def at(along, across):
        along, across = along * size, across * size * side
        return middle[0] + along * math.cos(angle) - across * math.sin(angle), middle[1] + along * math.sin(angle) + across * math.cos(angle)

    places = (3.9, 1.3, -1.3, -3.9)
    wrist_shape = ribbon([wrist, at(-0.8, 3.2)], [3.0 * size, 3.8 * size])
    if palm:
        heel = curve([at(4.6, 1), at(4.6, 5.4), at(0, 7.0), at(-4.6, 5.6), at(-5.2, 1), at(4.6, 1)], 3)
        out = layer(name, shaded(painted(skin, wrist_shape, heel), painted(dark, [at(-1.5, 8), at(-6, 7), at(-6, 0), at(-2.5, 0)])), EDGE)
        thumb = ribbon(curve([at(0.5, 5.6), at(4.6, 5.8), at(7.2, 3.4), at(7.4, 0.2)], 4), [(2.1 - 0.06 * step) * size for step in range(13)])
        out += layer(name + ": thumb", shaded(painted(skin, thumb), painted(bright, line([at(5.2, 5.4), at(7.4, 2.6)])) + painted(dark, line([at(3.2, 3.8), at(5.4, 2.6)]))), EDGE)
        # no edge is between the thumb and the palm
        out += painted(skin, ribbon([at(-1.2, 5.2), at(2.2, 5.2)], [1.4 * size, 1.4 * size]))
        bars = [ribbon([at(place, -4.0), at(place, 2.4)], [1.6 * size, 1.5 * size]) for place in places]
        lines = painted(dark, [at(6, -5.8), at(-6, -5.8), at(-6, -3.4), at(6, -3.4)])
        lines += painted(bright, *[line([at(place + 0.3, -2.2), at(place + 0.3, 1.0)]) for place in places], *[[at(place, 3.0)] for place in places])
        lines += painted(deep, *[line([at(place, -5.8), at(place, 4.0)]) for place in (2.6, 0, -2.6)])
        return out + layer(name + ": fingers", shaded(painted(skin, *bars), lines), EDGE)
    back = curve([at(5.4, -3.6), at(5.8, 0.5), at(4.4, 5.0), at(0, 6.4), at(-4.4, 5.2), at(-5.8, 0.5), at(-5.4, -3.6), at(-3, -5.2), at(3, -5.2), at(5.4, -3.6)], 3)
    thumb = ribbon([at(3.4, 4.0), at(6.4, 1.6), at(7.2, -0.8)], [1.7 * size, 1.5 * size, 1.1 * size])
    lines = painted(dark, [at(-2.6, 8), at(-7, 6), at(-7, -6), at(-4.2, -6), at(-4.0, 1)])
    lines += painted(deep, *[line([at(place, -6), at(place, -0.8)]) for place in (2.6, 0, -2.6)], line([at(5.4, -3), at(5.6, 0.2)]))
    lines += painted(bright, *[line([at(place, 0.6), at(place, -2.4)]) for place in places[:3]], [at(places[3], 0.6)], line([at(4.6, 3.6), at(6.8, 1.2)]))
    return layer(name, shaded(painted(skin, wrist_shape, back, thumb), lines), EDGE)


def head_front(x, y, back=False):
    """The head with its chin at y. From the back it shows the hair alone."""
    half = curve([(0, -34), (6, -33), (10.5, -28), (11.6, -21), (11, -14), (9, -7), (5, -1.5), (0, 0)], 4)
    skull = [(x + across, y + down) for across, down in both_sides(half, 0)]
    ears = painted(SKIN, ellipse(x - 12, y - 15, 1.8, 3.6, 10)) + painted(SKIN_DARK, ellipse(x + 12, y - 15, 1.8, 3.6, 10))
    lines = painted(SKIN_DARK, [(x + 5, y - 34), (x + 13, y - 30), (x + 13, y), (x + 3, y), (x + 8, y - 8), (x + 8, y - 24)])
    if back:
        hair = [(x - 13, y - 35), (x + 13, y - 35), (x + 13, y - 10), (x + 7, y - 5), (x, y - 4), (x - 7, y - 5), (x - 13, y - 10)]
        lines += painted(HAIR, hair) + painted(HAIR_LIGHT, line([(x - 6, y - 30), (x - 7, y - 14)]), line([(x - 1, y - 31), (x - 2, y - 12)]))
        return layer("ears", ears, EDGE) + layer("head", shaded(painted(SKIN, skull), lines), EDGE)
    lines += painted(SKIN_LIGHT, ellipse(x - 5, y - 11, 2.4, 1.8, 10), line([(x - 1, y - 16), (x - 1, y - 11)]))
    for side in (-1, 1):
        lines += painted(HAIR, line([(x + 2.5 * side, y - 19), (x + 8 * side, y - 20)])) + painted("f4ece4", line([(x + 3 * side, y - 17), (x + 7 * side, y - 17)]))
        lines += painted("241a1c", line([(x + 5 * side, y - 17), (x + 5 * side, y - 17)]))
    lines += painted(SKIN_DARK, line([(x - 2, y - 9), (x + 2, y - 9)])) + painted("7c3f38", line([(x - 4, y - 5), (x + 4, y - 5)]))
    lines += painted(HAIR, [(x - 13, y - 35), (x + 13, y - 35), (x + 13, y - 20), (x + 10, y - 24), (x + 4, y - 27), (x - 4, y - 26), (x - 10, y - 23), (x - 13, y - 19)])
    lines += painted(HAIR_LIGHT, line([(x - 7, y - 30), (x + 1, y - 31)]))
    return layer("ears", ears, EDGE) + layer("head", shaded(painted(SKIN, skull), lines), EDGE)


def head_side(x, y):
    """The head that looks to the left. Its parts have the heights of the front view."""
    skull = curve([(-9, -22), (-8, -29), (-2, -33.5), (6, -33), (12, -28), (13.5, -20), (11, -12), (6, -7)], 4)
    face = [(4, -4), (-2, -1), (-7, 0), (-9, -2), (-8.5, -4), (-10, -5.5), (-9.5, -8), (-12.5, -10), (-10, -16), (-10.5, -18)]
    shape = [(x + across, y + down) for across, down in skull + face]
    hair = [(-9, -24), (-5, -36), (15, -36), (16, -8), (8, -7), (6, -12), (4, -19), (-2, -24)]
    lines = painted(SKIN_DARK, [(x + 1, y - 7), (x + 8, y - 12), (x + 8, y), (x - 6, y + 1)]) + painted(SKIN_LIGHT, [(x - 7, y - 12), (x - 3, y - 13), (x - 3, y - 10)])
    lines += painted(HAIR, *[[(x + across, y + down) for across, down in hair]], line([(x - 10, y - 19), (x - 5, y - 20)]))
    lines += painted(HAIR_LIGHT, line([(x, y - 31), (x + 8, y - 27), (x + 11, y - 18)]))
    lines += painted("f4ece4", line([(x - 9, y - 17), (x - 6, y - 17)])) + painted("241a1c", [(x - 8, y - 17)])
    lines += painted("7c3f38", line([(x - 9, y - 5), (x - 5, y - 5)])) + painted(SKIN, ellipse(x + 4, y - 15, 2, 3.5, 12)) + painted(SKIN_DARK, ellipse(x + 4, y - 15, 0.8, 2, 8))
    return layer("head", shaded(painted(SKIN, shape), lines), EDGE)


def torso_front(x, ground, back=False):
    top = ground - SHOULDER_HIGH
    hip = ground - HIP_HIGH
    half = curve([(4.5, top - 8), (7, top - 4), (16, top - 2.5), (SHOULDERS + 2, top + 2), (20, top + 12), (17.5, top + 24), (14.5, top + 37),
                  (15.5, hip - 9), (18.5, hip), (18, hip + 8), (1.5, hip + 11)], 4)
    shape = [(x + across, down) for across, down in both_sides(half, 0)]
    lines = painted(SUIT_DARK, [(x + 9, top - 4), (x + 30, top), (x + 24, hip + 12), (x + 8, hip + 11), (x + 11, hip - 12), (x + 10, top + 30), (x + 14, top + 14)])
    if back:
        lines += painted(SUIT_DARK, line([(x, top + 2), (x, hip - 4)]), line([(x - 14, top + 8), (x - 7, top + 17)]), line([(x + 7, top + 17), (x + 14, top + 8)]))
    else:
        lines += painted(SUIT_DARK, line([(x, top + 8), (x, hip - 6)]), line([(x - 15, top + 17), (x - 8, top + 20), (x - 1, top + 17)]), line([(x + 1, top + 17), (x + 8, top + 20)]))
    lines += painted(SUIT_LIGHT, line([(x - 18, top + 1), (x - 10, top)]), line([(x - 15, top + 8), (x - 13, top + 14)]))
    return layer("torso", shaded(painted(SUIT, shape), lines), EDGE)


def neck(x, chin):
    shape = [(x - 5.5, chin - 7), (x + 5.5, chin - 7), (x + 5.5, chin + 7), (x + 9, chin + 11), (x - 9, chin + 11), (x - 5.5, chin + 7)]
    return layer("neck", shaded(painted(SKIN, shape), painted(SKIN_DARK, [(x - 6, chin - 7), (x + 6, chin - 7), (x + 8, chin + 11), (x + 3, chin + 9), (x + 1, chin + 3), (x - 6, chin + 1)])), EDGE)


def standing(x, ground, back=False):
    """The figure at rest from the front or from the back."""
    top, hip, chin = ground - SHOULDER_HIGH, ground - HIP_HIGH, ground - TALL + HEAD
    out = []
    for side in (-1, 1):
        ankle = (x + side * (HIPS + 2.5), ground - ANKLE)
        out += foot("foot", ankle, 0) + leg("leg", (x + side * HIPS, hip), ankle, -side)
    out += neck(x, chin) + torso_front(x, ground, back)
    for side in (-1, 1):
        shoulder = (x + side * (SHOULDERS - 1), top + 5)
        wrist = (x + side * (SHOULDERS + 8), top + 5 + UPPER_ARM + FOREARM - 3)
        out += hand("hand", wrist, thumb=0 if back else side) + arm("arm", shoulder, wrist, -side)
    return out + head_front(x, chin, back)


def profile(x, ground):
    """The figure at rest from its left side."""
    top, hip, chin = ground - SHOULDER_HIGH, ground - HIP_HIGH, ground - TALL + HEAD
    out = []
    for across in (4, 0):
        ankle = (x + across + 1, ground - ANKLE)
        out += foot("foot", ankle, -1) + leg("leg", (x + across, hip), ankle, 1)
    body = curve([(x - 2, top - 8), (x - 7, top), (x - 12, top + 13), (x - 11, top + 24), (x - 8, top + 37), (x - 8, hip - 4), (x - 8, hip + 8),
                  (x + 9, hip + 8), (x + 11.5, hip), (x + 7.5, hip - 14), (x + 7, top + 30), (x + 10.5, top + 14), (x + 9, top + 2), (x + 5, top - 7)], 4)
    lines = painted(SUIT_DARK, [(x + 2, top - 6), (x + 14, top), (x + 14, hip + 9), (x + 2, hip + 9), (x + 4, hip - 14), (x + 3, top + 28)]) + painted(SUIT_LIGHT, line([(x - 9, top + 8), (x - 10, top + 16)]))
    out += neck(x + 0.5, chin) + layer("torso", shaded(painted(SUIT, body), lines), EDGE)
    wrist = (x - 3, top + 5 + UPPER_ARM + FOREARM - 1.5)
    return out + hand("hand", wrist, 1.68) + arm("arm", (x + 0.5, top + 5), wrist, -1) + head_side(x + 0.5, chin)


def blade(name, hand_at, angle, long, rapier):
    """A sword with its grip in the hand at `hand_at`."""
    def at(along, aside=0.0):
        return hand_at[0] + along * math.cos(angle) - aside * math.sin(angle), hand_at[1] + along * math.sin(angle) + aside * math.cos(angle)

    wide = 1.5 if rapier else 2.1
    steel = [at(6, -wide), at(6 + long * 0.9, -0.6), at(6 + long), at(6 + long * 0.9, 0.6), at(6, wide)]
    out = layer(name, shaded(painted(STEEL, steel), painted(STEEL_DARK, line([at(6, wide), at(6 + long, 0.5)])) + painted(STEEL_LIGHT, line([at(6, -0.5), at(6 + long)]))), EDGE)
    handle = ribbon([at(-8), at(6)], (1.5, 1.5))
    cross = 11 if rapier else 6
    guard = [ribbon([at(6, -cross), at(6, cross)], (1.1, 1.1)), ellipse(*at(-9), 2.4, 2.4, 12)]
    return out + layer(name + " grip", painted(GRIP, handle) + painted(STEEL, *guard) + painted(STEEL_LIGHT, [at(-10, -1)]), EDGE)


def knuckle_bow(hand_at, angle):
    """The cup and the bow of the rapier, which go over the hand."""
    def at(along, aside):
        return hand_at[0] + along * math.cos(angle) - aside * math.sin(angle), hand_at[1] + along * math.sin(angle) + aside * math.cos(angle)

    cup = curve([at(7, -7.5), at(3.5, -6), at(2, 0), at(3.5, 6), at(7, 7.5)], 4) + [at(8, 0)]
    bow = ribbon(curve([at(5, 7), at(0, 8), at(-6, 5), at(-9, 1)], 5), (0.8, 0.8))
    return layer("cup", shaded(painted(STEEL, cup, bow), painted(STEEL_DARK, [at(3, 1), at(8, 1), at(8, 8), at(3, 7)]) + painted(STEEL_LIGHT, line([at(4, -4), at(3.5, -1)]))), EDGE)


def guard(x, ground):
    """The guard to the left. The right foot and the rapier are forward, and the chest thus faces us."""
    hip, top = ground - HIP_HIGH + 13, ground - SHOULDER_HIGH + 14
    chin = top - ((TALL - HEAD) - SHOULDER_HIGH)
    front_hip, back_hip = (x - HIPS + 1, hip), (x + HIPS, hip)
    front_ankle, back_ankle = (x - 37, ground - ANKLE), (x + 31, ground - ANKLE)
    out = foot("rear foot", back_ankle, 0) + leg("rear leg", back_hip, back_ankle, -1)
    out += foot("lead foot", front_ankle, -1) + leg("lead leg", front_hip, front_ankle, 1)
    lean = 3
    out += neck(x + lean, chin)
    shift_down = top + SHOULDER_HIGH
    body = torso_front(x + lean * 0.6, shift_down)
    out += body
    lead, rear = (x - SHOULDERS + 4, top + 5), (x + SHOULDERS + 1, top + 4)
    # the rapier arm is not straight, and a feint can thus still go out
    wrist = (x - 70, top + 20)
    angle = math.pi + 0.10
    middle = (wrist[0] + 5.5 * math.cos(angle), wrist[1] + 5.5 * math.sin(angle))
    out += arm("rapier arm", lead, wrist, -1) + blade("rapier", middle, angle, RAPIER, True) + grip("rapier hand", wrist, middle, angle, True) + knuckle_bow(middle, angle)
    out += head_side(x + lean, chin)
    dirk_wrist = (x - 22, top + 17)
    dirk_angle = math.pi + 0.8
    dirk_middle = (dirk_wrist[0] - 5.5, dirk_wrist[1] - 1)
    out += arm("dirk arm", rear, dirk_wrist, -1) + blade("dirk", dirk_middle, dirk_angle, DIRK, False) + grip("dirk hand", dirk_wrist, dirk_middle, dirk_angle, False)
    return out


def figure():
    wide, high, ground = 700, 260, 236
    out = ["; duelist_figure: drawn by rpx", "new-sprite %d %d" % (wide, high), "contour"]
    out += painted("cdc7c0", [(0, 0), (wide, 0), (wide, high), (0, high)])
    # a line at each head of the height
    for heads in range(7):
        y = ground - heads * HEAD
        out += painted("a39c96" if heads else "6d6663", line([(8, y), (wide - 8, y)]))
    for x in (64, 164, 264, 590):
        out += painted("97908b", ellipse(x, ground + 1, 52 if x == 590 else 30, 5, 28))
    return out + standing(64, ground) + profile(164, ground) + standing(264, ground, True) + guard(590, ground)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    written(sys.argv[1], figure())

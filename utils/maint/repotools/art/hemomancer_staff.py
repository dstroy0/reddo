# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the staff of the hemomancer, and of the hemomancer with that staff.

    hemomancer_staff.py staff <out.macro>
    hemomancer_staff.py wizard <out.macro>

Each motion has a whole number of turns in the 24 frames. Thus the last frame leads into the first.
"""

import math
import sys

import hemomancer_hands as hands
import hemomancer_parts as parts
import hemomancer_portrait
from macro_layers import curve, drop, ellipse, line, moved, painted, ribbon, written

FRAMES = 24
TURN = 2 * math.pi
EDGE = "08080c"
METAL_DEEP, METAL_DARK, METAL, METAL_LIGHT, METAL_SHINE = "0e0f14", "1b1d25", "333743", "5f6575", "a4acba"

# the middle and the half sizes of the glass
GLASS_X, GLASS_Y, GLASS_WIDE, GLASS_HIGH = 64, 66, 25, 35


def glass_half(y, less=0.0):
    """Half the width of the glass at a height. The glass is wide below its middle and narrow at the top."""
    at = (y - GLASS_Y) / (GLASS_HIGH - less)
    if abs(at) >= 1:
        return 0.0
    return (GLASS_WIDE - less) * math.sqrt(1 - at * at) * (0.92 + 0.14 * at)


def glass_shape(less=0.0, top=None, bottom=None):
    """The glass, or the part of it between two heights."""
    first = GLASS_Y - GLASS_HIGH + less if top is None else top
    last = GLASS_Y + GLASS_HIGH - less if bottom is None else bottom
    rows = [first + (last - first) * step / 24 for step in range(25)]
    return [(GLASS_X + glass_half(y, less), y) for y in rows] + [(GLASS_X - glass_half(y, less), y) for y in rows[::-1]]


def vessel(t):
    def level(x):
        across = (x - GLASS_X) / GLASS_WIDE
        return 55 + 3.2 * across * math.sin(TURN * t) + 1.3 * math.sin(4 * across + 2 * TURN * t)

    def under(depth, left=-1.0, right=1.0, less=3.0):
        """The blood below its surface, from one side of the glass to the other."""
        half = glass_half(58, less)
        across = [GLASS_X + half * (left + (right - left) * step / 20) for step in range(21)]
        surface = [(x, level(x) + depth) for x in across]
        rows = [58 + depth + (GLASS_Y + GLASS_HIGH - less - 58 - depth) * step / 16 for step in range(17)]
        return surface + [(GLASS_X + right * glass_half(y, less), y) for y in rows] + \
            [(GLASS_X + left * glass_half(y, less), y) for y in rows[::-1]]

    out = painted(EDGE, glass_shape(-2.5)) + painted(parts.GLASS, glass_shape()) + painted("20242d", glass_shape(2))
    out += painted("2d333f", glass_shape(4, 36, 56))
    out += painted(parts.BLOOD, under(0)) + painted(parts.BLOOD_DARK, under(6, 0.25, 1.0)) + painted("5a0812", under(4, 0.0, 0.3))
    out += painted(parts.BLOOD_LIGHT, under(3, -0.82, -0.38, 4))
    # the surface has an edge that catches the light
    half = glass_half(56, 3)
    surface = [(GLASS_X + half * (step / 10 - 1), level(GLASS_X + half * (step / 10 - 1))) for step in range(21)]
    out += painted(parts.BLOOD_LIGHT, ribbon(surface, (1.0, 1.0)))
    out += painted(parts.BLOOD_WET, line(surface[3:9]), line(surface[14:17]))
    # a slow thread of light blood turns in the dark blood
    thread = [(GLASS_X + 11 * math.cos(TURN * (t + step / 14)) * (1 - step / 20), 74 + step * 1.3) for step in range(14)]
    out += painted(parts.BLOOD_LIGHT, ribbon(thread, (1.4, 0.3)))
    for place, start, size in ((-7, 0.0, 1.6), (9, 0.35, 1.2), (2, 0.7, 2.0)):
        rise = (t + start) % 1.0
        y = 92 - 32 * rise
        out += painted(parts.BLOOD_WET, ellipse(GLASS_X + place + 1.5 * math.sin(2 * TURN * rise), y, size, size, 10))
    shine = [(GLASS_X - glass_half(y) + 5, y) for y in range(42, 74, 3)]
    out += painted(parts.GLASS_LIGHT, ribbon(shine, [0.4, 1.0, 1.6, 2.0, 2.0, 1.8, 1.5, 1.2, 0.9, 0.6, 0.3]))
    return out + painted(parts.GLASS_LIGHT, ellipse(GLASS_X - 17, 79, 1.2, 1.6, 8),
                         line([(GLASS_X + glass_half(y) - 3, y) for y in range(76, 90, 3)]))


def talon(points, thick, lit):
    """A talon with its dark edge, its body, its shade and its light."""
    path = curve(points, 7)
    count = len(path) - 1
    wide = [thick * (1 - (at / count) ** 2.2) + 0.2 for at in range(count + 1)]
    out = painted(EDGE, ribbon(path, [each + 1.8 for each in wide]))
    out += painted(METAL, ribbon(path, wide))
    shade = [(x + 0.35 * half * (1 if lit < 0 else 1.2), y + 0.2 * half) for (x, y), half in zip(path, wide)]
    out += painted(METAL_DARK, ribbon(shade, [0.62 * each for each in wide]))
    light = [(x - 0.5 * half, y - 0.25 * half) for (x, y), half in zip(path, wide)]
    out += painted(METAL_LIGHT, ribbon(light[2:-4], [0.28 * each for each in wide[2:-4]]))
    out += painted(METAL_SHINE, line(light[count // 2:count // 2 + 4]))
    # the joints of the talon
    for at in (count // 4, count // 2, 3 * count // 4):
        (x, y), (next_x, next_y), half = path[at], path[at + 1], wide[at]
        long = math.hypot(next_x - x, next_y - y) or 1.0
        across, down = -(next_y - y) / long * half, (next_x - x) / long * half
        out += painted(METAL_DEEP, line([(x - across, y - down), (x + across, y + down)]))
    return out


def shaft_x(y):
    return 64 + 2.6 * math.sin((y - 112) / 27.0)


def shaft(t, bottom):
    rows = list(range(112, int(bottom) - 11, 4))
    path = [(shaft_x(y), y) for y in rows]
    end = path[-1][0]
    out = painted(EDGE, ribbon(path, (7.6, 6.2)), [(end - 6, rows[-1]), (end + 6, rows[-1]), (end + 1, bottom + 1), (end - 1, bottom + 1)])
    out += painted(METAL, ribbon(path, (5.8, 4.4)))
    out += painted(METAL_DARK, ribbon([(x + 2.4, y) for x, y in path], (3.2, 2.0)))
    out += painted(METAL_LIGHT, ribbon([(x - 3.8, y) for x, y in path], (0.9, 0.7)))
    for y in range(124, int(bottom) - 22, 13):
        x = shaft_x(y)
        out += painted(METAL_DEEP, line([(x - 5, y + 5), (x, y + 2), (x + 5, y - 3)]))
    # the channel of the blood, with drops of light that go up to the glass
    channel = [(x, y) for x, y in path if y < bottom - 24]
    out += painted(METAL_DEEP, ribbon(channel, (1.9, 1.7))) + painted(parts.BLOOD, ribbon(channel, (0.9, 0.8)))
    long = channel[-1][1] - channel[0][1]
    for start in range(4):
        y = channel[-1][1] - long * ((t + start / 4) % 1.0)
        tail = [(shaft_x(y + step), y + step) for step in range(0, 13, 3) if y + step < channel[-1][1]]
        if len(tail) > 1:
            out += painted(parts.BLOOD_LIGHT, ribbon(tail, (1.6, 0.3)))
        out += painted(parts.BLOOD_WET, [(shaft_x(y), y), (shaft_x(y) + 1, y), (shaft_x(y), y + 1)])
    # rings of bone
    for y in range(146, int(bottom) - 30, 58):
        x = shaft_x(y)
        out += painted(EDGE, ellipse(x, y, 9.5, 6, 20)) + painted(parts.BONE_DARK, ellipse(x, y, 7.8, 4.3, 20))
        out += painted(parts.BONE, ellipse(x - 1.2, y - 0.8, 6.2, 3.0, 20)) + painted("f6efdc", line([(x - 5, y - 2), (x - 1, y - 3)]))
        out += painted("5d563f", line([(x + 2, y - 3), (x + 1, y), (x + 3, y + 2)]))
    tip = rows[-1]
    out += painted(METAL_LIGHT, [(end - 4, tip), (end + 4, tip), (end, bottom - 1)])
    return out + painted(METAL_DARK, [(end, tip), (end + 4, tip), (end, bottom - 1)])


def staff(t, bottom=252):
    """The strokes of the staff at the part `t` of its loop."""
    open_by = 1.8 * math.sin(TURN * t)

    def outer(side):
        return [(64 + 6 * side, 114), (64 + side * (28 + 0.3 * open_by), 103), (64 + side * (41 + open_by), 78),
                (64 + side * (39 + open_by), 48), (64 + side * (26 + open_by), 24), (64 + side * (12 + 0.6 * open_by), 12)]

    def inner(side):
        return [(64 + 4 * side, 115), (64 + side * 17, 104), (64 + side * (23 + 0.4 * open_by), 88),
                (64 + side * (19 + 0.5 * open_by), 73)]

    out = shaft(t, bottom)
    for side in (-1, 1):
        spur = [(64 + side * (39 + open_by), 84), (64 + side * (54 + open_by), 70), (64 + side * (40 + open_by), 68)]
        big = [(64 + side * (38 + open_by), 87), (64 + side * (57 + open_by), 69), (64 + side * (39 + open_by), 65)]
        out += painted(EDGE, big) + painted(METAL if side < 0 else METAL_DARK, spur)
        out += talon(outer(side), 6.0, -side)
    out += vessel(t)
    for side in (-1, 1):
        out += talon(inner(side), 4.6, -side)
    out += talon([(64, 118), (66, 106), (66, 95), (62, 84)], 5.0, 1)
    # the socket that holds the talons
    out += painted(EDGE, ellipse(64, 116, 15, 8.5, 28)) + painted(METAL, ellipse(64, 116, 13, 6.5, 28))
    out += painted(METAL_DARK, ellipse(66.5, 117.5, 10, 4.6, 24)) + painted(METAL_LIGHT, line([(54, 113), (58, 111), (64, 110)]))
    out += painted(parts.BONE, *[ellipse(64 + 9 * step, 117 - 0.8 * step * step, 1.6, 1.8, 10) for step in (-1, 0, 1)])
    # blood comes out at the socket and falls
    for x, start, size in ((49, 0.1, 2.6), (80, 0.6, 2.2)):
        part = (t + start) % 1.0
        if part < 0.35:
            out += painted(parts.BLOOD_LIGHT, drop(x, 121 + 6 * part, size * (0.3 + 2 * part)))
        elif part < 0.95:
            y = 123 + 300 * (part - 0.35) ** 2
            out += painted(parts.BLOOD_LIGHT, drop(x, y, size * min(1.0, (0.95 - part) * 6))) + painted(parts.BLOOD_WET, [(x - 1, y)])
    return out


def placed(lines, scale, x, y):
    """The strokes at another size: the point (64, 10) goes to (x, y)."""
    return moved(lines, lambda across, down: (x + (across - 64) * scale, y + (down - 10) * scale))


def staff_macro():
    lines = ["; 10_vessel: drawn by rpx", "new-sprite 128 256", "contour"]
    for frame in range(FRAMES):
        lines += ["new-empty-frame"] if frame else []
        lines += ["frame-duration 70"] + staff(frame / FRAMES)
    return lines


def wizard_macro():
    lines = ["; 10_hemomancer: drawn by rpx"] + hemomancer_portrait.portrait(still=True)[1:]
    lines += ["flatten", "frame-duration 70", "new-layer spell", "new-layer staff"]
    lines += hands.front_fingers() + ["new-frame"] * (FRAMES - 1)
    for name, strokes in (("spell", lambda t: parts.spell_strokes(0.4 - TURN * t, t) + ["outline 1c0206"]),
                          ("staff", lambda t: placed(staff(t, 402), 0.6, 186, 10))):
        lines += ["select-layer " + name]
        for frame in range(FRAMES):
            lines += ["go-to-frame %d" % (frame + 1)] + strokes(frame / FRAMES)
    return lines


if __name__ == "__main__":
    if len(sys.argv) != 3 or sys.argv[1] not in ("staff", "wizard"):
        sys.exit(__doc__)
    written(sys.argv[2], staff_macro() if sys.argv[1] == "staff" else wizard_macro())

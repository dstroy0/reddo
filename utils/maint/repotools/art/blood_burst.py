# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the blood burst: blood_burst.py <out.macro>

Drops come together, burst into spikes, and go back to the center. The last frame is empty.
"""

import math
import random
import sys

from hemomancer_parts import BLOOD, BLOOD_LIGHT, BLOOD_WET
from macro_layers import curve, ellipse, painted, ribbon, written

FRAMES = 24
TURN = 2 * math.pi
OUTLINE = "1c0206"
# the length of the spikes and the size of the middle, in the frames of the burst
GROW = {9: (0.46, 18.0), 10: (0.82, 19.0), 11: (1.0, 17.0), 12: (1.06, 13.0), 13: (1.08, 8.5)}


def spikes():
    chance = random.Random(4)
    out = []
    for at in range(15):
        out.append({"angle": TURN * (at + chance.uniform(-0.28, 0.28)) / 15, "long": (45, 32, 39)[at % 3] + chance.uniform(-4, 4),
                    "thick": (6.2, 3.6, 4.8)[at % 3] + chance.uniform(-0.4, 0.6), "bend": chance.uniform(-5, 5), "late": chance.uniform(0, 0.18)})
    return out


SPIKES = spikes()


def blob(x, y, size, frame, rough=0.07):
    """A round body of blood whose edge moves."""
    return [(x + size * (1 + rough * math.sin(5 * angle + frame) + 0.6 * rough * math.sin(3 * angle - 1.7 * frame)) * math.cos(angle),
             y + size * (1 + rough * math.sin(5 * angle + frame) + 0.6 * rough * math.sin(3 * angle - 1.7 * frame)) * math.sin(angle))
            for angle in (TURN * step / 36 for step in range(36))]


def comet(angle, near, far, thick, bend, round_end):
    """Blood between two distances from the center, as a shape. One of its ends is round."""
    def at(distance):
        side = bend * math.sin(math.pi * min(distance / 56, 1))
        return distance * math.cos(angle) - side * math.sin(angle), distance * math.sin(angle) + side * math.cos(angle)

    points = curve([at(near), at(near + (far - near) / 3), at(near + 2 * (far - near) / 3), at(far)], 4)
    last = len(points) - 1
    widths = [thick * (0.15 + 0.85 * (step / last) ** 1.4) if round_end == "far" else thick * (1 - 0.85 * (step / last) ** 0.8)
              for step in range(last + 1)]
    head = points[-1] if round_end == "far" else points[0]
    return ribbon(points, widths), ellipse(head[0], head[1], thick, thick, 14)


def burst(frame, x=64, y=64, size=1.0):
    """The strokes of one frame, 0 to 23, round a point."""
    dark, body, light, wet = [], [], [], []

    def add(shape, shift=0.9, inside=1.5):
        dark.append(grown(shape, 1.6))
        body.append(shape)
        light.append(grown([(px - shift, py - shift) for px, py in shape], -inside))

    if frame <= 8:
        part = frame / 7
        for each in SPIKES:
            here = min(max(part * 1.25 - each["late"], 0), 1)
            distance = each["long"] * 1.05 * (1 - here ** 1.8)
            if distance > 9 - 4 * part:
                turn = each["angle"] + 1.1 * (here ** 2)
                for shape in comet(turn, distance, distance + 4 + 12 * here, 1.4 + 0.45 * each["thick"], each["bend"], "near"):
                    add(shape, 0.6)
        middle = [0, 2.5, 5, 8, 11, 13.5, 15.5, 16.5, 11.5][frame]
        if middle:
            add(blob(0, 0, middle, frame * 1.9, 0.07 + 0.05 * (frame == 7)), 0.16 * middle, 0.22 * middle + 0.5)
            wet.append(ellipse(-middle * 0.35, -middle * 0.4, middle * 0.22, middle * 0.14, 10))
    elif frame <= 13:
        reach, middle = GROW[frame]
        for each in SPIKES:
            far = each["long"] * reach * (1 - 0.5 * each["late"])
            thick = each["thick"] * (1.45 - 0.6 * (frame - 9) / 4)
            path = comet(each["angle"], 0, far, thick, each["bend"], "near")[0]
            add(path, 0.8, 1.9)
            if frame >= 11:
                tip = comet(each["angle"], far - 3, far, 0.62 * each["thick"], each["bend"], "far")[1]
                add(tip, 0.5)
        add(blob(0, 0, middle, frame * 1.9, 0.16), 0.17 * middle, 0.24 * middle)
        wet.append(ellipse(-middle * 0.3, -middle * 0.35, middle * 0.28, middle * 0.16, 10))
    elif frame <= 16:
        part = (frame - 13) / 3
        for at, each in enumerate(SPIKES):
            far = each["long"] * (1.08 + 0.05 * part)
            near = far * (0.25 + 0.5 * part)
            for shape in comet(each["angle"], near, far, each["thick"] * (0.85 + 0.1 * part), each["bend"], "far"):
                add(shape, 0.7)
            if at % 2 == 0:
                spot = near * 0.55
                add(ellipse(spot * math.cos(each["angle"]), spot * math.sin(each["angle"]), 1.9 - part, 1.9 - part, 10), 0.4)
    elif frame <= 21:
        part = (frame - 16) / 5.5
        for each in SPIKES:
            here = min(max(part * 1.2 - each["late"], 0), 1)
            distance = each["long"] * 1.13 * (1 - here ** 2.1)
            if distance > 5:
                turn = each["angle"] - 0.9 * here ** 2
                for shape in comet(turn, distance, distance + 3 + 16 * here, each["thick"] * (0.95 - 0.4 * here), each["bend"], "near"):
                    add(shape, 0.7)
        middle = [0, 0, 3, 6, 9][frame - 17]
        if middle:
            add(blob(0, 0, middle, frame * 1.9, 0.1), 1.2)
            wet.append(ellipse(-middle * 0.3, -middle * 0.35, middle * 0.25, middle * 0.16, 8))
    elif frame == 22:
        add(blob(0, 0, 3.5, 3.0, 0.1), 0.8)
        for step in range(5):
            angle = TURN * step / 5 + 0.4
            add(ellipse(9 * math.cos(angle), 9 * math.sin(angle), 1.3, 1.3, 8), 0.3)
    else:
        return []

    def put(shapes):
        return [[(x + size * px, y + size * py) for px, py in shape] for shape in shapes]

    out = painted(OUTLINE, *put(dark)) + painted(BLOOD, *put(body)) + painted(BLOOD_LIGHT, *put(light))
    return out + (painted(BLOOD_WET, *put(wet)) if wet else [])


def grown(shape, by):
    """A shape with its edge moved out from its middle line, or in where `by` is below zero."""
    area = sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(shape, shape[1:] + shape[:1]))
    side = 1 if area > 0 else -1
    out = []
    for at, (x, y) in enumerate(shape):
        before, after = shape[at - 1], shape[(at + 1) % len(shape)]
        across, down = after[0] - before[0], after[1] - before[1]
        long = math.hypot(across, down) or 1.0
        out.append((x + side * down / long * by, y - side * across / long * by))
    return out


def macro():
    lines = ["; blood_burst: drawn by rpx", "new-sprite 128 128", "contour"]
    for frame in range(FRAMES):
        lines += (["new-empty-frame"] if frame else []) + ["frame-duration 50"] + burst(frame)
    return lines


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    written(sys.argv[1], macro())

# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the beam that takes blood from its target: blood_drain.py <out.macro>

The blood goes from the target at the right to the caster at the left. Each wave has a whole number of steps in the
24 frames, and thus the last frame leads into the first.
"""

import math
import random
import sys

from blood_burst import OUTLINE, blob, grown
from hemomancer_parts import BLOOD, BLOOD_DARK, BLOOD_LIGHT, BLOOD_WET
from macro_layers import curve, drop, ellipse, line, painted, ribbon, written

FRAMES = 24
TURN = 2 * math.pi
LEFT, RIGHT, ROW = 28, 216, 48


def threads():
    chance = random.Random(9)
    return [{"angle": TURN * at / 11 + chance.uniform(-0.2, 0.2), "long": chance.uniform(20, 32),
             "bend": chance.choice((-1, 1)) * chance.uniform(4, 9), "start": chance.random()} for at in range(11)]


THREADS = threads()


def swell(x, t):
    """Half the width of the stream. Three waves go to the left."""
    wave = math.sin(TURN * ((x - LEFT) / (RIGHT - LEFT) * 3 + t))
    return 5.2 + 4.2 * max(wave, 0) ** 2 + 0.5 * math.sin(TURN * (x / 23.5 + 2 * t))


def sway(x, t):
    part = (x - LEFT) / (RIGHT - LEFT)
    return ROW + 2.2 * math.sin(TURN * (2 * part + t)) * math.sin(math.pi * part)


def strand(t, start, near):
    """The parts of a strand round the stream that are in front of it, or behind it."""
    runs, run = [], []
    for x in range(LEFT + 8, RIGHT - 3, 2):
        angle = TURN * ((x - LEFT) / 47 + 2 * t + start)
        part = (x - LEFT) / (RIGHT - LEFT)
        reach = 15 * math.sin(math.pi * part) ** 0.35
        if (math.sin(angle) >= 0) == near:
            run.append((x, sway(x, t) + reach * math.cos(angle)))
        elif run:
            runs.append(run)
            run = []
    return [each for each in runs + [run] if len(each) > 2]


def target(t):
    """Threads of blood come out of the target and go into the stream."""
    dark, body, light, drops = [], [], [], []
    for each in THREADS:
        pulse = 1 + 0.14 * math.sin(TURN * (t + each["start"]))
        far, across, down = each["long"] * pulse, math.cos(each["angle"]), math.sin(each["angle"])
        points = curve([(RIGHT + far * across, ROW + far * down),
                        (RIGHT + 0.55 * far * across - each["bend"] * down, ROW + 0.55 * far * down + each["bend"] * across),
                        (RIGHT, ROW)], 6)
        dark.append(ribbon(points, (2.0, 5.5)))
        body.append(ribbon(points, (0.7, 4.2)))
        light.append(ribbon([(x - 0.5, y - 0.8) for x, y in points[3:]], (0.3, 1.8)))
        # a drop goes along the thread to the stream
        at = (2 * t + each["start"]) % 1.0
        x, y = points[min(int(at * len(points)), len(points) - 1)]
        drops.append(ellipse(x, y, 1.2 + 1.8 * at, 1.2 + 1.8 * at, 10))
    out = painted(OUTLINE, *dark, *[grown(each, 1.4) for each in drops]) + painted(BLOOD, *body)
    out += painted(BLOOD_LIGHT, *light, *drops)
    heart = blob(RIGHT, ROW, 11 + 1.2 * math.sin(TURN * 2 * t), TURN * t, 0.1)
    out += painted(OUTLINE, grown(heart, 1.5)) + painted(BLOOD, heart) + painted(BLOOD_DARK, blob(RIGHT + 1, ROW, 6.5, TURN * t, 0.14))
    return out + painted("140104", blob(RIGHT + 1.5, ROW, 3.6, TURN * t + 1, 0.14))


def caster(t):
    """The ball of blood at the hand. It is larger where a wave of the stream comes in."""
    size = 11.5 + 2.2 * max(math.sin(TURN * t + 0.6), 0)
    ball = blob(LEFT, ROW, size, TURN * t, 0.05)
    out = painted(OUTLINE, grown(ball, 1.6)) + painted(BLOOD, ball)
    out += painted(BLOOD_LIGHT, ellipse(LEFT - 1.6, ROW - 1.8, size * 0.74, size * 0.7, 24))
    for start in (0, 0.5):
        whirl = [(LEFT + size * 0.72 * (1 - step / 13) * math.cos(TURN * (t + start + step / 15)),
                  ROW + size * 0.66 * (1 - step / 13) * math.sin(TURN * (t + start + step / 15))) for step in range(12)]
        out += painted(BLOOD, ribbon(whirl, (1.6, 0.4)))
    out += painted(BLOOD_WET, ellipse(LEFT - 4, ROW - 5, 2.6, 1.7, 12))
    for at in range(4):
        angle, far = TURN * (at / 4 + t / 2 + (at % 2) * 0.06), size + 6 + 1.5 * math.sin(TURN * (2 * t + at / 4))
        out += painted(BLOOD_LIGHT, ellipse(LEFT + far * math.cos(angle), ROW + far * math.sin(angle), 1.5, 1.5, 8))
    return out


def beam(t):
    out = []
    for start in (0.0, 0.5):
        for run in strand(t, start, False):
            out += painted(OUTLINE, ribbon(run, (2.2, 2.2))) + painted(BLOOD_DARK, ribbon(run, (1.2, 1.2)))
    xs = list(range(LEFT, RIGHT + 1, 3))
    middle = [(x, sway(x, t)) for x in xs]
    wide = [swell(x, t) for x in xs]
    out += painted(OUTLINE, ribbon(middle, [each + 1.7 for each in wide])) + painted(BLOOD, ribbon(middle, wide))
    out += painted(BLOOD_DARK, ribbon([(x, y + 0.55 * half) for (x, y), half in zip(middle, wide)], [0.34 * each for each in wide]))
    out += painted(BLOOD_LIGHT, ribbon([(x, y - 0.22 * half) for (x, y), half in zip(middle, wide)], [0.42 * each for each in wide]))
    # light on the top of each wave
    run = []
    for (x, y), half in list(zip(middle, wide)) + [((0, 0), 0)]:
        if half > 7.4:
            run.append((x, y - 0.5 * half))
        elif run:
            out += painted(BLOOD_WET, ribbon(run, [0.9] * len(run)) if len(run) > 1 else run)
            run = []
    for start in (0.0, 0.5):
        for run in strand(t, start, True):
            out += painted(OUTLINE, ribbon(run, (2.6, 2.6))) + painted(BLOOD, ribbon(run, (1.6, 1.6)))
            out += painted(BLOOD_LIGHT, line([(x, y - 0.6) for x, y in run]))
    # drops fall from the stream and go to the left with it
    for place, start, size in ((70, 0.1, 1.5), (118, 0.55, 2.0), (160, 0.3, 1.4), (188, 0.8, 1.7)):
        part = (t + start) % 1.0
        if part < 0.8:
            x = place - 16 * part
            out += painted(BLOOD_LIGHT, drop(x, ROW + 11 + 40 * part * part, size * min(1, 4 * (0.85 - part))))
    return out + target(t) + caster(t)


def macro():
    lines = ["; blood_drain: drawn by rpx", "new-sprite 256 96", "contour"]
    for frame in range(FRAMES):
        lines += (["new-empty-frame"] if frame else []) + ["frame-duration 50"] + beam(frame / FRAMES)
    return lines


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    written(sys.argv[1], macro())

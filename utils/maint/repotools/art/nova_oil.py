# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""What the nova of oil leaves: a coat of oil on the ground, and the fire that goes through it.

The ball of oil breaks, and its drops fall on the ground round it. The coat shines for a moment. Then a spark lights its middle,
a ball of fire goes up, and the flames run out through the coat until no oil is there.
"""

import math
import random

from macro_layers import ellipse, painted, ribbon

FLAME = ("8a1c08", "e8500e", "ffa81e", "fff0a0")
SHEEN = ("5a2f8f", "c2417c", "d99a3a", "3f9a6a", "2a6fa0")
# the frames in which the drops leave the ball, the coat is whole, the spark falls, and the last flame goes out
LEAVES, WHOLE, SPARK, GONE = 11, 27, 32, 60
WIDE, HIGH, LOW = 100.0, 27.0, 64.0


def soft(at):
    at = min(1.0, max(0.0, at))
    return at * at * (3 - 2 * at)


def blots():
    """The places of the drops on the ground, as (across, down, size, the frame in which each one lands)."""
    chance, out = random.Random(3), []
    for number in range(30):
        far, angle = math.sqrt((number + 0.5) / 30), number * 2.4
        out.append((WIDE * far * math.cos(angle), HIGH * far * math.sin(angle), chance.uniform(9, 17) * (1.15 - 0.35 * far), LEAVES + 4 + 9 * far + chance.uniform(0, 2)))
    return out


BLOTS = blots()


def burnt(across, down, frame):
    """The part of the fire at a place: below 0 it is not there yet, and above 1 it is out."""
    far = math.hypot(across / WIDE, down / HIGH)
    start = SPARK + 2 + 9 * far
    return (frame - start) / (GONE - 4 - start + 3 * math.sin(across))


def coat(middle, frame):
    """The coat on the ground with its sheen. It goes away from the places where the fire is at its end."""
    y0 = middle + LOW
    dark, edge, sheen, shine = [], [], [], []
    for number, (across, down, size, lands) in enumerate(BLOTS):
        grow = soft((frame - lands) / 5) * (1 - soft((burnt(across, down, frame) - 0.45) / 0.5))
        if grow < 0.05:
            continue
        wide = size * grow * 1.55
        x, y = middle + across, y0 + down
        edge.append(ellipse(x, y + 1, wide + 1.6, wide * 0.36 + 1.4, 20))
        dark.append(ellipse(x, y, wide, wide * 0.36, 20))
        if number % 2 == 0 and burnt(across, down, frame) < 0:
            shine.append(ribbon([(x - wide * 0.6, y - wide * 0.10), (x - wide * 0.2, y - wide * 0.22), (x + wide * 0.25, y - wide * 0.22)], (0.3, 1.0, 0.3)))
    out = painted("3a3550", *edge) + painted("0b0a10", *dark) if dark else []
    # the sheen comes when the drops are down
    if WHOLE - 5 < frame < SPARK + 8:
        for number, color in enumerate(SHEEN):
            path, half = [], []
            for step in range(21):
                a = step * math.pi / 10
                far = 0.30 + 0.095 * number + 0.07 * math.sin(3 * a + 0.35 * frame)
                across, down = WIDE * far * math.cos(a), HIGH * far * math.sin(a)
                path.append((middle + across, y0 + down))
                there = soft((frame - WHOLE + 5) / 6) if burnt(across, down, frame) < 0 else 0.0
                half.append(0.1 + 1.25 * there * max(0.0, math.sin(1.5 * a + 0.22 * frame + number * 0.3)) ** 2)
            sheen.append((color, ribbon(path, half)))
        out += sum((painted(color, shape) for color, shape in sheen), [])
    return out + (painted("d8d2ea", *shine) if shine else [])


def rain(middle, frame, size):
    """The drops on their way from the ball to the ground."""
    dark, light = [], []
    for number, (across, down, blot, lands) in enumerate(BLOTS):
        at = (frame - LEAVES - 2) / (lands - LEAVES - 2)
        if not 0 < at < 1:
            continue
        angle = math.atan2(-0.9, across / 50)
        from_x, from_y = 0.95 * size * math.cos(angle), 0.85 * size * math.sin(angle)
        x = middle + from_x + (across - from_x) * at
        y = middle + from_y + (LOW + down - from_y) * at * at - 14 * math.sin(math.pi * at)
        grain = 2.0 + blot * 0.11
        long = grain * (1.2 + 1.6 * at)
        dark.append([(x, y - long), (x + 0.8 * grain, y), (x + 0.7 * grain, y + 0.7 * grain), (x, y + grain), (x - 0.7 * grain, y + 0.7 * grain), (x - 0.8 * grain, y)])
        light.append([(x - 0.35 * grain, y - 0.2 * grain), (x - 0.1 * grain, y - 0.5 * grain), (x - 0.1 * grain, y + 0.2 * grain)])
    return painted("2c2838", *dark) + painted("c9c2e0", *light) if dark else []


def flames(middle, frame, front):
    """The flames on the coat, behind the ball of fire or before it. Each flame has four colors, and it beats."""
    chance, places = random.Random(8), []
    for number in range(54):
        far, angle = math.sqrt((number + 0.5) / 54), number * 2.4 + 1
        places.append((WIDE * 1.06 * far * math.cos(angle), HIGH * 1.06 * far * math.sin(angle), chance.uniform(0.7, 1.25), chance.uniform(0, 6.3)))
    tones = {color: [] for color in FLAME}
    for across, down, tall, start in sorted(places, key=lambda each: each[1]):
        if (down > 0) != front:
            continue
        part = burnt(across, down, frame)
        if not 0 < part < 1:
            continue
        beat = 0.78 + 0.22 * math.sin(1.9 * frame + start)
        high = 38 * tall * beat * soft(part / 0.16) * (1 - soft((part - 0.45) / 0.55)) + 2
        wide, x, y = 6.5 * tall * min(1.0, high / 14), middle + across, middle + LOW + down
        sway = 3.2 * math.sin(1.1 * frame + start)
        for color, size in zip(FLAME, (1.0, 0.76, 0.50, 0.25)):
            w, h = wide * size, high * size
            tones[color].append([(x - w, y - 0.16 * h), (x - 0.75 * w + 0.2 * sway, y - 0.5 * h), (x + sway * size, y - h), (x + 0.6 * w + 0.25 * sway, y - 0.55 * h), (x + w, y - 0.16 * h), (x + 0.5 * w, y + 0.10 * wide), (x - 0.5 * w, y + 0.10 * wide)])
    return sum((painted(color, *shapes) for color, shapes in tones.items() if shapes), [])


def spark(middle, frame):
    """The spark that falls into the middle of the coat."""
    at = (frame - SPARK + 4) / 5
    if not 0 <= at <= 1:
        return []
    x, y = middle + 16 * (1 - at), middle + LOW - 74 * (1 - at * at)
    size = 2.6 + 9 * soft((at - 0.75) / 0.25)
    rays = [[(x + 0.8 * math.cos(a + 1.2), y + 0.8 * math.sin(a + 1.2)), (x + size * math.cos(a), y + size * math.sin(a)), (x + 0.8 * math.cos(a - 1.2), y + 0.8 * math.sin(a - 1.2))] for a in (step * math.pi / 2 + 0.5 * frame for step in range(4))]
    trail = ribbon([(x + 3 + 2.5 * step, y - 4.5 * step) for step in range(4)], (1.0, 0.8, 0.5, 0.2))
    return painted("ffa81e", trail, *rays) + painted("fff0a0", ellipse(x, y, 1.4, 1.4, 8))


def smoke(middle, frame):
    """Dark smoke over the last flames."""
    out = []
    for number in range(14):
        start = SPARK + 12 + 1.1 * number
        at = (frame - start) / 15
        if not 0 < at < 1:
            continue
        across = 78 * math.sin(number * 2.4)
        out.append(ellipse(middle + across + 5 * math.sin(3 * at + number), middle + LOW - 18 - 62 * at, (4 + 8 * at) * (1 - soft((at - 0.6) / 0.4)) + 0.3, (3.2 + 6.5 * at) * (1 - soft((at - 0.6) / 0.4)) + 0.3, 14))
    return painted("2a2630", *out) if out else []

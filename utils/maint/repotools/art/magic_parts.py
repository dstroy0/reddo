# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The parts that the effects of magic share: the layers of a frame, smooth numbers, rings on the ground, sparks, puffs and stones."""

import math
import random

from macro_layers import ellipse, painted, ribbon

SIDE, GROUND, MIDDLE = 240, 196, 120
EDGE = "0c0b10"


def smooth(at):
    at = min(1.0, max(0.0, at))
    return at * at * (3 - 2 * at)


def part(t, start, end):
    """How far `t` is from `start` to `end`, from 0 to 1."""
    return min(1.0, max(0.0, (t - start) / (end - start)))


def sprung(at):
    """A way from 0 to 1 that goes past its end a little, and comes back."""
    return 0.0 if at <= 0 else 1.0 if at >= 1 else 1 - math.exp(-6 * at) * math.cos(9 * at)


def layer(name, lines, opacity=255, adds=False, outline=None):
    """A layer of a frame. It is there with no lines too, and thus the order of the layers is always the same."""
    if not lines:
        return ["layer " + name]
    out = ["layer " + name, "tool-opacity %d" % max(1, min(255, int(opacity))), "ink-alpha-compositing"] + lines + ["tool-opacity 255", "ink-simple"]
    if outline:
        out.append("outline " + outline)
    return out + ["layer-blend-mode addition"] if adds else out


def drawn(*pairs):
    """Pairs of a color and its shapes, from the lowest to the highest."""
    return sum((painted(color, *shapes) for color, shapes in pairs if shapes), [])


def put(shape, x, y, size=1.0, turn=0.0, tall=1.0):
    """A shape round (0, 0), at a place with a size and a turn."""
    return [(x + size * (a * math.cos(turn) - b * tall * math.sin(turn)), y + size * (a * math.sin(turn) + b * tall * math.cos(turn))) for a, b in shape]


def ring(x, y, wide, high, half, start=0.0, end=2 * math.pi, steps=44):
    """A ring, or the part of it from one angle to another."""
    path = [(x + wide * math.cos(start + (end - start) * step / steps), y + high * math.sin(start + (end - start) * step / steps)) for step in range(steps + 1)]
    return ribbon(path, [half] * len(path))


def spark(x, y, size):
    """A light with four points."""
    return [(x - size, y), (x - 0.25 * size, y - 0.25 * size), (x, y - 1.5 * size), (x + 0.25 * size, y - 0.25 * size), (x + size, y), (x + 0.25 * size, y + 0.25 * size), (x, y + 1.5 * size), (x - 0.25 * size, y + 0.25 * size)]


def stone(seed, count=9, rough=0.22):
    """The outline of a stone with a radius of about 1."""
    chance = random.Random(seed)
    return [(math.cos(a) * far, math.sin(a) * far) for a, far in ((2 * math.pi * step / count, 1 + chance.uniform(-rough, rough)) for step in range(count))]


def puffs(places, tones, lift=0.28):
    """Round clouds. Each place is x, y and a size. Each tone is smaller than the last, and higher to the left."""
    out = []
    for number, tone in enumerate(tones):
        less = 1 - 0.27 * number
        shapes = [ellipse(x - lift * number * size * 0.5, y - lift * number * size, max(0.6, size * less), max(0.6, size * less * 0.94), 16) for x, y, size in places if size > 0.5]
        out += painted(tone, *shapes) if shapes else []
    return out


def thrown(chance, t, start, count, speed=(60, 150), fall=260.0, wide=1.1, x=MIDDLE, y=GROUND):
    """Things that go up from a place and fall again: the place, the age and the number of each that is in the air."""
    out = []
    for number in range(count):
        quick, angle = chance.uniform(*speed), -math.pi / 2 + chance.uniform(-wide, wide)
        age = t - start
        if age <= 0:
            continue
        px, py = x + quick * math.cos(angle) * age, y + quick * math.sin(angle) * age + 0.5 * fall * age * age
        if py < y + 6:
            out.append((px, py, age, number))
    return out

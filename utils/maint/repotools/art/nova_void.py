# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""What comes before the burst of the nova of the void.

A black hole opens and pulls all that is round it to itself. Light and dust go round it in a flat disc, and they go faster as they come
near. Rings of space close on it. Then it has all, and it falls into one point.
"""

import math
import random

from macro_layers import ellipse, painted, ribbon

# the frames of the pull, and the part of them at which the hole begins to fall into itself
PULL, FALLS = 20, 0.74
# the disc leans to us, and it leans a little to one side
FLAT, TURN, WIDE = 0.34, -0.30, 23.0


def smooth(at):
    at = min(1.0, max(0.0, at))
    return at * at * (3 - 2 * at)


def hole(t):
    """The radius of the hole: it opens fast, and it grows as it takes more. At the end it falls into a point."""
    return WIDE * (0.62 * smooth(t / 0.22) + 0.38 * smooth(t / FALLS)) * (1 - smooth((t - FALLS) / (0.96 - FALLS)) ** 1.5)


def on_disc(middle, far, angle):
    """A place of the disc in the picture."""
    x, y = far * math.cos(angle), far * FLAT * math.sin(angle)
    return middle + x * math.cos(TURN) - y * math.sin(TURN), middle + x * math.sin(TURN) + y * math.cos(TURN)


def near_side(angle):
    return math.sin(angle) > 0


def streams(middle, t, near, colors):
    """The dust and the light that fall in. Each goes on a spiral, and the near half of its way is before the hole."""
    chance, shapes = random.Random(31), {color: [] for color in colors}
    size = hole(t)
    for number in range(120):
        start, long, first = chance.uniform(-0.16, 0.66), chance.uniform(0.30, 0.46), chance.uniform(64, 116)
        turn, half, color = chance.uniform(0, 2 * math.pi), chance.uniform(0.7, 1.9), colors[number % len(colors)]
        # all that is still out falls in with the hole
        part = (t - start) / (long if t < FALLS else long * (1 - 0.35 * smooth((t - FALLS) / 0.15)))
        if not 0.0 < part < 1.12:
            continue
        way = []
        for step in range(9):
            at = part - (0.05 + 0.15 * part) * step / 8
            if at <= 0 or at >= 1:
                continue
            # a thing that falls is slow far away and fast near the hole
            far = first * (1 - at * at) ** 0.72 + 0.9 * size * at
            if far < 1.02 * size + 1:
                continue
            angle = turn + 2.1 * math.log(first / max(far, 3.0)) + 0.8 * at
            way.append((on_disc(middle, far, angle), angle, half * (1 - step / 8) * (0.55 + 0.6 * at) + 0.25))
        if len(way) > 2 and near_side(way[0][1]) == near:
            shapes[color].append(ribbon([place for place, _, _ in way], [wide for _, _, wide in way]))
    return sum((painted(color, *each) for color, each in shapes.items() if each), [])


def disc(middle, t, near, dark, middle_tone, light, white):
    """The bright disc round the hole. Its bands have gaps, and they go round faster near the hole."""
    size, out = hole(t), []
    if size < 4:
        return out
    for far, half, color, quick, gaps in ((2.55, 0.16, dark, 3.0, 3), (2.15, 0.20, middle_tone, 4.0, 4), (1.75, 0.17, light, 5.4, 3), (1.45, 0.10, white, 7.0, 2)):
        for number in range(gaps):
            first = 2 * math.pi * number / gaps + quick * t * 2.2
            piece = []
            for step in range(25):
                angle = first + 2 * math.pi / gaps * 0.80 * step / 24
                if near_side(angle) == near:
                    piece.append((on_disc(middle, far * size, angle), max(0.3, half * size * math.sin(math.pi * (step + 0.6) / 25.2) ** 0.6 * 0.7)))
                    continue
                if len(piece) > 2:
                    out += painted(color, ribbon([place for place, _ in piece], [wide for _, wide in piece]))
                piece = []
            if len(piece) > 2:
                out += painted(color, ribbon([place for place, _ in piece], [wide for _, wide in piece]))
    return out


def bent_light(middle, t, middle_tone, light, white):
    """The hole bends the light of the far side of the disc over its top, and a thin ring of light is round its edge."""
    size, out = hole(t), []
    if size < 3:
        return out
    for far, half, color in ((1.34, 0.15, middle_tone), (1.24, 0.09, light)):
        arch = [math.radians(168 + 204 * step / 20) + TURN for step in range(21)]
        out += painted(color, ribbon([(middle + far * size * math.cos(a), middle + far * size * math.sin(a)) for a in arch], [max(0.3, half * size * math.sin(math.pi * (step + 0.4) / 20.8)) for step in range(21)]))
    edge = ellipse(middle, middle, 1.05 * size, 1.05 * size, 40)
    return out + painted(white, ribbon(edge + edge[:1], [0.9] * 41))


def closing(middle, t):
    """The rings of space that the hole pulls in, each as its points and its half width."""
    out = []
    for number in range(6):
        part = (t - 0.04 - 0.125 * number) / 0.34
        if 0 < part < 1:
            far = 112 * (1 - part ** 1.9) + 1.3 * hole(t) * part
            ring = [(middle + far * math.cos(a) * (1 + 0.02 * math.sin(3 * a + number)), middle + 0.90 * far * math.sin(a)) for a in (step * math.pi / 30 for step in range(60))]
            out.append(ribbon(ring + ring[:1], [0.5 + 1.3 * part] * 61))
    return out


def point(middle, t, light, white):
    """All of it in one point, with a thin line of light. It waits a moment before it bursts."""
    part = smooth((t - 0.84) / 0.12)
    if part <= 0.02:
        return []
    far = 62 * part * (1 - 0.72 * smooth((t - 0.955) / 0.045))
    lines = [[on_line(middle, -far), on_line(middle, 0, 1.5), on_line(middle, far), on_line(middle, 0, -1.5)]]
    return painted(light, *lines, ellipse(middle, middle, 5.0 * part, 5.0 * part, 14)) + painted(white, ellipse(middle, middle, 3.0 * part, 3.0 * part, 12))


def on_line(middle, along, aside=0.0):
    return middle + along * math.cos(TURN) - aside * math.sin(TURN), middle + along * math.sin(TURN) + aside * math.cos(TURN)


def pulled(middle, frame, theme, layer):
    """The layers of a frame of the pull. After the pull they are all empty."""
    t, on = frame / (PULL - 1), frame < PULL
    dark, tone, light, white = (theme[name] for name in ("dark", "middle", "light", "white"))
    size = hole(t) if on else 0.0
    glow = painted(tone, *[ellipse(middle, middle, size * far, size * far * 0.94, 36) for far in (2.9, 2.2, 1.6)]) if size > 2 else []
    out = layer("pull: glow", glow, 34, True)
    out += layer("pull: rings", painted(tone, *closing(middle, t)) if on and closing(middle, t) else [], 130)
    out += layer("pull: far streams", streams(middle, t, False, (tone, light, dark, white)) if on else [], 215)
    out += layer("pull: far disc", disc(middle, t, False, dark, tone, light, white) if on else [], 225)
    out += layer("pull: bent light", bent_light(middle, t, tone, light, white) if on else [], 245)
    out += layer("pull: hole", painted("020106", ellipse(middle, middle, size, size, 40)) if size > 1.5 else [])
    out += layer("pull: near disc", disc(middle, t, True, dark, tone, light, white) if on else [], 245)
    out += layer("pull: near streams", streams(middle, t, True, (light, white, tone, light)) if on else [], 245)
    return out + layer("pull: point", point(middle, t, light, white) if on else [])

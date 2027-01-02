# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Layers of a macro of rpx, and the shapes that a new layer has.

A layer is a list of lines. A shape is a list of (x, y) points for the contour tool, which fills it.
"""

import math


def with_color(lines, now):
    """The lines, with the color `now` first where a stroke comes before a color. Then the color after them."""
    kinds = [each.split()[0] for each in lines if each]
    first = next((kind for kind in kinds if kind in ("use-tool", "foreground-color")), None)
    if first == "use-tool" and now:
        lines = ["foreground-color " + now] + lines
    colors_there = [each.split()[1] for each in lines if each.startswith("foreground-color ")]
    return lines, colors_there[-1] if colors_there else now


def layers_of(path):
    """The layers of a macro with one frame, as (name, lines) in their order. Two layers can have one name."""
    return frames_of(path)[0]


def frames_of(path):
    """The frames of a macro, each with its layers as (name, lines). A name in quotes loses them."""
    frames = [[("", [])]]
    with open(path, encoding="utf-8") as macro:
        for each in macro.read().splitlines():
            words = each.split(" ", 1)
            if words[0] == "new-empty-frame":
                frames.append([("", [])])
            elif words[0] in ("new-layer", "select-layer"):
                frames[-1].append((words[1].strip('"'), []))
            else:
                frames[-1][-1][1].append(each)
    now, out = None, []
    for frame in frames:
        out.append([])
        for name, lines in frame:
            lines, now = with_color(lines, now)
            out[-1].append((name, lines))
    return out


def recolored(lines, colors, dropped=()):
    """The lines with each color changed by the table. A color outside the table is an error.

    The strokes of a color in `dropped` go away.
    """
    out = []
    keep = True
    for line in lines:
        words = line.split()
        if words and words[0] in ("foreground-color", "outline"):
            if words[1] in dropped:
                keep = False
                continue
            if words[1] not in colors:
                raise ValueError("no new color for " + words[1])
            keep = True
            out.append(words[0] + " " + colors[words[1]])
        elif words and words[0] == "use-tool":
            if keep:
                out.append(line)
        elif line:
            out.append(line)
    return out


def moved(lines, move):
    """The lines with each point (x, y) at move(x, y)."""
    out = []
    for each in lines:
        words = each.split()
        if words[0] == "use-tool":
            numbers = [int(word) for word in words[1:]]
            out += stroke([move(x, y) for x, y in zip(numbers[::2], numbers[1::2])])
        else:
            out.append(each)
    return out


def half_turned(middle, wide, deep, turn=math.pi / 4, way=-1):
    """The move of a part from the front to a view that is `turn` round from it. `way` is the side to which it then looks.

    `wide` is half its width and `deep` half its depth. The line down its middle goes to that side. The near half of it
    gets wider, as it shows a part of the side too, and the far half gets narrow.
    """
    off, edge = deep * math.sin(turn), math.hypot(wide * math.cos(turn), deep * math.sin(turn))

    def move(x, y):
        part = (x - middle) * way / wide
        return middle + way * (off + part * (edge - off if part > 0 else edge + off)), y

    return move


def shift(across, down):
    return lambda x, y: (x + across, y + down)


def named(lines, name):
    """The lines of one layer, with another name for it."""
    return ["new-layer " + name] + lines[1:]


def color(value):
    return ["foreground-color " + value]


def stroke(points):
    return ["use-tool " + " ".join("%d %d" % (math.floor(x + 0.5), math.floor(y + 0.5)) for x, y in points)]


def painted(value, *shapes):
    """One color and the shapes that it fills."""
    out = color(value)
    for shape in shapes:
        out += stroke(shape)
    return out


def line(points):
    """A thin line. It goes back over its own points, and thus the contour has no inside."""
    return list(points) + list(points)[-2:0:-1]


def ellipse(x, y, wide, high, steps=28, turn=0.0):
    out = []
    for step in range(steps):
        angle = 2 * math.pi * step / steps
        across, down = wide * math.cos(angle), high * math.sin(angle)
        out.append((x + across * math.cos(turn) - down * math.sin(turn),
                    y + across * math.sin(turn) + down * math.cos(turn)))
    return out


def mirrored(points, middle):
    return [(2 * middle - x, y) for x, y in points]


def both_sides(half, middle):
    """A closed shape from its right half. The half goes from the top to the bottom."""
    return list(half) + mirrored(half, middle)[::-1]


def curve(points, steps=8):
    """A smooth line through the points, by Catmull and Rom."""
    ends = [points[0]] + list(points) + [points[-1]]
    out = []
    for at in range(1, len(ends) - 2):
        before, start, stop, after = ends[at - 1], ends[at], ends[at + 1], ends[at + 2]
        for step in range(steps):
            t = step / steps
            out.append(tuple(
                0.5 * (2 * start[k] + (stop[k] - before[k]) * t
                       + (2 * before[k] - 5 * start[k] + 4 * stop[k] - after[k]) * t * t
                       + (3 * start[k] - before[k] - 3 * stop[k] + after[k]) * t ** 3)
                for k in (0, 1)))
    out.append(points[-1])
    return out


def ribbon(points, widths):
    """A shape along a line, with half the width at each point. `widths` has the first and the last."""
    left, right = [], []
    last = len(points) - 1
    for at, (x, y) in enumerate(points):
        back, ahead = points[max(at - 1, 0)], points[min(at + 1, last)]
        across, down = ahead[0] - back[0], ahead[1] - back[1]
        length = math.hypot(across, down) or 1.0
        half = widths[at] if len(widths) > 2 else widths[0] + (widths[1] - widths[0]) * at / max(last, 1)
        left.append((x - down / length * half, y + across / length * half))
        right.append((x + down / length * half, y - across / length * half))
    return left + right[::-1]


def drop(x, y, size):
    """A drop that falls, with its point at the top."""
    return [(x, y - 2.2 * size), (x + 0.6 * size, y - 0.8 * size), (x + size, y + 0.2 * size),
            (x + 0.6 * size, y + size), (x - 0.6 * size, y + size), (x - size, y + 0.2 * size),
            (x - 0.6 * size, y - 0.8 * size)]


def layer(name, lines, outline=None):
    out = ["new-layer " + name] + lines
    return out + ["outline " + outline] if outline else out


def shaded(base, lines):
    """A base, and lines that paint only where the base is."""
    return base + ["ink-lock-alpha"] + lines + ["ink-simple"]


def written(path, lines):
    with open(path, "w", encoding="utf-8", newline="\n") as macro:
        macro.write("\n".join(lines) + "\n")

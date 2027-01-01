# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""A stick figure with joints and a face, who shows what a state of magic does.

The places of the body are in its own units. The ground is at 0, the hips are at 54, and the shoulders are at 98.
Left is the left of the picture. An arm is as long as the trunk. The elbow of an arm that hangs is at the middle of the trunk, and the hand is at the hips.
"""

import math

from macro_layers import ellipse, painted, ribbon, shaded
from magic_parts import layer

HIPS, SHOULDERS, HEAD = 54, 98, 120
UPPER, FORE, LEG = 23.0, 21.0, 25.7
INK = "eef0f6"


def mixed(one, two, share):
    """A color between two others."""
    return "".join("%02x" % round(int(one[k:k + 2], 16) * (1 - share) + int(two[k:k + 2], 16) * share) for k in (0, 2, 4))


def body_color(strength, *pairs):
    """The layer "body color": pairs of a color and its shapes. A game puts it on its own person, and only where that person is.

    The colors are those of the stick figure. The layer has them deeper, and thus INK below it comes to them at this strength.
    """
    if strength < 0.01 or not pairs:
        return layer("body color", [])
    out = []
    for tone, *shapes in pairs:
        deep = [(int(tone[k:k + 2], 16) - (1 - strength) * int(INK[k:k + 2], 16)) / strength for k in (0, 2, 4)]
        out += painted("".join("%02x" % min(255, max(0, round(each))) for each in deep), *shapes)
    return layer("body color", out) + ["cel-opacity %d" % round(255 * strength)]


def bent(start, end, long, toward):
    """The joint between two bones of one length, on the side of `toward`, and the end that the bones can get to."""
    across, up = end[0] - start[0], end[1] - start[1]
    far = math.hypot(across, up) or 0.01
    if far > 1.99 * long:
        across, up = across * 1.99 * long / far, up * 1.99 * long / far
        end, far = (start[0] + across, start[1] + up), 1.99 * long
    out = math.sqrt(long * long - far * far / 4) / far
    sign = 1 if -up * toward[0] + across * toward[1] > 0 else -1
    return (start[0] + across / 2 - sign * up * out, start[1] + up / 2 + sign * across * out), end


def box(x, y, wide, high):
    """A block of whole pixels."""
    return [(x, y), (x + wide - 1, y), (x + wide - 1, y + high - 1), (x, y + high - 1)]


class Avatar:
    """A stick figure in a pose.

    `arms` has the angles of the upper arm and the forearm of each arm, in degrees. 0 is down, 90 is out from the body, and 180 is up.
    An angle below 0 goes across the body. For a person who runs, 90 is to the right for the two arms.

    `feet` are places on the ground. `sink` is how much lower the hips are. `bow` is how far the face looks down.
    `look` is how far it looks to the right. `wild` is hair that stands up.
    """

    def __init__(self, x, y, size=0.86, arms=((26, 14), (26, 14)), feet=((-9, 3), (9, 3)), lean=0.0, sink=0.0, head=(0, 0), tilt=0.0, bow=0.0, look=0.0,
                 shrug=0.0, knees="out", eyes="open", mouth="flat", sits=False, wild=False, thick=1.7):
        self.x, self.y, self.size, self.lean, self.thick = x, y, size, lean, thick
        self.bow, self.look, self.eyes, self.mouth, self.sits, self.wild = bow, look, eyes, mouth, sits, wild
        self.hips = (0.0, HIPS - sink)
        self.turn = 0.6 * lean + tilt
        self.middle = self.body(head[0], HEAD + head[1])
        runs = knees == "right"
        both, legs = [], []
        for number, side in enumerate((-1, 1)):
            path, out = [(0.0, SHOULDERS + shrug)], 1 if runs else side
            for angle, long in zip(arms[number], (UPPER, FORE)):
                angle = math.radians(angle)
                path.append((path[-1][0] + out * long * math.sin(angle), path[-1][1] - long * math.cos(angle)))
            both.append([self.body(*place) for place in path])
            if sits:
                legs.append((self.hips, (side * 25, 14), (-side * 7, 3)))
                continue
            knee, foot = bent(self.hips, feet[number], LEG, {"out": (side, 0.2), "in": (-side, 0.2), "right": (1, 0.3)}[knees])
            # from the front, most of the bend of a knee goes to the viewer, and the picture shows a part of it
            shown = {"out": 0.55, "in": 0.22, "right": 1.0}[knees]
            knee = tuple(shown * knee[k] + (1 - shown) * (self.hips[k] + foot[k]) / 2 for k in (0, 1))
            legs.append((self.hips, knee, foot))
        self.arms = [[self.screen(each) for each in arm] for arm in both]
        self.legs = [[self.screen(each) for each in leg] for leg in legs]

    def screen(self, place):
        return self.x + place[0] * self.size, self.y - place[1] * self.size

    def body(self, across, up):
        """A place on the body of a person who stands straight, moved by the pose. It is in units."""
        up -= HIPS
        return self.hips[0] + across * math.cos(self.lean) + up * math.sin(self.lean), self.hips[1] + up * math.cos(self.lean) - across * math.sin(self.lean)

    def at(self, across, up):
        """The same place in the picture."""
        return self.screen(self.body(across, up))

    def on_head(self, across, up):
        """A place in the picture, from the middle of the head."""
        cos, sin = math.cos(self.turn), math.sin(self.turn)
        return self.screen((self.middle[0] + across * cos + up * sin, self.middle[1] + up * cos - across * sin))

    def sticks(self, value, more, *paths):
        """Lines with round joints, in one color."""
        half = self.thick + more
        return painted(value, *[ribbon([one, two], (half, half)) for path in paths for one, two in zip(path, path[1:])], *[ellipse(*joint, half, half, 10) for path in paths for joint in path])

    def face(self, tone, dark):
        # a large figure has large pixels in its face
        grain = 2 if self.size >= 1.9 else 1

        def spot(across, up):
            px, py = self.on_head(across + 1.3 * self.look, up - 3.0 * self.bow)
            return round(px), round(py)

        def dots(left, top, wide, high):
            return box(px + (left - px) * grain, py + (top - py) * grain, wide * grain, high * grain)

        out = []
        for side in (-1, 1):
            px, py = spot(side * 4.1, 1.5)
            shapes = {
                "open": [dots(px - 1, py - 1, 2, 3)],
                "wide": [dots(px - 1, py - 2, 3, 5), dots(px - 2, py - 1, 5, 3)],
                "shut": [dots(px - 1, py + 1, 3, 1), dots(px - 2, py, 1, 1), dots(px + 2, py, 1, 1)],
                "pain": [dots(px - side * k, py + j, 1, 1) for k, j in ((-1, -2), (0, -1), (1, 0), (0, 1), (-1, 2))],
                "dizzy": [dots(px + k, py + j, 1, 1) for k, j in ((-1, -1), (1, -1), (0, 0), (-1, 1), (1, 1))],
                "sad": [dots(px - 1, py, 2, 2), dots(px - side, py - 3, 1, 1), dots(px, py - 2, 1, 1), dots(px + side, py - 2, 1, 1)],
                "angry": [dots(px - 1, py, 2, 2), dots(px - side, py - 1, 1, 1), dots(px, py - 2, 1, 1), dots(px + side, py - 2, 1, 1), dots(px + 2 * side, py - 3, 1, 1)],
                "none": [],
            }[self.eyes]
            out += painted(dark, *shapes) if shapes else []
            if self.eyes == "wide":
                out += painted(tone, dots(px + round(0.5 * self.look), py - 1, 1, 2))
        px, py = spot(0, -5.0)
        shapes = {
            "flat": [dots(px - 1, py, 3, 1)],
            "smile": [dots(px - 1, py + 1, 3, 1), dots(px - 2, py, 1, 1), dots(px + 2, py, 1, 1)],
            "frown": [dots(px - 1, py, 3, 1), dots(px - 2, py + 1, 1, 1), dots(px + 2, py + 1, 1, 1)],
            "open": [ellipse(px, py + 0.4, 2.0 * grain, 2.2 * grain, 12)],
            "grit": [dots(px - 3, py - 1, 7, 3)],
            "none": [],
        }[self.mouth]
        out += painted(dark, *shapes) if shapes else []
        return out + (painted(tone, *[dots(px + k, py, 1, 1) for k in (-2, 0, 2)]) if self.mouth == "grit" else [])

    def lines(self, tone=INK, marks=()):
        """The lines of the figure in one color. `marks` go on the figure alone."""
        dark = mixed(tone, "0c0b10", 0.85)
        trunk = [self.at(0, HIPS), self.arms[0][0], self.on_head(0, -9)]
        out = self.sticks(dark, 1.0, *self.legs, trunk) + self.sticks(tone, 0.0, *self.legs, trunk)
        if self.sits:
            out += self.sticks(dark, 1.0, self.legs[1][1:]) + self.sticks(tone, 0.0, self.legs[1])
        if self.wild:
            out += painted(tone, *[ribbon([self.on_head(8 * math.sin(a), 8 * math.cos(a)), self.on_head(20 * math.sin(a), 20 * math.cos(a))], (1.3, 0.5)) for a in (-1.0, -0.6, -0.2, 0.2, 0.6, 1.0)])
        round_head = 11.5 * self.size
        out += painted(dark, ellipse(*self.on_head(0, 0), round_head + 1, round_head + 1, 30)) + painted(tone, ellipse(*self.on_head(0, 0), round_head, round_head, 30)) + self.face(tone, dark)
        # a dark edge parts a forearm from what is behind it, and the shoulder has none
        for arm in self.arms:
            out += self.sticks(dark, 1.0, arm[1:]) + self.sticks(tone, 0.0, arm)
        return shaded(out, list(marks))

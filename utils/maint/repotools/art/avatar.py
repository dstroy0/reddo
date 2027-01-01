# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""A person with joints, a face and clothes, who shows what a state of magic does.

The places of the body are in its own units. The ground is at 0, the hips are at 54, and the shoulders are at 94.
Left is the left of the picture. A pose says where the hands and the feet are, and the elbows and the knees come from that.
"""

import math

from macro_layers import ellipse, painted, ribbon, shaded

HIPS, SHOULDERS, HEAD = 54, 94, 120
ARM, LEG = 22.0, 25.7
CLOTH = ("26365a", "3e5688", "6482b4")
SKIN = ("8c5440", "cc8862", "f0b892")
HAIR = ("241814", "4a2e24", "7c5038")
LEATHER = ("2c1e18", "5c3e2a", "8c6444")
TROUSERS = ("23232e", "3c3c4c", "5a5a6e")


def mixed(one, two, share):
    """A color between two others."""
    return "".join("%02x" % round(int(one[k:k + 2], 16) * (1 - share) + int(two[k:k + 2], 16) * share) for k in (0, 2, 4))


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
    """A person in a pose.

    `hands` are places on the body, and they go with it. `feet` are places on the ground. `sink` is how much lower the hips are.
    `bow` is how far the face looks down. `look` is how far it looks to the right.
    """

    def __init__(self, x, y, size=0.86, hands=((-22, 51), (22, 51)), feet=((-9, 3), (9, 3)), lean=0.0, sink=0.0, head=(0, 0), tilt=0.0, bow=0.0, look=0.0,
                 chest=1.0, shrug=0.0, knees="out", eyes="open", mouth="flat", sits=False, wild=False):
        self.x, self.y, self.size, self.lean, self.chest = x, y, size, lean, chest
        self.bow, self.look, self.eyes, self.mouth, self.sits, self.wild = bow, look, eyes, mouth, sits, wild
        self.side = knees == "right"
        self.hips = (0.0, HIPS - sink)
        self.turn = 0.6 * lean + tilt
        self.middle = self.body(head[0], HEAD + head[1])
        arms, legs = [], []
        for number, side in enumerate((-1, 1)):
            shoulder = self.body(side * (12 if self.side else 16.5) * chest, SHOULDERS + shrug)
            elbow, hand = bent(shoulder, self.body(*hands[number]), ARM, (-1.0, -0.6) if self.side else (0.3 * side, -1.0))
            arms.append((shoulder, elbow, hand))
            hip = (self.hips[0] + side * (3 if self.side else 6.5), self.hips[1])
            if sits:
                legs.append((hip, (side * 25, 8), (-side * 5, 4)))
                continue
            knee, foot = bent(hip, feet[number], LEG, {"out": (side, 0.2), "in": (-side, 0.2), "right": (1, 0.3)}[knees])
            # from the front, most of the bend of a knee goes to the viewer, and the picture shows a part of it
            shown = {"out": 0.55, "in": 0.22, "right": 1.0}[knees]
            knee = tuple(shown * knee[k] + (1 - shown) * (hip[k] + foot[k]) / 2 for k in (0, 1))
            legs.append((hip, knee, foot))
        self.arms = [[self.screen(each) for each in arm] for arm in arms]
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

    def limb(self, path, widths, tones):
        """An arm or a leg, with a dark edge that parts it from the body."""
        widths = [each * self.size for each in widths]
        out = []
        for tone, more, less, shift in ((mixed(tones[0], "000000", 0.5), 1.1, 1.0, 0.0), (tones[0], 0.0, 1.0, 0.0), (tones[1], -0.2, 0.8, 0.7)):
            line = [(px - shift, py - 0.4 * shift) for px, py in path]
            wide = [each * less + more for each in widths]
            out += painted(tone, ribbon(line, wide), *[ellipse(px, py, each, each, 12) for (px, py), each in zip(line, wide)])
        return out

    def leg(self, number, cloth, boots):
        hip, knee, foot = self.legs[number]
        side = 1 if self.side or number else -1
        half = ((knee[0] + foot[0]) / 2, (knee[1] + foot[1]) / 2)
        toe = (foot[0] + side * (3.2 if self.side else 1.6) * self.size, foot[1] + 0.6)
        out = self.limb([hip, knee, foot], [6.4, 5.0, 4.0], cloth) + self.limb([half, foot], [4.8, 4.2], boots)
        return out + painted(mixed(boots[0], "000000", 0.5), ellipse(*toe, 6.4, 3.7, 16)) + painted(boots[1], ellipse(toe[0], toe[1] - 0.4, 5.3, 2.7, 16))

    def arm(self, number, cloth, skin):
        shoulder, elbow, hand = self.arms[number]
        wrist = tuple(elbow[k] + 0.80 * (hand[k] - elbow[k]) for k in (0, 1))
        fist = 3.9 * self.size
        out = self.limb([wrist, hand], [2.6, 2.6], skin) + painted(mixed(skin[0], "000000", 0.5), ellipse(*hand, fist + 1.0, fist + 1.0, 14)) + painted(skin[1], ellipse(*hand, fist, fist, 14))
        out += painted(skin[2], ellipse(hand[0] - 0.8, hand[1] - 0.8, fist * 0.5, fist * 0.5, 9))
        return out + self.limb([shoulder, elbow, wrist], [5.2, 4.4, 3.9], cloth)

    def torso(self, cloth, leather, metal):
        half = [(5, 102), (13, 99.5), (17, 95), (15.5, 82), (12.5, 68), (12.5, 60), (15.5, 46)]
        wide = 0.72 if self.side else 1.0

        def shape(grow, shift=0.0):
            points = [(a * wide * (self.chest if b > 70 else 1) * (1 + grow), b + grow * 20 * (1 if b > 80 else -1)) for a, b in half]
            return [self.at(a - shift, b) for a, b in points] + [self.at(-a - shift, b) for a, b in reversed(points)]

        if self.sits:
            half = half[:-1] + [(14, 54)]
        out = painted(mixed(cloth[0], "000000", 0.5), shape(0.08)) + painted(cloth[0], shape(0.0)) + painted(cloth[1], shape(-0.10, 1.6))
        out += painted(cloth[2], ribbon([self.at(-12 * wide, 95), self.at(-12.5 * wide, 84), self.at(-10.5 * wide, 72)], [1.0, 1.4, 0.4]))
        # the front of the tunic, the belt and its buckle
        out += painted(cloth[0], ribbon([self.at(0, 90), self.at(0, 64)], [0.5, 0.5]))
        out += painted(leather[0], ribbon([self.at(-12.6 * wide, 62), self.at(12.6 * wide, 62)], [2.5, 2.5])) + painted(leather[1], ribbon([self.at(-12.0 * wide, 62.5), self.at(12.0 * wide, 62.5)], [1.4, 1.4]))
        buckle = self.at(0, 62)
        return out + painted(metal, box(round(buckle[0]) - 1, round(buckle[1]) - 1, 3, 3))

    def face(self, dark, white):
        def spot(across, up):
            px, py = self.on_head(across + 1.3 * self.look, up - 3.0 * self.bow)
            return round(px), round(py)

        out = []
        for side in (-1, 1):
            px, py = spot(side * 4.1, -0.5)
            if self.eyes == "open":
                out += painted(dark, box(px - 1, py - 1, 2, 3)) + painted(white, box(px - 1, py - 1, 1, 1))
            elif self.eyes == "wide":
                out += painted(white, box(px - 1, py - 2, 3, 4), box(px - 2, py - 1, 5, 2)) + painted(dark, box(px + round(0.5 * self.look), py - 1, 1, 2), box(px - 1, py - 4, 3, 1))
            elif self.eyes == "shut":
                out += painted(dark, box(px - 1, py + 1, 3, 1), box(px - 2, py, 1, 1), box(px + 2, py, 1, 1))
            elif self.eyes == "pain":
                out += painted(dark, *[box(px - side * k, py + j, 1, 1) for k, j in ((-1, -2), (0, -1), (1, 0), (0, 1), (-1, 2))])
            elif self.eyes == "dizzy":
                out += painted(dark, *[box(px + k, py + j, 1, 1) for k, j in ((-1, -1), (1, -1), (0, 0), (-1, 1), (1, 1))])
            elif self.eyes == "sad":
                out += painted(dark, box(px - 1, py, 2, 2), box(px - side, py - 3, 1, 1), box(px, py - 2, 1, 1), box(px + side, py - 2, 1, 1))
            elif self.eyes == "angry":
                out += painted(dark, box(px - 1, py, 2, 2), box(px - side, py - 1, 1, 1), box(px, py - 2, 1, 1), box(px + side, py - 2, 1, 1), box(px + 2 * side, py - 3, 1, 1))
        px, py = spot(0, -7.0)
        if self.mouth == "flat":
            out += painted(dark, box(px - 1, py, 3, 1))
        elif self.mouth == "smile":
            out += painted(dark, box(px - 1, py + 1, 3, 1), box(px - 2, py, 1, 1), box(px + 2, py, 1, 1))
        elif self.mouth == "frown":
            out += painted(dark, box(px - 1, py, 3, 1), box(px - 2, py + 1, 1, 1), box(px + 2, py + 1, 1, 1))
        elif self.mouth == "open":
            out += painted(dark, ellipse(px, py + 0.6, 2.3, 2.5, 12))
        elif self.mouth == "grit":
            out += painted(dark, box(px - 3, py - 1, 6, 3)) + painted(white, box(px - 2, py, 1, 1), box(px, py, 1, 1), box(px + 2, py, 1, 1))
        return out

    def skull(self, skin, hair, dark, white):
        size = self.size
        middle = self.on_head(0, 0)
        out = painted(mixed(skin[0], "000000", 0.5), *[ellipse(*self.on_head(side * 9.8, -1.5), 3.0, 3.6, 12) for side in (-1, 1)], ellipse(*middle, 9.8 * size + 1, 12 * size + 1, 24, self.turn))
        out += painted(skin[0], *[ellipse(*self.on_head(side * 9.8, -1.5), 2.0, 2.6, 12) for side in (-1, 1)], ellipse(*middle, 9.8 * size, 12 * size, 24, self.turn))
        out += painted(skin[1], ellipse(middle[0] - 0.7, middle[1] - 0.6, 8.8 * size, 11 * size, 24, self.turn)) + painted(skin[2], ellipse(*self.on_head(-4.5, -3.5), 2.2, 1.7, 10))
        low = 3.0 * self.bow
        cap = [(-11.2, -1), (-11.8, 6), (-8.5, 12), (0, 15), (8.5, 12), (11.8, 6), (11.2, -1)]
        if self.wild:
            cap = [(-11, 1), (-17, 6), (-11.5, 8), (-15, 16), (-7.5, 12.5), (-6, 22), (-1, 14.5), (4, 23), (6, 13), (14, 18), (11.5, 8.5), (17, 7), (11, 1)]
        fringe = [(9.2, 4.5 - low), (5.5, 7.5 - low), (2, 4.5 - low), (-2, 7 - low), (-6, 4 - low), (-9, 5 - low)]
        out += painted(mixed(hair[0], "000000", 0.4), [self.on_head(a * 1.08, b * 1.06) for a, b in cap] + [self.on_head(a, b - 0.9) for a, b in fringe])
        out += painted(hair[1], [self.on_head(a, b) for a, b in cap + fringe])
        return out + painted(hair[2], ribbon([self.on_head(-7.5, 8), self.on_head(-4, 11), self.on_head(1, 12)], [0.4, 1.0, 0.4])) + self.face(dark, white)

    def lines(self, tones=CLOTH, tint=0.0, marks=()):
        """The lines of the person. `tint` is how much of the color of the clothes is on all of him. `marks` go on the body alone."""
        skin, hair, leather, trousers = ([mixed(one, two, tint) for one, two in zip(group, tones)] for group in (SKIN, HAIR, LEATHER, TROUSERS))
        dark, white, metal = mixed("1c1420", mixed(tones[0], "000000", 0.4), tint), mixed("ffffff", tones[2], tint), mixed("d8b050", tones[2], tint)
        legs = self.leg(0, trousers, leather) + self.leg(1, trousers, leather)
        neck = self.limb([self.at(0, 98), self.on_head(0, -8)], [4.2, 4.2], skin)
        arms = self.arm(0, tones, skin), self.arm(1, tones, skin)
        if self.side:
            return shaded(arms[1] + legs + neck + self.torso(tones, leather, metal) + self.skull(skin, hair, dark, white) + arms[0], list(marks))
        trunk = neck + self.torso(tones, leather, metal) + self.skull(skin, hair, dark, white)
        return shaded((trunk + legs if self.sits else legs + trunk) + arms[0] + arms[1], list(marks))

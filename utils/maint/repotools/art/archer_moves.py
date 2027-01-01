# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The moves of an archer with a bow, for the longbowman and the shortbowman.

The bow is in his left hand, which is nearer to us. The string hand draws to the right side of his jaw, and his head is before it.
"""

import math

from duelist_figure import grip, hand
from hero_moves import BODY, Stand, point
from hero_parts import arrow, bow
from macro_layers import layer, line, painted

# `hold` is the left hand from its shoulder with the bow down, and `up` how far it is in the line of a shot. `aim` turns the
# arrow up from the line to the left. `draw` is how far the string is back, as a part of a full draw. `hand` is the right hand
# from its shoulder with no string in it, and `dart` the direction of an arrow in it. `fly` is the way of an arrow in the air
#
# `string` says what the right hand does. It is "on" the string with an arrow, or "off" it with no arrow. It is "take" with an arrow in the hand,
# and "loose" when the arrow is in the air
ARCHER = dict(BODY, hold=(-38.0, 36.0), up=0.0, aim=-0.55, draw=0.16, hand=(-20.0, 40.0), dart=1.6, fly=0.0, shake=0.0, string="on")


class Kit:
    """What is different in an archer: the clothes, the bow, and the arrows. Each part is a function that gives layers."""

    def __init__(self, leg, torso, head, near_arm, far_arm, quiver, skin, limb, full, long, wood, curl, thick, feather):
        self.leg, self.torso, self.head, self.near_arm, self.far_arm, self.quiver, self.skin = leg, torso, head, near_arm, far_arm, quiver, skin
        self.limb, self.full, self.long, self.wood, self.curl, self.thick, self.feather = limb, full, long, wood, curl, thick, feather


def soft(at):
    at = min(1.0, max(0.0, at))
    return at * at * (3 - 2 * at)


def drawn(kit, middle, ground):
    """The function that draws a pose of this archer."""
    def draw(p, before):
        body = Stand(p, middle, ground, before)
        word = p["string"]
        angle = math.pi + p["aim"]
        ahead = math.cos(angle), math.sin(angle)
        anchor = body.head[0] - 11, body.head[1] - 1
        low = body.near[0] + p["hold"][0], body.near[1] + p["hold"][1]
        high = anchor[0] + kit.full * ahead[0], anchor[1] + kit.full * ahead[1]
        up = soft(p["up"])
        hold = low[0] + (high[0] - low[0]) * up, low[1] + (high[1] - low[1]) * up
        pull = kit.full * p["draw"] if word == "on" else 0.0
        stave, string, nock = bow(hold, angle, pull, kit.limb, kit.wood, kit.curl, kit.thick, shake=p["shake"])
        across_up = angle + math.pi / 2
        out = kit.quiver(body)
        # the right arm, with the string in its hand or free
        if word == "on":
            far = nock[0] - 8 * ahead[0], nock[1] - 8 * ahead[1] + 2
            lean = soft((p["draw"] - 0.25) / 0.6)
            under = body.free("right", body.far, far) if lean < 0.98 else (0, 0)
            full = far[0] - 27 * ahead[0], far[1] - 27 * ahead[1] - 1
            elbow = body.keep("right", body.far, (under[0] + (full[0] - under[0]) * lean, under[1] + (full[1] - under[1]) * lean))
            out += kit.far_arm("right arm", body.far, far, elbow) + string + arrow(nock, angle, kit.long, kit.feather)
            out += kit.skin(grip("right hand", far, (nock[0] - 1.5 * ahead[0], nock[1] - 1.5 * ahead[1]), across_up, True))
        else:
            far = body.far[0] + p["hand"][0], body.far[1] + p["hand"][1]
            elbow = body.free("right", body.far, far, 1 if p["hand"][0] > 8 and p["hand"][1] < 4 else -1)
            out += kit.far_arm("right arm", body.far, far, elbow) + string
            if word == "take":
                # the arrow is in his fingers near its feathers
                way = p["dart"]
                out += arrow((far[0] - 16 * math.cos(way), far[1] + 8 - 16 * math.sin(way)), way, kit.long, kit.feather)
                out += kit.skin(grip("right hand", far, (far[0] - 1, far[1] + 7), way, True))
            else:
                # in a walk the hand swings from its wrist
                rest = point(far, elbow) * 0.6 + 0.4 * math.pi / 2 if p["hand"][1] > 10 else point(far, elbow) - 0.2
                out += kit.skin(hand("right hand", far, point(far, elbow) + p["wrist"] if p["hips"] else rest))
            if word == "loose":
                away = nock[0] + p["fly"] * ahead[0], nock[1] + p["fly"] * ahead[1]
                if away[0] > -20 and away[1] > -kit.long:
                    out += arrow(away, angle, kit.long, kit.feather)
                    out += layer("way of the arrow", painted("f2ecda", line([(away[0] - 8 * ahead[0], away[1] - 8 * ahead[1]), (away[0] - min(70, p["fly"]) * ahead[0], away[1] - min(70, p["fly"]) * ahead[1])])) if p["fly"] > 60 else [])
        out += body.legs(kit.leg)
        out += kit.torso(body) + body.turned(kit.head(*body.head))
        near, elbow, palm = body.shaft("left", body.near, hold, across_up, False)
        out += stave + kit.near_arm("left arm", body.near, near, elbow) + kit.skin(grip("left hand", near, hold, across_up, palm))
        return out, body.kept
    return draw

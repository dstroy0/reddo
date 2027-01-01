# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the moves of the crossbowman: crossbowman_animation.py <out.macro>

The moves follow one another. He stands and walks with a bolt on the crossbow. He shoots. He puts a foot in the stirrup, winds the
string back with the windlass, and puts on a new bolt. In the last move he kneels behind his tall shield.
"""

import math
import sys

from crossbowman_dressed import BLUE, HOSE, IRON, coif, crossbow, from_below, kettle, knees, mail_arm, pavise, pavise_side, rivets, windlass
from duelist_animation import TURN, frames_macro
from duelist_figure import EDGE, grip, hand, head_side, neck
from hero_moves import BODY, Stand, breath, dip, point, steps
from hero_parts import arrow, coat_side, leg
from macro_layers import ellipse, layer, line, moved, painted, ribbon, written
from walk_frames import LEAN, walk

WIDE, HIGH, GROUND, MIDDLE = 430, 256, 240, 270

# `butt` is the end of the stock from his chest, and `tilt` turns the crossbow up from the line to the left. `stand` is 1 with the
# crossbow on its stirrup on the ground. `back` and `front` are the places of the right and the left hand on the stock
#
# `string` is 1 with the string on the nut. `crank` is the turn of the windlass, and `fly` the way of the bolt in the air. `hand` is
# the right hand from its shoulder when it is free. `round` is the shield: 0 on his back, and 1 on the ground before him
#
# `grab` is the part of the way of the left hand from the stock to the strap of the shield
#
# `right` is "stock", "crank", "free", or "bolt" with a bolt in the fingers. `left` is "stock", "crank" or "shield". `bolt` is "on",
# "off", or "air"
GUARD = dict(BODY, drop=7.0, butt=(9.0, 33.0), tilt=-0.10, stand=0.0, back=27.0, front=54.0, string=1.0, crank=0.0, fly=0.0, hand=(12.0, 46.0), round=0.0, duck=0.0, grab=0.0,
             right="stock", left="stock", bolt="on")


def pose(base=None, **changes):
    return dict(base or GUARD, **changes)


AIM = pose(drop=7, butt=(3, 2), tilt=0.04, nod=0.05)
LOOSE = pose(AIM, string=0.0, bolt="air")
SPENT = pose(string=0.0, bolt="off")
# the crossbow stands before him, and his foot is in its stirrup
PLANTED = pose(SPENT, drop=14, lean=17, tilt=-math.pi / 2, stand=1.0, back=10.0, front=24.0, lead=(-31, 0), rear=(32, 0), nod=0.12)
WIND = pose(PLANTED, right="crank", left="crank", drop=15, lean=19)
KNEEL = pose(grab=1.0, drop=50, lean=16, butt=(8, 24), tilt=-1.02, left="shield", round=1.0, duck=14.0, lead=(-28, 0), rear=(44, 0))


def wound():
    """Four turns of the windlass. His back goes down and up with each turn."""
    return [(pose(WIND, crank=TURN * part / 2, string=part / 8, drop=15 + 2.2 * (part % 2), lean=19 + 2.5 * (part % 2)), 3, 58, "fast") for part in range(1, 9)]


MOVES = (
    ("guard", breath(GUARD, butt=(0.0, 1.0), tilt=0.012)),
    ("walk", walk(pose(lean=LEAN, butt=(9, 36), tilt=-0.20), 63, butt=lambda t: (9 - 1.5 * math.cos(TURN * t), 36 + dip(t)), tilt=lambda t: -0.20 + 0.012 * dip(t))),
    ("shoot", steps(GUARD, (AIM, 5, 72, "soft"), (pose(AIM, drop=7.5), 3, 125, "soft"),
                    (pose(LOOSE, body=-3, lean=-3, butt=(5, 1), tilt=0.07, fly=60), 1, 36, "fast"), (pose(LOOSE, body=-5, lean=-5, butt=(6, 0), tilt=0.11, fly=220), 1, 42, "fast"),
                    (pose(LOOSE, body=-4, lean=-4, butt=(5, 1), tilt=0.08, fly=480), 2, 60, "soft"), (pose(AIM, string=0.0, bolt="off"), 2, 85, "soft"), (SPENT, 4, 75, "soft"))),
    ("wind", steps(SPENT,
                   (pose(SPENT, drop=8, lean=4, butt=(4, 30), tilt=-0.75, stand=0.25, back=18, front=42), 3, 70, "soft"),
                   (PLANTED, 4, 75, "soft"), (WIND, 2, 80, "soft"), *wound(), (pose(WIND, crank=4 * TURN, string=1.0), 1, 130, "soft"),
                   (pose(PLANTED, string=1.0), 2, 80, "soft"),
                   (pose(drop=8, lean=3, butt=(6, 30), tilt=-0.65, stand=0.2, back=18, front=46, bolt="off"), 4, 70, "soft"),
                   # he takes a bolt at his belt and puts it on the stock
                   (pose(bolt="off", right="free", hand=(12, 48)), 3, 70, "soft"), (pose(bolt="off", right="bolt", hand=(12, 46)), 1, 80, "soft"),
                   (pose(bolt="off", right="bolt", hand=(-30, 24), nod=0.08), 4, 70, "soft"), (pose(right="free", hand=(-30, 25), nod=0.08), 1, 110, "soft"),
                   (GUARD, 3, 75, "soft"))),
    ("cover", steps(GUARD,
                    (pose(left="shield", drop=9, tilt=-0.5, grab=1.0), 4, 70, "soft"),
                    (pose(KNEEL, drop=18, lean=4, tilt=-0.85, round=0.55, duck=0.0, lead=(-28, 0), rear=(36, 0)), 4, 62, "soft"),
                    (KNEEL, 4, 62, "fast"), (pose(KNEEL, drop=51), 2, 120, "soft"),
                    # something strikes the shield
                    (pose(KNEEL, body=-5, lean=11, duck=16.0), 1, 46, "fast"), (KNEEL, 3, 85, "soft"), (pose(KNEEL, body=-4, lean=12, duck=16.0), 1, 46, "fast"), (KNEEL, 4, 90, "soft"),
                    (pose(KNEEL, drop=18, lean=4, tilt=-0.85, round=0.55, duck=0.0, lead=(-28, 0), rear=(36, 0)), 4, 68, "soft"),
                    (pose(left="shield", drop=9, tilt=-0.5, grab=1.0), 4, 68, "soft"), (pose(left="shield"), 5, 72, "soft"), (GUARD, 2, 75, "soft"))),
)


def turning(tilt, x, y):
    """The move of a place that turns with the crossbow about (x, y)."""
    def place(px, py):
        across, down = px - x, py - y
        return x + across * math.cos(tilt) - down * math.sin(tilt), y + across * math.sin(tilt) + down * math.cos(tilt)
    return place


def handle(name, middle, turn):
    """One handle of the windlass on the end of the stock. It gives the layers and the place of the hand."""
    end = middle[0] + 10 * math.cos(turn), middle[1] + 10 * math.sin(turn)
    return layer(name, painted(IRON[1], ribbon([middle, end], (1.5, 1.5)), ellipse(*end, 2.4, 2.4, 10)) + painted(IRON[2], line([middle, end])), EDGE), end


def shield(p, body):
    """The tall shield on its way round him. It gives the layers, its place, and how much of its face we see."""
    turn = math.pi * p["round"]
    wide = math.sin(turn)
    x = body.chest + 18 - 76 * (1 - math.cos(turn)) / 2
    y = body.top + 48 + (GROUND - 65 - body.top - 48) * p["round"]
    if wide > 0.35:
        return moved(pavise(x, y), lambda px, py: (x + (px - x) * wide, py)), (x, y), wide
    side = pavise_side(x, y, 0.05 + 0.2 * abs(p["lean"]) / 62 * (1 - p["round"]))
    # before him its face is to the left
    return side if p["round"] < 0.5 else moved(side, lambda px, py: (2 * x - px, py)), (x, y), wide


def drawn(p, before):
    body = Stand(p, MIDDLE, GROUND, before)
    x, top, hip, tilt = body.x, body.top, body.hip, p["tilt"]
    low = body.chest + p["butt"][0], top + p["butt"][1]
    butt = low[0] + (MIDDLE - 45 - low[0]) * p["stand"], low[1] + (GROUND - 93 - low[1]) * p["stand"]
    weapon, at = crossbow(butt, math.pi + tilt, p["string"], p["bolt"] == "on")
    cover, place, wide = shield(p, body)
    crank = at(-5, 1)
    out = list(cover) if p["round"] < 0.3 else []
    # the right arm is on the far side of the crossbow
    if p["right"] == "stock":
        hold = at(p["back"], -4.5)
        far = turning(tilt, *hold)(hold[0] + 5.5, hold[1] + 4.5)
        elbow = body.free("right", body.far, far)
        out += mail_arm("right arm", body.far, far, -1, elbow) + grip("right hand", far, hold, math.pi + tilt, True)
    elif p["right"] == "crank":
        part, end = handle("far handle", crank, p["crank"] + math.pi)
        far = end[0] + 5.5, end[1] - 3.5
        elbow = body.free("right", body.far, far)
        out += part + mail_arm("right arm", body.far, far, -1, elbow) + grip("right hand", far, end, point(far, elbow) + math.pi / 2, True)
    else:
        far = body.far[0] + p["hand"][0], body.far[1] + p["hand"][1]
        elbow = body.free("right", body.far, far)
        out += mail_arm("right arm", body.far, far, -1, elbow)
        if p["right"] == "bolt":
            out += arrow((far[0] + 4, far[1] + 9), math.pi + tilt, 42, ("7a5a36", "c8a26a"), name="bolt", wide=1.3) + grip("right hand", far, (far[0] - 1, far[1] + 7), math.pi + tilt, True)
        else:
            out += hand("right hand", far, point(far, elbow))

    def one(name, hip_at, ankle, way, toe, pitch, air):
        return leg(name, hip_at, ankle, way, toe, pitch, air, upper=HOSE, lower=HOSE, boot=0.55) + knees(hip_at, ankle, way, toe, pitch, air)

    out += body.legs(one)
    out += body.upper(neck(x + 0.5, body.chin) + coat_side(x, top, hip, BLUE, 22, inside=rivets(x - 14, x + 14, top + 2, hip - 12), name="coat of plates"))
    out += body.waist(windlass(x, hip + 2)) if p["left"] != "crank" else []
    head_x, head_y = body.head[0], body.head[1] + p["duck"]
    out += body.turned(head_side(head_x - 1.5, head_y) + coif(head_x - 0.5, head_y, True) + kettle(head_x - 1.5, head_y, True))
    out += weapon
    if p["bolt"] == "air":
        flown = at(47 + p["fly"], 4.4)
        out += arrow(flown, math.pi + 0.04, 42, ("7a5a36", "c8a26a"), name="bolt", wide=1.3)
    if p["left"] == "stock":
        hold = at(p["front"], -5)
        turned = turning(tilt, *hold)
        near = turned(hold[0] + 3, hold[1] + 7.5)
        elbow = body.free("left", body.near, near)
        return out + moved(from_below((hold[0] + 3, hold[1] + 7.5), *hold), turned) + mail_arm("left arm", body.near, near, -1, elbow), body.kept
    if p["left"] == "crank":
        # two cords go from the windlass to the string
        out += layer("cords of the windlass", painted("c8b48a", line([at(-4, 5), at(62 - 16 * p["string"], 5.5)]), line([at(-4, 3), at(60 - 16 * p["string"], 3.5)])))
        out += layer("windlass", painted(IRON[1], ellipse(*crank, 5.0, 5.0, 16)) + painted(IRON[2], ellipse(crank[0] - 1, crank[1] - 1, 2.2, 2.2, 10)), EDGE)
        part, end = handle("near handle", crank, p["crank"])
        near = end[0] + 5.5, end[1] - 3.5
        elbow = body.free("left", body.near, near)
        return out + part + mail_arm("left arm", body.near, near, -1, elbow) + grip("left hand", near, end, point(near, elbow) + math.pi / 2, False), body.kept
    # the left hand is on the strap inside the shield
    hold = place[0] + 6 * p["round"], place[1] - 30 + 22 * p["round"]
    near = hold[0] + 5.5 - 8 * (1 - p["round"]), hold[1] + 3
    if p["grab"] < 0.97:
        # the hand is on its way, and it goes low before his body
        stock = at(p["front"], -5)
        stock = turning(tilt, *stock)(stock[0] + 3, stock[1] + 7.5)
        near = tuple(a + (b - a) * p["grab"] + low * math.sin(math.pi * p["grab"]) for a, b, low in zip(stock, near, (0, 16)))
    elbow = body.free("left", body.near, near)
    held = mail_arm("left arm", body.near, near, -1, elbow) + (grip("left hand", near, hold, -math.pi / 2, False) if p["grab"] >= 0.97 else hand("left hand", near, point(near, elbow)))
    # a shield that is not on his back has a layer of its own, above his arm or below it
    layer_name = "new-layer pavise over the arm" if wide > 0.35 else "new-layer pavise before him"
    front = [layer_name if line == "new-layer pavise" else line for line in cover] if p["round"] >= 0.3 else []
    return out + (held + front if wide > 0.35 else front + held), body.kept


def macro():
    return frames_macro("crossbowman", (WIDE, HIGH), MOVES, drawn, "263c68", ordered=True)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    written(sys.argv[1], macro())

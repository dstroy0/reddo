# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the heavy crossbowman: crossbowman_dressed.py <out.macro>

He is a soldier of Genoa in the year 1400. He has a coat of plates with rows of rivets, sleeves of mail, and a hat of iron with a
wide rim. A tall shield is on his back. His crossbow has a bow of steel, and a windlass at his belt draws it.
"""

import math
import sys

from duelist_figure import ANKLE, EDGE, FOREARM, HEAD, HIP_HIGH, HIPS, SHIN, SHOULDER_HIGH, SHOULDERS, SKIN, SKIN_DARK, SKIN_LIGHT, TALL, THIGH, UPPER_ARM, grip, hand, head_front, head_side, joint, neck, side_foot
from hero_parts import BRASS, IRON, LEATHER, arm, arrow, coat_front, coat_side, leg, page, sheaf
from macro_layers import both_sides, curve, ellipse, layer, line, painted, ribbon, shaded, written

BLUE = ("16233f", "263c68", "46649c")
MAIL = ("3c424e", "6a727f", "b3bcc8")
HOSE = ("3a2c24", "5c4636", "82664e")
GOLD = ("946a18", "d8a432", "f6d878")
WOOD = ("3c2414", "74492a", "a8764a")
STOCK, PROD = 86.0, 39.0


def rivets(left, right, top, bottom):
    rows = [[(x + 2.5 * (row % 2), y)] for row, y in enumerate(range(int(top), int(bottom), 6)) for x in range(int(left), int(right), 5)]
    return painted(GOLD[1], *rows) + painted(BLUE[0], *[line([(left, y + 3), (right, y + 3)]) for y in range(int(top), int(bottom), 12)])


def mailed(lines, left, right, top, bottom):
    """The rings of the mail over a part that is there."""
    light = [[(x + 2 * (row % 2), y)] for row, y in enumerate(range(int(top), int(bottom), 3)) for x in range(int(left), int(right), 4)]
    return lines + painted(MAIL[2], *light)


def mail_arm(name, shoulder, wrist, way, elbow=None, over=True):
    return arm(name, shoulder, wrist, way, elbow, upper=MAIL, lower=MAIL, guard=IRON, over=over)


def knees(hip, ankle, way, toe=0, pitch=0.0, air=False):
    """The cap of iron on a knee. A heel that is up moves the ankle, and the knee moves with it."""
    x, y = joint(hip, side_foot(ankle, toe, pitch, air)[0] if toe else ankle, THIGH, SHIN, way)
    return layer("knee", shaded(painted(IRON[1], ellipse(x, y, 8.4, 8.8, 18)), painted(IRON[0], ellipse(x + 3, y + 2, 6.4, 7.6, 16)) + painted(IRON[2], line([(x - 5, y - 3), (x - 1, y - 6)]))), EDGE)


def pavise(x, y):
    """The face of the tall shield, with the rib down its middle."""
    shape = [(x + across, down) for across, down in both_sides(curve([(0, y - 62), (16, y - 61), (27, y - 54), (28, y), (26, y + 56), (14, y + 61), (0, y + 62)], 4), 0)]
    lines = painted(BLUE[1], [(x - 30, y - 12), (x, y - 34), (x + 30, y - 12), (x + 30, y + 8), (x, y - 14), (x - 30, y + 8)], [(x - 30, y + 28), (x, y + 6), (x + 30, y + 28), (x + 30, y + 48), (x, y + 26), (x - 30, y + 48)])
    lines += painted(GOLD[0], [(x + 18, y - 64), (x + 30, y - 60), (x + 30, y + 64), (x + 18, y + 64)][:0] or [(x + 24, y - 60), (x + 30, y - 60), (x + 30, y + 60), (x + 24, y + 60)])
    lines += painted(BLUE[0], [(x + 5, y - 64), (x + 8, y - 64), (x + 8, y + 64), (x + 5, y + 64)]) + painted(GOLD[2], line([(x - 4, y - 60), (x - 4, y + 60)]), line([(x - 22, y - 50), (x - 23, y + 20)]))
    return layer("pavise", shaded(painted(GOLD[1], shape), lines), EDGE)


def pavise_side(x, y, lean=0.0):
    shape = curve([(x - 2 - 60 * lean, y - 62), (x + 5 - 60 * lean, y - 60), (x + 10, y), (x + 5 + 60 * lean, y + 60), (x - 2 + 60 * lean, y + 62), (x + 3, y), (x - 2 - 60 * lean, y - 62)], 5)
    return layer("pavise", shaded(painted(GOLD[1], shape), painted(GOLD[0], ribbon([(x + 8 - 50 * lean, y - 56), (x + 9, y), (x + 7 + 50 * lean, y + 56)], (1.4, 2.0, 1.4))) + painted(BLUE[1], [(x - 6, y - 26), (x + 14, y - 26), (x + 14, y - 8), (x - 6, y - 8)], [(x - 6, y + 12), (x + 14, y + 12), (x + 14, y + 32), (x - 6, y + 32)])), EDGE)


def kettle(x, chin, side=False):
    """The hat of iron. Its rim is wide, and its top has a ridge."""
    # the eyes are free below the rim
    chin -= 4
    rim = ellipse(x + (1 if side else 0), chin - 23, 21 if side else 20, 5.2, 34)
    dome = curve([(x - 13, chin - 24), (x - 12, chin - 33), (x - 4, chin - 41), (x + 5, chin - 41), (x + 13, chin - 33), (x + 14, chin - 24)], 4)
    lines = painted(IRON[0], [(x + 4, chin - 43), (x + 24, chin - 34), (x + 24, chin - 17), (x + 2, chin - 17), (x + 8, chin - 26)], line([(x - 13, chin - 25), (x, chin - 23.5), (x + 14, chin - 25)])) + painted(IRON[2], line(curve([(x - 9, chin - 29), (x - 7, chin - 35), (x - 1, chin - 39)], 4)), line([(x - 17, chin - 24), (x - 8, chin - 21)]))
    return layer("rim of the hat", shaded(painted(IRON[1], rim), painted(IRON[0], ellipse(x + 4, chin - 21, 20, 4, 30)) + painted(IRON[2], line([(x - 17, chin - 24), (x - 6, chin - 20.5)]))), EDGE) + layer("hat", shaded(painted(IRON[1], dome), lines), EDGE)


def coif(x, chin, side=False, back=False):
    """Mail round the head and on the shoulders."""
    if side:
        shape = curve([(x - 5, chin - 26), (x - 6, chin - 12), (x - 7, chin + 1), (x - 15, chin + 9), (x - 12, chin + 17), (x + 2, chin + 19), (x + 15, chin + 15), (x + 16, chin + 2), (x + 15, chin - 14), (x + 12, chin - 27)], 4)
    else:
        inner = [] if back else [(7.5, chin - 1), (9.5, chin - 8), (9.5, chin - 20), (8, chin - 26)]
        shape = None
        outer = curve([(13, chin - 28), (15, chin - 12), (14, chin), (22, chin + 11), (18, chin + 18), (8, chin + 20), (0, chin + 21)], 4)
        shape = [(x + across, y) for across, y in (inner[::-1] + outer)] + [(x - across, y) for across, y in (outer[::-1] + inner)] if not back else [(x + across, y) for across, y in both_sides([(0, chin - 30)] + outer, 0)]
        if inner:
            shape = [(x + a, y) for a, y in outer] + [(x - a, y) for a, y in outer[::-1]] + [(x - a, y) for a, y in inner[::-1]] + [(x, chin + 1)] + [(x + a, y) for a, y in inner]
    lines = painted(MAIL[0], [(x + 6, chin - 30), (x + 24, chin - 12), (x + 24, chin + 22), (x + 5, chin + 22), (x + 10, chin)])
    return layer("mail of the head", shaded(painted(MAIL[1], shape), mailed(lines, x - 23, x + 24, chin - 28, chin + 21)), EDGE)


def steel_prod(x, y, half, string_y, steel=IRON):
    """The bow of steel from its flat side, with its ends up. It is at the nose of a stock that points down."""
    path = [(x - half, y - 15), (x - half * 0.72, y - 5), (x - half * 0.3, y + 0.5), (x, y + 1.5), (x + half * 0.3, y + 0.5), (x + half * 0.72, y - 5), (x + half, y - 15)]
    body = ribbon(curve(path, 4), [1.6 + 2.3 * (1 - abs(number - 12) / 12) for number in range(25)])
    return layer("string", painted("e9dfc6", line([path[0], (x, string_y), path[-1]]))) + layer("steel bow", shaded(painted(steel[1], body), painted(steel[2], line([(px, py - 1.6) for px, py in curve(path, 4)])) + painted(steel[0], line([(px, py + 1.8) for px, py in curve(path, 4)]))), EDGE)


def crossbow_down(x, foot):
    """The crossbow with its nose down. The stirrup is on the ground."""
    loop = ellipse(x, foot - 5, 5.4, 5.8, 18)
    out = layer("stirrup", painted(IRON[1], ribbon(loop + loop[:1], [1.5] * (len(loop) + 1))), EDGE)
    stock = [(x - 2.6, foot - 10), (x + 2.6, foot - 10), (x + 3.4, foot - STOCK + 12), (x + 4.6, foot - STOCK), (x - 4.6, foot - STOCK), (x - 3.4, foot - STOCK + 12)]
    out += layer("stock", shaded(painted(WOOD[1], stock), painted(WOOD[0], [(x + 0.8, foot - 8), (x + 6, foot - 8), (x + 6, foot - STOCK - 2), (x + 0.8, foot - STOCK - 2)]) + painted(WOOD[2], line([(x - 2, foot - 14), (x - 2.6, foot - STOCK + 6)])) + painted("e6dcc0", ellipse(x, foot - 46, 2.4, 2.4, 10))), EDGE)
    out += layer("trigger", painted(IRON[1], ribbon([(x + 3, foot - 48), (x + 8, foot - 58), (x + 8, foot - 74)], (1.3, 1.1, 0.9))), EDGE)
    return out + steel_prod(x, foot - 15, PROD, foot - 24)


def crossbow(butt, angle, string=1.0, bolt=True):
    """The crossbow from its left side. Its bow comes to us, and it looks short. `string` is 1 with the string on the nut, and 0 after a
    shot."""
    def at(along, aside=0.0):
        return butt[0] + along * math.cos(angle) - aside * math.sin(angle), butt[1] + along * math.sin(angle) + aside * math.cos(angle)

    # with the point to the left, a place above the stock has its aside above 0
    nut, nose = 46.0, STOCK - 6
    loop = [at(nose + 8 + 6.4 * math.cos(a), 5.0 * math.sin(a)) for a in (step * math.pi / 9 for step in range(18))]
    out = layer("stirrup", painted(IRON[1], ribbon(loop + loop[:1], [1.4] * 19)), EDGE)
    far = [at(nose - 3, 2), at(nose - 13, 7), at(nose - 17, 9), at(nose - 16, 6), at(nose - 6, -1)]
    out += layer("far end of the bow", painted(IRON[0], far), EDGE)
    stock = [at(0, 5), at(2, -6), at(14, -5), at(26, -3), at(nose, -3), at(nose + 2, 0), at(nose, 2.8), at(nut, 3.4), at(20, 3.6)]
    lines = painted(WOOD[0], [at(-2, -8), at(nose + 3, -8), at(nose + 3, -0.8), at(20, -1.0), at(-2, -2)]) + painted(WOOD[2], line([at(4, 3), at(nose - 4, 1.8)]))
    out += layer("stock", shaded(painted(WOOD[1], stock), lines), EDGE)
    out += layer("trigger", painted(IRON[1], ribbon([at(nut - 2, -3), at(nut - 12, -9), at(nut - 30, -9.5)], (1.3, 1.1, 0.8))), EDGE)
    place = nose - 18 + (nut - nose + 18) * string
    if bolt:
        out += arrow(at(nut + 1, 4.4), angle, 42, ("7a5a36", "c8a26a"), name="bolt", wide=1.3)
    out += layer("nut", painted("e6dcc0", ellipse(*at(nut, 4), 2.3, 2.3, 10)), EDGE)
    end = at(nose - 20, -11)
    out += layer("near string", painted("e9dfc6", line([end, at(place, 4.5)])))
    near = [at(nose + 2, 3), at(nose - 3, -2), at(nose - 12, -7), at(nose - 20, -12.5), at(nose - 22, -10), at(nose - 14, -3), at(nose - 7, 3)]
    return out + layer("near end of the bow", shaded(painted(IRON[1], near), painted(IRON[2], line([at(nose, 2), at(nose - 11, -4.5), at(nose - 20, -10.5)]))), EDGE), at


def from_below(wrist, x, y):
    """A left hand that holds a stock from below at (x, y). The stock lies in the palm. The fingers are behind it, and the thumb
    alone is on our side."""
    palm = curve([(wrist[0] + 3.2, wrist[1] + 1), (x + 7.5, y + 5.5), (x + 6.5, y + 1), (x - 6, y + 1), (x - 7.5, y + 4), (x - 4, y + 8), (wrist[0] - 3.2, wrist[1] + 3)], 4)
    out = layer("left hand", shaded(painted(SKIN, palm), painted(SKIN_DARK, [(x - 8, y + 5), (x + 2, y + 6.5), (wrist[0] + 4, wrist[1] + 4), (x - 6, y + 12)]) + painted(SKIN_LIGHT, line([(x + 4, y + 3), (x - 3, y + 3)]))), EDGE)
    thumb = ribbon(curve([(x + 5, y + 4), (x + 2.5, y - 0.5), (x - 3, y - 2.2)], 4), [2.1, 2.1, 2.0, 1.9, 1.8, 1.7, 1.6, 1.5, 1.3])
    return out + layer("left thumb", shaded(painted(SKIN, thumb), painted(SKIN_LIGHT, line([(x + 1.5, y - 1.5), (x - 2.5, y - 2.6)]))), EDGE) + painted(SKIN, ribbon([(x + 4.4, y + 4.2), (x + 5.4, y + 4.2)], (1.3, 1.3)))


def windlass(x, y):
    """The windlass that hangs from his belt: two handles on a wheel, with its cord."""
    out = layer("cord of the windlass", painted("c8b48a", line(curve([(x - 2, y), (x - 6, y + 14), (x + 1, y + 24), (x + 5, y + 12), (x + 2, y)], 5))))
    out += layer("windlass", shaded(painted(IRON[1], ribbon([(x - 8, y - 6), (x - 8, y + 2), (x + 8, y + 2), (x + 8, y + 10)], (1.5, 1.5, 1.5, 1.5)), ellipse(x, y + 1, 5.4, 5.4, 18)), painted(IRON[2], ellipse(x - 1, y, 2.6, 2.6, 12)) + painted(IRON[0], ellipse(x, y + 1, 1.3, 1.3, 8))), EDGE)
    return out


def standing(x, ground, back=False):
    """The crossbow stands on its stirrup beside him, and his right hand is on its butt."""
    top, hip, chin = ground - SHOULDER_HIGH, ground - HIP_HIGH, ground - TALL + HEAD
    right = 1 if back else -1
    # from behind him, the crossbow is beyond his leg
    out = crossbow_down(x + right * 46, ground) if back else pavise(x, top + 46)
    for side in (-1, 1):
        ankle = (x + side * (HIPS + 5), ground - ANKLE)
        out += leg("leg", (x + side * HIPS, hip), ankle, -side, 0, upper=HOSE, lower=HOSE, boot=0.55) + knees((x + side * HIPS, hip), ankle, -side)
    out += neck(x, chin) + coat_front(x, ground, BLUE, 22, 23, inside=rivets(x - 22, x + 23, top + 2, hip - 10), name="coat of plates")
    out += windlass(x - right * 13, hip + 2)
    if not back:
        out += sheaf(x + right * 17, hip - 20, math.pi / 2, 5, 22, ("7a5a36", "c8a26a"), 1.8)
        out += layer("quiver", shaded(painted(LEATHER[1], [(x + right * 9, hip - 12), (x + right * 25, hip - 12), (x + right * 23, hip + 26), (x + right * 12, hip + 26)]), painted(LEATHER[2], line([(x + right * 24, hip - 8), (x + right * 22, hip + 22)]))), EDGE)
    # the arm hangs, and the palm is on the end of the stock
    wrist = (x + right * 42, ground - STOCK - 9)
    out += [] if back else crossbow_down(x + right * 46, ground)
    out += mail_arm("right arm", (x + right * (SHOULDERS + 1), top + 6), wrist, -right, over=not back) + grip("right hand", wrist, (x + right * 46, ground - STOCK - 2), 0.0 if right > 0 else math.pi, False)
    free = (x - right * (SHOULDERS + 9), top + 5 + UPPER_ARM + FOREARM - 3.2)
    out += hand("left hand", free, thumb=0 if back else -right) + mail_arm("left arm", (x - right * (SHOULDERS + 1), top + 6), free, right, over=not back)
    if back:
        return out + pavise(x, top + 46) + head_front(x, chin, True) + coif(x, chin, back=True) + kettle(x, chin)
    return out + head_front(x, chin) + coif(x, chin) + kettle(x, chin)


def profile(x, ground):
    top, hip, chin = ground - SHOULDER_HIGH, ground - HIP_HIGH, ground - TALL + HEAD
    far = (x - 30, ground - STOCK - 9)
    out = crossbow_down(x - 35, ground)
    out += mail_arm("right arm", (x + 1, top + 6), far, -1) + grip("right hand", far, (x - 35, ground - STOCK - 2), math.pi, True)
    out += pavise_side(x + 16, top + 46, 0.02)
    for across in (4, 0):
        ankle = (x + across + 1, ground - ANKLE)
        out += leg("leg", (x + across, hip), ankle, 1, -1, upper=HOSE, lower=HOSE, boot=0.55) + knees((x + across, hip), ankle, 1)
    out += neck(x + 0.5, chin) + coat_side(x, top, hip, BLUE, 22, inside=rivets(x - 14, x + 14, top + 2, hip - 12), name="coat of plates") + windlass(x - 2, hip + 2)
    free = (x - 7, top + 5 + UPPER_ARM + FOREARM - 6)
    out += hand("left hand", free, 1.72) + mail_arm("left arm", (x + 0.5, top + 6), free, -1)
    return out + head_side(x + 0.5, chin) + coif(x + 0.5, chin, True) + kettle(x + 0.5, chin, True)


def ready(x, ground):
    """He looks along the stock. His left hand holds it, and his right hand is at the trigger."""
    hip, top = ground - HIP_HIGH + 6, ground - SHOULDER_HIGH + 7
    chin = top - ((TALL - HEAD) - SHOULDER_HIGH) + 2
    near_shoulder, far_shoulder = (x - 2, top + 7), (x + 4, top + 7)
    weapon, at = crossbow((x + 2, top + 1), math.pi + 0.04)
    # the right hand is on the far side of the stock, and its fingers alone come below it to the trigger
    far_hold, near_hold = at(27, -4.5), at(54, -4)
    far, near = (far_hold[0] + 5.5, far_hold[1] + 4.5), (near_hold[0] + 3, near_hold[1] + 6.5)
    out = pavise_side(x + 18, top + 48, 0.05)
    for name, hip_x, foot in (("rear leg", 4, 30), ("lead leg", -2, -26)):
        ankle = (x + foot, ground - ANKLE)
        out += leg(name, (x + hip_x, hip), ankle, 1, -1, upper=HOSE, lower=HOSE, boot=0.55) + knees((x + hip_x, hip), ankle, 1)
    out += mail_arm("right arm", far_shoulder, far, -1) + grip("right hand", far, far_hold, math.pi, True)
    out += neck(x + 0.5, chin) + coat_side(x, top, hip, BLUE, 22, inside=rivets(x - 14, x + 14, top + 2, hip - 12), name="coat of plates") + windlass(x, hip + 2)
    out += head_side(x - 3, chin) + coif(x - 2, chin, True) + kettle(x - 3, chin, True)
    out += weapon
    return out + from_below(near, near_hold[0], near_hold[1] - 1) + mail_arm("left arm", near_shoulder, near, -1)


def dressed():
    return page("crossbowman", standing, profile, ready, 800, (98, 272, 420, 648))


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    written(sys.argv[1], dressed())

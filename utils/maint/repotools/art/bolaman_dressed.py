# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the bolaman: bolaman_dressed.py <out.macro>

He is a gaucho of the Pampas in the year 1820. He has a red poncho with stripes, and a cloth round his hips over white drawers
with lace. His boots are of soft pale hide, and he has a low hat over a scarf. The bolas are three stones in hide on plaited cords.
"""

import math
import sys

from duelist_figure import ANKLE, EDGE, FOREARM, HEAD, HIP_HIGH, HIPS, SHOULDER_HIGH, SHOULDERS, TALL, UPPER_ARM, grip, hand, head_front, head_side, neck
from hero_parts import LEATHER, arm, coat_front, coat_side, leg, page, tan
from macro_layers import both_sides, curve, ellipse, layer, line, painted, ribbon, shaded, written

LINEN = ("a79c86", "ddd4c0", "f7f1e2")
RED = ("5e1420", "a3242c", "cf5044")
DARK = ("1e1a22", "3a3540", "625c6c")
HIDE = ("8a7150", "c4a878", "e6d2a6")
SILVER = ("6b7380", "b4bdca", "eef3f8")
CREAM = "ead9ac"
SKIN = ("8a5838", "c08a60", "e2b48a", "553222", ("1c130f", "40302a"))
CORD = 62.0


def skin(lines):
    return tan(lines, *SKIN)


def stripes(points):
    """Two stripes along an edge of the poncho."""
    return painted(CREAM, ribbon(points, [1.4] * len(points))) + painted(DARK[1], ribbon([(x, y - 4) for x, y in points], [1.2] * len(points)))


def poncho(x, top, back=False, side=False, swing=0.0):
    """The poncho goes over his left shoulder, and it leaves his right arm free."""
    if side:
        shape = [(x - 6, top - 7), (x - 15, top + 8), (x - 20 - swing, top + 48), (x - 8 - swing, top + 54), (x + 6, top + 52), (x + 19 + swing, top + 47), (x + 14, top + 8), (x + 7, top - 7)]
        hem = [(x - 20 - swing, top + 42), (x - 8 - swing, top + 48), (x + 6, top + 46), (x + 19 + swing, top + 41)]
        fold = [[(x - 2, top), (x - 8, top + 50)], [(x + 6, top + 2), (x + 8, top + 50)]]
        dark = [(x + 4, top - 8), (x + 24, top), (x + 24, top + 56), (x + 2, top + 56)]
    else:
        way = -1 if back else 1
        shape = [(x - way * 9, top - 5), (x + way * 2, top - 7), (x + way * 18, top - 3), (x + way * 27, top + 8), (x + way * 31, top + 40), (x + way * 24, top + 49), (x + way * 8, top + 54), (x - way * 8, top + 47), (x - way * 15, top + 24)]
        hem = [(x + way * 31, top + 34), (x + way * 23, top + 43), (x + way * 8, top + 48), (x - way * 8, top + 41), (x - way * 15, top + 20)]
        fold = [[(x + way * 10, top + 2), (x + way * 16, top + 46)], [(x + way * 1, top + 6), (x + way * 2, top + 48)]]
        dark = [(x + 10, top - 8), (x + 34, top), (x + 34, top + 56), (x + 12, top + 56)]
    lines = painted(RED[0], dark, *[ribbon(each, (0.5, 1.8)) for each in fold]) + painted(RED[2], *[line([(a - 2, b) for a, b in each]) for each in fold]) + stripes(hem)
    lines += painted(CREAM, *[line([(px, py + 5.5), (px, py + 9)]) for px, py in hem])
    return layer("poncho", shaded(painted(RED[1], shape), lines), EDGE)


def wrap(x, hip, side=False):
    """The cloth round his hips, whose end comes up between his legs."""
    if side:
        shape = [(x - 11, hip - 10), (x + 10, hip - 10), (x + 16, hip + 22), (x + 8, hip + 34), (x - 4, hip + 30), (x - 15, hip + 20)]
    else:
        shape = [(x + across, y) for across, y in both_sides([(0, hip - 10), (17, hip - 10), (23, hip + 16), (18, hip + 32), (8, hip + 26), (0, hip + 38)], 0)]
    lines = painted(DARK[0], [(x + 5, hip - 11), (x + 26, hip - 11), (x + 26, hip + 40), (x + 7, hip + 40)], line([(x - 8, hip - 6), (x - 2, hip + 30)]), line([(x - 14, hip - 4), (x - 10, hip + 26)])) + painted(DARK[2], line([(x - 11, hip - 6), (x - 6, hip + 24)]))
    return layer("cloth of the hips", shaded(painted(DARK[1], shape), lines), EDGE)


def belt(x, hip, side=False):
    """A wide belt with coins of silver."""
    half = 12 if side else 17.5
    out = layer("belt", shaded(painted(LEATHER[1], [(x - half, hip - 18), (x + half, hip - 18), (x + half + 0.5, hip - 7), (x - half - 0.5, hip - 7)]), painted(LEATHER[0], line([(x - half, hip - 8), (x + half, hip - 8)]))
                                + painted(SILVER[1], *[ellipse(x + step, hip - 12.5, 2.3, 2.3, 10) for step in ((-7, 0, 7) if side else (-13, -7.5, 7.5, 13))])), EDGE)
    return out if side else out + layer("plate of the belt", shaded(painted(SILVER[1], ellipse(x, hip - 12.5, 5.2, 4.6, 16)), painted(SILVER[0], ellipse(x + 1, hip - 11.8, 3.2, 2.7, 12)) + painted(SILVER[2], ellipse(x - 1.4, hip - 13.6, 1.8, 1.2, 8))), EDGE)


def knife(x, y, angle, full=True):
    """The long knife through the back of his belt. With no `full` it is the sheath alone."""
    def at(along, aside):
        return x + along * math.cos(angle) - aside * math.sin(angle), y + along * math.sin(angle) + aside * math.cos(angle)

    sheath = painted(LEATHER[1], [at(0, -2.4), at(32, -1.3), at(35, 0), at(32, 1.3), at(0, 2.4)]) + painted(SILVER[1], [at(28, -1.6), at(35, 0), at(28, 1.6)])
    grip_of = painted(SILVER[1], [at(-13, -2), at(-1, -1.5), at(-1, 1.5), at(-13, 2)], [at(-2, -4), at(0.5, -4), at(0.5, 4), at(-2, 4)]) + painted(SILVER[2], line([at(-12, -0.8), at(-2, -0.6)]))
    return layer("knife", sheath + (grip_of if full else []), EDGE)


def facon(hold, angle):
    """The long knife in a hand at `hold`. `angle` is the direction of its blade."""
    def at(along, aside):
        return hold[0] + along * math.cos(angle) - aside * math.sin(angle), hold[1] + along * math.sin(angle) + aside * math.cos(angle)

    blade = [at(7, -2.0), at(38, -1.6), at(45, 0.6), at(38, 2.0), at(7, 2.2)]
    out = layer("blade of the knife", shaded(painted(SILVER[1], blade), painted(SILVER[2], line([at(8, -1), at(40, -0.6)])) + painted(SILVER[0], line([at(8, 1.6), at(40, 1.4)]))), EDGE)
    return out + layer("grip of the knife", painted(SILVER[1], [at(-7, -2), at(6, -1.6), at(6, 1.6), at(-7, 2)], [at(5, -4.2), at(7.6, -4.2), at(7.6, 4.2), at(5, 4.2)]) + painted(SILVER[2], line([at(-6, -0.8), at(5, -0.6)])), EDGE)


def shirt_arm(name, shoulder, wrist, way, elbow=None, over=True):
    wide = ([8.6, 9.2, 8.6, 7.0], [7.4, 7.8, 6.4, 3.6])
    return arm(name, shoulder, wrist, way, elbow, upper=LINEN, lower=LINEN, widths=wide, trim=LINEN[0], over=over)


def gaucho_leg(name, hip, ankle, way, toe, pitch=0.0, air=False):
    """White drawers with lace at the shin, and a boot of soft hide."""
    out = leg(name, hip, ankle, way, toe, pitch, air, upper=LINEN, lower=LINEN, shoe=HIDE, widths=([10.4, 11.6, 11.4, 10.4, 10.0], [10.0, 10.0, 9.0, 7.0, 5.0]), boot=0.46)
    return out


def hat(x, chin, side=False, back=False):
    """A scarf over his hair with its ends at his neck, and a low hat with a flat rim."""
    out = []
    if side:
        scarf = curve([(x - 9, chin - 24), (x + 3, chin - 30), (x + 14, chin - 26), (x + 16, chin - 12), (x + 21, chin + 3), (x + 13, chin + 5), (x + 7, chin - 8), (x + 2, chin - 21)], 4)
    elif back:
        scarf = [(x + across, y) for across, y in both_sides(curve([(0, chin - 30), (13, chin - 27), (14, chin - 10), (9, chin + 1), (5, chin + 9), (0, chin + 4)], 4), 0)]
    else:
        scarf = [(x + a, y) for a, y in ((-14, chin - 26), (14, chin - 26), (15, chin - 8), (11, chin - 4), (11, chin - 19), (0, chin - 22.5), (-11, chin - 19), (-11, chin - 4), (-15, chin - 8))]
    out += layer("scarf", shaded(painted(RED[1], scarf), painted(RED[0], [(x + 6, chin - 30), (x + 24, chin - 28), (x + 24, chin + 10), (x + 8, chin + 10)]) + painted(CREAM, *[[(x + a, chin + b)] for a, b in ((-12, -14), (-8, -23), (12, -14), (9, -22), (13, -6), (3, -24))])), EDGE)
    rim = ellipse(x + (1 if side else 0), chin - 27, 20, 3.6, 32)
    out += layer("rim of the hat", shaded(painted(DARK[1], rim), painted(DARK[0], ellipse(x + 3, chin - 25.6, 19, 2.8, 28)) + painted(DARK[2], line([(x - 17, chin - 28), (x - 4, chin - 29.6)]))), EDGE)
    top = [(x - 11.5, chin - 27), (x - 10, chin - 39), (x - 7, chin - 41), (x + 8, chin - 41), (x + 11, chin - 39), (x + 12.5, chin - 27), (x, chin - 25.5)]
    return out + layer("hat", shaded(painted(DARK[1], top), painted(DARK[0], [(x + 4, chin - 42), (x + 15, chin - 42), (x + 15, chin - 24), (x + 4, chin - 24)], ribbon([(x - 12, chin - 29), (x, chin - 27.8), (x + 13, chin - 29)], (1.8, 1.8, 1.8))) + painted(DARK[2], line([(x - 7, chin - 38), (x - 8, chin - 32)]))), EDGE)


def beard(x, chin, side=False):
    if side:
        shape = [(x - 10, chin - 7), (x - 5, chin - 9), (x + 3, chin - 13), (x + 4, chin - 4), (x - 1, chin + 3), (x - 7, chin + 4), (x - 10, chin), (x - 7, chin - 4)]
        return layer("beard", shaded(painted("231813", shape), painted("46342c", line([(x - 7, chin - 6), (x - 6, chin + 2)]), line([(x - 2, chin - 8), (x - 3, chin + 1)]))), EDGE)
    shape = [(x + across, y) for across, y in both_sides([(0, chin - 10), (5, chin - 9), (10.5, chin - 15), (11, chin - 6), (7, chin + 2), (0, chin + 6)], 0)]
    return layer("beard", shaded(painted("231813", shape), painted("46342c", *[line([(x + step, chin - 8), (x + step * 0.8, chin + 2)]) for step in (-7, -3, 2)]) + painted("7c3f38", [(x - 3, chin - 6), (x + 3, chin - 6), (x + 2, chin - 4.6), (x - 2, chin - 4.6)])), EDGE)


def ball(x, y, size=5.6):
    """A stone in hide, with its seam and its light."""
    return layer("ball of the bolas", shaded(painted(LEATHER[1], ellipse(x, y, size, size, 18)), painted(LEATHER[0], ellipse(x + 0.3 * size, y + 0.3 * size, 0.85 * size, 0.85 * size, 16)) + painted(LEATHER[1], ellipse(x - 0.1 * size, y - 0.1 * size, 0.72 * size, 0.72 * size, 14))
                                             + painted(LEATHER[2], ellipse(x - 0.35 * size, y - 0.38 * size, 0.28 * size, 0.24 * size, 8)) + painted(HIDE[2], *[[(x + 0.55 * size * math.sin(1.1 * a), y + a * size * 0.3)] for a in (-2, -1, 0, 1, 2)])), EDGE)


def cord(points):
    """A plaited cord along some places."""
    path = curve(points, 6) if len(points) > 2 else points
    marks = [path[number] for number in range(2, len(path) - 1, 3)]
    return layer("cord of the bolas", shaded(painted(HIDE[1], ribbon(path, [1.1] * len(path))), painted(LEATHER[1], *[[each] for each in marks])), EDGE)


def bolas(hand_at, balls, sag=0.0):
    """The bolas from a hand: a cord to each ball. `sag` bends the cords, as in a turn."""
    out = []
    for number, (x, y, size) in enumerate(balls):
        middle = ((hand_at[0] + x) / 2 + sag * (y - hand_at[1]) * 0.25, (hand_at[1] + y) / 2 - sag * (x - hand_at[0]) * 0.25)
        out += cord([hand_at, middle, (x, y)])
    for x, y, size in balls:
        out += ball(x, y, size)
    return out


def standing(x, ground, back=False):
    """The bolas hang from his right hand."""
    top, hip, chin = ground - SHOULDER_HIGH, ground - HIP_HIGH, ground - TALL + HEAD
    right = 1 if back else -1
    out = knife(x + right * 16, hip - 20, math.pi / 2 - right * 0.5) if not back else []
    for side in (-1, 1):
        out += gaucho_leg("leg", (x + side * HIPS, hip), (x + side * (HIPS + 5), ground - ANKLE), -side, 0)
    out += skin(neck(x, chin)) + coat_front(x, ground, LINEN, 4, 18, belt=None, name="shirt") + wrap(x, hip) + belt(x, hip)
    wrist = (x + right * (SHOULDERS + 12), top + 5 + UPPER_ARM + FOREARM - 6)
    held = (wrist[0] + right * 1, wrist[1] + 6.5)
    out += bolas(held, [(held[0] - 6, held[1] + CORD - 1, 5.6), (held[0] + 7, held[1] + CORD + 4, 5.6), (held[0] + right * 1, held[1] + 32, 4.6)])
    out += skin(grip("right hand", wrist, held, 0.0 if right < 0 else math.pi, back)) + shirt_arm("right arm", (x + right * (SHOULDERS + 1), top + 6), wrist, -right, over=not back)
    free = (x - right * (SHOULDERS + 11), top + 5 + UPPER_ARM + FOREARM - 4)
    out += skin(hand("left hand", free, thumb=0 if back else right)) + shirt_arm("left arm", (x - right * (SHOULDERS + 1), top + 6), free, right, over=not back)
    out += poncho(x, top, back)
    if back:
        out += knife(x - 9, hip - 20, 0.55)
        return out + skin(head_front(x, chin, True)) + hat(x, chin, back=True)
    return out + skin(head_front(x, chin)) + beard(x, chin) + hat(x, chin)


def profile(x, ground):
    top, hip, chin = ground - SHOULDER_HIGH, ground - HIP_HIGH, ground - TALL + HEAD
    far = (x - 24, top + 52)
    held = (far[0] - 1, far[1] + 6.5)
    out = bolas(held, [(held[0] - 7, held[1] + CORD, 5.6), (held[0] + 5, held[1] + CORD + 5, 5.6), (held[0] - 1, held[1] + 32, 4.6)])
    out += skin(grip("right hand", far, held, math.pi, True)) + shirt_arm("right arm", (x + 1, top + 6), far, -1)
    for across in (4, 0):
        out += gaucho_leg("leg", (x + across, hip), (x + across + 1, ground - ANKLE), 1, -1)
    out += skin(neck(x + 0.5, chin)) + coat_side(x, top, hip, LINEN, 4, belt=None, name="shirt") + wrap(x, hip, True) + belt(x, hip, True) + knife(x + 6, hip - 22, 0.9)
    free = (x - 7, top + 5 + UPPER_ARM + FOREARM - 6)
    out += skin(hand("left hand", free, 1.72)) + shirt_arm("left arm", (x + 0.5, top + 6), free, -1) + poncho(x, top, side=True)
    return out + skin(head_side(x + 0.5, chin)) + beard(x + 0.5, chin, True) + hat(x + 0.5, chin, side=True)


def orbit(middle, wide, high, angle):
    return middle[0] + wide * math.cos(angle), middle[1] + high * math.sin(angle)


def ready(x, ground):
    """The bolas turn over his head."""
    hip, top = ground - HIP_HIGH + 7, ground - SHOULDER_HIGH + 8
    chin = top - ((TALL - HEAD) - SHOULDER_HIGH)
    far = (x + 12, top - 47)
    held = (far[0] - 1, far[1] - 11)
    wide, high, now = 84.0, 25.0, 2.50
    light = []
    # the balls come round from behind him, and the light shows the way behind each one
    for start in (0.0, 0.62):
        path = [orbit(held, wide - 6 * (start > 0), high - 2 * (start > 0), now + start - 0.07 * step) for step in range(40)]
        light.append(ribbon(path, [4.4 * (1 - step / 40) ** 0.8 + 0.2 for step in range(40)]))
    out = ["new-layer way of the bolas", "tool-opacity 120", "ink-alpha-compositing"] + painted("fbf3dc", *light) + ["tool-opacity 255", "ink-simple"]
    out += gaucho_leg("rear leg", (x + 4, hip), (x + 31, ground - ANKLE), 1, -1) + gaucho_leg("lead leg", (x - 2, hip), (x - 27, ground - ANKLE), 1, -1)
    out += shirt_arm("right arm", (x + 5, top + 5), far, 1, (x + 27, top - 15))
    first, second = orbit(held, wide, high, now), orbit(held, wide - 6, high - 2, now + 0.62)
    out += bolas(held, [(first[0], first[1], 5.8), (second[0], second[1], 5.8)], -0.18)
    out += skin(hand("right hand", far, -math.pi / 2 - 0.1, -1))
    out += skin(neck(x + 0.5, chin)) + coat_side(x, top, hip, LINEN, 4, belt=None, name="shirt") + wrap(x, hip, True) + belt(x, hip, True) + knife(x + 6, hip - 22, 0.9)
    near = (x - 46, top + 22)
    out += skin(hand("left hand", near, math.pi - 0.15, -1)) + shirt_arm("left arm", (x - 1, top + 6), near, -1) + poncho(x, top, side=True, swing=5)
    return out + skin(head_side(x - 1, chin)) + beard(x - 1, chin, True) + hat(x - 1, chin, side=True)


def dressed():
    return page("bolaman", standing, profile, ready, 800, (84, 262, 436, 648), 320)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    written(sys.argv[1], dressed())

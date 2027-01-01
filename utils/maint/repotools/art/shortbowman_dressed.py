# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the shortbowman: shortbowman_dressed.py <out.macro>

He is an archer of the steppe in the time of the Mongols. He has a long coat that closes at his right side, a sash, a hat with
fur, and boots with points that go up. His bow is short. It has horn and sinew on its wood, and its ends curl forward.
"""

import math
import sys

from duelist_figure import ANKLE, EDGE, FOREARM, HEAD, HIP_HIGH, HIPS, SHOULDER_HIGH, SHOULDERS, TALL, UPPER_ARM, grip, hand, head_front, head_side, neck
from hero_parts import LEATHER, arm, arrow, bow, coat_front, coat_side, leg, page, sheaf, tan
from macro_layers import both_sides, curve, ellipse, layer, line, painted, ribbon, shaded, written

TEAL = ("123c42", "1f6066", "3f9096")
GOLD = ("94661a", "d69a34", "f6d078")
SASH = ("8a3410", "d0601e", "f09a4a")
FUR = ("3a2618", "6a4830", "a07a54")
DARK = ("17161c", "2e2b34", "545060")
HORN = ("2a1c14", "6a3c1e", "d8b070")
LIMB, ARROW = 0.325 * TALL, 0.42 * TALL
SKIN = ("8f5c3a", "c58c5e", "e6b988", "5a3422", ("14110f", "34302c"))
FEATHER = ("3c3632", "8a7a68")


def skin(lines):
    return tan(lines, *SKIN)


def hat(x, chin, side=False, back=False):
    """A hat with a pointed top and a wide band of fur. A red tail hangs at its back."""
    # the eyes are free below the fur
    chin -= 5
    out = []
    if side or back:
        tail = curve([(x + (9 if side else 0), chin - 30), (x + (19 if side else 3), chin - 18), (x + (17 if side else -2), chin + 2), (x + (20 if side else 2), chin + 12)], 4)
        out += layer("tail of the hat", painted(SASH[1], ribbon(tail, (1.6, 2.6, 2.2, 0.6) if len(tail) == 4 else [1.6 + 1.2 * math.sin(math.pi * step / len(tail)) for step in range(len(tail))])), EDGE)
    top = curve([(x - 12, chin - 29), (x - 8, chin - 40), (x - 1, chin - 50), (x + 2, chin - 50), (x + 9, chin - 40), (x + 13, chin - 29)], 4)
    out += layer("top of the hat", shaded(painted(TEAL[1], top), painted(TEAL[0], [(x + 2, chin - 52), (x + 15, chin - 38), (x + 15, chin - 27), (x + 4, chin - 27)]) + painted(GOLD[1], line([(x - 5, chin - 30), (x, chin - 47)]), line([(x + 6, chin - 30), (x + 1, chin - 47)]))), EDGE)
    out += layer("button of the hat", painted(SASH[2], ellipse(x + 0.5, chin - 52, 2.4, 2.4, 10)), EDGE)
    band = []
    for step in range(25):
        a = step * 2 * math.pi / 24
        rough = 1.0 + 0.06 * (step % 2)
        band.append((x + 0.5 + 17.5 * rough * math.cos(a), chin - 26 + 6.6 * rough * math.sin(a)))
    tufts = [line([(x + step, chin - 30 + abs(step) * 0.1), (x + step * 1.1, chin - 23)]) for step in range(-14, 16, 4)]
    return out + layer("fur of the hat", shaded(painted(FUR[1], band), painted(FUR[0], [(x + 5, chin - 34), (x + 21, chin - 34), (x + 21, chin - 17), (x + 3, chin - 17)], *[[(px + 1, py) for px, py in each] for each in tufts]) + painted(FUR[2], *tufts[:5])), EDGE)


def moustache(x, chin, side=False):
    if side:
        return painted("14110f", ribbon(curve([(x - 8, chin - 8), (x - 9, chin - 5), (x - 8, chin + 1)], 3), [0.9] * 7), [(x - 9, chin - 3), (x - 6, chin - 2), (x - 8, chin + 2)])
    return painted("14110f", ribbon(curve([(x - 7, chin - 3), (x - 4, chin - 8), (x, chin - 9), (x + 4, chin - 8), (x + 7, chin - 3)], 3), [0.5, 0.8, 1.0, 1.1, 1.2, 1.2, 1.2, 1.2, 1.1, 1.0, 0.8, 0.6, 0.5]), [(x - 2, chin - 3), (x + 2, chin - 3), (x, chin + 2)])


def trim(x, top, hip):
    """The edge of the coat, which goes over his chest to his right arm."""
    path = [(x + 2, top - 6), (x - 3, top + 6), (x - 12, top + 13), (x - 17, top + 18)]
    return painted(GOLD[1], ribbon(curve(path, 4), [2.1] * 13)) + painted(GOLD[2], line(curve(path, 4))) + painted(TEAL[2], *[[(x + across, top + down), (x + across + 2, top + down + 2), (x + across, top + down + 4), (x + across - 2, top + down + 2)] for across, down in ((8, 14), (0, 24), (10, 32), (-9, 30))])


def sash(x, hip, side=False):
    half = 12 if side else 17.5
    lines = painted(SASH[0], line([(x - half, hip - 11), (x + half, hip - 9)]), line([(x - half, hip - 14), (x + half, hip - 15)])) + painted(SASH[2], line([(x - half + 2, hip - 16), (x + 2, hip - 15)]))
    return layer("sash", shaded(painted(SASH[1], [(x - half, hip - 18), (x + half, hip - 18), (x + half + 0.5, hip - 7), (x - half - 0.5, hip - 7)]), lines), EDGE)


def quiver(x, y, lean=0.0):
    """A box of leather with arrows, whose feathers are up."""
    def at(across, down):
        return x + across - lean * down, y + down

    out = sheaf(x + 2 + lean * 24, y - 24, math.pi / 2 + lean, 5, 30, FEATHER, 2.6)
    shape = [at(-9, -4), at(9, -4), at(7, 36), at(-7, 36)]
    lines = painted(LEATHER[0], [at(2, -5), at(11, -5), at(9, 38), at(2, 38)]) + painted(GOLD[1], ribbon([at(-9, 0), at(9, 0)], (1.2, 1.2)), ribbon([at(-8, 31), at(8, 31)], (1.2, 1.2)), ellipse(*at(0, 15), 3, 3, 12))
    return out + layer("quiver", shaded(painted(LEATHER[1], shape), lines), EDGE)


def boots(name, hip, ankle, way, toe):
    return leg(name, hip, ankle, way, toe, upper=DARK, lower=DARK, shoe=LEATHER, boot=0.72)


def standing(x, ground, back=False):
    top, hip, chin = ground - SHOULDER_HIGH, ground - HIP_HIGH, ground - TALL + HEAD
    left = -1 if back else 1
    out = []
    for side in (-1, 1):
        out += boots("leg", (x + side * HIPS, hip), (x + side * (HIPS + 5), ground - ANKLE), -side, 0)
    out += skin(neck(x, chin)) + coat_front(x, ground, TEAL, 46, 27, belt=None, inside=[] if back else trim(x, top, hip), name="long coat")
    out += painted(GOLD[1], ribbon([(x - 26, hip + 43), (x, hip + 45.5), (x + 26, hip + 43)], (1.5, 1.5, 1.5)))
    out += sash(x, hip) + quiver(x - left * 20, hip - 4, left * 0.16)
    hold = (x + left * 58, ground - 124)
    wrist = (x + left * 52, ground - 120)
    stave, string, _ = bow(hold, 0.0 if left > 0 else math.pi, 0.0, LIMB, HORN, 0.95, 2.7)
    # from the front, the string is nearer to us than the forearm
    out += string + stave if back else stave
    out += arm("left arm", (x + left * (SHOULDERS + 1), top + 6), wrist, left, upper=TEAL, trim=GOLD[1], over=not back) + skin(grip("left hand", wrist, hold, -math.pi / 2, not back))
    out += [] if back else string
    free = (x - left * (SHOULDERS + 11), top + 5 + UPPER_ARM + FOREARM - 4)
    out += skin(hand("right hand", free, thumb=0 if back else -left)) + arm("right arm", (x - left * (SHOULDERS + 1), top + 6), free, left, upper=TEAL, trim=GOLD[1], over=not back)
    return out + skin(head_front(x, chin, back)) + ([] if back else moustache(x, chin)) + hat(x, chin, back=back)


def profile(x, ground):
    top, hip, chin = ground - SHOULDER_HIGH, ground - HIP_HIGH, ground - TALL + HEAD
    out = []
    for across in (4, 0):
        out += boots("leg", (x + across, hip), (x + across + 1, ground - ANKLE), 1, -1)
    out += skin(neck(x + 0.5, chin)) + coat_side(x, top, hip, TEAL, 46, belt=None, name="long coat") + sash(x, hip, True)
    out += layer("case of the bow", shaded(painted(LEATHER[1], [(x - 3, hip - 8), (x + 8, hip - 10), (x + 21, hip + 22), (x + 17, hip + 34), (x + 8, hip + 30)]), painted(GOLD[1], ribbon([(x - 2, hip - 4), (x + 10, hip - 7)], (1.2, 1.2)), ellipse(x + 10, hip + 12, 3, 3, 12)) + painted(LEATHER[0], [(x + 9, hip - 10), (x + 23, hip + 22), (x + 19, hip + 36), (x + 14, hip + 20)])), EDGE)
    hold, wrist = (x - 30, ground - 101), (x - 24, ground - 106)
    stave, string, _ = bow(hold, math.pi, 0.0, LIMB, HORN, 0.95, 2.7)
    out += string + stave + arm("left arm", (x + 0.5, top + 6), wrist, -1, upper=TEAL, trim=GOLD[1]) + skin(grip("left hand", wrist, hold, -math.pi / 2, False))
    return out + skin(head_side(x + 0.5, chin)) + moustache(x + 0.5, chin, True) + hat(x + 0.5, chin, side=True)


def ready(x, ground):
    """The string is back at his ear, and the bow makes a deep curve."""
    hip, top = ground - HIP_HIGH + 9, ground - SHOULDER_HIGH + 10
    chin = top - ((TALL - HEAD) - SHOULDER_HIGH)
    angle, draw = math.pi + 0.24, 62
    near_shoulder, far_shoulder = (x - 4, top + 6), (x + 6, top + 6)
    # the string hand is at the right side of his jaw, and his head is before it
    nock = (x - 10, chin - 2)
    hold = (nock[0] + draw * math.cos(angle), nock[1] + draw * math.sin(angle))
    stave, string, nock = bow(hold, angle, draw, LIMB, HORN, 0.95, 2.7)
    far, elbow = (nock[0] + 8, nock[1] + 3), (x + 34, top + 1)
    out = boots("rear leg", (x + 4, hip), (x + 33, ground - ANKLE), 1, -1) + boots("lead leg", (x - 2, hip), (x - 28, ground - ANKLE), 1, -1)
    out += quiver(x + 15, hip - 4, -0.4)
    out += arm("right arm", far_shoulder, far, 1, elbow, upper=TEAL, trim=GOLD[1])
    out += string + arrow(nock, angle, ARROW, FEATHER) + skin(grip("right hand", far, (nock[0] + 1.5, nock[1]), -math.pi / 2, True))
    out += skin(neck(x + 0.5, chin)) + coat_side(x, top, hip, TEAL, 44, belt=None, name="long coat") + sash(x, hip, True)
    out += skin(head_side(x - 1, chin)) + moustache(x - 1, chin, True) + hat(x - 1, chin, side=True)
    wrist = (hold[0] + 6.3, hold[1] + 1.8)
    return out + stave + arm("left arm", near_shoulder, wrist, -1, upper=TEAL, trim=GOLD[1]) + skin(grip("left hand", wrist, hold, angle + math.pi / 2, False))


def dressed():
    return page("shortbowman", standing, profile, ready)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    written(sys.argv[1], dressed())

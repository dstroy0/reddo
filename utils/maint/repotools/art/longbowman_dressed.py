# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the longbowman: longbowman_dressed.py <out.macro>

He is an archer of England in the year 1415. He has a jack of thick linen with a red cross, and a red hood. He has an open
helmet, hose, and a guard of leather on his left arm. His bow of yew is as tall as he is. His arrows are through his belt.
"""

import math
import sys

import duelist_figure as figure
from duelist_figure import ANKLE, EDGE, FOREARM, HEAD, HIP_HIGH, HIPS, SHOULDER_HIGH, SHOULDERS, TALL, UPPER_ARM, grip, hand, head_front, head_side, neck
from hero_parts import BRASS, IRON, LEATHER, arm, arrow, bow, coat_front, coat_side, leg, page, sheaf
from macro_layers import both_sides, curve, ellipse, layer, line, painted, ribbon, shaded, written

LINEN = ("a3967a", "d8ccb0", "f4ecd8")
RED = ("641418", "a82428", "d84c44")
HOSE = ("2a3a2c", "456046", "6c8a68")
YEW = ("7a3e1a", "b8692e", "f0cf8a")
LIMB, ARROW = 0.53 * TALL, 0.47 * TALL


def quilt(x, top, hip, half, cross):
    """The seams of the jack, and the cross of Saint George on it."""
    lines = painted(LINEN[0], *[line([(x + step, top + 2), (x + step * 0.86, hip - 8)]) for step in range(-half, half + 1, 5)])
    if cross:
        lines += painted(RED[1], [(x - 3, top + 4), (x + 3, top + 4), (x + 3, top + 40), (x - 3, top + 40)], [(x - 13, top + 14), (x + 13, top + 14), (x + 13, top + 20), (x - 13, top + 20)])
        lines += painted(RED[0], [(x + 1, top + 4), (x + 3, top + 4), (x + 3, top + 40), (x + 1, top + 40)], [(x + 3, top + 18), (x + 13, top + 18), (x + 13, top + 20), (x + 3, top + 20)])
    return lines


def hood(x, chin, side=False):
    """The red hood, which lies round the neck and on the shoulders."""
    top = chin + 2
    if side:
        shape = curve([(x - 8, top - 3), (x - 15, top + 7), (x - 14, top + 15), (x - 2, top + 18), (x + 13, top + 15), (x + 16, top + 5), (x + 10, top - 5), (x, top - 1)], 4)
    else:
        shape = [(x + across, y) for across, y in both_sides(curve([(0, top + 1), (8, top - 5), (14, top + 3), (22, top + 12), (20, top + 17), (10, top + 20), (0, top + 22)], 4), 0)]
    lines = painted(RED[0], [(x + 4, top - 6), (x + 24, top), (x + 24, top + 24), (x + 5, top + 24)], *[line([(x + step * 0.4, top + 1), (x + step, top + 17)]) for step in (-12, -5)]) + painted(RED[2], line([(x - 12, top + 6), (x - 7, top + 1)]))
    return layer("hood", shaded(painted(RED[1], shape), lines), EDGE)


def helmet(x, chin, back=False, side=False):
    """A light open helmet with a rim that goes down at the neck."""
    if side:
        shape = curve([(x - 12, chin - 21), (x - 11, chin - 30), (x - 3, chin - 38), (x + 7, chin - 37), (x + 14, chin - 29), (x + 15, chin - 18), (x + 19, chin - 9), (x + 11, chin - 11), (x + 6, chin - 19), (x - 3, chin - 22)], 4)
    elif back:
        shape = [(x + across, y) for across, y in both_sides(curve([(0, chin - 39), (8, chin - 37), (14, chin - 29), (15, chin - 17), (17, chin - 7), (8, chin - 5), (0, chin - 4)], 4), 0)]
    else:
        shape = [(x + across, y) for across, y in both_sides(curve([(0, chin - 39), (8, chin - 37), (14, chin - 29), (15.5, chin - 18), (13, chin - 10), (11.5, chin - 17), (8, chin - 23), (0, chin - 24)], 4), 0)]
    lines = painted(IRON[0], [(x + 3, chin - 40), (x + 20, chin - 32), (x + 22, chin - 3), (x + 7, chin - 3), (x + 9, chin - 24)]) + painted(IRON[2], line(curve([(x - 9, chin - 26), (x - 7, chin - 33), (x - 1, chin - 36)], 4)))
    lines += painted(BRASS[1], *[[(x + step, chin - 24 + 0.05 * step * step)] for step in (-10, -5, 0, 5, 10)]) if not back else []
    return layer("helmet", shaded(painted(IRON[1], shape), lines), EDGE)


def buckler(x, y):
    """The small round shield at his hip."""
    lines = painted(IRON[0], ellipse(x + 2, y + 2, 9, 9, 22)) + painted(IRON[1], ellipse(x, y, 8.6, 8.6, 22)) + painted(IRON[2], ellipse(x - 1, y - 1, 4.4, 4.4, 16)) + painted(IRON[0], ellipse(x + 0.6, y + 0.6, 3.4, 3.4, 14))
    return layer("buckler", shaded(painted(IRON[0], ellipse(x, y, 11, 11, 26)), lines + painted(BRASS[1], *[[(x + 9.4 * math.cos(a), y + 9.4 * math.sin(a))] for a in (step * math.pi / 4 for step in range(8))])), EDGE)


def dagger(x, y, angle):
    def at(along, aside):
        return x + along * math.cos(angle) - aside * math.sin(angle), y + along * math.sin(angle) + aside * math.cos(angle)

    return layer("dagger", painted(LEATHER[0], [at(0, -2.4), at(26, -1.2), at(28, 0), at(26, 1.2), at(0, 2.4)]) + painted(LEATHER[1], [at(-11, -1.6), at(-1, -1.3), at(-1, 1.3), at(-11, 1.6)], ellipse(*at(-1, -2), 2, 2, 8), ellipse(*at(-1, 2), 2, 2, 8)), EDGE)


def standing(x, ground, back=False):
    """The archer at rest. The foot of his bow is on the ground beside him, in his left hand."""
    top, hip, chin = ground - SHOULDER_HIGH, ground - HIP_HIGH, ground - TALL + HEAD
    left = -1 if back else 1
    out = []
    for side in (-1, 1):
        out += leg("leg", (x + side * HIPS, hip), (x + side * (HIPS + 4), ground - ANKLE), -side, 0, upper=HOSE, lower=HOSE, boot=0.34)
    behind = sheaf(x - left * 22, hip - 26, math.pi / 2 + left * 0.16, 5, 60)
    out += [] if back else behind
    out += neck(x, chin) + coat_front(x, ground, LINEN, 24, 23, inside=quilt(x, top, hip, 20, True), name="jack")
    out += behind if back else dagger(x - 9, hip - 4, math.pi / 2 - 0.12)
    out += buckler(x + left * 20, hip + 4)
    hold, wrist = (x + left * 58, ground - 141), (x + left * 52, ground - 136)
    # the string is to him, and the belly of the bow is thus nearer to him than its back
    stave, string, _ = bow((hold[0], ground - 2 - LIMB), 0.0 if left > 0 else math.pi, 0.0, LIMB, YEW)
    # from the front, the string is nearer to us than the forearm
    out += string + stave if back else stave
    out += arm("left arm", (x + left * (SHOULDERS + 1), top + 6), wrist, left, upper=LINEN, guard=LEATHER, over=not back) + grip("left hand", wrist, hold, -math.pi / 2, back is False)
    out += [] if back else string
    free = (x - left * (SHOULDERS + 9), top + 5 + UPPER_ARM + FOREARM - 3.2)
    out += hand("right hand", free, thumb=0 if back else -left) + arm("right arm", (x - left * (SHOULDERS + 1), top + 6), free, left, upper=LINEN, trim=RED[1], over=not back)
    out += head_front(x, chin, back) + hood(x, chin) + helmet(x, chin, back)
    return out


def profile(x, ground):
    top, hip, chin = ground - SHOULDER_HIGH, ground - HIP_HIGH, ground - TALL + HEAD
    out = []
    for across in (4, 0):
        out += leg("leg", (x + across, hip), (x + across + 1, ground - ANKLE), 1, -1, upper=HOSE, lower=HOSE, boot=0.34)
    out += neck(x + 0.5, chin) + coat_side(x, top, hip, LINEN, 24, inside=painted(LINEN[0], *[line([(x + step, top + 2), (x + step * 0.9, hip - 10)]) for step in (-9, -4, 1, 6)]), name="jack")
    out += buckler(x + 3, hip + 4)
    hold, wrist = (x - 44, ground - 137), (x - 37, ground - 132)
    stave, string, _ = bow((hold[0], ground - 2 - LIMB), math.pi, 0.0, LIMB, YEW)
    out += string + stave + arm("left arm", (x + 0.5, top + 6), wrist, -1, upper=LINEN, guard=LEATHER) + grip("left hand", wrist, hold, -math.pi / 2, False)
    return out + head_side(x + 0.5, chin) + hood(x, chin, True) + helmet(x + 0.5, chin, side=True)


def ready(x, ground):
    """The full draw. The bow is in his left hand, which is nearer to us, and the string is at his cheek."""
    hip, top = ground - HIP_HIGH + 4, ground - SHOULDER_HIGH + 5
    chin = top - ((TALL - HEAD) - SHOULDER_HIGH)
    angle = math.pi + 0.10
    near_shoulder, far_shoulder = (x - 4, top + 6), (x + 6, top + 6)
    # the string hand is below the right side of his jaw, and his head is before it
    nock = (x - 11, chin - 1)
    draw = 65
    hold = (nock[0] + draw * math.cos(angle), nock[1] + draw * math.sin(angle))
    stave, string, nock = bow(hold, angle, draw, LIMB, YEW)
    far = (nock[0] + 8, nock[1] + 2)
    elbow = (x + 34, top - 1)
    out = leg("rear leg", (x + 4, hip), (x + 27, ground - ANKLE), 1, -1, upper=HOSE, lower=HOSE, boot=0.34)
    out += leg("lead leg", (x - 2, hip), (x - 24, ground - ANKLE), 1, -1, upper=HOSE, lower=HOSE, boot=0.34)
    out += sheaf(x + 13, hip - 24, math.pi / 2 - 0.35, 5, 58)
    out += arm("right arm", far_shoulder, far, 1, elbow, upper=LINEN, trim=RED[1])
    out += string + arrow(nock, angle, ARROW) + grip("right hand", far, (nock[0] + 1.5, nock[1]), -math.pi / 2, True)
    out += neck(x + 0.5, chin) + coat_side(x, top, hip, LINEN, 24, inside=painted(LINEN[0], *[line([(x + step, top + 2), (x + step * 0.9, hip - 10)]) for step in (-9, -4, 1, 6)]), name="jack")
    out += buckler(x + 4, hip + 4) + head_side(x - 1, chin) + hood(x, chin, True) + helmet(x - 1, chin, side=True)
    wrist = (hold[0] + 6.5, hold[1] + 1)
    return out + stave + arm("left arm", near_shoulder, wrist, -1, upper=LINEN, guard=LEATHER) + grip("left hand", wrist, hold, angle - math.pi / 2 + math.pi, False)


def dressed():
    return page("longbowman", standing, profile, ready, high=324)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    written(sys.argv[1], dressed())

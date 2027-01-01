# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the familiar of the hemomancer, a bat of blood, or that of its shot.

    hemomancer_bat.py bat <out.macro>
    hemomancer_bat.py shot <out.macro>

The circle, the shadow, the light of the spawn and the times are those of the raven. The bat looks to the right, as
each familiar does.
"""

import math
import os
import sys

from blood_burst import OUTLINE, blob, grown
from hemomancer_parts import BLOOD, BLOOD_DARK, BLOOD_LIGHT, BLOOD_WET
from hemomancer_portrait import ROOT
from macro_layers import (curve, drop, ellipse, frames_of, line, moved, painted, recolored, ribbon, written)

TURN = 2 * math.pi
RAVEN = frames_of(os.path.join(ROOT, "examples", "art", "familiars", "stormcaller_raven.macro"))
COLORS = {"938b43": BLOOD, "fff060": BLOOD_LIGHT, "fff9bf": BLOOD_WET, "99903a": "a01824", "0a0a18": "0a0a18"}
BONE, EYE, EYE_LIGHT = "ddd4bc", "ffd0a0", "fff6e0"
SKIN = "4e0812"

# the size of the bat and its turn in the spawn
SPAWN = {3: (0.16, 2.4), 4: (0.36, 1.3), 5: (0.58, 0.55), 6: (0.78, 0.2), 7: (0.9, 0.0), 8: (1.04, 0.0), 9: (1.0, 0.0)}
# the height of the wings, from -1 to 1, and the open mouth, in the frames of the shot
SHOT = {21: (0.3, 0.0), 22: (0.6, 0.3), 23: (1.0, 0.6), 24: (0.9, 1.0), 25: (-0.3, 1.0), 26: (-0.9, 0.8), 27: (-0.6, 0.4),
        28: (-0.1, 0.1), 29: (0.3, 0.0)}


def wing(side, lift, t):
    """One wing. `side` is -1 for the left wing and 1 for the right one."""
    reach = 1.0 - 0.14 * max(lift, 0)

    def ray(start, angle, long):
        return start[0] + side * long * math.cos(angle), start[1] - long * math.sin(angle)

    shoulder = (64 + side * 6, 57)
    elbow = ray(shoulder, 0.35 + 0.75 * lift, 15 * reach)
    wrist = ray(elbow, 0.55 + 0.95 * lift, 15 * reach)
    tip = ray(wrist, -0.35 + 1.05 * lift, 27 * reach)
    second = ray(wrist, -1.05 + 0.9 * lift, 27 * reach)
    third = ray(wrist, -1.75 + 0.7 * lift, 24 * reach)
    hip = (64 + side * 5, 72)

    def web(a, b, depth):
        """The edge of the skin between two fingers, which goes in."""
        return curve([a, ((a[0] + b[0]) / 2 + (wrist[0] - (a[0] + b[0]) / 2) * depth,
                          (a[1] + b[1]) / 2 + (wrist[1] - (a[1] + b[1]) / 2) * depth), b], 5)

    edge = web(tip, second, 0.30) + web(second, third, 0.30) + web(third, hip, 0.18)
    shape = [shoulder, elbow, wrist] + edge
    far = side < 0
    out = painted(OUTLINE, grown(shape, 1.7)) + painted(SKIN if far else BLOOD, shape)
    # the skin is darker near the body, and light comes through it at the edge
    out += painted(BLOOD_DARK if far else SKIN, [shoulder, elbow, ((elbow[0] + third[0]) / 2, (elbow[1] + third[1]) / 2), hip])
    for end, long in ((second, 0.9), (third, 0.9)):
        middle = (wrist[0] + (end[0] - wrist[0]) * long, wrist[1] + (end[1] - wrist[1]) * long)
        out += painted(OUTLINE, ribbon([wrist, middle], (1.5, 0.6)))
    bones = [ribbon([shoulder, elbow], (2.6, 2.0)), ribbon([elbow, wrist], (2.0, 1.6)), ribbon([wrist, tip], (1.5, 0.5)),
             ribbon([wrist, second], (0.9, 0.3)), ribbon([wrist, third], (0.9, 0.3))]
    out += painted(BLOOD if far else BLOOD_LIGHT, *bones)
    out += painted(BLOOD_WET, line([(shoulder[0], shoulder[1] - 1), (elbow[0], elbow[1] - 1)]), line([(elbow[0], elbow[1] - 1), (wrist[0], wrist[1] - 1)]))
    claw = [(wrist[0] - 1, wrist[1]), (wrist[0] + side * 1, wrist[1] - 6), (wrist[0] + 2, wrist[1])]
    out += painted(OUTLINE, grown(claw, 1.0)) + painted(BONE, claw)
    # blood drops from the ends of the fingers
    for at, end in enumerate((second, third)):
        part = (t + 0.37 * at + (0.2 if far else 0.0)) % 1.0
        out += painted(BLOOD_LIGHT, drop(end[0], end[1] + 2 + 16 * part * part, 1.7 * (1 - 0.5 * part)))
    return out


def body(t, mouth):
    shape = curve([(58, 50), (55, 60), (56, 70), (60, 78), (64, 83), (68, 78), (72, 70), (73, 60), (70, 50)], 5)
    out = painted(OUTLINE, grown(shape, 1.6)) + painted(BLOOD, shape)
    out += painted(BLOOD_DARK, curve([(57, 58), (57, 70), (61, 78), (64, 82), (66, 78), (62, 70), (61, 60)], 5))
    out += painted(BLOOD_LIGHT, curve([(66, 56), (69, 62), (68, 70), (65, 75), (64, 66)], 5))
    out += painted(BLOOD_WET, ellipse(68, 60, 1.4, 3, 10))
    for x in (60, 68):
        out += painted(OUTLINE, line([(x, 79), (x - 1, 86)]), line([(x, 79), (x + 2, 86)])) + painted(BONE, [(x - 1, 86)], [(x + 2, 86)], [(x, 84)])
    return out + head(mouth, t)


def head(mouth, t):
    """The head, with its nose to the right."""
    ears = [[(58, 40), (53, 22), (66, 34)], [(68, 34), (78, 19), (78, 39)]]
    inside = [[(59, 38), (55, 26), (63, 35)], [(71, 34), (77, 23), (76, 37)]]
    skull = curve([(56, 46), (57, 38), (64, 33), (73, 33), (80, 37), (84, 43), (83, 48), (78, 52), (70, 56), (61, 54), (56, 46)], 5)
    out = []
    for ear, deep in zip(ears, inside):
        out += painted(OUTLINE, grown(ear, 1.7)) + painted(BLOOD, ear) + painted(BLOOD_DARK, deep)
    jaw = [(70, 52), (78, 51), (82, 50 + 2 * mouth), (80, 54 + 7 * mouth), (74, 57 + 6 * mouth), (67, 56)]
    out += painted(OUTLINE, grown(jaw, 1.5), grown(skull, 1.7)) + painted(BLOOD, jaw, skull)
    out += painted(BLOOD_LIGHT, curve([(60, 43), (64, 36), (73, 35), (79, 39), (81, 43), (74, 44), (66, 47), (61, 48)], 5))
    out += painted(BLOOD_WET, ellipse(66, 38, 3, 1.4, 10))
    if mouth > 0.05:
        out += painted("140104", [(69, 51), (83, 48), (81, 50 + 5 * mouth), (74, 53 + 5 * mouth)])
    else:
        out += painted(OUTLINE, line([(69, 53), (76, 52), (82, 49)]))
    out += painted(BONE, [(73, 51), (76, 51), (74.5, 56)], [(79, 50), (82, 49), (81, 54)])
    out += painted(OUTLINE, [(82, 42), (85, 43), (84, 46), (82, 45)])
    # the eyes: two lights that go down to the nose, under a heavy brow
    for eye, brow, light in (([(60, 40), (69, 44), (67, 46), (62, 45)], [(58, 38), (69, 42), (69, 44), (59, 41)], (65, 44)),
                             ([(80, 39), (73, 44), (75, 46), (79, 44)], [(81, 36), (72, 42), (73, 44), (81, 39)], (77, 43))):
        out += painted(OUTLINE, grown(eye, 1.1) if eye[0][0] < 70 else grown(eye, 0.9)) + painted(EYE, eye)
        out += painted(EYE_LIGHT, [light]) + painted(OUTLINE, brow)
    return out


def bat(t, lift, mouth=0.0):
    bob = -2.5 * math.sin(TURN * t - 1.0) if mouth == 0 else -2 * lift
    lines = wing(-1, lift, t) + wing(1, lift, t) + body(t, mouth)
    return moved(lines, lambda x, y: (x, y + bob))


def sized(lines, scale, turn):
    """The bat at another size, with a turn round its middle."""
    def move(x, y):
        across, down = (x - 64) * scale, (y - 58) * scale
        return 64 + across * math.cos(turn) - down * math.sin(turn), 62 + across * math.sin(turn) + down * math.cos(turn)
    return moved(lines, move)


def spit(frame):
    """Blood at the mouth in the frames of the shot."""
    x, y = 88, 54
    if frame in (22, 23):
        size = (frame - 21) * 2.0
        out = painted(BLOOD_LIGHT, *[ellipse(x + 13 * math.cos(angle) / (frame - 21), y + 11 * math.sin(angle) / (frame - 21), 1.4, 1.4, 8)
                                     for angle in (-0.9, 0.0, 0.9, 1.9)])
        return out + painted(BLOOD_WET, ellipse(x, y, size, size, 12))
    if frame in (24, 25, 26, 27):
        power = {24: 0.7, 25: 1.0, 26: 0.65, 27: 0.3}[frame]
        rays = []
        for angle, long in ((-1.15, 17), (-0.55, 22), (0.0, 28), (0.55, 22), (1.15, 17), (2.4, 9), (-2.4, 9)):
            rays.append([(x - 2 * math.sin(angle) * power, y + 2 * math.cos(angle) * power), (x + long * power * math.cos(angle), y + long * power * math.sin(angle)),
                         (x + 2 * math.sin(angle) * power, y - 2 * math.cos(angle) * power)])
        out = painted(OUTLINE, *[grown(ray, -1.2) for ray in rays]) + painted(BLOOD_LIGHT, *rays)
        return out + painted(BLOOD_WET, ellipse(x, y, 6.5 * power, 6.5 * power, 16)) + painted(EYE_LIGHT, ellipse(x, y, 3.4 * power, 3.4 * power, 12))
    return []


def bat_macro():
    lines = ["; hemomancer_bat: drawn by rpx"]
    there = set()
    for at, frame in enumerate(RAVEN):
        number = at + 1
        lines += ["new-empty-frame"] if at else []
        for name, old in frame:
            if name == "":
                lines += [each for each in old if each and not each.startswith(";")]
                continue
            tags = [each for each in old if each.startswith("new-tag")]
            old = [each for each in old if not each.startswith("new-tag")]
            if name == "body":
                strokes = []
                if number in SPAWN:
                    size, turn = SPAWN[number]
                    strokes = sized(bat(number / 8, 0.8 * math.sin(TURN * number / 5)), size, turn)
                elif 10 <= number <= 20:
                    strokes = bat((number - 13) / 8, math.cos(TURN * (number - 13) / 8))
                elif number in SHOT:
                    strokes = bat((number - 13) / 8, *SHOT[number]) + spit(number)
                new = ["ink-simple", "tool-opacity 255"] + strokes
            elif name == "light" and number > 20:
                new = []
            else:
                new = recolored(old, COLORS)
            lines += [("select-layer " if name in there else "new-layer ") + name] + new + (["foreground-color " + BLOOD_LIGHT] + tags if tags else [])
            there.add(name)
    return lines


def shot_macro():
    lines = ["; hemomancer_bat_shot: drawn by rpx", "new-sprite 48 48", "contour"]
    for frame in range(6):
        t = frame / 6
        lines += ["new-empty-frame", "frame-duration 60", "select-layer body"] if frame else ["frame-duration 60", "new-layer body"]
        tail = [(6 + 4 * step, 24 + 2.6 * (1 - step / 7) * math.sin(TURN * (t + step / 5))) for step in range(8)]
        ball = blob(33, 24, 7.2, TURN * t, 0.08)
        lines += painted(OUTLINE, ribbon(tail, (1.8, 7.0)), grown(ball, 1.5)) + painted(BLOOD, ribbon(tail, (0.5, 5.4)), ball)
        lines += painted(BLOOD_LIGHT, ribbon([(x, y - 1) for x, y in tail[2:]], (0.4, 3.2)), ellipse(33.6, 22.8, 5.2, 4.6, 18))
        lines += painted(BLOOD_WET, ellipse(35.5, 20.8, 2.2, 1.5, 10))
        for start, row in ((0.0, 17), (0.5, 31)):
            part = (t + start) % 1.0
            lines += painted(BLOOD_LIGHT, ellipse(27 - 20 * part, row, 1.7 * (1 - 0.6 * part), 1.7 * (1 - 0.6 * part), 8))
    return lines + ["foreground-color " + BLOOD_LIGHT, "new-tag fly 1 6"]


if __name__ == "__main__":
    if len(sys.argv) != 3 or sys.argv[1] not in ("bat", "shot"):
        sys.exit(__doc__)
    written(sys.argv[2], bat_macro() if sys.argv[1] == "bat" else shot_macro())

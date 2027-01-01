# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of a wizard who sends a missile of his own magic at the stick figure: magic_casts.py <wizard> <out.macro>

The wizard comes from his macro in examples/art/wizard_animations. The missile comes out of the magic over his open hand.
"""

import math
import os
import sys

from avatar import INK, Avatar, body_color, mixed
from macro_layers import ellipse, frames_of, moved, painted, shift, written
from magic_attack import DARK, MISSILES, missile
from magic_elements import SAND
from magic_parts import EDGE, layer, part, smooth
from magic_status import star_shape

FROM = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..", "..", "examples", "art", "wizard_animations")
WIDE, HIGH, LEFT, GROUND = 620, 304, 364, 292
# the middle of the magic over his hand, and the place where the figure stands
HAND, TARGET, LARGE = (LEFT + 48, 122), 112, 1.5
# the frames of the cast and of the idle in the macro of a wizard, and the frame of the cast that opens the magic
CAST, IDLE, OPENS = range(13, 33), range(1, 13), 12
# the time of the missile from its start to the end of its burst, and the part of that time at which it hits
LASTS, HITS = 1530, 0.64

CASTS = {
    "archmage": ("1_archmage", MISSILES["arcane_missile"]),
    "pyromancer": ("2_pyromancer", MISSILES["fire_missile"]),
    "druid": ("3_druid", MISSILES["leaf_missile"]),
    "frost": ("4_frost", MISSILES["ice_missile"]),
    "necromancer": ("5_necromancer", MISSILES["death_missile"]),
    "sand_vizier": ("6_sand_vizier", dict(tones=SAND, kind="stone", trail="puff")),
    "stormcaller": ("7_stormcaller", dict(MISSILES["storm_missile"], tones=("4a3408", "c88c18", "ffd84c", "fff4b8", "ffffff"))),
    "cosmic_seer": ("8_cosmic_seer", dict(tones=DARK, kind="orb", trail="twist")),
    "hedge_wizard": ("9_hedge_wizard", dict(tones=("0c3a2c", "1f8a64", "4fd09c", "b4f8d8", "ffffff"), kind="orb", trail="puff")),
    "hemomancer": ("10_hemomancer", MISSILES["blood_missile"]),
}


def schedule():
    """Each frame: its time, the frame of the wizard, and whether the wizard is still that of the frame before."""
    out = [(80, number, False) for number in CAST[:OPENS]]
    for time, numbers in ((40, CAST[OPENS:]), (55, IDLE), (55, IDLE)):
        out += [(time, number, again) for number in numbers for again in (False, True)]
    return out


def targets(white, colored, tint, worn, size):
    """The layers of the target: the white figure, the figure in the color of the magic, and the color alone for any person.

    `worn` is how much of the color is on him, from 0 to 1.
    """
    wide, high = size
    out = layer("target", white, outline=EDGE) + layer("target in color", colored if worn > 0.01 else [], outline=EDGE if worn > 0.01 else None)
    return out + body_color(0.62 * worn, (mixed(INK, tint, worn), [(-2, -2), (wide + 2, -2), (wide + 2, high + 2), (-2, high + 2)]))


def worn_after(hit, first, last):
    """How much of the color of the magic is on the figure at a time from the blow."""
    return 0.85 * (1 - smooth(part(hit, first, last))) if hit > 0 else 0.0


def struck(now, tones, home=TARGET, ground=GROUND, tied=0.0):
    """The stick figure at a time in milliseconds from the hit. He sees it come, it throws him back, and he walks to his place again.

    `tied` is how much of his arms a cord holds at his body.
    """
    size, comes = 1.45, smooth(part(now, -780, -420))
    breath = math.sin(now / 260)
    if now < 0:
        up = comes
        who = Avatar(home, ground, size, arms=((26 + 34 * up, 14 + 146 * up), (26 + 34 * up, 14 + 146 * up)), lean=-0.10 * comes, sink=2 + breath + 5 * comes, look=1.6, eyes="wide" if comes > 0.1 else "open", mouth="open" if comes > 0.5 else "flat", thick=2.9)
        return who, INK
    flies, stays, walks = 1 - (1 - part(now, 0, 260)) ** 2, part(now, 260, 900), part(now, 1000, 1600)
    swings = math.exp(-3.4 * stays) * math.cos(9 * stays) * (1 - stays)
    gone = 46 * (flies - smooth(walks))
    hop = 22 * math.sin(math.pi * part(now, 0, 260))
    limp = 1 - smooth(part(now, 900, 1150))
    step = 3 * math.pi * walks
    feet = ((-9 - 8 * flies * limp, 3 + 9 * max(0.0, math.sin(step)) * (0 < walks < 1)), (9 + 8 * flies * limp, 3 + 9 * max(0.0, -math.sin(step)) * (0 < walks < 1)))
    back = flies * swings
    arms = ((26 + 50 * back + 8 * limp, 14 + 60 * back), (26 + 74 * back + 8 * limp, 14 + 92 * back))
    arms = tuple((a + (9 - a) * tied, b + (-5 - b) * tied) for a, b in arms)
    eyes, mouth = ("pain", "open") if now < 300 else ("dizzy", "open") if now < 1000 else ("open", "flat")
    who = Avatar(home - gone, ground - hop, size, arms=arms, feet=feet, lean=-0.34 * back + 0.10 * math.sin(now / 130) * limp * (now > 300), tilt=0.12 * math.sin(now / 130 + 1) * limp,
                 sink=8 * limp * smooth(part(now, 200, 420)), look=1.6 if now > 1000 else 0.0, eyes=eyes, mouth=mouth, thick=2.9)
    return who, mixed(INK, tones[2], worn_after(now, 500, 1300))


def thrown(now, hit, home, ground, size, far, tint):
    """The stick figure, whom a heavy blow throws head over heels. He sits, he gets up, and he walks to his place again.

    `hit` is the time from the blow. It gives his place, his lines, and the place of the stars over his head.
    """
    breath, words = math.sin(now / 260), dict(size=size, thick=4.4 * size / 2.3)
    tone = mixed(INK, tint, worn_after(hit, 900, 1500))
    if hit < 0:
        comes = smooth(part(hit, -640, -330))
        up = (26 + 34 * comes, 14 + 146 * comes)
        who = Avatar(home, ground, arms=(up, up), lean=-0.10 * comes, sink=2 + breath + 5 * comes, look=1.6, eyes="wide" if comes > 0.1 else "open", mouth="open" if comes > 0.5 else "flat", **words)
        return who.x, who.lines(tone), None
    if hit < 560:
        share = hit / 560
        x, high, turn = home - far * (1 - (1 - share) ** 1.5), 105 * size / 2.3 * math.sin(math.pi * share), -2 * math.pi * smooth(share)
        who = Avatar(x, ground - high, arms=((104, 128), (96, 110)), feet=((-15, 6), (13, 4)), sink=5, eyes="pain", mouth="open", **words)
        cx, cy = x, ground - high - 62 * size
        rolled = moved(who.lines(tone), lambda px, py: (cx + (px - cx) * math.cos(turn) - (py - cy) * math.sin(turn), cy + (px - cx) * math.sin(turn) + (py - cy) * math.cos(turn)))
        return x, rolled, None
    gone = home - far
    if hit < 1180:
        lands = math.exp(-5 * part(hit, 560, 900)) * math.sin(22 * part(hit, 560, 900))
        who = Avatar(gone, ground, arms=((40, 20), (40, 20)), sits=True, sink=42 + 3 * lands, tilt=0.16 * math.sin(now / 120), lean=0.05 * math.sin(now / 120 + 1), eyes="dizzy", mouth="open", **words)
        return gone, who.lines(tone), who.on_head(0, 24)
    if hit < 1400:
        rises = smooth(part(hit, 1180, 1400))
        who = Avatar(gone, ground, arms=((40 - 14 * rises, 20 - 6 * rises),) * 2, sink=36 * (1 - rises), lean=0.20 * math.sin(math.pi * rises), eyes="shut", mouth="flat", **words)
        return gone, who.lines(tone), None
    walks = part(hit, 1400, 2150)
    if walks < 1:
        x, step, strong = gone + far * smooth(walks), 5 * math.pi * walks, math.sin(math.pi * walks) ** 0.5
        feet = [(15 * strong * math.cos(each), 3 + 9 * strong * max(0.0, -math.sin(each))) for each in (step + math.pi, step)]
        arms = [(26 * strong * math.cos(each), 14 + 30 * strong * math.cos(each)) for each in (step, step + math.pi)]
        who = Avatar(x, ground, arms=arms, feet=feet, lean=0.08 * strong, sink=3, knees="right", look=2.0, eyes="angry", mouth="flat", **words)
        return x, who.lines(tone), None
    who = Avatar(home, ground, sink=2 + breath, look=1.6, **words)
    return home, who.lines(tone), None


def circling(now, over, size):
    """Three stars that go round a place."""
    large = size / 2.3
    return painted("ffd65c", *[star_shape(over[0] + 46 * large * math.cos(a), over[1] + 12 * large * math.sin(a), (9 + 2 * math.sin(a)) * max(0.6, large), a) for a in (now / 150 + 2 * math.pi * k / 3 for k in range(3))]) if over else []


def over(px, py):
    """A place of the missile in this picture. It flies to the left here, larger, and a little down."""
    x = HAND[0] - LARGE * (px - 34)
    return x, HAND[1] + LARGE * (py - 60) + 0.115 * (HAND[0] - x)


def effects(now, look):
    """The layers of the figure and of the missile, at a time in milliseconds from the start of the missile."""
    hit = now - HITS * LASTS
    who, tone = struck(hit, look["tones"])
    out = layer("shadow of the target", painted("191a24", ellipse(who.x, GROUND + 1, 30, 5, 24)), 150) + targets(who.lines(), who.lines(tone), look["tones"][2], worn_after(hit, 500, 1300), (WIDE, HIGH))
    t = now / LASTS
    lines = missile(t, round(now / 45), **look) if 0 < t < 1 else []
    names = [each[6:] for each in missile(0.5, 0, **look) if each.startswith("layer ")]
    if not lines:
        return out + sum((layer("missile: " + name, []) for name in names if name != "sign"), [])
    # the magic over his hand is the sign, and thus the sign of the missile is not here
    kept, on = [], True
    for each in moved(lines, over):
        if each.startswith("layer "):
            on = each != "layer sign"
            each = "layer missile: " + each[6:]
        if on:
            kept.append(each)
    return out + kept


def composed(title, size, left, frames, times, effects):
    """The macro of a fighter with effects over him. `effects` gives the layers at a time in milliseconds from the start.

    `frames` are those of his own macro, and `left` is how far to the right he goes. Each of `times` is the time of a frame, the
    number of his frame, and whether that is still the one of the frame before.
    """
    used = {part_name for _, number, _ in times for part_name, _ in frames[number - 1]}
    order = []
    for frame in frames:
        order += [part_name for part_name, _ in frame if part_name and part_name in used and part_name not in order]
    out = ["; %s: drawn by rpx" % title, "new-sprite %d %d" % size, "contour", "frame-duration %d" % times[0][0]]
    out += ['new-layer "%s"' % part_name for part_name in order]
    now, made = 0, False
    for at, (time, number, again) in enumerate(times):
        drawn = effects(now)
        now += time
        if at:
            out += ["new-frame" if again else "new-empty-frame", "frame-duration %d" % time]
        if not again:
            for part_name, lines in frames[number - 1]:
                if part_name:
                    out += ['select-layer "%s"' % part_name] + moved([each for each in lines if not each.startswith(("frame-duration", "new-tag"))], shift(left, 0))
        # a new layer goes above the layer of the last stroke, and the effects are above all layers of the fighter
        out += [] if made else ['select-layer "%s"' % order[-1]]
        for each in drawn:
            if each.startswith("layer "):
                out.append(("select-layer " if made else "new-layer ") + '"%s"' % each[6:])
                # a frame that is a copy still has the cels of the frame before
                out += ["delete-cel"] if again else []
            else:
                out.append(each)
        made = True
    # the color with no shape is for other persons, and the picture of the stick figure does not show it
    return out + ['select-layer "body color"', "toggle-visibility"]


def macro(name):
    file, look = CASTS[name]
    frames = frames_of(os.path.join(FROM, file + ".macro"))
    return composed(name + "_cast", (WIDE, HIGH), LEFT, frames, schedule(), lambda now: effects(now - 80 * OPENS, look))


if __name__ == "__main__":
    if len(sys.argv) != 3 or sys.argv[1] not in CASTS:
        sys.exit(__doc__ + "\n" + " ".join(CASTS))
    written(sys.argv[2], macro(sys.argv[1]))

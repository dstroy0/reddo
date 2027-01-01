# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The parts that the heroes share: cloth, bare limbs, boots, a bow that bends, an arrow, and a strap.

A cloth has three tones, from its dark to its light. Each part is a layer with its own edge.
"""

import math

import duelist_figure as figure
from duelist_figure import ANKLE, EDGE, FOREARM, HIP_HIGH, SHIN, SHOULDER_HIGH, SHOULDERS, THIGH, UPPER_ARM, joint, limb
from macro_layers import both_sides, curve, ellipse, layer, line, painted, ribbon, shaded

LEATHER = ("3b2415", "70462a", "a06c44")
IRON = ("3e4653", "8490a0", "d9e1ea")
BRASS = ("7a5416", "c8962e", "f4d67c")
BARE = figure.SKIN_COLORS
LEG_BARE = ([8.0, 8.6, 7.6, 6.0, 5.6], [5.6, 6.5, 6.0, 4.2, 3.4])
LEG_HOSE = ([8.8, 9.4, 8.4, 6.8, 6.2], [6.2, 7.0, 6.5, 4.8, 4.0])
LEG_WIDE = ([10.6, 12.0, 12.0, 10.6, 9.6], [9.4, 9.0, 7.6, 5.8, 5.0])
ARM_BARE = ([5.6, 5.9, 5.4, 4.3], [4.5, 4.9, 4.0, 2.9])
ARM_CLOTH = ([7.4, 7.6, 6.8, 5.6], [5.8, 6.0, 5.0, 3.9])


def tan(lines, dark, middle, bright, deep="5a3828", hair=None):
    """The lines with another tone of skin, and with another hair where the caller names its two tones."""
    colors = {figure.SKIN_DARK: dark, figure.SKIN: middle, figure.SKIN_LIGHT: bright, figure.SKIN_DEEP: deep}
    if hair:
        colors.update({figure.HAIR: hair[0], figure.HAIR_LIGHT: hair[1]})
    out = []
    for each in lines:
        words = each.split(" ")
        out.append("%s %s" % (words[0], colors.get(words[1], words[1])) if words[0] == "foreground-color" else each)
    return out


def farther(lines, part=0.60):
    """The lines of a limb on the far side of the body, in shade. `part` is how much of its light stays.

    The two legs have the same clothes. Without the shade, a step of the one looks as a step of the other.
    """
    out = []
    for each in lines:
        words = each.split(" ")
        if words[0] == "foreground-color":
            red, green, blue = (int(words[1][at:at + 2], 16) for at in (0, 2, 4))
            # the shade is a little blue
            each = "foreground-color %02x%02x%02x" % (int(red * part), int(green * part), int(min(255, blue * (part + 0.06))))
        out.append(each)
    return out


def leg(name, hip, ankle, way, toe, pitch=0.0, air=False, upper=LEATHER, lower=LEATHER, shoe=LEATHER, widths=LEG_HOSE, boot=0.0):
    """A leg with its shoe. `upper` is the cloth of the thigh and `lower` that of the shin. `boot` is the part of the shin that
    the boot covers."""
    flat = ankle
    if toe:
        ankle, shape, at = figure.side_foot(flat, toe, pitch, air)
        lines = painted(shoe[0], line([at(-7, 7), at(14, 7), at(23, 7)]), line([at(12.5, 2.2), at(13.5, 5)])) + painted(shoe[2], line([at(-2, -1), at(4, -0.5), at(10, 1.5)]))
    else:
        shape, toes = figure.front_foot(flat, 1.05)
        x, y = flat
        lines = painted(shoe[0], [(x + 2, y - 2), (x + 9, y), (x + 9, y + 14), (x + 3, y + 14)], line([(px, py + 1) for px, py in toes])) + painted(shoe[2], line([(x - 4, y), (x - 4, y + 5)]))
    knee = joint(hip, ankle, THIGH, SHIN, way)
    out = layer(name + " shoe", shaded(painted(shoe[1], shape), lines), EDGE)
    whole = upper is lower
    out += limb(name + " hose", [hip, knee, ankle], widths, upper) if whole else limb(name + " shin", [knee, ankle], widths[1:], lower)
    if boot:
        start = (ankle[0] + (knee[0] - ankle[0]) * boot, ankle[1] + (knee[1] - ankle[1]) * boot)
        top = widths[1][max(0, min(4, int(4 * (1 - boot))))] + 1.6
        out += limb(name + " boot", [start, ankle], ([top, top - 0.4, 6.2, 5.6],), shoe)
        out += painted(shoe[2], ribbon([(start[0] - top, start[1] + 1), (start[0] + top, start[1] + 1)], (1.1, 1.1)))
    if whole:
        return out
    end = (hip[0] + (knee[0] - hip[0]) * 1.03, hip[1] + (knee[1] - hip[1]) * 1.03)
    return out + limb(name + " thigh", [hip, end], widths[:1], upper)


def arm(name, shoulder, wrist, way, elbow=None, upper=LEATHER, lower=None, widths=ARM_CLOTH, guard=None, trim=None, over=True):
    """An arm. `lower` is the cloth of the forearm, `guard` the leather round it, and `trim` the color of its edge.
    With `over` the forearm is nearer to us than the upper arm. From behind him it is the opposite."""
    elbow = elbow or joint(shoulder, wrist, UPPER_ARM, FOREARM, way)
    lower = lower or upper
    fore = widths if lower is not BARE else ARM_BARE
    out = limb(name + " forearm", [elbow, wrist], fore[1:], lower)
    across, down = wrist[0] - elbow[0], wrist[1] - elbow[1]
    long = math.hypot(across, down) or 1.0
    across, down = across / long, down / long

    def at(along, aside):
        return elbow[0] + across * along - down * aside, elbow[1] + down * along + across * aside

    if guard:
        shape = [at(long * 0.22, -5.8), at(long * 0.90, -4.4), at(long * 0.90, 4.4), at(long * 0.22, 5.8)]
        lines = painted(guard[0], [at(long * 0.2, 2), at(long * 0.92, 1.6), at(long * 0.92, 6), at(long * 0.2, 7)], *[line([at(long * part, -6), at(long * part, 6)]) for part in (0.38, 0.72)]) + painted(guard[2], line([at(long * 0.28, -3.4), at(long * 0.84, -2.4)]))
        out += layer(name + " guard", shaded(painted(guard[1], shape), lines), EDGE)
    elif trim:
        out += painted(trim, ribbon([at(long - 2.2, -4.6), at(long - 2.2, 4.6)], (1.3, 1.3)))
    above = limb(name, [shoulder, elbow], widths[:1] if upper is not BARE else ARM_BARE[:1], upper)
    return above + out if over else out + above


def coat_front(x, ground, tones, long=30, wide=23, belt=LEATHER, buckle=BRASS, inside=None, name="coat"):
    """A coat to the thigh with its belt, from the front or from the back. `inside` adds lines to the cloth."""
    top, hip = ground - SHOULDER_HIGH, ground - HIP_HIGH
    skirt = [(x + across, y) for across, y in both_sides([(0, hip - 8), (17, hip - 8), (wide, hip + long), (wide * 0.5, hip + long + 3), (0, hip + long + 2)], 0)]
    lines = painted(tones[0], [(x + 8, hip - 9), (x + wide + 3, hip - 9), (x + wide + 3, hip + long + 5), (x + 11, hip + long + 5)], *[ribbon([(x + step * 0.75, hip - 2), (x + step, hip + long + 2)], (0.5, 1.5)) for step in (-15, -6, 4)])
    out = layer("skirt of the " + name, shaded(painted(tones[1], skirt), lines + painted(tones[2], line([(x - 14, hip), (x - wide + 4, hip + long - 2)]))), EDGE)
    half = curve([(5, top - 8), (8, top - 4), (17, top - 2.5), (SHOULDERS + 3, top + 2), (21.5, top + 13), (18.5, top + 26), (16, top + 39), (17, hip - 9), (0, hip - 7)], 4)
    shape = [(x + across, y) for across, y in both_sides(half, 0)]
    lines = painted(tones[0], [(x + 9, top - 5), (x + 30, top), (x + 24, hip), (x + 9, hip), (x + 11, top + 28)]) + painted(tones[2], line([(x - 17, top + 2), (x - 9, top)]), line([(x - 16, top + 8), (x - 13, top + 28)]))
    out += layer(name, shaded(painted(tones[1], shape), lines + (inside or [])), EDGE)
    if belt:
        band = [(x - 17, hip - 15), (x, hip - 13), (x + 17, hip - 15), (x + 17.5, hip - 9), (x, hip - 7), (x - 17.5, hip - 9)]
        out += layer("belt", shaded(painted(belt[1], band), painted(belt[2], line([(x - 16, hip - 14), (x, hip - 12), (x + 16, hip - 14)]))), EDGE)
        if buckle:
            out += layer("buckle", painted(buckle[1], [(x - 4, hip - 14.5), (x + 4, hip - 14.5), (x + 4, hip - 6.5), (x - 4, hip - 6.5)]) + painted(belt[0], [(x - 2, hip - 12), (x + 2, hip - 12), (x + 2, hip - 9), (x - 2, hip - 9)]), EDGE)
    return out


def coat_side(x, top, hip, tones, long=30, belt=LEATHER, inside=None, name="coat"):
    """The coat from the left side."""
    skirt = [(x - 10, hip - 12), (x + 9, hip - 12), (x + 15, hip + long - 2), (x + 2, hip + long + 2), (x - 14, hip + long)]
    lines = painted(tones[0], [(x + 4, hip - 12), (x + 17, hip), (x + 18, hip + long + 4), (x + 6, hip + long + 4)], ribbon([(x - 4, hip - 4), (x - 5, hip + long)], (0.5, 1.5)))
    out = layer("skirt of the " + name, shaded(painted(tones[1], skirt), lines + painted(tones[2], line([(x - 9, hip - 4), (x - 11, hip + long - 3)]))), EDGE)
    shape = curve([(x - 2, top - 8), (x - 8, top), (x - 13.5, top + 13), (x - 13.5, top + 26), (x - 12, top + 37), (x - 11, hip - 10), (x + 10, hip - 11), (x + 9.5, top + 30), (x + 12, top + 14), (x + 10.5, top + 2), (x + 5, top - 7)], 4)
    lines = painted(tones[0], [(x + 4, top - 8), (x + 16, top), (x + 14, hip), (x + 4, hip), (x + 3, top + 28)]) + painted(tones[2], line([(x - 10, top + 6), (x - 11, top + 26)]))
    out += layer(name, shaded(painted(tones[1], shape), lines + (inside or [])), EDGE)
    if belt:
        out += layer("belt", shaded(painted(belt[1], [(x - 12, hip - 16), (x + 10.5, hip - 17), (x + 10.5, hip - 11), (x - 12, hip - 10)]), painted(belt[2], line([(x - 11, hip - 15), (x + 10, hip - 16)]))), EDGE)
    return out


def page(name, standing, profile, ready, wide=800, places=(84, 262, 436, 644), high=300):
    """The macro of a hero at rest from the front, the side and the back. The last figure is the first moment of a blow or a shot."""
    ground = high - 24
    out = ["; %s_dressed: drawn by rpx" % name, "new-sprite %d %d" % (wide, high), "contour"] + painted("cdc7c0", [(0, 0), (wide, 0), (wide, high), (0, high)])
    for x, half in zip(places, (54, 44, 54, 56)):
        out += painted("97908b", ellipse(x, ground + 1, half, 5, 28))
    return out + standing(places[0], ground) + profile(places[1], ground) + standing(places[2], ground, True) + ready(places[3], ground)


def bow(grip, angle, draw, half, wood, curl=0.0, thick=2.5, cord="e9dfc6", shake=0.0):
    """A bow with its back to `angle`. It gives the layers of the stave, those of the string, and the place of the string hand.

    `draw` is how far the string is from the grip, and 0 is a bow at rest. `half` is the length of one limb. `curl` turns the
    ends forward, as those of a bow of horn. The string keeps its length. Thus the ends come back a part of the way alone, and
    the string makes an angle at the hand.

    The string goes over each tip and lies on the horn, up to the place where a straight line to the hand leaves it. A long
    draw lifts it off the horn. `shake` is how far the middle of the string is from its place after a shot.
    """
    def at(along, aside):
        return grip[0] + along * math.cos(angle) - aside * math.sin(angle), grip[1] + along * math.sin(angle) + aside * math.cos(angle)

    def limb_of(bend):
        """One limb of the stave, as places from the grip: how far back, and how far to the side."""
        aside, back, places = 0.0, 0.0, [(0.0, 0.0)]
        for step in range(14):
            part = (step + 0.5) / 14
            lean = bend * (0.35 + 1.5 * part) if part < 0.66 or not curl else bend * 1.34 - curl * (part - 0.66) / 0.34 * 2.1
            aside, back = aside + half / 14 * math.cos(lean), back + half / 14 * math.sin(lean)
            places.append((-back, aside))
        return places

    def wide_at(step):
        return 0.9 + (thick - 0.9) * (1 - step / 14) ** 0.6

    def belly(places):
        """The side of a limb that is to the archer, where the string lies."""
        out = []
        for step, (back, aside) in enumerate(places):
            before, after = places[max(step - 1, 0)], places[min(step + 1, 14)]
            far = math.hypot(after[0] - before[0], after[1] - before[1])
            out.append((back - wide_at(step) * (after[1] - before[1]) / far, aside + wide_at(step) * (after[0] - before[0]) / far))
        return out

    def string_of(places, pull):
        """The string on one limb: its places from the tip to where it leaves the horn, the place of the hand, and its length."""
        side = belly(places)
        hand = min(-pull, min(back for back, _ in side[7:]))
        leaves = min(range(7, 15), key=lambda step: ((side[step][0] - hand) / side[step][1], -step))
        on = side[:leaves - 1:-1]
        long = sum(math.dist(a, b) for a, b in zip(on, on[1:])) + math.dist(on[-1], (hand, 0.0))
        return on, hand, long

    low = 0.62 if curl else 0.15
    _, rest, whole = string_of(limb_of(low), 0.0)
    if draw > -rest:
        # the bend at which the string, from an end to the hand, has the length that it has at rest
        high = low + 1.5
        for _ in range(30):
            middle = (low + high) / 2
            low, high = (middle, high) if string_of(limb_of(middle), draw)[2] > whole else (low, middle)
    stave = [[(back, side * aside) for back, aside in limb_of(low)] for side in (-1, 1)]
    path = [at(*place) for place in stave[0][:0:-1] + stave[1]]
    wide = [wide_at(abs(number - 14)) for number in range(29)]
    shade = [(x - 0.45 * w * math.cos(angle), y - 0.45 * w * math.sin(angle)) for (x, y), w in zip(path, wide)]
    shine = [(x + 0.5 * w * math.cos(angle), y + 0.5 * w * math.sin(angle)) for (x, y), w in zip(path, wide)]
    lines = painted(wood[0], ribbon(shade, [0.6 * w for w in wide])) + painted(wood[2], line(shine[2:-2])) + painted(LEATHER[0], ribbon([at(0, -6), at(0, 6)], (thick + 0.5, thick + 0.5)))
    on, hand, _ = string_of(limb_of(low), draw)
    nock = at(hand, 0)
    off = [at(on[-1][0], side * on[-1][1]) for side in (-1, 1)]
    string = layer("string", painted(cord, line([off[0], nock, off[1]]), *([line([off[0], at(hand + shake, 0), off[1]])] if abs(shake) > 0.05 else [])))
    # the loop goes over the tip to the back of the bow
    tip, last = limb_of(low)[-1], on[0]
    loop = (2 * tip[0] - last[0], 2 * tip[1] - last[1])
    horn = painted(cord, *[line([at(back, side * aside) for back, aside in [loop] + on]) for side in (-1, 1)])
    return layer("bow", shaded(painted(wood[1], ribbon(path, wide)), lines), EDGE) + layer("string on the horn", horn), string, nock


def arrow(nock, angle, long, feather=("b8b2a8", "f0ece2"), head=IRON, shaft=("7a5a36", "c8a26a"), name="arrow", wide=1.1):
    """An arrow from its nock."""
    def at(along, aside=0.0):
        return nock[0] + along * math.cos(angle) - aside * math.sin(angle), nock[1] + along * math.sin(angle) + aside * math.cos(angle)

    out = layer(name, shaded(painted(shaft[1], ribbon([at(0), at(long)], (wide, wide))), painted(shaft[0], line([at(0, 0.8), at(long, 0.8)]))), EDGE)
    out += layer("feathers", shaded(painted(feather[1], [at(3, 0), at(5, -3.6), at(15, -3.0), at(19, 0), at(15, 3.0), at(5, 3.6)]), painted(feather[0], line([at(3), at(19)]), *[line([at(step, 0), at(step - 2, 3.4)]) for step in (8, 11, 14)])), EDGE)
    return out + layer("head of the arrow", shaded(painted(head[1], [at(long - 2, -2.3), at(long + 9), at(long - 2, 2.3)]), painted(head[2], line([at(long - 1, -1), at(long + 7)]))), EDGE)


def sheaf(x, y, angle, count, long, feather=("b8b2a8", "f0ece2"), spread=1.7):
    """Some arrows together, with their feathers at (x, y)."""
    out = []
    for number in range(count):
        aside = (number - (count - 1) / 2) * spread
        out += arrow((x - aside * math.sin(angle), y + aside * math.cos(angle) + 1.5 * (number % 2)), angle + 0.02 * aside, long, feather, name="arrow of the sheaf", wide=0.8)
    return out

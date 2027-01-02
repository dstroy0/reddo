# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of the knight of the void: void_knight_dressed.py <out.macro>

He is half as tall again as a man. His armor is black, with skulls on the spikes of its shoulders. The blade of his sword
is as long as he is tall. It is a hole with stars in it, and its edges give light.
"""

import math
import random
import sys

import duelist_figure as figure
from duelist_figure import grip, hand, joint, limb, side_foot
from macro_layers import both_sides, curve, ellipse, half_turned, layer, line, moved, painted, ribbon, shaded, written

EDGE = "050509"
PLATE_DEEP, PLATE_DARK, PLATE, PLATE_LIGHT, PLATE_SHINE = "0b0c12", "171922", "272a38", "4a4f66", "8d93b4"
VOID, VOID_DARK, VOID_MID, VOID_LIGHT, VOID_WHITE = "04020a", "1d0b38", "5a21b0", "a05cff", "ecd9ff"
BONE_DARK, BONE, BONE_LIGHT, SOCKET = "857a5e", "cfc4a4", "f1ead2", "1a1612"
CLOTH_DEEP, CLOTH, CLOTH_LIGHT = "0e0c15", "1d1929", "322b47"
PLATES = (PLATE_DARK, PLATE, PLATE_LIGHT)
IRON_HAND, HAND_SIZE = (PLATE_DEEP, PLATE_DARK, PLATE, PLATE_LIGHT), 1.5

# his height to the top of the helmet with no crown, and his bones. The head is small for the body, and he looks larger
TALL, CHIN, SHOULDER_HIGH, HIP_HIGH = 300, 264, 246, 148
THIGH, SHIN, ANKLE = 72.0, 66.0, 12.0
UPPER_ARM, FOREARM = 54.0, 49.0
SHOULDERS, HIPS = 47, 17
FOOT_SCALE = ANKLE / figure.ANKLE
LEG = ([18.5, 20.0, 18.5, 15.5, 14.0], [14.0, 15.5, 14.5, 11.0, 9.0])
ARM = ([14.0, 14.5, 13.5, 11.5], [12.0, 13.5, 12.5, 9.5])
GRIP, BLADE = 62.0, 296.0


def spike(name, base, angle, long, wide):
    """A spike of the armor, with its light at the left."""
    def at(along, aside=0.0):
        return base[0] + along * math.cos(angle) - aside * math.sin(angle), base[1] + along * math.sin(angle) + aside * math.cos(angle)

    shape = [at(-2, -wide), at(long * 0.35, -wide * 0.72), at(long), at(long * 0.35, wide * 0.72), at(-2, wide)]
    return layer(name, shaded(painted(PLATE, shape), painted(PLATE_DARK, [at(-2, 0), at(long), at(long * 0.35, wide), at(-2, wide)]) + painted(PLATE_SHINE, line([at(0, -wide * 0.55), at(long * 0.9, -0.5)]))), EDGE)


def skull(x, y, size=1.0, turn=0.0, look=0):
    """A skull with no jaw. `look` is the side to which it looks, 0 is to us, and None is away from us."""
    def put(points):
        out = []
        for px, py in points:
            px, py = px * size, py * size
            out.append((x + px * math.cos(turn) - py * math.sin(turn), y + px * math.sin(turn) + py * math.cos(turn)))
        return out

    shift = 2.2 * (look or 0)
    bone = curve([(0, -13), (7, -11.5), (10.5, -5), (9.5, 1), (7.5, 4), (6.5, 9), (3.5, 11.5), (-3.5, 11.5), (-6.5, 9), (-7.5, 4), (-9.5, 1), (-10.5, -5), (-7, -11.5), (0, -13)], 3)
    lines = painted(BONE_DARK, put([(3, -14), (12, -8), (11, 3), (7, 12), (2, 12), (6, 2), (6, -6)])) + painted(BONE_LIGHT, put(curve([(-7, -5), (-5, -10), (0, -11)], 4) + [(-3, -7)]))
    if look is None:
        # the seams of the bone, and the hollow where the neck was
        lines += painted(BONE_DARK, line(put([(0, -12), (-1, -6), (1, -3), (0, 1)])), line(put([(-8, 0), (-4, 1.5), (0, 1), (4, 1.5), (8, 0)]))) + painted(SOCKET, put(ellipse(0, 9, 3.4, 2, 12)))
        return layer("skull", shaded(painted(BONE, put(bone)), lines), EDGE)
    lines += painted(SOCKET, put(ellipse(-4 + shift, -1, 2.9, 3.2, 12)), put(ellipse(4 + shift, -1, 2.9, 3.2, 12)), put([(0 + shift, 2.5), (1.8 + shift, 6), (-1.8 + shift, 6)]))
    lines += painted(SOCKET, *[line(put([(step + shift * 0.6, 8), (step + shift * 0.6, 11)])) for step in (-4, -2, 0, 2, 4)], line(put([(-5.5, 8), (5.5, 8)])))
    lines += painted(BONE_DARK, line(put([(3, -12), (1, -8), (4, -5)])))
    return layer("skull", shaded(painted(BONE, put(bone)), lines), EDGE)


def spike_with_skull(base, angle, long, wide, size, look):
    """A skull on a spike, whose end comes out of its top."""
    def at(along):
        return base[0] + along * math.cos(angle), base[1] + along * math.sin(angle)

    place = at(long * 0.56)
    out = spike("spike", base, angle, long, wide) + skull(place[0], place[1], size, angle + math.pi / 2, look)
    start = at(long * 0.56 + 11.5 * size)
    left = long * 0.44 - 11.5 * size
    out += spike("end of the spike", start, angle, left, wide * 0.42)
    # what the spike broke, and what came out of the break
    return out + painted("4a1420", ellipse(start[0], start[1] + 1, 2.6, 1.4, 10))


def pauldron(x, y, side, look=0, from_side=False):
    """The plates of a shoulder, its spikes, and the skulls on them. `side` is away from the neck, or to his back where he
    shows his side. His face is then free."""
    if from_side:
        out = spike_with_skull((x + 13, y - 13), -math.pi / 2 + 0.34, 66, 6.5, 1.0, look) + spike_with_skull((x + 25, y - 4), -math.pi / 2 + 1.06, 54, 5.5, 0.82, look)
    else:
        out = spike_with_skull((x + side * 2, y - 14), -math.pi / 2 + side * 0.20, 66, 6.5, 1.0, look)
        out += spike("spike", (x - side * 15, y - 12), -math.pi / 2 - side * 0.10, 30, 5)
        out += spike_with_skull((x + side * 22, y - 7), -math.pi / 2 + side * 0.86, 54, 5.5, 0.82, side if look == 0 else look)
    for at, (across, down, wide, high) in enumerate(((16, 24, 23, 13), (11, 14, 28, 15), (4, 2, 33, 18))):
        plate = curve([(x + side * (across - wide), y + down + high * 0.5), (x + side * (across - wide * 0.7), y + down - high * 0.6), (x + side * across, y + down - high), (x + side * (across + wide * 0.75), y + down - high * 0.45),
                       (x + side * (across + wide), y + down + high * 0.5), (x + side * (across + wide * 1.12), y + down + high), (x + side * (across + wide * 0.5), y + down + high * 0.72), (x + side * across, y + down + high * 0.95), (x + side * (across - wide), y + down + high * 0.5)], 4)
        lines = painted(PLATE_DARK, [(x + side * across + 4, y + down - high - 2), (x + side * across + wide + 8, y + down - high), (x + side * across + wide + 8, y + down + high + 4), (x + side * across + 8, y + down + high + 4)])
        lines += painted(PLATE_SHINE, line(curve([(x + side * across - wide * 0.55, y + down - high * 0.45), (x + side * across - wide * 0.1, y + down - high * 0.85), (x + side * across + wide * 0.35, y + down - high * 0.75)], 4)))
        lines += painted(PLATE_LIGHT, line([(px, py - 1.5) for px, py in plate[20:29]]))
        out += layer("pauldron", shaded(painted(PLATE, plate), lines), EDGE)
    return out


def greave(hip, ankle, way, toe, pitch=0.0, air=False):
    """A leg in plate: the thigh, the shin, the knee with its spike, and a pointed foot."""
    flat = ankle
    if toe:
        _, foot, at = side_foot((0, 0), toe, pitch, air)
        foot = [(flat[0] + FOOT_SCALE * px, flat[1] + FOOT_SCALE * py) for px, py in foot]
        moved_by = at(0, 0)
        ankle = (flat[0] + FOOT_SCALE * moved_by[0], flat[1] + FOOT_SCALE * moved_by[1])
        point = (flat[0] + FOOT_SCALE * at(31, 6)[0], flat[1] + FOOT_SCALE * at(31, 6)[1])
        foot = foot[:6] + [point] + foot[8:]
        bends = [[(flat[0] + FOOT_SCALE * at(step, down)[0], flat[1] + FOOT_SCALE * at(step, down)[1]) for down in (-1 if step < 6 else 2, 7)] for step in (3, 8, 13, 18)]
        lines = painted(PLATE_DEEP, *[line(each) for each in bends]) + painted(PLATE_LIGHT, *[line([(px - toe * -1.5, py) for px, py in each]) for each in bends])
    else:
        x, y = flat
        foot = curve([(x - 7, y - 4), (x - 10, y + 5), (x - 10, y + 12), (x - 4, y + 16), (x, y + 20), (x + 4, y + 16), (x + 10, y + 12), (x + 10, y + 5), (x + 7, y - 4)], 3)
        lines = painted(PLATE_DEEP, *[line([(x - 11, y + row), (x, y + row + 3), (x + 11, y + row)]) for row in (3, 7, 11)]) + painted(PLATE_LIGHT, line([(x - 7, y + 1), (x, y + 4)]), line([(x - 1, y + 14), (x, y + 18)]))
    knee = joint(hip, ankle, THIGH, SHIN, way)
    out = layer("foot of plate", shaded(painted(PLATE, foot), lines), EDGE)
    out += limb("shin", [knee, ankle], LEG[1:], PLATES)
    ridge = [(knee[0] + (ankle[0] - knee[0]) * step - 2, knee[1] + (ankle[1] - knee[1]) * step) for step in (0.15, 0.5, 0.92)]
    out += painted(PLATE_SHINE, line(ridge)) + limb("thigh", [hip, knee], LEG[:1], PLATES)
    for step in (0.45, 0.68):
        x, y = hip[0] + (knee[0] - hip[0]) * step, hip[1] + (knee[1] - hip[1]) * step
        out += painted(PLATE_DEEP, line([(x - 17, y - 2), (x, y + 4), (x + 17, y - 2)])) + painted(PLATE_LIGHT, line([(x - 15, y), (x, y + 6)]))
    front = toe if toe else 0
    out += spike("spike of the knee", (knee[0] + front * 8, knee[1] - 2), (math.pi if front < 0 else 0) + 0.5 * (1 if front < 0 else -1) if front else -math.pi / 2, 24 if front else 20, 6)
    cap = curve([(knee[0], knee[1] - 17), (knee[0] + 14, knee[1] - 7), (knee[0] + 13, knee[1] + 7), (knee[0], knee[1] + 17), (knee[0] - 13, knee[1] + 7), (knee[0] - 14, knee[1] - 7), (knee[0], knee[1] - 17)], 4)
    return out + layer("knee", shaded(painted(PLATE, cap), painted(PLATE_DARK, [(knee[0] + 2, knee[1] - 18), (knee[0] + 16, knee[1] - 8), (knee[0] + 15, knee[1] + 9), (knee[0] + 2, knee[1] + 18)]) + painted(PLATE_SHINE, line([(knee[0] - 8, knee[1] - 6), (knee[0] - 1, knee[1] - 13)]))), EDGE)


def gauntlet(shoulder, wrist, way, elbow=None):
    """An arm in plate, with a spike at its elbow and a wide cuff of points."""
    elbow = elbow or joint(shoulder, wrist, UPPER_ARM, FOREARM, way)
    out = limb("arm", [shoulder, elbow], ARM[:1], PLATES)
    for step in (0.55, 0.78):
        x, y = shoulder[0] + (elbow[0] - shoulder[0]) * step, shoulder[1] + (elbow[1] - shoulder[1]) * step
        out += painted(PLATE_DEEP, line([(x - 12, y), (x + 12, y + 2)])) + painted(PLATE_LIGHT, line([(x - 10, y + 2), (x, y + 3)]))
    middle = ((shoulder[0] + wrist[0]) / 2, (shoulder[1] + wrist[1]) / 2)
    away = math.atan2(elbow[1] - middle[1], elbow[0] - middle[0])
    out += spike("spike of the elbow", (elbow[0] + 6 * math.cos(away), elbow[1] + 6 * math.sin(away)), away, 27, 6)
    out += limb("forearm", [elbow, wrist], ARM[1:], PLATES)
    across, down = wrist[0] - elbow[0], wrist[1] - elbow[1]
    long = math.hypot(across, down)
    across, down = across / long, down / long

    def at(along, aside):
        return elbow[0] + across * along - down * aside, elbow[1] + down * along + across * aside

    cuff = [at(10, -12), at(-9, -21), at(2, -8), at(-12, 0), at(2, 8), at(-9, 21), at(10, 12), at(32, 11.5), at(32, -11.5)]
    lines = painted(PLATE_DARK, [at(-14, 2), at(-10, 23), at(34, 13), at(34, 2)]) + painted(PLATE_SHINE, line([at(-6, -18), at(12, -10), at(30, -9)])) + painted(VOID_MID, line([at(8, 0), at(28, 0)])) + painted(VOID_LIGHT, line([at(14, 0), at(22, 0)]))
    return out + layer("cuff", shaded(painted(PLATE, cuff), lines), EDGE)


def light_round(name, shapes, color, opacity):
    """Light that adds to what is behind it."""
    return ["new-layer " + name, "tool-opacity %d" % opacity, "ink-alpha-compositing"] + painted(color, *shapes) + ["tool-opacity 255", "ink-simple", "layer-blend-mode addition"]


FRONT_EDGE = ((46, 15), (62, 27), (88, 24), (97, 34), (138, 30), (147, 39), (196, 34), (206, 43), (254, 37), (268, 44), (306, 31), (346, 3))
BACK_EDGE = ((330, -12), (304, -23), (290, -17), (240, -22), (231, -29), (178, -24), (169, -31), (116, -24), (106, -30), (68, -20), (46, -15))


# half the depth of the blade
BLADE_DEEP = 7.0


def void_sword(hand, angle, side=1, t=0.0, away=1.0, seen=None):
    """The great sword. `hand` is the place of the upper hand on its grip, and `side` is the side of its edge. `t` is a part of
    a loop, in which the stars go along the blade and pieces of it come off. `away` is the part of its length that shows.
    `seen` is for a sword that is not flat to us: how a step along it, a step across it and a step through it go on the page."""
    def at(along, aside=0.0, through=0.0):
        if seen:
            return tuple(hand[axis] + along * seen[0][axis] + aside * seen[1][axis] + through * seen[2][axis] for axis in (0, 1))
        along *= away
        return hand[0] + along * math.cos(angle) - aside * side * math.sin(angle), hand[1] + along * math.sin(angle) + aside * side * math.cos(angle)

    outline = [at(*place) for place in FRONT_EDGE + BACK_EDGE]

    def wider(by):
        out = []
        for along, aside in FRONT_EDGE + BACK_EDGE:
            out.append(at(along + (by if along > 300 else 0), aside + math.copysign(by, aside)))
        return out

    beat = 1 + 0.25 * math.sin(2 * math.pi * t)
    out = light_round("light of the blade", [wider(17 * beat), wider(10 * beat), wider(5 * beat)], VOID_MID, 46)
    if seen:
        # the two faces of the blade, and what is between them
        faces = [[at(along, aside * 0.94, through) for along, aside in FRONT_EDGE + BACK_EDGE] for through in (-BLADE_DEEP, -BLADE_DEEP / 2, BLADE_DEEP / 2, BLADE_DEEP)]
        spine = [[at(along, 0, through) for along in (46, 346) for through in ((-BLADE_DEEP, BLADE_DEEP) if along == 46 else (BLADE_DEEP * 0.3, -BLADE_DEEP * 0.3))]]
        out += layer("edge of the blade", painted(VOID_MID, *faces, *spine) + painted(VOID_LIGHT, *[line(each) for each in faces[::3]]), "2a0f55")
    chance = random.Random(7)
    clouds, bright, stars, large = [], [], [], []
    for number in range(13):
        start, aside, long = chance.uniform(50, 300), chance.uniform(-17, 24), chance.uniform(26, 64)
        place = 50 + (start - 50 + 290 * t) % 290
        path = [at(place + long * step / 5, aside + 7 * math.sin(step * 1.1 + number)) for step in range(6)]
        (clouds if number % 3 else bright).append(ribbon(path, [0.4, 2.8, 4.2, 3.8, 2.2, 0.4]))
    for number in range(58):
        place, aside = 50 + (chance.uniform(0, 290) + 290 * t) % 290, chance.uniform(-24, 36)
        x, y = at(place, aside)
        (large if number % 9 == 0 else stars).append([(x, y)] if number % 9 else line([(x - 1.5, y), (x + 1.5, y)]))
        if number % 9 == 0:
            large.append(line([(x, y - 1.5), (x, y + 1.5)]))
    rim = outline + outline[:1]
    lines = painted(VOID_DARK, *clouds) + painted("37146e", *bright) + painted("7f6bb8", *stars[::2]) + painted(VOID_WHITE, *stars[1::2], *large)
    lines += painted(VOID_MID, ribbon(rim, [4.2] * len(rim))) + painted(VOID_LIGHT, ribbon(rim, [2.3] * len(rim))) + painted(VOID_WHITE, line(outline[:12]))
    out += layer("void of the blade", shaded(painted(VOID, outline), lines), "2a0f55")
    # pieces of the edge go away from it and become small
    pieces = []
    for number in range(16):
        part = (chance.random() + t) % 1.0
        place, size = chance.uniform(70, 320), chance.uniform(2.2, 5.2) * (1 - part)
        x, y = at(place + 8 * part, 40 + 34 * part - 10 * (place > 290))
        if size > 0.8:
            pieces.append([(x - size, y), (x, y - 1.4 * size), (x + 0.8 * size, y), (x - 0.2 * size, y + size)])
    out += layer("pieces of the blade", painted(VOID_DARK, *pieces) + painted(VOID_LIGHT, *[line(each[:3]) for each in pieces]))
    handle = ribbon([at(-GRIP + 22), at(32)], (4.2, 4.2))
    wraps = [line([at(along, -5), at(along + 5, 5)]) for along in range(-36, 30, 7)]
    out += layer("grip", shaded(painted("2c1a24", handle), painted("120a10", *wraps)), EDGE)
    end = [at(-GRIP + 24, -6), at(-GRIP + 12, -11), at(-GRIP + 2, -5), at(-GRIP - 8, 0), at(-GRIP + 2, 5), at(-GRIP + 12, 11), at(-GRIP + 24, 6)]
    ball = [ellipse(*at(-GRIP + 11), 9, 9, 16)] if seen else []
    out += layer("pommel", shaded(painted(PLATE, end, *ball), painted(PLATE_SHINE, line(end[:3])) + painted(VOID_LIGHT, ellipse(*at(-GRIP + 11), 2.6, 2.6, 10))), EDGE)
    wing = [at(30, 0), at(34, 12), at(24, 30), at(8, 46), at(34, 40), at(50, 28), at(60, 16), at(56, 0), at(60, -14), at(50, -24), at(34, -34), at(10, -40), at(25, -26), at(34, -11)]
    lines = painted(PLATE_DARK, [at(30, 0), at(34, 12), at(8, 47), at(36, 41), at(46, 14), at(46, -14), at(34, -35), at(8, -41), at(34, -12)]) + painted(PLATE_SHINE, line([at(36, 40), at(50, 28), at(59, 16)]), line([at(36, -33), at(50, -23), at(59, -14)]))
    wings = [wing]
    if seen:
        wings = [[(px + step * seen[2][0], py + step * seen[2][1]) for px, py in wing] for step in (-6, 0, 6)]
    out += layer("guard", shaded(painted(PLATE, *wings), lines), EDGE)
    # a ring of light goes round a black center, where the guard holds the blade
    x, y = at(48)
    ring = [at(48 + 13 * math.cos(a), 13 * math.sin(a)) if seen else (x + 13 * math.cos(a), y + 13 * math.sin(a)) for a in (step * math.pi / 12 for step in range(25))]
    return out + layer("eye of the void", painted(VOID_MID, ribbon(ring, (4.0, 4.0))) + painted(VOID_LIGHT, ribbon(ring, [1.2 + 1.3 * abs(math.sin(step * math.pi / 12 + 2 * math.pi * t)) for step in range(25)]))
                       + painted(VOID_WHITE, line([ring[int(step + 24 * t) % 24] for step in range(6)])) + painted(VOID, [(x + (px - x) * 0.73, y + (py - y) * 0.73) for px, py in ring[:24]]), EDGE)


def sword_end(bottom):
    """The sword from its end, with the line through it at (0, 0). From the bottom the pommel is the nearest part of it, and
    from the top the point is."""
    front, back = 42, -30
    # the blade is thick in its middle and thin at its two edges
    blade = [(back, 0), (-14, -BLADE_DEEP - 2), (10, -BLADE_DEEP - 2), (front, 0), (10, BLADE_DEEP + 2), (-14, BLADE_DEEP + 2)]
    glow = light_round("light of the blade", [[(x * size, y * (size + 0.9)) for x, y in blade] for size in (1.35, 1.2)], VOID_MID, 46)
    lines = painted(VOID_LIGHT, line(blade + blade[:1]))
    if not bottom:
        # four faces go up to the point, and the light is on the two at the top
        lines = painted(VOID_DARK, [blade[0], blade[1], blade[2], blade[3], (2, 0)]) + lines
        lines += painted(VOID_LIGHT, line([blade[0], (2, 0), blade[3]])) + painted(VOID_MID, line([blade[1], (2, 0), blade[5]]), line([blade[2], (2, 0), blade[4]])) + painted(VOID_WHITE, ellipse(2, 0, 3, 2.4, 10))
    edge = layer("edge of the blade", shaded(painted(VOID, blade), lines), "2a0f55")
    wing = curve([(-42, 0), (-34, -5), (-16, -8), (0, -11), (18, -8), (38, -5), (48, 0), (38, 5), (18, 8), (0, 11), (-16, 8), (-34, 5), (-42, 0)], 3)
    shine = painted(PLATE_DARK, [(-44, 1), (50, 1), (38, 8), (0, 13), (-34, 8)]) + painted(PLATE_SHINE, line([(-34, -3), (-16, -6), (0, -9), (18, -6), (38, -3)]))
    guard = layer("guard", shaded(painted(PLATE, wing), shine), EDGE)
    if not bottom:
        return glow + guard + edge
    ring = [(13 * math.cos(step * math.pi / 12), 8 * math.sin(step * math.pi / 12)) for step in range(25)]
    eye = layer("eye of the void", painted(VOID_MID, ribbon(ring, (3.2, 3.2))) + painted(VOID_LIGHT, line(ring)), EDGE)
    ball = [(0, -13), (9, -9), (13, 0), (9, 9), (0, 13), (-9, 9), (-13, 0), (-9, -9)]
    faces = painted(PLATE_DARK, [(0, 0), (13, 0), (9, 9), (0, 13), (-9, 9)]) + painted(PLATE_LIGHT, [(0, 0), (-13, 0), (-9, -9), (0, -13)])
    faces += painted(PLATE_DEEP, *[line([(0, 0), each]) for each in ball[::2]]) + painted(PLATE_SHINE, line([(-11, -2), (-8, -8), (-1, -11)]))
    pommel = layer("pommel", shaded(painted(PLATE, ball), faces) + painted(VOID_MID, ellipse(0, 0, 5, 5, 14)) + painted(VOID_LIGHT, ellipse(0, 0, 3.4, 3.4, 12)) + painted(VOID_WHITE, ellipse(-1, -1, 1.2, 1.2, 8)), EDGE)
    return glow + edge + guard + eye + pommel


def helmet_front(x, chin):
    """A tall helmet with a crown of points, a narrow opening, and two lights in it."""
    out = []
    for across, up, long, lean in ((-15, -24, 40, -0.34), (15, -24, 40, 0.34), (-8, -32, 50, -0.14), (8, -32, 50, 0.14), (0, -35, 62, 0.0)):
        out += spike("point of the crown", (x + across, chin + up), -math.pi / 2 + lean, long, 4.6)
    shell = [(x + across, y) for across, y in both_sides(curve([(0, chin - 40), (9, chin - 37), (16, chin - 27), (17.5, chin - 14), (14, chin - 2), (7, chin + 7), (0, chin + 13)], 4), 0)]
    lines = painted(PLATE_DARK, [(x + 2, chin - 42), (x + 20, chin - 30), (x + 20, chin), (x + 2, chin + 14), (x + 4, chin - 6)])
    for side in (-1, 1):
        lines += painted(VOID, [(x + side * 2, chin - 17), (x + side * 14, chin - 23), (x + side * 13, chin - 16), (x + side * 3.5, chin - 12)])
        lines += painted(VOID_LIGHT, [(x + side * 4, chin - 16), (x + side * 11.5, chin - 20), (x + side * 10, chin - 16)]) + painted(VOID_WHITE, line([(x + side * 5, chin - 16), (x + side * 9, chin - 18)]))
        lines += painted(PLATE_DEEP, *[line([(x + side * step, chin - 6 + step * 0.3), (x + side * (step - 1.5), chin + 4 - step * 0.2)]) for step in (4, 7, 10)])
    lines += painted(PLATE_SHINE, line([(x - 11, chin - 30), (x - 4, chin - 37)]), line([(x, chin - 24), (x, chin + 10)])) + painted(PLATE_LIGHT, line([(x - 14, chin - 24), (x - 1, chin - 18)]), line([(x + 1, chin - 18), (x + 14, chin - 24)]))
    return out + layer("helmet", shaded(painted(PLATE, shell), lines), EDGE) + light_round("light of the eyes", [ellipse(x - 8, chin - 17, 9, 6, 16), ellipse(x + 8, chin - 17, 9, 6, 16)], VOID_MID, 70)


def helmet_back(x, chin):
    out = []
    for across, up, long, lean in ((0, -35, 62, 0.0), (-8, -32, 50, -0.14), (8, -32, 50, 0.14), (-15, -24, 40, -0.34), (15, -24, 40, 0.34)):
        out += spike("point of the crown", (x + across, chin + up), -math.pi / 2 + lean, long, 4.6)
    shell = [(x + across, y) for across, y in both_sides(curve([(0, chin - 40), (9, chin - 37), (16, chin - 27), (17.5, chin - 12), (19, chin + 4), (0, chin + 8)], 4), 0)]
    return out + layer("helmet", shaded(painted(PLATE, shell), painted(PLATE_DARK, [(x + 2, chin - 42), (x + 20, chin - 30), (x + 22, chin + 9), (x + 4, chin + 9)], *[line([(x - 19, row), (x, row + 4), (x + 19, row)]) for row in (chin - 14, chin - 6)]) + painted(PLATE_SHINE, line([(x - 11, chin - 30), (x - 4, chin - 37)]), line([(x, chin - 38), (x, chin + 4)]))), EDGE)


def helmet_side(x, chin):
    """The helmet that looks to the left. Its points go up and back."""
    out = []
    for across, up, long, lean in ((-9, -31, 40, -0.16), (14, -22, 44, 0.62), (8, -30, 54, 0.34), (0, -35, 62, 0.08)):
        out += spike("point of the crown", (x + across, chin + up), -math.pi / 2 + lean, long, 4.6)
    shell = curve([(x - 4, chin - 38), (x + 7, chin - 37), (x + 16, chin - 28), (x + 19, chin - 14), (x + 20, chin + 2), (x + 8, chin + 3), (x - 2, chin + 5), (x - 13, chin + 13), (x - 15, chin + 2), (x - 20, chin - 10), (x - 17, chin - 22), (x - 12, chin - 33), (x - 4, chin - 38)], 4)
    lines = painted(PLATE_DARK, [(x + 4, chin - 40), (x + 22, chin - 30), (x + 23, chin + 5), (x + 2, chin + 6), (x + 6, chin - 14)])
    lines += painted(VOID, [(x - 20, chin - 19), (x - 3, chin - 23), (x - 4, chin - 16), (x - 19, chin - 12)]) + painted(VOID_LIGHT, [(x - 18, chin - 17), (x - 6, chin - 20), (x - 8, chin - 16), (x - 18, chin - 14)]) + painted(VOID_WHITE, line([(x - 17, chin - 16), (x - 10, chin - 18)]))
    lines += painted(PLATE_DEEP, *[line([(x - 14 + step, chin - 7), (x - 11 + step, chin + 6)]) for step in (0, 4, 8)]) + painted(PLATE_SHINE, line([(x - 13, chin - 29), (x - 5, chin - 36)])) + painted(PLATE_LIGHT, line([(x - 18, chin - 21), (x - 3, chin - 25), (x + 12, chin - 20)]))
    return out + layer("helmet", shaded(painted(PLATE, shell), lines), EDGE) + light_round("light of the eyes", [ellipse(x - 14, chin - 16, 11, 7, 18)], VOID_MID, 70)


def cape(points, folds):
    """A cape with a torn end."""
    return layer("cape", shaded(painted(CLOTH, points), painted(CLOTH_DEEP, *[ribbon(each, (1.0, 4.5)) for each in folds]) + painted(CLOTH_LIGHT, *[line([(px - 4, py) for px, py in each]) for each in folds])), EDGE)


def torn(left, right, y, teeth, deep, seed):
    """The torn end of the cape from the right to the left."""
    chance = random.Random(seed)
    out = []
    for step in range(teeth + 1):
        x = right + (left - right) * step / teeth
        out += [(x, y - chance.uniform(0, deep)), (x + (left - right) / teeth * 0.5, y + chance.uniform(0, deep * 0.6))]
    return out[:-1]


def cuirass(x, ground, back=False):
    top, hip, = ground - SHOULDER_HIGH, ground - HIP_HIGH
    out = []
    for side in (-1, 1):
        for at, (across, long) in enumerate(((27, 50), (14, 60))):
            plate = [(x + side * (across - 11), hip - 12), (x + side * (across + 11), hip - 12), (x + side * (across + 14), hip + long * 0.55), (x + side * (across + 3), hip + long), (x + side * (across - 10), hip + long * 0.5)]
            lines = painted(PLATE_DARK, [(x + side * across + 1, hip - 14), (x + side * across + 18, hip - 14), (x + side * across + 18, hip + long), (x + side * across + 3, hip + long)]) + painted(PLATE_SHINE, line([plate[0], plate[4]] if side > 0 else [plate[1], plate[2]])) + painted(PLATE_DEEP, line([(x + side * (across - 11), hip + 10), (x + side * (across + 13), hip + 12)]))
            out += layer("plate of the hip", shaded(painted(PLATE, plate), lines), EDGE)
    half = curve([(9, top - 10), (26, top - 9), (47, top + 2), (49, top + 20), (42, top + 44), (32, top + 64), (28, hip - 16), (0, hip - 6)], 4)
    shape = [(x + across, y) for across, y in both_sides(half, 0)]
    lines = painted(PLATE_DARK, [(x + 6, top - 12), (x + 54, top), (x + 46, top + 50), (x + 30, hip), (x + 6, hip), (x + 10, top + 40)])
    for row in range(5):
        y = top + 52 + row * 8.5
        lines += painted(PLATE_DEEP, line([(x - 44, y - 4), (x, y + 7), (x + 44, y - 4)])) + painted(PLATE_LIGHT, line([(x - 34, y), (x, y + 9)]))
    for side in (-1, 1):
        lines += painted(PLATE_DEEP, line(curve([(x + side * 2, top + 44), (x + side * 22, top + 42), (x + side * 38, top + 30), (x + side * 45, top + 12)], 4)))
        lines += painted(PLATE_LIGHT, line(curve([(x + side * 8, top + 4), (x + side * 24, top + 2), (x + side * 38, top + 8)], 4)))
    lines += painted(PLATE_SHINE, line([(x, top - 4), (x, top + 46)]))
    if not back:
        cracks = [[(x + 12, top + 18), (x + 22, top + 12), (x + 25, top + 20), (x + 37, top + 15)], [(x - 11, top + 22), (x - 21, top + 28), (x - 25, top + 22), (x - 36, top + 30)], [(x + 3, top + 32), (x + 7, top + 44), (x + 2, top + 54), (x + 6, top + 66)], [(x - 6, top + 10), (x - 11, top + 2), (x - 20, top + 4)]]
        lines += painted(VOID_MID, *[ribbon(each, (2.0, 0.8)) for each in cracks]) + painted(VOID_LIGHT, *[line(each) for each in cracks])
    out += layer("cuirass", shaded(painted(PLATE, shape), lines), EDGE)
    if not back:
        ring = [(x + 11 * math.cos(a), top + 21 + 11 * math.sin(a)) for a in (step * math.pi / 12 for step in range(25))]
        out += layer("heart of the void", painted(VOID_LIGHT, ribbon(ring, (2.4, 2.4))) + painted(VOID, ellipse(x, top + 21, 9, 9, 22)) + painted(VOID_WHITE, line(ring[14:20])) + painted(VOID_MID, ribbon([(x - 6, top + 23), (x, top + 19), (x + 6, top + 20)], (0.5, 1.4))), EDGE)
    gorget = [(x - 21, top - 6), (x - 15, top - 20), (x + 15, top - 20), (x + 21, top - 6), (x, top + 5)]
    return out + layer("gorget", shaded(painted(PLATE, gorget), painted(PLATE_DARK, [(x + 2, top - 22), (x + 17, top - 20), (x + 24, top - 5), (x + 2, top + 6)]) + painted(PLATE_SHINE, line([(x - 18, top - 9), (x - 13, top - 18)]))), EDGE)


# His sword arm and his sword have one place in the room: to the side of him, to his front, and down from his shoulders.
# The hand is at his right hip. The sword points ahead and down across his body, and its point is near the floor below his
# left shoulder
SWORD_SHOULDER, SWORD_ELBOW, SWORD_WRIST, SWORD_HOLD = (-50, 0, 12), (-66, -22, 58), (-64, 22, 85), (-62, 30, 95)
SWORD_WAY = (0.318, 0.85, 0.419)


def sword_arm(x, top, yaw, palm):
    """The arm, the blade, the handle and the hand from the yaw `yaw`. 0 is his front, and 270 is his left side."""
    cosine, sine = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))

    def seen(place):
        return x + place[0] * cosine + place[1] * sine, top + place[2]

    # the edge of the blade is down. Its way is square to the way of the sword, and the way through it is square to both
    long, edge = SWORD_WAY, [-SWORD_WAY[2] * part for part in SWORD_WAY]
    edge[2] += 1
    size = math.sqrt(sum(part * part for part in edge))
    edge = [part / size for part in edge]
    through = (long[1] * edge[2] - long[2] * edge[1], long[2] * edge[0] - long[0] * edge[2], long[0] * edge[1] - long[1] * edge[0])
    ways = [(way[0] * cosine + way[1] * sine, way[2]) for way in (long, edge, through)]
    if yaw == 135:
        # from here the sword has to go across behind him, or it does not look like one that is across his body
        ways = [(-across, down) for across, down in ways]
    angle, hold, wrist = math.atan2(ways[0][1], ways[0][0]), seen(SWORD_HOLD), seen(SWORD_WRIST)
    sword = void_sword(hold, angle, seen=ways)
    at = sword.index("new-layer grip")
    return gauntlet(seen(SWORD_SHOULDER), wrist, 1, seen(SWORD_ELBOW)), sword[:at], sword[at:], grip("sword hand", wrist, hold, angle, palm, IRON_HAND, HAND_SIZE)


def front(x, ground):
    """From the front. The sword comes to us across his body, and it thus shows short."""
    top, hip, chin = ground - SHOULDER_HIGH, ground - HIP_HIGH, ground - CHIN
    edge = [(x - 40, top + 4), (x + 40, top + 4), (x + 66, top + 90), (x + 74, ground - 30)] + torn(x - 74, x + 74, ground - 14, 9, 26, 3) + [(x - 74, ground - 30), (x - 66, top + 90)]
    arm, blade, handle, closed = sword_arm(x, top, 0, True)
    out = cape(edge, [[(x + 46, top + 60), (x + 60, ground - 26)], [(x - 46, top + 60), (x - 60, ground - 26)], [(x + 4, hip + 40), (x + 2, ground - 20)]])
    for side in (-1, 1):
        out += greave((x + side * HIPS, hip), (x + side * 27, ground - ANKLE), -side, 0)
    out += cuirass(x, ground)
    free = (x + 78, top + 109)
    out += gauntlet((x + 50, top + 12), free, -1) + hand("free hand", free, math.pi / 2, 1, IRON_HAND, HAND_SIZE)
    # the plates of a shoulder are over its arm
    out += arm + pauldron(x - 53, top + 6, -1) + pauldron(x + 53, top + 6, 1) + helmet_front(x, chin)
    return out + blade + handle + closed


def rear(x, ground):
    """From behind. His body is before the sword."""
    top, hip, chin = ground - SHOULDER_HIGH, ground - HIP_HIGH, ground - CHIN
    arm, blade, handle, closed = sword_arm(x, top, 180, False)
    out = blade + handle + arm + closed
    for side in (-1, 1):
        out += greave((x + side * HIPS, hip), (x + side * 27, ground - ANKLE), -side, 0)
    out += cuirass(x, ground, True)
    free = (x - 78, top + 109)
    out += gauntlet((x - 50, top + 12), free, 1) + hand("free hand", free, math.pi / 2, 0, IRON_HAND, HAND_SIZE)
    edge = [(x - 38, top), (x + 38, top), (x + 54, top + 80), (x + 62, ground - 34)] + torn(x - 62, x + 62, ground - 18, 8, 28, 11) + [(x - 62, ground - 34), (x - 54, top + 80)]
    out += cape(edge, [[(x + step * 0.5, top + 16), (x + step, ground - 30)] for step in (-44, -18, 8, 34)])
    return out + pauldron(x - 53, top + 6, -1, None) + pauldron(x + 53, top + 6, 1, None) + helmet_back(x, chin)


def aslant(x, ground, yaw):
    """From between two of the other views, at the yaw 45, 135, 225 or 315."""
    top, hip, chin = ground - SHOULDER_HIGH, ground - HIP_HIGH, ground - CHIN
    cosine, sine = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
    before, way = cosine > 0, 1 if sine > 0 else -1
    look = way if before else None

    def turned(lines):
        # the cape has its places for a view to the left
        return lines if way < 0 else moved(lines, lambda px, py: (2 * x - px, py))

    def shoulder(side, far):
        middle = x + side * 53 * cosine
        plates = pauldron(middle, top + 6, 1 if middle > x else -1, look)
        return moved(plates, lambda px, py: (middle + 0.78 * (px - middle), py)) if far else plates

    arm, blade, handle, closed = sword_arm(x, top, yaw, yaw == 315)
    wrist = (x + 78 * cosine, top + 109)
    free = gauntlet((x + 50 * cosine, top + 12), wrist, -1 if wrist[0] > x else 1) + hand("free hand", wrist, math.pi / 2, 1 if before else 0, IRON_HAND, HAND_SIZE)
    # the side of him that is nearer to us: 1 is his left one
    near = -way
    legs = []
    for side in (-near, near):
        legs += greave((x + side * HIPS * cosine, hip), (x + side * 27 * cosine, ground - ANKLE), -way, way)
    chest = moved(cuirass(x, ground, not before), half_turned(x, 49, 30, way=way if before else -way))
    if before:
        edge = [(x - 20, top + 4), (x + 40, top + 4), (x + 70, top + 90), (x + 80, ground - 30)] + torn(x - 34, x + 80, ground - 14, 7, 26, 3) + [(x - 34, ground - 30), (x - 30, top + 90)]
        hung = turned(cape(edge, [[(x + 44, top + 60), (x + 62, ground - 26)], [(x + 30, top + 60), (x + 36, ground - 26)], [(x + 8, hip + 40), (x + 8, ground - 20)]]))
        head = moved(helmet_front(x + 6 * way, chin), half_turned(x + 6 * way, 18, 17, 0.62, way))
        if near > 0:
            return hung + blade + handle + arm + closed + shoulder(-1, True) + legs + chest + free + shoulder(1, False) + head
        return hung + free + shoulder(1, True) + legs + chest + head + arm + blade + handle + closed + shoulder(-1, False)
    edge = [(x - 12, top), (x + 38, top), (x + 58, top + 80), (x + 76, ground - 34)] + torn(x - 30, x + 76, ground - 18, 7, 28, 11) + [(x - 30, ground - 34), (x - 24, top + 80)]
    hung = turned(cape(edge, [[(x + 14 + step * 0.4, top + 16), (x + 24 + step, ground - 30)] for step in (-36, -12, 14, 36)]))
    head = moved(helmet_back(x + 2 * way, chin), half_turned(x + 2 * way, 18, 17, 0.62, -way))
    if near > 0:
        return blade + handle + arm + closed + legs + chest + shoulder(-1, True) + hung + free + shoulder(1, False) + head
    return blade + handle + free + shoulder(1, True) + legs + chest + hung + head + arm + closed + shoulder(-1, False)


def body_side(x, top, hip):
    """The cuirass and the plates of the hip from his left side."""
    out = []
    for across, long in ((12, 50), (-8, 58)):
        plate = [(x + across - 14, hip - 12), (x + across + 13, hip - 12), (x + across + 16, hip + long * 0.5), (x + across + 1, hip + long), (x + across - 15, hip + long * 0.5)]
        out += layer("plate of the hip", shaded(painted(PLATE, plate), painted(PLATE_DARK, [(x + across + 2, hip - 14), (x + across + 18, hip - 14), (x + across + 18, hip + long), (x + across + 1, hip + long)]) + painted(PLATE_SHINE, line([plate[0], plate[4]])) + painted(PLATE_DEEP, line([(x + across - 15, hip + 11), (x + across + 15, hip + 11)]))), EDGE)
    shape = curve([(x - 6, top - 10), (x - 22, top + 2), (x - 32, top + 24), (x - 27, top + 46), (x - 20, top + 62), (x - 19, hip - 12), (x + 19, hip - 12), (x + 20, top + 62), (x + 29, top + 34), (x + 27, top + 8), (x + 13, top - 10)], 4)
    lines = painted(PLATE_DARK, [(x + 6, top - 12), (x + 34, top + 4), (x + 32, top + 50), (x + 22, hip), (x + 4, hip), (x + 8, top + 40)])
    for row in range(5):
        y = top + 52 + row * 8.5
        lines += painted(PLATE_DEEP, line([(x - 30, y + 4), (x + 30, y - 2)])) + painted(PLATE_LIGHT, line([(x - 24, y + 6), (x, y + 4)]))
    lines += painted(PLATE_SHINE, line(curve([(x - 20, top + 6), (x - 28, top + 22), (x - 25, top + 40)], 4))) + painted(VOID_MID, ribbon([(x - 32, top + 20), (x - 18, top + 26), (x - 14, top + 18), (x - 3, top + 30)], (2.2, 0.8))) + painted(VOID_LIGHT, line([(x - 31, top + 20), (x - 18, top + 26), (x - 14, top + 18), (x - 3, top + 30)]))
    return out + layer("cuirass", shaded(painted(PLATE, shape), lines), EDGE)


def throat_side(x, top):
    """The plate of the throat from the side."""
    throat = [(x - 20, top + 4), (x - 19, top - 16), (x - 12, top - 24), (x + 16, top - 22), (x + 20, top - 2), (x + 4, top + 6)]
    lines = painted(PLATE_DARK, [(x + 2, top - 25), (x + 22, top - 24), (x + 22, top), (x + 3, top + 7)]) + painted(PLATE_SHINE, line([(x - 17, top - 14), (x - 17, top + 1)]))
    return layer("gorget", shaded(painted(PLATE, throat), lines), EDGE)


def profile(x, ground):
    """His left side, with the sword ahead of him."""
    top, hip, chin = ground - SHOULDER_HIGH, ground - HIP_HIGH, ground - CHIN
    edge = [(x + 2, top), (x + 24, top + 2), (x + 44, top + 80), (x + 62, ground - 40)] + torn(x + 14, x + 64, ground - 16, 5, 24, 5) + [(x + 12, top + 110)]
    arm, blade, handle, closed = sword_arm(x, top, 270, True)
    out = blade + handle + arm + closed + cape(edge, [[(x + 22, top + 30), (x + 38, ground - 34)], [(x + 32, top + 60), (x + 54, ground - 34)]])
    for across in (8, 0):
        out += greave((x + across, hip), (x + across + 2, ground - ANKLE), 1, -1)
    out += body_side(x, top, hip)
    wrist = (x - 10, top + 97)
    return out + throat_side(x, top) + helmet_side(x - 5, chin) + gauntlet((x + 1, top + 14), wrist, -1) + hand("near hand", wrist, 1.9, 1, IRON_HAND, HAND_SIZE) + pauldron(x + 4, top + 10, 1, -1, True)


def dressed():
    wide, high, ground = 1290, 520, 490
    out = ["; void_knight_dressed: drawn by rpx", "new-sprite %d %d" % (wide, high), "contour"] + painted("8f8c94", [(0, 0), (wide, 0), (wide, high), (0, high)])
    for x, half in ((455, 96), (710, 70), (925, 30), (1135, 90)):
        out += painted("6f6c76", ellipse(x, ground + 2, half, 7, 34))
    # a man of the height of the other fighters
    out += figure.standing(925, ground)
    return out + front(455, ground) + profile(710, ground) + rear(1135, ground)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    written(sys.argv[1], dressed())

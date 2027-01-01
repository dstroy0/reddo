# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The magic that strikes: a meteor, spikes of stone, blades of light, and a wave. Each gives the layers of a frame at the part `t`."""

import math
import random

from macro_layers import curve, ellipse, line, painted, ribbon, shaded
from magic_parts import EDGE, GROUND, MIDDLE, drawn, layer, part, puffs, put, ring, smooth, spark, sprung, stone, thrown

HOT = ("5a1208", "b8300c", "f0701a", "ffb838", "fff2b0")
ROCK = ("231a1c", "43343a", "6c565a", "9a8280")


def meteor(t, frame, hot=HOT, rock_tones=ROCK, smokes=("2c2428", "4c4046", "6e6066")):
    """A stone falls from the sky with a tail of fire. It breaks on the ground and leaves a hole that glows."""
    hit, chance = 0.40, random.Random(7)
    down = part(t, 0.0, hit) ** 1.7
    after = (t - hit) / (1 - hit)
    x, y = 226 - 106 * down, -34 + (GROUND - 8 + 34) * down
    way = math.atan2(GROUND + 26, -106)
    back = (-math.cos(way), -math.sin(way))
    falls = t < hit
    mark = smooth(part(t, 0.04, 0.3)) * (1 - part(t, hit, hit + 0.03))
    out = layer("mark", drawn((hot[1], [ring(MIDDLE, GROUND, 52 - 14 * mark, 15 - 4 * mark, 1.2)]), (hot[3], [ring(MIDDLE, GROUND, 34 - 20 * part(t, 0.05, hit), 10 - 6 * part(t, 0.05, hit), 0.9)])) if mark > 0.05 else [], 210 * mark)
    cool = part(after, 0.35, 1.0)
    hole = []
    if after >= 0:
        grow = smooth(after / 0.10)
        hole = drawn((rock_tones[0], [ellipse(MIDDLE, GROUND + 1, 50 * grow, 13 * grow, 32)]), (rock_tones[1], [ellipse(MIDDLE, GROUND + 2, 43 * grow, 10 * grow, 32)]),
                     (hot[1] if cool < 0.6 else hot[0], [ellipse(MIDDLE, GROUND + 3, 33 * grow * (1 - 0.25 * cool), 7 * grow * (1 - 0.25 * cool), 28)]),
                     (hot[2] if cool < 0.35 else hot[1], [ellipse(MIDDLE, GROUND + 3, 24 * grow * (1 - 0.6 * cool), 4.8 * grow * (1 - 0.6 * cool), 24)] if cool < 0.9 else []),
                     (hot[4] if cool < 0.1 else hot[3], [ellipse(MIDDLE, GROUND + 3, 14 * grow * (1 - cool), 2.6 * grow * (1 - cool), 20)] if cool < 0.5 else []))
        cracks = []
        for number in range(9):
            angle, long = 2 * math.pi * number / 9 + 0.3, 60 + 22 * (number % 3)
            cracks.append(ribbon([(MIDDLE + far * long * grow * math.cos(angle + 0.12 * math.sin(7 * far + number)), GROUND + 1 + far * 0.26 * long * grow * math.sin(angle + 0.12 * math.sin(7 * far + number))) for far in (0.5, 0.66, 0.84, 1.0)], [1.9, 1.4, 1.0, 0.3]))
        hole = painted(hot[1] if cool < 0.3 else rock_tones[1], *cracks) + hole
    out += layer("hole", hole, 255 * (1 - part(t, 0.92, 1.0)))
    tail = []
    if falls and y > -30:
        for tone, wide, long in ((hot[0], 25, 150), (hot[1], 21, 122), (hot[2], 16, 92), (hot[3], 10.5, 62), (hot[4], 5.5, 36)):
            path, widths = [], []
            for step in range(10):
                far = step / 9
                sway = 5.5 * far * math.sin(9 * far - 2.3 * frame + wide)
                path.append((x + back[0] * long * far - back[1] * sway, y + back[1] * long * far + back[0] * sway))
                widths.append(wide * (1 - far) ** 0.75 * (1 + 0.10 * math.sin(4 * frame + 6 * step)) + 0.3)
            tail += painted(tone, ribbon(path, widths))
        tail += painted(hot[3], *[spark(x + back[0] * far + chance.uniform(-16, 16), y + back[1] * far + chance.uniform(-16, 16), chance.uniform(1, 2.4)) for far in (20 + 14 * number + 9 * ((frame * 5 + number * 3) % 4) for number in range(9))])
    out += layer("tail", tail)
    rock = []
    if falls:
        turn, shape = 0.45 * frame, stone(3, 11, 0.16)
        rock = painted(rock_tones[1], put(shape, x, y, 19, turn))
        inside = painted(rock_tones[2], put(shape, x - 4, y - 6, 14, turn)) + painted(rock_tones[0], *[put(ellipse(0, 0, size, size * 0.8, 10), *put([(a, b)], x, y, 1, turn)[0]) for a, b, size in ((-7, 4, 4), (6, -7, 3.2), (4, 8, 2.6))])
        inside += painted(hot[2], *[line(put(way_of, x, y, 1, turn)) for way_of in ([(-16, -3), (-6, -6), (1, 0), (13, 3)], [(1, 0), (-2, 9), (3, 17)], [(-6, -6), (-4, -16)])])
        rock = shaded(rock, inside + painted(hot[3], ribbon([(x - back[0] * 15 - back[1] * s, y - back[1] * 15 + back[0] * s) for s in (-17, -9, 0, 9, 17)], [2.5, 4.5, 5.5, 4.5, 2.5])) + painted(hot[4], ribbon([(x - back[0] * 18 - back[1] * s, y - back[1] * 18 + back[0] * s) for s in (-10, 0, 10)], [1, 2.6, 1])))
    out += layer("rock", rock, outline=EDGE)
    blast = []
    if 0 <= after < 0.5:
        at, count = after / 0.5, 30
        places = []
        for number in range(count):
            angle, far = chance.uniform(-math.pi * 0.98, -math.pi * 0.02), chance.uniform(0.12, 1.0)
            reach = 92 * far * (1 - (1 - at) ** 2.6)
            places.append((MIDDLE + reach * math.cos(angle) * 1.1, GROUND - 2 + reach * math.sin(angle) * 1.15 - 12 * at, (28 - 13 * far) * (0.5 + smooth(at / 0.25) * 0.7) * (1 - smooth((at - 0.45) / 0.55))))
        blast = puffs(places, hot if at < 0.35 else hot[:4] if at < 0.6 else hot[:3])
    smoke = []
    if 0.22 < after < 1:
        at = (after - 0.22) / 0.78
        for number in range(16):
            far = random.Random(number).uniform(-1, 1)
            smoke.append((MIDDLE + 52 * far * (0.7 + 0.5 * at), GROUND - 18 - (58 + 30 * math.cos(2.2 * number)) * at ** 0.8 - 20 * (1 - abs(far)), (13 + 5 * math.sin(number)) * smooth(at / 0.2) * (1 - 0.85 * smooth((at - 0.35) / 0.65))))
    out += layer("smoke", puffs(smoke, smokes), 190 * (1 - part(after, 0.55, 1.0)))
    out += layer("blast", blast)
    out += layer("wave on the ground", drawn((hot[3], [ring(MIDDLE, GROUND, 24 + 96 * smooth(after / 0.35), 7 + 25 * smooth(after / 0.35), 3.2 * (1 - after / 0.35) + 0.4)]), (hot[4], [ring(MIDDLE, GROUND, 18 + 80 * smooth(after / 0.35), 5 + 21 * smooth(after / 0.35), 1.6 * (1 - after / 0.35) + 0.3)])) if 0 <= after < 0.35 else [], 230)
    bits = thrown(random.Random(3), after, 0.0, 26, (120, 330), 560.0, 1.15) if after > 0 else []
    flying = sum((painted(rock_tones[1 + number % 2], put(stone(number, 6, 0.3), px, py, (2.2 + 2.6 * ((number * 7) % 5) / 4), 9 * age + number)) for px, py, age, number in bits), [])
    out += layer("stones", flying, 255 * (1 - part(after, 0.75, 1.0)), outline=EDGE if flying else None)
    flash = 1 - part(after, 0.0, 0.09)
    return out + layer("flash", drawn((hot[4], [ellipse(MIDDLE, GROUND - 14, 62 * flash, 46 * flash, 28)] + [spark(MIDDLE, GROUND - 14, 100 * flash)]), ("ffffff", [ellipse(MIDDLE, GROUND - 12, 38 * flash, 29 * flash, 24)])) if 0 <= after and flash > 0.05 else [], 240)


EARTH = ("2e1e14", "553a26", "86603e", "b88c5c", "e6c48e")


def stone_spikes(t, frame, earth=EARTH, glow="f09030", cloud=("5c4632", "8c7050", "b89a72")):
    """Spikes of stone come out of the ground one after another, in a line to the right. Each goes back down."""
    places, chance = [], random.Random(12)
    for number in range(9):
        places.append((22 + 20.5 * number, GROUND + 4 * math.sin(number * 2.4), (38 + 9.5 * number + 11 * math.sin(3 * number)) * 1.05, 9 + 0.9 * number, 0.09 * math.sin(5 * number) + 0.12, 0.05 + 0.062 * number, number))
    crack, back, front, dust, pebbles = [], [], [], [], []
    head = 22 + 20.5 * 9.2 * part(t, 0.0, 0.60)
    line_of = [(x, GROUND + 3 + 3 * math.sin(x * 0.19) + 2 * math.sin(x * 0.43)) for x in range(14, int(max(16, head)), 7)]
    if len(line_of) > 2:
        crack = drawn((earth[0], [ribbon(line_of, [3.4] * (len(line_of) - 1) + [0.4])]), (glow, [ribbon(line_of, [1.3] * (len(line_of) - 1) + [0.3])]))
    for x, y, high, wide, lean, start, number in places:
        up = sprung(part(t, start, start + 0.16)) * (1 - smooth(part(t, 0.74 + 0.018 * number, 0.90 + 0.018 * number)))
        if up > 0.02:
            for aside, share, thick in ((-0.95, 0.50, 0.72), (0.85, 0.46, 0.70), (0, 1, 1)):
                tall, half, tilt = high * share * up, wide * thick, lean + 0.42 * aside
                foot = x + aside * wide * 0.9
                tip = (foot + tall * math.sin(tilt), y - tall * math.cos(tilt))
                shape = [(foot - half, y + 3), (foot - half * 0.72 + (tip[0] - foot) * 0.34, y - tall * 0.36), (foot - half * 0.30 + (tip[0] - foot) * 0.72, y - tall * 0.74), tip, (foot + half * 0.42 + (tip[0] - foot) * 0.66, y - tall * 0.62), (foot + half * 0.86 + (tip[0] - foot) * 0.28, y - tall * 0.26), (foot + half, y + 3)]
                ridge = (foot + 0.1 * half + (tip[0] - foot) * 0.45, y - tall * 0.42)
                marks = painted(earth[1], [tip, ridge, (foot + half * 0.2, y + 4), (foot + half * 1.2, y + 4), (foot + half * 1.4 + (tip[0] - foot), y - tall * 0.5)])
                marks += painted(earth[3], line([(foot - half * 0.52 + (tip[0] - foot) * 0.36, y - tall * 0.36), (foot - half * 0.16 + (tip[0] - foot) * 0.74, y - tall * 0.74), tip])) + painted(earth[4], line([(tip[0] - 1, tip[1] + 3), (tip[0], tip[1] + 1)]))
                marks += painted(earth[0], line([(foot + half * 0.1, y - tall * 0.16), (foot + half * 0.55, y - tall * 0.24)]), line([(foot - half * 0.5, y - tall * 0.12), (foot - half * 0.05, y - tall * 0.2)]))
                one = ["tool-opacity 255"] + shaded(painted(earth[2], shape), marks)
                if aside:
                    back += painted(EDGE, put([(a, b) for a, b in shape], 0, 0)) + painted(earth[1], shape) + painted(earth[2], [shape[0], shape[1], shape[2], tip, ridge])
                else:
                    front.append((number, one))
        burst = part(t, start, start + 0.22)
        if 0 < burst < 1:
            dust += [(x + chance.uniform(-1, 1) * (10 + 20 * burst), y - 3 - chance.uniform(0, 20) * burst, (4 + 6 * chance.random()) * math.sin(math.pi * min(1.0, burst + 0.15))) for _ in range(5)]
            for px, py, age, which in thrown(random.Random(number), (t - start) * 2.1, 0.0, 7, (90, 210), 560.0, 0.7, x, y):
                pebbles.append(put(stone(which, 5, 0.3), px, py, 1.5 + which % 3, 12 * age))
    out = layer("crack", crack, 255 * (1 - part(t, 0.86, 1.0))) + layer("small spikes", back, 255)
    for number in range(9):
        lines = next((one for which, one in front if which == number), [])
        out += layer("spike %d" % (number + 1), lines, outline=EDGE if lines else None)
    return out + layer("dust", puffs(dust, cloud), 190) + layer("pebbles", painted(earth[3], *pebbles) if pebbles else [], outline=earth[0] if pebbles else None)


LIGHT = ("7a5410", "d89a26", "ffd65c", "fff0ac", "ffffff")


def light_blade(x, y, turn, size, wide=1.0, bright=0, light=LIGHT, shape="sword"):
    """A sword of light with its point up at a turn of 0. `wide` is how much of its flat side we see. `shape` is a sword, or a lance of ice."""
    def at(*places):
        return put([(a * wide, b) for a, b in places], x, y, size, turn)

    if shape == "lance":
        out = painted(light[0], at((-1.2, 24), (-6.4, 2), (-4.6, -20), (0, -39), (5.2, -18), (6.0, 4), (1.6, 24))) + painted(light[2], at((-0.6, 21), (-5, 2), (-3.4, -19), (0, -35), (3.8, -17), (4.6, 4), (1.0, 21)))
        return out + painted(light[3], at((-0.6, 21), (-5, 2), (-3.4, -19), (0, -35), (-0.8, 0))) + painted(light[4], line(at((-0.8, 16), (-0.8, 0), (0, -33)))) + painted(light[4 if bright else 1], at((1.4, 12), (3.4, 2), (2.2, -10)))
    out = painted(light[1], at((-4.4, 8), (-4.4, -26), (0, -36), (4.4, -26), (4.4, 8))) + painted(light[2 + (bright > 0)], at((-3.2, 8), (-3.2, -25.5), (0, -33.5), (3.2, -25.5), (3.2, 8)))
    out += painted(light[4], at((-1.1, 7), (-1.1, -25), (0, -31), (1.1, -25), (1.1, 7)))
    out += painted(light[1], at((-10, 7), (-8, 11.5), (8, 11.5), (10, 7), (4, 8.4), (-4, 8.4))) + painted(light[3], line(at((-8, 9), (8, 9))))
    return out + painted(light[0], at((-1.9, 11), (1.9, 11), (1.9, 21), (-1.9, 21))) + painted(light[2], ellipse(*at((0, 23.5))[0], 2.8 * size, 2.8 * size, 10))


def spirit_blades(t, frame, light=LIGHT, shape="sword"):
    """Seven swords of light come, go round in a circle, turn to the right, and fly one after another."""
    count, middle = 7, (82, 118)
    far, near, trails, hits, sparks = [], [], [], [], []
    target = (214, 126)
    for number in range(count):
        born = smooth(part(t, 0.015 * number, 0.10 + 0.015 * number))
        angle = 2 * math.pi * number / count + 2 * math.pi * 1.15 * smooth(part(t, 0.02, 0.52)) + 0.6
        x, y = middle[0] + 54 * math.cos(angle), middle[1] + 20 * math.sin(angle) + 4 * math.sin(6 * t * math.pi + number)
        depth, turn = math.sin(angle), 0.0
        # they make a fan, with each point to the target
        fan, leave = smooth(part(t, 0.46, 0.58)), 0.60 + 0.037 * number
        place = (44 + 5 * abs(number - 3), 118 + 25 * (number - 3))
        x, y = x + (place[0] - x) * fan, y + (place[1] - y) * fan
        turn = math.atan2(target[1] - y, target[0] - x) + math.pi / 2
        turn *= fan
        wide = (0.45 + 0.55 * abs(math.cos(angle))) * (1 - fan) + fan
        gone = part(t, leave, leave + 0.085) ** 1.6
        if gone >= 1:
            age = part(t, leave + 0.085, leave + 0.24)
            if age < 1:
                spot = (target[0] - 6, target[1] + 7 * math.sin(2.3 * number))
                hits.append(spark(*spot, 26 * (1 - age) + 1))
                hits.append(ring(*spot, 4 + 26 * smooth(age), 6 + 34 * smooth(age), 1.8 * (1 - age) + 0.3))
                sparks += [spark(spot[0] - (10 + 60 * age) * math.cos(a), spot[1] + (10 + 60 * age) * math.sin(a), 2.6 * (1 - age) + 0.4) for a in (-1.1 + 0.37 * step + 0.2 * number for step in range(7))]
            continue
        x, y = x - 9 * math.sin(math.pi * part(t, leave - 0.05, leave)) + (target[0] - 24 - x) * gone, y + (target[1] - y) * gone
        if gone > 0.02:
            back = (x - math.sin(turn) * 90 * gone, y + math.cos(turn) * 90 * gone)
            trails += [ribbon([(x, y), back], (4.2, 0.3))]
        one = light_blade(x, y, turn, 0.82 * born * (1 + 0.10 * depth * (1 - fan)), wide, gone > 0, light, shape) if born > 0.05 else []
        (near if depth * (1 - fan) >= -0.01 else far).append((depth, one))
    circle = smooth(part(t, 0.0, 0.14)) * (1 - smooth(part(t, 0.50, 0.62)))
    floor = []
    if circle > 0.03:
        floor = drawn((light[1], [ring(middle[0], GROUND - 10, 64 * circle, 18 * circle, 1.5)]), (light[2], [ring(middle[0], GROUND - 10, 50 * circle, 14 * circle, 0.8)] + [
            [(middle[0] + far_out * circle * math.cos(a + wide), GROUND - 10 + 0.28 * far_out * circle * math.sin(a + wide)) for far_out, wide in ((50, -0.07), (64, 0), (50, 0.07))] for a in (2 * math.pi * step / 12 + 2 * t for step in range(12))]))
    out = layer("circle", floor, 220) + layer("far blades", sum((one for _, one in sorted(far, key=lambda each: each[0])), []), 200)
    glow = [ellipse(middle[0], middle[1], 34 * circle, 50 * circle, 28), ellipse(middle[0], middle[1], 22 * circle, 36 * circle, 28)]
    out += layer("glow", painted(light[2], *glow) if circle > 0.05 else [], 34, True)
    out += layer("trails", drawn((light[2], trails), (light[4], [[(a + (c - a) * 0.5, b + (d - b) * 0.5) for (a, b), (c, d) in zip(each, each[::-1])] for each in trails])) if trails else [], 190)
    out += layer("near blades", sum((one for _, one in sorted(near, key=lambda each: each[0])), []))
    return out + layer("hits", drawn((light[3], hits), (light[2], sparks)) if hits else [], 235)


SEA = ("0c2450", "164a8c", "2a78c8", "5cb4ec", "b4e8fc", "ffffff")


def tidal_wave(t, frame, sea=SEA, edge="08142e"):
    """A wave rises at the left, curls over, goes to the right and breaks."""
    rise, fall = smooth(part(t, 0.0, 0.34)), smooth(part(t, 0.66, 0.96))
    high = 128 * rise * (1 - 0.94 * fall)
    front = 46 + 104 * smooth(part(t, 0.06, 0.86)) + 12 * fall
    curl, base = smooth(part(t, 0.20, 0.60)), GROUND + 8
    body, out = [], []
    if high > 3:
        lip = (front + 30 * curl + 6, base - high * (1 - 0.24 * curl))
        back = [(front - 150 - 60 * fall, base), (front - 118, base - 0.10 * high), (front - 84, base - 0.34 * high), (front - 54, base - 0.70 * high), (front - 26, base - 0.95 * high), (front - 2, base - 1.0 * high), (front + 16 * curl + 6, base - 0.95 * high), lip]
        hollow = [lip, (front + 14 * curl, base - high * (0.80 - 0.02 * curl)), (front - 10 * curl, base - high * 0.68), (front - 20 * curl - 2, base - high * 0.46), (front - 14 * curl, base - high * 0.22), (front + 6, base - 0.04 * high), (front + 22, base)]
        outline = curve(back, 6) + curve(hollow, 6)
        inner = []
        for tone, share, move in ((sea[1], 0.94, 2), (sea[2], 0.80, 6), (sea[3], 0.60, 11)):
            stripe = [(x + move + (front - 46 - x) * (1 - share) * 0.5, base - (base - y) * share + 3 * math.sin(0.09 * x + 0.9 * frame + move)) for x, y in curve(back[1:], 6)]
            inner += painted(tone, ribbon(stripe, [0.6 + 0.055 * high * math.sin(math.pi * step / (len(stripe) - 1)) * share for step in range(len(stripe))]))
        # the water goes up the hollow side in thin lines
        for number in range(7):
            share = (number + 0.5) / 7
            line_of = [(x - 7 - 26 * share, y + 5 * share) for x, y in curve(hollow[1:], 5)]
            inner += painted(sea[3] if number % 2 else sea[2], ribbon(line_of, [0.5 + 1.1 * math.sin(math.pi * step / (len(line_of) - 1)) for step in range(len(line_of))]))
        inner += painted(sea[4], ribbon(curve(hollow[:4], 6), [1.6] * 19))
        body = shaded(painted(sea[1], outline), painted(sea[0], [(front - 220, base + 4), (front - 220, base - 0.16 * high), (front - 60, base - 0.22 * high), (front + 24, base - 0.12 * high), (front + 30, base + 4)]) + inner)
        chance = random.Random(frame // 2)
        # the foam lies on the crest, from its back to its lip
        crest = curve(back[3:], 7)
        crest = [crest[int((len(crest) - 1) * (0.34 + 0.66 * step / 12))] for step in range(13)]
        foam = [(x + chance.uniform(-1.5, 1.5), y + chance.uniform(-2, 1), (3.0 + 6.0 * curl * math.sin(math.pi * (step + 1.5) / 15)) * min(1.0, high / 50)) for step, (x, y) in enumerate(crest)]
    else:
        foam = []
    broken = part(t, 0.56, 1.0)
    splash = []
    if broken > 0:
        chance = random.Random(2)
        for number in range(26):
            far = chance.uniform(-1, 1)
            splash.append((front + 22 + 46 * far * smooth(broken * 1.4), base - 5 - (56 * (1 - far * far) * math.sin(math.pi * min(1.0, broken * 1.25)) * chance.uniform(0.3, 1.0)), (10 * chance.uniform(0.5, 1.1)) * smooth(broken / 0.16) * (1 - smooth((broken - 0.45) / 0.55))))
    drops = []
    for px, py, age, number in thrown(random.Random(9), max(0.0, (t - 0.50) * 1.9), 0.0, 24, (110, 250), 420.0, 1.0, front + 24, base - 10):
        drops.append([(px, py - 4), (px + 1.7, py), (px, py + 2), (px - 1.7, py)])
    spread = smooth(part(t, 0.60, 0.92))
    pool = [ellipse(front - 30 + 10 * spread, base + 1, 60 + 60 * spread, 5 + 5 * spread, 30)] if t > 0.05 else []
    fade = 1 - part(t, 0.90, 1.0)
    out += layer("pool", drawn((sea[1], pool), (sea[3], [ring(front - 30 + 10 * spread, base + 1, (40 + 60 * spread) * (0.7 + 0.1 * number), 3.4 + 4 * spread, 0.7, 0.2 + number, 2.4 + number) for number in range(3)])) if pool else [], 220 * smooth(t / 0.12) * fade)
    out += layer("wave", body, 255 * (1 - part(t, 0.86, 0.97)), outline=edge if body else None)
    out += layer("foam", puffs(foam, (sea[3], sea[4], sea[5]), 0.2), 255 * (1 - part(t, 0.80, 0.95)))
    return out + layer("splash", puffs(splash, (sea[3], sea[4], sea[5]), 0.24), 245) + layer("drops", painted(sea[4], *drops) if drops else [], 240 * fade)

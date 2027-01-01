# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""What is on the wall of each nova, as shapes on a ball.

A surface gives the shapes of one side of the ball at a moment, as (color, shapes) from the lowest to the highest.
Each shape is flat first, and then it goes on the ball. Thus it bends with the wall, and it is narrow where the wall turns away.
"""

import math
import random

from macro_layers import ribbon


def spread(count):
    """Places that are even on a ball."""
    out = []
    for number in range(count):
        y = 1 - 2 * (number + 0.5) / count
        across, angle = math.sqrt(1 - y * y), number * math.pi * (3 - math.sqrt(5))
        out.append((across * math.cos(angle), y, across * math.sin(angle)))
    return out


def unit(place):
    long = math.sqrt(sum(each * each for each in place)) or 1.0
    return tuple(each / long for each in place)


def round_up(place, angle):
    """A place that goes round the axis of the ball by an angle."""
    x, y, z = place
    return x * math.cos(angle) + z * math.sin(angle), y, z * math.cos(angle) - x * math.sin(angle)


class Wall:
    """The wall of a ball in one frame. `put` gives the picture place and the depth of a place of the ball."""

    def __init__(self, put, t, near, frame):
        self.put, self.t, self.near, self.frame = put, t, near, frame

    def shown(self, place, edge=0.05):
        depth = self.put(place)[2]
        return depth > edge if self.near else depth < -edge

    def shape(self, place, flat, turn=0.0, edge=0.05):
        """A flat shape round `place`, on the ball. Its y goes down the picture. An empty list is a shape out of sight."""
        if not self.shown(place, edge):
            return []
        east = unit((place[2], 0.0, -place[0]))
        if abs(place[1]) > 0.98:
            east = (1.0, 0.0, 0.0)
        south = (place[1] * east[2] - place[2] * east[1], place[2] * east[0] - place[0] * east[2], place[0] * east[1] - place[1] * east[0])
        if south[1] < 0:
            south = tuple(-each for each in south)
        out = []
        for u, v in flat:
            u, v = u * math.cos(turn) - v * math.sin(turn), u * math.sin(turn) + v * math.cos(turn)
            out.append(self.put(unit(tuple(place[at] + u * east[at] + v * south[at] for at in range(3))))[:2])
        return [out]

    def path(self, places, half):
        """A band along places of the ball, cut where it goes to the other side."""
        out, piece = [], []
        for number, place in enumerate(places + [None]):
            at = self.put(place) if place else None
            if at and (at[2] >= 0) == self.near:
                piece.append((at[:2], half[number] if isinstance(half, list) else half))
                continue
            if len(piece) > 2:
                out.append(ribbon([each for each, _ in piece], [each for _, each in piece]))
            piece = []
        return out


def disc(size, count=14, rough=0.0, seed=0):
    chance = random.Random(seed)
    return [(size * (1 + chance.uniform(-rough, rough)) * math.cos(step * 2 * math.pi / count), size * (1 + chance.uniform(-rough, rough)) * math.sin(step * 2 * math.pi / count)) for step in range(count)]


def scaled(flat, size):
    return [(x * size, y * size) for x, y in flat]


def holy(wall, c):
    bars = ([(-0.17, -1), (0.17, -1), (0.17, 1.3), (-0.17, 1.3)], [(-0.75, -0.45), (0.75, -0.45), (0.75, -0.12), (-0.75, -0.12)])
    return [(c["white"], [each for place in spread(15) for bar in bars for each in wall.shape(place, scaled(bar, 0.13), 0, 0.15)])]


def frost(wall, c):
    """Plates of ice with six sides in three tones, and a flake on some of them."""
    plates, flakes = {"deep": [], "middle": [], "light": []}, []
    six = [(math.cos(a), math.sin(a)) for a in (step * math.pi / 3 + 0.5 for step in range(6))]
    for number, place in enumerate(spread(46)):
        tone = ("deep", "middle", "light", "middle")[number * 7 % 4]
        plates[tone] += wall.shape(place, scaled(six, 0.215))
        if number % 4 == 1:
            for arm in range(6):
                a = arm * math.pi / 3
                flakes += wall.shape(place, [(0.018 * math.cos(a + 1.57), 0.018 * math.sin(a + 1.57)), (0.15 * math.cos(a), 0.15 * math.sin(a)), (0.018 * math.cos(a - 1.57), 0.018 * math.sin(a - 1.57))], 0, 0.12)
                flakes += wall.shape(place, [(0.09 * math.cos(a), 0.09 * math.sin(a)), (0.13 * math.cos(a + 0.35), 0.13 * math.sin(a + 0.35)), (0.11 * math.cos(a), 0.11 * math.sin(a))], 0, 0.12)
    return [(c["deep"], plates["deep"]), (c["middle"], plates["middle"]), (c["light"], plates["light"]), (c["white"], flakes)]


def fire(wall, c):
    """Cells of flame that boil up the ball, from dark at the edge of a cell to white in its heart."""
    tones = [(c["deep"], 0.40), (c["dark"], 0.32), (c["middle"], 0.235), (c["light"], 0.15), (c["white"], 0.07)]
    cells = []
    for number, (x, y, z) in enumerate(spread(52)):
        # a cell goes up, and it starts again at the foot of the ball
        y = (y + 1 - 1.3 * wall.t) % 2.0 - 1.0
        across = math.sqrt(max(0.0, 1 - y * y))
        angle = math.atan2(z, x) + 0.35 * math.sin(3 * y + number)
        cells.append(((across * math.cos(angle), y, across * math.sin(angle)), 0.75 + 0.35 * math.sin(number * 2.4 + 14 * wall.t), number))
    out = []
    for color, size in tones:
        shapes = []
        for place, beat, number in cells:
            flame = [(0.0, -1.7), (0.35, -0.9), (0.75, -0.3), (0.85, 0.35), (0.4, 0.9), (-0.4, 0.9), (-0.85, 0.35), (-0.6, -0.2), (-0.38, -0.8)]
            shapes += wall.shape(place, scaled(flame, size * beat), 0.35 * math.sin(number + 9 * wall.t))
        out.append((color, shapes))
    return out


def bolt(chance, start, steps, long):
    """A path of a bolt on the ball."""
    place, out = start, [start]
    way = [chance.uniform(-1, 1) for _ in range(3)]
    for _ in range(steps):
        place = unit(tuple(place[at] + long * (0.75 * way[at] + chance.uniform(-1, 1)) for at in range(3)))
        out.append(place)
    return out


def lightning(wall, c):
    chance = random.Random(100 + wall.frame // 1)
    wide, thin = [], []
    for start in chance.sample(spread(24), 9):
        path = bolt(chance, start, chance.randint(7, 11), 0.17)
        half = [1.9 * (1 - step / len(path)) + 0.5 for step in range(len(path) + 1)]
        wide += wall.path(path, [each + 1.1 for each in half])
        thin += wall.path(path, [0.45 * each for each in half])
        fork = bolt(chance, path[len(path) // 2], 4, 0.13)
        wide += wall.path(fork, 1.0)
        thin += wall.path(fork, 0.35)
    return [(c["light"], wide), (c["white"], thin)]


def blood(wall, c):
    """Wet blood that moves slowly, with veins and with light on its swellings."""
    dark, wet, shine, veins = [], [], [], []
    for number, place in enumerate(spread(40)):
        place = round_up(place, 0.6 * wall.t)
        beat = 0.16 + 0.05 * math.sin(number * 1.9 + 9 * wall.t)
        dark += wall.shape(place, [(x, y * 1.35) for x, y in disc(beat * 1.35, 14, 0.12, number)])
        if number % 2:
            wet += wall.shape(place, [(x - 0.02, y * 1.2 - 0.03) for x, y in disc(beat * 0.85, 14, 0.1, number)])
            shine += wall.shape(place, [(x - 0.06, y - 0.09) for x, y in disc(beat * 0.20, 8)], 0, 0.2)
    for number in range(5):
        path = bolt(random.Random(40 + number), spread(5)[number], 12, 0.13)
        veins += wall.path([round_up(each, 0.4 * wall.t) for each in path], [1.5 * (1 - step / 15) for step in range(14)])
    return [(c["dark"], dark), (c["middle"], wet), (c["deep"], veins), (c["white"], shine)]


def death(wall, c):
    """Smoke that turns, and skulls that press out of it."""
    puffs, light, bone, holes = [], [], [], []
    for number, place in enumerate(spread(28)):
        place = round_up(place, 0.9 * wall.t + 0.4 * math.sin(4 * wall.t + number))
        puffs += wall.shape(place, disc(0.24, 12, 0.18, number))
        light += wall.shape(place, [(x - 0.05, y - 0.06) for x, y in disc(0.13, 10, 0.18, number + 50)])
    skull = [(0, -1.0), (0.6, -0.85), (0.9, -0.3), (0.8, 0.2), (0.5, 0.42), (0.48, 0.95), (-0.48, 0.95), (-0.5, 0.42), (-0.8, 0.2), (-0.9, -0.3), (-0.6, -0.85)]
    for number, place in enumerate(spread(11)):
        place = round_up(place, 0.5 * wall.t)
        size = 0.25 * (0.9 + 0.12 * math.sin(7 * wall.t + 2 * number))
        bone += wall.shape(place, scaled(skull, size), 0, 0.22)
        for hole in ([(x * 0.27 - 0.36, y * 0.32 - 0.12) for x, y in disc(1.0, 8)], [(x * 0.27 + 0.36, y * 0.32 - 0.12) for x, y in disc(1.0, 8)], [(0, 0.16), (0.15, 0.42), (-0.15, 0.42)],
                     [(-0.27, 0.62), (-0.19, 0.62), (-0.19, 0.95), (-0.27, 0.95)], [(-0.04, 0.62), (0.04, 0.62), (0.04, 0.95), (-0.04, 0.95)], [(0.19, 0.62), (0.27, 0.62), (0.27, 0.95), (0.19, 0.95)]):
            holes += wall.shape(place, scaled(hole, size), 0, 0.22)
    return [(c["dark"], puffs), (c["middle"], light), (c["white"], bone), (c["deep"], holes)]


def void(wall, c):
    """Stars and clouds in a black ball. The clouds wind round the axis and go to its two ends, as water goes down a drain."""
    clouds, bright, stars, large = [], [], [], []
    for number in range(6):
        for way in (-1, 1):
            path, half = [], []
            for step in range(25):
                at = step / 24
                high = way * (0.10 + 1.25 * at)
                a = number * math.pi / 3 + 2.6 * at * at + 2.4 * wall.t + 0.4 * way
                path.append((math.cos(high) * math.cos(a), math.sin(high), math.cos(high) * math.sin(a)))
                half.append(0.4 + 5.2 * math.sin(math.pi * at) ** 1.3 * (1.0 if number % 2 else 0.6))
            (bright if number % 2 else clouds).extend(wall.path(path, half + [0.3]))
    for number, place in enumerate(spread(90)):
        place = round_up(place, 1.3 * wall.t)
        size = 0.016 if number % 7 else 0.05
        flat = disc(size, 4) if number % 7 else [(0, -size), (size * 0.2, -size * 0.2), (size, 0), (size * 0.2, size * 0.2), (0, size), (-size * 0.2, size * 0.2), (-size, 0), (-size * 0.2, -size * 0.2)]
        (stars if number % 7 else large).extend(wall.shape(place, flat, 0, 0.1))
    return [(c["dark"], clouds), ("3d1680", bright), (c["light"], stars), (c["white"], large)]


RUNES = ([((0, -1), (0, 1)), ((0, -1), (0.6, -0.5)), ((0.6, -0.5), (0, 0))], [((-0.5, 1), (-0.5, -1)), ((-0.5, -1), (0.5, 0)), ((0.5, 0), (0.5, 1))], [((0, -1), (0, 1)), ((-0.5, -0.3), (0.5, 0.3))],
         [((-0.5, -1), (0.5, 1)), ((0.5, -1), (-0.5, 1))], [((-0.5, 1), (-0.5, -1)), ((-0.5, -1), (0.5, -0.5)), ((-0.5, -0.2), (0.5, 0.2))], [((0, 1), (0, -1)), ((0, -1), (-0.6, -0.3)), ((0, -1), (0.6, -0.3))],
         [((0.4, -1), (-0.4, 0)), ((-0.4, 0), (0.4, 0)), ((0.4, 0), (-0.4, 1))])


def stroke(a, b, half):
    across, down = b[0] - a[0], b[1] - a[1]
    long = math.hypot(across, down) or 1.0
    side = (-down / long * half, across / long * half)
    return [(a[0] + side[0], a[1] + side[1]), (b[0] + side[0], b[1] + side[1]), (b[0] - side[0], b[1] - side[1]), (a[0] - side[0], a[1] - side[1])]


def arcane(wall, c):
    """Three bands of runes. Each band turns against the next one, between two thin circles."""
    signs, lines = [], []
    for band, (high, count, quick, size) in enumerate(((-0.62, 9, 1.2, 0.11), (0.0, 13, -0.9, 0.14), (0.62, 9, 1.2, 0.11))):
        across = math.cos(high)
        for number in range(count):
            a = number * 2 * math.pi / count + quick * 1.6 * wall.t
            place = (across * math.cos(a), math.sin(high), across * math.sin(a))
            for first, last in RUNES[(number * 3 + band * 2) % len(RUNES)]:
                signs += wall.shape(place, scaled(stroke(first, last, 0.15), size), 0, 0.1)
        for side in (-1, 1):
            y = high + side * (size + 0.085)
            lines += wall.path([(math.cos(y) * math.cos(a), math.sin(y), math.cos(y) * math.sin(a)) for a in (step * math.pi / 24 for step in range(49))], 0.7)
    return [(c["light"], lines), (c["white"], signs)]


def nature(wall, c):
    """Leaves that go round the ball in a wind, each on its own height."""
    tones, ribs = {"dark": [], "middle": [], "light": []}, []
    leaf = [(-1, 0), (-0.55, -0.42), (0.1, -0.5), (0.7, -0.25), (1.15, 0), (0.7, 0.25), (0.1, 0.5), (-0.55, 0.42)]
    for number, place in enumerate(spread(96)):
        place = round_up(place, (2.5 + 0.35 * math.sin(number * 1.7)) * wall.t)
        turn = 0.35 * math.sin(number + 8 * wall.t)
        size = 0.165 + 0.035 * math.sin(number * 3.1)
        tones[("dark", "middle", "light")[number % 3]] += wall.shape(place, scaled(leaf, size), turn)
        ribs += wall.shape(place, scaled([(-0.9, -0.05), (0.95, 0), (-0.9, 0.05)], size), turn, 0.15)
    return [(c["dark"], tones["dark"]), (c["middle"], tones["middle"]), (c["light"], tones["light"]), (c["deep"], ribs)]


def sand(wall, c):
    """Streams of sand. Each height has its own speed, and the middle is the fastest."""
    tones = {"deep": [], "dark": [], "light": [], "white": []}
    for number in range(110):
        high = -1.35 + 2.7 * (number * 0.618 % 1.0)
        quick = 2.2 + 3.4 * math.cos(high)
        start, long = 1.7 * number * number % 6.283 + quick * wall.t, 0.5 + 0.9 * (number * 0.37 % 1.0)
        path = []
        for step in range(13):
            a, y = start - long * step / 12, high + 0.05 * math.sin(5 * (start - long * step / 12) + number)
            path.append((math.cos(y) * math.cos(a), math.sin(y), math.cos(y) * math.sin(a)))
        tone = ("deep", "dark", "light", "dark", "white")[number % 5]
        tones[tone] += wall.path(path, [(2.3 if tone != "white" else 0.9) * (1 - step / 13) + 0.2 for step in range(14)])
    return [(c[tone], tones[tone]) for tone in ("deep", "dark", "light", "white")]


def oil(wall, c):
    """Black oil. The colors of its skin flow over it in bands that bend."""
    out = []
    for number, color in enumerate(("3b1d6e", "7a2f8f", "c2417c", "d99a3a", "5fa84a", "2f8f9a", "2a4fa0")):
        bands = []
        for part in range(2):
            path, half = [], []
            for step in range(37):
                a = step * math.pi / 18 + 0.9 * wall.t
                y = -0.75 + part * 0.95 + 0.085 * number + 0.20 * math.sin(2 * a + 3 * wall.t + part) + 0.10 * math.sin(5 * a - 4 * wall.t)
                path.append((math.cos(y) * math.cos(a), math.sin(y), math.cos(y) * math.sin(a)))
                half.append(0.5 + 2.9 * max(0.0, math.sin(a * 1.5 + part * 2 + 1.2 * wall.t)) ** 1.5)
            bands += wall.path(path, half + [0.5])
        out.append((color, bands))
    return out


def poison(wall, c):
    """Bubbles that come up in thick poison. Each one grows, shows its rim, and breaks into a ring."""
    dark, rims, hearts, shine = [], [], [], []
    for number, place in enumerate(spread(40)):
        life = (1.9 * wall.t + number * 0.618) % 1.0
        x, y, z = place
        place = unit((x, y - 0.35 * life, z))
        size = (0.05 + 0.13 * (number * 0.37 % 1.0)) * min(1.0, 1.6 * life + 0.15)
        if life > 0.88:
            size *= 1.25
        rims += wall.shape(place, disc(size))
        hearts += wall.shape(place, disc(size * (0.90 if life > 0.88 else 0.74)))
        if life < 0.88:
            shine += wall.shape(place, [(x * 1.3 - 0.35 * size, y - 0.38 * size) for x, y in disc(size * 0.20, 8)], 0, 0.15)
        dark += wall.shape(round_up(place, 1.1), disc(size * 1.5, 12, 0.2, number))
    return [(c["dark"], dark), (c["light"], rims), (c["middle"], hearts), (c["white"], shine)]


def plague(wall, c):
    """Sick skin with boils. A boil swells, its head becomes yellow, and it breaks."""
    spots, rims, boils, heads, shine, veins = [], [], [], [], [], []
    for number, place in enumerate(spread(34)):
        life = (1.5 * wall.t + number * 0.618) % 1.0
        size = (0.10 + 0.11 * (number * 0.37 % 1.0)) * (0.55 + 0.6 * life)
        spots += wall.shape(round_up(place, 0.5), disc(size * 1.7, 12, 0.25, number))
        rims += wall.shape(place, disc(size * 1.18, 14, 0.06, number))
        boils += wall.shape(place, disc(size * 0.92, 14, 0.04, number))
        if life > 0.25:
            heads += wall.shape(place, [(x - 0.1 * size, y - 0.15 * size) for x, y in disc(size * 0.52 * min(1.0, 1.6 * life), 12)])
            shine += wall.shape(place, [(x - 0.35 * size, y - 0.45 * size) for x, y in disc(size * 0.16, 8)], 0, 0.15)
    for number in range(9):
        path = bolt(random.Random(70 + number), spread(9)[number], 11, 0.12)
        veins += wall.path(path, [1.2 * (1 - step / 14) for step in range(13)])
    return [(c["dark"], spots), ("6b2f4a", veins), ("7a2e3c", rims), ("a9683f", boils), (c["light"], heads), (c["white"], shine)]


LONG_BONE = ((-1.0, -0.13), (-1.16, -0.34), (-1.38, -0.30), (-1.42, -0.08), (-1.34, 0.0), (-1.42, 0.08), (-1.38, 0.30), (-1.16, 0.34), (-1.0, 0.13),
             (1.0, 0.13), (1.16, 0.34), (1.38, 0.30), (1.42, 0.08), (1.34, 0.0), (1.42, -0.08), (1.38, -0.30), (1.16, -0.34), (1.0, -0.13))


def bone(wall, c):
    """A cage of bones that lie over each other, and skulls that look out of it."""
    under, upper, shade, light = [], [], [], []
    for number, place in enumerate(spread(104)):
        place, turn, size = round_up(place, 0.5 * wall.t), number * 2.0, 0.17
        lower = number % 2 == 0
        bones, tone = (under, "dark") if lower else (upper, "middle")
        shade.append((lower, wall.shape(place, [(x * size, y * size * 1.5 + 0.018) for x, y in LONG_BONE], turn)))
        bones += wall.shape(place, scaled(LONG_BONE, size), turn)
        if not lower:
            light += wall.shape(place, [(-0.95 * size, -0.07 * size), (0.95 * size, -0.07 * size), (0.95 * size, -0.01 * size), (-0.95 * size, -0.01 * size)], turn, 0.15)
    skull, holes = [], []
    head = [(0, -1.0), (0.6, -0.85), (0.9, -0.3), (0.8, 0.2), (0.5, 0.42), (0.48, 0.95), (-0.48, 0.95), (-0.5, 0.42), (-0.8, 0.2), (-0.9, -0.3), (-0.6, -0.85)]
    edge = []
    for place in spread(9):
        place, size = round_up(place, 0.5 * wall.t), 0.27
        edge += wall.shape(place, scaled(head, size * 1.16), 0, 0.15)
        skull += wall.shape(place, scaled(head, size), 0, 0.15)
        for hole in ([(x * 0.27 - 0.36, y * 0.32 - 0.12) for x, y in disc(1.0, 8)], [(x * 0.27 + 0.36, y * 0.32 - 0.12) for x, y in disc(1.0, 8)], [(0, 0.16), (0.15, 0.42), (-0.15, 0.42)],
                     [(-0.27, 0.62), (-0.19, 0.62), (-0.19, 0.95), (-0.27, 0.95)], [(-0.04, 0.62), (0.04, 0.62), (0.04, 0.95), (-0.04, 0.95)], [(0.19, 0.62), (0.27, 0.62), (0.27, 0.95), (0.19, 0.95)]):
            holes += wall.shape(place, scaled(hole, size), 0, 0.15)
    below = [each for lower, shapes in shade if lower for each in shapes]
    above = [each for lower, shapes in shade if not lower for each in shapes]
    return [(c["deep"], below), (c["dark"], under), (c["deep"], above), (c["middle"], upper), (c["light"], light), (c["deep"], edge), (c["light"], skull), (c["deep"], holes)]


SURFACES = {"plague": plague, "bone": bone, "holy": holy, "frost": frost, "fire": fire, "lightning": lightning, "blood": blood, "death": death, "void": void, "arcane": arcane, "nature": nature, "sand": sand, "oil": oil, "poison": poison}

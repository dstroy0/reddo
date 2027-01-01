# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""Write the macro of a nova: nova.py <name> <out.macro>

The names are those of THEMES below: one for each kind of magic, from holy to bone.

A nova is a hollow ball that grows from a point. It has a far side and a near side, and it turns. Its wall is thin: we look
along the wall at its edge, and thus the edge is brightest. At the end the wall breaks into pieces that go on outward. The nova of
the void first pulls all to itself.
"""

import math
import random
import sys

import nova_oil
import nova_void
from macro_layers import ellipse, moved, painted, ribbon, shift, written
from nova_surfaces import SURFACES, Wall, spread

SIDE, FRAMES = 240, 26
MIDDLE = SIDE / 2
# the ball is a little lower than it is wide, and its axis leans to us
SQUASH, LEAN, MOST = 0.90, 0.42, 82.0
GATHER, FULL = 0.20, 0.74

# the wall from its dark to its light. `body` is how much the wall hides, and `sides` how much of its far side shows. `halo`
# is the number of circles of light, `ray` the kind of its rays, `piece` what it breaks into, and `wave` how its edge moves
THEMES = {
    "holy": dict(deep="8a5a10", dark="c8861e", middle="f2b632", light="ffe27a", white="fffbe4", body=90, sides=170, halo=3, ray="ray", piece="mote", wave=(0, 0)),
    "frost": dict(deep="2c62a8", dark="3f86cc", middle="7cc0ee", light="b8e6fb", white="f6feff", body=120, sides=150, halo=0, ray="crystal", piece="shard", wave=(0, 0)),
    "fire": dict(deep="6e1408", dark="c8340c", middle="f67a14", light="ffc43a", white="fff3b8", body=235, sides=0, halo=0, ray="flame", piece="ember", wave=(0.055, 7)),
    "lightning": dict(deep="1e2a78", dark="3a52c8", middle="6a8cff", light="a8c8ff", white="ffffff", body=80, sides=150, halo=0, ray="bolt", piece="mote", wave=(0.012, 11)),
    "blood": dict(deep="3a040a", dark="6e0a14", middle="a81420", light="d8303a", white="ffb0a8", body=245, sides=0, halo=0, ray="drop", piece="drop", wave=(0.035, 5)),
    "death": dict(deep="0c2416", dark="1c5a34", middle="3c9a50", light="86f08c", white="e6f6d2", body=215, sides=0, halo=0, ray="wisp", piece="wisp", wave=(0.060, 6)),
    "void": dict(deep="05020c", dark="2a1058", middle="5a21b0", light="a05cff", white="f0e2ff", body=255, sides=0, halo=1, ray="ray", piece="mote", wave=(0.010, 9)),
    "arcane": dict(deep="3a1266", dark="6a2ab0", middle="a050e8", light="d898ff", white="fbeaff", body=90, sides=170, halo=0, ray="none", piece="mote", wave=(0, 0)),
    "nature": dict(deep="123214", dark="2f7a30", middle="57a83c", light="a4dc58", white="f0ffc4", body=150, sides=200, halo=0, ray="none", piece="leaf", wave=(0.012, 8)),
    "sand": dict(deep="8a5a28", dark="bd8540", middle="dcae62", light="f2d18c", white="fff0c8", body=120, sides=170, halo=0, ray="none", piece="grain", wave=(0.018, 10)),
    "oil": dict(deep="08070c", dark="16141e", middle="2c2838", light="6a6484", white="f0ecff", body=255, sides=0, halo=0, ray="drop", piece="drop", wave=(0.040, 4)),
    "plague": dict(deep="2e2a12", dark="55501f", middle="7d7a34", light="e2d25a", white="fbf7c8", body=250, sides=0, halo=0, ray="drop", piece="fly", wave=(0.035, 7)),
    "bone": dict(deep="2a1f18", dark="8f7f62", middle="cdbf9c", light="f0e8d0", white="fffdf2", body=235, sides=0, halo=0, ray="crystal", piece="bone", wave=(0, 0)),
    "poison": dict(deep="24400a", dark="4a7a10", middle="86b81c", light="c8f03c", white="fbffd0", body=225, sides=0, halo=0, ray="drop", piece="drop", wave=(0.030, 6)),
}


def smooth(at):
    at = min(1.0, max(0.0, at))
    return at * at * (3 - 2 * at)


class Ball:
    """The ball in one frame."""

    def __init__(self, frame, theme):
        self.theme, self.t = theme, frame / (FRAMES - 1)
        self.at = max(0.0, (self.t - GATHER) / (1 - GATHER))
        self.size, self.spin = 3 + MOST * (1 - (1 - self.at) ** 2.4), 0.5 + 1.5 * self.at

    def put(self, place, size=None, spin=None):
        """A place of the ball in the picture, and its depth. A depth above 0 is near to us."""
        size, spin = size or self.size, self.spin if spin is None else spin
        x, y, z = place
        x, z = x * math.cos(spin) + z * math.sin(spin), z * math.cos(spin) - x * math.sin(spin)
        y, z = y * math.cos(LEAN) + z * math.sin(LEAN), z * math.cos(LEAN) - y * math.sin(LEAN)
        swell = self.swell(math.atan2(y, x)) if math.hypot(x, y) > 0.9 else 1.0
        return MIDDLE + size * x * swell, MIDDLE + size * SQUASH * y * swell, z

    def swell(self, angle):
        """The edge of a ball of fire or of blood is not smooth, and it moves."""
        high, count = self.theme["wave"]
        return 1 + high * (0.6 * math.sin(count * angle + 13 * self.t) + 0.4 * math.sin((count * 2 - 3) * angle - 17 * self.t))

    def edge(self, grow=1.0):
        return [(MIDDLE + self.size * grow * self.swell(a) * math.cos(a), MIDDLE + self.size * grow * SQUASH * self.swell(a) * math.sin(a)) for a in (step * math.pi / 36 for step in range(72))]

    def band(self, outer, inner):
        """A band of the wall between two parts of its radius."""
        edge = self.edge((outer + inner) / 2)
        return ribbon(edge + edge[:1], [self.size * (outer - inner) / 2 + 0.3] * (len(edge) + 1))


def layer(name, lines, opacity=255, adds=False):
    """A layer of light. Each frame has all the layers, and thus their order is always the same."""
    if not lines:
        return ["layer " + name]
    out = ["layer " + name, "tool-opacity %d" % max(1, min(255, int(opacity))), "ink-alpha-compositing"] + lines + ["tool-opacity 255", "ink-simple"]
    return out + ["layer-blend-mode addition"] if adds else out


def halos(ball, size, near, count):
    """Great circles of light round the ball, each with its own lean and speed. A halo is wide at its bright part."""
    out = []
    for number, (lean, quick) in enumerate(((0.25, 1.0), (1.15, -0.8), (-0.95, 1.3))[:count]):
        piece = []
        for step in range(73):
            a = step * math.pi / 36
            at = ball.put((math.cos(a), math.sin(a) * math.sin(lean), math.sin(a) * math.cos(lean)), size, quick * ball.spin + 2.1 * number)
            bright = 0.5 + 0.5 * math.cos(a - 3.0 * ball.spin - number)
            if (at[2] >= 0) == near and step < 72:
                piece.append((at[:2], (0.5 + 2.3 * bright * bright) * (1.0 if near else 0.6)))
                continue
            if len(piece) > 2:
                out.append(ribbon([place for place, _ in piece], [half for _, half in piece]))
            piece = []
    return out


def rays(ball, kind, there, near, frame):
    """What comes straight out from the wall. A ray that comes to us is short. The answer is (dark shapes, light shapes)."""
    dark, bright = [], []
    if kind == "none":
        return dark, bright
    chance = random.Random(frame if kind == "bolt" else 5)
    count, long = {"ray": (26, 26), "crystal": (34, 24), "flame": (46, 24), "bolt": (14, 30), "drop": (26, 20), "wisp": (22, 22)}[kind]
    for number, place in enumerate(spread(count)):
        x, y, depth = ball.put(place)
        if (depth >= 0) != near:
            continue
        reach = long * there * (1.0 if number % 2 else 0.62) * (0.7 + 0.3 * math.sin(number * 2.3 + 11 * ball.t) if kind in ("flame", "wisp") else 1.0)
        end_x, end_y, _ = ball.put(place, ball.size + reach)
        across, down = end_x - x, end_y - y
        far = math.hypot(across, down)
        if far < 2:
            continue
        side = (-down / far, across / far)

        def at(along, aside):
            return x + across * along + side[0] * aside, y + down * along + side[1] * aside

        if kind == "ray":
            dark.append([at(0, 2.4), at(1, 0), at(0, -2.4)])
        elif kind == "crystal":
            dark.append([at(-0.2, 4.2), at(0.62, 3.4), at(1, 0), at(0.62, -3.4), at(-0.2, -4.2)])
            bright.append([at(-0.1, 3.0), at(0.60, 2.3), at(0.94, 0), at(-0.1, 0.4)])
        elif kind == "flame":
            tip = (end_x, end_y - 7 * there)
            dark.append([at(-0.3, 6), at(0.35, 4.2), tip, at(0.35, -4.2), at(-0.3, -6)])
            bright.append([at(-0.3, 3.4), at(0.2, 2.2), ((x + tip[0]) / 2, (y + tip[1]) / 2), at(0.2, -2.2), at(-0.3, -3.4)])
        elif kind == "bolt":
            path = [at(0, 0)] + [at(step / 5, chance.uniform(-5, 5)) for step in range(1, 5)] + [at(1.1, 0)]
            dark.append(ribbon(path, [2.0, 1.8, 1.5, 1.2, 0.9, 0.4]))
            bright.append(ribbon(path, [0.8, 0.7, 0.6, 0.5, 0.4, 0.3]))
        elif kind == "drop":
            # a neck of the liquid, with a drop at its end
            part = (1.7 * ball.t + number * 0.37) % 1.0
            dark.append([at(-0.3, 4.5), at(0.25 * part, 1.6), at(0.8 * part, 0.8), at(0.8 * part, -0.8), at(0.25 * part, -1.6), at(-0.3, -4.5)])
            head = at(0.9 * part, 0)
            size = 3.2 * (1 - 0.45 * part)
            dark.append(ellipse(head[0], head[1] + 5 * part * part, size, size * 1.15, 12))
            bright.append(ellipse(head[0] - 0.35 * size, head[1] + 5 * part * part - 0.4 * size, 0.28 * size + 0.3, 0.28 * size + 0.3, 8))
        else:
            sway = 4 * math.sin(number + 9 * ball.t)
            dark.append(ribbon([at(-0.2, 0), at(0.3, sway * 0.5), at(0.7, -sway * 0.6), (at(1, sway)[0], at(1, sway)[1] - 6)], [4.2, 3.4, 2.2, 0.4]))
    return dark, bright


def star(x, y, long, wide):
    out = []
    for step in range(8):
        angle, reach = step * math.pi / 4, long * (1.0 if step % 2 == 0 else 0.5)
        out.append([(x + wide * math.cos(angle + 0.9), y + wide * math.sin(angle + 0.9)), (x + reach * math.cos(angle), y + reach * math.sin(angle)), (x + wide * math.cos(angle - 0.9), y + wide * math.sin(angle - 0.9))])
    return out


def piece_shape(kind, x, y, grain, turn):
    """One piece of the broken wall."""
    if kind in ("shard", "leaf"):
        flat = [(-1.6, 0.2), (0.1, -1.0), (1.9, -0.2), (0.4, 0.9)] if kind == "shard" else [(-1.7, 0), (-0.3, -0.8), (1.0, -0.6), (1.9, 0), (1.0, 0.6), (-0.3, 0.8)]
        return [(x + grain * (a * math.cos(turn) - b * math.sin(turn)), y + grain * (a * math.sin(turn) + b * math.cos(turn))) for a, b in flat]
    if kind == "fly":
        # the body, and two wings that beat
        up = 1.5 if math.sin(40 * turn) > 0 else 0.5
        return [(x - 0.5 * grain, y), (x - 1.6 * grain, y - up * grain), (x - 0.2 * grain, y - 0.4 * grain), (x + 0.2 * grain, y - 0.4 * grain), (x + 1.6 * grain, y - up * grain), (x + 0.5 * grain, y), (x, y + 1.1 * grain)]
    if kind == "bone":
        flat = [(-1.5, -0.3), (-2.1, -0.8), (-2.4, 0.0), (-2.1, 0.8), (-1.5, 0.3), (1.5, 0.3), (2.1, 0.8), (2.4, 0.0), (2.1, -0.8), (1.5, -0.3)]
        return [(x + grain * (a * math.cos(turn) - b * math.sin(turn)), y + grain * (a * math.sin(turn) + b * math.cos(turn))) for a, b in flat]
    if kind == "drop":
        return [(x, y - 1.9 * grain), (x + 0.75 * grain, y - 0.2 * grain), (x + 0.8 * grain, y + 0.5 * grain), (x, y + 1.1 * grain), (x - 0.8 * grain, y + 0.5 * grain), (x - 0.75 * grain, y - 0.2 * grain)]
    if kind == "wisp":
        return ellipse(x, y, 1.5 * grain, 1.2 * grain, 10)
    if kind == "grain":
        return [(x - 0.6 * grain, y), (x, y - 0.6 * grain), (x + 0.6 * grain, y), (x, y + 0.6 * grain)]
    return [(x - grain, y), (x, y - 1.5 * grain), (x + grain, y), (x, y + 1.5 * grain)]


def pieces(ball, near):
    """They come in from all sides first, and they ride on the wall. They go on alone as it breaks."""
    theme, t, kind = ball.theme, ball.t, ball.theme["piece"]
    chance, out = random.Random(11), {"middle": [], "light": [], "white": []}
    broken = smooth((t - FULL) / (1 - FULL))
    large = {"shard": 3.2, "leaf": 2.7, "drop": 2.5, "wisp": 2.3, "grain": 1.9, "fly": 2.0, "bone": 1.9}.get(kind, 2.1)
    for number, place in enumerate(spread(150 if kind == "grain" else 72)):
        late, quick, turn = chance.uniform(0, 0.35), chance.uniform(0.9, 1.25), chance.uniform(0, 6.3)
        if t < GATHER:
            at = smooth((t / GATHER - late) / 0.65)
            size, grain, spin = 62 * (1 - at) + 4, 0.7 * large * (1 - 0.5 * at), 2.2 * at
            if at >= 1:
                continue
        else:
            at = ball.at
            size, spin = MOST * (1 - (1 - at) ** 2.4) * (1.02 + 0.28 * at * quick), 0.9 * at
            grain = large * (0.55 + 0.45 * broken if kind in ("shard", "leaf", "drop", "wisp", "bone") else 1.0) * (1 - smooth((at - 0.72) / 0.28))
        if kind == "fly" and t >= GATHER:
            # a fly does not ride on the wall. It goes round the ball in its own way
            size += 9 + 7 * math.sin(number * 1.3 + 31 * t)
            spin += 2.2 * at * (1 if number % 2 else -1)
        x, y, depth = ball.put(place, size, spin)
        if (depth >= 0) != near or grain < 0.35:
            continue
        grain *= 0.75 + 0.45 * depth
        # a drop and a shard fall, and an ember and a wisp go up
        y += {"drop": 24, "shard": 20, "bone": 22, "grain": 8, "leaf": 6, "ember": -16}.get(kind, -10) * broken * broken
        out[("white", "light", "middle")[number % 3]].append(piece_shape(kind, x, y, grain, turn + 5 * t))
    return sum((painted(theme[color], *shapes) for color, shapes in out.items() if shapes), [])


def frame_of(frame, name):
    theme = THEMES[name]
    ball = Ball(frame, theme)
    t, size = ball.t, ball.size
    there = smooth(ball.at / 0.08) * (1 - smooth((t - FULL) / (0.95 - FULL)))
    heat, lives = 1 - smooth(ball.at / 0.55), there > 0.02
    solid = theme["body"] > 200

    def drawn(shapes):
        return sum((painted(color, *each) for color, each in shapes if each), [])

    def surface(near):
        return drawn(SURFACES[name](Wall(ball.put, t, near, frame), theme)) if lives else []

    out = layer("glow", painted(theme["middle"], ball.edge(1.30)) + painted(theme["middle"], ball.edge(1.16)) if lives and name != "oil" else [], 34 * there, True)
    dark, bright = rays(ball, theme["ray"], there, False, frame) if lives else ([], [])
    out += layer("far rays", painted(theme["dark"], *dark) + (painted(theme["middle"], *bright) if bright else []) if dark else [], 190 * there)
    out += layer("far wall", painted(theme["deep"], ball.edge()) if lives else [], min(255, theme["body"] + 60 * heat) * there)
    out += layer("far surface", surface(False) if theme["sides"] else [], 0.55 * theme["sides"] * there)
    out += layer("far halos", painted(theme["dark"], *halos(ball, size * 0.98, False, theme["halo"])) if lives and theme["halo"] and not solid else [], 170 * there)
    out += layer("far pieces", pieces(ball, False), 190)
    core = []
    if t <= GATHER + 0.05:
        grow = smooth(t / GATHER)
        core = painted(theme["light"], *star(MIDDLE, MIDDLE, 4 + 20 * grow, 1 + 2.6 * grow)) + painted(theme["white"], ellipse(MIDDLE, MIDDLE, 1.5 + 5 * grow, 1.5 + 5 * grow, 18))
    elif heat > 0.02 and not solid:
        reach = size * (0.72 - 0.3 * (1 - heat))
        core = painted(theme["light"], *star(MIDDLE, MIDDLE, reach * 1.1, 4 * heat + 1)) + painted(theme["white"], ellipse(MIDDLE, MIDDLE, reach * 0.5 * heat + 1, reach * 0.5 * heat * SQUASH + 1, 28))
    out += layer("middle of the light", core, 235)
    # the near wall: thin in the middle of the ball, and bright at its edge
    near = painted(theme["middle"], ball.band(1.0, 0.62)) + painted(theme["middle"], ball.band(1.0, 0.78)) + painted(theme["light"], ball.band(1.0, 0.89)) if lives else []
    out += layer("near wall", near if not solid else [], (62 if name not in ("nature", "sand") else 26) * there)
    out += layer("near surface", surface(True), (255 if solid else 215) * there)
    # a solid ball is round by its shade: dark below at the right
    shade = []
    if lives and solid and size > 8:
        for outer, inner in ((1.0, 0.86), (1.0, 0.72), (1.0, 0.56)):
            edge = ball.edge(outer)
            cut = [(MIDDLE - 0.10 * size + (x - MIDDLE) * inner, MIDDLE - 0.13 * size + (y - MIDDLE) * inner) for x, y in edge]
            arch = [step % 72 for step in range(-14, 37)]
            shade += painted(theme["deep"], [edge[step] for step in arch] + [cut[step] for step in reversed(arch)])
    out += layer("shade", shade, 80 * there)
    shine = []
    if lives and size > 14:
        arch = [(MIDDLE + 0.80 * size * math.cos(a), MIDDLE + 0.80 * size * SQUASH * math.sin(a)) for a in (math.radians(198 + 7 * step) for step in range(11))]
        shine = painted(theme["white"], ribbon(arch, [0.3] + [0.055 * size] * 9 + [0.3]))
    out += layer("shine", shine if name not in ("fire", "death", "nature", "sand", "void", "bone") else [], (210 if name in ("oil", "blood", "poison") else 90 if name == "plague" else 150) * there)
    out += layer("near halos", painted(theme["light"], *halos(ball, size * (1.16 if solid else 1.0), True, theme["halo"])) if lives and theme["halo"] else [], 200 * there)
    rim = painted(theme["light"], ball.band(1.02, 0.955)) + painted(theme["white"], ball.band(1.005, 0.985)) if lives else []
    if name in ("blood", "oil", "poison", "nature", "sand", "death", "fire", "plague", "bone"):
        rim = painted(theme["light" if name in ("oil", "fire") else "dark" if name in ("bone", "plague") else "middle"], ball.band(1.01, 0.975)) if lives else []
    out += layer("edge", rim, (225 if name not in ("nature", "sand", "bone") else 110) * there)
    dark, bright = rays(ball, theme["ray"], there, True, frame) if lives else ([], [])
    tone = "light" if theme["ray"] in ("ray", "bolt") else "dark" if name in ("blood", "oil", "death", "plague") else "middle"
    out += layer("near rays", painted(theme[tone], *dark) + (painted(theme["white" if theme["ray"] != "flame" else "light"], *bright) if bright else []) if dark else [], 225 * there)
    return out + layer("near pieces", pieces(ball, True), 255)


def burning(frame):
    """A frame of the nova of oil. The oil breaks and coats the ground, and then the coat burns under a ball of fire."""
    last = FRAMES - 1
    fire = frame - nova_oil.SPARK + 3
    below = layer("coat", nova_oil.coat(MIDDLE, frame)) + layer("far flames", nova_oil.flames(MIDDLE, frame, False), 245)
    oil = frame_of(min(frame, last), "oil")
    ball = frame_of(fire if 3 <= fire <= last else last, "fire")
    # the ball of fire starts at the spark on the ground, and it comes up as it grows
    ball = moved(ball, shift(0, nova_oil.LOW * (1 - smooth((fire - 5) / 8))))
    ball = ["layer fire: " + each[6:] if each.startswith("layer ") else each for each in ball]
    above = layer("drops", nova_oil.rain(MIDDLE, frame, Ball(min(frame, last), THEMES["oil"]).size)) + layer("near flames", nova_oil.flames(MIDDLE, frame, True), 245)
    return below + oil + ball + above + layer("smoke", nova_oil.smoke(MIDDLE, frame), 120) + layer("spark", nova_oil.spark(MIDDLE, frame))


def swallowed(frame):
    """A frame of the nova of the void. It pulls all to one point, and then the ball comes out of that point."""
    first = math.ceil(GATHER * (FRAMES - 1))
    ball = frame_of(first + frame - nova_void.PULL, "void") if frame >= nova_void.PULL else [each for each in frame_of(FRAMES - 1, "void") if each.startswith("layer ")]
    return nova_void.pulled(MIDDLE, frame, THEMES["void"], layer) + ball


def macro(name):
    there = set()
    count = nova_oil.GONE if name == "oil" else nova_void.PULL + FRAMES - math.ceil(GATHER * (FRAMES - 1)) if name == "void" else FRAMES
    drawn = {"oil": burning, "void": swallowed}.get(name, lambda frame: frame_of(frame, name))
    out = ["; %s_nova: drawn by rpx" % name, "new-sprite %d %d" % (SIDE, SIDE), "contour"]
    for frame in range(count):
        out += (["new-empty-frame"] if frame else []) + ["frame-duration %d" % (70 if frame / FRAMES < GATHER and name != "void" else 55)]
        for each in drawn(frame):
            if each.startswith("layer "):
                out.append(("select-layer " if each in there else "new-layer ") + each[6:])
                there.add(each)
            else:
                out.append(each)
    return out


if __name__ == "__main__":
    if len(sys.argv) != 3 or sys.argv[1] not in THEMES:
        sys.exit(__doc__)
    written(sys.argv[2], macro(sys.argv[1]))

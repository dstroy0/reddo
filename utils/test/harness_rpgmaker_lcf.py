# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The part of `harness.py reddo2d playable` for a map of RPG Maker 2000 or 2003.

The check reads the map and the database in Python. The shapes of the tiles come from the source of EasyRPG, `easy_tilemap_layer.cpp`, in a
folder `source/old` beside a folder above the project. With no such folder the maps do not go. The pictures, the flags and the events of the
`.game.map` go through the same steps as those of MV (harness_rpgmaker.py)"""
import functools
import os
import re
import shutil
import struct
import subprocess

import harness_rpgmaker
import harness_rpgmaker_ruby
import harness_spine

ENDS = (".lmu",)
SIDE = 16
KINDS = (".png", ".xyz", ".bmp")


class Chunks:
    """The members of a record of an LCF file by their numbers."""

    def __init__(self, data, at=0):
        self.data, self.at = data, at

    def number(self):
        value = 0
        while True:
            byte = self.data[self.at]
            self.at += 1
            value = value << 7 | byte & 127
            if byte < 128:
                return value - (1 << 32) if value >= 1 << 31 else value

    def record(self):
        members = {}
        while self.at < len(self.data):
            kind = self.number()
            if not kind:
                break
            size = self.number()
            members[kind] = self.data[self.at:self.at + size]
            self.at += size
        return members

    def records(self):
        return {self.number(): self.record() for _ in range(self.number())}


def head_past(data):
    """The members of a file after the name of its form."""
    chunks = Chunks(data)
    chunks.at = chunks.number() + chunks.at
    return chunks.record()


def number_of(members, kind, value):
    return Chunks(members[kind]).number() if kind in members else value


def shorts_of(data):
    return list(struct.unpack("<%dH" % (len(data) // 2), data))


def number_name(data):
    """The name of a file, which a project of the check has in letters of ASCII."""
    return data.decode("ascii")


@functools.lru_cache(maxsize=2)
def shapes(folder):
    """The shapes of the shore and those of the autotiles in the source of EasyRPG."""
    with open(os.path.join(folder, "easy_tilemap_layer.cpp"), encoding="utf-8") as handle:
        text = handle.read()
    shore = re.search(r"BlockA_Subtiles_IDS\[47\]\[2\]\[2\] = \{(.*?)\n\};", text, re.S).group(1).split("#define N -1")[1].split("#undef")[0]
    block = re.search(r"BlockD_Subtiles_IDS\[50\]\[2\]\[2\]\[2\] = \{(.*?)\n\};", text, re.S).group(1).split("B-R")[1]
    one = [-1 if each == "N" else int(each) for each in re.findall(r"N|\d", shore)]
    two = [int(each) for each in re.findall(r"\d", block)]
    return [one[at:at + 4] for at in range(0, len(one), 4)], [[two[at + part:at + part + 2] for part in (0, 2, 4, 6)] for at in range(0, len(two), 8)]


def project_of(path):
    """The members of the map, and those of its chipset."""
    with open(path, "rb") as handle:
        level = head_past(handle.read())
    with open(os.path.join(os.path.dirname(path), "RPG_RT.ldb"), "rb") as handle:
        database = head_past(handle.read())
    chipset = Chunks(database[20]).records()[number_of(level, 1, 1)]
    chipset["terrains"] = {number: tuple(bool(number_of(each, kind, value)) for kind, value in ((5, 0), (6, 0), (7, 1), (9, 1)))
                           for number, each in Chunks(database[16]).records().items()} if 16 in database else {}
    stem = os.path.join(os.path.dirname(path), "ChipSet", number_name(chipset[2]))
    return level, chipset, next((stem + kind for kind in KINDS if os.path.isfile(stem + kind)), "")


def is_atlas(path, _):
    """Whether the project has the database and the chipset of the map, and EasyRPG is there for the shapes."""
    try:
        folder = harness_rpgmaker_ruby.sources(os.path.dirname(path))
        return bool(folder and project_of(path)[2]) and os.path.isfile(os.path.join(folder, "easy_tilemap_layer.cpp"))
    except (OSError, ValueError, KeyError, IndexError, struct.error):
        return False


def kept(number, upper):
    """The number of a tile in the check: 0 for none, then those of the lower layer, and from 6001 on those of the upper one."""
    if upper:
        return number - 10000 + 6001 if 10000 <= number < 10144 else 0
    return number + 1 if number < 3150 or 4000 <= number < 4600 or 5000 <= number < 5144 else 0


def rects_of(tables, tile, frame, cyclic):
    """The rectangles of a tile, as `Draw` and the two calls that make the autotiles in `TilemapLayer` give them."""
    number, shore, block = tile - 1, tables[0], tables[1]
    if number >= 6000:
        at = number - 6000
        x, y = (18 + at % 6, 8 + at // 6) if at < 48 else (24 + (at - 48) % 6, (at - 48) // 6)
    elif number >= 5000:
        at = number - 5000
        x, y = (12 + at % 6, at // 6) if at < 96 else (18 + (at - 96) % 6, (at - 96) // 6)
    elif 3000 <= number < 4000:
        x, y = 3 + (number - 3000) // 50, 4 + frame % 4
    else:
        quarters = []
        if number >= 4000:
            at, shape = divmod(number - 4000, 50)
            left, top = (at % 2 * 3, 8 + at // 2 * 4) if at < 4 else (6 + at % 2 * 3, (at - 4) // 2 * 4)
            quarters = [(left + x, top + y) for x, y in block[shape]]
        else:
            form, deep, shape = number // 1000, number % 1000 // 50, number % 50
            step = frame % 3 if cyclic else (0, 1, 2, 1)[frame % 4]
            if shape >= 47 or deep >= 16:
                return []
            for part in range(4):
                bit = deep >> part & 1
                x, y = (step, 4 + (bit ^ 3 if form == 2 else bit)) if shore[shape][part] < 0 else (step + (3 if form == 1 else 0), shore[shape][part])
                over = bit * 2 if form == 2 else bit
                quarters.append((step, 4 + over) if deep and shape and over else (x, y))
        return [(0, x + part % 2 / 2, y + part // 2 / 2, part % 2 / 2, part // 2 / 2, 0.5, 0.5) for part, (x, y) in enumerate(quarters)]
    return [(0, x, y, 0, 0, 1, 1)]


def passage_of(tables, lower, upper):
    """The names of the flags of a cell, as `IsPassableTile`, `IsPassableLowerTile` and `IsCounter` of `Game_Map` have them."""
    terrains, below, above, vehicles = tables
    number, top = lower - 1, above[upper - 6001]
    part = number // 1000 if number < 3000 else 3 + (number - 3000) // 50 if number < 4000 else 6 + (number - 4000) // 50 if number < 5000 else 18 + number - 5000
    wall = 4000 <= number < 5000 and below[part] & 0x20 and (number - 4000) % 50 in (20, 21, 22, 23, 33, 34, 35, 36, 37, 42, 43, 45, 46)
    names = set()
    for bit, name in ((1, "no_down"), (2, "no_left"), (4, "no_right"), (8, "no_up")):
        if not top & bit or top & 0x10 and not wall and not below[part] & bit:
            names.add(name)
    names = {"solid"} if len(names) == 4 else names
    names |= {"counter"} if top & 0x40 else set()
    boat, ship, over, land = vehicles.get(terrains[part], (False,) * 4)
    names |= set() if boat and top & 0x10 else {"no_boat"}
    names |= set() if ship and top & 0x10 else {"no_ship"}
    names |= set() if over else {"no_airship"}
    names |= set() if land and top & 15 and (wall or below[part] & 15) else {"no_landing"}
    return names | ({"terrain_%d" % terrains[part]} if terrains[part] else set()), below[part] & 0x10, top & 0x10


def played(reddo, source, work):
    """A map imported in a project with its database and its chipset: its first fault, the count of its cells, and that of its pictures."""
    level, chipset, image = project_of(source)
    tables = shapes(harness_rpgmaker_ruby.sources(os.path.dirname(source)))
    os.makedirs(os.path.join(work, "ChipSet"))
    copy = os.path.join(work, os.path.basename(source))
    shutil.copyfile(source, copy)
    shutil.copyfile(os.path.join(os.path.dirname(source), "RPG_RT.ldb"), os.path.join(work, "RPG_RT.ldb"))
    shutil.copyfile(image, os.path.join(work, "ChipSet", os.path.basename(image)))
    done = subprocess.run([reddo, "import", copy], stdin=subprocess.DEVNULL, capture_output=True, text=True, errors="replace",
                          timeout=harness_spine.SECONDS)
    if done.returncode != 0:
        return (done.stdout + done.stderr).strip()[-300:].replace("\n", " | "), (0, 0, 0)
    wide, tall = number_of(level, 2, 20), number_of(level, 3, 15)
    lower = [kept(each, False) for each in shorts_of(level[71])]
    upper = [kept(each, True) for each in shorts_of(level[72])]
    chip = (shorts_of(chipset[3]) if 3 in chipset else [1] * 162, list(chipset.get(4, bytes([15] * 162))),
            list(chipset.get(5, bytes([31] + [15] * 143))), chipset["terrains"])
    flags = [0] * 8192
    for one, other in set(zip(lower, upper)):
        _, below, above = passage_of(chip, one, other)
        flags[one], flags[other] = below, above
    cyclic, fast = number_of(chipset, 11, 0), number_of(chipset, 12, 0)
    nothing = [0] * (wide * tall)
    shown = {"width": wide, "height": tall, "data": lower + upper + nothing * 4, "scrollType": 0,
             "events": [{"id": number, "x": number_of(each, 2, 0), "y": number_of(each, 3, 0)}
                        for number, each in (Chunks(level[81]).records() if 81 in level else {}).items()]}
    form = harness_rpgmaker.Form(
        rects=lambda tile, frame, table: rects_of(tables, tile, frame, cyclic), edge=lambda tile: [],
        frames=lambda tile: 1 if tile > 3150 else 4 if tile > 3000 else 3 if cyclic else 4,
        passage=lambda cells, region: passage_of(chip, cells[1], cells[0])[0],
        time=lambda tile: 100 if 3000 < tile <= 3150 else 200 if fast else 400, levels=2, tables=False)
    stem = copy[:-len(".lmu")]
    fault = harness_rpgmaker.compared((shown, flags, [("keyed", image)] + [""] * 31, SIDE), form, stem + ".game.map", stem + ".game.png")
    if not fault[0]:
        package = os.path.join(work, "package")
        fault = (harness_rpgmaker.packaged(reddo, copy, os.path.join(work, "ChipSet"), os.path.join(package, "ChipSet"),
                                           {"RPG2K_RTP_PATH": os.path.join(work, "nothing") + ";" + package}), fault[1])
    if not fault[0]:
        shutil.rmtree(work, ignore_errors=True)
    return fault

# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The part of `harness.py reddo2d playable` for a map of RPG Maker XP, VX or VX Ace.

The check reads the Marshal files in Python. The shapes of the autotiles come from the sources of mkxp, `mkxp_autotiles.cpp` and
`mkxp_autotilesvx.cpp`, in a folder `source/old` beside a folder above the project. With no such folder the maps do not go. The pictures,
the flags and the events of the `.game.map` go through the same steps as those of MV (harness_rpgmaker.py)"""
import functools
import os
import re
import shutil
import struct
import subprocess

import harness_rpgmaker
import harness_spine

ENDS = tuple("Map%03d.%s" % (number, end) for number in range(1, 1000) for end in ("rxdata", "rvdata", "rvdata2"))
SIDE = 32


class Marshal:
    """A file of the Marshal format 4.8 as lists, dictionaries, texts and numbers. An object is a dictionary of its members."""

    def __init__(self, data):
        self.data, self.at, self.names, self.objects = data, 2, [], []

    def bytes(self, count):
        self.at += count
        return self.data[self.at - count:self.at]

    def number(self):
        first = struct.unpack("b", self.bytes(1))[0]
        if first == 0:
            return 0
        if abs(first) > 4:
            return first - 5 if first > 0 else first + 5
        whole = int.from_bytes(self.bytes(abs(first)), "little")
        return whole if first > 0 else whole - (1 << (8 * -first))

    def kept(self, value):
        self.objects.append(value)
        return value

    def members(self, into):
        for _ in range(self.number()):
            name = self.value()
            into[name.lstrip("@")] = self.value()
        return into

    def value(self):
        kind = self.bytes(1)
        if kind in b"0TF":
            return {b"0": None, b"T": True, b"F": False}[kind]
        if kind == b"i":
            return self.number()
        if kind == b":":
            self.names.append(self.bytes(self.number()).decode("utf-8"))
            return self.names[-1]
        if kind == b";":
            return self.names[self.number()]
        if kind == b"@":
            return self.objects[self.number()]
        if kind == b"I":
            value = self.value()
            self.members({})
            return value
        if kind == b'"':
            return self.kept(self.bytes(self.number()).decode("utf-8", "replace"))
        if kind == b"f":
            return self.kept(float(self.bytes(self.number())))
        if kind == b"[":
            into = self.kept([])
            into.extend([self.value() for _ in range(self.number())])
            return into
        if kind in b"{}":
            into = self.kept({})
            for _ in range(self.number()):
                key = self.value()
                into[key] = self.value()
            if kind == b"}":
                self.value()
            return into
        if kind == b"o":
            into = self.kept({})
            self.value()
            return self.members(into)
        if kind == b"u":
            self.value()
            return self.kept(self.bytes(self.number()))
        raise ValueError("a value of the kind %r at %d" % (kind, self.at))


def table_of(raw):
    """The numbers of a `Table` of RPG Maker."""
    count = struct.unpack("<5i", raw[:20])[4]
    return list(struct.unpack("<%dH" % count, raw[20:20 + 2 * count]))


@functools.lru_cache(maxsize=8)
def sources(folder):
    """The folder of the sources of mkxp for a project, or an empty text."""
    while True:
        found = os.path.join(folder, "source", "old")
        if os.path.isfile(os.path.join(found, "mkxp_autotiles.cpp")):
            return found
        if os.path.dirname(folder) == folder:
            return ""
        folder = os.path.dirname(folder)


@functools.lru_cache(maxsize=8)
def rows_of(folder, name, table):
    """The corners of the quarters of an autotile in a table of mkxp, in halves of a tile."""
    with open(os.path.join(folder, name), encoding="utf-8") as handle:
        body = re.search(r"\b%s\[\] =\s*\{(.*?)\n\};" % table, handle.read(), re.S).group(1)
    return [tuple(int(float(number.rstrip("f")) // 16) for number in each.split(",")[:2]) for each in re.findall(r"\{([^{}]*)\}", body)]


def shapes_ace(folder):
    """The tables of MV from those of mkxp. A quarter of a waterfall is half of its rectangle, which is one tile high."""
    floor = rows_of(folder, "mkxp_autotilesvx.cpp", "autotileVXRectsA")
    wall = rows_of(folder, "mkxp_autotilesvx.cpp", "autotileVXRectsB")
    with open(os.path.join(folder, "mkxp_tileatlasvx.cpp"), encoding="utf-8") as handle:
        text = handle.read()
    with open(os.path.join(folder, "mkxp_autotilesvx.cpp"), encoding="utf-8") as handle:
        text += handle.read()
    fall = [int(float(each.split(",")[0].rstrip("f")) // 16) for each in re.findall(
        r"\{([^{}]*)\}", re.search(r"\bautotileVXRectsC\[\] =\s*\{(.*?)\n\};", text, re.S).group(1))]
    return {"FLOOR": [[list(floor[at * 4 + part]) for part in range(4)] for at in range(48)],
            "WALL": [[list(wall[at * 4 + part]) for part in range(4)] for at in range(16)],
            "WATERFALL": [[[fall[at * 2 + part % 2], part // 2] for part in range(4)] for at in range(4)]}


def edge_ace(folder, tile):
    """The rectangles of the edge of a table: the lower halves of the two last quads of `readAutotileA2` of mkxp, which start 8 pixels above the
    cell. A quad of no size has no legs."""
    kind, shape = divmod(tile - 2816, 48)
    rects = rows_of(folder, "mkxp_autotilesvx.cpp", "autotileVXRectsA2")[shape * 6 + 4:shape * 6 + 6]
    sizes = legs_of(folder)[shape * 6 + 4:shape * 6 + 6]
    return [(1, kind % 8 * 2 + x / 2, kind // 8 * 3 + y / 2 + 0.25, at / 2, 0, 0.5, 0.25) for at, ((x, y), size) in enumerate(zip(rects, sizes)) if size]


@functools.lru_cache(maxsize=2)
def legs_of(folder):
    """The sizes of the quads of the tables of mkxp."""
    with open(os.path.join(folder, "mkxp_autotilesvx.cpp"), encoding="utf-8") as handle:
        body = re.search(r"\bautotileVXRectsA2Sizes\[\] =\s*\{(.*?)\};", handle.read(), re.S).group(1)
    return [float(each) for each in body.replace(",", " ").split()]


def project_of(path):
    """The map, its tileset, and whether it is a map of XP."""
    def of(name):
        with open(os.path.join(os.path.dirname(path), name), "rb") as handle:
            return Marshal(handle.read()).value()
    level, xp = of(os.path.basename(path)), path.endswith(".rxdata")
    if path.endswith(".rvdata"):
        folder = os.path.join(os.path.dirname(os.path.dirname(path)), "Graphics", "System")
        names = ["TileA%d" % number for number in range(1, 6)] + ["TileB", "TileC", "TileD", "TileE"]
        return level, of("System.rvdata"), [os.path.join(folder, name + ".png") for name in names], False
    tileset = of("Tilesets.rxdata" if xp else "Tilesets.rvdata2")[level["tileset_id"]]
    graphics = os.path.join(os.path.dirname(os.path.dirname(path)), "Graphics")
    if xp:
        names = [("Autotiles", name) for name in tileset["autotile_names"]] + [("Tilesets", tileset["tileset_name"])]
    else:
        names = [("Tilesets", name) for name in tileset["tileset_names"]]
    images = [os.path.join(graphics, folder, name + ".png") if name else "" for folder, name in names]
    return level, tileset, images, xp


def drawn_images(path):
    """The images that the tiles of the map need."""
    level, _, images, xp = project_of(path)
    data = table_of(level["data"])[:3 * level["width"] * level["height"]]
    needed = set()
    for tile in set(data):
        if xp:
            needed |= {min(tile // 48 - 1, 7)} if tile >= 48 else set()
        elif tile:
            needed.add(harness_rpgmaker.rects_of({"FLOOR": [[]] * 48, "WALL": [[]] * 48, "WATERFALL": [[]] * 48}, tile, 0, False)[0][0]
                       if tile < 2048 else 0 if tile < 2816 else 1 if tile < 4352 else 2 if tile < 5888 else 3)
    return [images[at] for at in needed if at < len(images) and images[at]]


def is_atlas(path, _):
    """Whether the map has a tile, the project has the images of its tiles, and mkxp is there for the shapes."""
    try:
        images = drawn_images(path)
        return bool(images and sources(os.path.dirname(path))) and all(os.path.isfile(each) for each in images)
    except (OSError, ValueError, KeyError, IndexError, TypeError, struct.error):
        return False


def level_of(path):
    """The map with the members and the layers of one of MV, the flags of its tiles, and its images."""
    level, tileset, images, xp = project_of(path)
    data, places = table_of(level["data"]), level["width"] * level["height"]
    vx = "passages" in tileset and not xp
    last = [0] * places if xp or vx else data[3 * places:]
    if vx:
        wide = level["width"]
        for at in range(places):
            walls = [at % wide and 4352 <= data[at - 1 - up] < 8192 for up in (0, wide) if at >= up]
            ground = 2816 <= data[at] < 4352 and (data[at] - 2816) // 48 % 8 != 6 or 1552 <= data[at] < 1664
            last[at] = 5 if all(walls) and ground else 0
    flat = data[:3 * places] + [0] * places + [each & 15 for each in last] + [each >> 8 for each in last]
    if xp:
        flags = [table_of(tileset[name]) for name in ("passages", "priorities", "terrain_tags")]
        flags = [passage | (0x10 if priority else 0) | terrain << 12 for passage, priority, terrain in zip(*flags)]
    elif vx:
        # the check of the tables wants the mark of a counter for each tile of the last column of A2, and for no other one
        flags = table_of(tileset["passages"])
    else:
        flags = table_of(tileset["flags"])
    events = [{"id": each["id"], "x": each["x"], "y": each["y"]} for each in level["events"].values()]
    shown = {"width": level["width"], "height": level["height"], "data": flat, "scrollType": level.get("scroll_type", 0), "events": events}
    return shown, flags + [0] * (8192 - len(flags)), images + [""] * (32 - len(images)), xp


def pictures_xp(images, tile):
    """The pictures of a tile of XP, 8 at most."""
    if tile < 48 or tile >= 384 or not images[tile // 48 - 1]:
        return 1
    _, width, height = harness_rpgmaker.picture(images[tile // 48 - 1])
    return min(8, max(1, width // (SIDE if height == SIDE else 3 * SIDE)))


def passage_vx(flags, cells):
    """The names of the flags of a cell of VX, as `passable?`, `bush?` and `counter?` of its `Game_Map` have them. `cells` has the top first."""
    def open_for(mark):
        return next((not flags[tile] & mark for tile in cells if not flags[tile] & 0x10), False)
    names = {"solid"} if not open_for(1) else set()
    for mark, name in ((2, "no_boat"), (4, "no_ship"), (8, "no_landing")):
        names |= set() if open_for(mark) else {name}
    return names | ({"bush"} if flags[cells[1]] & 0x40 else set()) | ({"counter"} if flags[cells[2]] & 0x80 else set())


def priority_fault(source, game):
    """The first tile of XP with a priority that its layer sorts at a wrong row, or nothing. The row is that of `handleTile` of mkxp: the foot
    of the tile, plus 32 pixels for each priority past the first."""
    level, tileset, _, _ = project_of(source)
    data, priorities, wide = table_of(level["data"]), table_of(tileset["priorities"]), level["width"]
    with open(game, encoding="utf-8") as handle:
        text = handle.read()
    seen = 0
    for number, priority, offset, rows in re.findall(r'  layer id \d+ name "over (\d) priority (\d)"[^\n]*\n    properties :\n      property name '
                                                     r"tilemap_mode value individual\n      property name sort_offset_y type int value (\d+)\n    end\n"
                                                     r"    data encoding csv :\n(.*?)    end\n", text, re.S):
        if int(offset) != (int(priority) - 1) * SIDE:
            return "the priority %s sorts at %s" % (priority, offset)
        for y, row in enumerate(rows.splitlines()):
            for x, tile in enumerate(row.split()):
                if tile != "0":
                    seen += 1
                    own = priorities[data[((int(number) - 1) * level["height"] + y) * wide + x]]
                    if min(own, 5) != int(priority):
                        return "the cell %d, %d has the priority %d in the layer of %s" % (x, y, own, priority)
    wanted = sum(1 for tile in data if tile >= 48 and priorities[tile])
    return "" if seen == wanted else "%d tiles with a priority and not %d" % (seen, wanted)


def rects_xp(folder, images, tile, frame):
    """The rectangles of a tile of XP, as `handleTile` and `handleAutotile` of mkxp give them."""
    if tile < 48:
        return []
    if tile >= 384:
        return [(7, (tile - 384) % 8, (tile - 384) // 8, 0, 0, 1, 1)]
    image = tile // 48 - 1
    if not images[image]:
        return []
    _, width, height = harness_rpgmaker.picture(images[image])
    if height == SIDE:
        return [(image, frame % max(1, width // SIDE), 0, 0, 0, 1, 1)]
    quarters = rows_of(folder, "mkxp_autotiles.cpp", "autotileRects")[tile % 48 * 4:tile % 48 * 4 + 4]
    left = frame % max(1, width // (3 * SIDE)) * 3
    return [(image, left + x / 2, y / 2, at % 2 / 2, at // 2 / 2, 0.5, 0.5) for at, (x, y) in enumerate(quarters)]


def passage_xp(flags, cells):
    """The names of the flags of a cell of XP, as `passable?` and the calls after it in `Game_Map` have them."""
    sides = set()
    for bit, name in ((1, "no_down"), (2, "no_left"), (4, "no_right"), (8, "no_up")):
        for tile in cells:
            if flags[tile] & bit:
                sides.add(name)
            if flags[tile] & bit or not flags[tile] & 0x10:
                break
    names = {"solid"} if len(sides) == 4 else sides
    for bit, name in ((0x40, "bush"), (0x80, "counter")):
        names |= {name} if any(flags[tile] & bit for tile in cells) else set()
    terrain = next((flags[tile] >> 12 for tile in cells if flags[tile] >> 12), 0)
    return names | ({"terrain_%d" % terrain} if terrain else set())


def played(reddo, source, work):
    """A map imported in a project with its data and its images: its first fault, the count of its cells, and that of its pictures."""
    os.makedirs(os.path.join(work, "Data"))
    level, flags, images, xp = level_of(source)
    folder = sources(os.path.dirname(source))
    vx, marks = source.endswith(".rvdata"), list(flags)
    if vx:
        flags = [flag & 0x10 | (0x80 if 2816 <= tile < 4352 and (tile - 2816) // 48 % 8 == 7 else 0) for tile, flag in enumerate(flags)]
    for name in (os.path.basename(source), "Tilesets.rxdata" if xp else "System.rvdata" if vx else "Tilesets.rvdata2"):
        shutil.copyfile(os.path.join(os.path.dirname(source), name), os.path.join(work, "Data", name))
    for path in images:
        if path and os.path.isfile(path):
            to = os.path.join(work, "Graphics", os.path.basename(os.path.dirname(path)))
            os.makedirs(to, exist_ok=True)
            shutil.copyfile(path, os.path.join(to, os.path.basename(path)))
    copy = os.path.join(work, "Data", os.path.basename(source))
    done = subprocess.run([reddo, "import", copy], stdin=subprocess.DEVNULL, capture_output=True, text=True, errors="replace",
                          timeout=harness_spine.SECONDS)
    if done.returncode != 0:
        return (done.stdout + done.stderr).strip()[-300:].replace("\n", " | "), (0, 0, 0)
    images = [path if path and os.path.isfile(path) else "" for path in images]
    tables = shapes_ace(folder)
    form = harness_rpgmaker.Form(
        rects=(lambda tile, frame, table: rects_xp(folder, images, tile, frame)) if xp else
        (lambda tile, frame, table: harness_rpgmaker.rects_of(tables, tile, frame, table)),
        edge=lambda tile: edge_ace(folder, tile), ruby=not xp,
        frames=lambda tile: pictures_xp(images, tile) if xp else harness_rpgmaker.frames_of(tile),
        passage=(lambda cells, region: passage_xp(flags, cells)) if xp else (lambda cells, region: passage_vx(marks, cells)) if vx else
        (lambda cells, region: harness_rpgmaker.passage_of(flags, cells, region)),
        time=375 if xp else 500, levels=3, tables=not xp)
    stem = copy[:-len(os.path.splitext(copy)[1])]
    fault = harness_rpgmaker.compared((level, flags, images, SIDE), form, stem + ".game.map", stem + ".game.png")
    if xp and not fault[0]:
        fault = (priority_fault(source, stem + ".game.map"), fault[1])
    if not fault[0]:
        with open(os.path.join(work, "Game.ini"), "w", encoding="ascii") as handle:
            handle.write("[Game]\r\nLibrary=RGSS.dll\r\nRTP1=Pack One\r\nRTP2=\r\n")
        engine = "RGSS" if xp else "RGSS2" if vx else "RGSS3"
        package = os.path.join(work, "common", "Enterbrain", engine, "Pack One", "Graphics")
        fault = (harness_rpgmaker.packaged(reddo, copy, os.path.join(work, "Graphics"), package,
                                           {"CommonProgramFiles(x86)": os.path.join(work, "common")}), fault[1])
    if not fault[0]:
        shutil.rmtree(work, ignore_errors=True)
    return fault

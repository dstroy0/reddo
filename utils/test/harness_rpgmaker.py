# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The part of `harness.py reddo2d playable` for a map of RPG Maker MV or MZ.

The check takes the shapes of the autotiles from the script `rpg_core.js` or `rmmz_core.js` of the project itself. With them it makes the
picture of each cell in Python. The `.game.map` of the import must give each cell the same pictures in the same order, with each picture of
the water. Its flags must be those of the passage of the cell, and its objects must be the events"""
import collections
import functools
import json
import os
import re
import shutil
import struct
import subprocess
import zlib

import harness_frames
import harness_spine

ENDS = tuple("Map%03d.json" % number for number in range(1, 1000))

# What a version of RPG Maker does with a tile. `rects` gives the rectangles of a tile in a frame, and `edge` those of the edge of a table.
# `frames` is the count of the frames of a tile. `passage` gives the flags of a cell from its tiles, top first, and its region. `time` is
# that of a frame, `levels` is the count of the layers of tiles, and `tables` tells whether a tile can be a table
Form = collections.namedtuple("Form", "rects edge frames passage time levels tables ruby", defaults=(False,))


@functools.lru_cache(maxsize=64)
def picture(path):
    """The rows of an image as RGBA bytes, and its size. The first color is clear in an image whose path is a pair with `keyed`."""
    keyed = isinstance(path, tuple)
    with open(path[1] if keyed else path, "rb") as handle:
        data = handle.read()
    head, palette, clear, body = None, [], b"", b""
    for kind, part in harness_frames.chunks_of(data):
        if kind == b"IHDR":
            head = struct.unpack(">IIBBBBB", part)
        elif kind == b"PLTE":
            palette = [tuple(part[at:at + 3]) for at in range(0, len(part), 3)]
        elif kind == b"tRNS":
            clear = part
        elif kind == b"IDAT":
            body += part
    width, height = head[:2]
    clear = b"\0" if keyed else clear
    if head[2] == 8 and head[3] == 6 and not head[6]:
        rows, _ = harness_frames.rows_unfiltered(zlib.decompress(body), 0, width, height, 8, 4)
        return [bytes(row) for row in rows], width, height
    rows = harness_frames.picture_of(body, head, palette, clear, width, height)
    return [bytes(value for pixel in row for value in pixel) for row in rows], width, height


@functools.lru_cache(maxsize=16)
def shapes(project):
    """The three tables of the autotiles in the script of the project."""
    for name in ("rpg_core.js", "rmmz_core.js"):
        path = os.path.join(project, "js", name)
        if os.path.isfile(path):
            with open(path, encoding="utf-8") as handle:
                text = handle.read()
            found = {}
            for table in ("FLOOR", "WALL", "WATERFALL"):
                body = re.search(r"Tilemap\.%s_AUTOTILE_TABLE = (\[.*?\]);" % table, text, re.S).group(1)
                found[table] = json.loads(body)
            return found
    return None


def rects_of(tables, tile, frame, table):
    """The rectangles of a tile, as `_addTile` of `Tilemap` gives them for a tile of one unit: the image, the source, the place and the size."""
    if tile < 2048:
        image = 4 if tile >= 1536 else 5 + tile // 256
        return [(image, (tile // 128 % 2) * 8 + tile % 8, tile % 256 // 8 % 16, 0, 0, 1, 1)]
    kind, shape = divmod(tile - 2048, 48)
    down, across = divmod(kind, 8)
    form = "FLOOR"
    if tile < 2816:
        image, water = 0, (0, 1, 2, 1)[frame % 4]
        if kind < 4:
            x, y = (water * 2, kind * 3) if kind < 2 else (6, (kind - 2) * 3)
        else:
            x, y = across // 4 * 8, down * 6 + across // 2 % 2 * 3
            if kind % 2 == 0:
                x += water * 2
            else:
                x, y, form = x + 6, y + frame % 3, "WATERFALL"
    elif tile < 4352:
        image, x, y = 1, across * 2, (down - 2) * 3
    elif tile < 5888:
        image, x, y, form = 2, across * 2, (down - 6) * 2, "WALL"
    else:
        image, x, y = 3, across * 2, int((down - 10) * 2.5 + (0.5 if down % 2 else 0))
        form = "WALL" if down % 2 else "FLOOR"
    if shape >= len(tables[form]):
        return []
    rects = []
    for at, (qx, qy) in enumerate(tables[form][shape]):
        left, top = at % 2 / 2, at // 2 / 2
        if table and qy in (1, 5):
            rects.append((image, x + ((4 - qx) % 4 if qy == 1 else qx) / 2, y + 1.5, left, top, 0.5, 0.5))
            rects.append((image, x + qx / 2, y + qy / 2, left, top + 0.25, 0.5, 0.25))
        else:
            rects.append((image, x + qx / 2, y + qy / 2, left, top, 0.5, 0.5))
    return rects


def frames_of(tile):
    """The frames after which a tile begins again: 12 for water, and 1 for a tile that stands still, as the kinds 2 and 3 of the water do."""
    return 12 if 2048 <= tile < 2816 and (tile - 2048) // 96 != 1 else 1


def edge_of(tables, tile):
    """The rectangles of the edge of a table, as `_addTableEdge` gives them."""
    kind, shape = divmod(tile - 2048, 48)
    down, across = divmod(kind, 8)
    return [(1, across * 2 + qx / 2, (down - 2) * 3 + qy / 2 + 0.25, at / 2, 0, 0.5, 0.25)
            for at, (qx, qy) in enumerate(tables["FLOOR"][shape][2:])]


def drawn(images, rects, side):
    """The picture of the rectangles as rows of RGBA bytes, each one over those before it."""
    canvas = [bytearray(side * 4) for _ in range(side)]
    for image, x, y, left, top, wide, tall in rects:
        if not images[image]:
            continue
        rows, width, height = picture(images[image])
        x, y, left, top, wide, tall = (int(each * side) for each in (x, y, left, top, wide, tall))
        for row in range(tall):
            line = rows[y + row][x * 4:(x + wide) * 4] if y + row < height else b""
            for at in range(0, len(line), 4):
                if line[at + 3] == 255 or line[at + 3] and not canvas[top + row][left * 4 + at + 3]:
                    canvas[top + row][left * 4 + at:left * 4 + at + 4] = line[at:at + 4]
                elif line[at + 3]:
                    under = tuple(canvas[top + row][left * 4 + at:left * 4 + at + 4])
                    canvas[top + row][left * 4 + at:left * 4 + at + 4] = bytes(int(each + 0.5) for each in harness_frames.over(tuple(line[at:at + 4]), under))
    return [bytes(row) for row in canvas]


def same(one, other):
    """Whether two pictures are the same. A pixel with no alpha has no color, and a blended one can round the other way."""
    for first, second in zip(one, other):
        if first != second:
            for at in range(0, len(first), 4):
                pair = first[at:at + 4], second[at:at + 4]
                if pair[0][3] or pair[1][3]:
                    if any(abs(a - b) > 1 for a, b in zip(*pair)):
                        return False
    return True


def passage_of(flags, cells, region):
    """The names of the flags of a cell, as `checkPassage` and the calls after it in `Game_Map` have them."""
    names = set()
    sides = set()
    for bit, name in ((1, "no_down"), (2, "no_left"), (4, "no_right"), (8, "no_up")):
        told = next((flags[tile] & bit for tile in cells if not flags[tile] & 0x10), bit)
        sides |= {name} if told else set()
    names |= {"solid"} if len(sides) == 4 else sides
    for bit, name in ((0x20, "ladder"), (0x40, "bush"), (0x80, "counter"), (0x100, "damage")):
        names |= {name} if any(flags[tile] & bit for tile in cells) else set()
    def open_for(marks):
        for tile in cells:
            if not flags[tile] & 0x10:
                if not flags[tile] & marks:
                    return True
                if flags[tile] & marks == marks:
                    return False
        return False
    names |= set() if open_for(0x200) else {"no_boat"}
    names |= set() if open_for(0x400) else {"no_ship"}
    names |= set() if open_for(0x800) and open_for(0x0F) else {"no_landing"}
    terrain = next((flags[tile] >> 12 for tile in cells if flags[tile] >> 12), 0)
    return names | ({"terrain_%d" % terrain} if terrain else set()) | ({"region_%d" % region} if region else set())


def cell_of(level, flags, form, x, y):
    """What a cell draws: the parts under the events, and those over them. A part is a tile, an edge or a shadow with its number."""
    wide, tall, data = level["width"], level["height"], level["data"]

    def at(layer, row):
        if level["scrollType"] in (1, 3):
            row %= tall
        return data[(layer * tall + row) * wide + x] if row >= 0 else 0

    def table(tile):
        return form.tables and 2816 <= tile < 4352 and flags[tile] & 0x80
    tiles = [at(layer, y) for layer in range(form.levels)]
    parts = [("tile", tile, bool(flags[tile] & 0x10)) for tile in tiles]
    middle = [("shadow", at(4, y) & 15, False)] if at(4, y) & 15 else []
    if form.ruby:
        edges = [[("edge", at(layer, y - 1), False)] if table(at(layer, y - 1)) and form.edge(at(layer, y - 1)) else [] for layer in (0, 1)]
        order = [part for part in parts[:1] + edges[0] + parts[1:2] + edges[1] + middle + parts[2:] if part[1]]
        return [part[:2] for part in order if not part[2]], [part[:2] for part in order if part[2]], tiles, at(5, y)
    if table(at(1, y - 1)) and not table(tiles[1]) and not 4352 <= tiles[0] < 8192:
        middle.append(("edge", at(1, y - 1), False))
    order = [part for part in parts[:2] + middle + parts[2:] if part[1]]
    return [part[:2] for part in order if not part[2]], [part[:2] for part in order if part[2]], tiles, at(5, y)


def is_atlas(path, _):
    """Whether a project has the tileset of the map with its images, and the script with the shapes."""
    try:
        found = project_of(path)
        return shapes(os.path.dirname(os.path.dirname(path))) is not None and all(not each or os.path.isfile(each) for each in found[2])
    except (OSError, ValueError, KeyError, IndexError, TypeError):
        return False


def project_of(path):
    """The map, the flags of its tiles, the images of its tileset and the side of a tile."""
    def of(name):
        with open(os.path.join(os.path.dirname(path), name), encoding="utf-8-sig") as handle:
            return json.load(handle)
    level = of(os.path.basename(path))
    tileset = of("Tilesets.json")[level["tilesetId"]]
    folder = os.path.join(os.path.dirname(os.path.dirname(path)), "img", "tilesets")
    images = [os.path.join(folder, name + ".png") if name else "" for name in tileset["tilesetNames"]]
    flags = tileset["flags"] + [0] * (8192 - len(tileset["flags"]))
    side = of("System.json").get("tileSize", 48) if os.path.isfile(os.path.join(os.path.dirname(path), "System.json")) else 48
    return level, flags, images + [""] * (32 - len(images)), side


def game_of(path):
    """The layers of a `.game.map` with whether each shows and is after the events, its steps, its flags and its objects."""
    with open(path, encoding="utf-8") as handle:
        text = handle.read()
    layers = []
    for found in re.finditer(r"  layer id [^\n]*?( visible 0)? :\n(?:    properties :\n(?:      [^\n]*\n)*    end\n)?    data encoding csv :\n(.*?)    end\n", text, re.S):
        rows = [[int(number) for number in row.split()] for row in found.group(2).splitlines()]
        layers.append((not found.group(1), found.start() > text.index("  objectgroup "), rows))
    steps, flags = {}, {}
    for number, body in re.findall(r"    tile id (\d+) :\n(.*?)\n    end\n", text, re.S):
        steps[int(number)] = [(int(tile), int(time)) for tile, time in re.findall(r"frame tileid (\d+) duration (\d+)", body)]
        flags[int(number)] = set(re.findall(r"property name (\w+) type bool value true", body))
    objects = [tuple(int(each) for each in found) for found in re.findall(r"    object id (\d+)[^\n]*? x (-?\d+) y (-?\d+) width \d+ height \d+\n", text)]
    return layers, steps, flags, objects


def fault_of(source, game, page):
    """The first fault of a map of MV or MZ, and the count of its cells and of its pictures."""
    project = project_of(source)
    tables = shapes(os.path.dirname(os.path.dirname(source)))
    form = Form(rects=lambda tile, frame, table: rects_of(tables, tile, frame, table), edge=lambda tile: edge_of(tables, tile),
                frames=frames_of, passage=lambda cells, region: passage_of(project[1], cells, region),
                time=500, levels=4, tables=True)
    return compared(project, form, game, page)


def packaged(reddo, copy, moved, package, environment):
    """Whether an import with its images in a run-time package, and not in the project, gives the same map and the same image. The
    answer is an empty text, or the fault. `moved` is the folder of the images in the project, `package` is where it goes, and
    `environment` tells the import of it."""
    stem = copy[:-len(os.path.splitext(copy)[1])]
    files = [stem + end for end in (".game.map", ".game.png")]
    first = []
    for path in files:
        with open(path, "rb") as handle:
            first.append(handle.read())
        os.remove(path)
    os.makedirs(os.path.dirname(package), exist_ok=True)
    os.rename(moved, package)
    subprocess.run([reddo, "import", copy], stdin=subprocess.DEVNULL, capture_output=True, timeout=harness_spine.SECONDS)
    if any(os.path.isfile(path) for path in files):
        return "a map with no images gives a map"
    subprocess.run([reddo, "import", copy], stdin=subprocess.DEVNULL, capture_output=True, timeout=harness_spine.SECONDS,
                   env={**os.environ, **environment})
    for path, wanted in zip(files, first):
        if not os.path.isfile(path):
            return "no %s with the images of a package" % os.path.basename(path)
        with open(path, "rb") as handle:
            if handle.read() != wanted:
                return "another %s with the images of a package" % os.path.basename(path)
    return ""


def compared(project, form, game, page):
    """The first fault of the map `game` with the image `page` against the project, and the count of its cells and of its pictures."""
    level, flags, images, side = project
    layers, steps, named, objects = game_of(game)
    events = [(each["id"], each["x"] * side, each["y"] * side) for each in level["events"] if each]
    if objects != events:
        return "the events are %s and not %s" % (objects[:4], events[:4]), (0, 0, 0)
    made = picture(page)
    known = {}

    def picture_is(part, tile):
        kind, number = part
        frames = form.frames(number) if kind == "tile" else 1
        table = form.tables and kind == "tile" and 2816 <= number < 4352 and bool(flags[number] & 0x80)
        shown = steps.get(tile) or [(tile, 0)]
        if (len(shown) == 1) != (frames == 1) or frames % len(shown):
            return False
        for frame in range(frames):
            if kind == "shadow":
                wanted = [b"".join(b"\0\0\0\x80" if number >> (row * 2 // side * 2 + at * 2 // side) & 1 else bytes(4) for at in range(side)) for row in range(side)]
            else:
                wanted = drawn(images, form.edge(number) if kind == "edge" else form.rects(number, frame, table), side)
            slot, time = shown[frame % len(shown)]
            left, top = slot % (made[1] // side) * side * 4, slot // (made[1] // side) * side
            if steps.get(tile) and time != (form.time(number) if callable(form.time) else form.time) or not same(wanted, [row[left:left + side * 4] for row in made[0][top:top + side]]):
                return False
        return True

    for y in range(level["height"]):
        for x in range(level["width"]):
            under, above, tiles, region = cell_of(level, flags, form, x, y)
            wanted = [[part for part in parts if part[0] == "shadow" or any(images[rect[0]] for rect in (
                form.rects(part[1], 0, False) if part[0] == "tile" else form.edge(part[1])))] for parts in (under, above)]
            for after, parts in enumerate(wanted):
                shown = [rows[y][x] - 1 for shows, front, rows in layers if shows and front == bool(after) and rows[y][x]]
                if len(shown) != len(parts):
                    return "the cell %d, %d has %s for %s" % (x, y, shown, parts), (0, 0, 0)
                for part, tile in zip(parts, shown):
                    if known.setdefault((part, tile), None) is None:
                        known[(part, tile)] = picture_is(part, tile)
                    if not known[(part, tile)]:
                        return "the cell %d, %d has another picture for %s in %d" % (x, y, part, tile), (0, 0, 0)
            told = set().union(*(named.get(rows[y][x] - 1, set()) for shows, _, rows in layers if not shows))
            passage = form.passage(tiles[::-1], region)
            if told != passage:
                return "the cell %d, %d has the flags %s and not %s" % (x, y, sorted(told), sorted(passage)), (0, 0, 0)
    return "", (level["width"] * level["height"], 0, len(known))


def played(reddo, source, work):
    """A map imported in a project with its data and its images: its first fault, the count of its cells, and that of its pictures."""
    images = project_of(source)[2]
    os.makedirs(os.path.join(work, "data"))
    os.makedirs(os.path.join(work, "img", "tilesets"))
    for name in (os.path.basename(source), "Tilesets.json", "System.json"):
        if os.path.isfile(os.path.join(os.path.dirname(source), name)):
            shutil.copyfile(os.path.join(os.path.dirname(source), name), os.path.join(work, "data", name))
    for path in filter(None, images):
        shutil.copyfile(path, os.path.join(work, "img", "tilesets", os.path.basename(path)))
    copy = os.path.join(work, "data", os.path.basename(source))
    done = subprocess.run([reddo, "import", copy], stdin=subprocess.DEVNULL, capture_output=True, text=True, errors="replace",
                          timeout=harness_spine.SECONDS)
    if done.returncode != 0:
        return (done.stdout + done.stderr).strip()[-300:].replace("\n", " | "), (0, 0, 0)
    stem = copy[:-len(".json")]
    fault = fault_of(source, stem + ".game.map", stem + ".game.png")
    if not fault[0]:
        shutil.rmtree(work, ignore_errors=True)
    return fault

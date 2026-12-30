"""harness.py reddo2d convert <folder>: each project of LDtk and each room of GameMaker under a folder goes to Tiled.

The call works out each tile and each entity of a level from the JSON of its program by itself. Then it compares them with
the TMX file that reddo wrote. For a tile that is its place, its number, its flips, and the order of the tiles of one place.
For an entity that is its place and its size. For an instance of a room it is its object, its place, its turn, its scale and
its color. For an asset it is the four corners of its picture. 

A room then goes back from Tiled to GameMaker, and it must have each byte that it had. Each image that a map names must be in the project. The outputs of a file that differs stay in <folder>/_convert.
"""
import collections
import concurrent.futures
import json
import math
import os
import re
import shutil
import subprocess
import xml.etree.ElementTree as tree

import harness_spine

# the flips of a gid of Tiled, and the picture of a tile of 2 by 2 as its corners
ACROSS, DOWN, DIAGONAL, GID = 0x80000000, 0x40000000, 0x20000000, 0x0FFFFFFF
CORNERS = ("a", "b", "c", "d")


def levels_of(project):
    """Each level of a project, also of those in a world."""
    return project.get("levels") or [level for world in project.get("worlds", []) for level in world["levels"]]


def grid_of(level):
    """The tile size that the most layers of a level have, the first one where two have as many."""
    sizes = [layer["__gridSize"] for layer in level["layerInstances"]]
    return max(sizes, key=lambda size: (sizes.count(size), -sizes.index(size)))


def tiled_tile(tileset, tile):
    """The number of a tile in Tiled, which does not count a part of a tile at the right as a column. None is no tile there."""
    size, spacing = tileset["tileGridSize"], tileset["spacing"]
    columns = tileset.get("__cWid") or -(-tileset["pxWid"] // size)
    wide = min(columns, (tileset["pxWid"] - tileset["padding"] + spacing) // (size + spacing))
    return tile // columns * wide + tile % columns if tile % columns < wide else None


def wanted(project, level):
    """The tiles and the values at each place from the bottom up, and the entities, as the JSON of LDtk has them."""
    grid = grid_of(level) if level["layerInstances"] else 16
    sets = {each["uid"]: each for each in project["defs"]["tilesets"] if each.get("relPath")}
    kinds = {each["uid"]: each for each in project["defs"]["layers"]}
    tiles, entities = collections.defaultdict(list), []
    for layer in reversed(level["layerInstances"]):
        name, size, wide = layer["__identifier"], layer["__gridSize"], layer["__cWid"]
        for each in layer["entityInstances"] if layer["__type"] == "Entities" else []:
            # an early version has no pivot and no size with an entity
            pivot = each.get("__pivot", [0, 0])
            entities.append((each["__identifier"], round(each["px"][0] - pivot[0] * each.get("width", 0), 3),
                             round(each["px"][1] - pivot[1] * each.get("height", 0), 3), each.get("width", 0), each.get("height", 0)))
        values = [one["value"] for one in kinds.get(layer.get("layerDefUid"), {}).get("intGridValues", []) if "value" in one]
        for at, value in enumerate(layer.get("intGridCsv") or []):
            if value in values:
                tiles[(name + " values", size != grid, at % wide * size, at // wide * size)].append((name, values.index(value), 0))
        tileset = sets.get(layer.get("__tilesetDefUid"))
        for each in layer["gridTiles"] + layer["autoLayerTiles"] if tileset else []:
            tile = tiled_tile(tileset, each["t"])
            other = size != grid or tileset["tileGridSize"] != grid
            loose = each["px"][0] % grid or each["px"][1] % grid
            outside = min(each["px"]) < 0 or each["px"][0] >= wide * grid or each["px"][1] >= layer["__cHei"] * grid
            if tile is not None:
                tiles[(name, bool(other or loose or outside), each["px"][0], each["px"][1])].append((tileset["identifier"], tile, each["f"]))
    return tiles, entities


def layers_apart(project, level, path):
    """The first layer with another place, opacity or parallax in Tiled than in LDtk, or an empty text."""
    kinds = {each["uid"]: each for each in project["defs"]["layers"]}
    want = {}
    for layer in level["layerInstances"]:
        kind = kinds.get(layer.get("layerDefUid"), {})
        want[layer["__identifier"]] = (layer.get("__opacity", 1), layer.get("__pxTotalOffsetX", 0), layer.get("__pxTotalOffsetY", 0),
                                        1 - (kind.get("parallaxFactorX") or 0), 1 - (kind.get("parallaxFactorY") or 0))
    for layer in tree.parse(path).getroot():
        if layer.tag in ("layer", "objectgroup") and layer.get("name") in want:
            got = [float(layer.get(key, other)) for key, other in (("opacity", 1), ("offsetx", 0), ("offsety", 0), ("parallaxx", 1), ("parallaxy", 1))]
            if any(abs(one - other) > 1e-6 for one, other in zip(want[layer.get("name")], got)):
                return "layer %s: %s / %s" % (layer.get("name"), want[layer.get("name")], got)
    return ""


def given(path):
    """The same tiles and entities from a TMX file."""
    root = tree.parse(path).getroot()
    grid = int(root.get("tilewidth"))
    sets = [(int(each.get("firstgid")), each.get("name")) for each in root.findall("tileset")]
    tiles, entities, bases = collections.defaultdict(list), [], {}

    def tile_of(gid):
        first, name = max(each for each in sets if each[0] <= gid & GID)
        return name, (gid & GID) - first, (1 if gid & ACROSS else 0) | (2 if gid & DOWN else 0)

    for layer in root:
        if layer.tag == "layer":
            # a part of a layer has the name of the layer and its number
            name = layer.get("name") + (" values" if layer.get("class") == "values" else "")
            if layer.get("class") != "part":
                bases["last"] = name
            columns = int(layer.get("width"))
            for at, word in enumerate(layer.find("data").text.replace("\n", "").split(",")):
                if int(word):
                    tiles[(bases["last"], False, at % columns * grid, at // columns * grid)].append(tile_of(int(word)))
        for each in layer.findall("object") if layer.tag == "objectgroup" else []:
            if each.get("gid"):
                if not int(each.get("gid")) & GID:
                    continue
                name = layer.get("name") + (" values" if layer.get("class") == "values" else "")
                tiles[(name, True, int(each.get("x")), int(each.get("y")) - int(each.get("height")))].append(tile_of(int(each.get("gid"))))
            else:
                entities.append((each.get("name"), round(float(each.get("x")), 3), round(float(each.get("y")), 3), int(each.get("width")), int(each.get("height"))))
    return tiles, entities


def converted(job):
    """One project through reddo to Tiled: its name, the count of its levels, its tiles, and its first fault."""
    reddo, folder, source, work = job
    name = os.path.relpath(source, folder).replace("\\", "/")
    with open(source, encoding="utf-8") as handle:
        project = json.load(handle)
    count, sum_of = 0, 0
    try:
        os.makedirs(work)
        copy = os.path.join(work, "s.ldtk")
        shutil.copyfile(source, copy)
        for words in (["import", copy], ["export", os.path.join(work, "s.map"), os.path.join(work, "out"), "tiled"]):
            done = subprocess.run([reddo] + words, stdin=subprocess.DEVNULL, capture_output=True, text=True, errors="replace",
                                  timeout=harness_spine.SECONDS)
            if done.returncode != 0:
                raise ValueError(words[0] + ": " + (done.stdout + done.stderr).strip()[-200:].replace("\n", " | "))
        for level in levels_of(project):
            if level.get("layerInstances") is None:
                continue
            path = os.path.join(work, "out", level["identifier"] + ".tmx")
            want, got = wanted(project, level), given(path)
            if layers_apart(project, level, path):
                raise ValueError(level["identifier"] + ": " + layers_apart(project, level, path))
            for side, (one, other) in enumerate(zip(want, got)):
                if one != other:
                    first = next((key for key in one if one[key] != other.get(key)), "more") if side == 0 else "entities"
                    raise ValueError("%s: %s: %s / %s" % (level["identifier"], first, str(one.get(first) if side == 0 else one)[:120],
                                                          str(other.get(first) if side == 0 else other)[:120]))
            count += 1
            sum_of += sum(map(len, want[0].values())) + len(want[1])
    except (ValueError, OSError, KeyError, tree.ParseError, subprocess.TimeoutExpired) as fault:
        return name, count, sum_of, "%s: %s" % (type(fault).__name__, fault)
    shutil.rmtree(work, ignore_errors=True)
    return name, count, sum_of, ""


def loose_json(path):
    """A file of GameMaker, whose lists can have a comma after the last item."""
    with open(path, encoding="utf-8-sig") as handle:
        return json.loads(re.sub(r",(\s*[}\]])", r"\1", handle.read()))


def corners_of_room(tile):
    """The corners of a tile as GameMaker shows it, from the top left, by rows: the flips first, then the turn."""
    a, b, c, d = CORNERS
    if tile & 1 << 28:
        a, b, c, d = b, a, d, c
    if tile & 1 << 29:
        a, b, c, d = c, d, a, b
    return (c, a, d, b) if tile & 1 << 30 else (a, b, c, d)


def corners_of_map(gid):
    """The corners of a tile as Tiled shows it: over the diagonal first, then across, then down."""
    a, b, c, d = CORNERS
    if gid & DIAGONAL:
        a, b, c, d = a, c, b, d
    if gid & ACROSS:
        a, b, c, d = b, a, d, c
    return (c, d, a, b) if gid & DOWN else (a, b, c, d)


def unpacked(tiles):
    """The tiles of a layer, whose runs have a count below 0."""
    if "TileCompressedData" not in tiles:
        return tiles["TileSerialiseData"]
    data, out, at = tiles["TileCompressedData"], [], 0
    while at < len(data):
        count = data[at]
        out += [data[at + 1]] * -count if count < 0 else data[at + 1:at + 1 + count]
        at += 2 if count < 0 else 1 + count
    return out


def layers_in(layers):
    """Each layer from the top one down. A folder of layers gives the layers in it."""
    return [one for layer in layers for one in [layer] + layers_in(layer.get("layers", []))]


def turned_by(angle, x, y):
    """A vector turned with the clock, as y goes down."""
    cosine, sine = math.cos(math.radians(angle)), math.sin(math.radians(angle))
    return x * cosine - y * sine, x * sine + y * cosine


def sprites_of(work):
    """The size and the origin of each sprite of a project, by its name and by its id."""
    sprites = {}
    for base, _, files in os.walk(os.path.join(work, "sprites")):
        for each in files:
            if each.endswith(".yy"):
                own = loose_json(os.path.join(base, each))
                track = own.get("sequence") or {}
                size = (own.get("width", 0), own.get("height", 0), track.get("xorigin", own.get("xorig", 0)), track.get("yorigin", own.get("yorig", 0)))
                if own.get("frames"):
                    sprites[each[:-3]] = sprites[own.get("id", each[:-3])] = (each[:-3], size)
    return sprites


def asset_thing(layer, each, sprites):
    """An asset as its name, its sprite and the corners of the picture in the room. With no picture it is its place."""
    sprite = each.get("spriteId")
    name, (wide, high, left, top) = sprites.get(sprite["name"] if isinstance(sprite, dict) else sprite, ("", (0, 0, 0, 0)))
    across = each["scaleX"] if "scaleX" in each else each.get("w", 0) / (wide or 1)
    down = each["scaleY"] if "scaleY" in each else each.get("h", 0) / (high or 1)
    if not name or not across or not down:
        return ("place", layer["name"], each["name"], round(each["x"], 2) + 0.0, round(each["y"], 2) + 0.0)
    corners = []
    for x, y in ((0, 0), (wide, 0), (0, high), (wide, high)):
        x, y = turned_by(-each.get("rotation", 0), (x - left) * across, (y - top) * down)
        corners.append((each["x"] + x, each["y"] + y))
    return ("asset", layer["name"], each["name"], name, corners)


def picture_thing(layer, each, images):
    """The same from an object of Tiled, whose place is the corner at the bottom left."""
    word = int(each.get("gid"))
    wide, high = float(each.get("width")), float(each.get("height"))
    corners = []
    for x, y in ((0, 0), (1, 0), (0, 1), (1, 1)):
        x, y = (1 - x if word & 1 << 31 else x), (1 - y if word & 1 << 30 else y)
        x, y = turned_by(float(each.get("rotation", 0)), x * wide, (y - 1) * high)
        corners.append((float(each.get("x")) + x, float(each.get("y")) + y))
    return ("asset", layer.get("name"), each.get("name"), images[word & GID], corners)


def things_same(want, got):
    """Whether two things are the same. The corners of a picture are within a hundredth of a pixel and of its size."""
    if want[0] != "asset" or got[0] != "asset":
        return want == got
    near = 0.01 + 1e-5 * max(abs(one) for corner in want[4] for one in corner)
    return want[:4] == got[:4] and all(abs(a - b) <= near for one, other in zip(want[4], got[4]) for a, b in zip(one, other))


def room_things(room, names, sprites):
    """The instances, the tiles, the images and the assets of a room as its file has them, from the bottom layer up."""
    things = []

    def name_of(node):
        return node["name"] if isinstance(node, dict) else names.get(node, node)

    for layer in reversed(layers_in(room["layers"])):
        kind = layer.get("resourceType") or layer["modelName"]
        if kind == "GMRInstanceLayer":
            for each in layer["instances"]:
                color = each["colour"]["Value"] if isinstance(each["colour"], dict) else each["colour"]
                object_of = each.get("objectId", each.get("objId"))
                things.append(("object", layer["name"], each["name"], name_of(object_of) if object_of else "",
                               round(each["x"], 3), round(each["y"], 3), round(each["rotation"], 3) or 0, round(each["scaleX"], 3),
                               round(each["scaleY"], 3), color))
        elif kind == "GMRTileLayer" and layer["tilesetId"]:
            columns = layer["tiles"]["SerialiseWidth"]
            for at, tile in enumerate(unpacked(layer["tiles"])):
                if not tile & 1 << 31 and tile & 0x7FFFF:
                    things.append(("tile", layer["name"], at % columns, at // columns, name_of(layer["tilesetId"]), tile & 0x7FFFF,
                                   corners_of_room(tile)))
        elif kind == "GMRBackgroundLayer" and layer["spriteId"] and name_of(layer["spriteId"]).strip("0-"):
            things.append(("image", layer["name"], name_of(layer["spriteId"]), layer["htiled"], layer["vtiled"]))
        elif kind == "GMRAssetLayer":
            things += [asset_thing(layer, each, sprites) for each in layer["assets"]]
    return things


def map_things(path, project):
    """The same things from a TMX file. An image that is not in the project raises."""
    root = tree.parse(path).getroot()
    sets = [(int(each.get("firstgid")), each.get("name")) for each in root.findall("tileset")]
    images = {int(each.get("firstgid")) + int(tile.get("id")): tile.find("image").get("source").split("/")[1]
              for each in root.findall("tileset") for tile in each.findall("tile") if tile.find("image") is not None}
    things = []
    for each in root.iter("image"):
        if not os.path.isfile(os.path.join(project, each.get("source"))):
            raise ValueError("no image " + each.get("source"))
    for layer in (each for each in root.iter() if each.tag in ("layer", "objectgroup", "imagelayer")):
        kind = next((one.get("value") for one in layer.findall("properties/property") if one.get("name") == "gamemaker.layer"), "")
        for each in layer.findall("object") if layer.tag == "objectgroup" else []:
            given_of = {one.get("name"): one.get("value") for one in each.iter("property")}
            color = given_of.get("colour", "#ffffffff")
            if each.get("gid"):
                things.append(picture_thing(layer, each, images))
            elif kind == "assetlayer":
                things.append(("place", layer.get("name"), each.get("name"), round(float(each.get("x")), 2) + 0.0, round(float(each.get("y")), 2) + 0.0))
            else:
                things.append(("object", layer.get("name"), each.get("name"), each.get("type"), round(float(each.get("x")), 3),
                               round(float(each.get("y")), 3), round(-float(each.get("rotation", 0)), 3) or 0,
                               round(float(given_of.get("scalex", 1)), 3), round(float(given_of.get("scaley", 1)), 3),
                               int(color[1:3] + color[7:9] + color[5:7] + color[3:5], 16)))
        if layer.tag == "layer":
            columns = int(layer.get("width"))
            for at, word in enumerate(layer.find("data").text.replace("\n", "").split(",")):
                if int(word):
                    first, name = max(one for one in sets if one[0] <= int(word) & GID)
                    things.append(("tile", layer.get("name"), at % columns, at // columns, name, (int(word) & GID) - first,
                                   corners_of_map(int(word))))
        if layer.tag == "imagelayer" and layer.find("image") is not None:
            things.append(("image", layer.get("name"), layer.find("image").get("source").split("/")[1], layer.get("repeatx") == "1",
                           layer.get("repeaty") == "1"))
    return things


def first_apart(want, got):
    """The first line of two files that is not the same."""
    left, right = want.split(b"\n"), got.split(b"\n")
    at = next((at for at, (one, other) in enumerate(zip(left, right)) if one != other), min(len(left), len(right)))
    one, other = b"".join(left[at:at + 1]), b"".join(right[at:at + 1])
    place = max(0, next((each for each, (a, b) in enumerate(zip(one, other)) if a != b), min(len(one), len(other))) - 40)
    return "line %d: %r / %r" % (at + 1, one[place:place + 110], other[place:place + 110])


def room_there(reddo, path, work):
    """One room to Tiled and back: a fault, or an empty text for a file with the same bytes."""
    name = os.path.basename(path)
    tmx, back = os.path.join(work, "out", name + ".tmx"), os.path.join(work, "back")
    for words in (["import", path + ".yy"], ["export", path + ".map", os.path.join(work, "out"), "tiled"], ["import", tmx],
                  ["export", tmx[:-4] + ".map", back, "gamemaker"]):
        done = subprocess.run([reddo] + words, stdin=subprocess.DEVNULL, capture_output=True, text=True, errors="replace",
                              timeout=harness_spine.SECONDS)
        if done.returncode != 0:
            return "%s: %s" % (" ".join(words[0:1] + words[3:]), (done.stdout + done.stderr).strip()[-200:].replace("\n", " | "))
    with open(path + ".yy", "rb") as one, open(os.path.join(back, name + ".yy"), "rb") as other:
        want, got = one.read(), other.read()
    return "" if want == got else "back: " + first_apart(want, got)


def room_converted(job):
    """One project of GameMaker, each room of it to Tiled and back: its name, its rooms, their things, and its faults."""
    reddo, folder, source, work = job
    project = os.path.dirname(source)
    name = os.path.relpath(source, folder).replace("\\", "/")
    count, sum_of, faults = 0, 0, []
    try:
        names = {each["Key"]: each["Value"]["resourcePath"].split("\\")[-1][:-3] for each in loose_json(source)["resources"] if "Key" in each}
        for kind in ("rooms", "tilesets", "sprites"):
            for base, _, files in os.walk(os.path.join(project, kind)):
                for each in files:
                    if each.endswith(".yy"):
                        out = os.path.join(work, os.path.relpath(base, project))
                        os.makedirs(out, exist_ok=True)
                        shutil.copyfile(os.path.join(base, each), os.path.join(out, each))
        if not os.path.isdir(os.path.join(work, "rooms")):
            return name, 0, 0, ""
        shutil.copyfile(source, os.path.join(work, os.path.basename(source)))
        sprites = sprites_of(work)
        for base, _, files in sorted(os.walk(os.path.join(work, "rooms"))):
            for file in sorted(each for each in files if each.endswith(".yy")):
                path = os.path.join(base, file[:-3])
                fault = room_there(reddo, path, work)
                if not fault:
                    want = room_things(loose_json(path + ".yy"), names, sprites)
                    got = map_things(os.path.join(work, "out", file[:-3] + ".tmx"), project)
                    if len(want) != len(got) or not all(things_same(one, other) for one, other in zip(want, got)):
                        first = next((at for at, (one, other) in enumerate(zip(want, got)) if not things_same(one, other)), min(len(want), len(got)))
                        fault = "%d and %d things, first at %d: %s / %s" % (len(want), len(got), first, want[first:first + 1], got[first:first + 1])
                    sum_of += len(want)
                count += 0 if fault else 1
                faults += ["%s: %s" % (file, fault)] if fault else []
    except (ValueError, OSError, KeyError, subprocess.TimeoutExpired, tree.ParseError) as fault:
        faults.append("%s: %s" % (type(fault).__name__, fault))
    if not faults:
        shutil.rmtree(work, ignore_errors=True)
    return name, count, sum_of, "\n    ".join(faults)


def turned(job):
    """One project by the kind of its file."""
    return room_converted(job) if job[2].endswith(".yyp") else converted(job)


def cmd_convert(args):
    """Each project of LDtk and of GameMaker under the folder to Tiled, with each thing compared."""
    reddo = harness_spine.program()
    if not reddo:
        print("convert: no reddo is built")
        return 1
    folder = os.path.abspath(args.folder)
    work = os.path.join(folder, "_convert")
    shutil.rmtree(work, ignore_errors=True)
    sources = [os.path.join(base, name) for base, folders, names in os.walk(folder) for name in sorted(names)
               if name.endswith((".ldtk", ".yyp")) and args.only in name and not {".git", "_round", "_convert", "_merge", "_rooms"} & set(base.replace("\\", "/").split("/"))]
    jobs = [(reddo, folder, path, os.path.join(work, "%04d" % at)) for at, path in enumerate(sources)]
    with concurrent.futures.ThreadPoolExecutor(max_workers=harness_spine.JOBS) as pool:
        results = list(pool.map(turned, jobs))
    for at, job in enumerate(jobs):
        if harness_spine.NO_MEMORY in results[at][3]:
            shutil.rmtree(job[3], ignore_errors=True)
            results[at] = turned(job)
    faults = [each for each in results if each[3]]
    for name, _, _, fault in faults[:args.most]:
        print("%s: %s" % (name, fault[:1500]))
    print("convert: %d of %d projects, %d levels and rooms and %d things of them are the same in Tiled" % (
        len(results) - len(faults), len(results), sum(each[1] for each in results), sum(each[2] for each in results)))
    return 0 if results and not faults else 1

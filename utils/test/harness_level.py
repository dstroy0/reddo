# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The harness's maps of Tiled as new projects of LDtk: each map of a folder goes out as a `.ldtk` file.

    reddo2d level <folder>    each TMX map below the folder as a project, against the map

The check reads the map with the XML reader of Python. It reads the project as LDtk loads it. The cell of
a tile comes from `d`, and its place in the image from the size of that. A field comes from the values of its editor. Each tile, each object and each property must be there.

The file must have the members of a file of LDtk 1.5.3, one of each number and of each name, and the form that LDtk writes. A map
that is not orthogonal or that is infinite must be a refusal"""
import base64
import concurrent.futures
import gzip
import json
import os
import re
import shutil
import struct
import subprocess
import zlib
import xml.etree.ElementTree as tree

import harness_spine

GID, ACROSS, DOWN, DIAGONAL = 0x0FFFFFFF, 0x80000000, 0x40000000, 0x20000000
WORK = "_level"
NAME = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")
ENDS = (".tmx", ".tsx", ".tx", ".png")
PLACES = {"topleft": (0, 0), "top": (0.5, 0), "topright": (1, 0), "left": (0, 0.5), "center": (0.5, 0.5), "right": (1, 0.5),
          "bottomleft": (0, 1), "bottom": (0.5, 1), "bottomright": (1, 1)}


def joined(folder, path):
    """The path `path` from `folder`, with marks of one kind."""
    return os.path.normpath(os.path.join(folder, path)).replace("\\", "/").lower()


def gids_of(data):
    """The gids of the data of a layer, in each form that Tiled writes."""
    if data is None:
        return []
    form, packed = data.get("encoding"), data.get("compression")
    if form is None:
        return [int(each.get("gid", 0)) for each in data.findall("tile")]
    if form == "csv":
        return [int(each) for each in data.text.replace("\n", "").split(",") if each.strip()]
    raw = base64.b64decode(data.text.strip())
    if packed == "zstd":
        from compression import zstd
        raw = zstd.decompress(raw)
    elif packed:
        raw = zlib.decompress(raw) if packed == "zlib" else gzip.decompress(raw)
    return list(struct.unpack("<%dI" % (len(raw) // 4), raw))


def size_of(image, folder):
    """The size of an image from its element, or from the head of its PNG file."""
    if image.get("width") and image.get("height"):
        return int(image.get("width")), int(image.get("height"))
    path = os.path.join(folder, image.get("source", ""))
    if not os.path.isfile(path):
        return 0, 0
    with open(path, "rb") as handle:
        head = handle.read(24)
    return struct.unpack(">II", head[16:24]) if head.startswith(b"\x89PNG") else (0, 0)


def tiles_of(element, folder, first, side):
    """What each gid of a tileset draws: the image, and the box in it."""
    wide, high = int(element.get("tilewidth", 0)), int(element.get("tileheight", 0))
    gap, edge = int(element.get("spacing", 0)), int(element.get("margin", 0))
    out, image = {}, element.find("image")
    full = size_of(image, folder) if image is not None else (0, 0)
    if image is not None and wide == high:
        columns = int(element.get("columns") or (full[0] - edge + gap) // (wide + gap))
        count = int(element.get("tilecount") or columns * ((full[1] - edge + gap) // (high + gap)))
        for at in range(count if columns else 0):
            out[first + at] = (joined(folder, image.get("source")), edge + at % columns * (wide + gap), edge + at // columns * (high + gap),
                               wide, high)
    for tile in element.findall("tile"):
        own = tile.find("image")
        if own is not None and all(size_of(own, folder)):
            out[first + int(tile.get("id"))] = (joined(folder, own.get("source")), 0, 0) + tuple(size_of(own, folder))
    return out


class Wanted:
    """The tiles, the objects and the properties of a map of Tiled."""

    def __init__(self, path):
        self.path, self.folder = path, os.path.dirname(path)
        self.root = tree.parse(path).getroot()
        self.side = int(self.root.get("tilewidth"))
        self.gids, self.places, self.files = {}, {}, {}
        for each in self.root.findall("tileset"):
            self.tileset(each, self.folder, int(each.get("firstgid")))
        self.layers = []
        self.walked(self.root)

    def tileset(self, element, folder, first):
        """A tileset of the map or of a template, which can be in a file of its own."""
        source = element.get("source")
        if source:
            path = os.path.normpath(os.path.join(folder, source))
            if not os.path.isfile(path):
                return
            element, folder = tree.parse(path).getroot(), os.path.dirname(path)
        own = tiles_of(element, folder, first, self.side)
        self.gids.update(own)
        self.places.update({gid: PLACES.get(element.get("objectalignment"), (0, 1)) for gid in own})

    def walked(self, holder):
        """The layers of the map or of a group from the bottom up."""
        for each in holder:
            if each.tag == "group":
                self.walked(each)
            elif each.tag == "layer":
                self.layers.append((each.get("name"), "Tiles", self.tiles(each)))
            elif each.tag == "objectgroup":
                self.layers.append((each.get("name"), "Entities", [self.object(one) for one in each.findall("object")]))
            elif each.tag == "imagelayer":
                image = each.find("image")
                full = size_of(image, self.folder) if image is not None else (0, 0)
                box = all(full) and (joined(self.folder, image.get("source")), 0, 0) + tuple(full)
                made = {"type": "Image", "box": (0, 0, box[3], box[4]), "tile": box, "values": {}, "id": None} if box else None
                self.layers.append((each.get("name"), "Entities", [made] if made else []))

    def tiles(self, layer):
        """The tiles of a layer: the place, what it draws, and the two flips."""
        out, wide = set(), int(layer.get("width"))
        for at, gid in enumerate(gids_of(layer.find("data"))):
            if gid & GID and gid & GID in self.gids:
                out.add((at % wide, at // wide, self.gids[gid & GID], bool(gid & ACROSS), bool(gid & DOWN)))
        return out

    def object(self, one):
        """An object with what its template gives it."""
        base, gid = tree.Element("object"), int(one.get("gid", 0))
        path = one.get("template")
        if path and os.path.isfile(os.path.join(self.folder, path)):
            place = os.path.normpath(os.path.join(self.folder, path))
            root = tree.parse(place).getroot()
            base = root.find("object")
            if not gid and base.get("gid"):
                gid = int(base.get("gid"))
                first = 0x08000000 + 0x10000 * len(self.files) if path not in self.files else self.files[path]
                self.files[path] = first
                element = root.find("tileset")
                self.tileset(element, os.path.dirname(place), first)
                gid = (gid & ~GID) | (first + (gid & GID) - int(element.get("firstgid")))
        both = {**base.attrib, **one.attrib}
        kind = next(filter(None, (one.get("type"), one.get("class"), base.get("type"), base.get("class"), one.get("name"), base.get("name"))),
                    "Object")
        tile = self.gids.get(gid & GID)
        x, y = float(both.get("x", 0)), float(both.get("y", 0))
        wide, high = (float(both.get(key, 0)) or (tile[at] if tile else 0) for key, at in (("width", 3), ("height", 4)))
        across, down = self.places.get(gid & GID, (0, 0)) if tile else (0, 0)
        values = {}
        for holder in (base, one):
            for each in holder.findall("properties/property"):
                values[each.get("name")] = each.get("value", each.text or "")
        name = both.get("name")
        for key, value in (("tiled_name", name if name != kind else None), ("tiled_rotation", both.get("rotation")),
                           ("tiled_visible", "false" if both.get("visible") == "0" else None), ("tiled_template", path)):
            if value and value != "0":
                values[key] = value
        for shape in list(base) + list(one):
            if shape.tag in ("ellipse", "point", "capsule"):
                values["tiled_" + shape.tag] = "true"
            elif shape.tag in ("polygon", "polyline"):
                values["tiled_" + shape.tag] = shape.get("points")
            elif shape.tag == "text":
                values["tiled_text"] = shape.text or ""
        return {"type": kind, "box": (x - across * wide, y - down * high, wide, high), "tile": tile, "values": values, "id": one.get("id")}


def cleaned(name):
    """A name in the letters of LDtk."""
    return re.sub(r"[^A-Za-z0-9]+", "_", ("_" if not name or name[0].isdigit() else "") + name)


class Given:
    """A project of LDtk as LDtk loads it."""

    def __init__(self, path, folder):
        with open(path, encoding="utf-8") as handle:
            self.project = json.load(handle)
        defs, self.folder = self.project["defs"], folder
        self.sets = {each["uid"]: each for each in defs["tilesets"]}
        self.kinds = {each["uid"]: each for each in defs["entities"]}
        self.layers = {each["uid"]: each for each in defs["layers"]}
        self.level = self.project["levels"][0]

    def drawn(self, uid, tile):
        """The image and the box of a tile, by the columns that LDtk counts (its class TilesetDef)."""
        one = self.sets[uid]
        step = one["tileGridSize"] + one["spacing"]
        columns = -(-(one["pxWid"] - 2 * one["padding"]) // step)
        return (joined(self.folder, one["relPath"]), one["padding"] + tile % columns * step, one["padding"] + tile // columns * step)

    def tiles(self, layer):
        """The tiles of a layer: the cell from `d`, the place in the image from `t`, and the flips."""
        side = layer["__gridSize"]
        wide = -(-self.level["pxWid"] // side)
        out = set()
        for each in layer["gridTiles"]:
            cell = each["d"][0]
            assert each["px"] == [cell % wide * side, cell // wide * side], "px and d of a tile"
            drawn = self.drawn(layer["__tilesetDefUid"], each["t"])
            assert list(drawn[1:]) == each["src"], "src and t of a tile"
            out.add((cell % wide, cell // wide, drawn, bool(each["f"] & 1), bool(each["f"] & 2)))
        return out

    def values(self, instances, definitions):
        """The fields with a value, by the names that the map has."""
        own, out = {each["uid"]: each for each in definitions}, {}
        for each in instances:
            assert len(each["realEditorValues"]) <= 1 and each["defUid"] in own, "a field"
            if each["realEditorValues"]:
                one = own[each["defUid"]]
                value = each["realEditorValues"][0]["params"][0]
                out[one["doc"] or one["identifier"]] = (one["type"], value, each["__value"])
        return out


def same_value(kind, want, got, given, wanted_ids):
    """Whether the word of the map is the value of the field."""
    if kind in ("F_Int", "F_Float"):
        return float(want) == float(got)
    if kind == "F_Bool":
        return (want == "true") == got
    if kind == "F_Color":
        return int(want[-6:], 16) == got
    if kind == "F_EntityRef":
        return wanted_ids.get(want) == got
    return want.replace("\r\n", "\n") == got


def apart(want, given, notes):
    """The first difference of a map and its project, or an empty text. `notes` is what the export said."""
    level, defs = given.level, given.project["defs"]
    layers, at = list(reversed(level["layerInstances"])), 0
    ids = {}
    for layer in layers:
        for entity in layer["entityInstances"]:
            ids.setdefault(layer["iid"], []).append(entity["iid"])
    flat = [one for _, kind, things in want.layers if kind == "Entities" for one in things]
    numbers = [iid for layer in layers for iid in ids.get(layer["iid"], [])]
    if len(flat) != len(numbers):
        return "%d objects, and %d entities" % (len(flat), len(numbers))
    wanted_ids = {one["id"]: iid for one, iid in zip(flat, numbers) if one["id"]}
    for name, kind, things in want.layers:
        parts = [layers[at]] if at < len(layers) else []
        at += 1
        while parts and kind == "Tiles" and at < len(layers) and layers[at]["__type"] == "Tiles" and (
                given.layers[layers[at]["layerDefUid"]]["doc"] or re.sub(r"_\d+$", "", layers[at]["__identifier"])) == (name or "layer") and (
                len(set().union(*(given.tiles(each) for each in parts))) < len(things)):
            parts.append(layers[at])
            at += 1
        if not parts or parts[0]["__type"] != kind:
            return "layer %s: %s" % (name, [each["__type"] for each in parts])
        if kind == "Tiles":
            got = set().union(*(given.tiles(each) for each in parts))
            expected = {(x, y, tile[:3], one, other) for x, y, tile, one, other in things}
            if got != expected:
                return "layer %s: %s / %s" % (name, sorted(expected - got)[:2], sorted(got - expected)[:2])
            continue
        for one, entity in zip(things, parts[0]["entityInstances"]):
            fault = entity_apart(one, entity, given, wanted_ids)
            if fault:
                return "layer %s, object %s: %s" % (name, one["id"], fault)
    return "" if at == len(layers) else "%d layers, and %d of the map" % (len(layers), at)


def entity_apart(one, entity, given, wanted_ids):
    """The first difference of an object and its entity, or an empty text."""
    definition = given.kinds[entity["defUid"]]
    if (definition["doc"] or definition["identifier"]) != one["type"]:
        return "type %s / %s" % (one["type"], definition["identifier"])
    values = given.values(entity["fieldInstances"], definition["fieldDefs"])
    box = [entity["px"][0], entity["px"][1], entity["width"], entity["height"]]
    for at, key in enumerate(("tiled_x", "tiled_y", "tiled_width", "tiled_height")):
        box[at] = values.pop(key)[1] if key in values else box[at]
    if any(abs(a - b) > 1e-6 * max(1, abs(a)) for a, b in zip(one["box"], box)):
        return "box %s / %s" % (one["box"], box)
    tile = values.pop("tiled_tile", None)
    if (one["tile"] is None) != (tile is None or tile[0] != "F_Tile"):
        return "tile %s / %s" % (one["tile"], tile)
    if one["tile"]:
        place = tile[2]
        drawn = (joined(given.folder, given.sets[place["tilesetUid"]]["relPath"]), place["x"], place["y"], place["w"], place["h"])
        if drawn != one["tile"] or tile[1] != "%d,%d,%d,%d" % drawn[1:]:
            return "tile %s / %s" % (one["tile"], drawn)
    for key, value in one["values"].items():
        got = values.pop(key, None)
        if got is None or not same_value(got[0], value, got[1], given, wanted_ids):
            return "%s: %r / %r" % (key, value, got)
    left = [key for key in values if not key.startswith(("tiled_flip", "tiled_text."))]
    return "more fields: %s" % left if left else ""


def members(value, kind, out):
    """The names of the members of each kind of object in a project, by the list that it is in."""
    if isinstance(value, dict):
        out.setdefault(kind, set()).update(value)
        for key, each in value.items():
            members(each, key, out)
    elif isinstance(value, list):
        for each in value:
            members(each, kind, out)


def formed(given, model):
    """The first fault of the form of a project: its numbers, its names and its members."""
    project, defs = given.project, given.project["defs"]
    uids = [each["uid"] for each in defs["layers"] + defs["entities"] + defs["tilesets"] + defs["levelFields"] + project["levels"]]
    uids += [each["uid"] for entity in defs["entities"] for each in entity["fieldDefs"]]
    if len(uids) != len(set(uids)) or max(uids) >= project["nextUid"]:
        return "the numbers of the definitions"
    layers = given.level["layerInstances"]
    iids = [project["iid"], project["dummyWorldIid"], given.level["iid"]] + [each["iid"] for each in layers]
    iids += [each["iid"] for layer in layers for each in layer["entityInstances"]]
    if len(iids) != len(set(iids)):
        return "the ids of the instances"
    for group in [defs["layers"], defs["entities"], defs["tilesets"], defs["levelFields"]] + [each["fieldDefs"] for each in defs["entities"]]:
        names = [each["identifier"] for each in group]
        bad = [each for each in names if not NAME.match(each)]
        if bad or len(names) != len(set(names)):
            return "the names %s" % (bad or sorted(each for each in names if names.count(each) > 1))[:3]
    if [each["layerDefUid"] for each in layers] != [each["uid"] for each in defs["layers"]]:
        return "the order of the layers"
    own = {}
    members(project, "project", own)
    for kind in ("project", "defs", "layers", "entities", "tilesets", "fieldDefs", "levels", "layerInstances", "gridTiles", "entityInstances",
                 "fieldInstances"):
        if kind in own and own[kind] != model.get(kind, own[kind]):
            return "the members of %s: %s" % (kind, sorted(own[kind] ^ model[kind]))
    return ""


def leveled(job):
    """One map as a project: its name, the counts of its things, and its first fault. A refusal that has to be has None."""
    reddo, folder, path, work, model = job
    name = os.path.relpath(path, folder).replace("\\", "/")
    root = tree.parse(path).getroot()
    refused = root.get("orientation", "orthogonal") != "orthogonal" or root.get("infinite") == "1" or root.get("tilewidth") != root.get("tileheight")
    base = os.path.splitext(os.path.basename(path))[0]
    try:
        for words in (["import", path], ["export", os.path.splitext(path)[0] + ".map", work, "ldtk"]):
            done = subprocess.run([reddo] + words, stdin=subprocess.DEVNULL, capture_output=True, text=True, errors="replace",
                                  timeout=harness_spine.SECONDS)
            said = (done.stdout + done.stderr).strip()
            if done.returncode != 0:
                if refused and words[0] == "export":
                    return name, 0, 0, None, []
                raise ValueError(words[0] + ": " + said[-300:].replace("\n", " | "))
        if refused:
            raise ValueError("a map that LDtk can not have went out")
        made = os.path.join(work, base + ".ldtk")
        want, given = Wanted(path), Given(made, os.path.dirname(path))
        fault = formed(given, model) or apart(want, given, said)
        # the file has the form that LDtk writes, and thus the text of it gives the same file again
        for words in (["import", made], ["export", os.path.join(work, base + ".map"), os.path.join(work, "again"), "ldtk"]):
            subprocess.run([reddo] + words, stdin=subprocess.DEVNULL, capture_output=True, check=True, timeout=harness_spine.SECONDS)
        with open(made, "rb") as one, open(os.path.join(work, "again", base + ".ldtk"), "rb") as other:
            fault = fault or ("" if one.read() == other.read() else "the text of the project gives another file")
        tiles = sum(len(things) for _, kind, things in want.layers if kind == "Tiles")
        things = sum(len(things) for _, kind, things in want.layers if kind == "Entities")
        return name, tiles, things, fault, [each for each in said.splitlines() if ": " in each]
    except (ValueError, TypeError, OSError, KeyError, AssertionError, subprocess.SubprocessError) as fault:
        return name, 0, 0, "%s: %s" % (type(fault).__name__, fault), []


def cmd_level(args):
    """Each map of the folder as a project of LDtk, with the first fault of each."""
    reddo = harness_spine.program()
    if not reddo:
        print("level: no reddo is built")
        return 1
    folder = os.path.abspath(args.folder)
    place = os.path.join(folder, WORK)
    shutil.rmtree(place, ignore_errors=True)
    model = {}
    with open(args.model, encoding="utf-8") as handle:
        members(json.load(handle), "project", model)
    # an entity has its place in the world where the levels lie free, as those of the maps do
    model.setdefault("entityInstances", set()).update(("__worldX", "__worldY"))
    jobs = []
    for home, folders, names in os.walk(folder):
        folders[:] = [each for each in folders if not each.startswith("_")]
        for name in names:
            if name.lower().endswith(ENDS):
                out = os.path.join(place, "maps", os.path.relpath(home, folder), name)
                os.makedirs(os.path.dirname(out), exist_ok=True)
                shutil.copyfile(os.path.join(home, name), out)
                if name.lower().endswith(".tmx") and (not args.only or args.only in name):
                    jobs.append((reddo, os.path.join(place, "maps"), out, os.path.join(place, "%04d" % len(jobs)), model))
    # the maps with a file of the same name write different texts, as each has a folder of its own
    with concurrent.futures.ThreadPoolExecutor(max_workers=harness_spine.JOBS) as pool:
        results = list(pool.map(leveled, jobs))
    refused = [each for each in results if each[3] is None]
    faults = [each for each in results if each[3]]
    for name, _, _, fault, _ in faults[:args.most]:
        print("%s: %s" % (name, fault[:600]))
    said = {}
    for name, _, _, _, notes in results:
        for each in notes:
            text = re.sub(r"^.*?\d+: ", "", each)
            said[text] = said.get(text, 0) + 1
    for text, count in sorted(said.items(), key=lambda each: -each[1])[:args.most]:
        print("note %5d  %s" % (count, text[:160]))
    good = [each for each in results if each[3] == ""]
    print("level: %d of %d maps are projects with each of %d tiles and %d objects, and %d that LDtk can not have are refusals" % (
        len(good), len(results) - len(refused), sum(each[1] for each in good), sum(each[2] for each in good), len(refused)))
    return 1 if faults else 0

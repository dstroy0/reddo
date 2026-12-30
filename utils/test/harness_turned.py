# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The harness's JSON files of Tiled as its XML files, and the way back.

    reddo2d turned <folder>    each map and tileset of Tiled below the folder in its other form, against the first one

The check reads both files with the readers of Python, and it makes one form of the two. A value that Tiled leaves out has its default
there. Each tileset, each tile, each layer, each object and each property must be the same"""
import concurrent.futures
import json
import os
import re
import shutil
import subprocess
import xml.etree.ElementTree as tree

import harness_level
import harness_spine

WORK = "_turned"
# the members that a file has of its own, and those that only one of the two forms has
LOOSE = {"version", "tiledversion", "type", "compressionlevel", "startx", "starty"}
TRUTHS = {"visible", "locked", "infinite", "repeatx", "repeaty", "wrap", "bold", "italic", "underline", "strikeout", "kerning", "hflip", "vflip",
          "rotate", "preferuntransformed"}
DEFAULTS = {
    "map": {"renderorder": "right-down", "orientation": "orthogonal", "class": "", "backgroundcolor": "", "infinite": False, "skewx": 0, "skewy": 0},
    "tileset": {"class": "", "spacing": 0, "margin": 0, "backgroundcolor": "", "objectalignment": "unspecified", "tilerendersize": "tile",
                "fillmode": "stretch", "trans": "", "imagewidth": 0, "imageheight": 0},
    "tile": {"type": "", "class": "", "probability": 1, "imagewidth": 0, "imageheight": 0},
    "layer": {"class": "", "visible": True, "locked": False, "opacity": 1, "offsetx": 0, "offsety": 0, "parallaxx": 1, "parallaxy": 1, "tintcolor": "",
              "mode": "normal", "x": 0, "y": 0, "id": 0, "name": "", "color": "", "draworder": "topdown", "repeatx": False, "repeaty": False,
              "trans": "", "imagewidth": 0, "imageheight": 0, "width": 0, "height": 0},
    "object": {"name": "", "type": "", "class": "", "width": 0, "height": 0, "rotation": 0, "opacity": 1, "visible": True, "id": 0},
    "text": {"fontfamily": "sans-serif", "pixelsize": 16, "wrap": False, "color": "#000000", "bold": False, "italic": False, "underline": False,
             "strikeout": False, "kerning": True, "halign": "left", "valign": "top"},
}


def plain(value, key=""):
    """A value of either form: a truth, a number or a text."""
    if isinstance(value, bool):
        return value
    if isinstance(value, (int, float)):
        return bool(value) if key in TRUTHS else round(float(value), 6)
    if key in TRUTHS:
        return value in ("1", "true")
    if key != "name" and re.fullmatch(r"-?\d+(\.\d+)?([eE][-+]?\d+)?", value or ""):
        return round(float(value), 6)
    return value


def keyed(kind, pairs):
    """The values of a thing by their names, with no value that is the default."""
    known = DEFAULTS.get(kind, {})
    out = {}
    for key, value in pairs:
        if key in LOOSE and not (key == "type" and kind in ("object", "tile", "wangset")):
            continue
        value = plain(value, key)
        if key not in known or value != plain(known[key], key):
            out[key] = value
    return out


# the JSON form

def json_value(kind, value):
    """The type and the value of a property of JSON."""
    if isinstance(value, dict):
        return "class", {key: json_value(None, each) for key, each in value.items()}
    if isinstance(value, list):
        return "list", [json_value(each.get("type"), each["value"]) for each in value]
    if kind is None:
        kind = "bool" if isinstance(value, bool) else "string" if isinstance(value, str) else "int" if float(value).is_integer() and "." not in repr(value) else "float"
    return kind, plain(value) if not isinstance(value, bool) else value


def json_properties(thing, key="properties", types="propertytypes"):
    """The properties of a thing of JSON, in the form of each version."""
    own = thing.get(key) or {}
    if isinstance(own, dict):
        return {name: json_value((thing.get(types) or {}).get(name), value) for name, value in own.items()}
    return {each["name"]: json_value(each.get("type", "string"), each["value"]) + ((each["propertytype"],) if each.get("propertytype") else ())
            for each in own if "value" in each}


def singles(thing, *names):
    """The members of a thing of JSON that are one value, with the image as the other form has it."""
    out = [(key, value) for key, value in thing.items() if not isinstance(value, (dict, list)) and value is not None and key not in names]
    return [("trans" if key == "transparentcolor" else key, value.lstrip("#") if key == "transparentcolor" else value) for key, value in out]


def json_tileset(one):
    """A tileset of JSON."""
    out = keyed("tileset", singles(one))
    out["properties"] = json_properties(one)
    for key in ("tileoffset", "grid", "transformations"):
        if key in one:
            out[key] = keyed(key, one[key].items())
    out["terrains"] = [(each["name"], each["tile"]) for each in one.get("terrains", [])]
    tiles, given = {}, one.get("tiles") or []
    for name, tile in given.items() if isinstance(given, dict) else ((each["id"], each) for each in given):
        own = keyed("tile", [each for each in singles(tile) if each[0] != "id"])
        own["properties"] = json_properties(tile)
        if "objectgroup" in tile:
            own["objectgroup"] = json_layer(tile["objectgroup"])
        if tile.get("terrain"):
            own["terrain"] = [each if each >= 0 else None for each in tile["terrain"]]
        own["animation"] = [(each["tileid"], each["duration"]) for each in tile.get("animation", [])]
        tiles[int(name)] = own
    for name, own in (one.get("tileproperties") or {}).items():
        types = (one.get("tilepropertytypes") or {}).get(name)
        tiles.setdefault(int(name), {"properties": {}, "animation": []})["properties"] = json_properties({"properties": own, "propertytypes": types})
    out["tiles"] = {key: value for key, value in tiles.items() if any(value.values())}
    out["wangsets"] = [dict(keyed("wangset", singles(each)), properties=json_properties(each),
                            colors=[dict(keyed("wangcolor", singles(color)), properties=json_properties(color)) for color in each.get("colors", [])],
                            tiles=[(tile["tileid"], tuple(tile["wangid"])) for tile in each.get("wangtiles", [])]) for each in one.get("wangsets", [])]
    return out


def json_gids(layer, coded):
    """The gids of a layer or of a chunk of JSON."""
    data = layer["data"]
    if isinstance(data, list):
        return data
    element = tree.Element("data", {"encoding": coded["encoding"], **({"compression": coded["compression"]} if coded.get("compression") else {})})
    element.text = data
    return harness_level.gids_of(element)


def json_object(one):
    """An object of JSON."""
    out = keyed("object", singles(one, "ellipse", "point", "capsule"))
    out["properties"] = json_properties(one)
    out["shape"] = next((key for key in ("ellipse", "point", "capsule") if one.get(key)), None)
    for key in ("polygon", "polyline"):
        if key in one:
            out[key] = [(plain(each["x"]), plain(each["y"])) for each in one[key]]
    if "text" in one:
        out["text"] = (one["text"]["text"], keyed("text", [each for each in singles(one["text"]) if each[0] != "text"]))
    return out


def json_layer(one):
    """A layer of JSON."""
    kind = one["type"]
    out = keyed("layer", singles(one, "encoding", "compression", "data"))
    out["kind"], out["properties"] = kind, json_properties(one)
    if kind == "tilelayer":
        out["data"] = json_gids(one, one) if "data" in one else None
        out["chunks"] = [(each["x"], each["y"], each["width"], each["height"], json_gids(each, one)) for each in one.get("chunks", [])]
    elif kind == "objectgroup":
        out["objects"] = [json_object(each) for each in one["objects"]]
    elif kind == "group":
        out["layers"] = [json_layer(each) for each in one["layers"]]
    return out


def json_file(path):
    """The one form of a map or a tileset of JSON."""
    with open(path, encoding="utf-8-sig") as handle:
        root = json.load(handle)
    if "layers" not in root:
        return json_tileset(root)
    out = keyed("map", singles(root))
    out["properties"] = json_properties(root)
    out["tilesets"] = [json_tileset(each) for each in root["tilesets"]]
    out["layers"] = [json_layer(each) for each in root["layers"]]
    return out


# the XML form

def xml_value(element):
    """The type and the value of a property of XML."""
    kind = element.get("type", "string")
    custom = (element.get("propertytype"),) if element.get("propertytype") else ()
    if kind == "class":
        return (kind, {each.get("name"): xml_value(each) for each in element.findall("properties/property")}) + custom
    if kind == "list":
        return (kind, [xml_value(each) for each in element.findall("item")]) + custom
    value = element.get("value", element.text or "")
    return (kind, value == "true" if kind == "bool" else plain(value)) + custom


def xml_properties(element):
    """The properties of an element."""
    return {each.get("name"): xml_value(each) for each in element.findall("properties/property")}


def xml_image(element):
    """The image of an element as the members of JSON."""
    image = element.find("image")
    return [] if image is None else [("image", image.get("source"))] + [
        (key, image.get(name)) for key, name in (("trans", "trans"), ("imagewidth", "width"), ("imageheight", "height")) if image.get(name)]


def xml_tileset(element):
    """A tileset of XML."""
    out = keyed("tileset", list(element.items()) + xml_image(element))
    out["properties"] = xml_properties(element)
    for key in ("tileoffset", "grid", "transformations"):
        if element.find(key) is not None:
            out[key] = keyed(key, element.find(key).items())
    out["terrains"] = [(each.get("name"), int(each.get("tile"))) for each in element.findall("terraintypes/terrain")]
    tiles = {}
    for tile in element.findall("tile"):
        own = keyed("tile", [each for each in tile.items() if each[0] not in ("id", "terrain")] + xml_image(tile))
        own["properties"] = xml_properties(tile)
        if tile.find("objectgroup") is not None:
            own["objectgroup"] = xml_layer(tile.find("objectgroup"))
        if tile.get("terrain"):
            own["terrain"] = [int(each) if each else None for each in tile.get("terrain").split(",")]
        own["animation"] = [(int(each.get("tileid")), int(each.get("duration"))) for each in tile.findall("animation/frame")]
        tiles[int(tile.get("id"))] = own
    out["tiles"] = {key: value for key, value in tiles.items() if any(value.values())}
    out["wangsets"] = [dict(keyed("wangset", each.items()), properties=xml_properties(each),
                            colors=[dict(keyed("wangcolor", color.items()), properties=xml_properties(color)) for color in each.findall("wangcolor")],
                            tiles=[(int(tile.get("tileid")), tuple(map(int, tile.get("wangid").split(",")))) for tile in each.findall("wangtile")])
                       for each in element.findall("wangsets/wangset")]
    return out


def xml_object(element):
    """An object of XML."""
    out = keyed("object", element.items())
    out["properties"] = xml_properties(element)
    out["shape"] = next((key for key in ("ellipse", "point", "capsule") if element.find(key) is not None), None)
    for key in ("polygon", "polyline"):
        if element.find(key) is not None:
            out[key] = [tuple(plain(one) for one in each.split(",")) for each in element.find(key).get("points").split()]
    text = element.find("text")
    if text is not None:
        out["text"] = (text.text or "", keyed("text", text.items()))
    return out


def xml_layer(element, infinite=False):
    """A layer of XML. `infinite` tells whether its map has chunks."""
    kind = "tilelayer" if element.tag == "layer" else element.tag
    out = keyed("layer", list(element.items()) + (xml_image(element) if kind == "imagelayer" else []))
    out["kind"], out["properties"] = kind, xml_properties(element)
    if kind == "tilelayer":
        data = element.find("data")
        chunks = data.findall("chunk")
        out["data"] = harness_level.gids_of(data) if not chunks and (data.text or "").strip() or data.find("tile") is not None else None
        out["chunks"] = []
        for each in chunks:
            for key in ("encoding", "compression"):
                if data.get(key):
                    each.set(key, data.get(key))
            out["chunks"].append(tuple(int(each.get(key)) for key in ("x", "y", "width", "height")) + (harness_level.gids_of(each),))
        if infinite:
            # a layer of an infinite map has the size of its chunks in JSON, and that of the map in XML
            for key, at in (("width", 0), ("height", 1)):
                size = max(each[at] + each[at + 2] for each in out["chunks"]) - min(each[at] for each in out["chunks"]) if out["chunks"] else 0
                out.pop(key, None)
                out.update({key: float(size)} if size else {})
    elif kind == "objectgroup":
        out["objects"] = [xml_object(each) for each in element.findall("object")]
    elif kind == "group":
        out["layers"] = [xml_layer(each, infinite) for each in element if each.tag in ("layer", "objectgroup", "imagelayer", "group")]
    return out


def xml_file(path):
    """The one form of a map or a tileset of XML."""
    root = tree.parse(path).getroot()
    if root.tag == "tileset":
        return xml_tileset(root)
    out = keyed("map", root.items())
    out["properties"] = xml_properties(root)
    out["tilesets"] = [xml_tileset(each) for each in root.findall("tileset")]
    out["layers"] = [xml_layer(each, root.get("infinite") == "1") for each in root if each.tag in ("layer", "objectgroup", "imagelayer", "group")]
    return out


def apart(one, other, path=""):
    """The first place where two forms are not the same, or an empty text."""
    if isinstance(one, dict) and isinstance(other, dict):
        for key in list(one) + [each for each in other if each not in one]:
            if key not in one or key not in other:
                value = one.get(key, other.get(key))
                if value in ([], {}, None):
                    continue
                return "%s.%s: %s" % (path, key, "%r / none" % (value,) if key in one else "none / %r" % (value,))
            fault = apart(one[key], other[key], "%s.%s" % (path, key))
            if fault:
                return fault
        return ""
    if isinstance(one, (list, tuple)) and isinstance(other, (list, tuple)):
        if len(one) != len(other):
            return "%s: %d / %d items" % (path, len(one), len(other))
        return next(filter(None, (apart(a, b, "%s[%d]" % (path, at)) for at, (a, b) in enumerate(zip(one, other)))), "")
    return "" if one == other else "%s: %r / %r" % (path, one, other)


def turned(job):
    """One file in its other form: its name, its first fault, and the count of the notes."""
    reddo, folder, source, work = job
    name = os.path.relpath(source, folder).replace("\\", "/")
    end = os.path.splitext(source)[1].lower()
    is_json = end not in (".tmx", ".tsx")
    try:
        os.makedirs(work)
        copy = os.path.join(work, "s" + end)
        shutil.copyfile(source, copy)
        texts, notes = {".tmx": ".map", ".tmj": ".map", ".json": ".map", ".tsx": ".tileset", ".tsj": ".tileset"}, 0
        for words in (["import", copy], ["export", os.path.join(work, "s" + texts[end]), os.path.join(work, "out"), "tiled" if is_json else "tiled_json"]):
            done = subprocess.run([reddo] + words, stdin=subprocess.DEVNULL, capture_output=True, text=True, errors="replace",
                                  timeout=harness_spine.SECONDS)
            said = (done.stdout + done.stderr).strip()
            notes += said.count("note: ") if words[0] == "export" else 0
            if done.returncode != 0:
                raise ValueError(words[0] + ": " + said[-300:].replace("\n", " | "))
        made = os.path.join(work, "out", os.listdir(os.path.join(work, "out"))[0])
        fault = apart(json_file(source), xml_file(made)) if is_json else apart(xml_file(source), json_file(made))
        if not fault:
            shutil.rmtree(work, ignore_errors=True)
        return name, fault, notes
    except (ValueError, TypeError, KeyError, OSError, IndexError, AttributeError, tree.ParseError, subprocess.SubprocessError) as fault:
        return name, "%s: %s" % (type(fault).__name__, fault), 0


def cmd_turned(args):
    """Each map and tileset of Tiled under the folder in its other form."""
    reddo = harness_spine.program()
    if not reddo:
        print("turned: no reddo is built")
        return 1
    folder = os.path.abspath(args.folder)
    work = os.path.join(folder, WORK)
    shutil.rmtree(work, ignore_errors=True)
    jobs = []
    for base, folders, names in os.walk(folder):
        folders[:] = sorted(each for each in folders if each != ".git" and not each.startswith("_"))
        for name in sorted(names):
            path = os.path.join(base, name)
            if not name.lower().endswith((".tmx", ".tsx", ".tmj", ".tsj", ".json")) or args.only not in name:
                continue
            with open(path, "rb") as handle:
                data = handle.read()
            is_xml = name.lower().endswith((".tmx", ".tsx"))
            if data.lstrip(b"\xef\xbb\xbf \r\n").startswith(b"<?xml") if is_xml else b'"tilewidth"' in data and b'"skeleton"' not in data:
                jobs.append((reddo, folder, path, os.path.join(work, "%04d" % len(jobs))))
    with concurrent.futures.ThreadPoolExecutor(max_workers=harness_spine.JOBS) as pool:
        results = list(pool.map(turned, jobs))
    faults = [each for each in results if each[1]]
    for name, fault, _ in faults[:args.most]:
        print("%s: %s" % (name, fault[:500]))
    print("turned: %d of %d files are the same in their other form, with %d notes" % (len(results) - len(faults), len(results), sum(each[2] for each in results)))
    return 1 if faults else 0

# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""harness.py reddo2d merge <folder>: each project of LDtk under a folder goes to Tiled, and its maps go back into it.

Each project goes three ways. With `same` its maps have no change. With `saved` another program writes them again. Its gids
begin at other numbers there, and its attributes have another order. After both ways the project must have each byte that it
had.

With `changed` the call changes tiles, values, entities and fields of each map. It makes the same changes in the JSON of the
project by itself. The project that comes back must have those changes, and each other member as it was.
"""
import collections
import concurrent.futures
import copy
import json
import os
import shutil
import subprocess
import xml.etree.ElementTree as tree

import harness_spine

GID = 0x0FFFFFFF
# the first gid moves by this count in a map that another program writes
SHIFT = 100


def ran(reddo, words):
    """One run of reddo. A refusal raises."""
    done = subprocess.run([reddo] + words, stdin=subprocess.DEVNULL, capture_output=True, text=True, errors="replace",
                          timeout=harness_spine.SECONDS)
    if done.returncode != 0:
        raise ValueError(" ".join(words[:1] + words[3:4]) + ": " + (done.stdout + done.stderr).strip()[-300:].replace("\n", " | "))
    return done.stdout + done.stderr


def loaded(path):
    """The JSON of a file."""
    with open(path, encoding="utf-8-sig") as handle:
        return json.load(handle)


def levels_of(project):
    """Each level of a project, also those of its worlds."""
    return project["levels"] + [each for world in project.get("worlds", []) for each in world["levels"]]


def saved(root):
    """The map as another program writes it: a tileset more, other gids, and the attributes from the last to the first."""
    for each in root.iter():
        for name in ("firstgid", "gid"):
            if each.get(name) and int(each.get(name)) & GID:
                each.set(name, str(int(each.get(name)) + SHIFT))
        if each.tag == "data":
            words = [int(word) for word in each.text.replace("\n", "").split(",")]
            each.text = ",".join(str(word + SHIFT if word & GID else word) for word in words)
        items = list(each.attrib.items())
        each.attrib.clear()
        each.attrib.update(reversed(items))
    more = tree.Element("tileset", {"firstgid": "1", "name": "Other", "tilewidth": "8", "tileheight": "8", "tilecount": str(SHIFT), "columns": "10"})
    more.append(tree.Element("image", {"source": "other.png", "width": "80", "height": "80"}))
    place = next((at for at, each in enumerate(root) if each.tag not in ("properties", "editorsettings")), 0)
    root.insert(place, more)


def cells(layer):
    """The gids of a layer."""
    return [int(word) for word in layer.find("data").text.replace("\n", "").split(",")]


class Changer:
    """The changes of one level, in its map and in its JSON."""

    def __init__(self, root, level, project):
        self.root, self.level, self.project = root, level, project
        self.layers = {each["__identifier"]: each for each in level["layerInstances"] or []}
        self.sets = [(int(each.get("firstgid")), each) for each in root.findall("tileset")]
        self.count = 0

    def tiles(self):
        """Takes one tile away, turns one into another, and puts one into an empty cell, in the first layer of each name."""
        seen = set()
        for layer in self.root.findall("layer"):
            name, kind = layer.get("name"), layer.get("class", "")
            if (name, kind) in seen or kind == "part":
                continue
            seen.add((name, kind))
            own, gids = self.layers[name], cells(layer)
            filled = [at for at, gid in enumerate(gids) if gid & GID]
            empty = [at for at, gid in enumerate(gids) if not gid & GID]
            if kind == "values":
                self.values(own, gids, filled, layer)
                continue
            if len(filled) < 3 or not empty:
                continue
            grid, wide = own["__gridSize"], own["__cWid"]
            ruled = own["__type"] != "Tiles"
            tiles = own["autoLayerTiles" if ruled else "gridTiles"]

            def bottom(at):
                return next(each for each in tiles if each["px"] == [at % wide * grid, at // wide * grid])

            gone, turned, new = filled[0], filled[1], empty[0]
            like, last = bottom(filled[2]), tiles[-1]
            one = bottom(turned)
            if any((bottom(at)["t"] % self.columns(own)) >= self.wide(own) for at in (gone, turned, filled[2])):
                continue
            tiles.remove(bottom(gone))
            one.update({"src": list(like["src"]), "t": like["t"], "f": like["f"] ^ 1})
            fresh = {"px": [new % wide * grid, new // wide * grid], "src": list(like["src"]), "f": like["f"], "t": like["t"],
                     "d": [last["d"][0], new] if ruled else [new]}
            if "a" in like:
                fresh["a"] = 1
            tiles.append(fresh)
            gids[turned], gids[new], gids[gone] = gids[filled[2]] ^ 1 << 31, gids[filled[2]], 0
            layer.find("data").text = ",".join(map(str, gids))
            self.count += 3

    def tileset(self, own):
        """The definition of the tileset of a layer."""
        return next(each for each in self.project["defs"]["tilesets"] if each["uid"] == own["__tilesetDefUid"])

    def columns(self, own):
        """The columns of a tileset as LDtk counts them."""
        tileset = self.tileset(own)
        return tileset.get("__cWid") or -(-tileset["pxWid"] // tileset["tileGridSize"])

    def wide(self, own):
        """The columns of a tileset as Tiled counts them."""
        tileset = self.tileset(own)
        return min(self.columns(own), (tileset["pxWid"] - tileset["padding"] + tileset["spacing"]) // (tileset["tileGridSize"] + tileset["spacing"]))

    def values(self, own, gids, filled, layer):
        """Takes one value away and gives it to another cell."""
        if len(filled) < 2 or not own.get("intGridCsv"):
            return
        value = own["intGridCsv"][filled[0]]
        own["intGridCsv"][filled[0]], own["intGridCsv"][filled[1]] = 0, value
        gids[filled[0]], gids[filled[1]] = 0, gids[filled[0]]
        layer.find("data").text = ",".join(map(str, gids))
        self.count += 2

    def entities(self):
        """Moves an entity, changes its fields, adds a copy of it, and takes the last one away."""
        for group in self.root.findall("objectgroup"):
            objects = group.findall("object")
            if group.get("class") or len(objects) < 2:
                continue
            own = self.layers[group.get("name")]
            listed = own["entityInstances"]
            first, entity = objects[0], listed[0]
            self.moved(first, entity, own)
            self.fields(first, entity)
            fresh, made = copy.deepcopy(first), copy.deepcopy(entity)
            fresh.set("id", "70001")
            self.moved(fresh, made, own)
            if "iid" in made:
                made["iid"] = "new"
            group.remove(objects[-1])
            group.append(fresh)
            del listed[-1]
            listed.append(made)
            self.count += 4

    def moved(self, one, entity, own):
        """One object and its entity a cell to the right and three pixels down."""
        grid = own["__gridSize"]
        one.set("x", "%g" % (float(one.get("x")) + grid))
        one.set("y", "%g" % (float(one.get("y")) + 3))
        entity["px"] = [entity["px"][0] + grid, entity["px"][1] + 3]
        pivot = entity.get("__pivot", [0, 0])
        entity["__grid"] = [int((entity["px"][at] - (1 if pivot[at] == 1 else 0)) / grid) for at in (0, 1)]
        for key, by in (("__worldX", grid), ("__worldY", 3)):
            if entity.get(key) is not None:
                entity[key] += by

    def fields(self, one, entity):
        """Another value for each field of the entity that has one in Tiled."""
        given = {each.get("name"): each for each in one.findall("properties/property")}
        for field in entity["fieldInstances"]:
            each, kind = given.get(field["__identifier"]), field["__type"]
            if each is None or "realEditorValues" not in field:
                continue
            if kind in ("Int", "Float"):
                each.set("value", "7")
                field["__value"], field["realEditorValues"] = 7, [{"id": "V_" + kind, "params": [7]}]
            elif kind == "Bool":
                value = not field["__value"]
                each.set("value", "true" if value else "false")
                field["__value"], field["realEditorValues"] = value, [{"id": "V_Bool", "params": [value]}]
            elif kind == "Color":
                each.set("value", "#ff10abcd")
                field["__value"], field["realEditorValues"] = "#10ABCD", [{"id": "V_Int", "params": [0x10ABCD]}]
            elif kind == "String":
                # a text of more than one line is the text of its element, as Tiled writes it
                text = "a <b> & \"c\" \\d"
                if len(entity["fieldInstances"]) % 2:
                    text = "a <b> & c \\d\nthe next line"
                    del each.attrib["value"]
                    each.text = text
                else:
                    each.set("value", text)
                field["__value"], field["realEditorValues"] = text, [{"id": "V_String", "params": [text]}]


def tile_key(tile):
    """What LDtk takes from a tile."""
    return (tuple(tile["px"]), tuple(tile["src"]), tile["f"], tile["t"], tuple(tile["d"]) if "d" in tile else (), tile.get("a", 1))


def apart(want, got, path=""):
    """The first member of two values that is not the same, or an empty text. The tiles of a layer can have another order."""
    if isinstance(want, dict) and isinstance(got, dict):
        if list(want) != list(got):
            return "%s: %s / %s" % (path, list(want), list(got))
        for key in want:
            if key in ("gridTiles", "autoLayerTiles") and isinstance(want[key], list) and all("px" in each and "src" in each for each in want[key] + got[key]):
                one, other = (collections.Counter(map(tile_key, each)) for each in (want[key], got[key]))
                if one != other:
                    return "%s.%s: %s / %s" % (path, key, list((one - other).items())[:3], list((other - one).items())[:3])
            elif key == "iid" and want[key] == "new":
                if len(got[key]) != 36:
                    return path + ".iid: " + str(got[key])
            else:
                fault = apart(want[key], got[key], path + "." + key)
                if fault:
                    return fault
        return ""
    if isinstance(want, list) and isinstance(got, list):
        if len(want) != len(got):
            return "%s: %d and %d" % (path, len(want), len(got))
        return next((fault for fault in (apart(a, b, "%s[%d]" % (path, at)) for at, (a, b) in enumerate(zip(want, got))) if fault), "")
    return "" if want == got and type(want) is type(got) else "%s: %r / %r" % (path, want, got)


def project_merged(job):
    """One project on its three ways: its name, the count of its levels, that of its changes, and its first fault."""
    reddo, folder, source, work = job
    name, base = os.path.relpath(source, folder).replace("\\", "/"), os.path.splitext(os.path.basename(source))[0]
    count = changes = 0
    try:
        os.makedirs(work, exist_ok=True)
        shutil.copyfile(source, os.path.join(work, base + ".ldtk"))
        apart_folder = os.path.join(os.path.dirname(source), base)
        files = []
        if os.path.isdir(apart_folder):
            files = [os.path.join(base, each) for each in os.listdir(apart_folder) if each.endswith(".ldtkl")]
            shutil.copytree(apart_folder, os.path.join(work, base))
        if loaded(source).get("externalLevels") and not files:
            return name, 0, 0, None
        text = os.path.join(work, base + ".map")
        ran(reddo, ["import", os.path.join(work, base + ".ldtk")])
        ran(reddo, ["export", text, os.path.join(work, "maps"), "tiled"])
        project = loaded(source)
        maps = [each for each in sorted(os.listdir(os.path.join(work, "maps"))) if each.endswith(".tmx")]
        count = len(maps)
        if count != len(levels_of(project)):
            return name, count, 0, "%d maps of %d levels" % (count, len(levels_of(project)))
        for way in ("same", "saved", "changed"):
            there, out = os.path.join(work, way), os.path.join(work, way + "_out")
            shutil.copytree(os.path.join(work, "maps"), there)
            wanted = copy.deepcopy(project)
            own = {each["identifier"]: each for each in levels_of(wanted)}
            for each in maps if way != "same" else []:
                whole = tree.parse(os.path.join(there, each))
                if way == "saved":
                    saved(whole.getroot())
                elif own[each[:-4]].get("layerInstances"):
                    changer = Changer(whole.getroot(), own[each[:-4]], project)
                    changer.entities()
                    changer.tiles()
                    changes += changer.count
                whole.write(os.path.join(there, each), encoding="UTF-8", xml_declaration=True)
            said = ran(reddo, ["export", text, out, "ldtk", there])
            if way == "changed":
                fault = apart(wanted, loaded(os.path.join(out, base + ".ldtk")))
                if fault:
                    return name, count, changes, "changed: " + fault[:600]
                continue
            if "note" in said and "blanks" not in said:
                return name, count, changes, way + ": " + said.strip()[:300]
            for each in [base + ".ldtk"] + files:
                with open(os.path.join(work, each), "rb") as one, open(os.path.join(out, each), "rb") as other:
                    want, got = one.read(), other.read()
                if want != got:
                    first = next((at for at, (a, b) in enumerate(zip(want, got)) if a != b), min(len(want), len(got)))
                    return name, count, changes, "%s: %s: %d and %d bytes, first at %d: %r / %r" % (
                        way, each, len(want), len(got), first, want[max(0, first - 60):first + 40], got[max(0, first - 60):first + 40])
    except (ValueError, OSError, KeyError, IndexError, StopIteration, subprocess.TimeoutExpired, tree.ParseError) as fault:
        return name, count, changes, "%s: %s" % (type(fault).__name__, fault)
    shutil.rmtree(work, ignore_errors=True)
    return name, count, changes, ""


def cmd_merge(args):
    """Each project of LDtk under the folder to Tiled and back."""
    reddo = harness_spine.program()
    if not reddo:
        print("merge: no reddo is built")
        return 1
    folder = os.path.abspath(args.folder)
    work = os.path.join(folder, "_merge")
    shutil.rmtree(work, ignore_errors=True)
    sources = [os.path.join(base, name) for base, _, names in os.walk(folder) for name in sorted(names)
               if name.endswith(".ldtk") and args.only in name and not {".git", "_round", "_convert", "_merge"} & set(base.replace("\\", "/").split("/"))]
    jobs = [(reddo, folder, path, os.path.join(work, "%04d" % at)) for at, path in enumerate(sources)]
    with concurrent.futures.ThreadPoolExecutor(max_workers=harness_spine.JOBS) as pool:
        results = list(pool.map(project_merged, jobs))
    # a project with no file of its levels has nothing to send
    results = [each for each in results if each[3] is not None]
    faults = [each for each in results if each[3]]
    for name, _, _, fault in faults[:args.most]:
        print("%s: %s" % (name, fault[:900]))
    print("merge: %d of %d projects with %d levels come back with each byte, and with each of %d changes" % (
        len(results) - len(faults), len(results), sum(each[1] for each in results if not each[3]), sum(each[2] for each in results if not each[3])))
    return 0 if results and not faults else 1

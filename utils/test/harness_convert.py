"""harness.py reddo2d convert <folder>: each project of LDtk under a folder goes through reddo to Tiled.

The call works out each tile and each entity of a level from the JSON of LDtk by itself. Then it compares them with the
TMX file that reddo wrote. For a tile that is its place, its number, its flips, and the order of the tiles of one place.
For an entity that is its place and its size. The outputs of a project that differs stay in <folder>/_convert.
"""
import collections
import concurrent.futures
import json
import os
import shutil
import subprocess
import xml.etree.ElementTree as tree

import harness_spine

# the flips of a gid of Tiled
ACROSS, DOWN, GID = 0x80000000, 0x40000000, 0x0FFFFFFF


def levels_of(project):
    """Each level of a project, also of those in a world."""
    return project.get("levels") or [level for world in project.get("worlds", []) for level in world["levels"]]


def grid_of(level):
    """The tile size that the most layers of a level have, the first one where two have as many."""
    sizes = [layer["__gridSize"] for layer in level["layerInstances"]]
    return max(sizes, key=lambda size: (sizes.count(size), -sizes.index(size)))


def wanted(project, level):
    """The tiles at each place from the bottom up, and the entities, as the JSON of LDtk has them."""
    grid = grid_of(level)
    sizes = {each["uid"]: each["tileGridSize"] for each in project["defs"]["tilesets"] if each.get("relPath")}
    names = {each["uid"]: each["identifier"] for each in project["defs"]["tilesets"]}
    tiles, entities = collections.defaultdict(list), []
    for layer in reversed(level["layerInstances"]):
        for each in layer["entityInstances"] if layer["__type"] == "Entities" else []:
            # an early version has no pivot and no size with an entity
            pivot = each.get("__pivot", [0, 0])
            entities.append((each["__identifier"], round(each["px"][0] - pivot[0] * each.get("width", 0), 3),
                             round(each["px"][1] - pivot[1] * each.get("height", 0), 3), each.get("width", 0), each.get("height", 0)))
        uid = layer.get("__tilesetDefUid")
        if layer["__gridSize"] != grid or sizes.get(uid) != grid:
            continue
        for each in layer["gridTiles"] + layer["autoLayerTiles"]:
            loose = each["px"][0] % grid or each["px"][1] % grid
            outside = min(each["px"]) < 0 or each["px"][0] >= layer["__cWid"] * grid or each["px"][1] >= layer["__cHei"] * grid
            tiles[(layer["__identifier"], bool(loose or outside), each["px"][0], each["px"][1])].append((names[uid], each["t"], each["f"]))
    return tiles, entities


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
            name = layer.get("name")
            if layer.get("class") != "part":
                bases["last"] = name
            columns = int(layer.get("width"))
            for at, word in enumerate(layer.find("data").text.replace("\n", "").split(",")):
                if int(word):
                    tiles[(bases["last"], False, at % columns * grid, at // columns * grid)].append(tile_of(int(word)))
        for each in layer.findall("object") if layer.tag == "objectgroup" else []:
            if each.get("gid"):
                tiles[(layer.get("name"), True, int(each.get("x")), int(each.get("y")) - int(each.get("height")))].append(tile_of(int(each.get("gid"))))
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
            if not level.get("layerInstances"):
                continue
            path = os.path.join(work, "out", level["identifier"] + ".tmx")
            want, got = wanted(project, level), given(path)
            for side, (one, other) in enumerate(zip(want, got)):
                if one != other:
                    first = next((key for key in one if one[key] != other.get(key)), "more") if side == 0 else "entities"
                    raise ValueError("%s: %s: %s / %s" % (level["identifier"], first, str(one.get(first) if side == 0 else one)[:120],
                                                          str(other.get(first) if side == 0 else other)[:120]))
            count += 1
            sum_of += sum(map(len, want[0].values())) + len(want[1])
    except (ValueError, OSError, KeyError, subprocess.TimeoutExpired) as fault:
        return name, count, sum_of, "%s: %s" % (type(fault).__name__, fault)
    shutil.rmtree(work, ignore_errors=True)
    return name, count, sum_of, ""


def cmd_convert(args):
    """Each project of LDtk under the folder to Tiled, with each tile and entity compared."""
    reddo = harness_spine.program()
    if not reddo:
        print("convert: no reddo is built")
        return 1
    folder = os.path.abspath(args.folder)
    work = os.path.join(folder, "_convert")
    shutil.rmtree(work, ignore_errors=True)
    sources = [os.path.join(base, name) for base, folders, names in os.walk(folder) for name in sorted(names)
               if name.endswith(".ldtk") and args.only in name and not {".git", "_round", "_convert"} & set(base.replace("\\", "/").split("/"))]
    jobs = [(reddo, folder, path, os.path.join(work, "%04d" % at)) for at, path in enumerate(sources)]
    with concurrent.futures.ThreadPoolExecutor(max_workers=harness_spine.JOBS) as pool:
        results = list(pool.map(converted, jobs))
    for at, job in enumerate(jobs):
        if harness_spine.NO_MEMORY in results[at][3]:
            shutil.rmtree(job[3], ignore_errors=True)
            results[at] = converted(job)
    faults = [each for each in results if each[3]]
    for name, _, _, fault in faults[:args.most]:
        print("%s: %s" % (name, fault[:400]))
    print("convert: %d of %d projects, %d levels and %d tiles and entities are the same in Tiled" % (
        len(results) - len(faults), len(results), sum(each[1] for each in results), sum(each[2] for each in results)))
    return 0 if results and not faults else 1

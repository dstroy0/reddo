# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""harness.py reddo2d rooms <folder> --tool <ResourceTool.exe>: rooms that changed in Tiled, read by GameMaker's own program.

Each project under the folder goes to a copy. Each of its rooms goes to Tiled, changes there, and goes back. ResourceTool
then loads the project and saves it. Each thing of a changed room must be in the room that ResourceTool saves, at the
place that the change gives it.

There are two changes. `moved` moves each object, puts a copy of one beside it, and puts a tile into an empty place. `bare`
takes away each property that comes from the room, as a map that begins in Tiled has none of them.

ResourceTool must also save the same file for a room as it is and for one that went there and back with no change. A project that ResourceTool does not load as it is does not count.
"""
import concurrent.futures
import copy
import os
import shutil
import subprocess
import sys
import xml.etree.ElementTree as tree

import harness_spine
from harness_convert import layers_in, loose_json, unpacked

# the way of each object and of its copy, in pixels
MOVE = (8, 16)
SECONDS = 180
# the files that ResourceTool writes. Another file of a project is a link in the copy, as it can be large
WRITTEN = (".yy", ".yyp", ".gml", ".resource_order")
JOBS = 4


def project_copied(project, to):
    """A copy of a project with no repository."""
    shutil.rmtree(to, ignore_errors=True)
    for base, folders, names in os.walk(project):
        folders[:] = [each for each in folders if each != ".git" and not each.startswith("_")]
        out = os.path.join(to, os.path.relpath(base, project))
        os.makedirs(out, exist_ok=True)
        for name in names:
            source, target = os.path.join(base, name), os.path.join(out, name)
            if name.endswith(WRITTEN):
                shutil.copyfile(source, target)
            else:
                os.link(source, target)


def ran(words):
    """The exit code of a program and what it said."""
    done = subprocess.run(words, stdin=subprocess.DEVNULL, capture_output=True, text=True, errors="replace", timeout=SECONDS)
    return done.returncode, done.stdout + done.stderr


def moved(root):
    """Each object of the map a step away, a copy of the first instance, and a tile in an empty place of each layer."""
    for each in root.iter("object"):
        if each.get("x") is not None and each.get("name"):
            each.set("x", "%.15g" % (float(each.get("x")) + MOVE[0]))
            each.set("y", "%.15g" % (float(each.get("y")) + MOVE[1]))
    for group in root.iter("objectgroup"):
        first = next((each for each in group.findall("object") if each.get("type")), None)
        if first is not None:
            other = copy.deepcopy(first)
            other.set("id", "90001")
            other.set("name", "inst_COPY0001")
            other.set("x", "%.15g" % (float(first.get("x")) + MOVE[0]))
            group.append(other)
            break
    for layer in root.iter("layer"):
        data = layer.find("data")
        gids = data.text.replace("\n", "").split(",")
        tile = next((each for each in gids if int(each)), None)
        if tile and "0" in gids:
            gids[gids.index("0")] = tile
            data.text = ",".join(gids)


def bare(root):
    """The map with no property that comes from the room. The name stays, as a file can have it in other letters."""
    for each in root.iter():
        for properties in each.findall("properties"):
            for one in [one for one in properties if one.get("name", "").startswith("gamemaker.") and one.get("name") != "gamemaker.name"]:
                properties.remove(one)
            if len(properties) == 0:
                each.remove(properties)


def rooms_of(project):
    """The files of the rooms of a project, with no end of their names."""
    found = []
    for base, _, names in sorted(os.walk(os.path.join(project, "rooms"))):
        found += [os.path.join(base, name[:-3]) for name in sorted(names) if name.endswith(".yy") and os.path.basename(base).lower() == name[:-3].lower()]
    return found


def room_changed(reddo, room, change):
    """One room of a copy to Tiled, through the change, and back into its place."""
    name = os.path.basename(room)
    work = os.path.join(os.path.dirname(room), "_there")
    tmx, back = os.path.join(work, name + ".tmx"), os.path.join(work, "back")
    for words in (["import", room + ".yy"], ["export", room + ".map", work, "tiled"]):
        code, said = ran([reddo] + words)
        if code:
            raise ValueError(name + ": " + words[0] + ": " + said.strip()[-200:])
    if change:
        whole = tree.parse(tmx)
        change(whole.getroot())
        whole.write(tmx, encoding="UTF-8", xml_declaration=True)
    for words in (["import", tmx], ["export", tmx[:-4] + ".map", back, "gamemaker"]):
        code, said = ran([reddo] + words)
        if code:
            raise ValueError(name + ": back: " + words[0] + ": " + said.strip()[-200:])
    shutil.copyfile(os.path.join(back, name + ".yy"), room + ".yy")
    shutil.rmtree(work)
    os.remove(room + ".map")


def things_of(path, no_tiles=False):
    """What a room has: the place, the turn and the scale of each instance and asset by its name, and the tiles of each layer."""
    room = loose_json(path)
    things = {}
    for layer in layers_in(room["layers"]):
        for each in layer.get("instances", []) + layer.get("assets", []):
            kind = next((each[key]["name"] for key in ("objectId", "spriteId", "sequenceId", "particleSystemId", "fontId") if each.get(key)), "")
            things[each["name"]] = (kind,) + tuple(round(each.get(key, one), 2) + 0.0 for key, one in (("x", 0), ("y", 0), ("rotation", 0), ("scaleX", 1), ("scaleY", 1)))
        if layer.get("tilesetId") and not no_tiles:
            things["tiles of " + layer["name"]] = [0 if each & 1 << 31 else each for each in unpacked(layer["tiles"])]
    return things


def step_of(want, got):
    """The first thing that is not in its place after `moved`, or an empty text."""
    for name, thing in want.items():
        other = got.get(name)
        if other is None:
            return name + " is not there"
        if name.startswith("tiles of "):
            apart = sum(1 for one, two in zip(thing, other) if one != two)
            if apart > 1:
                return "%s: %d tiles" % (name, apart)
            continue
        near = all(abs(a - b) <= 0.02 for a, b in zip((thing[1] + MOVE[0], thing[2] + MOVE[1]) + thing[3:], other[1:]))
        if thing[0] != other[0] or not near:
            return "%s: %s / %s" % (name, thing, other)
    return ""


def project_checked(job):
    """One project: its name, whether ResourceTool loads it as it is, the count of its rooms, and its first fault."""
    reddo, tool, prefabs, folder, source, work = job
    project, name = os.path.dirname(source), os.path.relpath(source, folder).replace("\\", "/")
    rooms = len(rooms_of(project))

    def loaded(to):
        words = [tool, "check", "projectpath=" + os.path.join(to, os.path.basename(source))]
        code, said = ran(words + (["prefabsfolder=" + prefabs] if prefabs else []))
        good = code == 0 and "Saving" in said and "Success" in said.rsplit("Saving", 1)[1]
        # the reason comes before the calls that led there
        return "" if good else said.split("\n   at ")[0].strip()[-400:].replace("\n", " | ")

    try:
        plain = os.path.join(work, "plain")
        project_copied(project, plain)
        if loaded(plain):
            return name, 0, rooms, ""
        for kind, change in (("same", None), ("moved", moved), ("bare", bare)):
            to = os.path.join(work, kind)
            project_copied(project, to)
            for room in rooms_of(to):
                room_changed(reddo, room, change)
            fault = loaded(to)
            if fault:
                return name, 1, rooms, kind + ": " + fault
            for one, other in zip(rooms_of(plain), rooms_of(to)):
                room = os.path.basename(one)
                if kind == "same":
                    with open(one + ".yy", "rb") as left, open(other + ".yy", "rb") as right:
                        if left.read() != right.read():
                            return name, 1, rooms, "same: " + room + ": ResourceTool saves another file"
                    continue
                want, got = things_of(one + ".yy"), things_of(other + ".yy")
                if kind == "moved":
                    fault = step_of(want, got)
                else:
                    # an asset with no picture has no name of its own in a map with no property
                    fault = next((each for each, thing in want.items() if each.startswith("inst_") and thing[0] and each not in got), "")
                if fault:
                    return name, 1, rooms, kind + ": " + room + ": " + fault
        return name, 1, rooms, ""
    except (ValueError, OSError, KeyError, subprocess.TimeoutExpired, tree.ParseError) as fault:
        return name, 1, rooms, "%s: %s" % (type(fault).__name__, fault)
    finally:
        shutil.rmtree(work, ignore_errors=True)


def cmd_rooms(args):
    """Each project of GameMaker under the folder with its rooms changed in Tiled, loaded by ResourceTool."""
    reddo = harness_spine.program()
    if not reddo or not os.path.isfile(args.tool):
        print("rooms: no reddo is built" if not reddo else "rooms: no program " + args.tool)
        return 1
    folder = os.path.abspath(args.folder)
    work = os.path.join(folder, "_rooms")
    shutil.rmtree(work, ignore_errors=True)
    jobs = []
    for base, folders, names in os.walk(folder):
        folders[:] = [each for each in folders if each not in (".git", "_round", "_convert", "_rooms")]
        for name in sorted(names):
            if name.endswith(".yyp") and args.only in name and rooms_of(base):
                jobs.append((reddo, os.path.abspath(args.tool), args.prefabs, folder, os.path.join(base, name), os.path.join(work, "%04d" % len(jobs))))
    with concurrent.futures.ThreadPoolExecutor(max_workers=JOBS) as pool:
        results = list(pool.map(project_checked, jobs))
    shutil.rmtree(work, ignore_errors=True)
    known = [each for each in results if each[1]]
    faults = [each for each in known if each[3]]
    for name, _, _, fault in faults[:args.most]:
        print("%s: %s" % (name, fault[:500]))
    print("rooms: ResourceTool loads %d of %d projects with %d rooms after their way through Tiled, and %d projects not as they are" % (
        len(known) - len(faults), len(known), sum(each[2] for each in known if not each[3]), len(results) - len(known)))
    return 0 if known and not faults else 1


if __name__ == "__main__":
    sys.exit("harness_rooms.py has the command `rooms` of harness.py reddo2d")

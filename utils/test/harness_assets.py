# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""harness.py reddo2d tiled|aseprite|gamemaker|ldtk|dragonbones|texturepacker|starling|cocos|bmfont|phaser|godot|defold|rpgmaker|renpy <folder>

Each file under a folder goes through reddo and back.

Each file imports as a text of reddo, and that text exports as a file of the program. The file that comes out must have
each bit of the file that went in. No difference passes, whatever its size or its cause. A note of an import tells of a
part of the file that stays as its bytes. The call prints the count of the notes.

A file that is the same as one before it goes one time. The files go into the folder `_round` of the folder. A file that
fails stays there, as `a` with its import and as `out` with its export. The first difference of each file goes into
build/harness/out/<program>.txt, and the call prints the count of each kind."""

import collections
import concurrent.futures
import hashlib
import os
import re
import shutil
import subprocess

import harness_spine

# each program with the ends of its files, and the end of the text of each
PROGRAMS = {
    "tiled": {".tmx": ".map", ".tsx": ".tileset", ".tx": ".template"},
    "aseprite": {".aseprite": ".sprite", ".ase": ".sprite"},
    "gamemaker": {".yy": ""},
    "ldtk": {".ldtk": ".map", ".ldtkl": ".level"},
    "dragonbones": {"_ske.json": ".armature", "_tex.json": ".textureatlas"},
    "tiled_json": {".tmj": ".map", ".tsj": ".tileset", ".tj": ".template", ".json": ""},
    "texturepacker": {".json": ".textureatlas"},
    "starling": {".xml": ".textureatlas"},
    "cocos": {".plist": ".textureatlas"},
    "phaser": {".pct": ".textureatlas"},
    "godot": {".tscn": ".scene", ".tres": ".resource"},
    "defold": {"." + end: "." + end + ".defold" for end in (
        "atlas", "camera", "collection", "collectionfactory", "collectionproxy", "collisionobject", "display_profiles", "factory",
        "font", "gamepads", "go", "gui", "input_binding", "label", "material", "model",
        "particlefx", "render", "sound", "sprite", "texture_profiles", "tilegrid", "tilemap", "tilesource")},
    "rpgmaker": {".json": "", ".rxdata": ".rxdata.ruby", ".rvdata": ".rvdata.ruby", ".rvdata2": ".rvdata2.ruby",
                 ".lmu": ".lmu.lcf", ".ldb": ".ldb.lcf", ".lmt": ".lmt.lcf"},
    "renpy": {".rpy": ".rpy.renpy", ".rpym": ".rpym.renpy"},
    "bmfont": {".fnt": ".font", ".xml": ".font", ".bin": ".font"},
}


def end_of(name, program):
    """The end of the name of a file of the program, empty for another file."""
    return next((end for end in PROGRAMS[program] if name.endswith(end)), "")


def version_of(data, program):
    """The version of the format that a file of Tiled gives, or the bits of a pixel of a file of Aseprite."""
    if program == "aseprite":
        return "%d bit" % int.from_bytes(data[12:14], "little")
    if program == "ldtk":
        found = re.search(rb"\"jsonVersion\": ?\"([^\"]+)\"", data)
        return found.group(1).decode() if found else "none"
    if program == "dragonbones":
        found = re.search(rb"\"version\": ?\"([^\"]+)\"", data)
        return found.group(1).decode() if found else "atlas"
    if program == "texturepacker":
        found = re.search(rb"\"app\": ?\"([^\"]+)\"", data)
        return found.group(1).decode() if found else "none"
    if program == "cocos":
        found = re.search(rb"<key>format</key>\s*<integer>(\d)", data)
        return "format " + (found.group(1).decode() if found else "0")
    if program == "godot":
        found = re.search(rb"format=(\d)", data)
        return "format " + (found.group(1).decode() if found else "none")
    if program in ("defold", "renpy"):
        return "text"
    if program == "rpgmaker":
        if data.startswith(b"\x04\x08"):
            return "marshal"
        if data[1:4] == b"Lcf":
            return "lcf"
        return "map" if b'"encounterList"' in data else "list" if data.lstrip(b"\xef\xbb\xbf \r\n").startswith(b"[") else "system"
    if program == "phaser":
        return data[4:7].decode(errors="replace")
    if program == "bmfont":
        return "binary" if data.startswith(b"BMF") else "xml" if b"<font" in data else "text"
    if program == "starling":
        found = re.search(rb"<!--[^>]*?(?:Created with|made with)? *(TexturePacker|ShoeBox|Adobe \w+)", data)
        return found.group(1).decode() if found else "none"
    if program == "tiled_json":
        found = re.search(rb"\"tiledversion\": ?\"([^\"]+)\"", data)
        return found.group(1).decode() if found else "none"
    if program == "gamemaker":
        return ("2024" if b"\"$GM" in data else "2.3" if b"\"resourceType\"" in data else "2.0") + (" room" if b"\"GMRoom\"" in data else " sprite" if b"\"GMSprite\"" in data else " tileset" if b"\"GMTileSet\"" in data else " other")
    found = re.search(rb"<(?:map|tileset) version=\"([^\"]+)\"", data)
    return found.group(1).decode() if found else "none"


def is_file(data, program):
    """Whether the bytes are a file of the program. A source of TypeScript has the end `.tsx` too."""
    if program == "aseprite":
        return data[4:6] == b"\xe0\xa5"
    if program == "tiled_json":
        return b'"tilewidth"' in data and b'"skeleton"' not in data
    if program == "texturepacker":
        return b'"frames"' in data and b'"meta"' in data and b'"tilewidth"' not in data and b'"skeleton"' not in data
    if program == "starling":
        return b"<TextureAtlas" in data
    if program == "cocos":
        return b"<key>frames</key>" in data
    if program == "godot":
        return re.match(rb"(?:\s*;[^\n]*\n)*\s*\[gd_", data) is not None
    if program == "defold":
        return re.match(rb"\s*(?:#[^\n]*\s*)*\w+\s*[:{]|\s*$", data) is not None
    if program == "rpgmaker":
        return data.startswith(b"\x04\x08") or data[1:4] == b"Lcf" or re.match(rb"\s*\[\s*null", data) is not None or b'"encounterList"' in data or b'"gameTitle"' in data
    if program == "renpy":
        return b"\0" not in data
    if program == "phaser":
        return data.startswith(b"PCT:")
    if program == "bmfont":
        return data.startswith(b"BMF") or b"<font>" in data or bool(re.search(rb"^(info|common|char) ", data, re.M))
    if program in ("gamemaker", "ldtk", "dragonbones"):
        return data.lstrip(b"\xef\xbb\xbf \t\r\n").startswith(b"{")
    return data.lstrip(b"\xef\xbb\xbf \t\r\n").startswith(b"<?xml")


def imported_as(reddo, copy, folder, end):
    """The path of the text of an import, and the count of its notes. A refusal of reddo raises."""
    done = subprocess.run([reddo, "import", copy], stdin=subprocess.DEVNULL, capture_output=True, text=True,
                          errors="replace", timeout=harness_spine.SECONDS)
    said = done.stdout + done.stderr
    # a program with one end for each kind of file has the kind in the end of the text
    ends = (end,) if end else (".map", ".tileset", ".sprite", ".level", ".asset")
    names = [name for name in os.listdir(folder) if name.endswith(ends)]
    # the text has the name of its file with another end
    if done.returncode != 0 or len(names) != 1 or not names[0].startswith("s."):
        raise ValueError("import: " + said.strip()[-300:].replace("\n", " | "))
    return os.path.join(folder, names[0]), said.count(": note: ")


def rounded(job):
    """One file through reddo and back: its name, its version, its refusal, its first difference and its notes."""
    reddo, program, folder, source, work = job
    name = os.path.relpath(source, folder).replace("\\", "/")
    end = end_of(source, program)
    with open(source, "rb") as handle:
        given = handle.read()
    version = version_of(given, program)
    notes = 0
    try:
        imported, exported = os.path.join(work, "a"), os.path.join(work, "out")
        os.makedirs(imported)
        os.makedirs(exported)
        # a binary font has the end `.bin` in some folders, and reddo takes it as `.fnt`
        copy = os.path.join(imported, "s" + (".fnt" if end == ".bin" else end))
        shutil.copyfile(source, copy)
        text, notes = imported_as(reddo, copy, imported, PROGRAMS[program][end])
        made = harness_spine.made([reddo, "export", text, exported, program], exported, "", "export")
        with open(made, "rb") as handle:
            back = handle.read()
    except (ValueError, OSError, subprocess.TimeoutExpired) as fault:
        return name, version, str(fault), None, notes
    if back == given:
        shutil.rmtree(work, ignore_errors=True)
        return name, version, "", None, notes
    return name, version, "", harness_spine.difference(given, back), notes


def sources_of(folder, program, only):
    """The path of each file of the program under a folder, each content once, and the count of the copies."""
    seen, sources, copies = set(), [], 0
    for base, folders, names in os.walk(folder):
        folders[:] = sorted(each for each in folders if each not in (".git", "_round"))
        for name in sorted(names):
            path = os.path.join(base, name)
            if (only and only not in path.replace("\\", "/")) or not end_of(name, program):
                continue
            with open(path, "rb") as handle:
                data = handle.read()
            if not is_file(data, program):
                continue
            digest = hashlib.sha256(data).digest()
            copies += digest in seen
            if digest not in seen:
                seen.add(digest)
                sources.append(path)
    return sources, copies


def cmd_assets(args):
    """Each file of the program under the folder through reddo and back."""
    reddo = harness_spine.program()
    program = args.program
    if not reddo:
        print("%s: no reddo is built" % program)
        return 1
    folder = os.path.abspath(args.folder)
    sources, copies = sources_of(folder, program, args.only)
    work = os.path.join(folder, "_round")
    shutil.rmtree(work, ignore_errors=True)
    jobs = [(reddo, program, folder, path, os.path.join(work, "%04d" % at)) for at, path in enumerate(sources)]
    with concurrent.futures.ThreadPoolExecutor(max_workers=harness_spine.JOBS) as pool:
        results = list(pool.map(rounded, jobs))
    # a start of reddo fails where the computer has no memory left for its pool, and such a file goes again alone
    for at, job in enumerate(jobs):
        if harness_spine.NO_MEMORY in results[at][2]:
            shutil.rmtree(job[4], ignore_errors=True)
            results[at] = rounded(job)
    table = collections.defaultdict(collections.Counter)
    lines = []
    text = program not in ("aseprite", "bmfont")
    for at, (name, version, refusal, first, notes) in enumerate(results):
        row = table[(end_of(name, program), version)]
        row["refused" if refusal else "different" if first else "same"] += 1
        row["notes"] += notes
        if refusal:
            lines.append("%04d %s (%s) refused: %s" % (at, name, version, refusal))
        elif first:
            lines.append("%04d %s (%s) at %d\n       in  %s\n       out %s" % (
                at, name, version, first[0], harness_spine.shown(first[1], text), harness_spine.shown(first[2], text)))
        elif notes:
            lines.append("%04d %s (%s) the same, with %d notes" % (at, name, version, notes))
    said = os.path.join(os.path.dirname(harness_spine.SAID), program + ".txt")
    os.makedirs(os.path.dirname(said), exist_ok=True)
    with open(said, "w", encoding="utf-8") as out:
        out.write("\n".join(lines) + "\n")
    print("\n".join(lines[:args.most]))
    for (kind, version), states in sorted(table.items()):
        print("%-9s %-12s %4d the same, %4d different, %4d refused, %4d notes" % (
            kind, version, states["same"], states["different"], states["refused"], states["notes"]))
    same = sum(states["same"] for states in table.values())
    print("%s: %d of %d files have each bit of the file that went in, and %d copies did not go" % (
        program, same, len(results), copies))
    return 0 if results and same == len(results) else 1

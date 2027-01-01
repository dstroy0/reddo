# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The events of the maps of RPG Maker MV and MZ as lines of a game that reads.

    reddo2d events <folder>    each map of each project below the folder, with its common events

    reddo2d levels <folder>    the experience of many classes against the vendor

The program of the check `rpgmaker_event` takes the files. Each map goes through the ruleset of the events, and the lines must be a game
that reads. The command counts the notes for the things that have no line yet"""
import collections
import concurrent.futures
import json
import os
import re
import shutil
import subprocess

import harness_spine

PROGRAM = os.path.join("build", "reddo2d_test", "rpgmaker_event_test.exe" if os.name == "nt" else "rpgmaker_event_test")
MAP = re.compile(r"Map\d{3}\.json$")
COUNTS = re.compile(r"^file (\w+) (\d+) at (\d+) lines (\d+) notes (\d+)$", re.M)
NOTE = re.compile(r"event (\d+) page (\d+) code (\d+) has no line in a game yet: (.+)$", re.M)
LEVEL = re.compile(r"^struct class_levels (\d+) .* exp (-?\d+)$", re.M)

# The experience of a level as the script of MZ has it, for Node
EXPERIENCE = (
    "const curves = JSON.parse(require('fs').readFileSync(0, 'utf8'));"
    "const one = ([basis, extra, a, b], level) => Math.round((basis * Math.pow(level - 1, 0.9 + a / 250) * level * (level + 1)) /"
    " (6 + Math.pow(level, 2) / 50 / b) + (level - 1) * extra);"
    "console.log(JSON.stringify(curves.map(curve => Array.from({length: 99}, (_, at) => one(curve, at + 1)))));")


def converted(job):
    """One map through the program: its path, its state, its lines, its notes, and what the program said."""
    program, commons, given, path = job
    try:
        done = subprocess.run([program, commons] + given + [path], capture_output=True, stdin=subprocess.DEVNULL, timeout=60)
    except subprocess.TimeoutExpired:
        return path, "no end after 60 seconds", 0, [], ""
    said = done.stdout.decode("utf-8", "replace").replace("\r", "")
    found = COUNTS.search(said)
    if not found:
        return path, "no answer, exit %d" % done.returncode, 0, [], said
    stage, answer, line, lines = found[1], int(found[2]), found[3], int(found[4])
    refusal = said[found.end():].strip().split("\n")[0].strip()
    fault = "%s answers %d at line %s: %s" % (stage, answer, line, refusal) if answer else ""
    return path, fault, lines, NOTE.findall(said), said


def cmd_events(args):
    """Each map of RPG Maker below the folder as a game that reads."""
    program = os.path.abspath(PROGRAM)
    if not os.path.isfile(program):
        print("events: the check rpgmaker_event is not built")
        return 1
    jobs = []
    for base, folders, names in os.walk(os.path.abspath(args.folder)):
        folders[:] = sorted(each for each in folders if each != ".git" and not each.startswith("_"))
        commons = os.path.join(base, "CommonEvents.json") if "CommonEvents.json" in names else "-"
        currency = ""
        party = ""
        slots = []
        if "System.json" in names:
            with open(os.path.join(base, "System.json"), encoding="utf-8-sig") as handle:
                system = json.load(handle)
            currency = system.get("currencyUnit", "")
            party = " ".join(str(actor) for actor in system.get("partyMembers", []))
            slots = ["slots=%d" % (len(system["equipTypes"]) - 1)] if "equipTypes" in system else []
        given = ["currency=" + currency, "party=" + party] + slots
        for word, file in (("classes=", "Classes.json"), ("actors=", "Actors.json"), ("items=", "Items.json"), ("weapons=", "Weapons.json"),
                           ("armors=", "Armors.json"), ("states=", "States.json")):
            given += [word + os.path.join(base, file)] if file in names else []
        for name in sorted(names):
            path = os.path.join(base, name)
            if MAP.match(name) and args.only in path.replace("\\", "/") and os.path.getsize(path):
                jobs.append((program, commons, given, path))
    with concurrent.futures.ThreadPoolExecutor(max_workers=harness_spine.JOBS) as pool:
        results = list(pool.map(converted, jobs))
    faults = [each for each in results if each[1]]
    for path, fault, _, _, _ in faults[:args.most]:
        print("%s: %s" % (os.path.relpath(path, args.folder), fault[:300]))
    # a note with no event is of an actor or a class, and each map of a project that has them gives it again
    events = [(code, thing) for each in results for event, page, code, thing in each[3] if (event, page) != ("0", "0")]
    actors = {}
    for each in results:
        of_project = actors.setdefault(os.path.dirname(each[0]), collections.Counter())
        of_project |= collections.Counter((code, thing) for event, page, code, thing in each[3] if (event, page) == ("0", "0"))
    data = sum(actors.values(), collections.Counter())
    if args.notes:
        for (code, thing), count in collections.Counter(events).most_common():
            print("%6d  %s  %s" % (count, code, thing))
        for (_, thing), count in data.most_common():
            print("%6d  actors and classes  %s" % (count, thing))
    print("events: %d of %d maps are a game that reads, with %d lines and %d notes, and %d notes of actors and classes" % (
        len(results) - len(faults), len(results), sum(each[2] for each in results), len(events), sum(data.values())))
    return 1 if faults or not results else 0


def cmd_levels(args):
    """The levels of many classes through the import, against the formula of the vendor in Node."""
    program = os.path.abspath(PROGRAM)
    node = shutil.which("node")
    found = None
    for base, folders, names in os.walk(os.path.abspath(args.folder)):
        folders[:] = sorted(each for each in folders if each != ".git" and not each.startswith("_"))
        for name in sorted(names):
            path = os.path.join(base, name)
            if found is None and MAP.match(name) and "Actors.json" in names:
                with open(path, encoding="utf-8-sig") as handle:
                    found = path if re.search(r'"code":31[1-8]', handle.read()) else None
    if not os.path.isfile(program) or not node or not found:
        print("levels: it needs the check rpgmaker_event, Node, and a map that changes an actor")
        return 1
    curves = [[basis, extra, a, b] for basis in range(10, 51, 5) for extra in (0, 20, 40)
              for a in (10, 15, 20, 30, 35, 40, 50) for b in (10, 20, 30, 40, 50)]
    classes = [None] + [{"id": at + 1, "expParams": curve, "traits": [], "learnings": [], "name": "", "note": "",
                         "params": [[1] * 100] * 8} for at, curve in enumerate(curves)]
    path = os.path.abspath(os.path.join("build", "rpgmaker_levels.json"))
    with open(path, "w", encoding="utf-8") as handle:
        json.dump(classes, handle)
    said = subprocess.run([program, "=", "classes=" + path, "actors=" + os.path.join(os.path.dirname(found), "Actors.json")] +
                          [name.lower() + "=" + os.path.join(os.path.dirname(found), name + ".json") for name in ("Items", "Weapons", "Armors", "States")] + [found],
                          capture_output=True, stdin=subprocess.DEVNULL, timeout=120).stdout.decode("utf-8", "replace")
    os.remove(path)
    given = {int(place): int(value) for place, value in LEVEL.findall(said.replace("\r", ""))}
    wanted = json.loads(subprocess.run([node, "-e", EXPERIENCE], input=json.dumps(curves).encode(), capture_output=True, timeout=60).stdout)
    wrong = [(curves[at], level + 1) for at, levels in enumerate(wanted) for level, value in enumerate(levels)
             if given.get((at + 1) * 100 + level + 1) != value]
    for curve, level in wrong[:args.most]:
        print("levels: the curve %s differs at the level %d" % (curve, level))
    print("levels: %d of %d levels of %d classes have the experience of the vendor" % (
        99 * len(curves) - len(wrong), 99 * len(curves), len(curves)))
    return 1 if wrong else 0

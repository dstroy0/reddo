# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The events of the maps of RPG Maker MV and MZ as lines of a game that reads.

    reddo2d events <folder>    each map of each project below the folder, with the common events of its project

The program of the check `rpgmaker_event` takes the files. Each map goes through the ruleset of the events, and the lines must be a game
that reads. The command counts the notes for the things that have no line yet"""
import collections
import concurrent.futures
import json
import os
import re
import subprocess

import harness_spine

PROGRAM = os.path.join("build", "reddo2d_test", "rpgmaker_event_test.exe" if os.name == "nt" else "rpgmaker_event_test")
MAP = re.compile(r"Map\d{3}\.json$")
COUNTS = re.compile(r"^file (\w+) (\d+) at (\d+) lines (\d+) notes (\d+)$", re.M)
NOTE = re.compile(r"code (\d+) has no line in a game yet: (.+)$", re.M)


def converted(job):
    """One map through the program: its path, its state, its lines, its notes, and what the program said."""
    program, commons, currency, party, path = job
    try:
        done = subprocess.run([program, commons, "currency=" + currency, "party=" + party, path], capture_output=True, stdin=subprocess.DEVNULL, timeout=60)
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
        if "System.json" in names:
            with open(os.path.join(base, "System.json"), encoding="utf-8-sig") as handle:
                system = json.load(handle)
            currency = system.get("currencyUnit", "")
            party = " ".join(str(actor) for actor in system.get("partyMembers", []))
        for name in sorted(names):
            path = os.path.join(base, name)
            if MAP.match(name) and args.only in path.replace("\\", "/") and os.path.getsize(path):
                jobs.append((program, commons, currency, party, path))
    with concurrent.futures.ThreadPoolExecutor(max_workers=harness_spine.JOBS) as pool:
        results = list(pool.map(converted, jobs))
    faults = [each for each in results if each[1]]
    for path, fault, _, _, _ in faults[:args.most]:
        print("%s: %s" % (os.path.relpath(path, args.folder), fault[:300]))
    if args.notes:
        kinds = collections.Counter(note for each in results for note in each[3])
        for (code, thing), count in kinds.most_common():
            print("%6d  %s  %s" % (count, code, thing))
    print("events: %d of %d maps are a game that reads, with %d lines and %d notes" % (
        len(results) - len(faults), len(results), sum(each[2] for each in results), sum(len(each[3]) for each in results)))
    return 1 if faults or not results else 0

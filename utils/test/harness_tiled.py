# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""harness.py reddo2d tiled <folder>: each file of Tiled under a folder goes through reddo and back, bit for bit.

Each TMX, TSX and TX imports as a map text of reddo, and that text exports as a file of Tiled. The file that comes out
must have each bit of the file that went in. No difference passes, whatever its size or its cause.

A file that is the same as one before it goes one time. The files go into the folder `_round` of the folder. A file that
fails stays there, as `a` with its import and as `out` with its export. The first difference of each file goes into
build/harness/out/tiled.txt, and the call prints the count of each kind."""

import collections
import concurrent.futures
import hashlib
import os
import re
import shutil

import harness_spine

SAID = os.path.join(os.path.dirname(harness_spine.SAID), "tiled.txt")
# each kind of file of Tiled with the end of its map text
KINDS = {".tmx": ".map", ".tsx": ".tileset", ".tx": ".template"}


def version_of(data):
    """The version of the format that a file gives, and the forms of the data of its layers."""
    found = re.search(rb"<(?:map|tileset) version=\"([^\"]+)\"", data)
    return found.group(1).decode() if found else "none"


def rounded(job):
    """One file through reddo and back: its name, its version, its refusal and its first difference."""
    reddo, folder, source, work = job
    name = os.path.relpath(source, folder).replace("\\", "/")
    end = os.path.splitext(source)[1]
    with open(source, "rb") as handle:
        given = handle.read()
    version = version_of(given)
    try:
        imported, exported = os.path.join(work, "a"), os.path.join(work, "out")
        os.makedirs(imported)
        os.makedirs(exported)
        copy = os.path.join(imported, "s" + end)
        shutil.copyfile(source, copy)
        text = harness_spine.made([reddo, "import", copy], imported, KINDS[end], "import")
        with open(harness_spine.made([reddo, "export", text, exported, "tiled"], exported, end, "export"),
                  "rb") as handle:
            back = handle.read()
    except (ValueError, OSError) as fault:
        return name, version, str(fault), None
    if back == given:
        shutil.rmtree(work, ignore_errors=True)
        return name, version, "", None
    return name, version, "", harness_spine.difference(given, back)


def sources_of(folder, only):
    """The path of each file of Tiled under a folder, each content once, and the count of the copies."""
    seen, sources, copies = set(), [], 0
    for base, folders, names in os.walk(folder):
        folders[:] = sorted(each for each in folders if each not in (".git", "_round"))
        for name in sorted(names):
            path = os.path.join(base, name)
            if (only and only not in path.replace("\\", "/")) or os.path.splitext(name)[1] not in KINDS:
                continue
            with open(path, "rb") as handle:
                data = handle.read()
            # a source of TypeScript has the end `.tsx` too
            if not data.lstrip(b"\xef\xbb\xbf \t\r\n").startswith(b"<?xml"):
                continue
            digest = hashlib.sha256(data).digest()
            copies += digest in seen
            if digest not in seen:
                seen.add(digest)
                sources.append(path)
    return sources, copies


def cmd_tiled(args):
    """Each file of Tiled under the folder through reddo and back."""
    reddo = harness_spine.program()
    if not reddo:
        print("tiled: no reddo is built")
        return 1
    folder = os.path.abspath(args.folder)
    sources, copies = sources_of(folder, args.only)
    work = os.path.join(folder, "_round")
    shutil.rmtree(work, ignore_errors=True)
    jobs = [(reddo, folder, path, os.path.join(work, "%04d" % at)) for at, path in enumerate(sources)]
    with concurrent.futures.ThreadPoolExecutor(max_workers=harness_spine.JOBS) as pool:
        results = list(pool.map(rounded, jobs))
    # a start of reddo fails where the computer has no memory left for its pool, and such a file goes again alone
    for at, job in enumerate(jobs):
        if harness_spine.NO_MEMORY in results[at][2]:
            shutil.rmtree(job[3], ignore_errors=True)
            results[at] = rounded(job)
    table = collections.defaultdict(collections.Counter)
    lines = []
    for at, (name, version, refusal, first) in enumerate(results):
        table[(os.path.splitext(name)[1], version)]["refused" if refusal else "different" if first else "same"] += 1
        if refusal:
            lines.append("%04d %s (%s) refused: %s" % (at, name, version, refusal))
        elif first:
            lines.append("%04d %s (%s) at %d\n       in  %s\n       out %s" % (
                at, name, version, first[0], harness_spine.shown(first[1], True), harness_spine.shown(first[2], True)))
    os.makedirs(os.path.dirname(SAID), exist_ok=True)
    with open(SAID, "w", encoding="utf-8") as out:
        out.write("\n".join(lines) + "\n")
    print("\n".join(lines[:args.most]))
    for (kind, version), states in sorted(table.items()):
        print("%-5s %-5s %4d the same, %4d different, %4d refused" % (
            kind, version, states["same"], states["different"], states["refused"]))
    same = sum(states["same"] for states in table.values())
    print("tiled: %d of %d files have each bit of the file that went in, and %d copies did not go" % (
        same, len(results), copies))
    return 0 if results and same == len(results) else 1

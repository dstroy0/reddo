# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""harness.py reddo2d spine <folder>: each skeleton of Spine under a folder goes through reddo and back, bit for bit.

Each JSON and each binary imports as a skeleton of reddo, and that skeleton exports in the same format. The file that
comes out must have each bit of the file that went in. No difference passes, whatever its size or its cause.

A file that is the same as one before it goes one time. The files go into the folder `_round` of the folder. A file that
fails stays there, as `a` with its import and as `out` with its export. The first difference of each file goes into
build/harness/out/spine.txt, and the call prints the count of each version."""

import collections
import concurrent.futures
import hashlib
import os
import re
import shutil
import subprocess

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SAID = os.path.join(ROOT, "build", "harness", "out", "spine.txt")
JOBS = 6
SECONDS = 60
# the bytes that the report shows on each side of a difference
SHOWN = 60
BLOCK = 4096
# the words of a reddo that does not get its memory
NO_MEMORY = "the platform places the pool"


def program():
    """The path of the newest reddo of the build folder, or "" for none."""
    built = os.path.join(ROOT, "build", "cli")
    found = [os.path.join(folder, name) for folder, _, names in os.walk(built) for name in names
             if name in ("reddo", "reddo.exe")]
    return max(found, key=os.path.getmtime) if found else ""


def made(words, folder, tail, what):
    """The path of the file with the end `tail` that a run of reddo puts into a folder. A refusal of reddo raises."""
    try:
        done = subprocess.run(words, stdin=subprocess.DEVNULL, capture_output=True, text=True, errors="replace",
                              timeout=SECONDS)
    except subprocess.TimeoutExpired as fault:
        raise ValueError("%s: no end after %d seconds" % (what, SECONDS)) from fault
    names = [name for name in os.listdir(folder) if name.endswith(tail)]
    if done.returncode != 0 or len(names) != 1:
        raise ValueError("%s: %s" % (what, (done.stdout + done.stderr).strip()[-300:].replace("\n", " | ")))
    return os.path.join(folder, names[0])


def version_of(data):
    """The version that a JSON or a binary of Spine gives, as the two numbers of the export."""
    found = re.search(rb"\"spine\"\s*:\s*\"(\d+\.\d+)", data[:BLOCK]) or re.search(rb"([3-9]\.\d+)\.\d", data[:96])
    return found.group(1).decode() if found else "?"


def difference(one, other):
    """The first place where two files are not the same, with the bytes of both there."""
    least = min(len(one), len(other))
    at = 0
    while at < least and one[at:at + BLOCK] == other[at:at + BLOCK]:
        at += BLOCK
    at = min(at, least)
    while at < least and one[at] == other[at]:
        at += 1
    first = max(at - (SHOWN // 2), 0)
    return at, one[first:at + SHOWN], other[first:at + SHOWN]


def rounded(job):
    """One file through reddo and back: its name, its version, its refusal and its first difference."""
    reddo, folder, source, work = job
    name = os.path.relpath(source, folder).replace("\\", "/")
    with open(source, "rb") as handle:
        given = handle.read()
    version = version_of(given)
    is_json = source.endswith(".json")
    try:
        imported, exported = os.path.join(work, "a"), os.path.join(work, "out")
        os.makedirs(imported)
        os.makedirs(exported)
        copy = os.path.join(imported, "s.json" if is_json else "s.skel")
        shutil.copyfile(source, copy)
        skeleton = made([reddo, "import", copy], imported, ".skeleton", "import")
        words = [reddo, "export", skeleton, exported, "json" if is_json else "binary", "--set", "version=" + version]
        words += ["--set", "prettyPrint=true"] if is_json and b"\n" in given.strip() else []
        # an export with no nonessential data has no folder of images
        essential = b"images" not in given[:BLOCK // 8 if is_json else 128]
        words += ["--set", "nonessential=" + ("false" if essential else "true")]
        with open(made(words, exported, ".json" if is_json else ".skel", "export"), "rb") as handle:
            back = handle.read()
    except (ValueError, OSError) as fault:
        return name, version, str(fault), None
    if back == given:
        shutil.rmtree(work, ignore_errors=True)
        return name, version, "", None
    return name, version, "", difference(given, back)


def is_skeleton(path):
    """1 where a file is a skeleton of Spine."""
    if path.endswith((".skel", ".skel.bytes")):
        return True
    if not path.endswith(".json"):
        return False
    with open(path, "rb") as handle:
        first = handle.read(BLOCK)
    return re.match(rb"(\xef\xbb\xbf)?\s*\{\s*\"skeleton\"\s*:\s*\{", first) is not None and b"\"spine\"" in first


def shown(data, is_json):
    """The bytes of one side of a difference as one line."""
    return ascii(data.decode("utf-8", "replace"))[1:-1] if is_json else data.hex(" ")


def sources_of(folder, only):
    """The path of each skeleton under a folder, each content once, and the count of the copies."""
    seen, sources, copies = set(), [], 0
    for base, folders, names in os.walk(folder):
        folders[:] = sorted(each for each in folders if each not in (".git", "_round"))
        for name in sorted(names):
            path = os.path.join(base, name)
            if (only and only not in path.replace("\\", "/")) or not is_skeleton(path):
                continue
            with open(path, "rb") as handle:
                digest = hashlib.sha256(handle.read()).digest()
            copies += digest in seen
            if digest not in seen:
                seen.add(digest)
                sources.append(path)
    return sources, copies


def cmd_spine(args):
    """Each skeleton under the folder through reddo and back."""
    reddo = program()
    if not reddo:
        print("spine: no reddo is built")
        return 1
    folder = os.path.abspath(args.folder)
    sources, copies = sources_of(folder, args.only)
    work = os.path.join(folder, "_round")
    shutil.rmtree(work, ignore_errors=True)
    jobs = [(reddo, folder, path, os.path.join(work, "%04d" % at)) for at, path in enumerate(sources)]
    with concurrent.futures.ThreadPoolExecutor(max_workers=JOBS) as pool:
        results = list(pool.map(rounded, jobs))
    # a start of reddo fails where the computer has no memory left for its pool, and such a file goes again alone
    for at, job in enumerate(jobs):
        if NO_MEMORY in results[at][2]:
            shutil.rmtree(job[3], ignore_errors=True)
            results[at] = rounded(job)
    table = collections.defaultdict(collections.Counter)
    lines = []
    for at, (name, version, refusal, first) in enumerate(results):
        is_json = name.endswith(".json")
        state = "refused" if refusal else "different" if first else "same"
        table[(version, "json" if is_json else "binary")][state] += 1
        if refusal:
            lines.append("%04d %s (%s) refused: %s" % (at, name, version, refusal))
        elif first:
            lines.append("%04d %s (%s) at %d\n       in  %s\n       out %s" % (
                at, name, version, first[0], shown(first[1], is_json), shown(first[2], is_json)))
    os.makedirs(os.path.dirname(SAID), exist_ok=True)
    with open(SAID, "w", encoding="utf-8") as out:
        out.write("\n".join(lines) + "\n")
    print("\n".join(lines[:args.most]))
    for (version, kind), states in sorted(table.items()):
        print("%-4s %-7s %4d the same, %4d different, %4d refused" % (
            version, kind, states["same"], states["different"], states["refused"]))
    same = sum(states["same"] for states in table.values())
    print("spine: %d of %d files have each bit of the file that went in, and %d copies did not go" % (
        same, len(results), copies))
    return 0 if results and same == len(results) else 1

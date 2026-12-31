# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The harness's JSON atlases as atlases that a game plays from.

    reddo2d playable <folder>    each JSON atlas below the folder imported, and its `.atlas` compared with the file

The check reads the JSON and the `.atlas` in Python. Each image of the file must have a region with its box, its offsets, its turn, its
origin and its time. Each frame of a tag must have one too. The atlas must have no other region"""
import concurrent.futures
import json
import os
import re
import shutil
import subprocess

import harness_spine

WORK = "_playable"


def pages_of(root):
    """The pages of a file: its lists of images, or the one of its root."""
    pages = root.get("textures") if isinstance(root.get("textures"), list) else [root]
    for page in pages:
        frames = page["frames"]
        yield page, list(frames.items()) if isinstance(frames, dict) else [(each["filename"], each) for each in frames]


def region_of(image):
    """What a region must have for an image of the file."""
    frame = image["frame"]
    kept = image.get("spriteSourceSize", {"x": 0, "y": 0})
    source = image.get("sourceSize", frame)
    origin = image.get("pivot") or image.get("anchor")
    return {
        "bounds": (frame["x"], frame["y"], frame["w"], frame["h"]),
        "offsets": (kept["x"], source["h"] - kept["y"] - frame["h"], source["w"], source["h"]),
        "rotate": 270 if image.get("rotated") else 0,
        "pivot": (origin["x"] * source["w"] - kept["x"], origin["y"] * source["h"] - kept["y"]) if origin else None,
        "duration": image.get("duration", 0),
    }


def tag_frames(tag):
    """The places of the frames of a tag in the order that they play."""
    places = list(range(tag["from"], tag["to"] + 1))
    if tag["direction"].endswith("reverse"):
        places.reverse()
    return places + places[-2:0:-1] if tag["direction"].startswith("pingpong") else places


def atlas_of(path):
    """The pages and the regions of an `.atlas`: a name, an index and the values of each."""
    pages, regions = [], []
    with open(path, encoding="utf-8") as handle:
        for block in handle.read().split("\n\n"):
            lines = block.rstrip("\n").split("\n")
            pages.append((lines[0], lines[1]))
            for line in lines[2:]:
                if not line.startswith("  "):
                    regions.append({"name": line, "index": -1, "page": len(pages) - 1, "offsets": None, "rotate": 0, "pivot": None, "duration": 0})
                    continue
                key, value = line.strip().split(": ")
                values = tuple(float(each) for each in value.split(", "))
                regions[-1][key] = values if len(values) > 1 else values[0]
    for region in regions:
        region["offsets"] = region["offsets"] or (0, 0) + region["bounds"][2:]
    return pages, regions


def same(one, other):
    """Whether two values are the same number, or the same row of numbers, at nine digits."""
    if one is None or other is None:
        return one is other
    if isinstance(one, tuple):
        return len(one) == len(other) and all(same(a, b) for a, b in zip(one, other))
    return abs(one - other) <= 1e-6 * max(1.0, abs(one))


def fault_of(root, pages, regions):
    """The first thing of the file that the atlas does not have, or an empty text."""
    wanted = []
    for at, (page, images) in enumerate(pages_of(root)):
        wanted += [(at, name, region_of(image)) for name, image in images]
        for tag in root.get("meta", {}).get("frameTags", []):
            wanted += [(at, tag["name"], region_of(images[place][1])) for place in tag_frames(tag)]
        about = page if "image" in page else root.get("meta", {})
        size = about.get("size", {"w": 0, "h": 0})
        image = about.get("image", "s.png")
        image = re.split(r"[/\\:]", image)[-1] if re.match(r"[/\\]|\w+:", image) else image
        if pages[at] != (image, "size: %d, %d" % (size["w"], size["h"])):
            return "the page %d is %s" % (at, pages[at])
    if len(regions) != len(wanted):
        return "%d regions for %d images and frames" % (len(regions), len(wanted))
    named = {}
    for region, (at, name, values) in zip(regions, wanted):
        # the name of a region is the start of the name of its image, and its index is the number after it
        if region["page"] != at or not name.startswith(region["name"]):
            return "%s has the region %s" % (name, region["name"])
        rest = name[len(region["name"]):].lstrip("_ ").split(".")[0]
        if region["index"] >= 0 and rest.isdigit() and int(rest) != region["index"]:
            return "%s has the index %d" % (name, region["index"])
        fault = next((key for key, value in values.items() if not same(value, region[key])), "")
        if fault:
            return "%s: %s is %s and not %s" % (name, fault, region[fault], values[fault])
        if named.setdefault((region["name"], region["index"]), name) != name:
            return "%s comes twice" % region["name"]
    return ""


def played(job):
    """One atlas imported: its name, its first fault, and the counts of its regions, of the turned ones and of those with an index."""
    reddo, folder, source, work = job
    name = os.path.relpath(source, folder).replace("\\", "/")
    try:
        os.makedirs(work)
        copy = os.path.join(work, "s.json")
        shutil.copyfile(source, copy)
        done = subprocess.run([reddo, "import", copy], stdin=subprocess.DEVNULL, capture_output=True, text=True, errors="replace",
                              timeout=harness_spine.SECONDS)
        if done.returncode != 0:
            raise ValueError((done.stdout + done.stderr).strip()[-300:].replace("\n", " | "))
        with open(source, encoding="utf-8-sig") as handle:
            root = json.load(handle)
        pages, regions = atlas_of(os.path.join(work, "s.atlas"))
        fault = fault_of(root, pages, regions)
        if not fault:
            shutil.rmtree(work, ignore_errors=True)
        return name, fault, (len(regions), sum(each["rotate"] != 0 for each in regions), sum(each["index"] >= 0 for each in regions))
    except (ValueError, TypeError, KeyError, OSError, IndexError, AttributeError, subprocess.SubprocessError) as fault:
        return name, "%s: %s" % (type(fault).__name__, fault), (0, 0, 0)


def is_atlas(path):
    """Whether a file is an atlas: the images of its first page have boxes."""
    with open(path, "rb") as handle:
        data = handle.read()
    if b'"frames"' not in data or b'"meta"' not in data:
        return False
    try:
        root = json.loads(data.decode("utf-8-sig"))
        images = next(iter(pages_of(root)))[1]
        return bool(images) and all("frame" in each for _, each in images)
    except (ValueError, TypeError, KeyError, AttributeError):
        return False


def cmd_playable(args):
    """Each JSON atlas under the folder as an atlas that a game plays from."""
    reddo = harness_spine.program()
    if not reddo:
        print("playable: no reddo is built")
        return 1
    folder = os.path.abspath(args.folder)
    work = os.path.join(folder, WORK)
    shutil.rmtree(work, ignore_errors=True)
    jobs = []
    for base, folders, names in os.walk(folder):
        folders[:] = sorted(each for each in folders if each != ".git" and not each.startswith("_"))
        for name in sorted(names):
            path = os.path.join(base, name)
            if not name.lower().endswith(".json") or args.only not in name:
                continue
            if is_atlas(path):
                jobs.append((reddo, folder, path, os.path.join(work, "%04d" % len(jobs))))
    with concurrent.futures.ThreadPoolExecutor(max_workers=harness_spine.JOBS) as pool:
        results = list(pool.map(played, jobs))
    faults = [each for each in results if each[1]]
    for name, fault, _ in faults[:args.most]:
        print("%s: %s" % (name, fault[:500]))
    print("playable: %d of %d atlases have each image of their file, with %d regions, %d turned and %d with an index" % (
        (len(results) - len(faults), len(results)) + tuple(sum(each[2][at] for each in results) for at in range(3))))
    return 1 if faults else 0

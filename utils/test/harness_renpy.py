# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The part of `harness.py reddo2d playable` for a script of Ren'Py.

The check reads the script in Python and finds its images. An image is the line `image <name> = "<file>"`, or an `image` whose block has
files and pauses alone. The `.atlas` of the import must have a region for each frame of them, and no other. A script where two images have
one name gives no atlas, and it does not go"""
import os
import re
import shutil
import subprocess

import harness_playable
import harness_spine

ENDS = (".rpy",)
FILE = re.compile(r'"((?:[^"\\]|\\.)*\.(?:png|jpg|jpeg|webp))"$')
IMAGE = re.compile(r'( *)image ([^"\'=(\[{:,]+?)(?: = ("(?:[^"\\]|\\.)*")|:)$')


def images_of(data):
    """The images of a script. Each has its name and its frames, which are pairs of a file and a time in milliseconds, None for no time."""
    lines = [re.sub(r"\s+#[^\"']*$", "", line).rstrip() for line in data.decode("utf-8-sig").replace("\r\n", "\n").split("\n")]
    found = []
    for at, line in enumerate(lines):
        image = IMAGE.match(line)
        if not image:
            continue
        name = " ".join(image.group(2).split())
        if image.group(3):
            path = FILE.match(image.group(3))
            if path:
                found.append((name, [(path.group(1), None)]))
            continue
        frames, simple, ended = [], True, False
        for inside in lines[at + 1:]:
            if not inside.strip() or inside.lstrip().startswith("#"):
                continue
            if len(inside) - len(inside.lstrip()) <= len(image.group(1)):
                break
            word = inside.strip()
            path, pause = FILE.match(word), re.fullmatch(r"(?:pause )?(\d*\.?\d+)", word)
            simple = simple and not ended and bool(path or pause or word == "repeat")
            ended = ended or word == "repeat"
            if path:
                frames.append([path.group(1), 0.0])
            elif pause and frames:
                frames[-1][1] += 1000.0 * float(pause.group(1))
        if simple and frames:
            found.append((name, [(frames[0][0], None)] if len(frames) == 1 else [tuple(frame) for frame in frames]))
    return found


def file_of(source, path):
    """The file of an image: in the folder of the script or in one above it, and then in a folder `images` of those."""
    for start in ("", "images/"):
        folder = os.path.dirname(source)
        while True:
            whole = os.path.join(folder, start + path)
            if os.path.isfile(whole):
                return os.path.normpath(whole)
            if os.path.dirname(folder) == folder:
                break
            folder = os.path.dirname(folder)
    return None


def known_of(source, data):
    """The images of a script whose files are all there."""
    return [(name, frames) for name, frames in images_of(data) if all(file_of(source, path) for path, _ in frames)]


def is_atlas(path, data):
    """Whether the script gives an atlas: it has an image whose files are there, and no name comes twice."""
    if b"image " not in data:
        return False
    try:
        known = known_of(path, data)
    except UnicodeDecodeError:
        return False
    return bool(known) and len({name for name, _ in known}) == len(known)


def played(reddo, source, work):
    """One script imported with its images alone: its first fault, and the counts of its regions as `playable` has them."""
    with open(source, "rb") as handle:
        known = known_of(source, handle.read())
    files = {path: file_of(source, path) for _, frames in known for path, _ in frames}
    # the folder that has the script and each of its images
    top = os.path.commonpath([os.path.dirname(source)] + [os.path.dirname(each) for each in files.values()])
    for each in files.values():
        copy = os.path.join(work, os.path.relpath(each, top))
        os.makedirs(os.path.dirname(copy), exist_ok=True)
        shutil.copyfile(each, copy)
    script = os.path.normpath(os.path.join(work, os.path.relpath(os.path.dirname(source), top), "s.rpy"))
    os.makedirs(os.path.dirname(script), exist_ok=True)
    shutil.copyfile(source, script)
    done = subprocess.run([reddo, "import", script], stdin=subprocess.DEVNULL, capture_output=True, text=True, errors="replace",
                          timeout=harness_spine.SECONDS)
    if done.returncode != 0:
        return (done.stdout + done.stderr).strip()[-300:].replace("\n", " | "), (0, 0, 0)
    pages, regions = harness_playable.atlas_of(os.path.splitext(script)[0] + ".atlas")
    given = {(each["name"].strip('"'), int(each["index"])): each for each in regions}
    wanted = {}
    for name, frames in known:
        time = 0.0
        for index, (path, pause) in enumerate(frames):
            size = harness_playable.image_size(files[path])
            page = os.path.relpath(files[path], os.path.dirname(source)).replace("\\", "/")
            before, time = int(time + 0.5), time + (pause or 0.0)
            wanted[(name, -1 if pause is None else index)] = (page, (0, 0) + tuple(size), int(time + 0.5) - before)
    fault = "" if len(regions) == len(given) == len(wanted) else "%d regions for %d images and frames" % (len(regions), len(wanted))
    for key, (page, box, time) in wanted.items():
        each = given.get(key)
        if fault or each is None:
            fault = fault or "%s %d has no region" % key
            break
        # the page has the steps up to the folder of the image, and it can go through the folder of the script
        own = os.path.normpath(os.path.join(os.path.dirname(script), pages[each["page"]][0]))
        right = os.path.normpath(os.path.join(os.path.dirname(script), page))
        if own != right or not harness_playable.same(each["bounds"], box) or each["duration"] != time:
            fault = "%s %d is %s, %s and %s" % (key + (pages[each["page"]][0], each["bounds"], each["duration"]))
    if not fault:
        shutil.rmtree(work, ignore_errors=True)
    return fault, (len(regions), 0, sum(each["index"] >= 0 for each in regions))

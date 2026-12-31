# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The part of `harness.py reddo2d playable` for an atlas and a tile source of Defold.

The check reads the file in Python and finds what a game must have. That is each image of the root by its name, and each frame of
each animation in the order of its `playback`. The `.game.atlas` of the import must have those regions and no other"""
import os
import re
import shutil
import subprocess

import harness_playable
import harness_spine

ENDS = (".atlas", ".tilesource")
WORD = re.compile(r"\s+|#[^\n]*|(?P<text>\"(?:[^\"\\\n]|\\.)*\")|(?P<mark>[{}\[\]:,])|(?P<word>[^\s{}\[\]:,\"#]+)")


def message(words):
    """The fields of a message, each a list of its values, up to its close bracket or the end of the words."""
    found = {}
    for kind, word in words:
        if word == "}" and kind == "mark":
            break
        value_kind, value = next(words)
        if value == ":" and value_kind == "mark":
            value_kind, value = next(words)
        if value == "{" and value_kind == "mark":
            found.setdefault(word, []).append(message(words))
        elif value == "[" and value_kind == "mark":
            for value_kind, value in words:
                if value == "]":
                    break
                if value_kind != "mark":
                    found.setdefault(word, []).append(value.strip('"'))
        elif value_kind == "text" and word in found and isinstance(found[word][-1], str):
            found[word].append(value[1:-1])
        else:
            found.setdefault(word, []).append(value[1:-1] if value_kind == "text" else value)
    return found


def fields_of(data):
    """The fields of the root of a file of Defold."""
    return message((each.lastgroup, each.group()) for each in WORD.finditer(data.decode("utf-8")) if each.lastgroup)


def project_of(source):
    """The folder of the project of a file: the first one upward with a `game.project`, or None."""
    folder = os.path.dirname(source)
    while not os.path.exists(os.path.join(folder, "game.project")):
        if os.path.dirname(folder) == folder:
            return None
        folder = os.path.dirname(folder)
    return folder


def images_of(fields):
    """The path of each image that a file names."""
    if "tile_width" in fields:
        return fields.get("image", [])
    bodies = fields.get("images", []) + [image for each in fields.get("animations", []) for image in each.get("images", [])]
    return [path for body in bodies for path in body.get("image", [])]


def is_atlas(path, data):
    """Whether the file gives an atlas: it has an image or a frame, and each image of it is in the project."""
    project = project_of(path)
    try:
        fields = fields_of(data)
    except (StopIteration, RuntimeError, UnicodeDecodeError):
        return False
    images = [each for each in images_of(fields) if each]
    return bool(project and images and (fields.get("images") or fields.get("animations")) and
                all(os.path.exists(os.path.join(project, each.lstrip("/"))) for each in images))


def order_of(playback, count):
    """The places of the frames in the order that they play, and whether the animation has a time."""
    places = list(range(count))
    if playback.endswith("BACKWARD"):
        places.reverse()
    if playback.endswith("PINGPONG"):
        places += places[-2:0:-1]
    return (places[:1], False) if playback == "PLAYBACK_NONE" else (places, True)


def wanted_of(fields, sizes):
    """Each region that the atlas must have, by its page, its name and its index."""
    wanted, faults = {}, []

    def put(page, name, index, box, time, pivot):
        if (name, index) in {key[1:] for key in wanted}:
            faults.append("%s comes twice in the file" % name)
        wanted[(page, name, index)] = {"bounds": box, "duration": time, "pivot": pivot}

    def image(body):
        path = body["image"][0]
        size = sizes[path]
        pivot = None
        if "pivot_x" in body or "pivot_y" in body:
            pivot = (float(body.get("pivot_x", ["0.5"])[0]) * size[0], float(body.get("pivot_y", ["0.5"])[0]) * size[1])
        return path, (0, 0) + tuple(size), pivot

    if "tile_width" in fields:
        path = fields["image"][0]
        wide, tall, margin, spacing = (int(fields.get(key, ["0"])[0]) for key in ("tile_width", "tile_height", "tile_margin", "tile_spacing"))
        across, down = 2 * margin + spacing + wide, 2 * margin + spacing + tall
        columns = (sizes[path][0] + spacing) // across

        def frames(each):
            tiles = [int(tile) for tile in each.get("frames", [])] or range(int(each["start_tile"][0]), int(each["end_tile"][0]) + 1)
            return [(path, (margin + (tile - 1) % columns * across, margin + (tile - 1) // columns * down, wide, tall), None) for tile in tiles]
    else:
        for body in fields.get("images", []):
            path, box, pivot = image(body)
            name = os.path.splitext(path.split("/")[-1])[0]
            for pair in "".join(fields.get("rename_patterns", [])).split(","):
                if pair:
                    old, new = pair.split("=")[:2]
                    name = name.replace(old, new)
            put(path, name, -1, box, 0, pivot)

        def frames(each):
            return [image(body) for body in each.get("images", [])]
    for each in fields.get("animations", []):
        shown = frames(each)
        speed = float(each.get("fps", ["30"])[0])
        places, timed = order_of(each.get("playback", ["PLAYBACK_ONCE_FORWARD"])[0], len(shown))
        for index, place in enumerate(places):
            path, box, pivot = shown[place]
            step = 1000.0 / speed if speed > 0 else 0.0
            put(path, each["id"][0], index if timed else -1, box, int((index + 1) * step + 0.5) - int(index * step + 0.5) if timed else 0, pivot)
    return wanted, faults


def played(reddo, source, work):
    """One file imported in a project with its images alone: its first fault, and the counts of its regions as `playable` has them."""
    project = project_of(source)
    with open(source, "rb") as handle:
        fields = fields_of(handle.read())
    with open(os.path.join(work, "game.project"), "w", encoding="utf-8"):
        pass
    sizes = {}
    for path in set(images_of(fields)):
        own = os.path.join(work, path.lstrip("/"))
        os.makedirs(os.path.dirname(own), exist_ok=True)
        shutil.copyfile(os.path.join(project, path.lstrip("/")), own)
        sizes[path] = harness_playable.image_size(own)
    folder = os.path.relpath(os.path.dirname(source), project)
    copy = os.path.normpath(os.path.join(work, folder, "s" + os.path.splitext(source)[1]))
    os.makedirs(os.path.dirname(copy), exist_ok=True)
    shutil.copyfile(source, copy)
    done = subprocess.run([reddo, "import", copy], stdin=subprocess.DEVNULL, capture_output=True, text=True, errors="replace",
                          timeout=harness_spine.SECONDS)
    wanted, faults = wanted_of(fields, sizes)
    if done.returncode != 0:
        said = (done.stdout + done.stderr).strip()[-300:].replace("\n", " | ")
        # a name that comes twice is a refusal of Defold too
        return ("" if faults else said), (0, 0, 0)
    pages, regions = harness_playable.atlas_of(os.path.splitext(copy)[0] + ".game.atlas")
    up = "" if folder == "." else "../" * len(folder.replace("\\", "/").split("/"))
    given = {(pages[each["page"]][0], each["name"].strip('"'), int(each["index"])): each for each in regions}
    fault = "" if len(given) == len(regions) == len(wanted) else "%d regions for %d images and frames" % (len(regions), len(wanted))
    for (page, name, index), values in wanted.items():
        each = given.get((up + page.lstrip("/"), name, index))
        if fault or each is None:
            fault = fault or "%s %d has no region" % (name, index)
            break
        wrong = next((key for key, value in values.items() if not harness_playable.same(value, each[key])), "")
        fault = "%s %d: %s is %s and not %s" % (name, index, wrong, each[wrong], values[wrong]) if wrong else ""
    if not fault:
        shutil.rmtree(work, ignore_errors=True)
    return fault, (len(regions), 0, sum(each["index"] >= 0 for each in regions))

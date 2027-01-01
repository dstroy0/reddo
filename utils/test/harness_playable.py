# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The harness's JSON, XML and PLIST atlases as atlases that a game plays from.

    reddo2d playable <folder>    each JSON, XML and PLIST atlas below the folder imported, and its `.atlas` compared with the file.
                                 A scene or a resource of Godot with animations goes too, in a project with its images alone.
                                 So does an atlas and a tile source of Defold (harness_defold.py), and a script of Ren'Py with images
                                 (harness_renpy.py). A map of RPG Maker with its images goes too (harness_rpgmaker.py
                                 with harness_rpgmaker_ruby.py and harness_rpgmaker_lcf.py).

The check reads the file and the `.atlas` in Python. Each image of the file must have a region with its box, its offsets, its turn, its
origin and its time. Each frame of a tag must have one too. The atlas must have no other region"""
import concurrent.futures
import itertools
import json
import os
import plistlib
import re
import shutil
import struct
import subprocess
import xml.etree.ElementTree

import harness_defold
import harness_godot
import harness_renpy
import harness_rpgmaker
import harness_rpgmaker_lcf
import harness_rpgmaker_ruby
import harness_spine

WORK = "_playable"
# the formats with a check of their own
PARTS = (harness_defold, harness_renpy, harness_rpgmaker, harness_rpgmaker_ruby, harness_rpgmaker_lcf)


def of_starling(data):
    """The root of an XML atlas with the members of a JSON atlas. The declaration goes, as a file can name an encoding that it does not have."""
    text = re.sub(r"^\s*<\?xml[^>]*\?>", "", data.decode("utf-8-sig"))
    atlas = xml.etree.ElementTree.fromstring(text)
    images, last = [], ("", 0.0, 0.0)
    for each in atlas.findall("SubTexture"):
        numbers = {key: float(each.get(key, 0)) for key in ("x", "y", "width", "height", "frameX", "frameY", "frameWidth", "frameHeight", "pivotX", "pivotY")}
        turned = each.get("rotated") == "true"
        wide, tall = (numbers["height"], numbers["width"]) if turned else (numbers["width"], numbers["height"])
        image = {"filename": each.get("name"), "frame": {"x": numbers["x"], "y": numbers["y"], "w": wide, "h": tall}, "rotated": turned}
        if numbers["frameWidth"] > 0 and numbers["frameHeight"] > 0:
            image["spriteSourceSize"] = {"x": -numbers["frameX"], "y": -numbers["frameY"]}
            image["sourceSize"] = {"w": numbers["frameWidth"], "h": numbers["frameHeight"]}
        pivot = (numbers["pivotX"], numbers["pivotY"])
        stem = each.get("name").rstrip("0123456789")
        if any(pivot):
            last = (stem if stem != each.get("name") else "",) + pivot
        elif last[0] and each.get("name").startswith(last[0]):
            pivot = last[1:]
        if any(pivot):
            source = image.get("sourceSize", image["frame"])
            image["pivot"] = {"x": pivot[0] / source["w"], "y": pivot[1] / source["h"]}
        images.append(image)
    size = {"w": int(atlas.get("width", 0)), "h": int(atlas.get("height", 0))}
    return {"frames": images, "meta": {"image": atlas.get("imagePath", "s.png"), "size": size}}


def of_phaser(data):
    """The members of a JSON atlas of a compact atlas of Phaser 4, by the rules of its reader PCTDecode.js."""
    ends = {"1": ".png", "2": ".webp", "3": ".jpg", "4": ".jpeg", "5": ".gif"}
    pages, folders, frames, page, block = [], [], {}, 0, None

    def named(raw, end):
        found, folder = re.match(r"(\d+)/(.*)$", raw), ""
        if found:
            folder, raw = folders[int(found.group(1))], found.group(2)
        own = re.search(r"~([1-5])$", raw)
        raw = raw[:-2] + ends[own.group(1)] if own else raw + end
        return folder + "/" + raw if folder else raw

    def names_of(line):
        last = re.search(r"~([1-5])$", line)
        end, line = (ends[last.group(1)], line[:-2]) if last else ("", line)
        for each in line.split(","):
            stem, run, numbers = each.partition("#")
            first, _, final = numbers.partition("-")
            wide = len(first) if len(first) > 1 and first[0] == "0" else 0
            for number in [str(at).zfill(wide) for at in range(int(first), int(final) + 1)] if run else [""]:
                yield named(stem + number, end)

    def image_of(x, y, w, h, trim, turned):
        image = {"page": page, "frame": {"x": x, "y": y, "w": w, "h": h}, "rotated": turned}
        if trim:
            image["sourceSize"], image["spriteSourceSize"] = {"w": trim[0], "h": trim[1]}, {"x": trim[2], "y": trim[3]}
        return image

    for line in [each for each in data.decode().replace("\r\n", "\n").split("\n")[1:] if each]:
        if block:
            (x, y, columns, w, h), trim, pad = block[0], block[1], pages[page]["padding"]
            for at, name in enumerate(names_of(line)):
                frames[name] = image_of(x + at % columns * (w + 2 * pad) + pad, y + at // columns * (h + 2 * pad) + pad, w, h, trim, False)
            block = None
        elif line.startswith("P:"):
            image, _, w, h, pad = line[2:].split(",")
            pages.append({"image": image, "size": {"w": int(w), "h": int(h)}, "padding": int(pad), "frames": []})
        elif line.startswith("F:"):
            folders.append(line[2:])
        elif line.startswith("#"):
            page = int(line[1:])
        elif line.startswith("B:"):
            block = [[int(number) for number in part.split(",")] for part in line[2:].split("|")] + [None]
        elif line.startswith("A:"):
            first, _, others = line[2:].partition("=")
            for name in names_of(others) if named(first, "") in frames else []:
                frames[name] = dict(frames[named(first, "")])
        elif line.count("|") >= 2:
            name, flags, *parts = line.split("|")
            parts = [[int(number) for number in part.split(",")] for part in parts] + [None]
            frames[named(name, "")] = image_of(*parts[0], parts[1] if int(flags) & 2 else None, bool(int(flags) & 1))
    for name, image in frames.items():
        pages[image["page"]]["frames"].append(dict(image, filename=name))
    return {"textures": pages}


def numbers_of(text):
    """The numbers of a string of Cocos2d, as `{{x,y},{w,h}}` has them."""
    return [float(each) for each in re.findall(r"[-+.\de]+", text or "")]


def of_cocos(data):
    """The root of a PLIST atlas with the members of a JSON atlas."""
    root = plistlib.loads(data)
    images = []
    for name, each in root["frames"].items():
        third = "textureRect" in each
        if third or "frame" in each:
            rect = numbers_of(each["textureRect" if third else "frame"])
            rect[2:] = numbers_of(each.get("spriteSize")) or rect[2:]
            offset, whole = numbers_of(each["spriteOffset" if third else "offset"]), numbers_of(each["spriteSourceSize" if third else "sourceSize"])
        else:
            rect = [each[key] for key in ("x", "y", "width", "height")]
            offset, whole = [each["offsetX"], each["offsetY"]], [abs(each["originalWidth"]), abs(each["originalHeight"])]
        corner = [(whole[0] - rect[2]) / 2 + offset[0], (whole[1] - rect[3]) / 2 - offset[1]]
        box = numbers_of(each.get("spriteColorRect" if third else "sourceColorRect"))
        corner = [box[at] if box and abs(corner[at] - box[at]) < 1 else int(corner[at]) for at in range(2)]
        image = {"frame": dict(zip("xywh", rect)), "rotated": each.get("textureRotated" if third else "rotated", False),
                 "spriteSourceSize": dict(zip("xy", corner)), "sourceSize": dict(zip("wh", whole))}
        anchor = numbers_of(each.get("anchor"))
        if anchor:
            image["pivot"] = {"x": anchor[0], "y": 1 - anchor[1]}
        images += [dict(image, filename=own) for own in [name] + each.get("aliases", [])]
    about = root.get("metadata", {})
    size = numbers_of(about.get("size")) or [root.get("texture", {}).get(key, 0) for key in ("width", "height")]
    return {"frames": images, "meta": {"image": about.get("realTextureFileName") or about.get("textureFileName") or "s.png",
                                       "size": dict(zip("wh", size))}}


GODOT = re.compile(rb'\s+|;[^\n]*|(?P<text>"(?:[^"\\\\]|\\\\.)*")|(?P<mark>[\[\](){},:=&@])|(?P<word>[^\s\[\](){},:=&@";]+)', re.S)


def godot_value(words):
    """The next value of the words of a file of Godot. A call is a pair of its name and its values."""
    kind, word = next(words)
    if word in (b"&", b"@"):
        kind, word = next(words)
    if kind == "text":
        return word[1:-1].decode()
    if word in (b"[", b"{"):
        items, ends = [], b"]" if word == b"[" else b"}"
        for kind, each in words:
            if each == ends:
                return items if ends == b"]" else dict(zip(items[::2], items[1::2]))
            if each not in (b",", b":"):
                items.append(godot_value(itertools.chain([(kind, each)], words)))
    if kind == "word" and re.match(rb"[A-Za-z]", word) and word not in (b"true", b"false", b"null", b"nan", b"inf", b"inf_neg"):
        kind, mark = next(words)
        if mark == b"[":
            while next(words)[1] != b"(":
                pass
        items = []
        for kind, each in words:
            if each == b")":
                return word.decode(), items
            if each not in (b",", b":"):
                items.append(each.decode() if kind == "word" and re.match(rb"[A-Z]", each) and items == [] and word == b"Object" else godot_value(itertools.chain([(kind, each)], words)))
    return float(word) if re.match(rb"[-+.\d]", word) else word.decode()


def godot_sections(data):
    """The sections of a file of Godot: the name of each, its head and its properties."""
    words = ((each.lastgroup, each.group()) for each in GODOT.finditer(data) if each.lastgroup)
    found = []
    for kind, word in words:
        if word == b"[":
            found.append((next(words)[1].decode(), {}, {}))
            for kind, key in words:
                if key == b"]":
                    break
                next(words)
                found[-1][1][key.decode()] = godot_value(words)
        else:
            key = word
            for kind, more in words:
                if more == b"=":
                    break
                key += more
            found[-1][2][key.decode()] = godot_value(words)
    return found


def image_size(path):
    """The size of a PNG, a JPEG or a WebP file."""
    with open(path, "rb") as handle:
        head = handle.read(30)
        if head.startswith(b"\xff\xd8"):
            handle.seek(2)
            while True:
                # each part has its mark and its size, and a part C0 to CF but C4, C8 and CC has the size of the image
                mark, size = struct.unpack(">HH", handle.read(4))
                if 0xFFC0 <= mark <= 0xFFCF and mark not in (0xFFC4, 0xFFC8, 0xFFCC):
                    return struct.unpack(">HH", handle.read(5)[1:])[::-1]
                handle.seek(size - 2, 1)
    if head.startswith(b"\x89PNG"):
        return struct.unpack(">II", head[16:24])
    if head[12:16] == b"VP8X":
        return int.from_bytes(head[24:27], "little") + 1, int.from_bytes(head[27:30], "little") + 1
    if head[12:16] == b"VP8L":
        bits = int.from_bytes(head[21:25], "little")
        return (bits & 0x3FFF) + 1, (bits >> 14 & 0x3FFF) + 1
    return tuple(each & 0x3FFF for each in struct.unpack("<HH", head[26:30]))


def of_godot(source, project):
    """The members of a JSON atlas of the animations of a file of Godot, whose project is the folder `project`."""
    with open(source, "rb") as handle:
        sections = godot_sections(handle.read())
    up = os.path.relpath(project, os.path.dirname(source)).replace("\\", "/")
    up = "" if up == "." else up + "/"
    files = {str(head["id"]): head["path"][6:] for name, head, _ in sections if name == "ext_resource"}
    cuts = {str(head["id"]): body for name, head, body in sections if name == "sub_resource" and head["type"] == "AtlasTexture"}
    main = sections[0][1].get("type") == "SpriteFrames"
    sheets = [(head.get("id"), body) for name, head, body in sections if name == "resource" and main or name == "sub_resource" and head["type"] == "SpriteFrames"]
    sheets = [each for each in sheets if each[1]]
    pages = {}
    for own, body in sheets:
        node = next((head["name"] for name, head, each in sections if name == "node" and ("SubResource", [own]) in (each.get("frames"), each.get("sprite_frames"))), own)
        for animation in body.get("animations", []):
            time = 0.0
            for index, frame in enumerate(animation["frames"]):
                shown, texture = (frame["duration"], frame["texture"]) if isinstance(frame, dict) else (1.0, frame)
                before, time = int(time + 0.5), time + (1000.0 * shown / animation["speed"] if animation["speed"] > 0 else 0.0)
                if not isinstance(texture, tuple):
                    continue
                key, cut = str(texture[1][0]), {}
                if texture[0] == "SubResource":
                    cut = cuts.get(key, {})
                    key = str(cut.get("atlas", ("", [""]))[1][0])
                if key not in files:
                    continue
                size = image_size(os.path.join(project, files[key]))
                x, y, w, h = cut.get("region", ("", [0.0] * 4))[1]
                left, top, more, taller = (int(each) for each in cut.get("margin", ("", [0.0] * 4))[1])
                w, h = int(w) or size[0], int(h) or size[1]
                image = {"filename": ("%s/" % node if len(sheets) > 1 else "") + "%s_%02d.png" % (animation["name"], index),
                         "frame": {"x": int(x + 0.5), "y": int(y + 0.5), "w": w, "h": h}, "spriteSourceSize": {"x": left, "y": top},
                         "sourceSize": {"w": w + more, "h": h + taller}, "duration": int(time + 0.5) - before}
                page = pages.setdefault(key.removesuffix(".0"), {"image": up + files[key], "size": {"w": size[0], "h": size[1]}, "frames": []})
                page["frames"].append(image)
    for image, size, frames in harness_godot.sheets_of(sections, files, cuts, lambda path: image_size(os.path.join(project, path))):
        key = next(key for key, path in files.items() if path == image)
        page = pages.setdefault(key.removesuffix(".0"), {"image": up + image, "size": {"w": size[0], "h": size[1]}, "frames": []})
        page["frames"] += frames
    return {"textures": [pages[key] for key in sorted(pages, key=str.encode)]}


def godot_project(source, work):
    """A project in the folder `work` with the file of Godot and the images that it names. The answer has the copy of the file."""
    project = os.path.dirname(source)
    while not os.path.exists(os.path.join(project, "project.godot")):
        if os.path.dirname(project) == project:
            raise ValueError("no project")
        project = os.path.dirname(project)
    with open(os.path.join(work, "project.godot"), "w", encoding="utf-8"):
        pass
    with open(source, encoding="utf-8") as handle:
        images = re.findall(r'path="res://([^"]+\.(?:png|webp))"', handle.read())
    for image in images:
        if os.path.exists(os.path.join(project, image)):
            os.makedirs(os.path.dirname(os.path.join(work, image)), exist_ok=True)
            shutil.copyfile(os.path.join(project, image), os.path.join(work, image))
    copy = os.path.join(work, os.path.relpath(os.path.dirname(source), project), "s" + os.path.splitext(source)[1])
    os.makedirs(os.path.dirname(copy), exist_ok=True)
    shutil.copyfile(source, copy)
    return os.path.normpath(copy)


def root_of(path):
    """The root of an atlas file, a JSON one, an XML one or a PLIST one."""
    with open(path, "rb") as handle:
        data = handle.read()
    if path.lower().endswith(".plist"):
        return of_cocos(data)
    if path.lower().endswith(".pct"):
        return of_phaser(data)
    return of_starling(data) if path.lower().endswith(".xml") else json.loads(data.decode("utf-8-sig"))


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
        for part in PARTS:
            if source.endswith(part.ENDS):
                return (name,) + part.played(reddo, source, work)
        scene = source.endswith((".tscn", ".tres"))
        copy = godot_project(source, work) if scene else os.path.join(work, "s" + os.path.splitext(source)[1].lower())
        if not scene:
            shutil.copyfile(source, copy)
        done = subprocess.run([reddo, "import", copy], stdin=subprocess.DEVNULL, capture_output=True, text=True, errors="replace",
                              timeout=harness_spine.SECONDS)
        if done.returncode != 0:
            raise ValueError((done.stdout + done.stderr).strip()[-300:].replace("\n", " | "))
        root = of_godot(copy, work) if scene else root_of(source)
        pages, regions = atlas_of(os.path.splitext(copy)[0] + ".atlas")
        fault = fault_of(root, pages, regions)
        if not fault:
            shutil.rmtree(work, ignore_errors=True)
        return name, fault, (len(regions), sum(each["rotate"] != 0 for each in regions), sum(each["index"] >= 0 for each in regions))
    except (ValueError, TypeError, KeyError, OSError, IndexError, AttributeError, xml.etree.ElementTree.ParseError, subprocess.SubprocessError) as fault:
        return name, "%s: %s" % (type(fault).__name__, fault), (0, 0, 0)


def is_atlas(path):
    """Whether a file is an atlas: the images of its first page have boxes."""
    with open(path, "rb") as handle:
        data = handle.read()
    for part in PARTS:
        if path.endswith(part.ENDS):
            return part.is_atlas(path, data)
    if path.endswith((".tscn", ".tres")):
        # a file with no project has no place for its images
        if not harness_godot.project_of(path):
            return False
        return b'type="SpriteFrames"' in data and re.search(rb'"frames": \[ ?[^\] ]', data) is not None or harness_godot.has_sheet(path, data)
    if path.lower().endswith(".xml"):
        return b"<TextureAtlas" in data
    if path.lower().endswith(".plist"):
        return b"<key>frames</key>" in data
    if path.lower().endswith(".pct"):
        return data.startswith(b"PCT:")
    if b'"frames"' not in data or b'"meta"' not in data:
        return False
    try:
        root = json.loads(data.decode("utf-8-sig"))
        images = next(iter(pages_of(root)))[1]
        return bool(images) and all("frame" in each for _, each in images)
    except (ValueError, TypeError, KeyError, AttributeError):
        return False


def cmd_playable(args):
    """Each JSON, XML and PLIST atlas under the folder as an atlas that a game plays from."""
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
            ends = name.lower().endswith((".json", ".xml", ".plist", ".pct", ".tscn", ".tres")) or any(name.endswith(part.ENDS) for part in PARTS)
            if not ends or args.only not in name:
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

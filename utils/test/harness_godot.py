# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The tile maps of Godot as maps that a game plays, against the scene.

    reddo2d godot_maps <folder>    each scene of Godot 3 and 4 with tiles below the folder imported in its project

The check reads the scene and its tile sets in Python. It works out the place of each tile with the formulas of `map_to_local` and of
`update_dirty_quadrants`, and its pixels with the rule of the shader of Godot. The `.game.map` must have each tile at that place, up to one
move of the whole map. The box of the tile must have the same pixels, and the tile must have the same flags and times.

A layer that the import leaves out with a note does not go. The check counts those layers, and it prints them with `--notes`"""
import base64
import concurrent.futures
import math
import os
import re
import shutil
import struct
import subprocess

import harness_frames
import harness_playable
import harness_rpgmaker
import harness_spine

WORK = "_godot_maps"
CELLS = re.compile(rb"^(?:tile_data|tile_map_data|layer_\d+/tile_data) = ", re.M)
LABEL = re.compile(rb'(?ms)^(?:bbcode_)?text = .*?(?=^[\w/]+ = |^\[)')
TURNS = (0x1000, 0x2000, 0x4000)


def name_of(value):
    """The id of a resource. Godot 3 has a number there."""
    return str(int(value)) if isinstance(value, float) else str(value)


def pair(value, other):
    """The numbers of a vector, or `other` where there is none."""
    return tuple(value[1]) if value else other


def project_of(path):
    """The folder of the project of a scene, or None."""
    folder = os.path.dirname(os.path.abspath(path))
    while not os.path.exists(os.path.join(folder, "project.godot")):
        if os.path.dirname(folder) == folder:
            return None
        folder = os.path.dirname(folder)
    return folder


def cells_of(value, layered, long):
    """The cells of a layer: the place, the source, the place in the source, and the alternative with its turns."""
    kind, items = value
    if items and isinstance(items[0], str):
        data = base64.b64decode(items[0])
    elif "Byte" in kind:
        data = bytes(int(each) for each in items)
    else:
        data = b"".join(struct.pack("<I", int(each) & 0xFFFFFFFF) for each in items)
    if layered:
        cells = [struct.unpack_from("<hhHHHH", data, at) for at in range(2 if "Byte" in kind else 0, len(data) - 11, 12)]
        return [((x, y), source, (a, b), other) for x, y, source, a, b, other in cells]
    cells = []
    for at in range(0, len(data) - (11 if long else 7), 12 if long else 8):
        x, y, mixed = struct.unpack_from("<hhI", data, at)
        cells.append(((x, y), mixed & 0x1FFFFFFF, struct.unpack_from("<HH", data, at + 8) if long else (0, 0), (mixed >> 29) << 12))
    return cells


def middle(form, x, y):
    """The middle of a cell of Godot 4 in cells, as `map_to_local` has it."""
    shape, layout, axis = form
    if shape == 0:
        return x + 0.5, y + 0.5
    along, across = (x, y) if axis == 0 else (y, x)
    if layout < 2:
        place = [along + (0.5 if across % 2 != layout else 0.0), across]
    elif axis == 0:
        place = [[x + y / 2, y], [x / 2, y * 2 + x], [(x + y) / 2, y - x], [(x - y) / 2, y + x]][layout - 2]
    else:
        place = [[y / 2, x * 2 + y], [y + x / 2, x], [(y - x) / 2, x + y], [(y + x) / 2, x - y]][layout - 2]
    place[1] *= {1: 0.5, 2: 1.0, 3: 0.75}[shape]
    return (place[0] + 0.5, place[1] + 0.5) if axis == 0 else (place[1] + 0.5, place[0] + 0.5)


def has_sheet(path, data):
    """Whether a scene has a sprite with a grid of frames, whose image is in the project."""
    if not re.search(rb"^[hv]frames = ", data, re.M):
        return False
    project, sections = project_of(path), harness_playable.godot_sections(LABEL.sub(b"", data))
    files = {name_of(head["id"]): head["path"][6:] for name, head, _ in sections if name == "ext_resource"}
    images = [files.get(name_of(body["texture"][1][0]), "") for name, _, body in sections
              if name == "node" and ("hframes" in body or "vframes" in body) and isinstance(body.get("texture"), tuple) and body["texture"][0] == "ExtResource"]
    return bool(project and images) and all(os.path.isfile(os.path.join(project, image)) and image.endswith((".png", ".webp")) for image in images)


def joined(start, path):
    """The path of a node from another one, where the root of the scene is a point."""
    parts = [each for each in start.split("/") if each != "."]
    for each in path.split("/"):
        if each == "..":
            if not parts:
                return None
            parts.pop()
        elif each not in (".", ""):
            parts.append(each)
    return "/".join(parts) or "."


def frames_of(animation, number, old):
    """The frames of a track, each with its time in milliseconds, by the rules of `_interpolate` and of the cast to a whole number."""
    keys = animation["tracks/%d/keys" % number]
    times, values = keys["times"][1], keys["values"]
    length, loops = animation.get("length", 1.0), animation.get("loop") == "true" or animation.get("loop_mode") == 1.0
    holds = keys.get("update") == 1.0 or animation.get("tracks/%d/interp" % number) == 0.0 or len(times) == 1
    if not times or len(times) != len(values) or not holds and any(each != 1 for each in keys["transitions"][1]):
        return []
    found = []
    for at in range(max(1, int(length * 1000 + 0.5))):
        time = (at + 0.5) / 1000
        past = [(start, value) for start, value in zip(times, values) if start <= time]
        later = [(start, value) for start, value in zip(times, values) if start > time]
        one = past[-1] if past else (times[-1] - length, values[-1]) if loops else (times[0], values[0])
        other = later[0] if later else (times[0] + length, values[0]) if loops else one
        value = one[1]
        if not holds and other[0] > one[0]:
            value += (other[1] - one[1]) * (time - one[0]) / (other[0] - one[0])
            value = int(value) if old else int(value + 0.5)
        if found and found[-1][0] == value:
            found[-1][1] += 1
        else:
            found.append([value, 1])
    return found


def sheets_of(sections, files, cuts, size_of):
    """The sprites with a grid of frames, and their animations: the image, its size, and its regions as images of a JSON atlas."""
    old, sprites, pages = sections[0][1].get("format") in (1.0, 2.0), {}, {}
    subs = {name_of(head["id"]): body for name, head, body in sections if name == "sub_resource"}
    nodes = [("." if "parent" not in head else joined(head["parent"], head["name"]), head, body) for name, head, body in sections if name == "node"]
    for path, head, body in nodes:
        across, down, texture = int(body.get("hframes", 1)), int(body.get("vframes", 1)), body.get("texture")
        if across * down < 2 or not isinstance(texture, tuple) or texture[0] not in ("ExtResource", "SubResource"):
            continue
        key, base = str(texture[1][0]), None
        if texture[0] == "SubResource":
            if key not in cuts:
                continue
            base, key = pair(cuts[key]["region"], None), str(cuts[key]["atlas"][1][0])
        if key not in files:
            continue
        size = size_of(files[key])
        x, y, wide, tall = base or (0, 0) + tuple(size)
        if "true" in (body.get("region_enabled"), body.get("region")):
            own = pair(body.get("region_rect"), (0.0,) * 4)
            x, y, wide, tall = (base[0] if base else 0) + own[0], (base[1] if base else 0) + own[1], own[2], own[3]
        offset, half = pair(body.get("offset"), (0.0, 0.0)), 0.0 if body.get("centered") == "false" else 0.5
        name = head["name"] if all(head["name"] != each[0] for each in sprites.values()) else path
        frames = []
        for at in range(across * down):
            box = {"x": int(x + at % across * wide / across + 0.5), "y": int(y + at // across * tall / down + 0.5), "w": int(wide / across), "h": int(tall / down)}
            origin = {"x": (wide / across * half - offset[0]) / box["w"], "y": (tall / down * half - offset[1]) / box["h"]}
            frames.append({"frame": box, "pivot": origin})
        sprites[path] = (name, frames)
        page = pages.setdefault(files[key], (size, []))[1]
        page += [dict(frame, filename="%s_%02d.png" % (name, at)) for at, frame in enumerate(frames)]
        sprites[path] += (page,)
    for path, head, body in nodes:
        if head.get("type") != "AnimationPlayer":
            continue
        root = joined(path, pair(body.get("root_node"), ("..",))[0])
        players = [(name[6:], value) for name, value in body.items() if name.startswith("anims/")]
        libraries = [(name[10:], value) for name, value in body.items() if name.startswith("libraries/")] + list(body.get("libraries", {}).items())
        for name, value in libraries:
            library = subs.get(name_of(value[1][0]), {}) if value[0] == "SubResource" else {}
            inner = list(library.get("_data", {}).items()) + [(key[6:], each) for key, each in library.items() if key.startswith("_data/")]
            players += [((name + "/" if name else "") + key, each) for key, each in inner]
        for name, value in players:
            animation = subs.get(name_of(value[1][0]), {}) if value[0] == "SubResource" else {}
            for key, track in animation.items():
                if not re.match(r"tracks/\d+/path$", key) or not track[1][0].endswith(":frame") or track[1][0].count(":") != 1:
                    continue
                sprite = sprites.get(root and joined(root, track[1][0][:-6]))
                shown = [each for each in frames_of(animation, int(key.split("/")[1]), old)] if sprite else []
                for at, (frame, time) in enumerate(shown):
                    sprite[2].append(dict(sprite[1][int(frame)], filename="%s/%s_%02d.png" % (sprite[0], name, at), duration=time))
    return [(image, size, frames) for image, (size, frames) in pages.items()]


class Tiles:
    """The tile set of a layer."""

    def __init__(self, project, sections, reference, old, cell, centered):
        kind, (key,) = reference
        if kind == "ExtResource":
            path = next(head["path"] for name, head, _ in sections if name == "ext_resource" and name_of(head["id"]) == name_of(key))
            with open(os.path.join(project, path[6:]), "rb") as handle:
                sections = harness_playable.godot_sections(handle.read())
            self.body = next(body for name, _, body in sections if name == "resource")
        else:
            self.body = next(body for name, head, body in sections if name == "sub_resource" and name_of(head["id"]) == name_of(key))
        self.project, self.old, self.centered = project, old, centered
        self.files = {name_of(head["id"]): head["path"][6:] for name, head, _ in sections if name == "ext_resource"}
        self.subs = {name_of(head["id"]): body for name, head, body in sections if name == "sub_resource"}
        self.form = tuple(int(self.body.get(name, 0)) for name in ("tile_shape", "tile_layout", "tile_offset_axis"))
        self.cell = cell if old else pair(self.body.get("tile_size"), (16.0, 16.0))
        self.names = {int(name.split("/")[0][18:]): value for name, value in self.body.items() if re.match(r"custom_data_layer_\d+/name$", name)}

    def image(self, texture):
        """The path of the file of a texture, or None."""
        if not texture or texture[0] != "ExtResource":
            return None
        return os.path.join(self.project, self.files[name_of(texture[1][0])])

    def box(self, points, left, top, right, bottom):
        """Whether four points are the corners of a box that covers the place."""
        corners = set(zip(points[::2], points[1::2]))
        xs, ys = {x for x, _ in corners}, {y for _, y in corners}
        return (len(points) == 8 and len(corners) == 4 and len(xs) == len(ys) == 2 and
                min(xs) <= left and min(ys) <= top and max(xs) >= right and max(ys) >= bottom)

    def tile(self, source, place, other):
        """A tile, or None for one that does not draw. It has its image, the corners of its pictures, its size, and its place from the top left
        of its cell. Then it has its turns, its color, its times and its flags."""
        return self.tile_old(source, place, other) if self.old else self.tile_new(source, place, other)

    def tile_old(self, source, place, other):
        own = {name.split("/", 1)[1]: value for name, value in self.body.items() if name.startswith("%d/" % source)}
        image = self.image(own.get("texture"))
        if not image:
            return None
        x, y, wide, tall = pair(own.get("region"), (0.0, 0.0, 0.0, 0.0))
        if own.get("tile_mode", 0.0) > 0:
            size, gap = pair(own.get("autotile/tile_size"), (0.0, 0.0)), own.get("autotile/spacing", 0.0)
            x, y, (wide, tall) = x + place[0] * (size[0] + gap), y + place[1] * (size[1] + gap), size
        if not (wide and tall):
            wide, tall = harness_playable.image_size(image)
        turns = [bool(other & bit) for bit in TURNS]
        offset = list(pair(own.get("tex_offset"), (0.0, 0.0)))
        if turns[2]:
            offset.reverse()
        offset = [-each if turn else each for each, turn in zip(offset, turns)]
        if self.centered:
            shown = (tall, wide) if turns[2] else (wide, tall)
            offset = [offset[at] + self.cell[at] / 2 - shown[at] / 2 for at in range(2)]
        flags = set()
        for shape in own.get("shapes", []):
            if pair(shape.get("autotile_coord"), (0.0, 0.0)) != tuple(float(each) for each in place):
                continue
            flags.add("collision")
            if shape.get("one_way") == "true":
                flags.add("one_way")
            body = self.subs.get(name_of(shape["shape"][1][0]), {}) if isinstance(shape.get("shape"), tuple) else {}
            a, b, c, d, e, f = pair(shape.get("shape_transform"), (1.0, 0.0, 0.0, 1.0, 0.0, 0.0))
            points = pair(body.get("points"), ())
            if "extents" in body:
                w, h = pair(body["extents"], None)
                points = (-w, -h, w, -h, w, h, -w, h)
            if (a, b, c, d) == (1, 0, 0, 1) and self.box(points, -e, -f, self.cell[0] - e, self.cell[1] - f):
                flags.add("solid")
        return image, [(x, y)], (wide, tall), offset, turns, pair(own.get("modulate"), (1.0,) * 4), [1000], flags

    def tile_new(self, source, place, other):
        reference = self.body.get("sources/%d" % source)
        own = self.subs.get(name_of(reference[1][0]), {}) if reference else {}
        image = self.image(own.get("texture"))
        base, start = "%d:%d/" % place, "%d:%d/%d" % (place + (other & 0xFFF,))
        if not image or start not in own:
            return None
        region, margin, gap = (pair(own.get(name), size) for name, size in (("texture_region_size", (16.0, 16.0)), ("margins", (0.0, 0.0)), ("separation", (0.0, 0.0))))
        cells, apart = pair(own.get(base + "size_in_atlas"), (1.0, 1.0)), pair(own.get(base + "animation_separation"), (0.0, 0.0))
        count = 1 + max([int(name.split("/")[1][16:]) for name in own if name.startswith(base + "animation_frame_")] or [0])
        columns, corners = int(own.get(base + "animation_columns", 0)), []
        for frame in range(count):
            step = (frame % columns, frame // columns) if columns else (frame, 0)
            corners.append(tuple(margin[at] + (place[at] + (cells[at] + apart[at]) * step[at]) * (region[at] + gap[at]) for at in range(2)))
        size = tuple(region[at] * cells[at] + gap[at] * (cells[at] - 1) for at in range(2))
        turns = [bool(other & bit) != (own.get(start + "/" + name) == "true") for bit, name in zip(TURNS, ("flip_h", "flip_v", "transpose"))]
        origin, shown = pair(own.get(start + "/texture_origin"), (0.0, 0.0)), size[::-1] if turns[2] else size
        offset = [self.cell[at] / 2 - shown[at] / 2 - origin[at] for at in range(2)]
        speed, total, times = own.get(base + "animation_speed", 1.0), 0.0, []
        for frame in range(count):
            before, total = math.floor(total * 1000 / speed + 0.5), total + own.get(base + "animation_frame_%d/duration" % frame, 1.0)
            times.append(math.floor(total * 1000 / speed + 0.5) - before)
        flags = {self.names[at] for at in self.names if own.get("%s/custom_data_%d" % (start, at)) == "true"}
        shapes = [value for name, value in own.items() if re.match(re.escape(start) + r"/physics_layer_\d+/polygon_\d+/points$", name)]
        flags |= {"collision"} if shapes else set()
        flags |= {"one_way"} if any(re.match(re.escape(start) + r"/physics_layer_\d+/polygon_\d+/one_way$", name) and value == "true" for name, value in own.items()) else set()
        half = self.cell[0] / 2, self.cell[1] / 2
        flags |= {"solid"} if any(self.box(value[1], -half[0], -half[1], half[0], half[1]) for value in shapes) else set()
        return image, corners, size, offset, turns, pair(own.get(start + "/modulate"), (1.0,) * 4), times, flags


def layers_of(source, project):
    """The layers of a scene in the order of the draw: the name, the place and the scale, the tile set and the cells."""
    with open(source, "rb") as handle:
        # the text of a label can hold a quote of its own, and no label has a tile
        sections = harness_playable.godot_sections(LABEL.sub(b"", handle.read()))
    old = sections[0][1].get("format") == 2.0
    nodes, found, sets = {}, [], {}
    for name, head, body in sections:
        if name != "node":
            continue
        path = head["name"] if head.get("parent") == "." else head.get("parent", "") + "/" + head["name"] if "parent" in head else "."
        above = nodes.get(head.get("parent"), ((0.0, 0.0), (1.0, 1.0), 0.0, True)) if path != "." else ((0.0, 0.0), (1.0, 1.0), 0.0, True)
        at, scale = pair(body.get("position"), (0.0, 0.0)), pair(body.get("scale"), (1.0, 1.0))
        own = (tuple(above[0][i] + above[1][i] * at[i] for i in range(2)), tuple(above[1][i] * scale[i] for i in range(2)),
               above[2] + body.get("z_index", 0.0), above[3] and body.get("visible") != "false" and body.get("enabled") != "false")
        nodes[path] = own
        datas = [(head["name"], own, body[key], key != "tile_data") for key in ("tile_data", "tile_map_data") if key in body]
        for at in range(64):
            if "layer_%d/tile_data" % at in body:
                more = body.get("layer_%d/z_index" % at, 0.0), body.get("layer_%d/enabled" % at) != "false"
                datas.append((body.get("layer_%d/name" % at) or head["name"], own[:2] + (own[2] + more[0], own[3] and more[1]), body["layer_%d/tile_data" % at], True))
        for label, where, data, layered in datas:
            if not isinstance(body.get("tile_set"), tuple) or not data[1]:
                found.append((label, where, None, []))
                continue
            cell = pair(body.get("cell_size"), (64.0, 64.0))
            centered = body.get("centered_textures") == "true"
            key = repr((body["tile_set"], cell if old else None, centered))
            if key not in sets:
                sets[key] = Tiles(project, sections, body["tile_set"], old, cell, centered)
            tiles = sets[key]
            grid = (int(body.get("mode", 0)), int(body.get("cell_half_offset", 2)))
            found.append((label, where, (tiles, grid), cells_of(data, layered, body.get("format", 0.0) >= 1)))
    return sorted(found, key=lambda layer: layer[1][2])


def corner(tiles, grid, x, y):
    """The top left of the box of a cell in pixels of the layer."""
    wide, tall = tiles.cell
    if not tiles.old:
        at = middle(tiles.form, x, y)
        return (at[0] - 0.5) * wide, (at[1] - 0.5) * tall
    if grid[0] == 1:
        return (x - y) * wide / 2, (x + y) * tall / 2
    move = {0: (0.5, 0), 1: (0, 0.5), 2: (0, 0), 3: (-0.5, 0), 4: (0, -0.5)}[grid[1]]
    return (x + move[0] * (abs(y) & 1)) * wide, (y + move[1] * (abs(x) & 1)) * tall


def map_of(path):
    """The head of a `.game.map`, its tileset, and its layers with the place and the tile of each cell."""
    with open(path, encoding="utf-8") as handle:
        text = handle.read()
    head = dict(re.findall(r" (\w+) (\S+)", text.split("\n", 1)[0][3:]))
    tileset = dict(re.findall(r" (\w+) (\d+)", re.search(r"  tileset ([^\n]*)", text).group(0)))
    offset = re.search(r"    tileoffset x (\S+) y (\S+)\n", text)
    tileset["offset"] = tuple(float(each) for each in offset.groups()) if offset else (0.0, 0.0)
    wide, tall = int(head["tilewidth"]), int(head["tileheight"])
    layers, shapes = [], {}
    for line, rows in re.findall(r"  layer ([^\n]*) :\n    data encoding csv :\n(.*?)    end\n", text, re.S):
        move = [float((re.search(r" %s (\S+)" % name, line) or [0, 0])[1]) for name in ("offsetx", "offsety")]
        cells = {}
        for y, row in enumerate(rows.splitlines()):
            for x, number in enumerate(row.split()):
                if number == "0":
                    continue
                if head["orientation"] == "orthogonal":
                    at = x * wide, y * tall
                elif head["orientation"] == "isometric":
                    at = (x - y) * wide / 2, (x + y) * tall / 2
                else:
                    # the lines of Tiled are whole pixels apart, and the check takes the way that the side stands for
                    line_at, size = (y, tall) if head["staggeraxis"] == "y" else (x, wide)
                    pitch = size if int(head["hexsidelength"]) == size else size * 0.75
                    half = 0.5 if (line_at % 2 == 1) == (head["staggerindex"] == "odd") else 0.0
                    at = ((x + half) * wide, y * pitch) if head["staggeraxis"] == "y" else (x * pitch, (y + half) * tall)
                cells[(at[0] + move[0], at[1] + move[1])] = int(number) - 1
        layers.append((re.search(r'name "([^"]*)"', line).group(1), " visible 0" not in line, cells))
    for number, body in re.findall(r"    tile id (\d+) :\n(.*?)\n    end\n", text, re.S):
        shapes[int(number)] = (set(re.findall(r'property name "([^"]*)" type bool value true', body)), [(int(tile), int(time)) for tile, time in re.findall(r"frame tileid (\d+) duration (\d+)", body)])
    return head, tileset, layers, shapes


def pixels_fault(tile, scale, box, slot, page, tileset, frame):
    """The first pixel of the box of a tile that is not that of Godot, or an empty text."""
    image, corners, size, offset, turns, color, _, _ = tile
    rows, width, height = harness_rpgmaker.picture(image)
    wide, tall, columns = int(tileset["tilewidth"]), int(tileset["tileheight"]), int(tileset["columns"])
    left, top = slot % columns * wide, slot // columns * tall
    shown = size[::-1] if turns[2] else size
    for y in range(tall):
        own = page[0][top + y][left * 4:(left + wide) * 4]
        v = (y + 0.5 + box[1] - offset[1] * scale[1]) / (shown[1] * scale[1])
        for x in range(wide):
            u = (x + 0.5 + box[0] - offset[0] * scale[0]) / (shown[0] * scale[0])
            wanted = (0, 0, 0, 0)
            if 0 <= u < 1 and 0 <= v < 1:
                a, b = 1 - u if turns[0] else u, 1 - v if turns[1] else v
                a, b = (b, a) if turns[2] else (a, b)
                at = int(corners[frame][0] + min(int(a * size[0]), size[0] - 1)), int(corners[frame][1] + min(int(b * size[1]), size[1] - 1))
                if 0 <= at[0] < width and 0 <= at[1] < height:
                    wanted = tuple(min(255, each * share) for each, share in zip(rows[at[1]][at[0] * 4:at[0] * 4 + 4], color))
            found = own[x * 4:x * 4 + 4]
            if (wanted[3] >= 0.5 or found[3]) and any(abs(one - other) > 1 for one, other in zip(wanted, found)):
                return "the pixel %d, %d is %s and not %s" % (x, y, tuple(found), wanted)
    return ""


def fault_of(source, project, stem, left_out):
    """The first fault of a map, and the counts of its layers, its cells and its tiles."""
    head, tileset, layers, shapes = map_of(stem + ".game.map")
    page = harness_rpgmaker.picture(stem + ".game.png")
    wanted, out = [], list(left_out)
    for layer in layers_of(source, project):
        if layer[0] in out:
            out.remove(layer[0])
        elif layer[3]:
            wanted.append(layer)
    if [layer[0] for layer in layers] != [layer[0] for layer in wanted]:
        return "the layers are %s and not %s" % ([layer[0] for layer in layers], [layer[0] for layer in wanted]), (0, 0, 0)
    move, known, count = None, {}, 0
    for (name, shows, cells), (_, where, (tiles, grid), own) in zip(layers, wanted):
        if shows != where[3]:
            return "the layer %s shows: %s" % (name, shows), (0, 0, 0)
        drawn = {}
        for (x, y), kind, place, other in own:
            key = id(tiles), where[1], kind, place, other
            if key not in known:
                known[key] = [tiles.tile(kind, place, other), None]
            if known[key][0]:
                at = corner(tiles, grid, x, y)
                drawn[tuple(where[0][i] + at[i] * where[1][i] for i in range(2))] = key
        if len(drawn) != len(cells):
            return "the layer %s has %d tiles and not %d" % (name, len(cells), len(drawn)), (0, 0, 0)
        if not drawn:
            continue
        # the first tile by its place gives the one move of the map
        order, mine = sorted(drawn), sorted(cells)
        move = move or tuple(mine[0][i] - order[0][i] for i in range(2))
        near = {(round(at[0] * 4), round(at[1] * 4)): tile for at, tile in cells.items()}
        for at, key in drawn.items():
            slot = near.get((round((at[0] + move[0]) * 4), round((at[1] + move[1]) * 4)))
            if slot is None:
                return "the layer %s has no tile at %s for %s" % (name, at, key[2:]), (0, 0, 0)
            count += 1
            if known[key][1] is None:
                tile, scale = known[key][0], where[1]
                box = tileset["offset"][0], tileset["offset"][1] + int(head["tileheight"]) - int(tileset["tileheight"])
                flags, frames = shapes.get(slot, (set(), []))
                expected = set(tile[7])
                if "one_way" in expected or head["orientation"] != "orthogonal":
                    expected.discard("solid")
                if flags != expected:
                    return "the tile %s has the flags %s and not %s" % (key[2:], sorted(flags), sorted(expected)), (0, 0, 0)
                if len(tile[6]) > 1 and frames != [(slot + frame, time) for frame, time in enumerate(tile[6])]:
                    return "the tile %s has the pictures %s and not %s" % (key[2:], frames, tile[6]), (0, 0, 0)
                for frame in range(len(tile[6]) if tile[0].endswith(".png") else 0):
                    fault = pixels_fault(tile, scale, box, slot + frame, page, tileset, frame)
                    if fault:
                        return "the tile %s: %s" % (key[2:], fault), (0, 0, 0)
                known[key][1] = slot
            if known[key][1] != slot:
                return "the tile %s has two boxes" % (key[2:],), (0, 0, 0)
    return "", (len(layers), count, sum(each[1] is not None for each in known.values()))


def played(job):
    """A scene imported in a copy of the text files and the images of its project: its name, its fault, its counts and its notes."""
    reddo, folder, source, work = job
    name, notes = os.path.relpath(source, folder).replace("\\", "/"), []
    try:
        project = project_of(source)
        shutil.copytree(project, work, ignore=lambda base, names: [each for each in names if each.startswith(".") or os.path.isfile(os.path.join(base, each)) and not each.endswith((".png", ".webp", ".jpg", ".tres", "project.godot"))])
        copy = os.path.join(work, os.path.relpath(source, project))
        os.makedirs(os.path.dirname(copy), exist_ok=True)
        shutil.copyfile(source, copy)
        done = subprocess.run([reddo, "import", copy], stdin=subprocess.DEVNULL, capture_output=True, encoding="utf-8", errors="replace", timeout=harness_spine.SECONDS)
        notes = re.findall(r"note: (.*)", done.stdout + done.stderr)
        if done.returncode != 0:
            raise ValueError((done.stdout + done.stderr).strip()[-300:].replace("\n", " | "))
        stem = os.path.splitext(copy)[0]
        out = re.findall(r"note: the layer (.*?) has [^\n]*not in the map", done.stdout + done.stderr)
        if not os.path.exists(stem + ".game.map"):
            seen = [layer[0] for layer in layers_of(source, project) if layer[2] and any(layer[2][0].tile(*cell[1:]) for cell in layer[3])]
            return name, "there is no map and no note" if seen and not notes else "", (0, 0, 0), notes
        fault, counts = fault_of(source, project, stem, out)
        if not fault:
            shutil.rmtree(work, ignore_errors=True)
        return name, fault, counts, notes
    except (ValueError, TypeError, KeyError, OSError, IndexError, AttributeError, StopIteration, struct.error, subprocess.SubprocessError) as fault:
        return name, "%s: %s" % (type(fault).__name__, fault), (0, 0, 0), notes


def cmd_godot_maps(args):
    """Each scene of Godot with tiles below the folder as a map that a game plays."""
    reddo = harness_spine.program()
    if not reddo:
        print("godot_maps: no reddo is built")
        return 1
    folder = os.path.abspath(args.folder)
    work = os.path.join(folder, WORK)
    shutil.rmtree(work, ignore_errors=True)
    jobs = []
    for base, folders, names in os.walk(folder):
        folders[:] = sorted(each for each in folders if each != ".git" and not each.startswith("_"))
        for name in sorted(names):
            path = os.path.join(base, name)
            if name.endswith(".tscn") and args.only in path.replace("\\", "/") and project_of(path):
                with open(path, "rb") as handle:
                    data = handle.read()
                # the scenes of Godot 2 have the format 1
                if CELLS.search(data) and not re.match(rb"\[gd_scene[^\]]*format=1[ \]]", data):
                    jobs.append((reddo, folder, path, os.path.join(work, "%04d" % len(jobs))))
    with concurrent.futures.ProcessPoolExecutor(max_workers=harness_spine.JOBS) as pool:
        results = list(pool.map(played, jobs))
    faults = [each for each in results if each[1]]
    for name, fault, _, _ in faults[:args.most]:
        print("%s: %s" % (name, fault[:500]))
    if args.notes:
        for name, _, _, notes in results:
            for note in notes:
                print("%s: %s" % (name, note))
    maps = [each for each in results if each[2][0]]
    print("godot_maps: %d of %d scenes have each tile of their layers, with %d layers, %d cells and %d tiles. %d scenes have no map, and %d layers are not in a map" % (
        (len(results) - len(faults), len(results)) + tuple(sum(each[2][at] for each in results) for at in range(3)) +
        (len(results) - len(faults) - len(maps), sum("not in the map" in note for each in results for note in each[3]))))
    return 1 if faults else 0

# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""harness.py reddo2d armature <folder>: each skeleton of DragonBones under a folder as a skeleton of reddo, pose by pose.

reddo imports each file. The check armature_convert_test then writes the pose of each skeleton at 10 times of each
animation. This call works out the same poses from the JSON of DragonBones by itself. It has the rules of the runtime for
the tweens, the inherit of each bone, the IK, the meshes with their weights, and the deforms. Then it compares each vertex
and each color of what a slot shows.

A file goes one time where it has copies. The greatest distance of each skeleton goes into
build/harness/out/armature.txt, and the call prints those past the bound."""

import hashlib
import json
import math
import os
import shutil
import subprocess
import concurrent.futures

import harness_spine

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
WORK = os.path.join(ROOT, "build", "harness", "armature")
CHECK = os.path.join(ROOT, "build", "reddo2d_test")
# The parts of an animation that the check poses, and the most distance of a vertex in the units of the skeleton. Most of
# the distance comes from the IK. It takes the turn of a leg from an arc cosine of a float, which is coarse for a straight
# leg
PARTS = 10
APART = 0.1
QUARTER = math.pi * 0.25


def wrapped(turn):
    """A turn in radians between a half turn on each side."""
    return (turn + math.pi) % (2 * math.pi) - math.pi


def truth(value, other=True):
    return other if value is None else value not in (False, 0, "false", "0", "")


class Transform:
    """The values of a bone: its place, its turn and its skew in radians, and its scales."""

    def __init__(self, raw=None, scale=1.0):
        raw = raw or {}
        self.x, self.y = raw.get("x", 0.0), raw.get("y", 0.0)
        self.turn = wrapped(math.radians(raw.get("skY", 0.0)))
        self.skew = wrapped(math.radians(raw.get("skX", 0.0))) - self.turn
        self.sx, self.sy = raw.get("scX", scale), raw.get("scY", scale)

    def matrix(self):
        across, down = self.turn, self.turn + self.skew
        return [math.cos(across) * self.sx, math.sin(across) * self.sx, -math.sin(down) * self.sy, math.cos(down) * self.sy, self.x, self.y]

    def of(self, m):
        """The values of a matrix, as the runtime takes them."""
        before_x, before_y = self.sx, self.sy
        self.x, self.y = m[4], m[5]
        self.turn = math.atan(m[1] / m[0]) if m[0] else math.copysign(math.pi / 2, m[1])
        lean = math.atan(-m[2] / m[3]) if m[3] else math.copysign(math.pi / 2, -m[2])
        self.sx = m[0] / math.cos(self.turn) if -QUARTER < self.turn < QUARTER else m[1] / math.sin(self.turn)
        self.sy = m[3] / math.cos(lean) if -QUARTER < lean < QUARTER else -m[2] / math.sin(lean)
        if before_x >= 0.0 > self.sx:
            self.sx, self.turn = -self.sx, self.turn - math.pi
        if before_y >= 0.0 > self.sy:
            self.sy, lean = -self.sy, lean - math.pi
        self.skew = lean - self.turn


def product(m, n):
    """The matrix `m` inside the matrix `n`."""
    return [m[0] * n[0] + m[1] * n[2], m[0] * n[1] + m[1] * n[3], m[2] * n[0] + m[3] * n[2], m[2] * n[1] + m[3] * n[3],
            m[4] * n[0] + m[5] * n[2] + n[4], m[4] * n[1] + m[5] * n[3] + n[5]]


def moved(m, x, y, change=False):
    return (m[0] * x + m[2] * y + (0 if change else m[4]), m[1] * x + m[3] * y + (0 if change else m[5]))


def inverse(m):
    area = m[0] * m[3] - m[1] * m[2]
    a, b, c, d = m[3] / area, -m[1] / area, -m[2] / area, m[0] / area
    return [a, b, c, d, -(a * m[4] + c * m[5]), -(b * m[4] + d * m[5])]


def bezier_at(x1, y1, x2, y2, x3, y3, x4, y4, t):
    """The y of a curve where its x is `t`."""
    low, high = 0.0, 1.0
    for _ in range(40):
        s = (low + high) / 2
        x = (1 - s) ** 3 * x1 + 3 * (1 - s) ** 2 * s * x2 + 3 * (1 - s) * s * s * x3 + s ** 3 * x4
        low, high = (s, high) if x < t else (low, s)
    s = (low + high) / 2
    return (1 - s) ** 3 * y1 + 3 * (1 - s) ** 2 * s * y2 + 3 * (1 - s) * s * s * y3 + s ** 3 * y4


def tweened(frame, p):
    """The way at the part `p` of the time of a frame, None for a frame with no tween."""
    curve = frame.get("curve")
    if curve:
        points = [0.0, 0.0] + curve + [1.0, 1.0] if len(curve) % 3 == 1 else curve
        at = 0
        while at + 8 < len(points) and points[at + 6] < p:
            at += 6
        return bezier_at(*points[at:at + 8], p)
    ease = frame.get("tweenEasing")
    if ease is None or ease == "NaN" or ease == -2:
        return None
    if ease == 0:
        return p
    value, strength = (p * p, -ease) if ease < 0 else (1 - (1 - p) ** 2, ease) if ease <= 1 else (0.5 * (1 - math.cos(p * math.pi)), ease - 1)
    return (value - p) * strength + p


class Lane:
    """The frames of a timeline: the first frame of each, its values, and the frame itself."""

    def __init__(self, frames, read, length):
        self.keys, start = [], 0
        for frame in frames:
            if start > length:
                break
            self.keys.append((start, read(frame), frame))
            start += max(frame.get("duration", 1), 1)

    def place(self, f):
        """The place of the frame that shows at the frame `f`."""
        return max(i for i, key in enumerate(self.keys) if key[0] <= f)

    def at(self, f, length, loops, turns=False):
        """The values at the frame `f`."""
        place = self.place(f)
        start, value, frame = self.keys[place]
        last = place == len(self.keys) - 1
        if len(self.keys) == 1 or (last and not loops):
            return value
        stop, to = (length, self.keys[0][1]) if last else self.keys[place + 1][:2]
        way = tweened(frame, (f - start) / (stop - start)) if stop > start else None
        if way is None:
            return value
        change = [b - a for a, b in zip(value, to)]
        change = [wrapped(each) for each in change] if turns and last else change
        return [a + each * way for a, each in zip(value, change)]


def turned(frames, value, rounds):
    """The turn of each frame, each one after the frame before it."""
    out, before, left = [], None, 0
    for frame in frames:
        turn = value(frame)
        if before is not None:
            if left == 0:
                turn = before + wrapped(turn - before)
            else:
                if turn >= before if left > 0 else turn <= before:
                    left += -1 if left > 0 else 1
                turn += 2 * math.pi * left
        left, before = frame.get(rounds, 0), turn
        out.append(turn)
    return out


COLOR = ("rM", "gM", "bM", "aM")


class Armature:
    """An armature of DragonBones with the pose of its runtime."""

    def __init__(self, armature, rate, sizes):
        self.raw, self.rate, self.sizes = armature, armature.get("frameRate") or rate or 24, sizes
        self.bones = armature.get("bone", [])
        self.names = {bone["name"]: at for at, bone in enumerate(self.bones)}
        self.slots = sorted(enumerate(armature.get("slot", [])), key=lambda each: each[1].get("zIndex", 0) * 1000 + each[0])
        skins = armature.get("skin", [])
        own = [skin for skin in skins if skin.get("name", "") in ("", "default")]
        self.skin = (own or skins or [{}])[0]
        self.shown = {slot["name"]: slot.get("display", []) for slot in self.skin.get("slot", [])}

    def bone_lanes(self, animation, name, length):
        """The lanes of a bone: its place, its turn with its skew, and its scale."""
        raw = next((each for each in animation.get("bone", []) if each["name"] == name), {})
        typed = {each["type"]: each["frame"] for each in animation.get("timeline", []) if each.get("name") == name and each.get("frame")}
        lanes = {}
        if raw.get("frame"):
            frames = raw["frame"]
            poses = [Transform(frame.get("transform")) for frame in frames]
            turns = turned(frames, lambda frame: Transform(frame.get("transform")).turn, "tweenRotate")
            place = {id(frame): at for at, frame in enumerate(frames)}
            lanes["place"] = Lane(frames, lambda frame: [poses[place[id(frame)]].x, poses[place[id(frame)]].y], length)
            lanes["turn"] = Lane(frames, lambda frame: [turns[place[id(frame)]], poses[place[id(frame)]].skew], length)
            lanes["scale"] = Lane(frames, lambda frame: [poses[place[id(frame)]].sx, poses[place[id(frame)]].sy], length)
            return lanes
        if raw.get("translateFrame") or 11 in typed:
            lanes["place"] = Lane(raw.get("translateFrame") or typed[11], lambda frame: [frame.get("x", 0.0), frame.get("y", 0.0)], length)
        if raw.get("rotateFrame"):
            frames = raw["rotateFrame"]
            turns = turned(frames, lambda frame: math.radians(frame.get("rotate", 0.0)), "clockwise")
            place = {id(frame): at for at, frame in enumerate(frames)}
            lanes["turn"] = Lane(frames, lambda frame: [turns[place[id(frame)]], math.radians(frame.get("skew", 0.0))], length)
        elif 12 in typed:
            lanes["turn"] = Lane(typed[12], lambda frame: [math.radians(frame.get("x", 0.0)), math.radians(frame.get("y", 0.0))], length)
        if raw.get("scaleFrame") or 13 in typed:
            lanes["scale"] = Lane(raw.get("scaleFrame") or typed[13], lambda frame: [frame.get("x", 1.0), frame.get("y", 1.0)], length)
        return lanes

    def bone_matrix(self, at, local, world, values):
        """The matrix of the bone `at` in the space of the armature, and its values there."""
        bone, own = self.bones[at], local[at]
        parent = self.names.get(bone.get("parent"))
        made = Transform()
        made.__dict__.update(own.__dict__)
        if parent is None:
            return made.matrix(), made
        above, seen = world[parent], values[parent]
        if truth(bone.get("inheritScale")):
            if not truth(bone.get("inheritRotation")):
                made.turn -= seen.turn
            matrix = product(made.matrix(), above)
            made.of(matrix)
            return matrix, made
        made.x, made.y = moved(above, own.x, own.y)
        if truth(bone.get("inheritRotation")):
            turn = made.turn + seen.turn + (math.pi if seen.sx < 0 else 0.0)
            if above[0] * above[3] - above[1] * above[2] < 0:
                turn -= made.turn * 2
                made.skew += math.pi
            made.turn = turn
        return made.matrix(), made

    def solved(self, ik, world, values, at):
        """The IK on its root, and on the bone under it where it has two."""
        goal, own = values[self.names[ik["target"]]], values[at]
        weight, bend = ik.get("weight", 1.0), truth(ik.get("bendPositive"))
        if not ik.get("chain", 0) or not self.bones[self.names[ik["bone"]]].get("parent"):
            turn = math.atan2(goal.y - own.y, goal.x - own.x) + (math.pi if own.sx < 0 else 0)
            own.turn += wrapped(turn - own.turn) * weight
            world[at] = own.matrix()
            return
        tip = self.names[ik["bone"]]
        low, matrix = values[tip], world[tip]
        length = self.bones[tip].get("length", 0)
        reach = math.hypot(matrix[0] * length, matrix[1] * length)
        dx, dy = low.x - own.x, low.y - own.y
        upper = math.hypot(dx, dy)
        turn, turn_own, first = low.turn, own.turn, math.atan2(dy, dx)
        dx, dy = goal.x - own.x, goal.y - own.y
        far = math.hypot(dx, dy)
        if reach + upper <= far or far + reach <= upper or far + upper <= reach:
            angle = math.atan2(dy, dx)
            if reach + upper > far and upper < reach:
                angle += math.pi
        else:
            h = (upper ** 2 - reach ** 2 + far ** 2) / (2 * far ** 2)
            r = math.sqrt(max(upper ** 2 - h * h * far ** 2, 0)) / far
            above = self.names.get(self.bones[at].get("parent"))
            mirrored = above is not None and world[above][0] * world[above][3] - world[above][1] * world[above][2] < 0
            side = -1 if mirrored != bend else 1
            angle = math.atan2(dy * h + side * dx * r, dx * h - side * dy * r)
        change = wrapped(angle - first)
        own.turn = turn_own + change * weight
        world[at] = own.matrix()
        now = first + change * weight
        low.x, low.y = own.x + math.cos(now) * upper, own.y + math.sin(now) * upper
        second = math.atan2(goal.y - low.y, goal.x - low.x) + (math.pi if low.sx < 0 else 0)
        low.turn = own.turn + turn - turn_own + wrapped(second - change - turn) * weight
        world[tip] = low.matrix()

    def bones_at(self, lanes, f, length, loops):
        """The matrix of each bone at the frame `f`."""
        local = []
        for bone in self.bones:
            own, moves = Transform(bone.get("transform")), lanes[bone["name"]]
            x, y = moves["place"].at(f, length, loops) if "place" in moves else (0, 0)
            turn, skew = moves["turn"].at(f, length, loops, True) if "turn" in moves else (0, 0)
            sx, sy = moves["scale"].at(f, length, loops) if "scale" in moves else (1, 1)
            own.x, own.y, own.turn, own.skew, own.sx, own.sy = own.x + x, own.y + y, own.turn + turn, own.skew + skew, own.sx * sx, own.sy * sy
            local.append(own)
        roots = {}
        for ik in self.raw.get("ik", []):
            bone = self.names[ik["bone"]]
            above = self.names.get(self.bones[bone].get("parent"))
            roots.setdefault(above if ik.get("chain", 0) and above is not None else bone, []).append(ik)
        world, values, held = {}, {}, set()
        waiting = list(range(len(self.bones)))
        while waiting:
            at = waiting.pop(0)
            parent = self.names.get(self.bones[at].get("parent"))
            if (parent is not None and parent not in world) or any(self.names[ik["target"]] not in world for ik in roots.get(at, [])):
                waiting.append(at)
                continue
            if at not in held:
                world[at], values[at] = self.bone_matrix(at, local, world, values)
            for ik in roots.get(at, []):
                tip = self.names[ik["bone"]]
                if tip != at:
                    world[tip], values[tip] = self.bone_matrix(tip, local, world, values)
                    held.add(tip)
                self.solved(ik, world, values, at)
        return world

    def places(self, slot, display, world, deform):
        """The vertices of a display in the space of the armature, None for one with no vertices."""
        bone = world[self.names[slot["parent"]]]
        own = Transform(display.get("transform")).matrix()
        kind = display.get("type", "image")
        if kind == "image":
            size = self.sizes.get(display.get("path") or display.get("name"))
            if size is None:
                return None
            pivot = display.get("pivot")
            across, down = (pivot.get("x", 0), pivot.get("y", 0)) if pivot is not None else (0.5, 0.5)
            corners = [((x - across) * size[0], (y - down) * size[1]) for x, y in ((0, 0), (1, 0), (1, 1), (0, 1))]
            return [moved(bone, *moved(own, *corner)) for corner in corners]
        if kind == "boundingBox" and display.get("subType") == "polygon":
            raw = display["vertices"]
            return [moved(bone, *moved(own, raw[at], raw[at + 1])) for at in range(0, len(raw), 2)]
        if kind != "mesh" or "vertices" not in display:
            return None
        raw = [value + (deform[at] if deform else 0) for at, value in enumerate(display["vertices"])]
        if "weights" not in display:
            return [moved(bone, *moved(own, raw[at], raw[at + 1])) for at in range(0, len(raw), 2)]
        poses = {display["bonePose"][at]: inverse(display["bonePose"][at + 1:at + 7]) for at in range(0, len(display["bonePose"]), 7)}
        weights, at, out = display["weights"], 0, []
        for vertex in range(0, len(raw), 2):
            place, x, y = moved(display["slotPose"], raw[vertex], raw[vertex + 1]), 0.0, 0.0
            for each in range(weights[at]):
                index, weight = weights[at + 1 + 2 * each], weights[at + 2 + 2 * each]
                one = moved(world[index], *moved(poses[index], *place))
                x, y = x + one[0] * weight, y + one[1] * weight
            at += 1 + 2 * weights[at]
            out.append((x, y))
        return out

    def slot_lanes(self, animation, name, length):
        """The displays and the colors of a slot."""
        raw = next((each for each in animation.get("slot", []) if each["name"] == name), {})
        typed = {each["type"]: each["frame"] for each in animation.get("timeline", []) if each.get("name") == name and each.get("frame")}
        shows = raw.get("displayFrame") or raw.get("frame") or typed.get(20)
        colors = raw.get("colorFrame") or raw.get("frame") or typed.get(21)

        def color(frame):
            value = frame.get("value") if isinstance(frame.get("value"), dict) else frame.get("color") or {}
            return [value.get(part, 100) / 100 for part in COLOR]

        return (Lane(shows, lambda frame: [frame.get("value", frame.get("displayIndex", 0))], length) if shows else None,
                Lane(colors, color, length) if colors else None)

    def deform_lanes(self, animation, length):
        """The changes of the vertices of each mesh, by its slot and its name."""
        lanes = {}
        lists = [(each.get("slot"), each) for each in animation.get("ffd", [])]
        lists += [(None, each) for each in animation.get("timeline", []) if each["type"] == 22]
        for slot, each in lists:
            for name, displays in self.shown.items():
                for display in displays:
                    if display and display.get("name") == each["name"] and slot in (None, name) and "vertices" in display and (name, each["name"]) not in lanes:
                        count = len(display["vertices"])

                        def read(frame, count=count):
                            given = frame.get("vertices", frame.get("value")) or []
                            offset = frame.get("offset", 0)
                            return ([0.0] * offset + given + [0.0] * count)[:count]

                        lanes[(name, each["name"])] = Lane(each["frame"], read, length)
        return lanes

    def poses(self, animation):
        """The slots at each part of an animation: the color and the vertices of each, None for one that shows nothing."""
        length, loops = animation.get("duration", 0), animation.get("playTimes", 1) == 0
        bones = {bone["name"]: self.bone_lanes(animation, bone["name"], length) for bone in self.bones}
        slots = {slot["name"]: self.slot_lanes(animation, slot["name"], length) for _, slot in self.slots}
        deforms = self.deform_lanes(animation, length)
        for part in range(PARTS):
            f = length * (part + 0.3) / PARTS
            world = self.bones_at(bones, f, length, loops)
            row = []
            for _, slot in self.slots:
                shows, colors = slots[slot["name"]]
                place = shows.keys[shows.place(f)][1][0] if shows else slot.get("displayIndex", 0)
                displays = self.shown.get(slot["name"], [])
                display = displays[place] if 0 <= place < len(displays) else None
                setup = slot.get("color", {})
                color = list(colors.at(f, length, loops) if colors else [setup.get(name, 100) / 100 for name in COLOR])
                color[3] *= slot.get("alpha", 1.0)
                lane = deforms.get((slot["name"], display.get("name"))) if display else None
                row.append((color, self.places(slot, display, world, lane.at(f, length, loops) if lane else None)) if display else None)
            yield row


def sizes_of(path):
    """The size of each image of the texture atlas beside a skeleton."""
    atlas = path[:-len("_ske.json")] + "_tex.json"
    if not os.path.isfile(atlas):
        return {}
    with open(atlas, encoding="utf-8-sig") as handle:
        regions = json.load(handle)["SubTexture"]
    return {each["name"]: (each["frameWidth"], each["frameHeight"]) if each.get("frameWidth", 0) > 0 else (each["width"], each["height"]) for each in regions}


def compared(source, skeleton, armature, rate):
    """The greatest distance of a vertex between the two poses, where it is, and the count of the vertices."""
    with open(skeleton + ".pose", encoding="utf-8") as handle:
        lines = handle.read().split("\n")
    made, at, worst, count = Armature(armature, rate, sizes_of(source)), 0, (0.0, ""), 0
    for animation in armature.get("animation", []):
        words = lines[at].split(" ", 2)
        name = animation.get("name") or "default"
        want = animation.get("duration", 0) / made.rate
        if words[0] != "animation" or words[2] != name or abs(float(words[1]) - want) > 1e-4:
            raise ValueError("animation %s of %g s is %s" % (name, want, lines[at]))
        at += 1
        for part, row in enumerate(made.poses(animation)):
            for (_, slot), want_slot in zip(made.slots, row):
                words = [float(word) for word in lines[at].split()[1:]]
                at += 1
                where = "%s part %d slot %s" % (name, part, slot["name"])
                if want_slot is None or want_slot[1] is None:
                    if want_slot is None and words:
                        raise ValueError(where + " shows a thing")
                    continue
                color, places = want_slot
                if len(words) != 4 + 2 * len(places):
                    raise ValueError("%s has %d numbers and not %d" % (where, len(words), 4 + 2 * len(places)))
                tint = max(abs(one - other) for one, other in zip(words, color))
                if tint > 0.006:
                    raise ValueError("%s has the color %s and not %s" % (where, words[:4], color))
                for each, (x, y) in enumerate(places):
                    apart = math.hypot(words[4 + 2 * each] - x, words[5 + 2 * each] - y)
                    worst = max(worst, (apart, "%s vertex %d: %.3f, %.3f and not %.3f, %.3f" % (where, each, words[4 + 2 * each], words[5 + 2 * each], x, y)))
                    count += 1
    return worst, count


def file_named(name):
    return "".join("_" if each in "/\\:*?\"<>|" else each for each in name)


def imported(job):
    """One file imported in a folder of its own: its skeletons, or the refusal."""
    reddo, source, work = job
    os.makedirs(work)
    stem = os.path.basename(source)[:-len("_ske.json")]
    for end in ("_ske.json", "_tex.json", "_tex.png"):
        beside = source[:-len("_ske.json")] + end
        if os.path.isfile(beside):
            shutil.copyfile(beside, os.path.join(work, stem + end))
    done = subprocess.run([reddo, "import", os.path.join(work, stem + "_ske.json")], stdin=subprocess.DEVNULL, capture_output=True,
                          text=True, errors="replace", timeout=harness_spine.SECONDS)
    said = [line for line in (done.stdout + done.stderr).split("\n") if line and "note:" not in line and "Imported" not in line]
    with open(source, encoding="utf-8-sig") as handle:
        data = json.load(handle)
    many = len(data["armature"]) > 1
    names = [os.path.join(work, file_named(each["name"]) if many else stem) + ".skeleton" for each in data["armature"]]
    return source, data, names, "" if done.returncode == 0 else " | ".join(said)[-300:]


def cmd_armature(args):
    """Each skeleton of DragonBones under the folder through reddo, with its poses compared."""
    reddo, check = harness_spine.program(), os.path.join(CHECK, "armature_convert_test.exe" if os.name == "nt" else "armature_convert_test")
    if not reddo or not os.path.isfile(check):
        print("armature: no reddo is built, or no check. Run `harness.py reddo2d check armature_convert` first.")
        return 1
    seen, sources = set(), []
    for base, folders, names in os.walk(os.path.abspath(args.folder)):
        folders[:] = sorted(each for each in folders if each not in (".git", "_round"))
        for name in sorted(names):
            path = os.path.join(base, name)
            if name.endswith("_ske.json") and (not args.only or args.only in path.replace("\\", "/")):
                with open(path, "rb") as handle:
                    digest = hashlib.sha256(handle.read()).digest()
                if digest not in seen:
                    seen.add(digest)
                    sources.append(path)
    shutil.rmtree(WORK, ignore_errors=True)
    jobs = [(reddo, path, os.path.join(WORK, "%03d" % at)) for at, path in enumerate(sources)]
    with concurrent.futures.ThreadPoolExecutor(max_workers=harness_spine.JOBS) as pool:
        results = list(pool.map(imported, jobs))
    # a start of reddo fails where the computer has no memory left for its pool, and such a file goes again alone
    for at, job in enumerate(jobs):
        if harness_spine.NO_MEMORY in results[at][3]:
            shutil.rmtree(job[2], ignore_errors=True)
            results[at] = imported(job)
    listed = os.path.join(CHECK, "armature")
    os.makedirs(listed, exist_ok=True)
    with open(os.path.join(listed, "list.txt"), "w", encoding="utf-8", newline="\n") as handle:
        handle.write("".join(path.replace("\\", "/") + "\n" for _, _, names, _ in results for path in names if os.path.isfile(path)))
    subprocess.run([check], cwd=CHECK, stdin=subprocess.DEVNULL, capture_output=True, timeout=harness_spine.SECONDS)
    os.remove(os.path.join(listed, "list.txt"))
    lines, near, count, vertices, warped = [], 0, 0, 0, 0
    for source, data, names, refusal in results:
        shown = os.path.relpath(source, os.path.abspath(args.folder)).replace("\\", "/")
        if refusal:
            lines.append((math.inf, "%s refused: %s" % (shown, refusal)))
        for armature, skeleton in zip(data["armature"], names):
            if any(bone.get("type") == "surface" for bone in armature.get("bone", [])):
                # a surface bends each mesh under it, and Spine has no such bone
                warped += 1
                continue
            count += 1
            try:
                (apart, where), some = compared(source, skeleton, armature, data.get("frameRate"))
            except (ValueError, OSError, KeyError, ZeroDivisionError, IndexError) as fault:
                lines.append((math.inf, "%s %s: %s: %s" % (shown, armature["name"], type(fault).__name__, fault)))
                continue
            near += apart <= APART
            vertices += some
            lines.append((apart, "%s %s: %.4f at %s" % (shown, armature["name"], apart, where)))
    lines.sort(key=lambda line: -line[0])
    said = os.path.join(os.path.dirname(harness_spine.SAID), "armature.txt")
    os.makedirs(os.path.dirname(said), exist_ok=True)
    with open(said, "w", encoding="utf-8") as handle:
        handle.write("\n".join(line for _, line in lines) + "\n")
    for apart, line in lines[:args.most]:
        if apart > APART:
            print(line)
    print("armature: %d of %d armatures have each of their %d vertices within %g of the pose of DragonBones" % (near, count, vertices, APART))
    if warped:
        print("armature: %d armatures have a surface and are not compared" % warped)
    return 0 if near == count and count else 1

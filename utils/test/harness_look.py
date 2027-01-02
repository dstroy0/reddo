# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""A picture of a game with no window.

    `harness.py reddo2d look GAME OUT.png`                       the first picture of the game at the scale 1.
    `harness.py reddo2d look GAME OUT.png --scale 3 --steps 30`  its picture after 30 steps at the scale 3.

    `harness.py reddo2d looks FOLDER`                            each skeleton of Spine under the folder, live and from its
                                                                 baked frames, with the pixels that are apart.

The check `live_picture` draws them. The command builds the check where its program is not there, or with `--build`.

The second game of a pair has a rule that shows the sprite as a picture, for a key that nobody presses. Such a skeleton
plays its baked frames. The copies and the pictures go into build/look/spine.
"""

import json
import os
import shutil
import subprocess

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SPINE = os.path.join(ROOT, "build", "look", "spine")
# the room round a skeleton in its picture, and the most pixels of a side of one
ROOM = 40
MOST = 2048
CHECK = os.path.join(ROOT, "build", "reddo2d_test", "live_picture_test" + (".exe" if os.name == "nt" else ""))


def built(again):
    """Whether the check is there, built where it is not or where `again` asks for it."""
    if not again and os.path.exists(CHECK):
        return True
    import harness_cli

    script = os.path.join("utils", "test", "src", "includes", "reddo", "reddo2d", "reddo2d_test.sh")
    return harness_cli.streamed([harness_cli.bash(), script, "live_picture"]) == 0


def animation_of(read):
    """The animation of a skeleton that a pair shows: a walk, a run or an idle, else the first one. None for none."""
    names = [name for name in read.get("animations", {}) if name.replace("-", "").replace("_", "").isalnum()]
    for wanted in ("walk", "run", "idle"):
        if wanted in names:
            return wanted
    return names[0] if names else None


def pair_written(path, folder, frame):
    """The two games of the skeleton of Spine at `path` in `folder`, which stand at `frame`, with the sides of their view. None for a file that
    is no skeleton or that has no animation."""
    with open(path, encoding="utf-8") as handle:
        read = json.load(handle)
    if not isinstance(read, dict) or "skeleton" not in read or "bones" not in read:
        return None
    head, animation = read["skeleton"], animation_of(read)
    if animation is None:
        return None
    os.makedirs(folder, exist_ok=True)
    shutil.copyfile(path, os.path.join(folder, "look.json"))
    for name in os.listdir(os.path.dirname(path)):
        if name.endswith((".atlas", ".png")):
            shutil.copyfile(os.path.join(os.path.dirname(path), name), os.path.join(folder, name))
    art = os.path.join(os.path.dirname(os.path.dirname(path)), "images")
    if not any(name.endswith(".atlas") for name in os.listdir(folder)) and os.path.isdir(art):
        shutil.copytree(art, os.path.join(folder, "images"), dirs_exist_ok=True)
    sides = [min(MOST, int(head.get(side, 400)) + 2 * ROOM) for side in ("width", "height")]
    x = int(ROOM - head.get("x", -sides[0] / 2))
    y = int(ROOM + head.get("height", 400) + head.get("y", 0))
    lines = ["game look", "view %d %d" % tuple(sides), "speed 30", "atlas look look.json",
             "object hero sprite_index look.look.%s image_speed 0" % animation, "instance hero %d %d" % (x, y),
             "create hero.image_index.set(%d)" % frame]
    for name, more in (("live", []), ("baked", ["key.F9.pressed picture.1.show(look.look.%s 0 0)" % animation])):
        with open(os.path.join(folder, name + ".game"), "w", encoding="utf-8", newline="\n") as handle:
            handle.write("\n".join(lines + more) + "\n")
    return sides


def cmd_looks(a):
    """Each skeleton of Spine under a folder drawn live and from its baked frames."""
    if not built(a.build):
        return 1
    found = sorted(os.path.join(folder, name) for folder, _, names in os.walk(a.folder) for name in names
                   if name.endswith(".json") and a.only in name)
    live = 0
    for path in found:
        name = os.path.splitext(os.path.basename(path))[0]
        folder = os.path.join(SPINE, name)
        try:
            sides = pair_written(path, folder, a.frame)
        except (ValueError, UnicodeDecodeError):
            sides = None
        if sides is None:
            continue
        at = [os.path.join(folder, each) for each in ("live.game", "baked.game", "live.png", "baked.png")]
        words = [CHECK] + at + [str(side) for side in sides] + ["2"]
        run = subprocess.run(words, cwd=ROOT, stdin=subprocess.DEVNULL, capture_output=True, text=True, check=False)
        lines = run.stdout.splitlines()
        said = [line.split("LOOK ", 1)[1] for line in lines if "LOOK " in line]
        faults = [line.strip() for line in lines if "FAIL" in line]
        live += 1 if said and said[0].startswith("live") else 0
        print("%-34s %s %s" % (name, said[0] if said else "no picture", faults[0] if faults else ""), flush=True)
    print("looks: %d of %d files play live" % (live, len(found)), flush=True)
    return 0


def cmd_look(a):
    """A game drawn to a PNG file."""
    if not built(a.build):
        return 1
    with open(a.game, encoding="utf-8") as handle:
        view = next(line.split()[1:3] for line in handle if line.startswith("view "))
    words = [CHECK, os.path.abspath(a.game), os.path.abspath(a.out)] + view + [str(a.scale), str(a.steps)]
    return subprocess.call(words, cwd=ROOT, stdin=subprocess.DEVNULL)


def add(reddo2d):
    """The command `look` of the group `reddo2d`."""
    p = reddo2d.add_parser("look", help="a picture of a game with no window")
    p.add_argument("game")
    p.add_argument("out")
    p.add_argument("--scale", type=int, default=1, help="the whole scale of the view")
    p.add_argument("--steps", type=int, default=1, help="the steps of the game before the picture")
    p.add_argument("--build", action="store_true", help="build the check first")
    p.set_defaults(fn=cmd_look)
    p = reddo2d.add_parser("looks", help="the skeletons of Spine under a folder, live and from baked frames")
    p.add_argument("folder")
    p.add_argument("--only", default="", help="a part of the names of the files")
    p.add_argument("--frame", type=int, default=12, help="the frame of the animation on show")
    p.add_argument("--build", action="store_true", help="build the check first")
    p.set_defaults(fn=cmd_looks)

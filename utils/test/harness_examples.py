# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""harness.py docs examples: each example of a game in docs/game read by the program.

Each block of `text` in a page is lines of a game. The check puts them into a game that declares the names which the
pages use, and reddo reads that game with its word `bake`. A line that does not read is a finding, with its page. The
names of files and of sprites that no page brings along become those of examples/tutorial. A page of TUTORIALS builds one
game of examples/tutorial. The program reads that game whole, and each line of the page must be a line of it."""

import glob
import os
import re
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))

from utils.tools import findroot  # noqa: E402

ROOT = findroot.root()
OUT = os.path.join(ROOT, "build", "harness", "examples")
SECONDS = 30

# The statements that declare a thing, in the order that a game takes them. An event comes after each of them.
DECLARES = ("map", "atlas", "font", "sound", "light", "light_point", "object", "caster_point", "variable", "instance")

# the file with the statements that declare the names which the pages use
HEAD = os.path.join(ROOT, "utils", "test", "examples_head.game")

# A sprite or a file that a page names and no example has, and the one of the tutorial that stands for it.
STANDS = (
    ("bat.bat.fly", "robot.robot.idle"),
    ("bat.bat.boss", "robot.robot.wave"),
    ("raze.raze.idle", "robot.robot.idle"),
    ("raze.raze.fall", "robot.robot.idle"),
    ("props.crate", "robot.robot.idle"),
    ("props.brazier", "coin.coin.spin"),
    ("props.glow", "coin.coin.spin"),
    ("sounds/take.wav", "block.wav"),
    ("sounds/song.ogg", "block.wav"),
    ("cave.tmx", "room.tmx"),
)

# A page that makes one game step by step, and the file of that game. Each line of the page is a line of the file.
TUTORIALS = {"space_game.md": "space.game"}


def rank(line):
    """The place of a statement in a game: the declarations in their order, then the events."""
    word = line.split()[0]
    return DECLARES.index(word) if word in DECLARES else (-1 if word in ("view", "speed") else len(DECLARES))


def whole_game(block, head):
    """The lines of a game with the lines of `block`. A name that the block declares takes the place of the same name
    of `head`."""
    for old, new in STANDS:
        block = block.replace(old, new)
    own = [line for line in block.splitlines() if line.strip() and not line.startswith(";")]
    names = {tuple(line.split()[: 3 if line.startswith("variable") else 2]) for line in own}
    kept = [line for line in head if tuple(line.split()[: 3 if line.startswith("variable") else 2]) not in names]
    kept = [line for line in kept if not (line.startswith("font") and any(each.startswith("font") for each in own))]
    return ["game example"] + sorted(kept + own, key=rank)


def example_read(job):
    """The finding of one example, or None where it reads. `job` is the program, the page, the place of the block, its
    text, and the lines of the head."""
    program, page, place, block, head = job
    lines = whole_game(block, head)
    name = "%s_%d" % (os.path.splitext(os.path.basename(page))[0], place)
    path = os.path.join(OUT, name + ".game")
    with open(path, "w", encoding="utf-8", newline="\n") as handle:
        handle.write("\n".join(lines) + "\n")
    run = subprocess.run(
        [program, "bake", path, os.path.join(OUT, name)],
        stdin=subprocess.DEVNULL,
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
        timeout=SECONDS,
    )
    if run.returncode == 0:
        return None
    said = (run.stderr + run.stdout).strip()
    found = re.search(r"\.game:(\d+): (.*)", said)
    if not found:
        return "%s: example %d: %s" % (page, place, said or "exit %d" % run.returncode)
    return "%s: `%s`: %s" % (page, lines[int(found.group(1)) - 1], found.group(2))


def tutorial_read(program, page, blocks):
    """The findings of a page of TUTORIALS: its game where it does not read, and each line that the game does not have."""
    game = os.path.join(ROOT, "examples", "tutorial", TUTORIALS[os.path.basename(page)])
    run = subprocess.run(
        [program, "bake", game, os.path.join(OUT, "tutorial")],
        stdin=subprocess.DEVNULL,
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
        timeout=SECONDS,
    )
    with open(game, encoding="utf-8") as handle:
        whole = set(handle.read().splitlines())
    findings = ["%s: %s" % (page, (run.stderr + run.stdout).strip())] if run.returncode != 0 else []
    lines = [line for block in blocks for line in block.splitlines() if line.strip()]
    return findings + ["%s: `%s` is not in its game" % (page, line) for line in lines if line not in whole]


def cmd_examples(program):
    """0 where each example of docs/game reads, 1 where one does not or where the program is not there."""
    if not os.path.isfile(program):
        print("examples: %s is not there. Build it with ui/reddo/build.sh." % os.path.relpath(program, ROOT))
        return 1
    os.makedirs(OUT, exist_ok=True)
    for path in glob.glob(os.path.join(ROOT, "examples", "tutorial", "*")):
        shutil.copy(path, OUT)
    shutil.copy(os.path.join(ROOT, "examples", "reddo2d", "latin.pen"), OUT)
    shutil.copy(os.path.join(ROOT, "examples", "reddo2d", "sounds", "block.wav"), OUT)
    with open(HEAD, encoding="utf-8") as handle:
        head = [line for line in handle.read().splitlines() if not line.startswith(";")]
    jobs = []
    findings = []
    lines = 0
    for page in sorted(glob.glob(os.path.join(ROOT, "docs", "game", "*.md"))):
        with open(page, encoding="utf-8") as handle:
            blocks = re.findall(r"^```text\n(.*?)^```", handle.read(), re.S | re.M)
        shown = os.path.relpath(page, ROOT).replace("\\", "/")
        if os.path.basename(page) in TUTORIALS:
            findings += tutorial_read(program, shown, blocks)
            lines += sum(len(block.splitlines()) for block in blocks)
            continue
        jobs += [(program, shown, place, block, head) for place, block in enumerate(blocks, 1)]
    with ThreadPoolExecutor(max_workers=8) as pool:
        refused = [finding for finding in pool.map(example_read, jobs) if finding]
    findings += refused
    for finding in findings:
        print("examples: " + finding)
    print("examples: %d read, %d do not, %d lines of tutorials" % (len(jobs) - len(refused), len(refused), lines))
    return 1 if findings else 0

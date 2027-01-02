# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""A picture of a game with no window.

    `harness.py reddo2d look GAME OUT.png`                       the first picture of the game at the scale 1.
    `harness.py reddo2d look GAME OUT.png --scale 3 --steps 30`  its picture after 30 steps at the scale 3.

The check `live_picture` draws it. The command builds the check where its program is not there, or with `--build`.
"""

import os
import subprocess

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
CHECK = os.path.join(ROOT, "build", "reddo2d_test", "live_picture_test" + (".exe" if os.name == "nt" else ""))


def cmd_look(a):
    """A game drawn to a PNG file."""
    if a.build or not os.path.exists(CHECK):
        import harness_cli

        script = os.path.join("utils", "test", "src", "includes", "reddo", "reddo2d", "reddo2d_test.sh")
        if harness_cli.streamed([harness_cli.bash(), script, "live_picture"]) != 0:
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

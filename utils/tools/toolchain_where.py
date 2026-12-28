#!/usr/bin/env python3
# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The path of the program of a toolchain on this machine, for the scripts under utils/.

    from utils.tools import toolchain_where

    toolchain_where.where("llvm", "clang-query")

The lookup reads the PATH first, and then the folders where Windows keeps its debuggers and LLVM. Where it finds none,
`where` prints the name of the program and returns None. With `quiet`, it prints nothing.
"""

import os
import shutil
import sys

# the folders of Windows that hold a program off the PATH: the debuggers of the SDK, and LLVM
FOLDERS = (("ProgramFiles(x86)", "Windows Kits", "10", "Debuggers", "x64"), ("ProgramFiles", "LLVM", "bin"))


def bootstrap_bash():
    """The bash that runs the scripts. On Windows it is Git's, which Git keeps in its own
    folder beside the git on the PATH, since the bash of System32 opens WSL. Elsewhere it is the bash on the PATH."""
    if os.name != "nt":
        return "bash"
    git = shutil.which("git")
    # Git's shell puts the git of mingw64\bin on the PATH, and a terminal of Windows puts the git of cmd there. Each is
    # a folder or two below Git's own. The search therefore climbs from the folder of git to the root
    folder = os.path.dirname(os.path.realpath(git)) if git is not None else None
    while folder is not None:
        for inside in (("bin", "bash.exe"), ("usr", "bin", "bash.exe")):
            path = os.path.join(folder, *inside)
            if os.path.isfile(path):
                return path
        parent = os.path.dirname(folder)
        folder = parent if parent != folder else None
    raise SystemExit("Git's bash was not found beside the git on the PATH")


def where(tool, program=None, quiet=False):
    """The path of the program `program` of the toolchain `tool`, or of `tool` itself with no program given. None
    where this machine has none."""
    name = program or tool
    folders = [os.path.join(os.environ[first], *rest) for first, *rest in FOLDERS if first in os.environ]
    found = shutil.which(name) or shutil.which(name, path=os.pathsep.join(folders))
    if (found is None) and not quiet:
        print("%s is not on the PATH. Install it, or put its folder there" % name, file=sys.stderr)
    return found


if __name__ == "__main__":
    print(where(*sys.argv[1:3]) or "")

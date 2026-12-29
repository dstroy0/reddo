# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""harness.py reddo2d lz4: the blocks of the LZ4 check read by the library of LZ4, through the package lz4 of Python.

The check lz4_test.c writes the bytes of each input and its block. This step unpacks each block with the library and
compares the bytes. It then prints the size of each block beside that of the fast pack and of the best pack of the
library."""

import glob
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
FOLDER = os.path.join(ROOT, "build", "reddo2d_test", "lz4")
# the level of the best pack of the library
BEST = 12


def cmd_lz4(_):
    """0 where the library reads each block to the bytes of the check, else 1."""
    import lz4.block

    raws = sorted(glob.glob(os.path.join(FOLDER, "*.raw")))
    if not raws:
        print("lz4: no files. Run `harness.py reddo2d check lz4` first.")
        return 1
    findings = 0
    for path in raws:
        with open(path, "rb") as handle:
            raw = handle.read()
        with open(path[: -len(".raw")] + ".lz4", "rb") as handle:
            block = handle.read()
        try:
            same = lz4.block.decompress(block, uncompressed_size=len(raw)) == raw
        except lz4.block.LZ4BlockError as error:
            print("lz4: %s: %s" % (os.path.basename(path), error))
            same = False
        findings += 0 if same else 1
        fast = len(lz4.block.compress(raw, store_size=False))
        best = len(lz4.block.compress(raw, mode="high_compression", compression=BEST, store_size=False))
        print("lz4: %-8s %8d bytes, block %8d, library %8d fast and %8d best, %s" % (
            os.path.basename(path)[: -len(".raw")], len(raw), len(block), fast, best, "same" if same else "OTHER"))
    print("lz4: %d blocks, %d findings" % (len(raws), findings))
    return 1 if findings else 0

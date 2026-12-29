# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""harness.py reddo2d webp: the files of the WebP check read by libwebp, through Pillow.

The check webp_test.c writes each of its images at each effort, with the pixels of the image beside the files. This step
decodes each file and compares each pixel. It then prints the bytes of each effort beside those of libwebp and of a PNG.
Pillow must have WebP."""

import glob
import io
import os
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
FOLDER = os.path.join(ROOT, "build", "reddo2d_test", "webp")
EFFORTS = 7
# the methods and the qualities of libwebp that the table shows
REFERENCES = ((0, 20), (4, 75), (6, 100))


def bytes_of(image):
    """The pixels of `image` in the order of a raster: blue, green, red and alpha."""
    from PIL import Image

    red, green, blue, alpha = image.convert("RGBA").split()
    return Image.merge("RGBA", (blue, green, red, alpha)).tobytes()


def compared(raw):
    """The findings of the image whose pixels are the file `raw`, and its row of the table."""
    from PIL import Image

    name = os.path.basename(raw)[: -len("_0.raw")]
    with open(raw, "rb") as handle:
        pixels = handle.read()
    findings = []
    sizes = []
    side = None
    for effort in range(EFFORTS):
        path = os.path.join(FOLDER, "%s_%d.webp" % (name, effort))
        try:
            with Image.open(path) as image:
                side = image.size
                if bytes_of(image) != pixels:
                    findings.append("%s has other pixels" % os.path.basename(path))
        except OSError as error:
            findings.append("%s: %s" % (os.path.basename(path), error))
            continue
        sizes.append(os.path.getsize(path))
    if side is None:
        return findings, "%-8s does not read" % name
    source = Image.frombytes("RGBA", side, pixels, "raw", "BGRA")
    others = []
    for method, quality in REFERENCES:
        out = io.BytesIO()
        source.save(out, "WEBP", lossless=True, exact=True, method=method, quality=quality)
        others.append(out.tell())
    out = io.BytesIO()
    source.save(out, "PNG", optimize=True)
    shown = "%-8s %4d x %-4d efforts %s, libwebp %s, PNG %d" % (name, *side, sizes, others, out.tell())
    return findings, shown


def cmd_webp(_):
    """0 where libwebp reads each file with the pixels of the check, else 1."""
    raws = sorted(glob.glob(os.path.join(FOLDER, "*_0.raw")))
    if not raws:
        print("webp: no files. Run `harness.py reddo2d check webp` first.")
        return 1
    findings = []
    with ThreadPoolExecutor(max_workers=8) as pool:
        for found, row in pool.map(compared, raws):
            findings += found
            print("webp: " + row)
    for finding in findings:
        print("webp: " + finding)
    print("webp: %d images, %d findings" % (len(raws), len(findings)))
    return 1 if findings else 0

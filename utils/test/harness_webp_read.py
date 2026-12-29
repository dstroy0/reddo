# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""harness.py reddo2d webp-read: files of the library of WebP for the check of the WebP reader, through Pillow.

The step writes images of each kind at many settings into build/webp_reference, each with the pixels that the library
reads from the file. The library of VP8 gives key frames with the simple filter and with several partitions of
tokens. The library of WebP does not write those. They come through ffmpeg, and the step leaves them out where the
machine has none. Then it runs the check webp_read_test.c, which reads the same files."""

import io
import os
import random
import shutil
import struct
import subprocess

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
FOLDER = os.path.join(ROOT, "build", "webp_reference")
PICTURES = ("game_lights.png", "color_pane.png", "skeleton_setup.png", "game_fighters.png")
# the settings of the lossless files: the method and the quality
LOSSLESS = ((0, 0), (1, 25), (3, 60), (4, 75), (6, 100))
# those of the lossy files, with the quality of the alpha
LOSSY = ((0, 10, 100), (2, 40, 100), (4, 75, 100), (4, 75, 20), (6, 95, 100), (6, 0, 50), (5, 100, 100))
# those of the key frames of VP8: the profile, the partitions, the sharpness and the step of the quantizer
FRAMES = ((0, 1, 0, 30), (0, 8, 7, 50), (1, 1, 0, 40), (1, 4, 3, 63), (2, 2, 5, 20), (3, 8, 0, 55))
# the odd sides find the edges of the tiles and of the chroma
SIDES = ((1, 1), (2, 3), (16, 16), (17, 33), (65, 40), (130, 97))


def images():
    """Each image with its name: the pictures of the manual, slopes with an alpha, squares of few colors, and noise."""
    from PIL import Image

    chance = random.Random(7)
    for name in PICTURES:
        with Image.open(os.path.join(ROOT, "docs", "images", name)) as image:
            yield name[: -len(".png")], image.convert("RGBA").crop((0, 0, min(image.width, 900), min(image.height, 600)))
    for width, height in SIDES:
        slope = Image.new("RGBA", (width, height))
        slope.putdata([(x * 255 // width, y * 255 // height, (x * y) % 256, 255 - (x * 200 // width))
                       for y in range(height) for x in range(width)])
        yield "slope_%dx%d" % (width, height), slope
        colors = [tuple(chance.randrange(256) for _ in range(4)) for _ in range(12)]
        squares = Image.new("RGBA", (width, height))
        squares.putdata([colors[((x // 5) + (y // 3) * 7) % len(colors)] for y in range(height) for x in range(width)])
        yield "squares_%dx%d" % (width, height), squares
        noise = Image.new("RGBA", (width, height))
        noise.putdata([tuple(chance.randrange(256) for _ in range(4)) for _ in range(width * height)])
        yield "noise_%dx%d" % (width, height), noise


def written(image, name, **settings):
    """The image written by the library, with its pixels beside it."""
    out = io.BytesIO()
    image.save(out, "WEBP", **settings)
    kept(out.getvalue(), name)


def kept(data, name):
    """The file `data` kept, and the pixels that the library reads from it beside it, in the order of a raster."""
    from PIL import Image

    with open(os.path.join(FOLDER, name + ".webp"), "wb") as handle:
        handle.write(data)
    with Image.open(io.BytesIO(data)) as read:
        red, green, blue, alpha = read.convert("RGBA").split()
    with open(os.path.join(FOLDER, name + ".raw"), "wb") as handle:
        handle.write(Image.merge("RGBA", (blue, green, red, alpha)).tobytes())


def frames_written():
    """Key frames of the library of VP8 at each profile, with some partitions and sharpnesses, each as a file of WebP. The
    answer is their count."""
    program = shutil.which("ffmpeg")
    count = 0
    for name in PICTURES if program else ():
        for profile, slices, sharpness, quality in FRAMES:
            result = subprocess.run(
                [program, "-v", "error", "-i", os.path.join(ROOT, "docs", "images", name), "-vf",
                 "crop=min(iw\\,421):min(ih\\,333):0:0,format=yuv420p", "-frames:v", "1", "-c:v", "libvpx", "-profile:v",
                 str(profile), "-slices", str(slices), "-sharpness", str(sharpness), "-qmin", str(quality), "-qmax",
                 str(quality), "-crf", str(quality), "-b:v", "5M", "-f", "ivf", "-"],
                stdin=subprocess.DEVNULL, capture_output=True)
            if result.returncode:
                print("webp-read: ffmpeg: " + result.stderr.decode("utf-8", "replace").strip()[-300:])
                continue
            size = struct.unpack_from("<I", result.stdout, 32)[0]
            frame = result.stdout[44:44 + size]
            chunk = b"VP8 " + struct.pack("<I", size) + frame + b"\0" * (size % 2)
            kept(b"RIFF" + struct.pack("<I", len(chunk) + 4) + b"WEBP" + chunk,
                 "%s_v%d_%d_%d_%d" % (name[: -len(".png")], profile, slices, sharpness, quality))
            count += 1
    return count


def references_written():
    """The files of the library written into an empty folder. The answer is their count."""
    shutil.rmtree(FOLDER, ignore_errors=True)
    os.makedirs(FOLDER)
    count = 0
    for name, image in images():
        for method, quality in LOSSLESS:
            written(image, "%s_l%d_%d" % (name, method, quality), lossless=True, exact=True, method=method,
                    quality=quality)
            count += 1
        for method, quality, alpha in LOSSY:
            written(image, "%s_q%d_%d_%d" % (name, method, quality, alpha), method=method, quality=quality,
                    alpha_quality=alpha, exact=True)
            written(image.convert("RGB"), "%s_o%d_%d_%d" % (name, method, quality, alpha), method=method,
                    quality=quality)
            count += 2
    return count + frames_written()

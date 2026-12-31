# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The harness's moving images as atlases that a game plays from.

    reddo2d frames <folder>      each GIF and each animated PNG below the folder imported, and each frame of its `.atlas` compared

A GIF goes with the pixels of its frames that stand beside it. The test suite of pygif has them, with a `.conf` file for each GIF. An
animated PNG goes through a reader of this file, which follows the third edition of the PNG standard. The harness puts each region of
the `.atlas` back into its whole image. Each pixel must be the same, and so must the time of the frame.

An image of a GIF with no time shows for 100 ms, as the browsers show it, and it is a frame of its own. The suite puts such images into
one frame with the next one. Each frame of the suite must then be one of the regions, in their order, and the last must be the last.
"""
import concurrent.futures
import configparser
import os
import re
import shutil
import struct
import subprocess
import zlib

import harness_playable
import harness_spine

WORK = "_frames"
# the channels of a pixel for each color type of a PNG
CHANNELS = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}
# the passes of Adam7: the first column and row, and the steps
PASSES = ((0, 0, 8, 8), (4, 0, 8, 8), (0, 4, 4, 8), (2, 0, 4, 4), (0, 2, 2, 4), (1, 0, 2, 2), (0, 1, 1, 2))


def chunks_of(data):
    """The chunks of a PNG file, each with its type and its data."""
    at = 8
    while at + 8 <= len(data):
        size, kind = struct.unpack(">I4s", data[at : at + 8])
        yield kind, data[at + 8 : at + 8 + size]
        at += size + 12


def rows_unfiltered(raw, at, width, height, depth, channels):
    """The rows of one pass with their filters undone, and the place after them."""
    stride, step, rows, last = (width * depth * channels + 7) // 8, max(1, depth * channels // 8), [], None
    last = bytearray(stride)
    for _ in range(height):
        kind, row = raw[at], bytearray(raw[at + 1 : at + 1 + stride])
        at += stride + 1
        for place in range(stride):
            left = row[place - step] if place >= step else 0
            corner = last[place - step] if place >= step else 0
            up = last[place]
            if kind == 1:
                more = left
            elif kind == 2:
                more = up
            elif kind == 3:
                more = (left + up) // 2
            elif kind == 4:
                guess = left + up - corner
                near = [abs(guess - left), abs(guess - up), abs(guess - corner)]
                more = (left, up, corner)[near.index(min(near))]
            else:
                more = 0
            row[place] = (row[place] + more) & 255
        rows.append(row)
        last = row
    return rows, at


def picture_of(data, head, palette, clear, width, height):
    """The compressed data of one picture as rows of RGBA pixels."""
    depth, color, adam = head[2], head[3], head[6]
    channels, most = CHANNELS[color], (1 << head[2]) - 1
    raw = zlib.decompress(data)
    pixels = [[(0, 0, 0, 0)] * width for _ in range(height)]
    at = 0
    for x0, y0, dx, dy in PASSES if adam else ((0, 0, 1, 1),):
        wide, tall = (width - x0 + dx - 1) // dx, (height - y0 + dy - 1) // dy
        if wide <= 0 or tall <= 0:
            continue
        rows, at = rows_unfiltered(raw, at, wide, tall, depth, channels)
        for y, row in enumerate(rows):
            if depth == 16:
                values = struct.unpack(">%dH" % (wide * channels), row)
            elif depth == 8:
                values = row
            else:
                values = [(row[place * depth // 8] >> (8 - depth - place * depth % 8)) & most for place in range(wide)]
            for x in range(wide):
                sample = tuple(values[x * channels : (x + 1) * channels])
                if color == 3:
                    pixel = palette[sample[0]] + (clear[sample[0]] if clear and sample[0] < len(clear) else 255,)
                else:
                    eight = [(value * 255 + most // 2) // most for value in sample]
                    alpha = eight.pop() if color in (4, 6) else 0 if clear and sample == struct.unpack(">%dH" % channels, clear) else 255
                    pixel = tuple(eight if len(eight) == 3 else eight * 3) + (alpha,)
                pixels[y0 + y * dy][x0 + x * dx] = pixel
    return pixels


def over(top, under):
    """The pixel `top` over the pixel `under`, both with straight colors, as numbers with no rounding."""
    alpha = top[3] * 255 + under[3] * (255 - top[3])
    if not alpha:
        return (0.0, 0.0, 0.0, 0.0)
    return tuple((top[at] * top[3] * 255 + under[at] * under[3] * (255 - top[3])) / alpha for at in range(3)) + (alpha / 255,)


def apng_frames(path):
    """The frames of an animated PNG: the whole picture of each and its time in milliseconds. An empty list is a PNG with no animation."""
    with open(path, "rb") as handle:
        data = handle.read()
    head, palette, clear, control, parts, animated = None, [], b"", None, [], False
    for kind, body in chunks_of(data):
        if kind == b"IHDR":
            head = struct.unpack(">IIBBBBB", body)
        elif kind == b"PLTE":
            palette = [tuple(body[at : at + 3]) for at in range(0, len(body), 3)]
        elif kind == b"tRNS":
            clear = body
        elif kind == b"acTL":
            animated = True
        elif kind == b"fcTL":
            control = struct.unpack(">IIIIIHHBB", body)
            parts.append([control, b""])
        elif kind == b"IDAT" and control:
            parts[-1][1] += body
        elif kind == b"fdAT":
            parts[-1][1] += body[4:]
    if not animated:
        return []
    canvas = [[(0.0, 0.0, 0.0, 0.0)] * head[0] for _ in range(head[1])]
    frames = []
    for place, ((_, width, height, left, top, number, under, dispose, blend), body) in enumerate(parts):
        picture = picture_of(body, head, palette, clear, width, height)
        before = [row[:] for row in canvas]
        for y, row in enumerate(picture):
            for x, pixel in enumerate(row):
                canvas[top + y][left + x] = over(pixel, canvas[top + y][left + x]) if blend else tuple(float(each) for each in pixel)
        frames.append(([row[:] for row in canvas], max(1, round(1000 * number / (under or 100)))))
        if dispose == 1 or dispose == 2 and place == 0:
            for y in range(top, top + height):
                canvas[y][left : left + width] = [(0.0, 0.0, 0.0, 0.0)] * width
        elif dispose == 2:
            canvas = before
    return frames


def gif_frames(path):
    """The frames of a GIF by the `.conf` file beside it, which the test suite of pygif gives."""
    conf = configparser.ConfigParser(interpolation=None)
    conf.read(os.path.splitext(path)[0] + ".conf", encoding="utf-8")
    main = conf["config"]
    if os.path.basename(main["input"]) != os.path.basename(path):
        return []
    width, height, frames = main.getint("width"), main.getint("height"), []
    for name in main["frames"].split(",") if main.get("frames") else []:
        with open(os.path.join(os.path.dirname(path), conf[name]["pixels"]), "rb") as handle:
            raw = handle.read()
        pixels = [tuple(float(each) for each in raw[at : at + 4]) for at in range(0, len(raw), 4)]
        frames.append(([pixels[row * width : (row + 1) * width] for row in range(height)], 10 * int(conf[name].get("delay", "0")) or 100))
    return frames


def frames_wanted(path):
    """The frames that a file has, an empty list for a file that the harness does not take."""
    if path.lower().endswith(".gif"):
        return gif_frames(path) if os.path.exists(os.path.splitext(path)[0] + ".conf") else []
    return apng_frames(path)


def frame_fault(region, page, wanted, timed=True):
    """The first pixel of a frame that is not that of the file, or an empty text. Two pixels with no alpha are the same."""
    pixels, time = wanted
    x, y, width, height = (int(each) for each in region["bounds"])
    left, foot, wide, tall = (int(each) for each in region["offsets"])
    if (wide, tall) != (len(pixels[0]), len(pixels)):
        return "a size of %d by %d and not %d by %d" % (wide, tall, len(pixels[0]), len(pixels))
    if timed and region["duration"] != time:
        return "a time of %d and not %d" % (region["duration"], time)
    top = tall - foot - height
    for down, row in enumerate(pixels):
        for along, pixel in enumerate(row):
            inside = left <= along < left + width and top <= down < top + height
            own = page[y + down - top][x + along - left] if inside else (0, 0, 0, 0)
            if (own[3] or pixel[3]) and any(abs(own[at] - pixel[at]) > 0.5000001 for at in range(4)):
                return "the pixel %d, %d is %s and not %s" % (along, down, own, pixel)
    return ""


def framed(job):
    """One file imported: its name, its first fault, and the count of its frames."""
    reddo, folder, source, work = job
    name = os.path.relpath(source, folder).replace("\\", "/")
    try:
        wanted = frames_wanted(source)
        if not wanted:
            return name, "", 0
        os.makedirs(work)
        copy = os.path.join(work, "s" + (".gif" if source.lower().endswith(".gif") else ".apng"))
        shutil.copyfile(source, copy)
        done = subprocess.run([reddo, "import", copy], stdin=subprocess.DEVNULL, capture_output=True, text=True, errors="replace",
                              timeout=harness_spine.SECONDS)
        if done.returncode != 0:
            raise ValueError((done.stdout + done.stderr).strip()[-300:].replace("\n", " | "))
        pages, regions = harness_playable.atlas_of(os.path.join(work, "s.atlas"))
        shown = []
        for page, size in pages:
            with open(os.path.join(work, page), "rb") as handle:
                data = handle.read()
            head = struct.unpack(">IIBBBBB", next(chunks_of(data))[1])
            if size != "size: %d, %d" % head[:2]:
                raise ValueError("%s has %s" % (page, size))
            shown.append(picture_of(b"".join(body for kind, body in chunks_of(data) if kind == b"IDAT"), head, [], b"", head[0], head[1]))
        regions.sort(key=lambda each: each["index"])
        if [each["index"] for each in regions] != list(range(len(regions))) or any(each["name"] != "s" for each in regions):
            raise ValueError("the regions are not the frames of one animation")
        if len(regions) != len(wanted):
            if not source.lower().endswith(".gif"):
                raise ValueError("%d regions for %d frames" % (len(regions), len(wanted)))
            left = list(wanted)
            for region in regions:
                if left and not frame_fault(region, shown[region["page"]], left[0], False):
                    left.pop(0)
            if left or frame_fault(regions[-1], shown[regions[-1]["page"]], wanted[-1], False):
                raise ValueError("%d frames of the suite are none of the %d regions" % (len(left), len(regions)))
            shutil.rmtree(work, ignore_errors=True)
            return name, "", len(regions)
        for at, region in enumerate(regions):
            fault = frame_fault(region, shown[region["page"]], wanted[at])
            if fault:
                return name, "frame %d has %s" % (at, fault), len(wanted)
        shutil.rmtree(work, ignore_errors=True)
        return name, "", len(wanted)
    except (ValueError, KeyError, OSError, IndexError, struct.error, zlib.error, subprocess.SubprocessError, configparser.Error) as fault:
        return name, "%s: %s" % (type(fault).__name__, fault), 0


def cmd_frames(args):
    """Each GIF and each animated PNG under the folder as an atlas that a game plays from."""
    reddo = harness_spine.program()
    if not reddo:
        print("frames: no reddo is built")
        return 1
    folder = os.path.abspath(args.folder)
    work = os.path.join(folder, WORK)
    shutil.rmtree(work, ignore_errors=True)
    jobs = []
    for base, folders, names in os.walk(folder):
        folders[:] = sorted(each for each in folders if each != ".git" and not each.startswith("_"))
        for name in sorted(names):
            if re.search(r"\.(gif|png|apng)$", name, re.I) and args.only in name:
                jobs.append((reddo, folder, os.path.join(base, name), os.path.join(work, "%04d" % len(jobs))))
    with concurrent.futures.ThreadPoolExecutor(max_workers=harness_spine.JOBS) as pool:
        results = [each for each in pool.map(framed, jobs) if each[1] or each[2]]
    faults = [each for each in results if each[1]]
    for name, fault, _ in faults[: args.most]:
        print("%s: %s" % (name, fault[:400]))
    print("frames: %d of %d files have each pixel and each time of their frames, with %d frames" % (
        len(results) - len(faults), len(results), sum(each[2] for each in results)))
    return 1 if faults else 0

# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""harness.py reddo2d av1: the videos of the writer of AV1 read by dav1d and libaom.

The check av1_test.c writes each scene as an IVF file, and beside it the planes that the writer has for each frame. Each
decoder must make the same planes, byte for byte.

Video files after the command go through the writer too. The program ffmpeg makes the raw pixels of each one at its own
size and its own rate. The step compares the count of the frames and their distance from the source. The library libaom
writes the same clip at some of its settings. The step compares the two curves of size and quality."""

import glob
import json
import math
import os
import re
import shutil
import struct
import subprocess
from concurrent.futures import ThreadPoolExecutor
from fractions import Fraction

import harness_cli  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
RUN = os.path.join(ROOT, "build", "reddo2d_test")
FOLDER = os.path.join(RUN, "av1")
CLIPS = os.path.join(RUN, "av1_clips")
# the program of the check at the level of the programs, whose times count
# the settings of libaom whose sizes make its curve
CRFS = (12, 22, 32, 42, 52, 62)
# the qualities of the writer that make its own
QUALITIES = (30, 55, 75, 90)
QUICK = RUN + "_speed"
CHECKS = os.path.join(ROOT, "utils", "test", "src", "includes", "reddo", "reddo2d", "reddo2d_test.sh")
DECODERS = ("libdav1d", "libaom-av1")
SOURCE = "scale=out_color_matrix=bt709:out_range=tv,format=yuv420p"


def ran(words, **more):
    """A program run to its end, with its output kept."""
    return subprocess.run(words, stdin=subprocess.DEVNULL, capture_output=True, **more)


def decoded(program, decoder, path):
    """The planes that a decoder makes of the IVF file, and what it says."""
    result = ran([program, "-v", "error", "-c:v", decoder, "-i", path, "-f", "rawvideo", "-pix_fmt", "yuv420p",
                  "-fps_mode", "passthrough", "-"])
    return result.stdout, result.stderr.decode("utf-8", "replace").strip()


def video_checked(program, path):
    """The lines of one video, and the count of the decoders that make other planes."""
    name = os.path.basename(path)[: -len(".ivf")]
    with open(path, "rb") as handle:
        head = handle.read(32)
        size = handle.seek(0, os.SEEK_END)
    with open(path[: -len(".ivf")] + ".yuv", "rb") as handle:
        planes = handle.read()
    width, height = struct.unpack_from("<HH", head, 12)
    frame = width * height + 2 * ((width + 1) // 2) * ((height + 1) // 2)
    lines = []
    found = 0
    for decoder in DECODERS:
        read, said = decoded(program, decoder, path)
        said = said.splitlines()[0] if said else ""
        if read == planes and not said:
            continue
        found += 1
        least = min(len(read), len(planes))
        first = next((at for at in range(least) if read[at] != planes[at]), least)
        at = first % frame
        place = "luma %d, %d" % (at % width, at // width) if at < width * height else "chroma"
        lines.append("av1: %-14s OTHER in %s at frame %d, %s, %d of %d bytes %s" % (
            name, decoder, first // frame, place, len(read), len(planes), said))
    if not found:
        lines.append("av1: %-14s %4d x %-4d %3d frames, %8d bytes, same in both" % (
            name, width, height, len(planes) // frame, size))
    return lines, found


def facts(path):
    """The width, the height, the frames in a second and the count of the frames of a video."""
    said = ran([shutil.which("ffprobe"), "-v", "error", "-select_streams", "v:0", "-count_packets", "-show_entries",
                "stream=width,height,r_frame_rate,nb_read_packets", "-of", "default=nw=1", path]).stdout.decode()
    values = dict(line.split("=", 1) for line in said.split() if "=" in line)
    return int(values["width"]), int(values["height"]), Fraction(values["r_frame_rate"]), int(values["nb_read_packets"])


def apart(program, path, source, rate):
    """The distances of a video from its source: PSNR of the luma, PSNR of the whole, and SSIM."""
    graph = ("[0:v]settb=AVTB,setpts=N[a];[1:v]settb=AVTB,setpts=N[b];[a]split[c][d];[b]split[e][f];"
             "[c][e]psnr;[d][f]ssim")
    said = ran([program, "-hide_banner", "-r", str(rate), "-i", path, "-r", str(rate), "-i", source, "-lavfi", graph,
                "-f", "null", "-"]).stderr.decode("utf-8", "replace")
    psnr = re.search(r"PSNR y:(\S+) .*average:(\S+)", said)
    ssim = re.search(r"SSIM .*All:(\S+)", said)
    if not psnr or not ssim:
        raise RuntimeError(said.strip().splitlines()[-1])
    return float(psnr.group(1)), float(psnr.group(2)), float(ssim.group(1))


def library_curve(program, source, rate, frames, stem):
    """The sizes of libaom for the source and their PSNR of the luma, kept beside the source from the first time on."""
    kept = "%s_curve.json" % stem
    if os.path.exists(kept) and os.path.getmtime(kept) > os.path.getmtime(source):
        with open(kept, encoding="utf-8") as handle:
            return json.load(handle)

    def point(crf):
        out = "%s_aom_%d.ivf" % (stem, crf)
        ran([program, "-y", "-v", "error", "-i", source, "-c:v", "libaom-av1", "-crf", str(crf), "-b:v", "0", "-cpu-used",
             "6", "-row-mt", "1", "-g", str(int(rate * 5)), "-lag-in-frames", "0", out])
        found = (apart(program, out, source, rate)[0], os.path.getsize(out) - 32 - 12 * frames)
        os.remove(out)
        return found

    with ThreadPoolExecutor(4) as pool:
        curve = sorted(pool.map(point, CRFS))
    with open(kept, "w", encoding="utf-8") as handle:
        json.dump(curve, handle)
    return curve


def least(curve):
    """A curve without the points that take more bytes for less quality."""
    kept = []
    for luma, size in sorted(curve, reverse=True):
        if not kept or size < kept[-1][1]:
            kept.append((luma, size))
    return kept[::-1]


def size_at(curve, luma):
    """The logarithm of the bytes of a curve at the distance `luma`, on the line between the two points round it."""
    after = next((at for at in range(1, len(curve) - 1) if curve[at][0] >= luma), len(curve) - 1)
    (low, small), (high, large) = curve[after - 1], curve[after]
    return math.log(small) + (luma - low) / max(high - low, 0.001) * (math.log(large) - math.log(small))


def curve_apart(own, other):
    """The mean size of `own` beside `other` in percent, over the qualities that both have, or none."""
    own, other = least(own), least(other)
    if min(len(own), len(other)) < 2:
        return None
    low, high = max(own[0][0], other[0][0]), min(own[-1][0], other[-1][0])
    if high <= low:
        return None
    steps = [low + (high - low) * at / 50 for at in range(51)]
    return 100.0 * math.exp(sum(size_at(own, at) - size_at(other, at) for at in steps) / len(steps))


def source_made(program, path, a):
    """The clip as a file with no loss, its planes, and the stem of its files. They stay for the next run."""
    name = re.sub(r"[^A-Za-z0-9]+", "_", os.path.splitext(os.path.basename(path))[0]).strip("_").lower()
    stem = os.path.join(CLIPS, "%s_%d_%d" % (name, a.height, round(a.seconds * 1000)))
    source, planes = stem + "_source.mkv", stem + "_planes.mkv"
    if not os.path.exists(planes) or os.path.getmtime(planes) < os.path.getmtime(path):
        scale = "scale=-2:%d:flags=bicubic," % a.height if a.height else ""
        said = ran([program, "-y", "-v", "error", "-i", path, "-t", str(a.seconds), "-an", "-vf", scale + "format=bgr0",
                    "-c:v", "ffv1", source])
        if said.returncode:
            raise RuntimeError(said.stderr.decode("utf-8", "replace").strip())
        ran([program, "-y", "-v", "error", "-i", source, "-vf", SOURCE, "-c:v", "ffv1", planes])
    return name, stem, source, planes


def clip_written(program, made, quality, effort):
    """The clip through the writer at one quality. The answer is the milliseconds that the writer took, or none for a refusal."""
    _, stem, source, _ = made
    width, height, rate, _ = facts(source)
    raw = stem + ".bgra"
    if not os.path.exists(raw):
        ran([program, "-y", "-v", "error", "-i", source, "-f", "rawvideo", "-pix_fmt", "bgr0", "-fps_mode", "passthrough",
             raw])
    writer = os.path.join(QUICK, "av1_test.exe" if os.name == "nt" else "av1_test")
    result = ran([writer, raw, str(width), str(height), str(max(1, round(rate))), str(quality), str(effort)], cwd=QUICK)
    if result.returncode:
        return None
    shutil.move(raw + ".ivf", "%s_%d.ivf" % (stem, quality))
    shutil.move(raw + ".yuv", "%s_%d.yuv" % (stem, quality))
    return int(result.stdout.split()[0])


def point_checked(program, made, quality, spent):
    """One quality of a clip: its line, the count of what is not right, and its point of the curve."""
    name, stem, source, planes = made
    if spent is None:
        return "av1: %s: the writer refuses it" % name, 1, None
    own = "%s_%d" % (stem, quality)
    _, _, rate, frames = facts(source)
    lines, found = video_checked(program, own + ".ivf")
    os.remove(own + ".yuv")
    count = facts(own + ".ivf")[3]
    size = os.path.getsize(own + ".ivf") - 32 - 12 * count
    luma, every, ssim = apart(program, own + ".ivf", planes, rate)
    line = "av1: %-10s quality %3d %9d bytes, luma %.2f dB, whole %.2f dB, SSIM %.4f, %4.0f ms a frame, %d of %d frames" % (
        name, quality, size, luma, every, ssim, spent / max(1, count), count, frames)
    return "\n".join([line] + (lines if found else [])), found + (1 if count != frames else 0), (luma, size)


def check_ran(kind):
    """Whether the check av1 builds and passes, in the kind of build `kind`. A failure prints its lines."""
    built = ran([harness_cli.bash(), CHECKS, "av1"], env=dict(os.environ, REDDO_SANITIZE=kind))
    said = built.stdout.decode("utf-8", "replace")
    # the script ends with 0 where a check fails, and each check has its own line with its exit
    exits = re.findall(r"^test exit (\d+)", said, re.M)
    if built.returncode or not exits or any(code != "0" for code in exits):
        print("\n".join(line for line in said.splitlines() if "  ok " not in line))
        return False
    return True


def cmd_clips(program, a):
    """0 where each clip keeps its frames and its rate, and each decoder reads it to the planes of the writer."""
    if not check_ran("speed"):
        return 1
    os.makedirs(CLIPS, exist_ok=True)
    with ThreadPoolExecutor(4) as pool:
        made = list(pool.map(lambda path: source_made(program, path, a), a.clips))
    qualities = [a.quality] if a.quality is not None else QUALITIES
    # one after another, as the times count
    spent = {(at, quality): clip_written(program, made[at], quality, a.effort)
             for at in range(len(made)) for quality in qualities}
    for each in made:
        os.remove(each[1] + ".bgra")
    findings = 0
    with ThreadPoolExecutor(5) as pool:
        points = {key: pool.submit(point_checked, program, made[key[0]], key[1], value) for key, value in spent.items()}
        for at, (name, stem, source, planes) in enumerate(made):
            curve = []
            for quality in qualities:
                line, found, point = points[at, quality].result()
                print(line)
                findings += found
                curve += [point] if point else []
            _, _, rate, frames = facts(source)
            other = curve_apart(curve, library_curve(program, planes, rate, frames, stem))
            print("av1: %-10s %s frames in a second%s" % (
                name, rate, ", %.0f %% of the bytes of libaom at the same luma" % other if other else ""), flush=True)
    print("av1: %d clips, %d findings" % (len(made), findings))
    return 1 if findings else 0


def cmd_av1(a):
    """0 where each decoder reads each video to the planes of the writer, else 1."""
    program = shutil.which("ffmpeg")
    if not program:
        print("av1: no ffmpeg on this machine")
        return 1
    if a.clips:
        return cmd_clips(program, a)
    # the files are those of the sources as they are now
    if not check_ran(""):
        return 1
    paths = sorted(glob.glob(os.path.join(FOLDER, "*.ivf")))
    with ThreadPoolExecutor(8) as pool:
        results = list(pool.map(lambda path: video_checked(program, path), paths))
    for lines, _ in results:
        for line in lines:
            print(line)
    findings = sum(found for _, found in results)
    print("av1: %d videos, %d findings" % (len(results), findings))
    return 1 if findings else 0

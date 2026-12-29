# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""harness.py reddo2d mp4: the MP4 files of two checks played in the browsers of this machine.

The checks soundtrack and export_render write the files. A page on 127.0.0.1 reads them in Chrome and in Edge, each with
a profile of its own under build/play. The video must have its size and its length. A seek to each frame must show it.
The sound that the browser reads must be that of the AVI of the same export, sample for sample, as FLAC loses nothing."""

import http.server
import json
import os
import shutil
import struct
import subprocess
import threading

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
CHECKS = os.path.join(ROOT, "build", "reddo2d_test")
PLAY = os.path.join(ROOT, "build", "play", "mp4")
SOUND_RATE = 44100
SECONDS = 40
# the files, with 1 where the file has sound
FILES = [("soundtrack/move.mp4", 1), ("soundtrack/quiet.mp4", 0), ("export_render/move.mp4", 0)]
BROWSERS = [r"C:\Program Files\Google\Chrome\Application\chrome.exe",
            r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe",
            "/usr/bin/google-chrome", "/usr/bin/chromium", "/usr/bin/microsoft-edge",
            "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"]
PAGE = os.path.join(ROOT, "utils", "test", "mp4_page.html")


def boxes(data, path):
    """The bytes of the first box at the end of `path`, whose names go down from one box into the next."""
    at = 0
    while at + 8 <= len(data):
        size, name = struct.unpack(">I4s", data[at:at + 8])
        size = struct.unpack(">Q", data[at + 8:at + 16])[0] if size == 1 else size
        if name.decode("latin-1") == path[0]:
            inside = data[at + 8:at + size]
            return boxes(inside, path[1:]) if len(path) > 1 else inside
        at += max(size, 8)
    return b""


def avi_sound(data):
    """The samples of an AVI: each chunk of sound of its list `movi`."""
    at = data.index(b"movi") + 4
    parts = []
    while data[at:at + 4] in (b"00dc", b"00db", b"01wb"):
        size = struct.unpack("<I", data[at + 4:at + 8])[0]
        parts += [data[at + 8:at + 8 + size]] if data[at:at + 4] == b"01wb" else []
        at += 8 + size + (size & 1)
    return b"".join(parts)


def played(browser, files):
    """What the page says about each file in `browser`, and the samples of the sound that it read."""
    said = {"files": None, "sound": b""}
    done = threading.Event()
    with open(PAGE, encoding="utf-8") as handle:
        page = handle.read().replace("of FILES", "of " + json.dumps(files)).encode("utf-8")

    class Answer(http.server.BaseHTTPRequestHandler):
        """The page, the files of the checks, and what the page sends back."""

        def log_message(self, *_):
            """No line for a request."""

        def do_GET(self):
            """The page at /, and one of the files at its name."""
            name = self.path[1:]
            known = name in [entry[0] for entry in files]
            body = page
            if known:
                with open(os.path.join(CHECKS, *name.split("/")), "rb") as handle:
                    body = handle.read()
            self.send_response(200 if known or not name else 404)
            self.send_header("Content-Type", "video/mp4" if known else "text/html; charset=utf-8")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)

        def do_POST(self):
            """The samples at /sound, and the words about the files at /said."""
            body = self.rfile.read(int(self.headers["Content-Length"]))
            if self.path == "/sound":
                said["sound"] = body
            else:
                said["files"] = json.loads(body)
                done.set()
            self.send_response(204)
            self.end_headers()

    server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Answer)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    profile = os.path.join(PLAY, os.path.basename(browser).split(".")[0])
    os.makedirs(profile, exist_ok=True)
    program = subprocess.Popen([browser, "--headless=new", "--disable-gpu", "--no-first-run",
                                "--remote-debugging-port=0", "--user-data-dir=" + profile,
                                "http://127.0.0.1:%d/" % server.server_port],
                               stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    done.wait(SECONDS)
    program.terminate()
    program.wait()
    server.shutdown()
    return said


def file_findings(name, sounds, met, sound):
    """What is wrong with the file `name` as a browser met it."""
    with open(os.path.join(CHECKS, *name.split("/")), "rb") as handle:
        data = handle.read()
    if "error" in met:
        return ["%s: %s" % (name, met["error"])]
    findings = []
    head = boxes(data, ["moov", "mvhd"])
    rate, length = struct.unpack(">II", head[12:20])
    image = boxes(data, ["moov", "trak", "mdia", "minf", "stbl", "stsd"])
    sides = struct.unpack(">HH", image[40:44])
    frames = struct.unpack(">I", boxes(data, ["moov", "trak", "mdia", "minf", "stbl", "stsz"])[8:12])[0]
    if (met["width"], met["height"]) != sides:
        findings.append("%s: %d by %d pixels, and the file has %d by %d" % (name, met["width"], met["height"], *sides))
    if abs(met["duration"] - length / rate) > 0.05:
        findings.append("%s: %.3f seconds, and the file has %.3f" % (name, met["duration"], length / rate))
    if len(set(met["sums"])) < min(frames, 40) // 2:
        findings.append("%s: %d of %d frames differ" % (name, len(set(met["sums"])), frames))
    if sounds:
        with open(os.path.join(CHECKS, *name.replace(".mp4", ".avi").split("/")), "rb") as handle:
            given = avi_sound(handle.read())
        # a browser can put empty samples after the last one
        if not given or sound[:len(given)] != given or any(sound[len(given):]):
            findings.append("%s: the sound has %d bytes, and the AVI has %d others" % (name, len(sound), len(given)))
    print("mp4:   %-24s %4d x %-4d %7.3f s, %2d frames, %2d pictures%s" % (
        name, met["width"], met["height"], met["duration"], frames, len(set(met["sums"])),
        ", %d samples as in the AVI" % (len(sound) // 4) if sounds and not findings else ""))
    return findings


def cmd_mp4(_):
    """0 where each browser plays the files of the checks as they are, else 1."""
    if not all(os.path.exists(os.path.join(CHECKS, *name.split("/"))) for name, _ in FILES):
        print("mp4: no files. Run `harness.py reddo2d check soundtrack export_render` first.")
        return 1
    files = []
    for name, sounds in FILES:
        with open(os.path.join(CHECKS, *name.split("/")), "rb") as handle:
            files.append((name, sounds, struct.unpack(">I", boxes(handle.read(), ["moov", "mvhd"])[12:16])[0]))
    browsers = [path for path in BROWSERS if os.path.exists(path)]
    findings = [] if browsers else ["no browser on this machine"]
    for browser in browsers:
        print("mp4: " + os.path.basename(browser))
        said = played(browser, files)
        if said["files"] is None:
            findings.append("%s: no answer in %d seconds" % (os.path.basename(browser), SECONDS))
            continue
        for (name, sounds, _), met in zip(files, said["files"]):
            findings += file_findings(name, sounds, met, said["sound"])
    shutil.rmtree(PLAY, ignore_errors=True)
    for finding in findings:
        print("mp4: " + finding)
    print("mp4: %d browsers, %d files, %d findings" % (len(browsers), len(FILES), len(findings)))
    return 1 if findings else 0

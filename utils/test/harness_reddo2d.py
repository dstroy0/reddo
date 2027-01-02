# orior - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""harness.py reddo2d: the checks of the sprite engine and its demo. The source group gains the checks of a change.

    `harness.py reddo2d check [name...]`  each *_test.c under utils/test/src/includes/reddo/reddo2d, or those named.
    `harness.py reddo2d reddo [name...]`    each *_test.c under utils/test/src/ui/reddo, or those named.
    `harness.py reddo2d audio [name...]`    each *_test.c under utils/test/src/includes/reddo/audio, or those named.
    `harness.py reddo2d physics [name...]`  each *_test.c under utils/test/src/includes/reddo/physics, or those named.
    `harness.py reddo2d music [name...]`    each *_test.c under utils/test/src/includes/reddo/music, or those named.
    `harness.py reddo2d pixel [name...]`    each *_test.c under utils/test/src/includes/reddo/pixel, or those named.

    `harness.py reddo2d studio [name...]` the pixel studio built, and the macros of examples/pixel played by it. Each
                                          picture must be the same as that of the repository.
    `harness.py reddo2d web`              the module of the web player built, and its checks run under node.

    `harness.py reddo2d demo`             the demo game built, and played to its end from its replay.
    `harness.py reddo2d lights [--at S]`  the lights example played from its replay on the harness's display, and its
                                          window pictured after S seconds to build/harness/lights.png. `--game` plays
                                          another game named lights from the same replay.
    `harness.py reddo2d close`            the demo opened in the editor of the main program, and its window closed by the
                                          button of its caption.
    `harness.py reddo2d full`             the checks of each part and of the web player, the main program, the
                                          player and the demo, with one summary.

    `harness.py source cross FILE...`     each file compiled for Linux on x86_64 and aarch64 and for macOS on arm64.
    `harness.py source prose`             the comment check of utils/maint/prose, its findings in the changed files.
    `harness.py source names`             the lines that the change adds, searched for the names that the tree bans.

A child's output streams through the harness's own. The log of the call under build/harness/log thus holds it."""

import hashlib
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))

from utils.tools import findroot  # noqa: E402

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import harness_ac3  # noqa: E402
import harness_armature  # noqa: E402
import harness_assets  # noqa: E402
import harness_convert  # noqa: E402
import harness_level  # noqa: E402
import harness_merge  # noqa: E402
import harness_rooms  # noqa: E402
import harness_events  # noqa: E402
import harness_godot  # noqa: E402
import harness_playable  # noqa: E402
import harness_frames  # noqa: E402
import harness_turned  # noqa: E402
import harness_cli  # noqa: E402
import harness_lz4  # noqa: E402
import harness_mp4  # noqa: E402
import harness_mpeg4  # noqa: E402
import harness_music  # noqa: E402
import harness_pixel  # noqa: E402
import harness_look  # noqa: E402
import harness_pace  # noqa: E402
import harness_sounds  # noqa: E402
import harness_spine  # noqa: E402
import harness_webp  # noqa: E402
import harness_prores  # noqa: E402
import harness_av1  # noqa: E402
import harness_vp8  # noqa: E402
import harness_webm  # noqa: E402
import harness_webp_read  # noqa: E402

ROOT = findroot.root()
REDDO2D_CHECKS = os.path.join(ROOT, "utils", "test", "src", "includes", "reddo", "reddo2d", "reddo2d_test.sh")
REDDO_CHECKS = os.path.join(ROOT, "utils", "test", "src", "ui", "reddo", "reddo_test.sh")
AUDIO_CHECKS = os.path.join(ROOT, "utils", "test", "src", "includes", "reddo", "audio", "audio_test.sh")
PHYSICS_CHECKS = os.path.join(ROOT, "utils", "test", "src", "includes", "reddo", "physics", "physics_test.sh")
PIXEL_CHECKS = os.path.join(ROOT, "utils", "test", "src", "includes", "reddo", "pixel", "pixel_test.sh")
MUSIC_CHECKS = os.path.join(ROOT, "utils", "test", "src", "includes", "reddo", "music", "music_test.sh")
WEB_CHECKS = os.path.join(ROOT, "utils", "test", "src", "includes", "reddo", "web", "web_test.sh")
REDDO_BUILD = os.path.join(ROOT, "ui", "reddo", "build.sh")
GAME_BUILD = os.path.join(ROOT, "ui", "reddo_player", "build.sh")
PIXEL_BUILD = os.path.join(ROOT, "ui", "reddo_pixel", "build.sh")
MUSIC_BUILD = os.path.join(ROOT, "ui", "reddo_music", "build.sh")
MUSIC_BUILD = os.path.join(ROOT, "ui", "reddo_music", "build.sh")
DEMO_GAME = os.path.join(ROOT, "examples", "reddo2d", "demo.game")
DEMO_FOLDER = os.path.join(ROOT, "build", "demo_try")
CLOSE_FOLDER = os.path.join(ROOT, "build", "close_try")
# the middle of the close button at 100 percent, from the right side of the window and from its top
CLOSE_PLACE = (20, 21)
DOCS_CHECK = os.path.join(ROOT, "utils", "maint", "prose", "docs_check")
COVERAGE = os.path.join(ROOT, "build", "sonarqube", "coverage.xml")
MACOS_SDK = os.path.join(ROOT, "build", "sdk", "MacOSX14.5.sdk")
CROSS_TARGETS = ("x86_64-linux-gnu", "aarch64-linux-gnu", "arm64-apple-macos14")
# The words of the house that a cross compile turns on, and the defines and folders of MMgr that a source reads
CROSS_WORDS = ["-std=c11", "-fsyntax-only", "-Wall", "-Wextra", "-Wconversion", "-Wsign-conversion", "-Wshorten-64-to-32",
               "-Wdouble-promotion", "-Wfloat-conversion", "-I", "deps/mmgr/include", "-I", "deps/mmgr/src",
               "-I", "deps/embedded_types/include", "-DMMGR_ENABLE_DMA=0", "-DMMGR_ENABLE_EXTRAM=0",
               "-DMMGR_ALIGN_BYTES=32", "-DMMGR_ENABLE_HW_MEM_CAPACITY_CB=1",
               "-I", "includes", "-I", "deps/export/includes", "-I", "deps/window/includes",
               "-include", "ui/reddo/reddo_owners.h", "-DBLOCK_PARTS_OWN(part_)=part_(DIALOG,1u)"]
# A warning that the house style gives and keeps: a compound literal names the fields that it sets, and no others
CROSS_HOUSE = "missing field"
# The names that the tree bans, each as its length and the SHA-256 of its lower case. The file holds no name
BANNED_NAMES = ((6, "c857d09db23e6822e3600bc06ad8d58f92ed62bc8efd81c753f77048662cb97d"),
                (9, "c70eca6b0f88f44d81a41311647e50fda1ac454ec04ffd442b0eb4743a993131"))
# The play of the demo. Enter skips the intro. Player 1 walks in and jabs, and player 2 guards. Then come a kick, a dash,
# a jump with a dive kick, and a grab. Each line is a tick, a key and its change
DEMO_REPLAY = ("replay stick_fighter", "1 key Enter pressed", "2 key Enter released", "10 key D pressed",
               "60 key D released", "70 key F pressed", "71 key F released",
               "90 key U pressed", "100 key H pressed", "101 key H released", "130 key U released", "140 key G pressed",
               "141 key G released", "180 key R pressed", "181 key R released", "230 key W pressed", "238 key H pressed",
               "239 key H released", "246 key W released", "300 key T pressed", "301 key T released",
               "330 key Left pressed", "360 key Left released", "362 key K pressed", "363 key K released",
               "420 key S pressed", "425 key G pressed", "426 key G released", "460 key S released",
               "520 key E pressed", "521 key E released", "600 key J pressed", "601 key J released")
LIGHTS_GAME = os.path.join(ROOT, "examples", "reddo2d", "lights.game")
LIGHTS_FOLDER = os.path.join(ROOT, "build", "lights_try")
PACKAGE_FOLDER = os.path.join(ROOT, "build", "package_try")
# The walk of the lights example: Raze walks left, then turns right to the statue. The last line ends the game
LIGHTS_REPLAY = ("replay lights", "20 key A pressed", "40 key A released", "50 key D pressed", "51 key D released",
                 "1800 key Escape pressed")

# The numbers of Windows. First is the message that a window answers with no work. Then come the message of a change of
# the settings, and the setting of the animations. Last is the command of the system menu, with its minimize and its
# restore. The button of a window in the taskbar sends the same commands
WM_NULL = 0x0000
WM_SETTINGCHANGE = 0x001A
SPI_SETCLIENTAREAANIMATION = 0x1043
WM_SYSCOMMAND = 0x0112
SC_MINIMIZE = 0xF020
SC_RESTORE = 0xF120
# the name of the step that minimizes the window
MINIMIZE_STEP = "the minimize"


def checks_ran(script, names, label):
    """The checks of `script` run, each one that `names` gives or every one, and their count printed. The exit code

    A script that ends with no check fails, and the call prints its exit code"""
    seen = []
    code = harness_cli.streamed([harness_cli.bash(), script, *names], seen=seen, env=harness_cli.suite_env())
    failed, failing, exits = harness_cli.checks_summed(label, "".join(seen), code)
    if not exits:
        print("%s: the script ran no check, exit %d" % (label, code), flush=True)
        return code or 1
    return code or (1 if (failed or failing) else 0)


def cmd_check(a):
    """The checks of reddo2d, each *_test.c under utils/test/src/includes/reddo/reddo2d, or those named"""
    return checks_ran(REDDO2D_CHECKS, a.names, "reddo2d check")


def cmd_reddo(a):
    """The checks of reddo, each *_test.c under utils/test/src/ui/reddo, or those named"""
    return checks_ran(REDDO_CHECKS, a.names, "reddo check")


def cmd_audio(a):
    """The checks of the sound, each *_test.c under utils/test/src/includes/reddo/audio, or those named"""
    return checks_ran(AUDIO_CHECKS, a.names, "audio check")


def cmd_physics(a):
    """The checks of physics, each *_test.c under utils/test/src/includes/reddo/physics, or those named"""
    return checks_ran(PHYSICS_CHECKS, a.names, "physics check")


def cmd_pixel(a):
    """The checks of the pixel studio, each *_test.c under utils/test/src/includes/reddo/pixel, or those named"""
    return checks_ran(PIXEL_CHECKS, a.names, "pixel check")


def music_window(names):
    """The music studio built, and its window driven with the layouts `names`, or each one"""
    code = harness_cli.streamed([harness_cli.bash(), MUSIC_BUILD])
    path = game_program("music", "reddo_music") if code == 0 else None
    return harness_music.window_checked(path, names) if path else (code or 1)


def cmd_music(a):
    """The checks of the music studio, each *_test.c under utils/test/src/includes/reddo/music, or those named. `window`
    builds the studio and drives its window (harness_music.py)"""
    if a.names[:1] == ["window"]:
        return music_window(a.names[1:])
    return checks_ran(MUSIC_CHECKS, a.names, "music check")


def cmd_web(a):
    """The module of the web player built, and its checks under node"""
    return harness_cli.streamed([harness_cli.bash(), WEB_CHECKS])


def game_program(label, name="reddo_player"):
    """The path of the program `name` of the host, the player by default, or None where it is not there.

    The call prints the miss under `label`"""
    target, suffix = harness_cli.host_target()
    counted = ["coverage"] if os.environ.get("REDDO_SANITIZE") == "coverage" else []
    program = os.path.join(ROOT, "build", "cli", target, *counted, harness_cli.program_name(ROOT, name) + suffix)
    if os.path.isfile(program):
        return program
    print("%s: %s is not there. Run `harness.py reddo2d full` or ui/%s/build.sh" %
          (label, os.path.relpath(program, ROOT), name), flush=True)
    return None


def studio_program():
    """The path of the pixel studio of the host, or None where it is not there"""
    return game_program("studio", "reddo_pixel")


def cmd_studio(a):
    """The pixel studio built, and the macros of examples/pixel, or those named, played and compared"""
    return harness_pixel.ran(a.names, PIXEL_BUILD, studio_program)


def cmd_demo(a):
    """The player built, and the demo game played in its window from its replay. The run passes where the game
    plays each step of the replay to its end. The replay has the inputs alone, and the check `game_digest` compares the
    digests of the steps"""
    code = harness_cli.streamed([harness_cli.bash(), GAME_BUILD])
    if code:
        return code
    program = game_program("demo")
    if not program:
        return 1
    os.makedirs(DEMO_FOLDER, exist_ok=True)
    replay = os.path.join(DEMO_FOLDER, "demo.replay")
    with open(replay, "w", encoding="utf-8", newline="\n") as handle:
        handle.write("\n".join(DEMO_REPLAY) + "\n")
    code = harness_cli.streamed([program, DEMO_GAME, "--replay", replay])
    print("demo: exit %d, %s" % (code, "a step failed" if code else "each step played"), flush=True)
    return code


def window_kept(process, handle):
    """Whether the game of `process` runs after its window `handle` gets a change of the settings, minimizes and
    restores. Each of them is an event that the system gives the game. A host that is not Windows sends none, and the
    answer is True"""
    if os.name != "nt":
        return True
    import ctypes
    import time

    user32 = ctypes.windll.user32
    user32.SendMessageTimeoutW.argtypes = (ctypes.c_void_p, ctypes.c_uint, ctypes.c_size_t, ctypes.c_ssize_t,
                                           ctypes.c_uint, ctypes.c_uint, ctypes.c_void_p)
    user32.PostMessageW.argtypes = (ctypes.c_void_p, ctypes.c_uint, ctypes.c_size_t, ctypes.c_ssize_t)
    user32.IsIconic.argtypes = (ctypes.c_void_p,)
    steps = (("the change of the settings",
              lambda: user32.SendMessageTimeoutW(handle, WM_SETTINGCHANGE, SPI_SETCLIENTAREAANIMATION, 0, 0, 1000,
                                                 None)),
             (MINIMIZE_STEP, lambda: user32.PostMessageW(handle, WM_SYSCOMMAND, SC_MINIMIZE, 0)),
             ("the restore", lambda: user32.PostMessageW(handle, WM_SYSCOMMAND, SC_RESTORE, 0)))
    for name, step in steps:
        step()
        time.sleep(0.5)
        # Windows keeps a program that faults for some seconds before its exit. A message to its window then waits for
        # the exit, and Windows can answer it as the program ends. Thus the answer counts only while the program runs
        answered = user32.SendMessageTimeoutW(handle, WM_NULL, 0, 0, 0, 10000, None)
        time.sleep(0.5)
        shown = user32.IsIconic(handle) == (1 if name == MINIMIZE_STEP else 0)
        if answered and shown and (process.poll() is None):
            continue
        try:
            print("lights: the game ended at %s, exit 0x%08X" % (name, process.wait(timeout=5) & 0xFFFFFFFF),
                  flush=True)
        except subprocess.TimeoutExpired:
            print("lights: the window does not take %s" % name, flush=True)
        return False
    print("lights: the game runs after a change of the settings, a minimize and a restore", flush=True)
    return True


def cmd_lights(a):
    """The lights example played in its window from its replay. The window goes onto the harness's display, and after
    `at` seconds its pixels go to build/harness/NAME.png. Then the harness ends the game. The output of the game goes
    to build/lights_try/lights.log, and the harness prints that log where the window does not show.

    On Windows the harness then sends the window a change of the settings of the system, minimizes it and restores it.
    The game must run after them"""
    import time

    import harness_window

    program = game_program("lights")
    if not program:
        return 1
    os.makedirs(LIGHTS_FOLDER, exist_ok=True)
    replay = os.path.join(LIGHTS_FOLDER, "lights.replay")
    with open(replay, "w", encoding="utf-8", newline="\n") as handle:
        handle.write("\n".join(LIGHTS_REPLAY) + "\n")
    log = os.path.join(LIGHTS_FOLDER, "lights.log")
    with open(log, "wb") as output:
        process = subprocess.Popen([program, a.game, "--replay", replay], cwd=ROOT, stdin=subprocess.DEVNULL,
                                   stdout=output, stderr=output)
    try:
        if not harness_window.window_placed(process.pid, a.display, titled=False):
            with open(log, encoding="utf-8", errors="replace") as written:
                print(written.read(), end="", flush=True)
            return 1
        time.sleep(a.at)
        found = harness_window.window_of(process.pid)
        if not found:
            return 1
        _, handle, rect = found
        path = harness_window.shot_path(a.to)
        width, height = harness_window.shot_written(handle, rect, 0, 0, path)
        print("lights: shot %d x %d: %s" % (width, height, path), flush=True)
        return 0 if window_kept(process, handle) else 1
    finally:
        if process.poll() is None:
            process.terminate()
            process.wait(timeout=10)


def cmd_close(a):
    """The demo opened in the editor of the main program, and its window closed by the button of its caption. The press
    closes the window while the program is at work on that input. The program must end with 0. Its settings go to
    build/close_try, and not to those of the person"""
    import time

    import harness_window

    program = game_program("close", "reddo")
    if not program:
        return 1
    os.makedirs(CLOSE_FOLDER, exist_ok=True)
    log = os.path.join(CLOSE_FOLDER, "close.log")
    with open(log, "wb") as output:
        process = subprocess.Popen([program, DEMO_GAME], cwd=ROOT, stdin=subprocess.DEVNULL, stdout=output,
                                   stderr=output, env=dict(os.environ, REDDO_HOME=CLOSE_FOLDER))
    try:
        found = harness_window.window_placed(process.pid, a.display, titled=False) and harness_window.window_of(process.pid)
        if not found:
            with open(log, encoding="utf-8", errors="replace") as written:
                print(written.read(), end="", flush=True)
            return 1
        _, handle, rect = found
        time.sleep(a.at)
        harness_window.screen().pointer_sent(handle, rect[2] - rect[0] - CLOSE_PLACE[0], CLOSE_PLACE[1], True, True)
        try:
            code = process.wait(timeout=20)
        except subprocess.TimeoutExpired:
            print("close: the window did not close", flush=True)
            return 1
        print("close: the program ended with %d" % code, flush=True)
        return 0 if code == 0 else 1
    finally:
        if process.poll() is None:
            process.terminate()
            process.wait(timeout=10)


def cmd_webp_read(a):
    """The files of the library of WebP written, then the check of the reader over them"""
    print("webp-read: %d files of the library" % harness_webp_read.references_written(), flush=True)
    return checks_ran(REDDO2D_CHECKS, ["webp_read"], "webp-read")


def cmd_package(a):
    """The game packaged as one program into a folder with no other file, and started there. The window goes onto the
    harness's display, and after `at` seconds its pixels go to build/harness/NAME.png. Then the harness ends the game.
    The output of the program goes to build/package_try/package.log, and the harness prints it where no window shows"""
    import shutil
    import time

    import harness_window

    player = game_program("package")
    if not player:
        return 1
    suffix = os.path.splitext(player)[1]
    editor = os.path.join(os.path.dirname(player), harness_cli.program_name(ROOT, "reddo") + suffix)
    shutil.rmtree(PACKAGE_FOLDER, ignore_errors=True)
    folder = os.path.join(PACKAGE_FOLDER, "alone")
    os.makedirs(folder)
    program = os.path.join(folder, os.path.splitext(os.path.basename(a.game))[0] + suffix)
    code = harness_cli.streamed([editor, "package", a.game, program])
    if code:
        return code
    log = os.path.join(PACKAGE_FOLDER, "package.log")
    with open(log, "wb") as output:
        process = subprocess.Popen([program], cwd=folder, stdin=subprocess.DEVNULL, stdout=output, stderr=output)
    try:
        if not harness_window.window_placed(process.pid, a.display, titled=False):
            with open(log, encoding="utf-8", errors="replace") as written:
                print(written.read(), end="", flush=True)
            return 1
        time.sleep(a.at)
        found = harness_window.window_of(process.pid)
        if not found:
            return 1
        _, handle, rect = found
        path = harness_window.shot_path(a.to)
        width, height = harness_window.shot_written(handle, rect, 0, 0, path)
        print("package: %d bytes, shot %d x %d: %s" % (os.path.getsize(program), width, height, path), flush=True)
        return 0
    finally:
        if process.poll() is None:
            process.terminate()
            process.wait(timeout=10)


def cmd_full(a):
    """The checks of physics, of the pixel studio, of reddo2d, of reddo, of the sound, of the music studio and of the
    web player. Then the main program and the player built, and the demo played. Each step runs where the steps before it
    pass, and one summary follows"""
    steps = (("physics check", lambda: checks_ran(PHYSICS_CHECKS, [], "physics check")),
             ("pixel check", lambda: checks_ran(PIXEL_CHECKS, [], "pixel check")),
             ("reddo2d check", lambda: checks_ran(REDDO2D_CHECKS, [], "reddo2d check")),
             ("reddo check", lambda: checks_ran(REDDO_CHECKS, [], "reddo check")),
             ("audio check", lambda: checks_ran(AUDIO_CHECKS, [], "audio check")),
             ("music check", lambda: checks_ran(MUSIC_CHECKS, [], "music check")),
             ("web check", lambda: cmd_web(a)),
             ("reddo build", lambda: harness_cli.streamed([harness_cli.bash(), REDDO_BUILD])),
             ("player build", lambda: harness_cli.streamed([harness_cli.bash(), GAME_BUILD])),
             ("pixel studio", lambda: harness_pixel.ran([], PIXEL_BUILD, studio_program)),
             ("music studio", lambda: harness_cli.streamed([harness_cli.bash(), MUSIC_BUILD])),
             ("demo", lambda: cmd_demo(a)))
    results = []
    for name, step in steps:
        code = step()
        results.append((name, code))
        if code:
            break
    print("\n== reddo2d full", flush=True)
    for name, code in results:
        print("%-24s %s" % (name, "pass" if code == 0 else "exit %d" % code), flush=True)
    return max((code for _, code in results), default=0)


def cmd_coverage(a):
    """The checks of physics, of the sound, of the two studios, of reddo2d and of reddo built with counters and run. The two
    studios and the player then run with counters too, and their own checks drive them. The counts go to
    build/sonarqube/coverage.xml through gcovr, in the format of SonarQube. A check that fails leaves the report whole.
    The counts of an earlier run go first"""
    objects = os.path.join(ROOT, "build", "check_objects_coverage")
    for folder, _, names in os.walk(objects):
        for name in names:
            if name.endswith(".gcda"):
                os.remove(os.path.join(folder, name))
    os.environ["REDDO_SANITIZE"] = "coverage"
    steps = ((PHYSICS_CHECKS, "physics check"), (AUDIO_CHECKS, "audio check"), (PIXEL_CHECKS, "pixel check"),
             (MUSIC_CHECKS, "music check"), (REDDO2D_CHECKS, "reddo2d check"), (REDDO_CHECKS, "reddo check"))
    code = max(checks_ran(script, [], label) for script, label in steps)
    code = max(code, harness_pixel.ran([], PIXEL_BUILD, studio_program),
               harness_pixel.ran(["window"], PIXEL_BUILD, studio_program), music_window([]), cmd_demo(a))
    os.makedirs(os.path.dirname(COVERAGE), exist_ok=True)
    # a report that the merge does not write is a failure too
    merged = subprocess.run([sys.executable, "-m", "gcovr", "--root", ".", "--gcov-executable", "llvm-cov gcov",
                             "--filter", "includes/", "--filter", "ui/", "--gcov-suspicious-hits-threshold=0",
                             "--merge-mode-functions=merge-use-line-min", "-j", str(os.cpu_count() or 4), "--sonarqube",
                             os.path.relpath(COVERAGE, ROOT), "--print-summary", objects], cwd=ROOT,
                            capture_output=True, text=True, encoding="utf-8", errors="replace")
    print("\n".join((merged.stdout + merged.stderr).splitlines()[-8:]), flush=True)
    return code or merged.returncode


def cmd_cross(a):
    """Each file compiled for syntax alone on each cross target, with every warning of the house. The macOS target
    reads the SDK under build/sdk. Where the SDK is not there, the run leaves that target out and says so"""
    resources = subprocess.run(["clang", "-print-resource-dir"], capture_output=True, text=True, encoding="utf-8", errors="replace").stdout.strip()
    found = 0
    for target in CROSS_TARGETS:
        if "apple" in target:
            if not os.path.isdir(MACOS_SDK):
                print("cross: %s left out, %s is not there" % (target, os.path.relpath(MACOS_SDK, ROOT)), flush=True)
                continue
            extra = ["-isysroot", MACOS_SDK]
        else:
            extra = ["-nostdinc", "-isystem", os.path.join(resources, "include")]
        for path in a.files:
            done = subprocess.run(["clang", "--target=" + target, *extra, *CROSS_WORDS, path], cwd=ROOT,
                                  capture_output=True, text=True, encoding="utf-8", errors="replace")
            for line in done.stderr.splitlines():
                if re.search(r"\b(error|warning):", line) and CROSS_HOUSE not in line:
                    print("%s %s" % (target, line), flush=True)
                    found += 1
    print("cross: %d files, %d findings" % (len(a.files), found), flush=True)
    return 1 if found else 0


def changed_files():
    """The files that the change touches, by their paths from the top. They are each file that differs from HEAD, and
    each new file that git does not ignore"""
    listed = subprocess.run(["git", "diff", "--name-only", "HEAD"], cwd=ROOT, capture_output=True, text=True, encoding="utf-8", errors="replace").stdout
    new = subprocess.run(["git", "ls-files", "--others", "--exclude-standard"], cwd=ROOT, capture_output=True,
                         text=True, encoding="utf-8", errors="replace").stdout
    return sorted(set(line for line in (listed + new).splitlines() if line))


def cmd_prose(a):
    """The comment check of utils/maint/prose run over the files that `files` names, or over the tree for the changed
    files. The run prints each finding in those files. A check that stops before its count is a failure"""
    files = a.files or changed_files()
    done = subprocess.run([sys.executable, DOCS_CHECK, *(os.path.join(ROOT, name) for name in a.files)], cwd=ROOT, capture_output=True, text=True, encoding="utf-8", errors="replace")
    if "file(s) checked" not in done.stdout + done.stderr:
        print("prose: the check stopped with exit %d\n%s" % (done.returncode, done.stderr[-2000:]), flush=True)
        return 1
    # a finding names its file and one line of it, and a block that the check leaves out has a range of lines
    ends = re.compile("/(?:" + "|".join(re.escape(name.replace("\\", "/")) for name in files) + r"):\d+: ")
    found = [line for line in (done.stdout + done.stderr).splitlines() if ends.search(line.replace("\\", "/"))]
    for line in found:
        print(line, flush=True)
    print("prose: %d files, %d findings" % (len(files), len(found)), flush=True)
    return 1 if found else 0


def banned_in(text):
    """Whether `text` holds a name that the tree bans, in any case"""
    lowered = text.lower()
    for length, digest in BANNED_NAMES:
        for start in range(0, len(lowered) - length + 1):
            if hashlib.sha256(lowered[start:start + length].encode("utf-8")).hexdigest() == digest:
                return True
    return False


def cmd_names(a):
    """The lines that the change adds, and the paths of its files, searched for the names that the tree bans. A new
    file counts whole"""
    found = 0
    added = subprocess.run(["git", "diff", "HEAD", "--unified=0"], cwd=ROOT, capture_output=True, text=True,
                           encoding="utf-8", errors="replace").stdout
    for line in added.splitlines():
        if line.startswith("+") and not line.startswith("+++") and banned_in(line):
            print("names: %s" % line, flush=True)
            found += 1
    new = subprocess.run(["git", "ls-files", "--others", "--exclude-standard"], cwd=ROOT, capture_output=True,
                         text=True, encoding="utf-8", errors="replace").stdout.splitlines()
    for name in changed_files():
        if banned_in(name):
            print("names: the path %s" % name, flush=True)
            found += 1
    for name in new:
        path = os.path.join(ROOT, name)
        if not os.path.isfile(path):
            continue
        with open(path, encoding="utf-8", errors="replace") as handle:
            for number, line in enumerate(handle, 1):
                if banned_in(line):
                    print("names: %s:%d" % (name, number), flush=True)
                    found += 1
    print("names: %d findings" % found, flush=True)
    return 1 if found else 0


def register(sub):
    """The reddo2d group's commands added to harness.py's subparsers"""
    group = sub.add_parser("reddo2d", help="the checks of the sprite engine, its demo, and the full run of both")
    reddo2d = group.add_subparsers(dest="command", required=True)
    p = reddo2d.add_parser("check", help="each *_test.c under utils/test/src/includes/reddo/reddo2d, or those named")
    p.add_argument("names", nargs="*", help="checks by name, pose or edit")
    p.set_defaults(fn=cmd_check)
    p = reddo2d.add_parser("reddo", help="each *_test.c under utils/test/src/ui/reddo, or those named")
    p.add_argument("names", nargs="*", help="checks by name")
    p.set_defaults(fn=cmd_reddo)
    p = reddo2d.add_parser("audio", help="each *_test.c under utils/test/src/includes/reddo/audio, or those named")
    p.add_argument("names", nargs="*")
    p.set_defaults(fn=cmd_audio)
    p = reddo2d.add_parser("physics", help="each *_test.c under utils/test/src/includes/reddo/physics, or those named")
    p.add_argument("names", nargs="*", help="checks by name")
    p.set_defaults(fn=cmd_physics)
    p = reddo2d.add_parser("pixel", help="each *_test.c under utils/test/src/includes/reddo/pixel, or those named")
    p.add_argument("names", nargs="*", help="checks by name")
    p.set_defaults(fn=cmd_pixel)
    p = reddo2d.add_parser("music", help="each *_test.c under utils/test/src/includes/reddo/music, or those named")
    p.add_argument("names", nargs="*", help="checks by name")
    p.set_defaults(fn=cmd_music)
    p = reddo2d.add_parser("studio", help="the macros of examples/pixel played by the pixel studio, and compared")
    p.add_argument("names", nargs="*", help="macros by name, or window for the window driven on the display")
    p.set_defaults(fn=cmd_studio)
    p = reddo2d.add_parser("web", help="the module of the web player built, and its checks run under node")
    p.set_defaults(fn=cmd_web)
    p = reddo2d.add_parser("webp", help="the files of the check webp read by libwebp, with their sizes beside its own")
    p.set_defaults(fn=harness_webp.cmd_webp)
    p = reddo2d.add_parser("webp-read", help="files of libwebp written, and the check webp_read over them")
    p.set_defaults(fn=cmd_webp_read)
    p = reddo2d.add_parser("vp8", help="the videos of the check vp8_video read by ffmpeg to the same planes")
    p.set_defaults(fn=harness_vp8.cmd_vp8)
    p = reddo2d.add_parser("av1", help="the videos of the check av1 read by two decoders to the same planes, or real "
                           "clips written and compared with their source and with libaom")
    p.add_argument("clips", nargs="*", help="video files that ffmpeg reads")
    p.add_argument("--quality", type=int, help="0 to 100, or four of them where it is not there")
    p.add_argument("--effort", type=int, default=4, help="0 to 6")
    p.add_argument("--seconds", type=float, default=2.0, help="the length of each clip that goes through")
    p.add_argument("--height", type=int, default=0, help="the height to scale a clip to, 0 for its own")
    p.set_defaults(fn=harness_av1.cmd_av1)
    p = reddo2d.add_parser("ac3", help="the streams of the check ac3 read again and compared with their sound")
    p.set_defaults(fn=harness_ac3.cmd_ac3)
    p = reddo2d.add_parser("webm", help="the file of the check webm read by ffmpeg")
    p.set_defaults(fn=harness_webm.cmd_webm)
    p = reddo2d.add_parser("mp4", help="the MP4 files of the checks soundtrack and export_render played in the "
                           "browsers of this machine")
    p.set_defaults(fn=harness_mp4.cmd_mp4)
    p = reddo2d.add_parser("mpeg4", help="the videos of the check mpeg4 read by the reader of Windows")
    p.set_defaults(fn=harness_mpeg4.cmd_mpeg4)
    p = reddo2d.add_parser("prores", help="the frames of the check prores read by ffmpeg")
    p.set_defaults(fn=harness_prores.cmd_prores)
    p = reddo2d.add_parser("lz4", help="the blocks of the check lz4 read by the library of LZ4, with their sizes beside its own")
    p.set_defaults(fn=harness_lz4.cmd_lz4)
    p = reddo2d.add_parser("spine", help="each skeleton of Spine under a folder through reddo and back")
    p.add_argument("folder", help="a folder with JSON and binary files of Spine")
    p.add_argument("--only", default="", help="a part of the path of the files that go")
    p.add_argument("--most", type=int, default=40, help="the refusals and the kinds of differences to print")
    p.set_defaults(fn=harness_spine.cmd_spine)
    for program, files in (("tiled", "TMX, TSX and TX"), ("aseprite", "ASEPRITE and ASE"), ("gamemaker", "YY"),
                           ("ldtk", "LDTK and LDTKL"), ("dragonbones", "_ske.json and _tex.json"), ("tiled_json", "TMJ, TSJ and TJ"),
                           ("texturepacker", "JSON atlas"), ("starling", "XML atlas"), ("cocos", "PLIST atlas"), ("bmfont", "FNT"), ("phaser", "PCT"), ("godot", "TSCN and TRES"), ("defold", "Defold"), ("rpgmaker", "RPG Maker"), ("renpy", "Ren'Py")):
        p = reddo2d.add_parser(program, help="each file of %s under a folder through reddo and back" % program)
        p.add_argument("folder", help="a folder with %s files" % files)
        p.add_argument("--only", default="", help="a part of the path of the files that go")
        p.add_argument("--most", type=int, default=40, help="the refusals and the differences to print")
        p.set_defaults(fn=harness_assets.cmd_assets, program=program)
    p = reddo2d.add_parser("armature", help="each skeleton of DragonBones under a folder as a skeleton of reddo, with its poses compared")
    p.add_argument("folder", help="a folder with _ske.json files")
    p.add_argument("--only", default="", help="a part of the path of the files that go")
    p.add_argument("--most", type=int, default=40, help="the faults to print")
    p.set_defaults(fn=harness_armature.cmd_armature)
    p = reddo2d.add_parser("convert", help="each project of LDtk and of GameMaker under a folder to Tiled, with each tile compared")
    p.add_argument("folder", help="a folder with LDTK or YYP files")
    p.add_argument("--only", default="", help="a part of the names of the files that go")
    p.add_argument("--most", type=int, default=40, help="the faults to print")
    p.set_defaults(fn=harness_convert.cmd_convert)
    p = reddo2d.add_parser("rooms", help="each project of GameMaker with its rooms changed in Tiled, loaded by ResourceTool of GameMaker")
    p.add_argument("folder")
    p.add_argument("--tool", required=True, help="the program ResourceTool.exe of GameMaker")
    p.add_argument("--prefabs", default="", help="the folder of the prefab libraries of GameMaker")
    p.add_argument("--only", default="", help="a part of the names of the projects")
    p.add_argument("--most", type=int, default=20, help="the faults to say at most")
    p.set_defaults(fn=harness_rooms.cmd_rooms)
    p = reddo2d.add_parser("merge", help="each project of LDtk under a folder to Tiled, and its maps with their changes back into it")
    p.add_argument("folder")
    p.add_argument("--only", default="", help="a part of the names of the projects")
    p.add_argument("--most", type=int, default=20, help="the faults to say at most")
    p.set_defaults(fn=harness_merge.cmd_merge)
    p = reddo2d.add_parser("level", help="each map of Tiled under a folder as a new project of LDtk, against the map")
    p.add_argument("folder")
    p.add_argument("--model", required=True, help="a project of LDtk 1.5.3, whose members each project must have")
    p.add_argument("--only", default="", help="a part of the names of the maps")
    p.add_argument("--most", type=int, default=20, help="the faults to say at most")
    p.set_defaults(fn=harness_level.cmd_level)
    p = reddo2d.add_parser("turned", help="each map and tileset of Tiled under a folder from XML to JSON or back, against the first file")
    p.add_argument("folder")
    p.add_argument("--only", default="", help="a part of the names of the files")
    p.add_argument("--most", type=int, default=20, help="the faults to say at most")
    p.set_defaults(fn=harness_turned.cmd_turned)
    p = reddo2d.add_parser("playable", help="each JSON atlas under a folder as an atlas that a game plays from, against the file")
    p.add_argument("folder")
    p.add_argument("--only", default="", help="a part of the names of the files")
    p.add_argument("--most", type=int, default=20, help="the faults to say at most")
    p.set_defaults(fn=harness_playable.cmd_playable)
    p = reddo2d.add_parser("godot_maps", help="each scene of Godot with tiles under a folder as a map that a game plays, tile by tile")
    p.add_argument("folder")
    p.add_argument("--only", default="", help="a part of the paths of the files")
    p.add_argument("--most", type=int, default=20, help="the faults to say at most")
    p.add_argument("--notes", action="store_true", help="print each note of the imports")
    p.set_defaults(fn=harness_godot.cmd_godot_maps)
    p = reddo2d.add_parser("events", help="the events of each map of RPG Maker MV and MZ under a folder as a game that reads")
    p.add_argument("folder")
    p.add_argument("--only", default="", help="a part of the paths of the files")
    p.add_argument("--most", type=int, default=20, help="the faults to say at most")
    p.add_argument("--notes", action="store_true", help="count each thing that has no line in a game")
    p.set_defaults(fn=harness_events.cmd_events)
    p = reddo2d.add_parser("levels", help="the experience of the levels of many classes of RPG Maker against the vendor's formula in Node")
    p.add_argument("folder")
    p.add_argument("--most", type=int, default=20, help="the faults to say at most")
    p.set_defaults(fn=harness_events.cmd_levels)
    p = reddo2d.add_parser("frames", help="each GIF and each animated PNG under a folder as an atlas that a game plays from, pixel by pixel")
    p.add_argument("folder")
    p.add_argument("--only", default="", help="a part of the names of the files")
    p.add_argument("--most", type=int, default=20, help="the faults to say at most")
    p.set_defaults(fn=harness_frames.cmd_frames)
    p = reddo2d.add_parser("demo", help="the demo game built, and played to its end from its replay")
    p.set_defaults(fn=cmd_demo)
    p = reddo2d.add_parser("lights", help="the lights example played from its replay on the harness's display, and "
                           "its window pictured")
    p.add_argument("--at", type=float, default=4.0, help="the seconds from the place of the window to the picture")
    p.add_argument("--to", default="lights", help="the name of the picture under build/harness")
    p.add_argument("--game", default=LIGHTS_GAME, help="a game named lights in place of the example, for its replay")
    p.add_argument("--display", default="\\\\.\\DISPLAY3", help="the display's device name")
    p.set_defaults(fn=cmd_lights)
    harness_sounds.add(reddo2d)
    harness_look.add(reddo2d)
    harness_pace.add(reddo2d)
    p = reddo2d.add_parser("close", help="the demo opened in the editor of the main program, and its window closed by the "
                           "button of its caption")
    p.add_argument("--at", type=float, default=2.0, help="the seconds from the place of the window to the press")
    p.add_argument("--display", default="", help="the display's device name, the first display by default")
    p.set_defaults(fn=cmd_close)
    p = reddo2d.add_parser("package", help="a game packaged as one program, started alone on the harness's display, and "
                           "its picture")
    p.add_argument("game", nargs="?", default=DEMO_GAME, help="the .game file, the demo where none is given")
    p.add_argument("--at", type=float, default=3.0, help="the seconds before the picture")
    p.add_argument("--to", default="package", help="the picture, build/harness/NAME.png")
    p.add_argument("--display", default="\\\\.\\DISPLAY3", help="the display's device name")
    p.set_defaults(fn=cmd_package)
    p = reddo2d.add_parser("coverage", help="the checks built with counters and run, their counts to build/sonarqube/coverage.xml")
    p.set_defaults(fn=cmd_coverage)
    p = reddo2d.add_parser("full", help="each check of reddo, the main program and the player built, and "
                           "the demo, with one summary")
    p.set_defaults(fn=cmd_full)


def register_source(source):
    """The checks of a change added to the source group's subparsers"""
    p = source.add_parser("cross", help="each file compiled for syntax alone for Linux on x86_64 and aarch64 and for "
                          "macOS on arm64, every warning of the house on")
    p.add_argument("files", nargs="+", help="C files, from the top of the tree")
    p.set_defaults(fn=cmd_cross)
    p = source.add_parser("prose", help="the comment check of utils/maint/prose, its findings in the changed files")
    p.add_argument("files", nargs="*", help="files from the top of the tree; the changed files where none is named")
    p.set_defaults(fn=cmd_prose)
    p = source.add_parser("names", help="the lines that the change adds, searched for the names that the tree bans")
    p.set_defaults(fn=cmd_names)

# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""The times of the frames of a game in its window.

    `harness.py reddo2d pace`             the intro of the demo in its window on the harness's display, and the time of
                                          each part of its frames.
    `harness.py reddo2d pace --fight`     the same for the fight.
    `harness.py reddo2d pace --game G`    the same for the game G, which runs with no key.

The player writes the times with `--profile`. The table that the command prints has the middle, the 95th and the 99th time
of each part, and the longest one. Then come the frames in a second, and the frames that came too late for the next refresh.
"""

import os
import subprocess
import time

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
FOLDER = os.path.join(ROOT, "build", "pace")
DEMO = os.path.join(ROOT, "examples", "reddo2d", "demo.game")
PARTS = ("physics", "gather", "texts", "compose", "picture", "framed", "present", "total")
# the least frames in a second that a game must show
LEAST = 60.0


def table_read(path):
    """The columns of a table of times, each a list of numbers."""
    with open(path, encoding="ascii") as handle:
        names = handle.readline().split()
        rows = [[int(word) for word in line.split()] for line in handle]
    return {name: [row[at] for row in rows] for at, name in enumerate(names)}


def at_share(values, share):
    """The value that the part `share` of `values` does not pass."""
    ranked = sorted(values)
    return ranked[min(len(ranked) - 1, int(share * len(ranked)))]


def said(columns, rate):
    """The report of a table, and the frames in a second."""
    print("%-9s %8s %8s %8s %8s" % ("ms", "middle", "95 %", "99 %", "longest"))
    for name in PARTS:
        values = columns[name]
        print("%-9s %8.2f %8.2f %8.2f %8.2f" % ((name,) + tuple(at_share(values, share) / 1e6 for share in (0.5, 0.95, 0.99, 1.0))))
    at = columns["at"]
    gaps = [(two - one) / 1e9 for one, two in zip(at, at[1:])]
    long = (at[-1] - at[0]) / 1e9
    frames = len(gaps) / long
    late = sum(1 for gap in gaps if gap > 1.5 / rate)
    worst = min(sum(1 for each in at if start <= each < start + 1e9) for start in at if start + 1e9 <= at[-1])
    print("tiles middle %d, most %d; changed box middle %d x %d" %
          (at_share(columns["tiles"], 0.5), max(columns["tiles"]), at_share(columns["width"], 0.5), at_share(columns["height"], 0.5)))
    print("%d frames in %.1f s: %.1f in a second, %d in the slowest second, %d late for a refresh of %g" %
          (len(at), long, frames, worst, late, rate), flush=True)
    return worst


def worked(process):
    """The seconds and the cycles of the processors that an ended process took, or None where the system tells none here.

    The cycles do not change with the clock of the processor, and thus two runs of the same work have near the same."""
    if os.name != "nt":
        return None
    import ctypes

    handle = ctypes.c_void_p(int(process._handle))
    times = [ctypes.c_uint64() for _ in range(4)]
    cycles = ctypes.c_uint64()
    kernel = ctypes.windll.kernel32
    if not kernel.GetProcessTimes(handle, *[ctypes.byref(each) for each in times]):
        return None
    if not kernel.QueryProcessCycleTime(handle, ctypes.byref(cycles)):
        return None
    return (times[2].value + times[3].value) / 1e7, cycles.value


def cmd_pace(a):
    """A game played in its window from a replay with no key, and the times of its frames."""
    import harness_reddo2d
    import harness_sample
    import harness_window

    program = harness_reddo2d.game_program("pace")
    if not program:
        return 1
    os.makedirs(FOLDER, exist_ok=True)
    name = os.path.splitext(os.path.basename(a.game))[0]
    replay, times = os.path.join(FOLDER, name + ".replay"), os.path.join(FOLDER, name + ".tsv")
    with open(a.game, encoding="utf-8") as handle:
        title = next(line.split(None, 1)[1].strip() for line in handle if line.startswith("game "))
    lines = list(harness_reddo2d.DEMO_REPLAY) if a.fight else ["replay " + title, "%d key F12 released" % a.steps]
    with open(replay, "w", encoding="utf-8", newline="\n") as handle:
        handle.write("\n".join(lines) + "\n")
    if os.path.exists(times):
        os.remove(times)
    process = subprocess.Popen([program, a.game, "--replay", replay, "--profile", times] + (["--gpu"] if a.gpu else []), cwd=ROOT,
                               stdin=subprocess.DEVNULL)
    try:
        harness_window.window_placed(process.pid, a.display, titled=False)
        if a.callers:
            for name, count in harness_sample.callers(process.pid, a.sample or 10, a.callers).most_common(12):
                print("%7d %s" % (count, name), flush=True)
        elif a.sample:
            harness_sample.said(*harness_sample.sampled(process.pid, a.sample, a.threads))
        process.wait(timeout=a.steps / 20 + 60)
    finally:
        if process.poll() is None:
            process.kill()
            process.wait()
            time.sleep(0.2)
    if not os.path.exists(times):
        print("pace: the player ended with %s and no times" % process.returncode, flush=True)
        return 1
    worst, spent = said(table_read(times), a.rate), worked(process)
    if spent is not None:
        print("%.1f seconds and %.1f thousand million cycles of processor time" % (spent[0], spent[1] / 1e9), flush=True)
    return 0 if worst >= LEAST - 1 else 1


def add(reddo2d):
    """The command `pace` of the group `reddo2d`."""
    p = reddo2d.add_parser("pace", help="a game played in its window, with the time of each part of its frames")
    p.add_argument("--game", default=DEMO)
    p.add_argument("--fight", action="store_true", help="the fight of the demo in place of its intro")
    p.add_argument("--gpu", action="store_true", help="the frames go to the graphics device")
    p.add_argument("--steps", type=int, default=1800, help="the steps of the play")
    p.add_argument("--rate", type=float, default=60.0, help="the refresh of the display in a second")
    p.add_argument("--sample", type=float, default=0.0, help="the seconds to sample the functions of the busiest thread")
    p.add_argument("--callers", help="the samples of each function that calls this one")
    p.add_argument("--threads", action="store_true", help="the sample adds each thread up, and not the busiest one alone")
    p.add_argument("--display", default="\\\\.\\DISPLAY3", help="the display's device name")
    p.set_defaults(fn=cmd_pace)

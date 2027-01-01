# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""scene_to_music.py: an animation in reddo and a song in reddo sonus, played together from a bar on.

    python scene_to_music.py REDDO RSON BAR [RATE]

REDDO and RSON are the numbers of the two open windows, which reddo_door.py lists. The animation has RATE frames in a
second, 30 where you name none. Its first frame is the start of the song. The window of reddo needs its skeleton in
animate mode. The exit is 0 once both play."""

import sys
import time

import reddo_door

# the beats of a bar, and the most frames that one command goes forward
BEATS = 4
JUMP = 10
# the time that the song has to start, in seconds
START_SECONDS = 5


class Window:
    """An open window, which takes one command after another."""

    def __init__(self, number):
        found = [window for window in reddo_door.windows() if window[0] == number]
        if not found:
            raise OSError("no open window has the number %s" % number)
        self.door = reddo_door.Door(found[0][2], found[0][3])

    def run(self, command, *words):
        """The command done, and the numbers that it gives back."""
        ran, text = self.door.run(command, [str(word) for word in words])
        if not ran:
            raise OSError("%s: %s" % (command, text))
        return [int(number) for number in text.split()]


def started(scene, song, bar, rate):
    """Both played from the bar on. The answer is how far the scene started from its place in the song, in milliseconds."""
    frame = song.run("beats", bar, 1, rate)[0]
    # with a rate of 1000, the frame of a scene is a millisecond
    due = song.run("beats", bar, 1, 1000)[0]
    # The output of the sound takes some time to open. Thus the song starts a beat early, and the scene waits for the
    # bar. The bar 1 has no beat before it, and there the scene waits at a frame 0.2 s later
    if bar == 1:
        frame += rate // 5
        due += (rate // 5) * 1000 // rate
    scene.run("first-frame")
    for _ in range(frame // JUMP):
        scene.run("frames-forward")
    for _ in range(frame % JUMP):
        scene.run("next-frame")
    if bar > 1:
        song.run("locate-beat", bar - 1, BEATS)
    else:
        song.run("locate-beat", bar)
    first = song.run("time", 1000)[-1]
    song.run("play")
    ends = time.monotonic() + START_SECONDS
    now = first
    while now <= first:
        if time.monotonic() > ends:
            raise OSError("the song does not start")
        now = song.run("time", 1000)[-1]
    time.sleep(max(0, due - now) / 1000)
    scene.run("play-forward")
    return abs(song.run("time", 1000)[-1] - due)


def main(words):
    """The exit of the script for its words."""
    if len(words) not in (3, 4) or not all(word.isdigit() for word in words):
        print(__doc__, file=sys.stderr)
        return 1
    try:
        away = started(Window(words[0]), Window(words[1]), int(words[2]), int(words[3]) if len(words) == 4 else 30)
    except OSError as refusal:
        print(refusal, file=sys.stderr)
        return 1
    print("the scene started %d ms from its place in the song" % away)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

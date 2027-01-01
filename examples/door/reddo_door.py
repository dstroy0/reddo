# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""reddo_door.py: a command given to an open window of reddo, through its door.

    python reddo_door.py                                the open windows, each with its number and its folder
    python reddo_door.py NUMBER COMMAND [WORD...]       the command, done in that window

The commands are those of docs/reference/hotkeys.md. The exit is 0 where the command ran, and 1 where it did not. The
page docs/window/door.md explains each step of this file."""

import os
import socket
import sys


def home():
    """The folder that has the file of each open window."""
    if os.environ.get("TABVLA_HOME"):
        return os.environ["TABVLA_HOME"]
    if os.name == "nt":
        return os.path.join(os.environ["APPDATA"], "tabvla_shared")
    return os.path.join(os.environ.get("XDG_CONFIG_HOME") or os.path.expanduser("~/.config"), "tabvla_shared")


def windows():
    """The fields of each open window: its number, its folder, the address of its door and the key."""
    folder = os.path.join(home(), "windows")
    names = sorted(os.listdir(folder)) if os.path.isdir(folder) else []
    found = []
    for name in names:
        # a name with a dot at its start is a file that a window still writes
        if name.endswith(".window") and not name.startswith("."):
            try:
                with open(os.path.join(folder, name), "rb") as handle:
                    found.append([field.decode() for field in handle.read().split(b"\0")[:4]])
            except FileNotFoundError:
                # the window closed between the list and the read
                continue
    return found


class Door:
    """The door of one window. Each message has its length in 4 bytes before it, the least byte first."""

    def __init__(self, address, key):
        if os.name == "nt":
            self.end = open(address, "r+b", buffering=0)
        else:
            joined = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
            joined.connect(address)
            self.end = joined.makefile("rwb", buffering=0)
        self.name = "script%d" % os.getpid()
        self.messages = []
        self.asked(b"J" + key.encode() + b"\0")
        self.asked(b"L" + b"answer/" + self.name.encode() + b"\0")

    def read(self):
        """The next message of the window."""
        data = b""
        size = 4
        while len(data) < size:
            part = self.end.read(size - len(data))
            if not part:
                raise OSError("the window closed its door")
            data += part
            if size == 4 and len(data) == 4:
                size += int.from_bytes(data, "little")
        return data[4:]

    def asked(self, request):
        """A request sent, and its answer read. A message that comes before the answer waits in `messages`."""
        self.end.write(len(request).to_bytes(4, "little") + request)
        while True:
            answer = self.read()
            if answer[:1] == b"R":
                raise OSError(answer[1:].decode(errors="replace"))
            if answer[:1] == b"A":
                return
            self.messages.append(answer)

    def run(self, command, words):
        """The command done in the window: whether it ran, and the text that the window gives back."""
        fields = [self.name, "", command] + words
        self.asked(b"Scommand\0B" + b"".join(field.encode() + b"\0" for field in fields))
        while True:
            message = self.messages.pop(0) if self.messages else self.read()
            channel, _, rest = message[1:].partition(b"\0")
            body = rest.partition(b"\0")[2]
            # 2 says that a person must answer in the window first. The true answer comes after it
            if message[:1] == b"M" and channel.startswith(b"answer/") and body[1:2] != b"2":
                return body[1:2] == b"1", body[2:].decode(errors="replace")


def main(words):
    found = windows()
    if len(words) < 2:
        for number, folder, _, _ in found:
            print(number, folder)
        return 0
    chosen = [window for window in found if window[0] == words[0]]
    if not chosen:
        print("no open window has the number %s" % words[0], file=sys.stderr)
        return 1
    ran, text = Door(chosen[0][2], chosen[0][3]).run(words[1], words[2:])
    if text:
        print(text, file=sys.stdout if ran else sys.stderr)
    return 0 if ran else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

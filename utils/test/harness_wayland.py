# reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
"""harness_wayland.py: the pointer of a Wayland desktop, moved for harness_x11.py.

On a Wayland desktop, the X server is a program of the desktop. XTEST moves the pointer of that X server alone, and
the pointer that the person sees stays. The desktop moves its own pointer for a client of the protocol
wlr-virtual-pointer-unstable-v1, which the desktops made with wlroots have.

The module speaks the wire of Wayland itself, with nothing past the standard library of Python."""

import os
import socket
import struct
import time

MANAGER = "zwlr_virtual_pointer_manager_v1"
# the objects of the one connection, by their numbers. The desktop refuses a number that skips one, and thus the first
# question, which is before the manager, has the number before it
DISPLAY, REGISTRY, FIRST_SYNC, BIND, POINTER, NEXT_SYNC = 1, 2, 3, 4, 5, 6
# the requests, by their place in the protocols
DISPLAY_SYNC, DISPLAY_GET_REGISTRY, REGISTRY_BIND, MANAGER_CREATE = 0, 1, 0, 0
POINTER_MOTION_ABSOLUTE, POINTER_BUTTON, POINTER_FRAME, POINTER_AXIS_SOURCE, POINTER_AXIS_DISCRETE = 1, 2, 4, 5, 7
# the buttons by their codes in input-event-codes.h of Linux, and the length of a notch of the wheel, in 256ths of a unit
BUTTONS = {"left": 0x110, "right": 0x111, "middle": 0x112}
NOTCH = 15 * 256
# the events that the module reads
DISPLAY_ERROR, REGISTRY_GLOBAL = 0, 0
ANSWER_S = 5.0


class Pointer:
    """A pointer of the desktop at `path`, a socket. An OSError where the desktop gives none."""

    def __init__(self, path):
        self.sock = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
        self.sock.settimeout(ANSWER_S)
        self.sock.connect(path)
        self.kept = b""
        self.globals = {}
        self.next = FIRST_SYNC
        self.request(DISPLAY, DISPLAY_GET_REGISTRY, struct.pack("<I", REGISTRY))
        self.synced()
        if MANAGER not in self.globals:
            raise OSError("the desktop has no %s" % MANAGER)
        name = MANAGER.encode() + b"\0"
        name += b"\0" * (-len(name) % 4)
        self.request(REGISTRY, REGISTRY_BIND, struct.pack("<II", self.globals[MANAGER], len(MANAGER) + 1) + name +
                     struct.pack("<II", 1, BIND))
        # the seat is null: the desktop takes its first one
        self.request(BIND, MANAGER_CREATE, struct.pack("<II", 0, POINTER))
        self.next = NEXT_SYNC
        self.synced()

    def request(self, target, opcode, body=b""):
        self.sock.sendall(struct.pack("<II", target, ((8 + len(body)) << 16) | opcode) + body)

    def synced(self):
        """Each request before this one done by the desktop, and its events read."""
        done = self.next
        self.next += 1
        self.request(DISPLAY, DISPLAY_SYNC, struct.pack("<I", done))
        while True:
            target, opcode, body = self.event()
            if target == done:
                return
            if (target, opcode) == (DISPLAY, DISPLAY_ERROR):
                raise OSError("the desktop refused the pointer")
            if (target, opcode) == (REGISTRY, REGISTRY_GLOBAL):
                name, size = struct.unpack_from("<II", body)
                self.globals[body[8 : 8 + size - 1].decode()] = name

    def event(self):
        while len(self.kept) < 8 or len(self.kept) < struct.unpack_from("<I", self.kept, 4)[0] >> 16:
            part = self.sock.recv(65536)
            if not part:
                raise OSError("the desktop closed the connection")
            self.kept += part
        target, word = struct.unpack_from("<II", self.kept)
        body, self.kept = self.kept[8 : word >> 16], self.kept[word >> 16 :]
        return target, word & 0xFFFF, body

    def moved(self, x, y, width, height):
        """The pointer put at x, y of a desktop of `width` by `height`."""
        self.framed(POINTER_MOTION_ABSOLUTE, struct.pack("<IIII", x, y, width, height))

    def pressed(self, button, down):
        """A button pressed, or let go where `down` is not true."""
        self.framed(POINTER_BUTTON, struct.pack("<II", BUTTONS[button], 1 if down else 0))

    def turned(self, notches, across=False):
        """The wheel turned down, or to the right with `across`, and the other way for a count less than 0."""
        self.request(POINTER, POINTER_AXIS_SOURCE, struct.pack("<I", 0))
        self.framed(POINTER_AXIS_DISCRETE, struct.pack("<Iii", 1 if across else 0, notches * NOTCH, notches))

    def framed(self, opcode, body):
        """One event of the pointer with its time and the end of its frame, done by the desktop."""
        stamp = int(time.monotonic() * 1000) & 0xFFFFFFFF
        self.request(POINTER, opcode, struct.pack("<I", stamp) + body)
        self.request(POINTER, POINTER_FRAME)
        self.synced()


def pointer():
    """The pointer of the desktop of this session. None where the session has no such desktop, and None with the reason
    said where the desktop gives no pointer."""
    folder, name = os.environ.get("XDG_RUNTIME_DIR", ""), os.environ.get("WAYLAND_DISPLAY", "")
    if not name:
        return None
    try:
        # an absolute name stands alone
        return Pointer(os.path.join(folder, name))
    except OSError as error:
        print("the cursor stays where it is: %s" % error)
        return None

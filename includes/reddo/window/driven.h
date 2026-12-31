// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// driven.h: the inputs that a door gives a window. The pointer of the hands (window_hands.h) and the lines of a macro,
// `key <name>` or `text <bytes>` each (input_lines.h), wait on one queue. The window takes them after its frame as it
// takes those of the system. Each program with a window of its own calls it
#ifndef REDDO_WINDOW_DRIVEN_H
#define REDDO_WINDOW_DRIVEN_H
#include "window/input_event.h"

// The lines of the words put after those that wait: 1, or 0 where a word is no such line or they do not fit
int reddo_drive_lines(const char *const *words, unsigned int count);
// The next input of the queue into `input`: 1, or 0 with none left. The inputs of the pointer go before those of the
// keys. The name and the text of an input last until the next call
int reddo_drive_next(Input *input);
// 1 where an input waits in the queue, else 0
int reddo_drive_waits(void);

#endif

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_drive.h: the inputs that the door gives reddo, from its commands `reddo-pointer` and `reddo-input`
// (reddo_drive.c)
#ifndef REDDO_DRIVE_H
#define REDDO_DRIVE_H
#include "reddo.h"
#include "window/input_event.h"

// the commands of the menu Window that give reddo its inputs
#define REDDO_COMMAND_POINTER "reddo-pointer"
#define REDDO_COMMAND_INPUT "reddo-input"

// The command `text` run with its words where it is one of the two, and its inputs put on the queue. 1 where it ran, 0
// where reddo refuses its words, and REACH_NONE where `text` is another command
int reddo_drive_run(const ReddoCfg *args);
// The next input of the queue into `input`: 1, or 0 with none left. The inputs of the pointer go before those of the
// keys. The name and the text of an input last until the next call
int reddo_drive_next(Input *input);
// 1 where an input waits in the queue, else 0
int reddo_drive_waits(void);

#endif

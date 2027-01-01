// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// shell_float.h: a small window that floats in front of the window of a studio, as that of Preferences does. A person
// moves it by its head to any place of the desktop. Its keys go to the window of the studio, and thus each command
// stays in reach.
//
// An event of it changes its state and wakes the window of the studio. The frame of that window opens it, draws it and
// closes it. Thus no event of the floating window closes that window (shell_float.c)
#ifndef REDDO_WINDOW_SHELL_FLOAT_H
#define REDDO_WINDOW_SHELL_FLOAT_H
#include "shell.h"

// What a studio does in it. `title` is the message with its name, and `wanted` gives its size in pixels.
//
// `drawn` draws it over its glass. The draws of the shell go into it during that call, from its top left corner.
// `input` gets the inputs of the pointer, and INPUT_BLUR. `moves` says whether a press at the place moves the window.
// `closing` runs where the system closes it
typedef struct
{
    const char *title;
    void (*wanted)(unsigned int *width_out, unsigned int *height_out);
    void (*drawn)(ReddoShell *shell);
    void (*input)(const Input *input);
    int (*moves)(int x, int y);
    void (*closing)(void);
} ReddoFloatHooks;

// the window shown or not from the next frame on. A program has one
void reddo_float_shown(const ReddoFloatHooks *hooks, int shown);
// a frame owed
void reddo_float_owed(void);
// 1 where the window is on the screen. Its top left corner then goes into `x_out` and `y_out`, from that of the studio
int reddo_float_place(int *x_out, int *y_out);

// The calls of the shell. The first is the frame, and the next the end before the window of the studio ends. The end
// answers with 0 inside an event of the floating window, and the next frame ends it then.
//
// The third takes an input of the door, with its place in the window of the studio. The answer is 1 where the floating
// window took it. The last gives the pointer over the window with its system, or EMBED_NULL
void reddo_float_framed(void);
int reddo_float_ended(void);
int reddo_float_driven(const Input *input);
Pointer *reddo_float_pointed(const System **system_out);

#endif

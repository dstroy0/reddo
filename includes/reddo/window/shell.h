// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// shell.h: the window of a studio, from its open to its close. It has the bar with the menus of the catalog, the strip
// of the tools, the status bar, the pointer, the pacer and the door. The studio gives a table of hooks, and it draws
// the room between those parts. It gets each input that no part of the shell takes (shell.c).
//
// A press on a row of a menu or on a tool runs a command of the catalog by its name. A key and the door do the same
#ifndef REDDO_WINDOW_SHELL_H
#define REDDO_WINDOW_SHELL_H
#include "embed_atomic.h"
#include "program/command_line/commands.h"
#include "sent.h"
#include "window/chrome.h"
#include "window/frame.h"
#include "window/input_event.h"
#include "window/menubar.h"
#include "window/palette.h"
#include "window/pointer.h"
#include "window/statusbar.h"
#include "window/system.h"

typedef struct ReddoShell ReddoShell;

// What a studio does in its window. `name` is the message with its name, and `tools` are those of the strip.
//
// `command` runs the command `name`: 1 where it ran, 0 for a refusal, or REACH_NONE for a name that it does not have.
// `asking` is 1 where a person chose it. `disabled` and `checked` answer for the rows of the menus, and `lit` for a
// tool of the strip.
//
// `title` is the text of the bar. `drawn` draws the room and the row under the titles. `stepped` runs before each
// frame, and it answers with the time of its next step in milliseconds, or 0. `input` gets what the shell does not
// take. `before` gets a key ahead of the menus, and its answer is 1 where it takes it. `leaves` answers a
// close by the system, 0 where the window stays
typedef struct
{
    const char *name;
    const Tool *tools;
    unsigned int tools_count;
    const WindowStatusItem *items;
    unsigned int items_count;
    void (*item_text)(const WindowStatusbarCfg *args);
    int (*command)(const char *name, const char *const *words, unsigned int count, int asking);
    int (*disabled)(const CommandLineItem *item);
    int (*checked)(const CommandLineItem *item);
    int (*lit)(unsigned int tool);
    const char *(*title)(void);
    void (*drawn)(ReddoShell *shell);
    unsigned long long (*stepped)(ReddoShell *shell, unsigned long long now_ms);
    void (*input)(ReddoShell *shell, const Input *input);
    int (*before)(ReddoShell *shell, const Input *input);
    int (*leaves)(void);
} ReddoShellHooks;

// The window. First the hooks, the system window with its raster and its frame, and the chrome. Then the pointer that
// the window draws, with the picture of it that the surface has.
//
// `owed` is 1 where the window owes a frame, and `closes` is 1 where its next frame closes it. `holds` is 1 while the
// studio has the pointer, from a press to its release, and the studio sets it. `clicks` counts the presses in a row.
// `said` is the line of the status bar, and `said_failed` is 1 for a refusal
struct ReddoShell
{
    const ReddoShellHooks *hooks;
    unsigned int monitor_width;
    unsigned int monitor_height;
    System *system;
    Raster *raster;
    WindowFrame frame;
    PaletteOwn palette_own;
    const Palette *palette;
    WindowChrome chrome;
    SidePanes panes;
    WindowMenubar menubar;
    ReddoKept kept;
    Pointer pointer;
    unsigned int shape;
    const Pointer *pointer_sent;
    unsigned int shape_sent;
    unsigned int bakes_sent;
    int scale_sent;
    int shown_sent;
    int owed;
    int closes;
    int holds;
    unsigned int clicks;
    unsigned int clicked_button;
    int clicked_x;
    int clicked_y;
    unsigned long long click_deadline_ms;
    unsigned long long step_due_ms;
    char said[ERR_MSG_MAX_LEN];
    int said_failed;
    int door;
    embed_atomic_word ended;
};

// The window with the hooks `hooks`, run until it closes: 1, or 0 with the reason on the errors. A program has one
int reddo_shell_ran(const ReddoShellHooks *hooks);
// The window of the program. Its `system` is EMBED_NULL while none is open
ReddoShell *reddo_shell(void);
// the window closed after the frame
void reddo_shell_closed(void);
// The parts laid out again after a change of the catalog. `row` is 1 for a row of the studio under the titles
void reddo_shell_remade(int row);
// a wake of the window, from a thread of the studio too
void reddo_shell_woken(void);
// an input as the system gives it, and the picture of the pointer sent (shell_float.c)
void reddo_shell_input(const Input *input);
void reddo_shell_pointer_sent(void);
// the message `id` on the status bar, with `text` after it or EMBED_NULL. `failed` is 1 for a refusal
void reddo_shell_said(const char *id, const char *text, int failed);

// `pixels` of the page at the scale of the window
int reddo_shell_paged(int pixels);
int reddo_shell_holds(Rect rect, int x, int y);
Rect reddo_shell_met(Rect one, Rect other);
// the draws of the parts, each inside `clip`. The size of a text is in pixels of the page
void reddo_shell_box(Rect rect, Rect clip, Color color);
void reddo_shell_round(Rect rect, int radius, Color color);
void reddo_shell_text(Rect line, unsigned int size, const char *text, Color color, Rect clip);
int reddo_shell_text_wide(unsigned int size, const char *text);
void reddo_shell_icon(Rect rect, const char *icon, Color color, Rect clip);

#endif

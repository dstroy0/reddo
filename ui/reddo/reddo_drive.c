// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_drive.c: the inputs that the door gives reddo. The command `reddo-pointer` drives the pointer of the window by
// the words of the `pointer` command of tab (pointer_words.h, window_hands.h). The command `reddo-input` takes the
// lines of a macro as its words, `key <name>` or `text <bytes>` each (input_lines.h).
//
// A command puts its inputs on the queue (driven.h). The pointer of reddo is the pointer of the window alone, and thus
// a command for a hand is a refusal
#include "reddo_drive.h"

#include "cellularum_laboro/cellularum_laboro.h"
#include "program/machine/reach.h"
#include "reddo_bar.h"
#include "window/menubar.h"
#include "window/window_hands.h"

static int drive_same(const char *one, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = one, .other = other, .cap = LABEL_MAX_LEN) ? 1 : 0;
}

// The middle of the control `name` of the type `type` into `to_x` and `to_y`. A `tool` is a button of the toolbar or a
// tool of the strip, by its command. An `item` is the next control on the way to a row of the menus, by the command of
// the row (menubar.h). 1, or 0 where reddo has no such control
static int drive_control(Reddo *reddo, const PointerDrive *drive, int *to_x, int *to_y)
{
    if (drive_same(drive->type, "item"))
    {
        Rect row = {0};
        if (!EMBED_CALL(window_menubar_item.item_rect, WindowMenubarItemCfg, .menubar = &reddo->menubar,
                        .command = drive->name, .scale = reddo->frame.scale, .rect_out = &row))
        {
            return 0;
        }
        *to_x = row.x + (row.width / 2);
        *to_y = row.y + (row.height / 2);
        return 1;
    }
    if (!drive_same(drive->type, "tool"))
    {
        return 0;
    }
    const ReddoReadCfg named = {.reddo = reddo, .text = drive->name};
    const unsigned int button = reddo_toolbar_place(drive->name);
    const unsigned int tool = reddo_tool_of(&named);
    if ((button == TOOLBAR_BUTTONS) && (tool == reddo_tool_set(&named)->count))
    {
        return 0;
    }
    const Rect rect = (button != TOOLBAR_BUTTONS)
                          ? reddo_toolbar_button(&reddo->frame, button)
                          : EMBED_CALL(window_side_menu.button, SideMenuCfg, .side_menu_read = &reddo->chrome.side_menu,
                                       .frame = &reddo->frame, .at = tool);
    *to_x = rect.x + (rect.width / 2);
    *to_y = rect.y + (rect.height / 2);
    return 1;
}

// the command of the pointer with its words: 1, or 0 for a refusal
static int drive_pointer(const ReddoCfg *args)
{
    PointerDrive drive;
    int to_x = 0;
    int to_y = 0;
    if (!pointer_words_read(&(PointerWordsCfg){.drive = &drive, .words = args->words, .count = args->count}) ||
        (drive.hand != EMBED_NULL) ||
        ((drive.verb == POINTER_DRIVE_TO) && !drive_control(args->reddo, &drive, &to_x, &to_y)))
    {
        return 0;
    }
    EMBED_CALL(window_hands.verb, WindowHandsCfg, .hand = 0u, .pointed = &drive);
    return (drive.verb == POINTER_DRIVE_OFF) ||
           EMBED_CALL(window_hands.drive, WindowHandsCfg, .hand = 0u, .pointed = &drive, .x = args->reddo->pointer.x,
                      .y = args->reddo->pointer.y, .to_x = to_x, .to_y = to_y);
}

int reddo_drive_run(const ReddoCfg *args)
{
    if (drive_same(args->text, REDDO_COMMAND_POINTER))
    {
        return drive_pointer(args);
    }
    return drive_same(args->text, REDDO_COMMAND_INPUT) ? reddo_drive_lines(args->words, args->count) : REACH_NONE;
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// driven.c: the queue of the inputs that the door gives a window (driven.h)
#include "driven.h"

#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "window/input_lines.h"
#include "window/window_hands.h"

// the bytes of the lines that wait at most, and of one line
#define REDDO_DRIVE_BYTES 4096u

// The lines that wait, their bytes, and the bytes that the window took. `line` is the name or the text of the last
// input, which lasts until the next one. `driven` counts the inputs of the pointer that the window took
typedef struct
{
    char text[REDDO_DRIVE_BYTES];
    unsigned long long size;
    unsigned long long at;
    char line[REDDO_DRIVE_BYTES];
    unsigned int driven;
} ReddoDrive;

static ReddoDrive s_drive;

// The lines that wait go to the start of the queue, over those that the window took. An input can draw a frame, and the
// frame can take a command with more lines. Thus the queue can stay in use and never come to its end
static void drive_taken_freed(void)
{
    if (s_drive.at == 0ULL)
    {
        return;
    }
    const unsigned long long waits = s_drive.size - s_drive.at;
    if (waits != 0ULL)
    {
        EMBED_CALL(memor.move_down, MemoriaCfg, .dst = s_drive.text, .src = &s_drive.text[s_drive.at], .bytes = waits);
    }
    s_drive.at = 0ULL;
    s_drive.size = waits;
}

// the lines of the words put after those that wait: 1, or 0 where a word is no such line or they do not fit
int reddo_drive_lines(const char *const *words, unsigned int count)
{
    drive_taken_freed();
    VerbaLinea put = mmgr_line_over(s_drive.text, EMBED_SIZEOF(s_drive.text));
    put.at = s_drive.size;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        InputLine read = {INPUT_LINE_NONE, 0ULL};
        const char *const word = words[at];
        (void)input_line_read(
            &(InputLineCfg){.text = word,
                            .size = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = word, .cap = REDDO_DRIVE_BYTES),
                            .out = s_drive.line,
                            .capacity = EMBED_SIZEOF(s_drive.line),
                            .line = &read});
        if (read.type == INPUT_LINE_NONE)
        {
            return 0;
        }
        mmgr_line_put(&put, word);
        mmgr_line_ch(&put, '\n');
    }
    if ((count == 0u) || !mmgr_line_ok(&put))
    {
        return 0;
    }
    s_drive.size = put.at;
    return 1;
}

// the next control on the way to the row of the menus that runs the command `drive->name`, by its middle
static int drive_item(const ReddoDrivePointerCfg *args, const PointerDrive *drive, int *to_x, int *to_y)
{
    Rect row = {0};
    if (!EMBED_CALL(window_menubar_item.item_rect, WindowMenubarItemCfg, .menubar = args->menubar,
                    .command = drive->name, .scale = args->scale, .rect_out = &row))
    {
        return 0;
    }
    *to_x = row.x + (row.width / 2);
    *to_y = row.y + (row.height / 2);
    return 1;
}

int reddo_drive_pointer(const ReddoDrivePointerCfg *args)
{
    PointerDrive drive;
    int to_x = 0;
    int to_y = 0;
    if (!pointer_words_read(&(PointerWordsCfg){.drive = &drive, .words = args->words, .count = args->count}) ||
        (drive.hand != EMBED_NULL))
    {
        return 0;
    }
    if (drive.verb == POINTER_DRIVE_TO)
    {
        const int item =
            EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = drive.type, .other = "item", .cap = LABEL_MAX_LEN) != 0;
        if (!(item ? drive_item(args, &drive, &to_x, &to_y) : args->found(args->context, &drive, &to_x, &to_y)))
        {
            return 0;
        }
    }
    EMBED_CALL(window_hands.verb, WindowHandsCfg, .hand = 0u, .pointed = &drive);
    return (drive.verb == POINTER_DRIVE_OFF) ||
           EMBED_CALL(window_hands.drive, WindowHandsCfg, .hand = 0u, .pointed = &drive, .x = args->pointer->x,
                      .y = args->pointer->y, .to_x = to_x, .to_y = to_y);
}

int reddo_drive_waits(void)
{
    return (s_drive.driven < window_hands.state()->driven_count) || (s_drive.at < s_drive.size);
}

int reddo_drive_next(Input *input)
{
    const WindowHands *const hands = window_hands.state();
    if (s_drive.driven < hands->driven_count)
    {
        *input = hands->driven[s_drive.driven];
        s_drive.driven += 1u;
        return 1;
    }
    EMBED_CALL(window_hands.cut, WindowHandsCfg, .count = 0u);
    s_drive.driven = 0u;
    if (s_drive.at >= s_drive.size)
    {
        s_drive.at = 0ULL;
        s_drive.size = 0ULL;
        return 0;
    }
    // each line that waits is of a type, as its command checked
    InputLine read = {INPUT_LINE_NONE, 0ULL};
    s_drive.at += input_line_read(&(InputLineCfg){.text = s_drive.text + s_drive.at,
                                                  .size = s_drive.size - s_drive.at,
                                                  .out = s_drive.line,
                                                  .capacity = EMBED_SIZEOF(s_drive.line),
                                                  .line = &read});
    *input = (read.type == INPUT_LINE_TEXT) ? (Input){.type = INPUT_TEXT, .text = s_drive.line, .size = read.length}
                                            : (Input){.type = INPUT_KEY, .name = s_drive.line};
    return 1;
}

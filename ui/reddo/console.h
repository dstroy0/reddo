// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// console.h: the rows of the Console of reddo, on the thread of the window. Each refusal of reddo, of a game and of a
// skeleton is an error, and the text of About is a log. A text that is there already raises the count of its row, as
// Collapse of the Unity editor does. The view of the Console draws the rows (console.c)
#ifndef REDDO_CONSOLE_H
#define REDDO_CONSOLE_H
#include "base/system_calls/command_line_base.h"

// The rows that the Console holds, and the bytes of the text of a row with its 0. The oldest row goes where a new one
// has no room. A longer text ends with three dots
#define REDDO_CONSOLE_ROWS 128u
#define REDDO_CONSOLE_BYTES 512u

// the types of a row, as the Console of the Unity editor has them
#define REDDO_CONSOLE_ERROR 0u
#define REDDO_CONSOLE_LOG 1u

// a row: its text and the bytes of it, then the times that it came and its type
typedef struct
{
    char text[REDDO_CONSOLE_BYTES];
    unsigned int length;
    unsigned int times;
    unsigned int type;
} ReddoConsoleRow;

typedef struct ReddoConsoleCfg ReddoConsoleCfg;

// The first line of the `length` bytes at `text` put into the Console as a row of the type `type`. An empty line puts
// nothing
void reddo_console_put(const ReddoConsoleCfg *args);
// The row of the type `type` with the first line of the `length` bytes at `text` taken out. The Unity editor does so
// with an error of a source that compiles again. The newest row is then the last one
void reddo_console_taken(const ReddoConsoleCfg *args);
// each row taken out
void reddo_console_cleared(const ReddoConsoleCfg *args);
// the count of the rows
unsigned int reddo_console_rows(const ReddoConsoleCfg *args);
// The row `at` into `row_out`, the oldest first. 1, or 0 past the last
int reddo_console_row(const ReddoConsoleCfg *args);
// The place of the row that came last, REDDO_CONSOLE_ROWS where there is none
unsigned int reddo_console_last(const ReddoConsoleCfg *args);

struct ReddoConsoleCfg
{
    const char *text;
    unsigned long long length;
    unsigned int at;
    const ReddoConsoleRow **row_out;
    unsigned int type;
};

typedef struct
{
    void (*put)(const ReddoConsoleCfg *args);
    void (*cleared)(const ReddoConsoleCfg *args);
    unsigned int (*rows)(const ReddoConsoleCfg *args);
    int (*row)(const ReddoConsoleCfg *args);
    unsigned int (*last)(const ReddoConsoleCfg *args);
    void (*taken)(const ReddoConsoleCfg *args);
} ReddoConsoleNs;
EMBED_TABLE_LAYOUT(ReddoConsoleNs, put, cleared, rows, row, last, taken);
EMBED_TABLE_STORAGE ReddoConsoleNs reddo_console EMBED_UNUSED = {
    .put = reddo_console_put,
    .cleared = reddo_console_cleared,
    .rows = reddo_console_rows,
    .row = reddo_console_row,
    .last = reddo_console_last,
    .taken = reddo_console_taken,
};

#endif

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// console.c: the rows of the Console of reddo (console.h). The rows are a static table at a bound with a count, as the
// tables of the sections of the inspector are (ui/reddo/game/game_editor.c). The table is a ring, and thus no row moves
#include "console.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"

// The rows, the place of the oldest and their count. Then the place of the row that came last, from the oldest
typedef struct
{
    ReddoConsoleRow rows[REDDO_CONSOLE_ROWS];
    unsigned int first;
    unsigned int count;
    unsigned int last;
} Console;

static Console s_console;

// the end of a text that has no room for all of its bytes
static const char s_cut[] = "...";

// the row at the place `at` from the oldest
static ReddoConsoleRow *console_at(unsigned int at)
{
    return &s_console.rows[(s_console.first + at) % REDDO_CONSOLE_ROWS];
}

// The `length` bytes at `text` as the text of `row`. A text with no room for all of its bytes ends with s_cut
static void console_written(ReddoConsoleRow *row, const char *text, embed_word length)
{
    const embed_word end = EMBED_SIZEOF(s_cut) - 1u;
    const int cut = length >= REDDO_CONSOLE_BYTES;
    const embed_word bytes = cut ? (REDDO_CONSOLE_BYTES - 1u - end) : length;
    VerbaLinea line = mmgr_line_over(row->text, REDDO_CONSOLE_BYTES);
    mmgr_line_put_n(&line, text, bytes);
    mmgr_line_put(&line, cut ? s_cut : "");
    // the bytes of a row are below REDDO_CONSOLE_BYTES
    row->length = (unsigned int)mmgr_line_finish(&line);
    row->times = 1u;
}

// The first line of the text of `args` as the row `wanted`. The answer is the place of the row of the Console with the
// same text and type. It is the count of the rows for none, and REDDO_CONSOLE_ROWS + 1 for an empty line
static unsigned int console_found(const ReddoConsoleCfg *args, ReddoConsoleRow *wanted)
{
    // the text of a row is its first line, as the list of the Unity editor shows it
    const embed_word length = EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = args->text,
                                         .cap = (embed_word)args->length, .other = "\r\n", .other_cap = 2u);
    if (length == 0u)
    {
        return REDDO_CONSOLE_ROWS + 1u;
    }
    console_written(wanted, args->text, length);
    wanted->type = args->type;
    unsigned int found = s_console.count;
    for (unsigned int at = 0u; (found == s_console.count) && (at < s_console.count); at += 1u)
    {
        const ReddoConsoleRow *const row = console_at(at);
        const int same =
            (row->type == wanted->type) && (row->length == wanted->length) &&
            (EMBED_CALL(memor.cmp, MemoriaCfg, .src = row->text, .other = wanted->text, .bytes = wanted->length) == 0);
        found = same ? at : found;
    }
    return found;
}

void reddo_console_put(const ReddoConsoleCfg *args)
{
    ReddoConsoleRow wanted;
    const unsigned int found = console_found(args, &wanted);
    if (found > REDDO_CONSOLE_ROWS)
    {
        return;
    }
    if (found < s_console.count)
    {
        console_at(found)->times += 1u;
        s_console.last = found;
        return;
    }
    const int full = s_console.count == REDDO_CONSOLE_ROWS;
    s_console.first = full ? ((s_console.first + 1u) % REDDO_CONSOLE_ROWS) : s_console.first;
    s_console.count += full ? 0u : 1u;
    s_console.last = s_console.count - 1u;
    *console_at(s_console.last) = wanted;
}

void reddo_console_taken(const ReddoConsoleCfg *args)
{
    ReddoConsoleRow wanted;
    const unsigned int found = console_found(args, &wanted);
    if (found >= s_console.count)
    {
        return;
    }
    for (unsigned int at = found; (at + 1u) < s_console.count; at += 1u)
    {
        *console_at(at) = *console_at(at + 1u);
    }
    s_console.count -= 1u;
    s_console.last = (s_console.count != 0u) ? (s_console.count - 1u) : 0u;
}

void reddo_console_cleared(const ReddoConsoleCfg *args)
{
    (void)args;
    s_console.first = 0u;
    s_console.count = 0u;
    s_console.last = 0u;
}

unsigned int reddo_console_rows(const ReddoConsoleCfg *args)
{
    (void)args;
    return s_console.count;
}

int reddo_console_row(const ReddoConsoleCfg *args)
{
    if (args->at >= s_console.count)
    {
        return 0;
    }
    *args->row_out = console_at(args->at);
    return 1;
}

unsigned int reddo_console_last(const ReddoConsoleCfg *args)
{
    (void)args;
    return (s_console.count != 0u) ? s_console.last : REDDO_CONSOLE_ROWS;
}

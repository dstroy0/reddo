// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// console_test.c: the rows of the Console of reddo, with no window. A text puts a row, and the same text raises the
// count of its row. A full table lets the oldest row go, and a text past the bound of a row ends with three dots
#include "../../../../../ui/reddo/console.h"
#include "../../../../../ui/reddo/reddo.h"
#include "../../check/check.h"

// The rows give no text of reddo, and thus a text is a failure
void reddo_said(const ReddoCfg *args)
{
    check_that(0, args->text);
}

// The rows refuse nothing of reddo, and thus a refusal is a failure. The answer is 1, as main.c gives it
int reddo_refused(const ReddoCfg *args)
{
    check_that(0, args->text);
    return 1;
}

// the terminated `text` put into the Console
static void put(const char *text)
{
    EMBED_CALL(reddo_console.put, ReddoConsoleCfg, .text = text,
               .length = cellul.len(&(CatenaFinitaCfg){.src = text, .cap = PLATFORM_TEXT_TO_TERMINATOR}));
}

// the count of the rows
static unsigned int rows(void)
{
    return EMBED_CALL(reddo_console.rows, ReddoConsoleCfg, .at = 0u);
}

// whether the row at the place `at` has the text `text` and came `times` times
static int row_is(unsigned int at, const char *text, unsigned int times)
{
    const ReddoConsoleRow *row = EMBED_NULL;
    return EMBED_CALL(reddo_console.row, ReddoConsoleCfg, .at = at, .row_out = &row) &&
           cellul.eq(&(CatenaFinitaCfg){.src = row->text, .other = text, .cap = REDDO_CONSOLE_BYTES}) &&
           (row->length == cellul.len(&(CatenaFinitaCfg){.src = text, .cap = REDDO_CONSOLE_BYTES})) &&
           (row->times == times);
}

// the text `row <number>` into the `room` bytes at `text`
static void numbered(char *text, embed_word room, unsigned int number)
{
    VerbaLinea line = mmgr_line_over(text, room);
    mmgr_line_put(&line, "row ");
    mmgr_line_decimal(&line, number, 1u);
    (void)mmgr_line_finish(&line);
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    const ReddoConsoleRow *row = EMBED_NULL;
    check_that((rows() == 0u) && (EMBED_CALL(reddo_console.last, ReddoConsoleCfg, .at = 0u) == REDDO_CONSOLE_ROWS),
               "a new Console has no row");
    put("");
    put("\nsecond line");
    check_that(rows() == 0u, "an empty line puts no row");
    put("a.game:3: a name\r\nmore\n");
    put("b.game:1: a name");
    check_that((rows() == 2u) && row_is(0u, "a.game:3: a name", 1u) && row_is(1u, "b.game:1: a name", 1u),
               "a row has the first line of its text");
    put("a.game:3: a name");
    check_that((rows() == 2u) && row_is(0u, "a.game:3: a name", 2u) &&
                   (EMBED_CALL(reddo_console.last, ReddoConsoleCfg, .at = 0u) == 0u),
               "the same text raises the count of its row, and that row came last");
    check_that(!EMBED_CALL(reddo_console.row, ReddoConsoleCfg, .at = 2u, .row_out = &row),
               "no row comes after the last");
    EMBED_CALL(reddo_console.put, ReddoConsoleCfg, .text = "b.game:1: a name", .length = 16u,
               .type = REDDO_CONSOLE_LOG);
    check_that((rows() == 3u) && row_is(1u, "b.game:1: a name", 1u) && row_is(2u, "b.game:1: a name", 1u) &&
                   EMBED_CALL(reddo_console.row, ReddoConsoleCfg, .at = 1u, .row_out = &row) &&
                   (row->type == REDDO_CONSOLE_ERROR) &&
                   EMBED_CALL(reddo_console.row, ReddoConsoleCfg, .at = 2u, .row_out = &row) &&
                   (row->type == REDDO_CONSOLE_LOG),
               "a log and an error with the same text are two rows");
    EMBED_CALL(reddo_console.taken, ReddoConsoleCfg, .text = "a.game:3: a name", .length = 16u);
    check_that((rows() == 2u) && row_is(0u, "b.game:1: a name", 1u) &&
                   (EMBED_CALL(reddo_console.last, ReddoConsoleCfg, .at = 0u) == 1u),
               "a row taken out leaves the others, and the newest one is the last");
    EMBED_CALL(reddo_console.taken, ReddoConsoleCfg, .text = "c.game:1: a name", .length = 16u);
    check_that(rows() == 2u, "a text with no row takes none out");
    EMBED_CALL(reddo_console.cleared, ReddoConsoleCfg, .at = 0u);
    check_that(rows() == 0u, "Clear takes out each row");
    char text[REDDO_CONSOLE_BYTES + 8u];
    for (unsigned int number = 0u; number < (REDDO_CONSOLE_ROWS + 2u); number += 1u)
    {
        numbered(text, EMBED_SIZEOF(text), number);
        put(text);
    }
    check_that((rows() == REDDO_CONSOLE_ROWS) && row_is(0u, "row 2", 1u) &&
                   row_is(REDDO_CONSOLE_ROWS - 1u, "row 129", 1u),
               "a full Console lets its oldest rows go");
    EMBED_CALL(reddo_console.cleared, ReddoConsoleCfg, .at = 0u);
    EMBED_CALL(memor.set, MemoriaCfg, .dst = text, .val = 'a', .bytes = EMBED_SIZEOF(text));
    EMBED_CALL(reddo_console.put, ReddoConsoleCfg, .text = text, .length = REDDO_CONSOLE_BYTES - 1u);
    EMBED_CALL(reddo_console.put, ReddoConsoleCfg, .text = text, .length = REDDO_CONSOLE_BYTES);
    check_that(EMBED_CALL(reddo_console.row, ReddoConsoleCfg, .at = 0u, .row_out = &row) &&
                   (row->length == REDDO_CONSOLE_BYTES - 1u) && (row->text[REDDO_CONSOLE_BYTES - 2u] == 'a'),
               "a text at the bound of a row stays whole");
    check_that(EMBED_CALL(reddo_console.row, ReddoConsoleCfg, .at = 1u, .row_out = &row) &&
                   (row->length == REDDO_CONSOLE_BYTES - 1u) && (row->text[REDDO_CONSOLE_BYTES - 5u] == 'a') &&
                   (row->text[REDDO_CONSOLE_BYTES - 4u] == '.') && (row->text[REDDO_CONSOLE_BYTES - 2u] == '.'),
               "a text past the bound of a row ends with three dots");
    return check_ended();
}

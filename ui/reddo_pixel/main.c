// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// main.c: the entry of the pixel studio, its pool, and the words of its command line. The words open files, play macros
// and run commands in their order. Each of them goes through pixel_command_run, as in the window
#include "base/pool/pool.h"
#include "base/system_calls/query_calls.h"
#include "base/system_calls/system_calls.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "pixel_macro.h"
#include "pixel_window.h"
#include "text/messages/messages.h"

// The pool of the studio, the regions of the temporary tier among them. The history of a sprite has up to 512 MiB of
// pixels. The system gives a page only where the studio writes it
#define PIXEL_POOL_BYTES (3ULL << 30u)

static Studio s_studio;

unsigned long long program_pool_bytes(int count, char **words)
{
    (void)count;
    (void)words;
    return PIXEL_POOL_BYTES - (unsigned long long)MMGR_CARCER_REGION_AREA;
}

static int word_is(const char *word, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = word, .other = other, .cap = LABEL_MAX_LEN) != 0;
}

// the line `line` with a line end, on the output or on the errors
static void line_said(VerbaLinea *line, const char *text, int error)
{
    mmgr_line_ch(line, '\n');
    const embed_word length = mmgr_line_finish(line);
    EMBED_CALL(query_errors_internal.terminal_write, QueryErrorsCtx, .errors = error, .text = text, .length = length);
}

static void message_said(const char *id)
{
    char text[ERR_MSG_MAX_LEN];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, command_line_message(id));
    line_said(&line, text, 0);
}

// what the session said last: a refusal with the macro `macro` and the line of it, where one played
static void studio_told(const char *macro)
{
    char text[PATH_MAX_LEN + ERR_MSG_MAX_LEN];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    if (macro != EMBED_NULL)
    {
        mmgr_line_put(&line, macro);
        mmgr_line_ch(&line, ':');
        mmgr_line_decimal(&line, pixel_macro_line(), 1u);
        mmgr_line_put(&line, ": ");
    }
    if (pixel_said_put(&s_studio, &line))
    {
        line_said(&line, text, s_studio.failed != 0u);
    }
}

// the command `name` with its words. A name that the studio does not have is a refusal
static int commanded(const char *name, const char *const *words, unsigned int count)
{
    const int ran =
        pixel_command_run(&(PixelCommandCfg){.studio = &s_studio, .name = name, .words = words, .count = count});
    return (ran == REACH_NONE) ? studio_refused(&s_studio, STUDIO_SAY_COMMAND_NONE, name) : ran;
}

// the answer for the keys of a macro, which thus run the commands that they run in the window
static int key_disabled(const CommandLineItem *item)
{
    return pixel_command_disabled(&s_studio, item->command);
}

// the lines of the macro that plays, each after the one before. A key runs the command that the catalog gives it, and a
// text has no place to go with no window
static int macro_lines_run(void)
{
    PixelMacroLine line;
    menus_answers(&(MenusOpenCfg){.disabled = key_disabled});
    while (pixel_macro_next(&s_studio, &line))
    {
        CommandLineItem item;
        int ran = 0;
        if (line.type == INPUT_LINE_NONE)
        {
            ran = commanded(line.text, line.words, line.count);
        }
        else if ((line.type == INPUT_LINE_KEY) && menus_keyed(&(MenusCfg){.name = line.text, .item = &item}))
        {
            ran = commanded(item.command, EMBED_NULL, 0u);
        }
        else
        {
            ran = studio_refused(&s_studio, STUDIO_SAY_KEY_NONE, line.text);
        }
        if (!ran)
        {
            pixel_macro_ended();
            return 0;
        }
    }
    return s_studio.failed == 0u;
}

// the usage: the words, and then each command of the catalog of the command line
static void usage_said(void)
{
    message_said("studio.usage");
    const unsigned int list = line_list();
    const unsigned int count = (list != 0u) ? EMBED_CALL(command_line_rows_count, MenusCfg, .list = list) : 0u;
    CommandLineItem *const rows =
        (count != 0u) ? EMBED_CALL(command_line_items_alloc, MenusCfg, .count = count) : EMBED_NULL;
    if (rows == EMBED_NULL)
    {
        return;
    }
    const unsigned int read =
        EMBED_CALL(command_line_menu_rows, MenusCfg, .list = list, .items = rows, .capacity = count);
    for (unsigned int at = 0u; at < read; at += 1u)
    {
        // a row has a word, its arguments and its label, each below LABEL_MAX_LEN bytes
        char text[4u * LABEL_MAX_LEN];
        VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
        mmgr_line_put(&line, rows[at].command);
        mmgr_line_ch(&line, ' ');
        mmgr_line_put(&line, rows[at].args);
        mmgr_line_put(&line, "\n    ");
        mmgr_line_put(&line, rows[at].label);
        line_said(&line, text, 0);
    }
    EMBED_CALL(items_release, MenusCfg, .items = rows);
}

// The words of the command line in their order. A macro comes after `--macro`. A command comes after `--run`, with the
// words up to the next option. Each other word is a file. `windowed` gets 1 where the window opens after them, which
// `--window` asks for. The answer is 1, or 0 after the line of the refusal
static int words_run(int count, char **words, int *windowed)
{
    int at = 1;
    int done = 1;
    // files alone open the window, and a macro or a command needs none
    int shows = 0;
    int runs = 0;
    while (done && (at < count))
    {
        if (word_is(words[at], "--window"))
        {
            shows = 1;
            at += 1;
            continue;
        }
        const int option = word_is(words[at], "--macro") || word_is(words[at], "--run");
        if (option && ((at + 1) >= count))
        {
            usage_said();
            return 0;
        }
        runs = option || runs;
        const char *const *const given = (const char *const *)words + at;
        if (word_is(words[at], "--macro"))
        {
            done = commanded("macro-play", given + 1, 1u);
            done = done && macro_lines_run();
            studio_told(done ? EMBED_NULL : words[at + 1]);
            at += 2;
            continue;
        }
        if (option)
        {
            unsigned int taken = 0u;
            while (((at + 2 + (int)taken) < count) && !word_is(words[at + 2 + (int)taken], "--macro") &&
                   !word_is(words[at + 2 + (int)taken], "--window") && !word_is(words[at + 2 + (int)taken], "--run"))
            {
                taken += 1u;
            }
            done = commanded(given[1], given + 2, taken) && macro_lines_run();
            at += 2 + (int)taken;
        }
        else
        {
            done = commanded("open", given, 1u);
            at += 1;
        }
        studio_told(EMBED_NULL);
    }
    *windowed = shows || !runs;
    return done;
}

int program_main(int word_count, char **words)
{
    (void)pool_made(POOL_BYTES);
    char reason[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    if (!EMBED_CALL(command_line_commands.read, CommandsCfg, .err_msg = &why))
    {
        line_said(&why, reason, 1);
        return 1;
    }
    if ((word_count > 1) && word_is(words[1], "--help"))
    {
        usage_said();
        return 0;
    }
    studio_begun(&s_studio);
    int windowed = 1;
    const int done = words_run(word_count, words, &windowed) && (!windowed || pixel_window_ran(&s_studio));
    pixel_macro_ended();
    studio_ended(&s_studio);
    return done ? 0 : 1;
}

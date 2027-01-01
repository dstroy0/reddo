// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// main.c: the entry of the music studio, its pool, and the words of its command line. A command comes after `--run`, as
// in the pixel studio. `render` plays a MIDI file into a WAV file, and `mix` plays a project into
// one. `play` plays a project on the output of the system
#include "../../includes/reddo/music/render.h"
#include "base/pool/pool.h"
#include "base/system_calls/query_calls.h"
#include "base/system_calls/system_calls.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "clz/clz.h"
#include "program/command_line/commands.h"
#include "text/messages/messages.h"

// the pool of the studio. The frames of a song are there whole, and the system gives a page only where the studio
// writes it
#define MUSIC_POOL_BYTES (3ULL << 30u)
// The words of a render: the song, the sound set and the WAV file. Those of a mix: the project and the WAV file. A play
// has the project alone
#define RENDER_WORDS 3
#define MIX_WORDS 2
#define PLAY_WORDS 1
#define SECOND_FRAMES 48000ULL

unsigned long long program_pool_bytes(int count, char **words)
{
    (void)count;
    (void)words;
    return MUSIC_POOL_BYTES - (unsigned long long)MMGR_CARCER_REGION_AREA;
}

static MusicRender s_render;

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

// the message `id`, and after it `text` and the line `number`, where they are there
static void message_said(const char *id, const char *text, embed_u32 number, int error)
{
    char said[PATH_MAX_LEN + ERR_MSG_MAX_LEN];
    VerbaLinea line = mmgr_line_over(said, EMBED_SIZEOF(said));
    mmgr_line_put(&line, command_line_message(id));
    if (text != EMBED_NULL)
    {
        mmgr_line_ch(&line, ' ');
        mmgr_line_put(&line, text);
    }
    if (number != 0u)
    {
        mmgr_line_ch(&line, ':');
        mmgr_line_decimal(&line, number, 1u);
    }
    line_said(&line, said, error);
}

// the usage: the words, and then each command of the catalog of the command line
static void usage_said(void)
{
    message_said("music.usage", EMBED_NULL, 0u, 0);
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

// each program and each drum set that the song needed and the sounds do not have, with its number in the manual
static void absent_said(void)
{
    for (embed_u32 drums = 0u; drums < 2u; drums += 1u)
    {
        for (embed_u32 word = 0u; word < SYNTH_ABSENT_WORDS; word += 1u)
        {
            embed_u64 left = s_render.absent[drums][word];
            while (left != 0ULL)
            {
                // a word that is not 0 has fewer than 64 bits before its first one
                const embed_u32 bit = (embed_u32)EMBED_CALL(clz.lead, ClzCfg, .val = left);
                left &= ~((1ULL << 63u) >> bit);
                char number[LABEL_MAX_LEN];
                VerbaLinea line = mmgr_line_over(number, EMBED_SIZEOF(number));
                mmgr_line_decimal(&line, (word * 64u) + bit + 1u, 1u);
                (void)mmgr_line_finish(&line);
                message_said((drums != 0u) ? "music.render.absent-drums" : "music.render.absent-tone", number, 0u, 0);
            }
        }
    }
}

// the count `count` after the message `id`, where it is not 0
static void count_said(const char *id, embed_u64 count)
{
    char number[LABEL_MAX_LEN];
    VerbaLinea line = mmgr_line_over(number, EMBED_SIZEOF(number));
    // a count past 32 bits is a day of sound, and the line says the top of them
    mmgr_line_decimal(&line, (count < 0xffffffffULL) ? (unsigned int)count : 0xffffffffu, 1u);
    (void)mmgr_line_finish(&line);
    if (count != 0ULL)
    {
        message_said(id, number, 0u, 0);
    }
}

// the file of the render, or the project of a play, with its length in minutes and seconds
static void done_said(void)
{
    char text[PATH_MAX_LEN + ERR_MSG_MAX_LEN];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    const embed_u64 seconds = s_render.frames / SECOND_FRAMES;
    mmgr_line_put(&line, (s_render.out != EMBED_NULL) ? s_render.out : s_render.project);
    mmgr_line_ch(&line, ' ');
    // the length of a render fits its cell, and thus its seconds are far inside 32 bits
    mmgr_line_decimal(&line, (unsigned int)(seconds / 60ULL), 1u);
    mmgr_line_ch(&line, ':');
    mmgr_line_decimal(&line, (unsigned int)(seconds % 60ULL), 2u);
    line_said(&line, text, 0);
}

// the render in s_render, with what it says
static int render_run(void)
{
    static const char *const s_refusals[] = {
        "",
        "music.render.unread",
        "music.render.line",
        "music.render.no-cell",
        "music.render.song",
        "music.render.sounds",
        "music.render.recording",
        "music.render.rate",
        "music.render.circle",
        "music.render.unwritten",
        "music.render.no-output",
        "music.render.output-lost",
    };
    const embed_u32 answer = music_rendered(&s_render);
    if (answer == PROJECT_READ)
    {
        absent_said();
        if (s_render.other_port != 0u)
        {
            message_said("music.render.other-port", EMBED_NULL, 0u, 0);
        }
        count_said("music.render.gaps", s_render.gaps);
        count_said("music.render.clipped", s_render.clipped);
        done_said();
        return 1;
    }
    // an output of the system has no path to say
    const int output = answer > RENDER_UNWRITTEN;
    const char *const path = (answer == RENDER_UNWRITTEN) ? s_render.out : s_render.refused;
    message_said(s_refusals[answer], output ? EMBED_NULL : path, (answer < RENDER_UNWRITTEN) ? s_render.line : 0u, 1);
    return 0;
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
    int at = 1;
    int done = word_count > 1;
    while (done && (at < word_count))
    {
        // the words after `--run` and the command
        const int left = word_count - (at + 2);
        const int runs = (left > 0) && word_is(words[at], "--run");
        char **const args = words + at + 2;
        const int song = runs && (left >= RENDER_WORDS) && word_is(words[at + 1], "render");
        const int plays = runs && word_is(words[at + 1], "play");
        done = song || plays || (runs && (left >= MIX_WORDS) && word_is(words[at + 1], "mix"));
        if (done)
        {
            s_render = song ? (MusicRender){.song = args[0], .sounds = args[1], .out = args[2]}
                            : (MusicRender){.project = args[0], .out = plays ? EMBED_NULL : args[1]};
            if (!render_run())
            {
                return 1;
            }
            at += 2 + (song ? RENDER_WORDS : (plays ? PLAY_WORDS : MIX_WORDS));
        }
    }
    if (!done)
    {
        usage_said();
    }
    return (done || ((word_count > 1) && word_is(words[1], "--help"))) ? 0 : 1;
}

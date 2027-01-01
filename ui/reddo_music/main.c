// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// main.c: the entry of the music studio, its pool, and the words of its command line. A command comes after `--run`, as
// in the pixel studio. `render` plays a MIDI file into a WAV file, and `mix` plays a project into
// one. `play` plays a project on the output of the system, and `live` plays a sound set from a
// keyboard.
//
// `send` gives a MIDI file to a sound module, and `ports` lists the MIDI ports.
// `sound-priority` is a setting, which puts the studio ahead of the other programs while it plays. `--window` opens the
// window, and so does a line with no words
#include "../../includes/reddo/audio/audio_device.h"
#include "../../includes/reddo/music/render.h"
#include "base/pool/pool.h"
#include "base/system_calls/query_calls.h"
#include "base/system_calls/system_calls.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "clz/clz.h"
#include "program/command_line/commands.h"
#include "program/command_line/saved_setting.h"
#include "studio.h"
#include "text/messages/messages.h"

// the pool of the studio. The frames of a song are there whole, and the system gives a page only where the studio
// writes it
#define MUSIC_POOL_BYTES (3ULL << 30u)
// The commands after `--run`, and the count of the words after the longest one
#define RUN_RENDER 0u
#define RUN_MIX 1u
#define RUN_PLAY 2u
#define RUN_LIVE 3u
#define RUN_SEND 4u
#define RUN_PORTS 5u
#define RUN_PRIORITY 6u
#define RUNS 7u
#define RUN_WORDS 3u
#define SECOND_FRAMES 48000ULL
// the setting of the command `sound-priority`
#define PRIORITY_KEY "sound-priority"

unsigned long long program_pool_bytes(int count, char **words)
{
    (void)count;
    (void)words;
    return MUSIC_POOL_BYTES - (unsigned long long)MMGR_CARCER_REGION_AREA;
}

static MusicRender s_render;
// 1 while the studio is ahead of the other programs
static embed_u32 s_raised;
static MidiPort s_ports[MIDI_PORTS];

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

// the file of the render, or what played, with its length in minutes and seconds
static void done_said(void)
{
    char text[PATH_MAX_LEN + ERR_MSG_MAX_LEN];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    const embed_u64 seconds = s_render.frames / SECOND_FRAMES;
    const char *const text_of[] = {s_render.out, s_render.project, s_render.song, s_render.sounds};
    embed_u32 first = 0u;
    while (text_of[first] == EMBED_NULL)
    {
        first += 1u;
    }
    mmgr_line_put(&line, text_of[first]);
    mmgr_line_ch(&line, ' ');
    // the length of a render fits its cell, and thus its seconds are far inside 32 bits
    mmgr_line_decimal(&line, (unsigned int)(seconds / 60ULL), 1u);
    mmgr_line_ch(&line, ':');
    mmgr_line_decimal(&line, (unsigned int)(seconds % 60ULL), 2u);
    line_said(&line, text, 0);
}

// the answer `answer` of the run in s_render, with what it says
static int answer_said(embed_u32 answer)
{
    static const char *const s_refusals[RENDER_ANSWERS] = {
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
        "music.render.no-midi",
        "music.render.no-port",
    };
    if (answer == PROJECT_READ)
    {
        absent_said();
        if (s_render.other_port != 0u)
        {
            message_said("music.render.other-port", EMBED_NULL, 0u, 0);
        }
        count_said("music.render.gaps", s_render.gaps);
        count_said("music.render.empty", s_render.empty);
        if ((s_render.empty != 0u) && (s_raised == 0u))
        {
            message_said("music.priority.offer", EMBED_NULL, 0u, 0);
        }
        count_said("music.render.clipped", s_render.clipped);
        count_said("music.render.load", s_render.load);
        count_said("music.render.load-most", s_render.load_most);
        done_said();
        return 1;
    }
    // an output of the system has no path to say
    const int output = answer > RENDER_UNWRITTEN;
    const char *const own = (answer == RENDER_NO_PORT) ? s_render.port : EMBED_NULL;
    const char *const path = (answer == RENDER_UNWRITTEN) ? s_render.out : s_render.refused;
    message_said(s_refusals[answer], output ? own : path, (answer < RENDER_UNWRITTEN) ? s_render.line : 0u, 1);
    return 0;
}

// a line for each MIDI port of the system, with its id, its name and the ways of its messages
static void ports_said(void)
{
    const embed_u32 count = midi_device_listed(s_ports);
    if (count == 0u)
    {
        message_said("music.port.none", EMBED_NULL, 0u, 0);
    }
    for (embed_u32 at = 0u; at < count; at += 1u)
    {
        const MidiPort *const port = &s_ports[at];
        const char *const way = (port->gives != 0u) ? "music.port.gives" : "music.port.takes";
        char text[(2u * MIDI_PORT_BYTES) + LABEL_MAX_LEN];
        VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
        mmgr_line_put(&line, port->id);
        mmgr_line_ch(&line, ' ');
        mmgr_line_put(&line, port->name);
        mmgr_line_put(&line, " (");
        mmgr_line_put(&line, command_line_message(((port->gives & port->takes) != 0u) ? "music.port.both" : way));
        mmgr_line_ch(&line, ')');
        line_said(&line, text, 0);
    }
}

// The setting `sound-priority` saved as `word`, on or off, and then what it is. The answer is 0 for another word
static int priority_ran(const char *word)
{
    const int on = (word != EMBED_NULL) && word_is(word, "on");
    if ((word != EMBED_NULL) && !on && !word_is(word, "off"))
    {
        usage_said();
        return 0;
    }
    if (word != EMBED_NULL)
    {
        EMBED_CALL(saved_setting.save, SavedSettingCfg, .key = PRIORITY_KEY, .value = on ? "true" : EMBED_NULL);
    }
    const int saved = EMBED_CALL(saved_setting.on, SavedSettingCfg, .key = PRIORITY_KEY);
    message_said(saved ? "music.priority.on" : "music.priority.off", EMBED_NULL, 0u, 0);
    if (saved)
    {
        message_said("music.priority.warning", EMBED_NULL, 0u, 0);
    }
    return (word == EMBED_NULL) || (saved == on);
}

static void stop_heard(int number)
{
    (void)number;
    music_stopped();
}

// whether the command `run` plays at the times of its song
static int run_plays(embed_u32 run)
{
    return (run >= RUN_PLAY) && (run <= RUN_SEND);
}

// the command `run` with its words at `args`, where one that is not there is EMBED_NULL
static int command_run(embed_u32 run, char *const args[RUN_WORDS])
{
    s_render = (MusicRender){0};
    switch (run)
    {
    case RUN_PORTS:
        ports_said();
        return 1;
    case RUN_PRIORITY:
        return priority_ran(args[0]);
    case RUN_RENDER:
        s_render = (MusicRender){.song = args[0], .sounds = args[1], .out = args[2]};
        break;
    case RUN_MIX:
        s_render = (MusicRender){.project = args[0], .out = args[1]};
        break;
    case RUN_PLAY:
        s_render = (MusicRender){.project = args[0], .port = args[1]};
        break;
    case RUN_LIVE:
        s_render = (MusicRender){.sounds = args[0], .port = args[1]};
        break;
    default:
        s_render = (MusicRender){.song = args[0], .port = args[1]};
        break;
    }
    if (run_plays(run))
    {
        // a play that stops by Ctrl-C ends as one that played to its end, and the module at a port gets its keys up
        (void)platform_signal_handled(PLATFORM_SIGNAL_INTERRUPT, stop_heard);
        (void)platform_signal_handled(PLATFORM_SIGNAL_TERMINATE, stop_heard);
    }
    return answer_said((run == RUN_SEND) ? music_sent(&s_render) : music_rendered(&s_render));
}

// The command at the word `at`, which is a `--run`, into `run` and its words into `args`. The answer is the count of
// the words up to the next command, or 0 where they are no command
static int command_read(int word_count, char **words, int at, embed_u32 *run, char *args[RUN_WORDS])
{
    static const struct
    {
        const char *word;
        embed_u32 least;
        embed_u32 most;
    } s_runs[RUNS] = {{"render", 3u, 3u}, {"mix", 2u, 2u},   {"play", 1u, 2u},      {"live", 1u, 2u},
                      {"send", 2u, 2u},   {"ports", 0u, 0u}, {PRIORITY_KEY, 0u, 1u}};
    if (((at + 1) >= word_count) || !word_is(words[at], "--run"))
    {
        return 0;
    }
    *run = 0u;
    while ((*run < RUNS) && !word_is(words[at + 1], s_runs[*run].word))
    {
        *run += 1u;
    }
    if (*run == RUNS)
    {
        return 0;
    }
    embed_u32 count = 0u;
    for (embed_u32 each = 0u; each < RUN_WORDS; each += 1u)
    {
        const int next = at + 2 + (int)each;
        const int own =
            (count == each) && (count < s_runs[*run].most) && (next < word_count) && !word_is(words[next], "--run");
        args[each] = own ? words[next] : EMBED_NULL;
        count += own ? 1u : 0u;
    }
    return (count >= s_runs[*run].least) ? (2 + (int)count) : 0;
}

// The studio put ahead of the other programs, where its setting asks for it and a command of the line plays. A render
// takes each processor that it gets, and ahead of the others it would stop them. Thus a line that renders too stays at
// the normal level. The workers of the rings live up to the end of the program. Thus the whole line has one level, from
// before its first command
static void priority_taken(int word_count, char **words)
{
    int plays = 0;
    int renders = 0;
    embed_u32 run = 0u;
    char *args[RUN_WORDS];
    int taken = 0;
    for (int at = 1; (at < word_count) && ((taken = command_read(word_count, words, at, &run, args)) != 0); at += taken)
    {
        plays |= run_plays(run);
        renders |= (run == RUN_RENDER) || (run == RUN_MIX);
    }
    if (!plays || !EMBED_CALL(saved_setting.on, SavedSettingCfg, .key = PRIORITY_KEY))
    {
        return;
    }
    s_raised = renders ? 0u : audio_device.raised();
    const char *const refused = renders ? "music.priority.renders" : "music.priority.refused";
    message_said((s_raised != 0u) ? "music.priority.warning" : refused, EMBED_NULL, 0u, 0);
}

// The window, with the project `path` in it where that is not EMBED_NULL. A project that does not read leaves the
// window open with the reason on its status bar
static int windowed(const char *path)
{
    if (EMBED_CALL(saved_setting.on, SavedSettingCfg, .key = PRIORITY_KEY))
    {
        s_raised = audio_device.raised();
    }
    if (path != EMBED_NULL)
    {
        (void)studio_opened(path);
    }
    return studio_window_ran();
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
    if ((word_count == 1) || word_is(words[1], "--window"))
    {
        return windowed((word_count > 2) ? words[2] : EMBED_NULL) ? 0 : 1;
    }
    priority_taken(word_count, words);
    int at = 1;
    int done = word_count > 1;
    while (done && (at < word_count))
    {
        embed_u32 run = 0u;
        char *args[RUN_WORDS];
        const int taken = command_read(word_count, words, at, &run, args);
        done = taken != 0;
        if (done && !command_run(run, args))
        {
            return 1;
        }
        at += taken;
    }
    if (!done)
    {
        usage_said();
    }
    return (done || ((word_count > 1) && word_is(words[1], "--help"))) ? 0 : 1;
}

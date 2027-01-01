// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// studio_macro.c: the session as a macro, and the play of a macro (studio.h). A macro is a text with a command in each
// line, as rpx has it. A line `at` with a number has the milliseconds from its start at which the next lines are due.
//
// Each command of a person goes into a shadow as such a line, and each key as a line `midi`. The pointer moves a fader
// or a note without a command, and its line is that of the command that does the same. The session starts at the last
// open or save of the project. Its first lines bring a studio to the state that it had then.
//
// A play takes its lines out of the same shadow. They run as the commands of a person, and thus they go into the
// session again
#include "studio.h"

#include "../../includes/reddo/music/music_files.h"
#include "../../includes/reddo/reddo2d/statement.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "program/machine/reach.h"

// the most bytes of a line, and those that wait for one write
#define LINE_MOST (2u * PATH_MAX_LEN)
#define STAGE (2u * LINE_MOST)
// the most bytes of a macro in a file
#define MACRO_MOST (1ULL << 30u)
// the last time of a line, 24 days
#define TIME_MOST 0x7fffffff

// The shadow, and the `staged` bytes at `stage` that come after its own. `placed` is the byte after the start of the
// last line where that is a place, or 0. The session starts at its byte `from`, at the time `started`. `told` is the
// time of its last line, and `key` the number of the next message of the log of the keys.
//
// A play goes from the byte `at` to the byte `end`. It began at the time `begun`, and its next line is due `due` after
// that. `line` and `words` are the line that runs
typedef struct
{
    FilePaged shadow;
    char stage[STAGE];
    embed_u32 staged;
    embed_u32 placed;
    embed_u64 from;
    embed_u32 started;
    embed_u32 told;
    embed_u64 key;
    int plays;
    embed_u64 at;
    embed_u64 end;
    embed_u32 begun;
    embed_u32 due;
    char line[LINE_MOST];
    char words[LINE_MOST + REDDO2D_WORDS];
    const char *word[REDDO2D_WORDS];
} StudioMacroCtx;

static StudioMacroCtx s_macro;

// ---- the session ----

void studio_session_begun(const char *path)
{
    (void)EMBED_CALL(file_paging_open, FilePagingOpenCfg, .paged = &s_macro.shadow, .path = "", .shadow = path,
                     .owner = g_game_owner);
}

// the bytes that wait, into the shadow. The answer is 0 where it takes none
static int session_settled(void)
{
    if (s_macro.shadow.owner == EMBED_NULL)
    {
        return 0;
    }
    const embed_u32 staged = s_macro.staged;
    unsigned long long from = 0ULL;
    s_macro.staged = 0u;
    s_macro.placed = 0u;
    return (staged == 0u) || (EMBED_CALL(file_paging_shadow_put, FilePagingShadowCfg, .paged = &s_macro.shadow,
                                         .text = s_macro.stage, .size = staged, .at_out = &from) == FILE_PAGE_DONE);
}

// the writer of a line for the time `ms`, with the line of that time before it where it is a later one
static VerbaLinea line_begun(embed_u32 ms)
{
    if ((STAGE - s_macro.staged) < LINE_MOST)
    {
        (void)session_settled();
    }
    VerbaLinea line = mmgr_line_over(s_macro.stage + s_macro.staged, STAGE - s_macro.staged);
    const embed_u32 time = ms - s_macro.started;
    // a command can have a line after the keys that came while it ran
    if ((embed_i32)(time - s_macro.told) > 0)
    {
        mmgr_line_put(&line, "at ");
        mmgr_line_decimal(&line, time, 1u);
        mmgr_line_ch(&line, '\n');
        s_macro.told = time;
    }
    return line;
}

static void line_ended(VerbaLinea *line)
{
    s_macro.placed = 0u;
    mmgr_line_ch(line, '\n');
    s_macro.staged += (mmgr_line_finish(line) != 0ULL) ? (embed_u32)line->at : 0u;
}

static void words_noted(embed_u32 ms, const char *command, const char *const *words, unsigned int count)
{
    VerbaLinea line = line_begun(ms);
    mmgr_line_put(&line, command);
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        mmgr_line_ch(&line, ' ');
        statement_name_put(&line, words[at]);
    }
    line_ended(&line);
}

static void numbers_noted(embed_u32 ms, const char *command, const embed_i64 *numbers, unsigned int count)
{
    VerbaLinea line = line_begun(ms);
    mmgr_line_put(&line, command);
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        mmgr_line_ch(&line, ' ');
        studio_number_put(&line, numbers[at]);
    }
    line_ended(&line);
}

// the keys of the log up to the time `until`, each as a line
static void keys_noted(Studio *at, embed_u32 until)
{
    TakeKey key;
    while (key_log_at(&at->session.log, s_macro.key, &key) && ((embed_i32)(until - key.ms) >= 0))
    {
        const embed_i64 numbers[] = {key.status, key.first, key.second};
        numbers_noted(key.ms, "midi", numbers, 3u);
        s_macro.key += 1ULL;
    }
}

void studio_noted(Studio *at, const char *command, const embed_i64 *numbers, unsigned int count)
{
    if (s_macro.shadow.owner != EMBED_NULL)
    {
        const embed_u32 now = take_clock_ms();
        keys_noted(at, now);
        numbers_noted(now, command, numbers, count);
    }
}

void studio_command_noted(Studio *at, embed_u32 ms, const char *command, const char *const *words, unsigned int count)
{
    if (s_macro.shadow.owner != EMBED_NULL)
    {
        keys_noted(at, ms);
        words_noted(ms, command, words, count);
    }
}

void studio_place_noted(Studio *at)
{
    if (s_macro.shadow.owner == EMBED_NULL)
    {
        return;
    }
    keys_noted(at, take_clock_ms());
    // a place right after another one is the only one that counts, as after a stop in a replay
    s_macro.staged = (s_macro.placed != 0u) ? (s_macro.placed - 1u) : s_macro.staged;
    VerbaLinea line = line_begun(take_clock_ms());
    const embed_u32 start = s_macro.staged + (embed_u32)line.at;
    mmgr_line_put(&line, "locate-frame");
    mmgr_line_ch(&line, ' ');
    mmgr_line_decimal(&line, at->session.place, 1u);
    line_ended(&line);
    s_macro.placed = start + 1u;
}

// `number`, which has `digits` digits after its point, and then the channel, as the line of `command`
static void fixed_noted(embed_u32 ms, const char *command, int number, unsigned int digits, embed_u32 channel)
{
    const unsigned int size = (unsigned int)((number < 0) ? -number : number);
    const unsigned int part = (digits == 2u) ? 100u : 10u;
    VerbaLinea line = line_begun(ms);
    mmgr_line_put(&line, command);
    mmgr_line_ch(&line, ' ');
    if (number < 0)
    {
        mmgr_line_ch(&line, '-');
    }
    mmgr_line_decimal(&line, size / part, 1u);
    mmgr_line_ch(&line, '.');
    mmgr_line_decimal(&line, size % part, digits);
    mmgr_line_ch(&line, ' ');
    mmgr_line_decimal(&line, channel, 1u);
    line_ended(&line);
}

static void channel_switched(embed_u32 ms, const char *command, embed_u32 channel, int on)
{
    VerbaLinea line = line_begun(ms);
    mmgr_line_put(&line, command);
    mmgr_line_ch(&line, ' ');
    mmgr_line_decimal(&line, channel, 1u);
    mmgr_line_ch(&line, ' ');
    // a macro has 1 and 0, which each language of the program reads
    mmgr_line_ch(&line, on ? '1' : '0');
    line_ended(&line);
}

static void level_noted(const Studio *at, embed_u32 ms, embed_u32 channel)
{
    fixed_noted(ms, "level", studio_level_read(at->session.channel[channel].level), 2u, channel);
}

static void pan_noted(const Studio *at, embed_u32 ms, embed_u32 channel)
{
    // the pan has 1/10 of a percent
    fixed_noted(ms, "pan", at->session.channel[channel].pan, 1u, channel);
}

void studio_level_noted(Studio *at, embed_u32 channel)
{
    if (s_macro.shadow.owner != EMBED_NULL)
    {
        level_noted(at, take_clock_ms(), channel);
    }
}

void studio_pan_noted(Studio *at, embed_u32 channel)
{
    if (s_macro.shadow.owner != EMBED_NULL)
    {
        pan_noted(at, take_clock_ms(), channel);
    }
}

void studio_switch_noted(Studio *at, const char *command, embed_u32 channel, int on)
{
    if (s_macro.shadow.owner != EMBED_NULL)
    {
        keys_noted(at, take_clock_ms());
        channel_switched(take_clock_ms(), command, channel, on);
    }
}

// the switch of the command `command`, on or off
static void switch_noted(const char *command, int on)
{
    numbers_noted(s_macro.started, command, &(embed_i64){on ? 1 : 0}, 1u);
}

static void number_noted(const char *command, embed_i64 number)
{
    numbers_noted(s_macro.started, command, &number, 1u);
}

// the mixer, which a save leaves as it is. A level has 1/100 dB
static void mixer_noted(const Studio *at)
{
    for (embed_u32 channel = 0u; channel < MIX_CHANNELS; channel += 1u)
    {
        if ((channel != MIX_MASTER) && (studio_track_of(at, channel) == STUDIO_NONE))
        {
            continue;
        }
        const MixChannel *const own = &at->session.channel[channel];
        level_noted(at, s_macro.started, channel);
        pan_noted(at, s_macro.started, channel);
        channel_switched(s_macro.started, "mute", channel, own->muted != 0u);
        channel_switched(s_macro.started, "solo", channel, own->soloed != 0u);
    }
}

void studio_session_noted(Studio *at, int saved)
{
    if (!session_settled())
    {
        return;
    }
    s_macro.from = s_macro.shadow.shadow_used;
    s_macro.started = take_clock_ms();
    s_macro.told = 0u;
    s_macro.key = key_log_count(&at->session.log);
    const char *const path = at->path;
    words_noted(s_macro.started, "open", &path, 1u);
    switch_noted("show-keyboard", at->piano.shown);
    switch_noted("show-sequencer", at->steps.shown);
    switch_noted("count-in", at->counts);
    number_noted("velocity", at->piano.velocity);
    number_noted("step-size", at->steps.size);
    number_noted("step-length", at->steps.length);
    number_noted("step-swing", at->steps.swing);
    switch_noted("punch-in", at->punches[STUDIO_LEFT]);
    switch_noted("punch-out", at->punches[STUDIO_RIGHT]);
    number_noted("left-locator-frame", (embed_i64)at->locator[STUDIO_LEFT]);
    number_noted("right-locator-frame", (embed_i64)at->locator[STUDIO_RIGHT]);
    switch_noted("cycle", at->cycles);
    if (!saved)
    {
        return;
    }
    mixer_noted(at);
    number_noted("select-track", at->channel);
    number_noted("locate-frame", (embed_i64)session_place(&at->session));
    if (at->session.rolls != 0u)
    {
        words_noted(s_macro.started, "play", EMBED_NULL, 0u);
    }
    if (at->recording)
    {
        words_noted(s_macro.started, "record", EMBED_NULL, 0u);
    }
}

int studio_session_saved(Studio *at, const char *path)
{
    keys_noted(at, take_clock_ms());
    if (!session_settled())
    {
        studio_said("music.say.no-shadow", EMBED_NULL, 1);
        return 0;
    }
    const embed_u64 size = s_macro.shadow.shadow_used - s_macro.from;
    char *const bytes = g_platform_guard->temporary_buf_alloc(size + 1ULL, g_game_owner);
    if (bytes == EMBED_NULL)
    {
        return studio_answered(PROJECT_NO_CELL);
    }
    const int saved = (EMBED_CALL(file_paging_shadow_read, FilePagingShadowCfg, .paged = &s_macro.shadow,
                                  .bytes = bytes, .size = size, .at = s_macro.from) == FILE_PAGE_DONE) &&
                      platform_file_written(path, bytes, size);
    g_platform_guard->buf_release(bytes, g_game_owner);
    studio_said(saved ? "music.say.saved" : "music.say.not-saved", path, !saved);
    return saved;
}

void studio_session_ended(void)
{
    if (s_macro.shadow.owner != EMBED_NULL)
    {
        EMBED_CALL(file_paging_close, FilePagingCfg, .paged = &s_macro.shadow);
    }
}

// ---- the play ----

int studio_macro_plays(void)
{
    return s_macro.plays;
}

void studio_macro_ended(void)
{
    s_macro.plays = 0;
}

static int macro_begun(embed_u64 from, embed_u64 to)
{
    s_macro.at = from;
    s_macro.end = to;
    s_macro.begun = take_clock_ms();
    s_macro.due = 0u;
    s_macro.plays = 1;
    return 1;
}

int studio_session_played(Studio *at)
{
    keys_noted(at, take_clock_ms());
    if (!session_settled())
    {
        studio_said("music.say.no-shadow", EMBED_NULL, 1);
        return 0;
    }
    return macro_begun(s_macro.from, s_macro.shadow.shadow_used);
}

int studio_macro_played(const char *path)
{
    void *bytes = EMBED_NULL;
    embed_u64 length = 0ULL;
    if (music_file_read(path, MACRO_MOST, 1, &bytes, &length) != MUSIC_FILE_READ)
    {
        studio_said("music.render.unread", path, 1);
        return 0;
    }
    unsigned long long from = 0ULL;
    // the macro is no part of the session, and its lines go into the session once they ran
    const int put = session_settled() &&
                    (EMBED_CALL(file_paging_shadow_put, FilePagingShadowCfg, .paged = &s_macro.shadow,
                                .text = (const char *)bytes, .size = length, .at_out = &from) == FILE_PAGE_DONE);
    g_platform_guard->buf_release(bytes, g_game_owner);
    if (!put)
    {
        studio_said("music.say.no-shadow", EMBED_NULL, 1);
        return 0;
    }
    return macro_begun(from, from + length);
}

// The words of the next line with a command, each with a zero after it, and their count, or 0 at the end. A line that
// does not read ends the play
static unsigned int line_read(void)
{
    unsigned int count = 0u;
    while ((count == 0u) && (s_macro.at < s_macro.end))
    {
        const embed_u64 left = s_macro.end - s_macro.at;
        const unsigned int size = (left < LINE_MOST) ? (unsigned int)left : LINE_MOST;
        StatementWord word[REDDO2D_WORDS];
        if (EMBED_CALL(file_paging_shadow_read, FilePagingShadowCfg, .paged = &s_macro.shadow, .bytes = s_macro.line,
                       .size = size, .at = s_macro.at) != FILE_PAGE_DONE)
        {
            studio_said("music.say.no-shadow", EMBED_NULL, 1);
            return 0u;
        }
        const StatementLine line = statement_line(s_macro.line, size, 0u);
        if ((line.next > LINE_MOST) || (statement_words_split(line.text, line.length, word, &count) != REDDO2D_READ))
        {
            studio_said("music.say.macro-line", EMBED_NULL, 1);
            return 0u;
        }
        s_macro.at += line.next;
        // a line of a semicolon is a note for a person
        count = ((count != 0u) && (word[0].length != 0u) && (word[0].text[0] == ';')) ? 0u : count;
        VerbaLinea put = mmgr_line_over(s_macro.words, EMBED_SIZEOF(s_macro.words));
        for (unsigned int each = 0u; each < count; each += 1u)
        {
            s_macro.word[each] = put.out + put.at;
            (void)mmgr_line_put_n(&put, word[each].text, word[each].length);
            mmgr_line_ch(&put, '\0');
        }
    }
    return count;
}

// The line with `count` words. The answer is 0 where its command refuses, and the reason is on the status bar
static int line_ran(unsigned int count)
{
    const StatementWord name = {s_macro.word[0], (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg,
                                                                          .src = s_macro.word[0], .cap = LINE_MOST)};
    if (statement_word_is(name, "at"))
    {
        embed_u64 time = 0ULL;
        if ((count != 2u) || !studio_whole_read(s_macro.word[1], TIME_MOST, &time))
        {
            studio_said("music.say.macro-line", EMBED_NULL, 1);
            return 0;
        }
        s_macro.due = (embed_u32)time;
        return 1;
    }
    const int ran = studio_command_ran(s_macro.word[0], s_macro.word + 1, count - 1u, 0);
    if (ran == REACH_NONE)
    {
        studio_said("music.say.macro-line", s_macro.word[0], 1);
    }
    if (statement_word_is(name, "open"))
    {
        // the times of a session count from the end of its open
        s_macro.begun = take_clock_ms() - s_macro.due;
    }
    return (ran != 0) && (ran != REACH_NONE);
}

unsigned long long studio_macro_stepped(Studio *at, unsigned long long now_ms)
{
    if (s_macro.shadow.owner == EMBED_NULL)
    {
        return 0ULL;
    }
    keys_noted(at, take_clock_ms());
    while (s_macro.plays)
    {
        const embed_u32 elapsed = take_clock_ms() - s_macro.begun;
        if ((embed_i32)(s_macro.due - elapsed) > 0)
        {
            return now_ms + (s_macro.due - elapsed);
        }
        const unsigned int count = line_read();
        const int ends = count == 0u;
        if (ends && (s_macro.at == s_macro.end))
        {
            studio_said("music.say.macro-ended", EMBED_NULL, 0);
        }
        // a command of the macro can end the play, and thus the end comes from both
        s_macro.plays = !ends && line_ran(count) && s_macro.plays;
        studio_window()->owed = 1;
    }
    return 0ULL;
}

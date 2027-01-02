// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_mix.c: the word `mix` of reddo. `reddo mix <skeleton> <name> <animation>...` puts an animation into the
// skeleton that plays the others at one time, each over those before it (merge.h). An animation with a `+` before its
// name adds its change to the pose under it.
//
// `--seconds <n>` gives the length of the mix, and without it the mix is as long as its longest animation. `--replace`
// takes the place of an animation with the name of the mix
#include "../../includes/reddo/reddo2d/merge.h"
#include "../../includes/reddo/reddo2d/statement.h"
#include "reddo.h"
#include "reddo_started.h"

// the places of the skeleton and of the name among the words, and the first word after them
#define MIX_SKELETON 2
#define MIX_NAME 3
#define MIX_FIRST 4

// the words of a run: the parts of the mix with their count, its seconds, and whether it replaces
typedef struct
{
    Reddo2dMixPart part[REDDO2D_MIX_PARTS];
    unsigned int parts;
    double seconds;
    int replaces;
} ReddoMixRun;

static int mix_word_is(const char *one, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = one, .other = other, .cap = PATH_MAX_LEN) != 0;
}

// the seconds of the word `text` into `run`: 1, or 0 for a word that is no number above 0
static int mix_seconds_read(const char *text, ReddoMixRun *run)
{
    // a word of the command line is far shorter than an unsigned int counts
    const unsigned int length =
        (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = REDDO2D_CHAIN_BYTES);
    return (statement_number((StatementWord){text, length}, &run->seconds) == REDDO2D_READ) && (run->seconds > 0.0);
}

// the words of `args` into `run`. 1, or 0 where they are those of no mix
static int mix_run_read(const ReddoWordsCfg *args, ReddoMixRun *run)
{
    int reads = (args->count > MIX_FIRST) && (args->words[MIX_SKELETON][0] != '-') && (args->words[MIX_NAME][0] != '-');
    for (int at = MIX_FIRST; reads && (at < args->count); at += 1)
    {
        const char *const word = args->words[at];
        if (mix_word_is(word, "--replace"))
        {
            run->replaces = 1;
            continue;
        }
        if (mix_word_is(word, "--seconds"))
        {
            at += 1;
            reads = (at < args->count) && mix_seconds_read(args->words[at], run);
            continue;
        }
        const unsigned int adds = (word[0] == '+') ? 1u : 0u;
        reads = (word[0] != '-') && (word[adds] != '\0') && (run->parts < REDDO2D_MIX_PARTS);
        if (reads)
        {
            run->part[run->parts] = (Reddo2dMixPart){&word[adds], adds};
            run->parts += 1u;
        }
    }
    return reads && (run->parts != 0u);
}

// The message `id` said for the skeleton at `path`, with the name `name`
static void mix_said(const char *id, const char *path, const char *name)
{
    char said[PATH_MAX_LEN + ERR_MSG_MAX_LEN];
    VerbaLinea line = mmgr_line_over(said, EMBED_SIZEOF(said));
    command_line_message_put(&(MessageCfg){.id = id,
                                           .out = &line,
                                           .names = (const char *const[]){"path", "name"},
                                           .values = (const char *const[]){path, name},
                                           .count = 2u});
    mmgr_line_ch(&line, '\n');
    (void)mmgr_line_finish(&line);
    EMBED_CALL(reddo_said, ReddoCfg, .text = said);
}

int reddo_mixed(const ReddoWordsCfg *args)
{
    ReddoMixRun run = {.parts = 0u};
    if (!mix_run_read(args, &run))
    {
        reddo_message_said("reddo.mix-usage");
        return 2;
    }
    const char *const path = args->words[MIX_SKELETON];
    char *into = EMBED_NULL;
    unsigned long long got = 0ULL;
    unsigned int line = 0u;
    unsigned int refused = 0u;
    unsigned int answer = EMBED_CALL(reddo_file_read, ReddoFileCfg, .path = path, .text_out = &into, .got_out = &got);
    PlatformText text;
    platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(g_reddo_owner), PLATFORM_TIER_MOVABLE);
    if (answer == REDDO2D_READ)
    {
        // the text is under 64 MiB, as the read checks, and fits an unsigned int
        answer = EMBED_CALL(reddo2d_merge.mixed, Reddo2dMergeCfg, .into = {into, (unsigned int)got},
                            .name = args->words[MIX_NAME], .parts_read = run.part, .parts = run.parts,
                            .seconds = run.seconds, .replaces = run.replaces, .text_out = &text,
                            .refused_out = &refused, .line_out = &line, .owner = g_reddo_owner);
    }
    if (answer == REDDO2D_READ)
    {
        const int written = platform_file_written(path, platform_text_bytes(&text), platform_text_size(&text));
        answer = written ? REDDO2D_READ : REDDO2D_UNWRITTEN;
    }
    platform_text_ended(&text);
    if (into != EMBED_NULL)
    {
        g_platform_guard->buf_release(into, g_reddo_owner);
    }
    if (answer == REDDO2D_NAME_UNKNOWN)
    {
        mix_said("reddo.mix-unknown", path, run.part[refused].name);
        return 1;
    }
    if (answer != REDDO2D_READ)
    {
        (void)reddo_file_refused(path, line, answer);
        return 1;
    }
    mix_said("reddo.mixed", path, args->words[MIX_NAME]);
    return 0;
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// music_rules.c: the words of the files of the music studio (music_rules.h). The program reads the ruleset once and
// keeps it, as the pixel studio does (pixel_rules.c)
#include "music_rules.h"

#include "../reddo2d/rules.h"
#include "base/job_ring/job_ring.h"
#include "endian/endian.h"

static Reddo2dRules s_rules;
static JobRing s_jobs = JOB_RING_INIT(s_jobs);
// 1 once the program has the ruleset
static embed_atomic_word s_filled;

static int rules_there(void)
{
    return EMBED_CALL(embed_atomic_word_table.load, EmbedAtomicWordLoadCfg, .word = &s_filled) != 0u;
}

// the ruleset read into its cell, once for the program
static void rules_filled(void *context)
{
    (void)context;
    if (rules_there())
    {
        return;
    }
    void *cell = EMBED_NULL;
    unsigned int line = 0u;
    const int whole =
        (EMBED_CALL(reddo2d_rules.bundled, Reddo2dRulesCfg, .name = "music", .rules = &s_rules, .owner = g_game_owner,
                    .cell_out = &cell, .line_out = &line, .kept = 1) == REDDO2D_READ) &&
        (s_rules.words_count == MUSIC_WORDS_TABLES);
    if (whole)
    {
        EMBED_CALL(embed_atomic_word_table.store, EmbedAtomicWordStoreCfg, .word = &s_filled, .value = 1u);
    }
    else if (cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(cell, g_game_owner);
    }
}

const StatementWords *music_words(unsigned int table)
{
    if (!rules_there())
    {
        job_ring_run(&s_jobs, rules_filled, EMBED_NULL);
    }
    return (rules_there() && (table < MUSIC_WORDS_TABLES)) ? &s_rules.words[table] : EMBED_NULL;
}

embed_u32 music_mark(unsigned int table, unsigned int code)
{
    const StatementWords *const words = music_words(table);
    if ((words == EMBED_NULL) || (code >= words->count))
    {
        return 0u;
    }
    // a word of the ruleset has 4 bytes here, and a load of 32 bits fits the result
    return (embed_u32)EMBED_CALL(magna_extremitas.rd, EndianCfg, .src = (const embed_u8 *)words->words[code],
                                 .width = MMGR_ENDIAN_32);
}

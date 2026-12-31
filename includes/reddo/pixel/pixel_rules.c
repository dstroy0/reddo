// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_rules.c: the words of the pixel studio, which its ruleset has (rulesets/pixel.rrs). The program reads the
// ruleset once and keeps it, as the read of a skeleton does (skeleton_rules.c)
#include "pixel.h"

#include "../reddo2d/rules.h"
#include "base/job_ring/job_ring.h"
#include "cellularum_laboro/cellularum_laboro.h"

static Reddo2dRules s_rules;
static const StatementWords s_no_words;
static JobRing s_jobs = JOB_RING_INIT(s_jobs);
// 1 once the program has the ruleset
static embed_atomic_word s_filled;

// the ruleset read into its cell, once for the program
static void rules_filled(void *context)
{
    (void)context;
    if (EMBED_CALL(embed_atomic_word_table.load, EmbedAtomicWordLoadCfg, .word = &s_filled) != 0u)
    {
        return;
    }
    void *cell = EMBED_NULL;
    unsigned int line = 0u;
    const int whole =
        (EMBED_CALL(reddo2d_rules.bundled, Reddo2dRulesCfg, .name = "pixel", .rules = &s_rules, .owner = PIXEL_OWNER,
                    .cell_out = &cell, .line_out = &line, .kept = 1) == REDDO2D_READ) &&
        (s_rules.words_count == PIXEL_WORDS_TABLES);
    if (whole)
    {
        EMBED_CALL(embed_atomic_word_table.store, EmbedAtomicWordStoreCfg, .word = &s_filled, .value = 1u);
    }
    else if (cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(cell, PIXEL_OWNER);
    }
}

const StatementWords *pixel_words(unsigned int table)
{
    if (EMBED_CALL(embed_atomic_word_table.load, EmbedAtomicWordLoadCfg, .word = &s_filled) == 0u)
    {
        job_ring_run(&s_jobs, rules_filled, EMBED_NULL);
    }
    const int filled = EMBED_CALL(embed_atomic_word_table.load, EmbedAtomicWordLoadCfg, .word = &s_filled) != 0u;
    // a program with no whole ruleset has no word, and each read of one is then a refusal
    return (filled && (table < PIXEL_WORDS_TABLES)) ? &s_rules.words[table] : &s_no_words;
}

const char *pixel_word(unsigned int table, unsigned int code)
{
    const StatementWords *const words = pixel_words(table);
    return (code < words->count) ? words->words[code] : EMBED_NULL;
}

unsigned int pixel_word_code(unsigned int table, const char *text, unsigned long long length)
{
    const StatementWords *const words = pixel_words(table);
    for (unsigned int at = 0u; at < words->count; at += 1u)
    {
        if ((EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = words->words[at], .cap = REDDO2D_RULE_BYTES) == length) &&
            EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = text, .cap = length, .other = words->words[at], .ci = 1))
        {
            return at;
        }
    }
    return PIXEL_NONE;
}

int pixel_marked(const unsigned char *bytes, unsigned int mark)
{
    const char *const word = pixel_word(PIXEL_WORDS_MARK, mark);
    // the bytes of a file are in a cell, which has more bytes after them than a mark has. Explicit cast reads them as
    // characters
    return (word != EMBED_NULL) &&
           EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = (const char *)bytes,
                      .cap = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = word, .cap = REDDO2D_RULE_BYTES),
                      .other = word);
}

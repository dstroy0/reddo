// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// rules_words.c: the words of a format from a ruleset that comes with the program (rules_words.h)
#include "rules_words.h"
#include "platform/platform_pool.h"
#include "rules.h"

const StatementWords *rules_words_read(const char *name, const unsigned int *counts, unsigned int tables)
{
    Reddo2dRules rules;
    void *cell = EMBED_NULL;
    unsigned int line = 0u;
    int whole = EMBED_CALL(reddo2d_rules.bundled, Reddo2dRulesCfg, .name = name, .rules = &rules,
                           .owner = g_program_owner, .cell_out = &cell, .line_out = &line, .kept = 1) == REDDO2D_READ;
    whole = whole && (rules.words_count == tables);
    for (unsigned int at = 0u; whole && (at < tables); at += 1u)
    {
        whole = rules.words[at].count == counts[at];
    }
    if (!whole && (cell != EMBED_NULL))
    {
        g_platform_guard->buf_release(cell, g_program_owner);
    }
    return whole ? rules.words : EMBED_NULL;
}

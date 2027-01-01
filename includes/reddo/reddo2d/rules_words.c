// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// rules_words.c: the words of a format from a ruleset that comes with the program (rules_words.h)
#include "rules_words.h"
#include "platform/platform_pool.h"
#include "rules.h"

// the record at `at` of `rules` into `out`. The answer is 1, or 0 for more words by place than it holds
static int words_record_put(const Reddo2dRules *rules, unsigned int at, RulesRecord *out)
{
    const Reddo2dRuleRecord *const record = &rules->records[at];
    *out = (RulesRecord){.word = record->at,
                         .keys = &rules->keys[record->first_key],
                         .count = record->keys,
                         .defaults = &rules->defaults[(embed_word)at * REDDO2D_RULE_VALUES],
                         .limits = &rules->limits[(embed_word)at * REDDO2D_RULE_VALUES]};
    for (unsigned int each = record->first_rule; each < (record->first_rule + record->rules); each += 1u)
    {
        const Reddo2dRule *const rule = &rules->rules[each];
        if (rule->placed == 0u)
        {
            continue;
        }
        if (out->placed_count == RULES_PLACED_MOST)
        {
            return 0;
        }
        out->placed[out->placed_count] = rule->member;
        out->placed_limits[out->placed_count] = rule->limit;
        out->placed_count += 1u;
    }
    return 1;
}

const StatementWords *rules_words_read(const char *name, const unsigned int *counts, unsigned int tables,
                                       RulesRecord *records, unsigned int records_count)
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
    unsigned int put = 0u;
    for (unsigned int at = 0u; whole && (at < rules.records_count); at += 1u)
    {
        const Reddo2dRuleRecord *const record = &rules.records[at];
        // a table of words has a `code` for each of them
        if ((record->rules != 0u) && (rules.rules[record->first_rule].statement == REDDO2D_RULE_CODE))
        {
            continue;
        }
        whole = (put < records_count) && words_record_put(&rules, at, &records[put]);
        put += 1u;
    }
    whole = whole && (put == records_count);
    if (!whole && (cell != EMBED_NULL))
    {
        g_platform_guard->buf_release(cell, g_program_owner);
    }
    return whole ? rules.words : EMBED_NULL;
}

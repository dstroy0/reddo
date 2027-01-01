// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_rules.c: the ruleset of a skeleton (rulesets/skeleton.rrs) for the read of the statements. The read of the
// ruleset gives the keys, the defaults and the words of each record (rules.c). This file has the place of each record
// there. The program reads the ruleset once and keeps it.
//
// The rules last as long as the program and do not grow. Thus their cell is on the persistent tier. The first call
// reads them in a job of their ring, and each later call reads the mark that the job left
#include "base/job_ring/job_ring.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform_pool.h"
#include "skeleton_internal.h"

// the ruleset, and where each record has its keys and its defaults in it
static Reddo2dRules s_rules;
static SkeletonRules s_ruled[SKELETON_RULES];

// the defaults and the words of a program with no ruleset
static const double s_no_defaults[REDDO2D_RULE_VALUES];
static const unsigned char s_no_taken[REDDO2D_RULE_VALUES];
static const StatementWords s_no_words[SKELETON_WORDS_TABLES];

static JobRing s_jobs = JOB_RING_INIT(s_jobs);
// 1 once the program has the ruleset
static embed_atomic_word s_filled;

// The place of the record `record`, a SKELETON_RULES_*, in the ruleset, REDDO2D_NONE for none. Its name is a word of
// the ruleset, and each type of attachment has the word of that type
static unsigned int ruled_found(unsigned int record)
{
    const StatementWords *const names = &s_rules.words[SKELETON_WORDS_RECORD];
    const StatementWords *const types = &s_rules.words[SKELETON_WORDS_TYPE];
    const int typed = (record >= SKELETON_RULES_REGION) && (record < SKELETON_RULES_PSD);
    const unsigned int type = typed ? (record - SKELETON_RULES_REGION) : 0u;
    unsigned int name = typed ? SKELETON_RULES_ATTACHMENT : record;
    // the records from the one of a PSD file on have their names in the same order
    name = (record >= SKELETON_RULES_PSD) ? (SKELETON_RECORD_PSD + (record - SKELETON_RULES_PSD)) : name;
    if ((name >= names->count) || (type >= types->count))
    {
        return REDDO2D_NONE;
    }
    const char *const whole = (record == SKELETON_RULES_ATTACHMENT) ? "" : EMBED_NULL;
    return EMBED_CALL(reddo2d_rules.record, Reddo2dRulesCfg, .rules_read = &s_rules, .name = names->words[name],
                      .type = typed ? types->words[type] : whole);
}

// the first word of each list of the record `record` into `ruled`, at the number of its key
static void ruled_lists_put(const Reddo2dRuleRecord *record, SkeletonRules *ruled)
{
    const StatementWords *const lists = &s_rules.words[SKELETON_WORDS_LIST];
    for (unsigned int at = record->first_rule; at < (record->first_rule + record->rules); at += 1u)
    {
        const Reddo2dRule *const rule = &s_rules.rules[at];
        for (unsigned int key = 0u; (rule->statement == REDDO2D_RULE_LIST) && (key < SKELETON_LISTS); key += 1u)
        {
            const embed_word length =
                EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = rule->key, .cap = REDDO2D_RULE_BYTES);
            // the length of a word of a ruleset is below REDDO2D_RULE_BYTES
            const StatementWord own = {.text = rule->key, .length = (unsigned int)length};
            const int same = (key < lists->count) && statement_word_is(own, lists->words[key]);
            ruled->list[key] = same ? rule->member : ruled->list[key];
        }
    }
}

int skeleton_rules_laid(const Reddo2dRules *rules)
{
    s_rules = *rules;
    int whole = s_rules.words_count >= SKELETON_WORDS_TABLES;
    for (unsigned int at = 0u; whole && (at < SKELETON_WORDS_TABLES); at += 1u)
    {
        whole = s_rules.words[at].count != 0u;
    }
    for (unsigned int at = 0u; whole && (at < SKELETON_RULES); at += 1u)
    {
        const unsigned int found = ruled_found(at);
        whole = found != REDDO2D_NONE;
        if (whole)
        {
            const Reddo2dRuleRecord *const record = &s_rules.records[found];
            s_ruled[at] = (SkeletonRules){.keys = &s_rules.keys[record->first_key],
                                          .count = record->keys,
                                          .defaults = &s_rules.defaults[(embed_word)found * REDDO2D_RULE_VALUES],
                                          .taken = &s_rules.taken[(embed_word)found * REDDO2D_RULE_VALUES],
                                          .word = record->at};
            ruled_lists_put(record, &s_ruled[at]);
        }
    }
    whole = whole && skeleton_timelines_laid(&s_rules);
    // with no whole ruleset no record has a key
    for (unsigned int at = 0u; !whole && (at < SKELETON_RULES); at += 1u)
    {
        s_ruled[at] = (SkeletonRules){.defaults = s_no_defaults, .taken = s_no_taken, .word = ""};
    }
    return whole;
}

// the ruleset read into its cell and laid, once for the program
static void ruled_filled(void *context)
{
    (void)context;
    if (EMBED_CALL(embed_atomic_word_table.load, EmbedAtomicWordLoadCfg, .word = &s_filled) != 0u)
    {
        return;
    }
    Reddo2dRules rules;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &rules, .val = 0, .bytes = EMBED_SIZEOF(rules));
    void *cell = EMBED_NULL;
    unsigned int line = 0u;
    (void)EMBED_CALL(reddo2d_rules.bundled, Reddo2dRulesCfg, .name = "skeleton", .rules = &rules,
                     .owner = g_program_owner, .cell_out = &cell, .line_out = &line, .kept = 1);
    // a ruleset that does not read has no words, and the lay refuses it
    if (skeleton_rules_laid(&rules))
    {
        EMBED_CALL(embed_atomic_word_table.store, EmbedAtomicWordStoreCfg, .word = &s_filled, .value = 1u);
        return;
    }
    if (cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(cell, g_program_owner);
    }
}

int skeleton_rules_ready(void)
{
    if (EMBED_CALL(embed_atomic_word_table.load, EmbedAtomicWordLoadCfg, .word = &s_filled) == 0u)
    {
        job_ring_run(&s_jobs, ruled_filled, EMBED_NULL);
    }
    return EMBED_CALL(embed_atomic_word_table.load, EmbedAtomicWordLoadCfg, .word = &s_filled) != 0u;
}

const SkeletonRules *skeleton_rules(unsigned int record)
{
    // with no ruleset the record has no key, and the read of its statement refuses each word
    (void)skeleton_rules_ready();
    return &s_ruled[record];
}

const StatementKey *skeleton_record_laid(unsigned int record, unsigned int *count)
{
    *count = s_ruled[record].count;
    return s_ruled[record].keys;
}

const StatementWords *skeleton_words(void)
{
    return skeleton_rules_ready() ? s_rules.words : s_no_words;
}

unsigned int skeleton_statement(StatementWord word)
{
    unsigned int at = 0u;
    while (skeleton_rules_ready() && (at < SKELETON_RULES) && !statement_word_is(word, s_ruled[at].word))
    {
        at += 1u;
    }
    return ((at < SKELETON_RULES) && skeleton_rules_ready()) ? at : REDDO2D_NONE;
}

unsigned int skeleton_list(unsigned int type, StatementWord word)
{
    const int every = type == REDDO2D_NONE;
    const unsigned int first = every ? SKELETON_RULES_REGION : (SKELETON_RULES_REGION + type);
    const unsigned int end = every ? SKELETON_RULES_PSD : (first + 1u);
    // with no ruleset the records have no list
    (void)skeleton_rules_ready();
    for (unsigned int at = first; at < end; at += 1u)
    {
        const SkeletonRules *const ruled = &s_ruled[at];
        for (unsigned int list = 0u; list < SKELETON_LISTS; list += 1u)
        {
            if ((ruled->list[list] != EMBED_NULL) && statement_word_is(word, ruled->list[list]))
            {
                return list;
            }
        }
    }
    return REDDO2D_NONE;
}

const char *skeleton_word(unsigned int word)
{
    const StatementWords *const words = &skeleton_words()[SKELETON_WORDS_WORD];
    return (word < words->count) ? words->words[word] : "";
}

const StatementKey *skeleton_record_keys(unsigned int kind, unsigned int constraint, unsigned int *count)
{
    // the constraints come one after the other, in the order of their kinds
    unsigned int record = SKELETON_RULES_IK + constraint;
    record = (kind == REDDO2D_SKELETON_BONE) ? SKELETON_RULES_BONE : record;
    record = (kind == REDDO2D_SKELETON_SLOT) ? SKELETON_RULES_SLOT : record;
    record = (kind == REDDO2D_SKELETON_EVENT) ? SKELETON_RULES_EVENT : record;
    const SkeletonRules *const ruled = skeleton_rules(record);
    *count = ruled->count;
    return ruled->keys;
}

const StatementKey *skeleton_attachment_keys(unsigned int type, unsigned int *count)
{
    const SkeletonRules *const ruled = skeleton_rules(SKELETON_RULES_REGION + type);
    *count = ruled->count;
    return ruled->keys;
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_timelines.c: the timelines of a skeleton, from the records `timelines` of its ruleset
// (rulesets/skeleton.rrs). A row of the ruleset gives the word of a timeline in a file and its key. The record
// `words at timeline` gives the number of each key, and the code has the numbers alone.
//
// The tables last as long as the program. The read of the ruleset fills them once, in its job (skeleton_rules.c)
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform_pool.h"
#include "skeleton_internal.h"

// the records of a file that own timelines: a bone, a slot, and then each kind of constraint
#define TIMELINE_OWNERS (SKELETON_RULES_IK + REDDO2D_CONSTRAINT_KINDS)

// The timelines by their numbers, the mixes of each kind of constraint, and the verbs of the chains in the order of
// their bytes
typedef struct
{
    SkeletonTimelineRule timelines[REDDO2D_TIMELINES];
    SkeletonTimelineRule mixes[REDDO2D_CONSTRAINT_KINDS];
    Reddo2dVerbRow *verbs;
    unsigned int verbs_count;
} SkeletonTimelinesCtx;
static SkeletonTimelinesCtx s_lines;

// the terminated word `word` of a ruleset as a word of a statement
static StatementWord timeline_word(const char *word)
{
    // a word of a ruleset is below REDDO2D_RULE_BYTES bytes
    return (StatementWord){
        .text = word,
        .length = (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = word, .cap = REDDO2D_RULE_BYTES)};
}

// The verb `word` with the number `code` put in its place among the verbs. The answer is 1, or 0 for a word that
// another timeline has
static int timeline_verb_put(const char *word, unsigned int code)
{
    Reddo2dVerbRow row = {.code = code};
    if (statement_name_set(row.verb, timeline_word(word)) != REDDO2D_READ)
    {
        return 0;
    }
    unsigned int place = 0u;
    int order = 1;
    while ((place < s_lines.verbs_count) && (order > 0))
    {
        // a compare gives its sign alone, which an int holds
        order = (int)EMBED_CALL(memor.cmp, MemoriaCfg, .src = row.verb, .other = s_lines.verbs[place].verb,
                                .bytes = REDDO2D_CHAIN_BYTES);
        place += (order > 0) ? 1u : 0u;
    }
    if (order == 0)
    {
        return s_lines.verbs[place].code == code;
    }
    for (unsigned int at = s_lines.verbs_count; at > place; at -= 1u)
    {
        s_lines.verbs[at] = s_lines.verbs[at - 1u];
    }
    s_lines.verbs[place] = row;
    s_lines.verbs_count += 1u;
    return 1;
}

// The place in the constraint `kind` of the value that the row `rule` names, REDDO2D_NONE for none
static unsigned int timeline_value_place(unsigned int kind, const Reddo2dRule *rule)
{
    unsigned int count = 0u;
    const StatementKey *const keys = skeleton_record_laid(SKELETON_RULES_IK + kind, &count);
    unsigned int place = REDDO2D_NONE;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        place = statement_word_is(timeline_word(rule->member), keys[at].word) ? keys[at].place : place;
    }
    return place;
}

// the record of the timeline `code` of the owner `owner`. Each kind of constraint has mixes of its own
static SkeletonTimelineRule *timeline_own(unsigned int owner, unsigned int code)
{
    const int mixed = (code == REDDO2D_TIMELINE_MIX) && (owner >= SKELETON_RULES_IK);
    return mixed ? &s_lines.mixes[owner - SKELETON_RULES_IK] : &s_lines.timelines[code];
}

// The value of the row `rule` put at the end of the timeline `code` of the owner `owner`. The answer is 1, or 0 for a
// timeline with too many values, or for a value that its constraint does not have
static int timeline_value_put(const Reddo2dRule *rule, unsigned int owner, unsigned int code)
{
    SkeletonTimelineRule *const timeline = timeline_own(owner, code);
    const int constrained = owner >= SKELETON_RULES_IK;
    const unsigned int place = constrained ? timeline_value_place(owner - SKELETON_RULES_IK, rule) : 0u;
    if ((timeline->values == REDDO2D_KEY_VALUES) || (place == REDDO2D_NONE))
    {
        return 0;
    }
    // a type, a table of words and a place each fit a byte (rules.c)
    timeline->type[timeline->values] = (unsigned char)rule->type;
    timeline->table[timeline->values] = (unsigned char)rule->table;
    timeline->place[timeline->values] = (unsigned char)place;
    timeline->name[timeline->values] = rule->member;
    timeline->values += 1u;
    return 1;
}

// The timeline of the rule `rule` begun for the owner `owner`, with its number in `code`. The answer is 1, or 0 for a
// key with no number
static int timeline_begun(const Reddo2dRules *rules, const Reddo2dRule *rule, unsigned int owner, unsigned int *code)
{
    if ((statement_code(timeline_word(rule->key), &rules->words[SKELETON_WORDS_TIMELINE], code) != REDDO2D_READ) ||
        (*code >= REDDO2D_TIMELINE_EVENT))
    {
        return 0;
    }
    SkeletonTimelineRule *const timeline = &s_lines.timelines[*code];
    const int constrained = owner >= SKELETON_RULES_IK;
    // a mix has a row in each kind of constraint, and a write has the word of the first one
    timeline->word = (timeline->kind == 0u) ? rule->member : timeline->word;
    timeline->kind = constrained                      ? REDDO2D_SKELETON_CONSTRAINT
                     : (owner == SKELETON_RULES_SLOT) ? REDDO2D_SKELETON_SLOT
                                                      : REDDO2D_SKELETON_BONE;
    timeline->constraints |= constrained ? (1u << (owner - SKELETON_RULES_IK)) : 0u;
    SkeletonTimelineRule *const own = timeline_own(owner, *code);
    own->curves = rule->curves;
    own->values = 0u;
    return timeline_verb_put(rule->member, *code);
}

// The units of the timelines of the record `record`. The answer is 1, or 0 for a timeline that the ruleset does not
// have, or for a unit with no word
static int timeline_units_laid(const Reddo2dRules *rules, const Reddo2dRuleRecord *record)
{
    int whole = 1;
    for (unsigned int at = record->first_rule; whole && (at < (record->first_rule + record->rules)); at += 1u)
    {
        const Reddo2dRule *const rule = &rules->rules[at];
        unsigned int code = 0u;
        whole = (statement_code(timeline_word(rule->member), &rules->words[SKELETON_WORDS_TIMELINE], &code) ==
                 REDDO2D_READ) &&
                (code < REDDO2D_TIMELINES) && (rule->bits < rules->words[SKELETON_WORDS_UNIT].count);
        if (whole)
        {
            s_lines.timelines[code].unit = rule->bits;
        }
    }
    return whole;
}

// the record `name` of the owner `owner` in the ruleset, EMBED_NULL for none
static const Reddo2dRuleRecord *timeline_record(const Reddo2dRules *rules, unsigned int name, unsigned int owner)
{
    const char *const *const words = rules->words[SKELETON_WORDS_RECORD].words;
    const unsigned int found = EMBED_CALL(reddo2d_rules.record, Reddo2dRulesCfg, .rules_read = rules,
                                          .name = words[name], .at = words[owner], .type = EMBED_NULL);
    return (found != REDDO2D_NONE) ? &rules->records[found] : EMBED_NULL;
}

int skeleton_timelines_laid(const Reddo2dRules *rules)
{
    unsigned int rows = 0u;
    for (unsigned int at = 0u; at < rules->rules_count; at += 1u)
    {
        rows += (rules->rules[at].statement == REDDO2D_RULE_TIMELINE) ? 1u : 0u;
    }
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &s_lines, .val = 0, .bytes = EMBED_SIZEOF(s_lines));
    s_lines.verbs = (rows != 0u) ? (Reddo2dVerbRow *)g_platform_guard->persistent_buf_alloc(
                                       (embed_word)rows * EMBED_SIZEOF(Reddo2dVerbRow), g_program_owner)
                                 : EMBED_NULL;
    int whole = (s_lines.verbs != EMBED_NULL) && (rules->words[SKELETON_WORDS_TIMELINE].count == REDDO2D_TIMELINES);
    // the event and the folder have no row, and their word is that of their number
    for (unsigned int code = 0u; whole && (code < REDDO2D_TIMELINES); code += 1u)
    {
        s_lines.timelines[code].word = rules->words[SKELETON_WORDS_TIMELINE].words[code];
        s_lines.timelines[code].key = s_lines.timelines[code].word;
    }
    for (unsigned int owner = 0u; whole && (owner < TIMELINE_OWNERS); owner += 1u)
    {
        const Reddo2dRuleRecord *const record = timeline_record(rules, SKELETON_RECORD_TIMELINES, owner);
        const unsigned int first = (record != EMBED_NULL) ? record->first_rule : 0u;
        const unsigned int end = (record != EMBED_NULL) ? (first + record->rules) : 0u;
        unsigned int code = REDDO2D_NONE;
        for (unsigned int at = first; whole && (at < end); at += 1u)
        {
            const Reddo2dRule *const rule = &rules->rules[at];
            whole = (rule->statement == REDDO2D_RULE_TIMELINE) ? timeline_begun(rules, rule, owner, &code) : whole;
            // a row before the first timeline is the value of none
            whole = (whole && (rule->statement == REDDO2D_RULE_ROW))
                        ? ((code != REDDO2D_NONE) && timeline_value_put(rule, owner, code))
                        : whole;
        }
        const Reddo2dRuleRecord *const units = timeline_record(rules, SKELETON_RECORD_UNITS, owner);
        whole = (whole && (units != EMBED_NULL)) ? timeline_units_laid(rules, units) : whole;
    }
    for (unsigned int code = 0u; whole && (code < REDDO2D_TIMELINE_EVENT); code += 1u)
    {
        // a number of a timeline with no record would leave the key of it with no owner
        whole = s_lines.timelines[code].kind != 0u;
    }
    if (!whole && (s_lines.verbs != EMBED_NULL))
    {
        g_platform_guard->buf_release(s_lines.verbs, g_program_owner);
        s_lines.verbs = EMBED_NULL;
        s_lines.verbs_count = 0u;
    }
    return whole;
}

const SkeletonTimelineRule *skeleton_timeline_ruled(unsigned int timeline)
{
    (void)skeleton_rules_ready();
    return &s_lines.timelines[timeline];
}

const SkeletonTimelineRule *skeleton_constraint_timeline(unsigned int kind, unsigned int timeline)
{
    (void)skeleton_rules_ready();
    return timeline_own(SKELETON_RULES_IK + kind, timeline);
}

const Reddo2dVerbRow *skeleton_verbs(unsigned int *count)
{
    (void)skeleton_rules_ready();
    *count = s_lines.verbs_count;
    return s_lines.verbs;
}

void skeleton_timeline_put(VerbaLinea *out, unsigned int timeline)
{
    const SkeletonTimelineRule *const own = skeleton_timeline_ruled(timeline);
    mmgr_line_put(out, (own->word != EMBED_NULL) ? own->word : "");
    mmgr_line_ch(out, '(');
    if (own->unit != REDDO2D_UNIT_NONE)
    {
        mmgr_line_put(out, skeleton_words()[SKELETON_WORDS_UNIT].words[own->unit]);
        mmgr_line_ch(out, ' ');
    }
}

const char *reddo2d_skeleton_timeline(const Reddo2dSkeletonCfg *args)
{
    const char *const word = (args->timeline < REDDO2D_TIMELINES) ? skeleton_timeline_ruled(args->timeline)->word : "";
    return (word != EMBED_NULL) ? word : "";
}

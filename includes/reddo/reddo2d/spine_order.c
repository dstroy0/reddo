// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// spine_order.c: the lines `order` of an animation that comes from Spine. The skeleton has the keys of an animation in
// the order of their times, and not in that of their records. Most files have the records in the order of their names,
// and need no line. Another order has no rule, and thus the lines give each name in the order of the file
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "spine_internal.h"

// the names on one line of `order`
#define ORDER_LINE_NAMES 8u

// the types of the timelines whose records can have an order of their own
static const char *const s_order_types[] = {"bone", "slot", "ik", "transform", "path", "physics", "slider"};

// Whether the names of the object `group` are in the order of their bytes. An empty name is that of all the physics
// constraints, and it comes last
static embed_bool order_kept(const SpineImport *import, unsigned int group)
{
    char names[2][REDDO2D_CHAIN_BYTES];
    unsigned int key = group + 1u;
    embed_bool kept = EMBED_TRUE;
    for (unsigned int at = 0u; kept && (at < spine_count(import, group)); at += 1u)
    {
        char *const own = names[at & 1u];
        const char *const before = names[(at + 1u) & 1u];
        EMBED_CALL(memor.set, MemoriaCfg, .dst = own, .val = 0u, .bytes = REDDO2D_CHAIN_BYTES);
        // the walk of the animation read each name before
        (void)cfg_json_string(import->text, &import->tokens[key], own, REDDO2D_CHAIN_BYTES);
        kept = (at == 0u) || (own[0] == '\0') ||
               (EMBED_CALL(memor.cmp, MemoriaCfg, .src = before, .other = own, .bytes = REDDO2D_CHAIN_BYTES) < 0);
        key = import->tokens[key + 1u].next;
    }
    return kept;
}

// The names of the object `group` put on the lines of `order` of the word `word`. The names of the table `table` go out
// as chains. With a `slot` that is not REDDO2D_NONE, each name is that of an attachment of it
static void order_names_put(SpineImport *import, unsigned int group, const char *word, unsigned int table,
                            unsigned int slot)
{
    const unsigned int count = spine_count(import, group);
    unsigned int key = group + 1u;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        char name[REDDO2D_CHAIN_BYTES];
        unsigned int place = 0u;
        // the walk of the animation read each name before, and each of them names a record
        (void)cfg_json_string(import->text, &import->tokens[key], name, REDDO2D_CHAIN_BYTES);
        const embed_bool found = (slot == REDDO2D_NONE) && (table != SPINE_CONSTRAINTS) &&
                                 (spine_record_named(import, key, EMBED_NULL, table, &place) == REDDO2D_READ);
        mmgr_line_put(import->out, ((at % ORDER_LINE_NAMES) == 0u) ? "order " : "");
        mmgr_line_put(import->out, ((at % ORDER_LINE_NAMES) == 0u) ? word : "");
        if (slot != REDDO2D_NONE)
        {
            char chain[REDDO2D_CHAIN_BYTES];
            VerbaLinea line = mmgr_line_over(chain, EMBED_SIZEOF(chain));
            mmgr_line_put(&line, import->records[SPINE_SLOTS][slot].chain);
            mmgr_line_ch(&line, '.');
            mmgr_line_put(&line, name);
            (void)mmgr_line_finish(&line);
            spine_word_put(import->out, chain);
        }
        else if (name[0] != '\0')
        {
            spine_word_put(import->out, found ? import->records[table][place].chain : name);
        }
        const embed_bool ended = (((at + 1u) % ORDER_LINE_NAMES) == 0u) || ((at + 1u) == count);
        mmgr_line_put(import->out, ended ? "\n" : "");
        key = import->tokens[key + 1u].next;
    }
}

// The lines for the object `group` of skins, each an object of `slot` records, each an object of attachments
static void order_attachments_put(SpineImport *import, unsigned int group)
{
    unsigned int skin = group + 1u;
    for (unsigned int at = 0u; at < spine_count(import, group); at += 1u)
    {
        const unsigned int slots = skin + 1u;
        if (!order_kept(import, slots))
        {
            order_names_put(import, slots, "attachment", SPINE_SLOTS, REDDO2D_NONE);
        }
        unsigned int slot = slots + 1u;
        for (unsigned int slot_at = 0u; slot_at < spine_count(import, slots); slot_at += 1u)
        {
            unsigned int place = 0u;
            const embed_bool found = spine_record_named(import, slot, EMBED_NULL, SPINE_SLOTS, &place) == REDDO2D_READ;
            if (found && !order_kept(import, slot + 1u))
            {
                order_names_put(import, slot + 1u, "deform", SPINE_SLOTS, place);
            }
            slot = import->tokens[slot + 1u].next;
        }
        skin = import->tokens[slots].next;
    }
}

// The rule of the timeline of the member at the node `name` in the record `record`, REDDO2D_NONE for none
static unsigned int order_timeline(const SpineImport *import, unsigned int record, unsigned int name)
{
    const Reddo2dRuleRecord *const own = &import->rules->records[record];
    unsigned int found = REDDO2D_NONE;
    for (unsigned int at = own->first_rule; at < (own->first_rule + own->rules); at += 1u)
    {
        const Reddo2dRule *const rule = &import->rules->rules[at];
        const embed_bool named = (rule->statement == REDDO2D_RULE_TIMELINE) && (found == REDDO2D_NONE) &&
                                 cfg_json_names(import->text, &import->tokens[name], rule->member);
        found = named ? at : found;
    }
    return found;
}

// The lines for the timelines of each record of the object `group`, where a record does not have them in the order of
// the ruleset. A name is the chain of the record of the table `table`, a dot, and the verb of the timeline
static void order_timelines_put(SpineImport *import, unsigned int group, unsigned int record, unsigned int table)
{
    unsigned int key = group + 1u;
    for (unsigned int at = 0u; at < spine_count(import, group); at += 1u)
    {
        const unsigned int timelines = key + 1u;
        unsigned int before = 0u;
        embed_bool kept = EMBED_TRUE;
        unsigned int name = timelines + 1u;
        for (unsigned int each = 0u; each < spine_count(import, timelines); each += 1u)
        {
            const unsigned int rule = order_timeline(import, record, name);
            kept = kept && (rule != REDDO2D_NONE) && (rule >= before);
            before = rule;
            name = import->tokens[name + 1u].next;
        }
        unsigned int place = 0u;
        const embed_bool found = spine_record_named(import, key, EMBED_NULL, table, &place) == REDDO2D_READ;
        name = timelines + 1u;
        mmgr_line_put(import->out, (!kept && found) ? "order timeline" : "");
        for (unsigned int each = 0u; !kept && found && (each < spine_count(import, timelines)); each += 1u)
        {
            const unsigned int rule = order_timeline(import, record, name);
            char chain[2u * REDDO2D_CHAIN_BYTES];
            VerbaLinea line = mmgr_line_over(chain, EMBED_SIZEOF(chain));
            mmgr_line_put(&line, import->records[table][place].chain);
            mmgr_line_ch(&line, '.');
            // the walk of the animation found each timeline in the ruleset before
            mmgr_line_put(&line, (rule != REDDO2D_NONE) ? import->rules->rules[rule].key : "");
            (void)mmgr_line_finish(&line);
            spine_word_put(import->out, chain);
            name = import->tokens[name + 1u].next;
        }
        mmgr_line_put(import->out, (!kept && found) ? "\n" : "");
        key = import->tokens[timelines].next;
    }
}

void spine_order_put(SpineImport *import, unsigned int node)
{
    for (unsigned int record = 0u; record < import->rules->records_count; record += 1u)
    {
        const Reddo2dRuleRecord *const own = &import->rules->records[record];
        const unsigned int group = spine_same(own->name, "timelines") ? spine_record_member(import, node, record) : 0u;
        if ((group != 0u) && spine_same(own->type, "attachment"))
        {
            order_attachments_put(import, group);
        }
        if ((group != 0u) && (spine_same(own->type, "bone") || spine_same(own->type, "slot")))
        {
            order_timelines_put(import, group, record, spine_same(own->type, "bone") ? SPINE_BONES : SPINE_SLOTS);
        }
        for (unsigned int type = 0u; (group != 0u) && (type < SPINE_ROWS(s_order_types)); type += 1u)
        {
            if (spine_same(own->type, s_order_types[type]) && !order_kept(import, group))
            {
                const unsigned int table =
                    (type == 0u) ? SPINE_BONES : ((type == 1u) ? SPINE_SLOTS : SPINE_CONSTRAINTS);
                order_names_put(import, group, s_order_types[type], table, REDDO2D_NONE);
            }
        }
    }
}

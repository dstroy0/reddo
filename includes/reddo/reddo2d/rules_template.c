// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// rules_template.c: statements from the templates of a ruleset (rules_template.h).
//
// A map has a template for each of its tiles, and that can be a million times. Thus the read cuts each template into
// its parts one time, and a part has the code of its value. A first walk counts the parts, and a second one fills their
// cell
#include "rules_template.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "json_text_internal.h"
#include "map_carry.h"
#include "memoria_operor/memoria_operor.h"

// the tables of words of the ruleset: the names of the templates, and those of the values
#define TEMPLATE_NAMES 0u
#define TEMPLATE_VALUES 1u

// the count of the bytes of `text` before the byte `mark`
static unsigned int template_until(StatementWord text, const char *mark)
{
    // the span lies inside the text
    return (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text.text, .cap = text.length,
                                    .other = mark);
}

// the bytes of `text` from the place `from` on
static StatementWord template_rest(StatementWord text, unsigned int from)
{
    return (from < text.length) ? (StatementWord){text.text + from, text.length - from} : (StatementWord){"", 0u};
}

// The parts of the line `line` from the place `at` of the parts on. The place after them goes into `at`, and with no
// cell they only count. 1, or 0 for a value with no name in the table
static int template_line_cut(RulesTemplates *templates, StatementWord line, unsigned int depth, unsigned int *at)
{
    StatementWord rest = line;
    int begun = 0;
    while ((rest.length != 0u) || !begun)
    {
        TemplatePart part = {.name = REDDO2D_NONE, .depth = begun ? REDDO2D_NONE : depth};
        part.text = (StatementWord){rest.text, template_until(rest, "{")};
        rest = template_rest(rest, part.text.length);
        if (rest.length != 0u)
        {
            const unsigned int length = template_until(rest, "}");
            if (length == rest.length)
            {
                return 0;
            }
            const StatementWord inside = {rest.text + 1u, length - 1u};
            const StatementWord name = {inside.text, template_until(inside, "|")};
            part.other = template_rest(inside, name.length + 1u);
            rest = template_rest(rest, length + 1u);
            if (statement_code(name, &templates->rules.words[TEMPLATE_VALUES], &part.name) != REDDO2D_READ)
            {
                return 0;
            }
        }
        part.ends = rest.length == 0u;
        if (templates->parts != EMBED_NULL)
        {
            templates->parts[*at] = part;
        }
        *at += 1u;
        begun = 1;
    }
    return 1;
}

// The parts of each template. Their count goes into `count_out`. 1, or 0 for a template that is not there or that has
// a fault
static int templates_cut(RulesTemplates *templates, unsigned int *count_out)
{
    const Reddo2dRules *const rules = &templates->rules;
    unsigned int at = 0u;
    for (unsigned int which = 0u; which < templates->count; which += 1u)
    {
        const Reddo2dRuleRecord *const record = json_record_named(rules, rules->words[TEMPLATE_NAMES].words[which]);
        unsigned int depth = 0u;
        if (templates->first != EMBED_NULL)
        {
            templates->first[which] = at;
        }
        if (record == EMBED_NULL)
        {
            return 0;
        }
        for (unsigned int each = 0u; each < record->rules; each += 1u)
        {
            const Reddo2dRule *const rule = &rules->rules[record->first_rule + each];
            if (rule->statement != REDDO2D_RULE_LINE)
            {
                continue;
            }
            const StatementWord line = rule->body;
            // a line has a byte at least
            const int closes = json_word_is(line, JSON_END);
            const int opens =
                (line.length > 1u) && (line.text[line.length - 1u] == ':') && (line.text[line.length - 2u] == ' ');
            depth -= (closes && (depth != 0u)) ? 1u : 0u;
            if (!template_line_cut(templates, line, depth, &at))
            {
                return 0;
            }
            depth += opens ? 1u : 0u;
        }
    }
    if (templates->first != EMBED_NULL)
    {
        templates->first[templates->count] = at;
    }
    *count_out = at;
    return 1;
}

unsigned int rules_templates_begun(RulesTemplates *templates, const char *name, unsigned int count, unsigned int values,
                                   const CellOwner *owner)
{
    unsigned int line = 0u;
    unsigned int parts = 0u;
    *templates = (RulesTemplates){.cell = EMBED_NULL, .count = count, .owner = owner};
    const unsigned int answer =
        EMBED_CALL(reddo2d_rules.bundled, Reddo2dRulesCfg, .name = name, .rules = &templates->rules, .owner = owner,
                   .cell_out = &templates->cell, .line_out = &line);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    const Reddo2dRules *const rules = &templates->rules;
    if ((rules->words_count <= TEMPLATE_VALUES) || (rules->words[TEMPLATE_NAMES].count != count) ||
        (rules->words[TEMPLATE_VALUES].count != values) || !templates_cut(templates, &parts))
    {
        return REDDO2D_UNKNOWN;
    }
    templates->parts =
        (TemplatePart *)g_platform_guard->temporary_buf_alloc((embed_word)parts * EMBED_SIZEOF(TemplatePart), owner);
    templates->first = (unsigned int *)g_platform_guard->temporary_buf_alloc(
        ((embed_word)count + 1u) * EMBED_SIZEOF(unsigned int), owner);
    if ((templates->parts == EMBED_NULL) || (templates->first == EMBED_NULL))
    {
        return REDDO2D_NO_CELL;
    }
    return templates_cut(templates, &parts) ? REDDO2D_READ : REDDO2D_UNKNOWN;
}

void rules_templates_ended(RulesTemplates *templates)
{
    void *const cells[] = {templates->first, templates->parts, templates->cell};
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(cells) / EMBED_SIZEOF(cells[0])); at += 1u)
    {
        if (cells[at] != EMBED_NULL)
        {
            g_platform_guard->buf_release(cells[at], templates->owner);
        }
    }
    templates->first = EMBED_NULL;
    templates->parts = EMBED_NULL;
    templates->cell = EMBED_NULL;
}

// the value `given` onto the output of `args`
static void template_value_put(const TemplatePutCfg *args, const TemplateGiven *given)
{
    if (given->kind == TEMPLATE_NUMBER)
    {
        mmgr_line_general(args->out, given->number, 15u, 0u, EMBED_FALSE);
    }
    else if (given->kind == TEMPLATE_WORD)
    {
        (void)mmgr_line_put_n(args->out, given->text.text, given->text.length);
    }
    else if (given->kind == TEMPLATE_TEXT)
    {
        mmgr_line_ch(args->out, '"');
        map_carry_json_put(args->out, given->text);
        mmgr_line_ch(args->out, '"');
    }
    else
    {
        args->own(args->context, given, args->out);
    }
}

void rules_template_put(const TemplatePutCfg *args)
{
    const RulesTemplates *const templates = args->templates;
    for (unsigned int at = templates->first[args->which]; at < templates->first[args->which + 1u]; at += 1u)
    {
        const TemplatePart *const part = &templates->parts[at];
        if (part->depth != REDDO2D_NONE)
        {
            mmgr_line_put_columns(args->out, "", 2u * (args->depth + part->depth));
        }
        (void)mmgr_line_put_n(args->out, part->text.text, part->text.length);
        const TemplateGiven *given = EMBED_NULL;
        for (unsigned int each = 0u; (given == EMBED_NULL) && (each < args->count); each += 1u)
        {
            const int is = (args->given[each].name == part->name) && (args->given[each].kind != TEMPLATE_AWAY);
            given = is ? &args->given[each] : EMBED_NULL;
        }
        if (given != EMBED_NULL)
        {
            template_value_put(args, given);
        }
        else
        {
            (void)mmgr_line_put_n(args->out, part->other.text, part->other.length);
        }
        if (part->ends)
        {
            mmgr_line_ch(args->out, '\n');
        }
    }
}

TemplateGiven template_number(unsigned int name, double number)
{
    return (TemplateGiven){.name = name, .kind = TEMPLATE_NUMBER, .number = number};
}

TemplateGiven template_word(unsigned int name, const char *word)
{
    return (TemplateGiven){.name = name, .kind = TEMPLATE_WORD, .text = statement_word_of(word)};
}

TemplateGiven template_text(unsigned int name, StatementWord text)
{
    return (TemplateGiven){.name = name, .kind = TEMPLATE_TEXT, .text = text};
}

TemplateGiven template_where(int is, TemplateGiven given)
{
    given.kind = is ? given.kind : TEMPLATE_AWAY;
    return given;
}

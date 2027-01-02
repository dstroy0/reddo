// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// json_text_tree.c: the tree of a JSON file, and the writer that puts it out in the lines of a program.
//
// The `print` of a ruleset gives those lines. GameMaker has an object of a list on one line, with a comma after its
// last member too. LDtk works out the size of each object, and one that is short enough goes on one line. A member can
// have a layout of its own
#include "cellularum_laboro/cellularum_laboro.h"
#include "json_text_internal.h"
#include "memoria_operor/memoria_operor.h"

// a write: its form, its tree and its output, with the most bytes of it, 0 for no such bound
typedef struct
{
    const JsonForm *form;
    const JsonTree *tree;
    PlatformText *text;
    VerbaLinea *out;
    unsigned long long limit;
} JsonWrite;

int json_word_is(StatementWord word, const char *other)
{
    return statement_word_is(word, other);
}

int json_ordered(const Reddo2dRules *rules)
{
    return rules->print[REDDO2D_PRINT_ORDER] != 0.0;
}

// the word of the terminated text `text` of a ruleset
static StatementWord tree_word(const char *text)
{
    // a word of a ruleset is below REDDO2D_RULE_BYTES
    return (StatementWord){
        text, (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = REDDO2D_RULE_BYTES)};
}

JsonWord json_word_read(StatementWord word)
{
    // the byte before a word in quotes is its quote
    const int quoted = word.text[-1] == '"';
    const char first = (word.length != 0u) ? word.text[0] : '\0';
    const int empty_list = !quoted && json_word_is(word, "[]");
    const int empty_object = !quoted && json_word_is(word, "{}");
    if (empty_list || empty_object)
    {
        return (JsonWord){empty_list ? JSON_LIST : JSON_OBJECT, {word.text, 0u}};
    }
    if (!quoted && (first == '['))
    {
        const unsigned int last = (word.text[word.length - 1u] == ']') ? 1u : 0u;
        return (JsonWord){JSON_NUMBERS, {word.text + 1u, word.length - 1u - last}};
    }
    const int number = ((first >= '0') && (first <= '9')) || (first == '-');
    const int named = json_word_is(word, "true") || json_word_is(word, "false") || json_word_is(word, "null");
    return (JsonWord){(!quoted && (number || named)) ? JSON_VALUE : JSON_STRING, word};
}

JsonWord json_word_default(const Reddo2dRule *rule)
{
    const StatementWord word = tree_word(rule->fallback_word);
    if (rule->until != 0u)
    {
        return (JsonWord){JSON_STRING, word};
    }
    // a word of the ruleset with no quote has a letter or a sign before it in its record, and never a quote
    const char *const at = rule->fallback_word;
    const int number = ((at[0] >= '0') && (at[0] <= '9')) || (at[0] == '-');
    const int named = json_word_is(word, "true") || json_word_is(word, "false") || json_word_is(word, "null");
    const int list = json_word_is(word, "[]");
    const int object = json_word_is(word, "{}");
    const unsigned int kind =
        list ? JSON_LIST : (object ? JSON_OBJECT : ((number || named) ? JSON_VALUE : JSON_STRING));
    return (JsonWord){kind, {at, (list || object) ? 0u : word.length}};
}

StatementWord json_number_next(StatementWord text, unsigned int *at)
{
    // each span lies inside the text, whose length is an unsigned int
    *at += (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = text.text + *at, .cap = text.length - *at,
                                    .other = JSON_BETWEEN);
    const unsigned int length = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text.text + *at,
                                                         .cap = text.length - *at, .other = JSON_BETWEEN);
    const StatementWord number = {text.text + *at, length};
    *at += length;
    return number;
}

unsigned int json_numbers_counted(StatementWord text)
{
    unsigned int count = 0u;
    unsigned int at = 0u;
    while (json_number_next(text, &at).length != 0u)
    {
        count += 1u;
    }
    return count;
}

const Reddo2dRuleRecord *json_record_named(const Reddo2dRules *rules, const char *name)
{
    for (unsigned int record = 0u; (name[0] != '\0') && (record < rules->records_count); record += 1u)
    {
        if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = rules->records[record].name, .other = name,
                       .cap = REDDO2D_RULE_BYTES))
        {
            return &rules->records[record];
        }
    }
    return EMBED_NULL;
}

const Reddo2dRuleRecord *json_record_typed(const Reddo2dRules *rules, StatementWord type)
{
    for (unsigned int record = 0u; (type.length != 0u) && (record < rules->records_count); record += 1u)
    {
        if (json_word_is(type, rules->records[record].at))
        {
            return &rules->records[record];
        }
    }
    return EMBED_NULL;
}

const Reddo2dRule *json_member(const Reddo2dRules *rules, const Reddo2dRuleRecord *record, StatementWord member)
{
    for (unsigned int at = 0u; (record != EMBED_NULL) && (at < record->rules); at += 1u)
    {
        const Reddo2dRule *const rule = &rules->rules[record->first_rule + at];
        if ((rule->statement == REDDO2D_RULE_MEMBER) && json_word_is(member, rule->member))
        {
            return rule;
        }
    }
    return EMBED_NULL;
}

unsigned int json_child(const JsonTree *tree, unsigned int at, const char *key)
{
    unsigned int found = REDDO2D_NONE;
    for (unsigned int child = at + 1u; (found == REDDO2D_NONE) && (child < tree->nodes[at].next);
         child = tree->nodes[child].next)
    {
        found = json_word_is(tree->nodes[child].key, key) ? child : found;
    }
    return found;
}

unsigned int json_node_put(JsonTree *tree, unsigned int kind, StatementWord key, StatementWord text)
{
    const unsigned int at = tree->count;
    if ((tree->nodes != EMBED_NULL) && (at < tree->room))
    {
        tree->nodes[at] = (JsonNode){.kind = kind, .next = at + 1u, .key = key, .text = text};
    }
    tree->count += 1u;
    return at;
}

void json_node_ended(JsonTree *tree, unsigned int at, unsigned int count)
{
    if ((tree->nodes != EMBED_NULL) && (at < tree->room))
    {
        tree->nodes[at].count = count;
        tree->nodes[at].next = tree->count;
    }
}

// Whether the members of the object at `at` are those of the record `record`, in their order. A flat member has the
// members of its own record
static int tree_laid(const JsonTree *tree, const Reddo2dRules *rules, unsigned int at, const Reddo2dRuleRecord *record)
{
    unsigned int child = at + 1u;
    int laid = 1;
    for (unsigned int each = 0u; laid && (each < record->rules); each += 1u)
    {
        const Reddo2dRule *const rule = &rules->rules[record->first_rule + each];
        const int here = (rule->statement == REDDO2D_RULE_MEMBER) && (child < tree->nodes[at].next) &&
                         json_word_is(tree->nodes[child].key, rule->member);
        const Reddo2dRuleRecord *const flat =
            (here && (rule->kind == REDDO2D_JSON_FLAT)) ? json_record_named(rules, rule->other) : EMBED_NULL;
        laid = (here || (rule->given != 0u)) && ((flat == EMBED_NULL) || (tree->nodes[child].kind != JSON_OBJECT) ||
                                                 tree_laid(tree, rules, child, flat));
        child = here ? tree->nodes[child].next : child;
    }
    return laid && (child == tree->nodes[at].next);
}

// The record of the type `type` with the layout of the object at `at`. The first one is that of an object that has the
// layout of none, EMBED_NULL for a type that the ruleset does not have
static const Reddo2dRuleRecord *tree_typed(const JsonTree *tree, const Reddo2dRules *rules, unsigned int at,
                                           StatementWord type)
{
    const Reddo2dRuleRecord *const first = json_record_typed(rules, type);
    // the place of the record lies in the table
    unsigned int each = (first != EMBED_NULL) ? (unsigned int)(first - rules->records) + 1u : rules->records_count;
    for (; each < rules->records_count; each += 1u)
    {
        if (json_word_is(type, rules->records[each].at))
        {
            break;
        }
    }
    // a type with one layout needs no look at the members
    if ((each == rules->records_count) || tree_laid(tree, rules, at, first))
    {
        return first;
    }
    for (; each < rules->records_count; each += 1u)
    {
        if (json_word_is(type, rules->records[each].at) && tree_laid(tree, rules, at, &rules->records[each]))
        {
            return &rules->records[each];
        }
    }
    return first;
}

// the record at `root` with the name `name`, EMBED_NULL for none
static const Reddo2dRuleRecord *tree_rooted(const Reddo2dRules *rules, StatementWord name)
{
    const Reddo2dRuleRecord *found = EMBED_NULL;
    for (unsigned int each = 0u; (found == EMBED_NULL) && (each < rules->records_count); each += 1u)
    {
        const Reddo2dRuleRecord *const record = &rules->records[each];
        const int is = json_word_is((StatementWord){"root", 4u}, record->at) && json_word_is(name, record->name);
        found = is ? record : EMBED_NULL;
    }
    return found;
}

// The record of the object at `at`. The member that holds it can name it, and else the type in the file does
static const Reddo2dRuleRecord *tree_record(const JsonTree *tree, const Reddo2dRules *rules, unsigned int at,
                                            const Reddo2dRule *rule)
{
    const Reddo2dRuleRecord *const named = (rule != EMBED_NULL) ? json_record_named(rules, rule->other) : EMBED_NULL;
    if (named != EMBED_NULL)
    {
        return named;
    }
    const unsigned int type = (rules->typed[0] != '\0') ? json_child(tree, at, rules->typed) : REDDO2D_NONE;
    const StatementWord none = {"", 0u};
    const int typed = (type != REDDO2D_NONE) && (tree->nodes[type].kind == JSON_STRING);
    const Reddo2dRuleRecord *const found = tree_typed(tree, rules, at, typed ? tree->nodes[type].text : none);
    // The root of a file can have the name of its record as its type. The root of a program with no types is a record
    // at `root`, the first whose `in` is a member of the file
    const int rooted = typed && (found == EMBED_NULL) && (at == 0u);
    const Reddo2dRuleRecord *root = rooted ? tree_rooted(rules, tree->nodes[type].text) : EMBED_NULL;
    for (unsigned int each = 0u;
         (found == EMBED_NULL) && (at == 0u) && (root == EMBED_NULL) && (each < rules->records_count); each += 1u)
    {
        const Reddo2dRuleRecord *const record = &rules->records[each];
        const int is = json_word_is((StatementWord){"root", 4u}, record->at) &&
                       (json_child(tree, at, record->other) != REDDO2D_NONE);
        root = is ? record : EMBED_NULL;
    }
    return (found != EMBED_NULL) ? found : root;
}

// Whether each member of the object at `at` is one of its record, in any order. The members of a flat object must fit
// in the keys of a statement
static unsigned int tree_known(const JsonTree *tree, unsigned int at)
{
    int known = 1;
    for (unsigned int child = at + 1u; known && (child < tree->nodes[at].next); child = tree->nodes[child].next)
    {
        const JsonNode *const node = &tree->nodes[child];
        const int flat = (node->rule != EMBED_NULL) && (node->rule->kind == REDDO2D_JSON_FLAT);
        known = (node->rule != EMBED_NULL) && (!flat || ((node->kind != JSON_LIST) && (node->kind != JSON_NUMBERS) &&
                                                         ((node->kind != JSON_OBJECT) || (node->fits != 0u))));
        for (unsigned int own = child + 1u; known && flat && (own < node->next); own = tree->nodes[own].next)
        {
            known = tree->nodes[own].next == (own + 1u);
        }
    }
    return known ? 1u : 0u;
}

// Whether the members of the object at `at` are those of its record in their order. A member can be away where its rule
// says so
static unsigned int tree_fits(const JsonTree *tree, const Reddo2dRules *rules, unsigned int at)
{
    const JsonNode *const object = &tree->nodes[at];
    if (object->record == EMBED_NULL)
    {
        return 0u;
    }
    if (json_ordered(rules))
    {
        return tree_known(tree, at);
    }
    unsigned int child = at + 1u;
    int fits = 1;
    for (unsigned int each = 0u; fits && (each < object->record->rules); each += 1u)
    {
        const Reddo2dRule *const rule = &rules->rules[object->record->first_rule + each];
        const int here = (child < object->next) && (tree->nodes[child].rule == rule);
        fits = here || (rule->given != 0u);
        // the members of a flat object go with those of the object that holds it
        fits = fits && (!here || (rule->kind != REDDO2D_JSON_FLAT) || (tree->nodes[child].fits != 0u));
        child = here ? tree->nodes[child].next : child;
    }
    return (fits && (child == object->next)) ? 1u : 0u;
}

int json_named(const Reddo2dRules *rules, const Reddo2dRule *rule)
{
    return (rules->print[REDDO2D_PRINT_SHEET] != 0.0) && (rule != EMBED_NULL) && (rule->kind == REDDO2D_JSON_LIST) &&
           (rule->other[0] != '\0');
}

void json_tree_ruled(JsonTree *tree, const Reddo2dRules *rules)
{
    JsonNode *const nodes = tree->nodes;
    if (tree->count == 0u)
    {
        return;
    }
    nodes[0].rule = EMBED_NULL;
    for (unsigned int at = 0u; at < tree->count; at += 1u)
    {
        nodes[at].fits = 0u;
    }
    for (unsigned int at = 0u; at < tree->count; at += 1u)
    {
        const int object = nodes[at].kind == JSON_OBJECT;
        // An object with named items has no record, and each of its members is such an item. Its `fits` tells that
        // here, until the walk below works out what fits
        const int named =
            object && json_named(rules, nodes[at].rule) && (nodes[at].fits == 0u) && (nodes[at].key.length != 0u);
        nodes[at].record = (object && !named) ? tree_record(tree, rules, at, nodes[at].rule) : EMBED_NULL;
        if (!object && (nodes[at].kind != JSON_LIST))
        {
            continue;
        }
        for (unsigned int child = at + 1u; child < nodes[at].next; child = nodes[child].next)
        {
            // an item of a list has the member of its list
            nodes[child].rule =
                (object && !named) ? json_member(rules, nodes[at].record, nodes[child].key) : nodes[at].rule;
            nodes[child].fits = named ? 1u : 0u;
        }
    }
    // a child comes after its object, and thus the last object goes first
    for (unsigned int at = tree->count; at > 0u; at -= 1u)
    {
        nodes[at - 1u].fits = (nodes[at - 1u].kind == JSON_OBJECT) ? tree_fits(tree, rules, at - 1u) : 0u;
    }
}

void json_string_put(VerbaLinea *out, StatementWord text, int entities)
{
    unsigned int at = 0u;
    while (at < text.length)
    {
        // the span lies inside the text
        const unsigned int plain =
            entities ? (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text.text + at,
                                                .cap = text.length - at, .other = "&")
                     : (text.length - at);
        (void)mmgr_line_put_n(out, text.text + at, plain);
        at += plain;
        const int left = at < text.length;
        const int quote =
            left && ((text.length - at) >= 6u) &&
            (EMBED_CALL(memor.cmp, MemoriaCfg, .src = text.text + at, .other = "&quot;", .bytes = 6u) == 0);
        const int mark = left && ((text.length - at) >= 5u) &&
                         (EMBED_CALL(memor.cmp, MemoriaCfg, .src = text.text + at, .other = "&amp;", .bytes = 5u) == 0);
        mmgr_line_put(out, quote ? "\\\"" : (left ? "&" : ""));
        at += quote ? 6u : (mark ? 5u : (left ? 1u : 0u));
    }
}

// the string `text` of the tree, each entity as its byte
static void write_string_put(const JsonWrite *write, StatementWord text)
{
    json_string_put(write->out, text, write->tree->entities);
}

// the template `text`, with `name` in place of `*` and the name of the root in place of `@`
static void write_template_put(const JsonWrite *write, StatementWord text, StatementWord name)
{
    unsigned int at = 0u;
    while (at < text.length)
    {
        // the span lies inside the text
        const unsigned int plain = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text.text + at,
                                                            .cap = text.length - at, .other = "*@");
        (void)mmgr_line_put_n(write->out, text.text + at, plain);
        at += plain;
        if (at < text.length)
        {
            write_string_put(write, (text.text[at] == '*') ? name : write->tree->root_name);
            at += 1u;
        }
    }
}

// the last part of the path `path`, with no end after its last point
static StatementWord tree_base(StatementWord path)
{
    const char *const slash =
        EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = path.text, .cap = path.length, .byte = '/');
    // each place lies inside the path
    const unsigned int first = (slash != EMBED_NULL) ? (unsigned int)((slash - path.text) + 1) : 0u;
    const char *const point =
        EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = path.text + first, .cap = path.length - first, .byte = '.');
    const unsigned int end = (point != EMBED_NULL) ? (unsigned int)(point - path.text) : path.length;
    return (StatementWord){path.text + first, end - first};
}

// the value of the node at `at` that is no object and no list
static void write_value_put(const JsonWrite *write, unsigned int at)
{
    const JsonNode *const node = &write->tree->nodes[at];
    if (node->kind == JSON_VALUE)
    {
        (void)mmgr_line_put_n(write->out, node->text.text, node->text.length);
        return;
    }
    mmgr_line_ch(write->out, '"');
    if (node->kind == JSON_TEMPLATE)
    {
        // the name before a path can be a template too, and it is then the name of the root
        const int titled = (at != 0u) && (node[-1].kind == JSON_TEMPLATE);
        const StatementWord name = (at != 0u) ? node[-1].text : node->text;
        write_template_put(write, node->text, titled ? write->tree->root_name : name);
    }
    else
    {
        write_string_put(write, (node->kind == JSON_BASE) ? tree_base(node[1].text) : node->text);
    }
    mmgr_line_ch(write->out, '"');
}

// The value `which` of the `print` of the ruleset as a count
static unsigned int write_print(const JsonWrite *write, unsigned int which)
{
    // the read of the ruleset holds each of these values between 0 and 255
    return (unsigned int)write->form->rules->print[which];
}

// a line end and the blanks of the depth `depth`
static void write_line_begun(const JsonWrite *write, unsigned int depth)
{
    const unsigned int tabs = write_print(write, REDDO2D_PRINT_TABS);
    const unsigned int blanks = (tabs != 0u) ? tabs : write_print(write, REDDO2D_PRINT_INDENT);
    if (write->form->variant == REDDO2D_PRINT_SMALL)
    {
        return;
    }
    mmgr_line_put(write->out, (write->form->crlf != 0u) ? "\r\n" : "\n");
    for (unsigned int at = 0u; at < (depth * blanks); at += 1u)
    {
        mmgr_line_ch(write->out, (tabs != 0u) ? '\t' : ' ');
    }
}

// the layout of the member `rule` in the file, REDDO2D_LAYOUT_NONE where it has none of its own
static unsigned int write_layout(const JsonWrite *write, const Reddo2dRule *rule)
{
    const unsigned int first = (rule != EMBED_NULL) ? rule->first : REDDO2D_LAYOUT_NONE;
    const unsigned int other = (rule != EMBED_NULL) ? rule->apart : REDDO2D_LAYOUT_NONE;
    const unsigned int bit = (rule != EMBED_NULL) ? rule->bits : 0u;
    const int own = (write->form->variant < REDDO2D_PRINT_SMALL) && (((write->form->variant >> (bit & 7u)) & 1u) != 0u);
    // the layouts of a ruleset with `print sheet 3` are those of its lines alone
    const int lined = write->form->rules->print[REDDO2D_PRINT_SHEET] == JSON_SHEET_LINES;
    return lined ? REDDO2D_LAYOUT_NONE : ((own && (other != REDDO2D_LAYOUT_NONE)) ? other : first);
}

// The numbers `text` of a list, whose bracket is at the depth `depth`. `layout` is that of its member, and `columns` is
// the count of the numbers in a row of a list with rows
static void write_numbers_put(const JsonWrite *write, StatementWord text, unsigned int layout, unsigned int columns,
                              unsigned int depth)
{
    const unsigned int count = json_numbers_counted(text);
    const unsigned int fit = write_print(write, REDDO2D_PRINT_FIT);
    const unsigned int wide = write_print(write, REDDO2D_PRINT_NUMBERS);
    const int last = write_print(write, REDDO2D_PRINT_LAST) != 0u;
    const int small = write->form->variant == REDDO2D_PRINT_SMALL;
    const int flush = layout == REDDO2D_LAYOUT_ROWS;
    // the writer of LDtk counts 50 numbers and more as a long list
    const int line = small || (layout == REDDO2D_LAYOUT_LINE) || ((fit != 0u) && (count < JSON_LONG)) ||
                     ((fit == 0u) && !flush && (layout != REDDO2D_LAYOUT_COLUMN) && (count <= wide));
    const int column = (layout == REDDO2D_LAYOUT_COLUMN) || ((fit != 0u) && (count <= fit));
    unsigned int row = flush ? columns : (column ? 1u : wide);
    row = (row == 0u) ? 1u : row;
    // GameMaker ends a line once it has a count of bytes, and the numbers of a row do not count then
    const unsigned int bytes = (flush || column) ? 0u : write_print(write, REDDO2D_PRINT_WIDE);
    unsigned int filled = bytes;
    unsigned int at = 0u;
    mmgr_line_ch(write->out, '[');
    for (unsigned int number = 0u; number < count; number += 1u)
    {
        if (!line && ((bytes != 0u) ? (filled >= bytes) : ((number % row) == 0u)))
        {
            write_line_begun(write, flush ? 0u : (depth + 1u));
            filled = 0u;
        }
        const StatementWord word = json_number_next(text, &at);
        filled += word.length + 1u;
        (void)mmgr_line_put_n(write->out, word.text, word.length);
        mmgr_line_put(write->out, ((last && !small) || ((number + 1u) < count)) ? "," : "");
    }
    // the writer of LDtk begins a line after each full row, and the bracket then has one more
    if (!line && !column && (fit != 0u) && ((count % row) == 0u))
    {
        write_line_begun(write, depth + 1u);
    }
    // GameMaker ends the line of each full row, and the bracket goes on the line of a row that is not full
    if (!line && (!flush || ((count % row) == 0u)))
    {
        write_line_begun(write, flush ? 0u : depth);
    }
    mmgr_line_ch(write->out, ']');
}

// the tiles `text` as the runs of GameMaker: a count below 0 and one number, or a count and that many numbers
static void write_packed_put(const JsonWrite *write, StatementWord text, unsigned int layout, unsigned int columns,
                             unsigned int depth)
{
    PlatformText runs;
    platform_text_begun(&runs, REDDO2D_FILE_BYTES, platform_owner_place(write->form->owner), PLATFORM_TIER_MOVABLE);
    StatementWord plain = {text.text, 0u};
    unsigned int plain_count = 0u;
    unsigned int at = 0u;
    int open = 1;
    while (open)
    {
        const unsigned int from = at;
        unsigned int after = at;
        const StatementWord number = json_number_next(text, &after);
        open = number.length != 0u;
        unsigned int run = open ? 1u : 0u;
        at = after;
        StatementWord next = open ? json_number_next(text, &after) : number;
        while (open && (next.length == number.length) &&
               (EMBED_CALL(memor.cmp, MemoriaCfg, .src = next.text, .other = number.text, .bytes = number.length) == 0))
        {
            run += 1u;
            at = after;
            next = json_number_next(text, &after);
        }
        // two equal tiles are a run too where no other tile waits before them
        const int long_run = run >= ((plain_count != 0u) ? JSON_RUN : (JSON_RUN - 1u));
        if ((long_run || !open) && (plain_count != 0u))
        {
            plain.length = (unsigned int)((text.text + from) - plain.text);
            mmgr_line_decimal(&runs.line, plain_count, 1u);
            mmgr_line_ch(&runs.line, ' ');
            (void)mmgr_line_put_n(&runs.line, plain.text, plain.length);
            mmgr_line_ch(&runs.line, ' ');
            plain_count = 0u;
        }
        if (long_run)
        {
            mmgr_line_ch(&runs.line, '-');
            mmgr_line_decimal(&runs.line, run, 1u);
            mmgr_line_ch(&runs.line, ' ');
            (void)mmgr_line_put_n(&runs.line, number.text, number.length);
            mmgr_line_ch(&runs.line, ' ');
            continue;
        }
        plain.text = (plain_count == 0u) ? (text.text + from) : plain.text;
        plain_count += run;
    }
    const char *const bytes = platform_text_bytes(&runs);
    // the runs are below REDDO2D_FILE_BYTES, their bound
    const StatementWord made = {(bytes != EMBED_NULL) ? bytes : "",
                                (bytes != EMBED_NULL) ? (unsigned int)platform_text_size(&runs) : 0u};
    write_numbers_put(write, made, layout, columns, depth);
    platform_text_ended(&runs);
}

// The characters of the string `text` of a tree as the writer of LDtk counts them, two more for its quotes. An escape
// is one, and a character of 4 bytes is two
static unsigned int write_string_size(const JsonWrite *write, StatementWord text)
{
    unsigned int size = 2u;
    unsigned int at = 0u;
    // each byte is a step: its first bits tell whether it begins a character
    while (at < text.length)
    {
        const unsigned char byte = (unsigned char)text.text[at];
        const unsigned char after = ((at + 1u) < text.length) ? (unsigned char)text.text[at + 1u] : 0u;
        const int entity = write->tree->entities && (byte == '&');
        const unsigned int escape = (byte == '\\') ? ((after == 'u') ? 6u : 2u) : 1u;
        size += ((byte & 0xc0u) == 0x80u) ? 0u : ((byte >= 0xf0u) ? 2u : 1u);
        at += entity ? ((after == 'q') ? 6u : 5u) : escape;
    }
    return size;
}

// The size of the node at `at` as the writer of LDtk works it out, with `inside` objects or lists around it
static unsigned int write_size(const JsonWrite *write, unsigned int at, unsigned int inside)
{
    const JsonTree *const tree = write->tree;
    const JsonNode *const node = &tree->nodes[at];
    if (node->kind == JSON_VALUE)
    {
        const int point = EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = node->text.text, .cap = node->text.length,
                                     .other = ".") != node->text.length;
        return (json_word_is(node->text, "false") || point) ? 5u : 4u;
    }
    if (node->kind == JSON_NUMBERS)
    {
        const unsigned int count = json_numbers_counted(node->text);
        return (count < JSON_LONG) ? count : 99u;
    }
    if ((node->kind != JSON_OBJECT) && (node->kind != JSON_LIST))
    {
        return write_string_size(write, node->text);
    }
    const int object = node->kind == JSON_OBJECT;
    if ((node->count == 0u) || (object && ((inside != 0u) || (node->count > 5u))) ||
        (!object && ((inside != 0u) || (node->count > 5u))))
    {
        return object ? (node->count * 10u) : ((node->count == 0u) ? 2u : 99u);
    }
    unsigned int size = 0u;
    for (unsigned int child = at + 1u; child < node->next; child = tree->nodes[child].next)
    {
        size += write_size(write, child, inside + 1u);
    }
    return size;
}

// How the children of an object or a list go: whether they are on its line, and whether each of theirs is on one line.
// `pad` is 1 for a blank inside the brackets
typedef struct
{
    int line;
    int inner;
    int pad;
    int bare;
} JsonLines;

// The lines of the node at `at`, whose depth is `depth`. `inner` is 1 inside an object on one line
static JsonLines write_lines(const JsonWrite *write, unsigned int at, unsigned int depth, int inner)
{
    const JsonNode *const node = &write->tree->nodes[at];
    const int object = node->kind == JSON_OBJECT;
    const unsigned int layout = write_layout(write, node->rule);
    const unsigned int fit = write_print(write, REDDO2D_PRINT_FIT);
    const unsigned int most = write_print(write, REDDO2D_PRINT_DEPTH);
    if (write->form->variant == REDDO2D_PRINT_SMALL)
    {
        return (JsonLines){1, 1, 0, 0};
    }
    if (fit != 0u)
    {
        const int whole = (depth != 0u) && (layout != REDDO2D_LAYOUT_LINES) && (write_size(write, at, 0u) <= fit);
        const JsonNode *const first = &node[1];
        const int truth = json_word_is(first->text, "true") || json_word_is(first->text, "false");
        const int tight =
            !object && (((first->kind == JSON_VALUE) && truth) ? (node->count > 5u) : (node->count == 1u));
        return (JsonLines){whole, 0, whole && !tight, 0};
    }
    const int blank = layout == REDDO2D_LAYOUT_BLANK;
    if (object)
    {
        // an item of a list has the member of the list, and the layout is not its own
        const int own = node->key.length != 0u;
        const int bare = (node->record != EMBED_NULL) && json_word_is(tree_word(node->record->type), "bare");
        const int spread = own && (layout == REDDO2D_LAYOUT_LINES);
        const int line = !spread && ((own && blank) || bare || inner || ((most != 0u) && (depth >= most)));
        return (JsonLines){line, line || spread, own && blank, bare};
    }
    const int line = layout == REDDO2D_LAYOUT_LINE;
    return (JsonLines){line, line || inner || (write_print(write, REDDO2D_PRINT_ITEMS) != 0u), 0, 0};
}

static void write_node_put(const JsonWrite *write, unsigned int at, unsigned int depth, int inner);

// the brackets of the empty object or list `node`
static void write_empty_put(const JsonWrite *write, const JsonNode *node, unsigned int depth)
{
    const int object = node->kind == JSON_OBJECT;
    const unsigned int empties = write_print(write, REDDO2D_PRINT_EMPTIES);
    mmgr_line_ch(write->out, object ? '{' : '[');
    if ((empties != 0u) && (write->form->variant != REDDO2D_PRINT_SMALL))
    {
        // the second layout has the blanks of a member on the empty line
        if ((write->form->variant & 1u) != 0u)
        {
            write_line_begun(write, depth + 1u);
        }
        else
        {
            mmgr_line_put(write->out, (write->form->crlf != 0u) ? "\r\n" : "\n");
        }
        write_line_begun(write, depth);
    }
    mmgr_line_ch(write->out, object ? '}' : ']');
}

// the name of the member at `at` with what goes between it and its value. `line` is 1 for a member on the line of its
// object
static void write_key_put(const JsonWrite *write, unsigned int at, int line)
{
    static const char s_gap[] = "     ";
    const JsonNode *const node = &write->tree->nodes[at];
    const unsigned int gap = write_print(write, REDDO2D_PRINT_GAP);
    const int wide = write_layout(write, node->rule) == REDDO2D_LAYOUT_WIDE;
    const int empty = (node->kind == JSON_OBJECT) && (node->count == 0u);
    const int small = write->form->variant == REDDO2D_PRINT_SMALL;
    const unsigned int blanks = small ? 0u : (wide ? 5u : (((gap > 1u) || ((gap == 1u) && !line)) ? 1u : 0u));
    mmgr_line_ch(write->out, '"');
    write_string_put(write, node->key);
    mmgr_line_ch(write->out, '"');
    // the writer of LDtk has a blank before the point of an empty object
    mmgr_line_put(write->out, (empty && !small && (write_print(write, REDDO2D_PRINT_FIT) != 0u)) ? " :" : ":");
    (void)mmgr_line_put_n(write->out, s_gap, blanks);
}

// the object or the list at `at`, which has a child
static void write_body_put(const JsonWrite *write, unsigned int at, unsigned int depth, int inner)
{
    const JsonNode *const node = &write->tree->nodes[at];
    const int object = node->kind == JSON_OBJECT;
    const JsonLines lines = write_lines(write, at, depth, inner);
    const int fit = write_print(write, REDDO2D_PRINT_FIT) != 0u;
    const int last = (write_print(write, REDDO2D_PRINT_LAST) != 0u) && (write->form->variant != REDDO2D_PRINT_SMALL);
    // a list on a line of LDtk does not go deeper, and one of GameMaker does
    const unsigned int within = (lines.line && fit) ? depth : (depth + 1u);
    mmgr_line_ch(write->out, object ? '{' : '[');
    mmgr_line_put(write->out, lines.pad ? " " : "");
    for (unsigned int child = at + 1u; child < node->next; child = write->tree->nodes[child].next)
    {
        const JsonNode *const each = &write->tree->nodes[child];
        const int bare = (each->record != EMBED_NULL) && json_word_is(tree_word(each->record->type), "bare");
        if (!lines.line)
        {
            // an object of the kind `bare` begins its line with no blank
            write_line_begun(write, (!object && bare) ? 0u : within);
        }
        if (object)
        {
            write_key_put(write, child, lines.line);
        }
        write_node_put(write, child, within, lines.inner);
        const int more = each->next < node->next;
        mmgr_line_put(write->out, (more || last) ? "," : "");
        mmgr_line_put(write->out, (more && lines.line && lines.pad) ? " " : "");
        if ((write->limit != 0ULL) && (platform_text_size(write->text) > write->limit))
        {
            return;
        }
    }
    if (!lines.line)
    {
        write_line_begun(write, depth);
    }
    mmgr_line_put(write->out, lines.pad ? " " : "");
    mmgr_line_ch(write->out, object ? '}' : ']');
}

// the node at `at` at the depth `depth`. `inner` is 1 where an object goes on one line
static void write_node_put(const JsonWrite *write, unsigned int at, unsigned int depth, int inner)
{
    const JsonNode *const node = &write->tree->nodes[at];
    const int packed = node->kind == JSON_PACKED;
    if (packed || (node->kind == JSON_NUMBERS))
    {
        // the count of a row is a member of the object that holds the list, and that member comes before the list
        unsigned int columns = 0u;
        const int from = (node->rule != EMBED_NULL) && (node->rule->from[0] != '\0');
        for (unsigned int back = at; from && (columns == 0u) && (back > 0u); back -= 1u)
        {
            const JsonNode *const other = &write->tree->nodes[back - 1u];
            double number = 0.0;
            const int is = json_word_is(other->key, node->rule->from) &&
                           (statement_number(other->text, &number) == REDDO2D_READ) && (number >= 1.0) &&
                           (number <= 65535.0);
            // the comparison comes first, and thus the cast holds the count
            columns = is ? (unsigned int)number : columns;
        }
        const unsigned int layout = write_layout(write, node->rule);
        if (packed)
        {
            write_packed_put(write, node->text, layout, columns, depth);
            return;
        }
        write_numbers_put(write, node->text, layout, columns, depth);
        return;
    }
    if ((node->kind != JSON_OBJECT) && (node->kind != JSON_LIST))
    {
        write_value_put(write, at);
        return;
    }
    if (node->count == 0u)
    {
        write_empty_put(write, node, depth);
        return;
    }
    write_body_put(write, at, depth, inner);
}

// The root of the tree in the lines of RPG Maker, a ruleset with `print sheet 3`. What is inside a line has no blanks.
// A list at the root has a line for each item. An object at the root is one line, or it has a line for each member with
// a layout in the ruleset. The items of such a list then have their lines too, and the members before it share one
static void write_sheet_lines(const JsonWrite *write)
{
    JsonForm small = *write->form;
    small.variant = REDDO2D_PRINT_SMALL;
    const JsonWrite inside = {&small, write->tree, write->text, write->out, write->limit};
    const JsonNode *const nodes = write->tree->nodes;
    const JsonNode *const root = &nodes[0];
    const char *const end = (write->form->crlf != 0u) ? "\r\n" : "\n";
    const int object = root->kind == JSON_OBJECT;
    int laid = root->kind == JSON_LIST;
    for (unsigned int child = 1u; object && !laid && (child < root->next); child = nodes[child].next)
    {
        laid = (nodes[child].rule != EMBED_NULL) && (nodes[child].rule->first != REDDO2D_LAYOUT_NONE);
    }
    if (!laid)
    {
        write_node_put(&inside, 0u, 0u, 1);
        return;
    }
    mmgr_line_ch(write->out, object ? '{' : '[');
    mmgr_line_put(write->out, end);
    int own = 0;
    for (unsigned int child = 1u; child < root->next; child = nodes[child].next)
    {
        const unsigned int layout =
            (object && (nodes[child].rule != EMBED_NULL)) ? nodes[child].rule->first : REDDO2D_LAYOUT_NONE;
        const int listed = (layout == REDDO2D_LAYOUT_LINES) && (nodes[child].kind == JSON_LIST);
        const int begun = !object || own || (layout != REDDO2D_LAYOUT_NONE);
        mmgr_line_put(write->out, (child != 1u) ? "," : "");
        mmgr_line_put(write->out, ((child != 1u) && begun) ? end : "");
        own = layout != REDDO2D_LAYOUT_NONE;
        if (object)
        {
            write_key_put(&inside, child, 1);
        }
        if (!listed)
        {
            write_node_put(&inside, child, 1u, 1);
            continue;
        }
        mmgr_line_ch(write->out, '[');
        for (unsigned int item = child + 1u; item < nodes[child].next; item = nodes[item].next)
        {
            mmgr_line_put(write->out, (item != (child + 1u)) ? "," : "");
            mmgr_line_put(write->out, end);
            write_node_put(&inside, item, 1u, 1);
        }
        mmgr_line_put(write->out, end);
        mmgr_line_ch(write->out, ']');
    }
    mmgr_line_put(write->out, (root->next > 1u) ? end : "");
    mmgr_line_ch(write->out, object ? '}' : ']');
}

void json_tree_put(const JsonForm *form, const JsonTree *tree, PlatformText *out, unsigned long long limit)
{
    const JsonWrite write = {form, tree, out, &out->line, limit};
    mmgr_line_put(&out->line, (form->mark != 0u) ? "\xef\xbb\xbf" : "");
    for (unsigned int line = 0u; line < form->lead; line += 1u)
    {
        mmgr_line_put(&out->line, (form->crlf != 0u) ? "\r\n" : "\n");
    }
    if (form->rules->print[REDDO2D_PRINT_BRACES] != 0.0)
    {
        json_brace_put(form, tree, out, limit);
    }
    else if (form->rules->print[REDDO2D_PRINT_SHEET] == JSON_SHEET_PLIST)
    {
        json_plist_put(form, tree, out, limit);
    }
    else if ((form->rules->print[REDDO2D_PRINT_SHEET] == JSON_SHEET_LINES) && (form->variant == 0u))
    {
        write_sheet_lines(&write);
    }
    else if ((form->rules->print[REDDO2D_PRINT_SHEET] != 0.0) &&
             (form->rules->print[REDDO2D_PRINT_SHEET] != JSON_SHEET_LINES))
    {
        json_sheet_put(form, tree, out, limit);
    }
    else
    {
        write_node_put(&write, 0u, 0u, 0);
    }
    for (unsigned int line = 0u; line < form->tail; line += 1u)
    {
        mmgr_line_put(&out->line, (form->crlf != 0u) ? "\r\n" : "\n");
    }
}

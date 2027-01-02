// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// json_text_export.c: a text of reddo as the JSON file of a game engine. The statements become the tree of the file,
// and the writer puts that tree out (json_text_tree.c).
//
// A statement of a record goes by the ruleset. Each member of the record takes its key, or the statements of its body,
// or its default. Thus the members have the order of the ruleset. The keys of a statement can have any order, and so
// can the members of its body. The items of a list stay one after the other. The build runs
// two times, to count the nodes and to fill their cell
#include "cellularum_laboro/cellularum_laboro.h"
#include "json_text_internal.h"
#include "map_text_internal.h"
#include "map_words.h"
#include "memoria_operor/memoria_operor.h"

// The rulesets of each program, the newest first
#define JSON_RULESETS 8u
static const char *const s_rulesets[][JSON_RULESETS] = {{"gamemaker2024", "gamemaker2023_11", "gamemaker2023",
                                                         "gamemaker2022", "gamemaker2_3", "gamemaker2", "json_plain",
                                                         EMBED_NULL},
                                                        {"ldtk", "ldtk_early", EMBED_NULL},
                                                        {"dragonbones", EMBED_NULL},
                                                        {"tiled_json", EMBED_NULL},
                                                        {"texturepacker", EMBED_NULL},
                                                        {"cocos", EMBED_NULL},
                                                        {"rpgmaker", EMBED_NULL}};
static const char *const s_roots[] = {"map", "tileset", "sprite", "level", "skeleton", "atlas"};

// The kinds of statements that one body has at most, and the parts of open bodies that a member took before its place
#define JSON_HEADS 32u
#define JSON_PARTS 64u

// A build: the text, the place in it, its ruleset and its tree. `line` is the place of the last statement. `from` and
// `to` have each part of the open bodies that a member took before its place, and the build steps over them
typedef struct
{
    unsigned int from[JSON_PARTS];
    unsigned int to[JSON_PARTS];
    unsigned int parts;
    const char *text;
    unsigned int length;
    unsigned int at;
    unsigned int line;
    const Reddo2dRules *rules;
    JsonTree *tree;
} JsonBuild;

// A statement: its words with no mark of a body, its place, and how many of its keys a member took. `body` is 1 until a
// member takes its body. `heads` has the place of the first statement of each kind of the body, with their count
typedef struct
{
    unsigned int heads[JSON_HEADS];
    unsigned int heads_count;
    StatementWord words[REDDO2D_WORDS];
    unsigned int count;
    unsigned int line;
    unsigned int used;
    int body;
} JsonStatement;

const char *json_text_ruleset(unsigned int program, unsigned int at)
{
    const int known = (program < (EMBED_SIZEOF(s_rulesets) / EMBED_SIZEOF(s_rulesets[0]))) && (at < JSON_RULESETS);
    return known ? s_rulesets[program][at] : EMBED_NULL;
}

unsigned int json_text_root(const char *name)
{
    unsigned int root = REDDO2D_JSON_ASSET;
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_roots) / EMBED_SIZEOF(s_roots[0])); at += 1u)
    {
        root = EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = s_roots[at], .other = name, .cap = REDDO2D_RULE_BYTES)
                   ? at
                   : root;
    }
    return root;
}

// the word of the terminated text `text` of a ruleset
static StatementWord build_word(const char *text)
{
    // a word of a ruleset is below REDDO2D_RULE_BYTES
    return (StatementWord){
        text, (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = REDDO2D_RULE_BYTES)};
}

// The next line of the text that is no comment and is not empty, with no step past it. A text that ends gives a line
// with no bytes
static StatementLine build_line(JsonBuild *build)
{
    StatementLine line = {EMBED_NULL, 0u, build->length, build->length};
    while (build->at < build->length)
    {
        unsigned int part = 0u;
        while (part < build->parts)
        {
            // a part can begin where another one ends, and the look then begins again
            const int taken = build->from[part] == build->at;
            build->at = taken ? build->to[part] : build->at;
            part = taken ? 0u : (part + 1u);
        }
        if (build->at >= build->length)
        {
            break;
        }
        line = statement_line(build->text, build->length, build->at);
        if ((line.length != 0u) && (line.text[0] != ';'))
        {
            break;
        }
        build->at = line.next;
        line.length = 0u;
    }
    build->line = line.at;
    return line;
}

// The first word of the line `line` with no quotes, and 1 in `quoted` for one that has them
static StatementWord build_first(StatementLine line, int *quoted)
{
    *quoted = (line.length != 0u) && (line.text[0] == '"');
    const unsigned int from = *quoted ? 1u : 0u;
    // the span lies inside the line
    const unsigned int length = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = line.text + from,
                                                         .cap = line.length - from, .other = *quoted ? "\"" : " \t");
    return (StatementWord){line.text + from, length};
}

// The statement of the next line into `statement`. The answer is REDDO2D_READ, a refusal of the split, or
// REDDO2D_MARKUP at the end of the text
static unsigned int build_statement(JsonBuild *build, JsonStatement *statement)
{
    const StatementLine line = build_line(build);
    statement->count = 0u;
    statement->line = line.at;
    statement->used = 0u;
    statement->heads_count = 0u;
    statement->body = 0;
    if (line.length == 0u)
    {
        return REDDO2D_MARKUP;
    }
    build->at = line.next;
    const unsigned int answer = statement_words_split(line.text, line.length, statement->words, &statement->count);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    const StatementWord last = statement->words[statement->count - 1u];
    statement->body = (statement->count > 1u) && json_word_is(last, JSON_BODY) && (last.text[-1] != '"');
    statement->count -= statement->body ? 1u : 0u;
    return REDDO2D_READ;
}

// Whether the next line is the `end` of a body, and the step past it
static int build_ends(JsonBuild *build)
{
    const StatementLine line = build_line(build);
    int quoted = 0;
    const StatementWord first = (line.length != 0u) ? build_first(line, &quoted) : (StatementWord){"", 0u};
    const int ends = !quoted && (line.length != 0u) && json_word_is(first, JSON_END);
    build->at = ends ? line.next : build->at;
    return ends;
}

// the value `word` as a node with the name `key`
static void build_value(JsonBuild *build, StatementWord key, JsonWord word)
{
    const unsigned int node = json_node_put(build->tree, word.kind, key, word.text);
    json_node_ended(build->tree, node, 0u);
}

// The rows of numbers up to the `end` of their body as a node of the kind `kind`. The answer is REDDO2D_READ, or a
// refusal
static unsigned int build_rows(JsonBuild *build, StatementWord key, unsigned int kind)
{
    const unsigned int from = build->at;
    unsigned int last = from;
    int open = 1;
    while (open)
    {
        const StatementLine line = build_line(build);
        int quoted = 0;
        open = (line.length != 0u) && !json_word_is(build_first(line, &quoted), JSON_END);
        const int numbers = open && (EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = line.text, .cap = line.length,
                                                .other = JSON_NUMBER_BYTES JSON_BETWEEN) == line.length);
        if (open && !numbers)
        {
            return REDDO2D_NUMBER;
        }
        build->at = open ? line.next : build->at;
        last = open ? line.next : last;
    }
    (void)json_node_put(build->tree, kind, key, (StatementWord){build->text + from, last - from});
    return build_ends(build) ? REDDO2D_READ : REDDO2D_MARKUP;
}

// the pairs of a name and a value of `statement` from the word `from` on as nodes, with their count added to `count`:
// the answer
static unsigned int build_pairs(JsonBuild *build, const JsonStatement *statement, unsigned int from,
                                unsigned int *count)
{
    if (((statement->count - from) % 2u) != 0u)
    {
        return REDDO2D_WORD_COUNT;
    }
    for (unsigned int at = from; at < statement->count; at += 2u)
    {
        build_value(build, statement->words[at], json_word_read(statement->words[at + 1u]));
        *count += 1u;
    }
    return REDDO2D_READ;
}

static unsigned int build_ruled(JsonBuild *build, JsonStatement *statement, const Reddo2dRuleRecord *record,
                                StatementWord key, unsigned int depth);

// the record of the name `name`, EMBED_NULL for none
static const Reddo2dRuleRecord *build_record(const JsonBuild *build, StatementWord name)
{
    const Reddo2dRuleRecord *found = EMBED_NULL;
    for (unsigned int at = 0u; (found == EMBED_NULL) && (at < build->rules->records_count); at += 1u)
    {
        found = json_word_is(name, build->rules->records[at].name) ? &build->rules->records[at] : EMBED_NULL;
    }
    return found;
}

// The thing with no record that `statement` has, with the name `key`: a value, a list, an object, or rows of numbers.
// The answer is REDDO2D_READ, or a refusal
static unsigned int build_plain(JsonBuild *build, const JsonStatement *statement, StatementWord key, unsigned int depth)
{
    static const StatementWord s_none = {"", 0u};
    const StatementWord kind = (statement->count > 1u) ? statement->words[1] : s_none;
    const int quoted = (statement->count > 1u) && (kind.text[-1] == '"');
    if (depth == JSON_DEPTH)
    {
        return REDDO2D_RANGE;
    }
    if (statement->body && (statement->count == 1u))
    {
        return build_rows(build, key, JSON_NUMBERS);
    }
    const int object = !quoted && json_word_is(kind, JSON_WORD_OBJECT) && (statement->body || (statement->count > 2u));
    const int list = !quoted && json_word_is(kind, JSON_WORD_LIST) && statement->body;
    if (!object && !list)
    {
        if ((statement->count != 2u) || statement->body)
        {
            return REDDO2D_WORD_COUNT;
        }
        build_value(build, key, json_word_read(kind));
        return REDDO2D_READ;
    }
    const unsigned int node = json_node_put(build->tree, object ? JSON_OBJECT : JSON_LIST, key, s_none);
    unsigned int count = 0u;
    unsigned int answer = build_pairs(build, statement, 2u, &count);
    while ((answer == REDDO2D_READ) && statement->body && !build_ends(build))
    {
        JsonStatement inside;
        answer = build_statement(build, &inside);
        if (answer != REDDO2D_READ)
        {
            break;
        }
        const int own = inside.words[0].text[-1] != '"';
        const int set = own && json_word_is(inside.words[0], JSON_SET);
        const int item = own && json_word_is(inside.words[0], JSON_ITEM);
        if (object && set)
        {
            answer = build_pairs(build, &inside, 1u, &count);
            continue;
        }
        if (list && own && !item)
        {
            // an item of a list can go by its record
            const Reddo2dRuleRecord *const record = build_record(build, inside.words[0]);
            answer = (record != EMBED_NULL) ? build_ruled(build, &inside, record, s_none, depth + 1u) : REDDO2D_UNKNOWN;
            count += 1u;
            continue;
        }
        // a list has items alone, and an object has none
        answer =
            (item == list) ? build_plain(build, &inside, list ? s_none : inside.words[0], depth + 1u) : REDDO2D_UNKNOWN;
        count += 1u;
    }
    json_node_ended(build->tree, node, count);
    return answer;
}

// The value of the key `key` of `statement` into `word`: 1, or 0 for a statement with no such key
static int build_key(JsonStatement *statement, const char *key, StatementWord *word)
{
    for (unsigned int at = 1u; (at + 1u) < statement->count; at += 2u)
    {
        if (json_word_is(statement->words[at], key))
        {
            *word = statement->words[at + 1u];
            statement->used += 1u;
            return 1;
        }
    }
    return 0;
}

// The record of the next statement where it is an item of the list `rule`, EMBED_NULL for another statement
static const Reddo2dRuleRecord *build_item(JsonBuild *build, const Reddo2dRule *rule)
{
    const StatementLine line = build_line(build);
    int quoted = 0;
    const StatementWord first = (line.length != 0u) ? build_first(line, &quoted) : (StatementWord){"", 0u};
    if ((line.length == 0u) || quoted)
    {
        return EMBED_NULL;
    }
    const Reddo2dRuleRecord *const named = json_record_named(build->rules, rule->other);
    if (named != EMBED_NULL)
    {
        return json_word_is(first, named->name) ? named : EMBED_NULL;
    }
    for (unsigned int at = 0u; at < build->rules->records_count; at += 1u)
    {
        const Reddo2dRuleRecord *const record = &build->rules->records[at];
        if (json_word_is(first, record->name) && (record->at[0] != '\0') &&
            EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = record->other, .other = rule->member,
                       .cap = REDDO2D_RULE_BYTES))
        {
            return record;
        }
    }
    return EMBED_NULL;
}

// Whether the next statement of the body has the name `name`
static int build_next_is(JsonBuild *build, const char *name)
{
    const StatementLine line = build_line(build);
    int quoted = 0;
    return (line.length != 0u) && json_word_is(build_first(line, &quoted), name) &&
           !(quoted ? 0 : json_word_is(build_first(line, &quoted), JSON_END));
}

// The place of the first statement of each kind of the body that the build is in, into `statement`
static void build_heads(JsonBuild *build, JsonStatement *statement)
{
    StatementWord words[JSON_HEADS] = {{EMBED_NULL, 0u}};
    const unsigned int start = build->at;
    unsigned int depth = 1u;
    while (depth != 0u)
    {
        StatementLine line = build_line(build);
        const unsigned int place = build->at;
        if (line.length == 0u)
        {
            break;
        }
        int quoted = 0;
        const StatementWord first = build_first(line, &quoted);
        const int body = (line.length > 1u) && (line.text[line.length - 1u] == ':') &&
                         ((line.text[line.length - 2u] == ' ') || (line.text[line.length - 2u] == '\t'));
        const int ends = !quoted && !body && json_word_is(first, JSON_END);
        int known = (depth != 1u) || ends || (statement->heads_count == JSON_HEADS);
        for (unsigned int at = 0u; !known && (at < statement->heads_count); at += 1u)
        {
            known = (words[at].length == first.length) && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = words[at].text,
                                                                      .other = first.text, .bytes = first.length) == 0);
        }
        if (!known)
        {
            words[statement->heads_count] = first;
            statement->heads[statement->heads_count] = place;
            statement->heads_count += 1u;
        }
        depth = depth + (body ? 1u : 0u) - (ends ? 1u : 0u);
        build->at = line.next;
    }
    build->at = start;
}

// whether the next statement of the body is one of the member `rule`
static int build_matches(JsonBuild *build, const Reddo2dRule *rule)
{
    const Reddo2dRuleRecord *const record =
        (rule->kind == REDDO2D_JSON_OBJECT) ? json_record_named(build->rules, rule->other) : EMBED_NULL;
    return ((rule->kind == REDDO2D_JSON_LIST) && (build_item(build, rule) != EMBED_NULL)) ||
           ((record != EMBED_NULL) && build_next_is(build, record->name)) || build_next_is(build, rule->key);
}

static unsigned int build_body(JsonBuild *build, const Reddo2dRule *rule, unsigned int depth, int *found);

// The member `rule` from the body of `statement`, whose next statement can be one of another member. The answer is that
// of build_body, or REDDO2D_RANGE for a body with too many members out of their order
static unsigned int build_sought(JsonBuild *build, const JsonStatement *statement, const Reddo2dRule *rule,
                                 unsigned int depth, int *found)
{
    const unsigned int start = build->at;
    const unsigned int line = build->line;
    if (build_matches(build, rule))
    {
        return build_body(build, rule, depth, found);
    }
    // the place of the build can move over a part, and it goes back to its start for the next member
    for (unsigned int at = 0u; at < statement->heads_count; at += 1u)
    {
        build->at = statement->heads[at];
        int taken = build->at < start;
        for (unsigned int part = 0u; part < build->parts; part += 1u)
        {
            taken = taken || ((build->at >= build->from[part]) && (build->at < build->to[part]));
        }
        if (taken || !build_matches(build, rule))
        {
            continue;
        }
        if (build->parts == JSON_PARTS)
        {
            return REDDO2D_RANGE;
        }
        const unsigned int from = statement->heads[at];
        const unsigned int answer = build_body(build, rule, depth, found);
        if (answer != REDDO2D_READ)
        {
            return answer;
        }
        build->from[build->parts] = from;
        build->to[build->parts] = build->at;
        build->parts += 1u;
        break;
    }
    build->at = start;
    build->line = line;
    return REDDO2D_READ;
}

// The member `rule` from the body that the build is in. The answer is REDDO2D_READ with 1 in `found`, or a refusal. A
// body with no statement for it gives 0
static unsigned int build_body(JsonBuild *build, const Reddo2dRule *rule, unsigned int depth, int *found)
{
    const StatementWord key = build_word(rule->member);
    const StatementWord none = {"", 0u};
    const Reddo2dRuleRecord *item = (rule->kind == REDDO2D_JSON_LIST) ? build_item(build, rule) : EMBED_NULL;
    JsonStatement inside;
    unsigned int answer = REDDO2D_READ;
    if (item != EMBED_NULL)
    {
        const unsigned int node = json_node_put(build->tree, JSON_LIST, key, none);
        unsigned int count = 0u;
        while ((answer == REDDO2D_READ) && (item != EMBED_NULL))
        {
            answer = build_statement(build, &inside);
            answer = (answer == REDDO2D_READ) ? build_ruled(build, &inside, item, none, depth + 1u) : answer;
            count += 1u;
            item = (answer == REDDO2D_READ) ? build_item(build, rule) : EMBED_NULL;
        }
        json_node_ended(build->tree, node, count);
        *found = 1;
        return answer;
    }
    const Reddo2dRuleRecord *const record =
        (rule->kind == REDDO2D_JSON_OBJECT) ? json_record_named(build->rules, rule->other) : EMBED_NULL;
    const int ruled = (record != EMBED_NULL) && build_next_is(build, record->name);
    if (!ruled && !build_next_is(build, rule->key))
    {
        return REDDO2D_READ;
    }
    *found = 1;
    answer = build_statement(build, &inside);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    if (ruled)
    {
        return build_ruled(build, &inside, record, key, depth + 1u);
    }
    const int rows = inside.body && (inside.count == 1u);
    return (rows && (rule->kind == REDDO2D_JSON_PACKED)) ? build_rows(build, key, JSON_PACKED)
                                                         : build_plain(build, &inside, key, depth + 1u);
}

// The object that the word `word` names, with its name and its path by the member `rule`. `kind` is the kind of the
// name
static void build_reference(JsonBuild *build, const Reddo2dRule *rule, StatementWord word, unsigned int kind)
{
    static const StatementWord s_name = {"name", 4u};
    static const StatementWord s_path = {"path", 4u};
    const StatementWord none = {"", 0u};
    const int folder = rule->kind == REDDO2D_JSON_FOLDER;
    const unsigned int node = json_node_put(build->tree, JSON_OBJECT, build_word(rule->member), none);
    (void)json_node_put(build->tree, folder ? JSON_BASE : kind, s_name, folder ? none : word);
    (void)json_node_put(build->tree, folder ? JSON_STRING : JSON_TEMPLATE, s_path,
                        folder ? word : build_word(rule->from));
    json_node_ended(build->tree, node, 2u);
}

// The value of the member `rule` of the record `record` that the text leaves out. The answer is REDDO2D_READ, or
// REDDO2D_WORD_COUNT for a member with no default
static unsigned int build_default(JsonBuild *build, JsonStatement *statement, const Reddo2dRuleRecord *record,
                                  const Reddo2dRule *rule)
{
    const StatementWord key = build_word(rule->member);
    if (rule->mapped != 0u)
    {
        // the value of another member, whose key counts it. That member can have its default too
        const Reddo2dRule *const from = json_member(build->rules, record, build_word(rule->from));
        StatementWord other = {"", 0u};
        const unsigned int used = statement->used;
        const int given = (from != EMBED_NULL) && build_key(statement, from->key, &other);
        statement->used = used;
        if (given)
        {
            build_value(build, key, json_word_read(other));
            return REDDO2D_READ;
        }
        if ((from == EMBED_NULL) || (from->defaulted == 0u))
        {
            // the members of the body are behind the build
            build->line = statement->line;
            return REDDO2D_WORD_COUNT;
        }
        const JsonWord same = json_word_default(from);
        build_value(build, key, (JsonWord){(same.kind == JSON_STRING) ? JSON_TEMPLATE : same.kind, same.text});
        return REDDO2D_READ;
    }
    if (rule->defaulted == 0u)
    {
        build->line = statement->line;
        return REDDO2D_WORD_COUNT;
    }
    JsonWord word = json_word_default(rule);
    const int made =
        (word.kind == JSON_STRING) && (EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = word.text.text,
                                                  .cap = word.text.length, .other = "*@") != word.text.length);
    const int referred =
        (word.kind == JSON_STRING) && ((rule->kind == REDDO2D_JSON_REFERENCE) || (rule->kind == REDDO2D_JSON_FOLDER));
    if (referred)
    {
        build_reference(build, rule, word.text, made ? JSON_TEMPLATE : JSON_STRING);
        return REDDO2D_READ;
    }
    word.kind = made ? JSON_TEMPLATE : word.kind;
    build_value(build, key, word);
    return REDDO2D_READ;
}

// The members of the record `record` from the keys and the body of `statement`, with their count into `count`. A flat
// member has its own from the same statement. The answer is REDDO2D_READ, or a refusal
static unsigned int build_members(JsonBuild *build, JsonStatement *statement, const Reddo2dRuleRecord *record,
                                  unsigned int depth, unsigned int *count)
{
    unsigned int answer = REDDO2D_READ;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < record->rules); at += 1u)
    {
        const Reddo2dRule *const rule = &build->rules->rules[record->first_rule + at];
        const StatementWord key = build_word(rule->member);
        StatementWord word = {"", 0u};
        if (rule->statement != REDDO2D_RULE_MEMBER)
        {
            continue;
        }
        *count += 1u;
        // a flat member has no key, and one of its own members can have its name
        if ((rule->kind != REDDO2D_JSON_FLAT) && build_key(statement, rule->key, &word))
        {
            const JsonWord value = json_word_read(word);
            const int referred = (value.kind == JSON_STRING) &&
                                 ((rule->kind == REDDO2D_JSON_REFERENCE) || (rule->kind == REDDO2D_JSON_FOLDER));
            if (referred)
            {
                build_reference(build, rule, word, JSON_STRING);
            }
            else
            {
                build_value(build, key, value);
            }
            continue;
        }
        int found = 0;
        answer = statement->body ? build_sought(build, statement, rule, depth, &found) : answer;
        if (found || (answer != REDDO2D_READ))
        {
            continue;
        }
        const Reddo2dRuleRecord *const flat =
            (rule->kind == REDDO2D_JSON_FLAT) ? json_record_named(build->rules, rule->other) : EMBED_NULL;
        if (flat != EMBED_NULL)
        {
            const unsigned int node = json_node_put(build->tree, JSON_OBJECT, key, word);
            unsigned int inside = 0u;
            answer = (depth < JSON_DEPTH) ? build_members(build, statement, flat, depth + 1u, &inside) : REDDO2D_RANGE;
            json_node_ended(build->tree, node, inside);
            continue;
        }
        // a member that can be away is away here
        *count -= (rule->given != 0u) ? 1u : 0u;
        answer = (rule->given != 0u) ? REDDO2D_READ : build_default(build, statement, record, rule);
    }
    return answer;
}

// The member of the record `record` whose key in the text is `key`, EMBED_NULL for none. The members of a flat object
// have their keys in the record that holds it, and that object goes into `flat`
static const Reddo2dRule *build_keyed(const JsonBuild *build, const Reddo2dRuleRecord *record, StatementWord key,
                                      const Reddo2dRule **flat)
{
    const Reddo2dRule *found = EMBED_NULL;
    for (unsigned int at = 0u; (found == EMBED_NULL) && (at < record->rules); at += 1u)
    {
        const Reddo2dRule *const rule = &build->rules->rules[record->first_rule + at];
        const int member = rule->statement == REDDO2D_RULE_MEMBER;
        found = (member && json_word_is(key, rule->key)) ? rule : EMBED_NULL;
        const Reddo2dRuleRecord *const inside = (member && (found == EMBED_NULL) && (rule->kind == REDDO2D_JSON_FLAT))
                                                    ? json_record_named(build->rules, rule->other)
                                                    : EMBED_NULL;
        *flat = EMBED_NULL;
        for (unsigned int own = 0u; (inside != EMBED_NULL) && (found == EMBED_NULL) && (own < inside->rules); own += 1u)
        {
            const Reddo2dRule *const other = &build->rules->rules[inside->first_rule + own];
            const int is = (other->statement == REDDO2D_RULE_MEMBER) && json_word_is(key, other->key);
            found = is ? other : EMBED_NULL;
            *flat = is ? rule : EMBED_NULL;
        }
    }
    return found;
}

// The keys of `statement` from the word `from` on as members of the record `record`, in the order of the text. The keys
// of one flat object that follow each other are one object. `count` takes the count of the members. The answer is
// REDDO2D_READ, or a refusal
static unsigned int build_ordered_keys(JsonBuild *build, const JsonStatement *statement, unsigned int from,
                                       const Reddo2dRuleRecord *record, unsigned int *count)
{
    static const StatementWord s_none = {"", 0u};
    const Reddo2dRule *open = EMBED_NULL;
    unsigned int node = 0u;
    unsigned int inside = 0u;
    if (((statement->count - from) % 2u) != 0u)
    {
        return REDDO2D_WORD_COUNT;
    }
    for (unsigned int at = from; at < statement->count; at += 2u)
    {
        const Reddo2dRule *flat = EMBED_NULL;
        const Reddo2dRule *const rule = build_keyed(build, record, statement->words[at], &flat);
        if (rule == EMBED_NULL)
        {
            return REDDO2D_UNKNOWN;
        }
        if ((open != EMBED_NULL) && (open != flat))
        {
            json_node_ended(build->tree, node, inside);
        }
        if ((flat != EMBED_NULL) && (open != flat))
        {
            node = json_node_put(build->tree, JSON_OBJECT, build_word(flat->member), s_none);
            inside = 0u;
            *count += 1u;
        }
        open = flat;
        build_value(build, build_word(rule->member), json_word_read(statement->words[at + 1u]));
        inside += 1u;
        *count += (flat == EMBED_NULL) ? 1u : 0u;
    }
    if (open != EMBED_NULL)
    {
        json_node_ended(build->tree, node, inside);
    }
    return REDDO2D_READ;
}

// The member of the record `record` whose items or whose object have the record `name`, EMBED_NULL for none. The items
// of a list that names no record have a type, and the record of that type names the list
static const Reddo2dRule *build_holder(const JsonBuild *build, const Reddo2dRuleRecord *record, StatementWord name)
{
    const Reddo2dRuleRecord *const own = build_record(build, name);
    const Reddo2dRule *found = EMBED_NULL;
    for (unsigned int at = 0u; (found == EMBED_NULL) && (at < record->rules); at += 1u)
    {
        const Reddo2dRule *const rule = &build->rules->rules[record->first_rule + at];
        const int held = (rule->statement == REDDO2D_RULE_MEMBER) &&
                         ((rule->kind == REDDO2D_JSON_LIST) || (rule->kind == REDDO2D_JSON_OBJECT));
        const int typed = held && (rule->kind == REDDO2D_JSON_LIST) && (rule->other[0] == '\0') &&
                          (own != EMBED_NULL) && json_word_is(build_word(rule->member), own->other);
        found = (typed || (held && json_word_is(name, rule->other))) ? rule : EMBED_NULL;
    }
    return found;
}

static unsigned int build_ordered(JsonBuild *build, const JsonStatement *statement, unsigned int from,
                                  const Reddo2dRuleRecord *record, StatementWord key, unsigned int depth);

// The items of the member `holder` with the record `own`, each with its name in quotes after that of the record.
// `inside` is the statement of the first one. The answer is REDDO2D_READ, or a refusal
static unsigned int build_named(JsonBuild *build, JsonStatement *inside, const Reddo2dRule *holder,
                                const Reddo2dRuleRecord *own, unsigned int depth)
{
    static const StatementWord s_none = {"", 0u};
    const unsigned int node = json_node_put(build->tree, JSON_OBJECT, build_word(holder->member), s_none);
    unsigned int items = 0u;
    unsigned int answer = (depth < JSON_DEPTH) ? REDDO2D_READ : REDDO2D_RANGE;
    int more = answer == REDDO2D_READ;
    while (more)
    {
        const int named = (inside->count > 1u) && (inside->words[1].text[-1] == '"');
        answer = named ? build_ordered(build, inside, 2u, own, inside->words[1], depth) : REDDO2D_WORD_COUNT;
        items += 1u;
        more = (answer == REDDO2D_READ) && build_next_is(build, own->name);
        answer = more ? build_statement(build, inside) : answer;
        more = more && (answer == REDDO2D_READ);
    }
    json_node_ended(build->tree, node, items);
    return answer;
}

// The next statement of the body of the record `record` as its next member, with the count of the members in `count`.
// The answer is REDDO2D_READ, or a refusal
static unsigned int build_ordered_next(JsonBuild *build, const Reddo2dRuleRecord *record, unsigned int depth,
                                       unsigned int *count)
{
    static const StatementWord s_none = {"", 0u};
    JsonStatement inside;
    unsigned int answer = build_statement(build, &inside);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    const StatementWord name = inside.words[0];
    if ((name.text[-1] != '"') && json_word_is(name, JSON_SET))
    {
        return build_ordered_keys(build, &inside, 1u, record, count);
    }
    *count += 1u;
    // a statement of a record has its name and then pairs, and one with no record has a word after its name
    const int odd = (inside.count % 2u) != 0u;
    const Reddo2dRule *const held = build_holder(build, record, name);
    if (!odd && json_named(build->rules, held) && (inside.words[1].text[-1] == '"'))
    {
        return build_named(build, &inside, held, build_record(build, name), depth + 1u);
    }
    const Reddo2dRule *const holder = odd ? held : EMBED_NULL;
    if (holder == EMBED_NULL)
    {
        const Reddo2dRule *flat = EMBED_NULL;
        const Reddo2dRule *const rule = build_keyed(build, record, name, &flat);
        return ((rule != EMBED_NULL) && (flat == EMBED_NULL))
                   ? build_plain(build, &inside, build_word(rule->member), depth + 1u)
                   : REDDO2D_UNKNOWN;
    }
    const Reddo2dRuleRecord *own = build_record(build, name);
    if (holder->kind == REDDO2D_JSON_OBJECT)
    {
        return build_ruled(build, &inside, own, build_word(holder->member), depth + 1u);
    }
    const unsigned int node = json_node_put(build->tree, JSON_LIST, build_word(holder->member), s_none);
    unsigned int items = 1u;
    answer = build_ruled(build, &inside, own, s_none, depth + 1u);
    own = (answer == REDDO2D_READ) ? build_item(build, holder) : EMBED_NULL;
    while (own != EMBED_NULL)
    {
        answer = build_statement(build, &inside);
        answer = (answer == REDDO2D_READ) ? build_ruled(build, &inside, own, s_none, depth + 1u) : answer;
        items += 1u;
        own = (answer == REDDO2D_READ) ? build_item(build, holder) : EMBED_NULL;
    }
    json_node_ended(build->tree, node, items);
    return answer;
}

// The object of the record `record` from `statement`, whose members stay in the order of the text, with the name `key`.
// Its keys begin at the word `from`. The answer is REDDO2D_READ, or a refusal
static unsigned int build_ordered(JsonBuild *build, const JsonStatement *statement, unsigned int from,
                                  const Reddo2dRuleRecord *record, StatementWord key, unsigned int depth)
{
    static const StatementWord s_none = {"", 0u};
    const unsigned int node = json_node_put(build->tree, JSON_OBJECT, key, s_none);
    unsigned int count = 0u;
    unsigned int answer = build_ordered_keys(build, statement, from, record, &count);
    while ((answer == REDDO2D_READ) && statement->body && !build_ends(build))
    {
        answer = build_ordered_next(build, record, depth, &count);
    }
    json_node_ended(build->tree, node, count);
    return answer;
}

// The object of the record `record` from `statement`, with the name `key`. The answer is REDDO2D_READ, or a refusal. A
// key or a statement of the body that no member takes is one
static unsigned int build_ruled(JsonBuild *build, JsonStatement *statement, const Reddo2dRuleRecord *record,
                                StatementWord key, unsigned int depth)
{
    const StatementWord none = {"", 0u};
    const unsigned int line = build->line;
    if (((statement->count % 2u) == 0u) || (depth == JSON_DEPTH))
    {
        // an object of the record can be in the text with no record too
        const int plain = (statement->count > 1u) && json_word_is(statement->words[1], JSON_WORD_OBJECT);
        return plain ? build_plain(build, statement, key, depth)
                     : ((depth == JSON_DEPTH) ? REDDO2D_RANGE : REDDO2D_WORD_COUNT);
    }
    if (json_ordered(build->rules))
    {
        return build_ordered(build, statement, 1u, record, key, depth);
    }
    const unsigned int node = json_node_put(build->tree, JSON_OBJECT, key, none);
    unsigned int count = 0u;
    const unsigned int parts = build->parts;
    if (statement->body)
    {
        build_heads(build, statement);
    }
    unsigned int answer = build_members(build, statement, record, depth, &count);
    json_node_ended(build->tree, node, count);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    if (statement->used != ((statement->count - 1u) / 2u))
    {
        build->line = line;
        return REDDO2D_UNKNOWN;
    }
    const int ends = !statement->body || build_ends(build);
    // the parts of this body are behind the build
    build->parts = parts;
    return ends ? REDDO2D_READ : ((build->at < build->length) ? REDDO2D_UNKNOWN : REDDO2D_MARKUP);
}

// The whole text of `args` from its root on into the tree of `build`. What the root is goes into `root_out`. The answer
// is REDDO2D_READ, or a refusal
static unsigned int build_text(JsonBuild *build, const Reddo2dJsonTextCfg *args)
{
    JsonStatement statement;
    const StatementWord none = {"", 0u};
    unsigned int answer = build_statement(build, &statement);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    char name[REDDO2D_RULE_BYTES];
    VerbaLinea line = mmgr_line_over(name, EMBED_SIZEOF(name));
    (void)mmgr_line_put_n(&line, statement.words[0].text, statement.words[0].length);
    const int whole = mmgr_line_finish(&line) != 0u;
    const Reddo2dRuleRecord *const record = whole ? json_record_named(build->rules, name) : EMBED_NULL;
    *args->root_out = json_text_root(whole ? name : "");
    StatementWord title = {"", 0u};
    // the keys of a statement with no record come after the word `object`
    int titled = 0;
    for (unsigned int at = 2u - (statement.count % 2u); (at + 1u) < statement.count; at += 2u)
    {
        const int is = json_word_is(statement.words[at], "name");
        title = is ? statement.words[at + 1u] : title;
        titled = titled || is;
    }
    build->tree->root_name = titled ? title : none;
    if ((record == EMBED_NULL) && !json_word_is(statement.words[0], "asset"))
    {
        return REDDO2D_NO_HEAD;
    }
    // the lines after the root are no part of the file
    return (record != EMBED_NULL) ? build_ruled(build, &statement, record, none, 0u)
                                  : build_plain(build, &statement, none, 0u);
}

// The first statement of the text: the name of its ruleset into `name`, and the numbers of its form into `form`. The
// answer is REDDO2D_READ, or a refusal
static unsigned int export_head(JsonBuild *build, const Reddo2dJsonTextCfg *args, char *name, JsonForm *form)
{
    static const StatementKey s_keys[] = {{"variant", 0u, STATEMENT_NUMBER, 0u},
                                          {"lead", 1u, STATEMENT_NUMBER, 0u},
                                          {"tail", 2u, STATEMENT_NUMBER, 0u},
                                          {"mark", 3u, STATEMENT_NUMBER, 0u},
                                          {"crlf", 4u, STATEMENT_NUMBER, 0u}};
    JsonStatement statement;
    if ((build_statement(build, &statement) != REDDO2D_READ) || (statement.count < 2u) || statement.body ||
        !json_word_is(statement.words[0], JSON_FORMAT))
    {
        return REDDO2D_NO_HEAD;
    }
    int known = 0;
    for (unsigned int at = 0u; at < JSON_RULESETS; at += 1u)
    {
        const char *const other = json_text_ruleset(args->program, at);
        known = known || ((other != EMBED_NULL) && json_word_is(statement.words[1], other));
    }
    VerbaLinea line = mmgr_line_over(name, REDDO2D_RULE_BYTES);
    (void)mmgr_line_put_n(&line, statement.words[1].text, statement.words[1].length);
    if (!known || (mmgr_line_finish(&line) == 0u))
    {
        return REDDO2D_NO_HEAD;
    }
    double values[5] = {0.0};
    unsigned int given = 0u;
    const StatementRecord record = statement_record(STATEMENT_KEYS(s_keys), values, &given);
    const unsigned int answer =
        statement_keys_read(args->text, EMBED_NULL, statement.words + 2u, statement.count - 2u, &record);
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < 5u); at += 1u)
    {
        if ((values[at] < 0.0) || (values[at] > 255.0))
        {
            return REDDO2D_RANGE;
        }
    }
    // the comparisons above hold each number
    form->variant = (unsigned int)values[0];
    form->lead = (unsigned int)values[1];
    form->tail = (unsigned int)values[2];
    form->mark = (unsigned int)values[3];
    form->crlf = (unsigned int)values[4];
    return answer;
}

// The text of `build` after its head as the tree `tree`, whose cell the caller gives back. The answer is REDDO2D_READ,
// or a refusal
static unsigned int build_tree(JsonBuild *build, const Reddo2dJsonTextCfg *args, JsonTree *tree)
{
    EMBED_CALL(memor.set, MemoriaCfg, .dst = tree, .val = 0, .bytes = EMBED_SIZEOF(*tree));
    tree->entities = 1;
    build->tree = tree;
    const unsigned int from = build->at;
    unsigned int answer = build_text(build, args);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    // the nodes of a text below REDDO2D_FILE_BYTES fit a size
    tree->nodes = (JsonNode *)g_platform_guard->temporary_buf_alloc((embed_word)tree->count * EMBED_SIZEOF(JsonNode),
                                                                    args->owner);
    if (tree->nodes == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    tree->room = tree->count;
    tree->count = 0u;
    build->at = from;
    answer = build_text(build, args);
    if (answer == REDDO2D_READ)
    {
        json_tree_ruled(tree, build->rules);
    }
    return answer;
}

void json_text_built_ended(JsonBuilt *built, const CellOwner *owner)
{
    if (built->tree.nodes != EMBED_NULL)
    {
        g_platform_guard->buf_release(built->tree.nodes, owner);
    }
    if (built->rules_cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(built->rules_cell, owner);
    }
}

unsigned int json_text_built(const Reddo2dJsonTextCfg *args, JsonBuilt *built)
{
    EMBED_CALL(memor.set, MemoriaCfg, .dst = built, .val = 0, .bytes = EMBED_SIZEOF(*built));
    JsonBuild build = {.text = args->text, .length = args->length, .rules = &built->rules};
    char name[REDDO2D_RULE_BYTES];
    built->form.owner = args->owner;
    built->form.rules = &built->rules;
    unsigned int answer = export_head(&build, args, name, &built->form);
    if (answer == REDDO2D_READ)
    {
        unsigned int line = 0u;
        answer = EMBED_CALL(reddo2d_rules.bundled, Reddo2dRulesCfg, .name = name, .rules = &built->rules,
                            .owner = args->owner, .cell_out = &built->rules_cell, .line_out = &line);
    }
    // the lines for the blanks of the file come before its root
    const unsigned int first = build.at;
    int blanks = answer == REDDO2D_READ;
    while (blanks)
    {
        const StatementLine line = build_line(&build);
        blanks = (line.length != 0u) &&
                 (statement_begins(line, JSON_BLANK) || statement_begins(line, map_word_at(MAP_WORD_INDENT)));
        build.at = blanks ? line.next : build.at;
    }
    built->blanks = (StatementWord){args->text + first, build.at - first};
    answer = (answer == REDDO2D_READ) ? build_tree(&build, args, &built->tree) : answer;
    const Reddo2dXml text = {.text = args->text, .length = args->length};
    *args->line_out = (answer != REDDO2D_READ)
                          ? EMBED_CALL(reddo2d_xml.line, Reddo2dXmlCfg, .xml_read = &text, .at = build.line)
                          : 0u;
    if (answer != REDDO2D_READ)
    {
        json_text_built_ended(built, args->owner);
    }
    else
    {
        map_past_noted(&(Reddo2dMapTextCfg){.text = args->text, .length = args->length, .notes_out = args->notes_out});
    }
    return answer;
}

unsigned int json_file_put(const JsonForm *form, const JsonTree *tree, StatementWord blanks, PlatformText *out)
{
    if (blanks.length == 0u)
    {
        json_tree_put(form, tree, out, 0ULL);
        return mmgr_line_ok(&out->line) ? REDDO2D_READ : REDDO2D_TOO_LARGE;
    }
    PlatformText made;
    platform_text_begun(&made, REDDO2D_FILE_BYTES, platform_owner_place(form->owner), PLATFORM_TIER_MOVABLE);
    json_tree_put(form, tree, &made, 0ULL);
    const char *const bytes = mmgr_line_ok(&made.line) ? platform_text_bytes(&made) : EMBED_NULL;
    if (bytes != EMBED_NULL)
    {
        // the text is below REDDO2D_FILE_BYTES, its bound
        const StatementWord whole = {bytes, (unsigned int)platform_text_size(&made)};
        if (form->rules->print[REDDO2D_PRINT_SHEET] == JSON_SHEET_PLIST)
        {
            map_blanks_put(blanks, whole, &out->line);
        }
        else
        {
            json_blanks_put(blanks, whole, JSON_MARKS, &out->line);
        }
    }
    platform_text_ended(&made);
    return (bytes == EMBED_NULL) ? REDDO2D_NO_CELL : (mmgr_line_ok(&out->line) ? REDDO2D_READ : REDDO2D_TOO_LARGE);
}

unsigned int reddo2d_json_text_exported(const Reddo2dJsonTextCfg *args)
{
    JsonBuilt built;
    unsigned int answer = json_text_built(args, &built);
    if (answer == REDDO2D_READ)
    {
        PlatformText file;
        platform_text_begun(&file, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
        answer = json_file_put(&built.form, &built.tree, built.blanks, args->keeps ? &file : args->text_out);
        json_text_built_ended(&built, args->owner);
        if (args->keeps && (answer == REDDO2D_READ))
        {
            const char *const bytes = platform_text_bytes(&file);
            // the file is below REDDO2D_FILE_BYTES, its bound
            const StatementWord own = {bytes, (unsigned int)platform_text_size(&file)};
            answer = (bytes != EMBED_NULL) ? json_kept_put(args, own) : REDDO2D_NO_CELL;
        }
        platform_text_ended(&file);
    }
    return answer;
}

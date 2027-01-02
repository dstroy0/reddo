// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// rules.c: the read of a reddo ruleset (rules.h). The first pass counts the lines by their first words. The second pass
// splits each line into words, and the read of the keys of a record takes the keys after them (statement.c). The tables
// of a record are short, and a find walks them as the read of the keys walks its keys
#include "rules.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "statement.h"

// the words of the statements of a rule, and of the kinds of a row, each in the order of its codes (rules.h)
static const char *const s_statements[] = {"row",   "list", "timeline", "nop",  "err",  "skip",   "refuse", "curve",
                                           "field", "flag", "code",     "keys", "hold", "member", "begin",  "end"};
// the words of the kinds and of the layouts of a member of a JSON file, each in the order of its codes
static const char *const s_members[] = {"value", "object", "flat", "list", "rows", "packed", "reference", "folder"};
static const char *const s_layouts[] = {"none", "line", "lines", "column", "rows", "blank", "wide", "real"};
static const char *const s_kinds[] = {
    "number", "truth",     "word",   "text",     "color", "dark",    "bone",   "slot",    "bones",
    "names",  "animation", "switch", "variable", "self",  "object",  "cells",  "percent", "alpha",
    "speed",  "pause",     "turn",   "numbers",  "rgba",  "quote",   "label",  "map",     "common",
    "words",  "pairs",     "item",   "weapon",   "armor", "seconds", "bgm",    "bgs",     "me",
    "se",     "chars",     "faces",  "pictures", "tile",  "plain",   "before", "bound",   "nibbles"};
// the words of the forms of a field and of the tests of a flag, each in the order of its codes
static const char *const s_fields[] = {
    "text",      "string",    "ref",          "count",    "signed",     "byte",   "truth",   "long",    "float",
    "part",      "inverse",   "code",         "joined",   "color",      "dark",   "rgb",     "place",   "places",
    "floats",    "counts",    "counted",      "size",     "vertices",   "record", "records", "curve",   "handles",
    "strings",   "timelines", "nonessential", "typed",    "gathered",   "maps",   "scaled",  "skinned", "own",
    "followers", "sign",      "bare",         "shorts",   "share",      "hull",   "leading", "amount",  "uint8",
    "int16",     "uint16",    "int32",        "uint32",   "fixed32",    "name16", "zero",    "rgba32",  "rgb24",
    "uuid",      "blob32",    "many16",       "many32",   "count32",    "listed", "ranged",  "last32",  "packed8",
    "raw",       "pixels",    "tiles",        "tileset",  "properties", "name0",  "varint",  "varints", "chars",
    "uint8s",    "int16s",    "uint32s",      "commands", "moves"};
static const char *const s_tests[] = {"true", "given",   "nonzero", "other", "weighted",
                                      "code", "stepped", "bezier",  "false", "size"};
// the words of `made` and of `as`, each in the order of its codes
static const char *const s_makes[] = {"none",  "attribute", "image",    "type",       "child",   "items",   "layers",
                                      "shape", "points",    "text",     "properties", "tiles",   "coding",  "chunks",
                                      "left",  "top",       "wide",     "high",       "numbers", "corners", "filled",
                                      "own",   "same",      "numbered", "lines",      "types",   "nibbles"};
static const char *const s_ases[] = {"string", "number", "truth", "color"};
// the words of the forms of a curve, in the order of their codes
static const char *const s_curves[] = {"absolute", "share"};
// the words of `negate`, each at its code less 1
static const char *const s_negates[] = {"true", "odd"};

// the table `table_` and the count of its words
#define RULES_TABLE(table_) {(table_), (unsigned int)(EMBED_SIZEOF(table_) / EMBED_SIZEOF((table_)[0]))}
static const StatementWords s_statement_words = RULES_TABLE(s_statements);
static const StatementWords s_kind_words = RULES_TABLE(s_kinds);
static const StatementWords s_curve_words = RULES_TABLE(s_curves);
static const StatementWords s_field_words = RULES_TABLE(s_fields);
static const StatementWords s_test_words = RULES_TABLE(s_tests);
static const StatementWords s_member_words = RULES_TABLE(s_members);
_Static_assert((EMBED_SIZEOF(s_members) / EMBED_SIZEOF(s_members[0])) == (REDDO2D_JSON_FOLDER + 1u),
               "each kind of a member must have its word");
_Static_assert((EMBED_SIZEOF(s_layouts) / EMBED_SIZEOF(s_layouts[0])) == (REDDO2D_LAYOUT_REAL + 1u),
               "each layout of a member must have its word");
_Static_assert((EMBED_SIZEOF(s_fields) / EMBED_SIZEOF(s_fields[0])) == (REDDO2D_FIELD_MOVES + 1u),
               "each form of a field must have its word");
_Static_assert((EMBED_SIZEOF(s_tests) / EMBED_SIZEOF(s_tests[0])) == (REDDO2D_TEST_SIZE + 1u),
               "each test of a flag must have its word");
static const StatementWords s_negate_words[] = {RULES_TABLE(s_negates)};

// the places of the values of a rule, and the places of its texts
#define RULES_NEGATE 0u
#define RULES_SCALE 1u
#define RULES_CURVES 2u
#define RULES_ALWAYS 3u
#define RULES_GIVEN 4u
#define RULES_WHEN 5u
#define RULES_FIRST 6u
#define RULES_VERTICES 7u
#define RULES_MORE 8u
#define RULES_PART 9u
#define RULES_APART 10u
#define RULES_NONESSENTIAL 11u
#define RULES_POINTED 12u
#define RULES_UNTIL 13u
#define RULES_AWAY 14u
#define RULES_MAPPED 15u
#define RULES_LEAST 16u
#define RULES_MOST 17u
#define RULES_WHOLE 18u
#define RULES_PLACED 19u
#define RULES_VALUES 20u
// a row with no `least` or no `most` has this far limit there
#define RULES_FAR 1.0e300
#define RULES_DEFAULT 0u
#define RULES_FROM 1u
#define RULES_OR 2u
#define RULES_TEXTS 3u

// the keys that follow the words of a row, a list, a timeline and a record
static const StatementKey s_row_keys[] = {{"negate", RULES_NEGATE, STATEMENT_WORD, 0u},
                                          {"default", RULES_DEFAULT, STATEMENT_TEXT, 0u},
                                          {"from", RULES_FROM, STATEMENT_TEXT, 0u},
                                          {"always", RULES_ALWAYS, STATEMENT_TRUTH, 0u},
                                          {"or", RULES_OR, STATEMENT_TEXT, 0u},
                                          {"given", RULES_GIVEN, STATEMENT_TRUTH, 0u},
                                          {"nonessential", RULES_NONESSENTIAL, STATEMENT_TRUTH, 0u},
                                          {"pointed", RULES_POINTED, STATEMENT_NUMBER, 0u},
                                          {"until", RULES_UNTIL, STATEMENT_NUMBER, 0u},
                                          {"away", RULES_AWAY, STATEMENT_NUMBER, 0u},
                                          {"least", RULES_LEAST, STATEMENT_NUMBER, 0u},
                                          {"most", RULES_MOST, STATEMENT_NUMBER, 0u},
                                          {"whole", RULES_WHOLE, STATEMENT_TRUTH, 0u},
                                          {"placed", RULES_PLACED, STATEMENT_TRUTH, 0u}};
static const StatementKey s_list_keys[] = {{"negate", RULES_NEGATE, STATEMENT_WORD, 0u},
                                           {"scale", RULES_SCALE, STATEMENT_NUMBER, 0u},
                                           {"nonessential", RULES_NONESSENTIAL, STATEMENT_TRUTH, 0u},
                                           {"pointed", RULES_POINTED, STATEMENT_NUMBER, 0u}};
static const StatementKey s_timeline_keys[] = {{"curves", RULES_CURVES, STATEMENT_NUMBER, 0u},
                                               {"mapped", RULES_MAPPED, STATEMENT_TRUTH, 0u}};
static const StatementKey s_field_keys[] = {
    {"default", RULES_DEFAULT, STATEMENT_TEXT, 0u}, {"with", RULES_FROM, STATEMENT_TEXT, 0u},
    {"in", RULES_OR, STATEMENT_TEXT, 0u},           {"when", RULES_WHEN, STATEMENT_NUMBER, 0u},
    {"first", RULES_FIRST, STATEMENT_TRUTH, 0u},    {"vertices", RULES_VERTICES, STATEMENT_NUMBER, 0u},
    {"more", RULES_MORE, STATEMENT_NUMBER, 0u},     {"part", RULES_PART, STATEMENT_NUMBER, 0u},
    {"apart", RULES_APART, STATEMENT_TRUTH, 0u},    {"nonessential", RULES_NONESSENTIAL, STATEMENT_TRUTH, 0u}};
static const StatementKey s_flag_keys[] = {{"nonessential", RULES_NONESSENTIAL, STATEMENT_TRUTH, 0u}};
static const StatementKey s_record_keys[] = {{"at", 0u, STATEMENT_TEXT, 0u},    {"type", 1u, STATEMENT_TEXT, 0u},
                                             {"or", 2u, STATEMENT_TEXT, 0u},    {"in", 2u, STATEMENT_TEXT, 0u},
                                             {"print", 1u, STATEMENT_TEXT, 0u}, {"bare", 3u, STATEMENT_TEXT, 0u},
                                             {"lone", 4u, STATEMENT_TEXT, 0u},  {"body", 0u, STATEMENT_TRUTH, 0u}};
// the keys of a member of a JSON file: its texts, its layouts as words of a table, and its truth
#define RULES_MEMBER_KEY 0u
#define RULES_MEMBER_IN 1u
#define RULES_MEMBER_DEFAULT 2u
#define RULES_MEMBER_SAME 3u
#define RULES_MEMBER_COLUMNS 4u
#define RULES_MEMBER_PATH 5u
#define RULES_MEMBER_NAMED 6u
#define RULES_MEMBER_ELSE 7u
#define RULES_MEMBER_UNLESS 8u
#define RULES_MEMBER_TEXTS 9u
#define RULES_MEMBER_PRINT 0u
#define RULES_MEMBER_OTHER 1u
#define RULES_MEMBER_GIVEN 2u
#define RULES_MEMBER_BIT 3u
#define RULES_MEMBER_MADE 4u
#define RULES_MEMBER_AS 5u
#define RULES_MEMBER_WHOLE 6u
#define RULES_MEMBER_VALUES 7u
static const StatementWords s_layout_words[] = {RULES_TABLE(s_layouts), RULES_TABLE(s_makes), RULES_TABLE(s_ases)};
static const StatementKey s_member_keys[] = {
    {"key", RULES_MEMBER_KEY, STATEMENT_TEXT, 0u},         {"in", RULES_MEMBER_IN, STATEMENT_TEXT, 0u},
    {"default", RULES_MEMBER_DEFAULT, STATEMENT_TEXT, 0u}, {"same", RULES_MEMBER_SAME, STATEMENT_TEXT, 0u},
    {"columns", RULES_MEMBER_COLUMNS, STATEMENT_TEXT, 0u}, {"path", RULES_MEMBER_PATH, STATEMENT_TEXT, 0u},
    {"print", RULES_MEMBER_PRINT, STATEMENT_WORD, 0u},     {"other", RULES_MEMBER_OTHER, STATEMENT_WORD, 0u},
    {"given", RULES_MEMBER_GIVEN, STATEMENT_TRUTH, 0u},    {"bit", RULES_MEMBER_BIT, STATEMENT_NUMBER, 0u},
    {"made", RULES_MEMBER_MADE, STATEMENT_WORD, 1u},       {"as", RULES_MEMBER_AS, STATEMENT_WORD, 2u},
    {"named", RULES_MEMBER_NAMED, STATEMENT_TEXT, 0u},     {"else", RULES_MEMBER_ELSE, STATEMENT_TEXT, 0u},
    {"unless", RULES_MEMBER_UNLESS, STATEMENT_TEXT, 0u},   {"whole", RULES_MEMBER_WHOLE, STATEMENT_TRUTH, 0u}};
static const StatementKey s_print_keys[] = {
    {"indent", REDDO2D_PRINT_INDENT, STATEMENT_NUMBER, 0u},   {"tabs", REDDO2D_PRINT_TABS, STATEMENT_NUMBER, 0u},
    {"gap", REDDO2D_PRINT_GAP, STATEMENT_NUMBER, 0u},         {"last", REDDO2D_PRINT_LAST, STATEMENT_NUMBER, 0u},
    {"depth", REDDO2D_PRINT_DEPTH, STATEMENT_NUMBER, 0u},     {"items", REDDO2D_PRINT_ITEMS, STATEMENT_NUMBER, 0u},
    {"numbers", REDDO2D_PRINT_NUMBERS, STATEMENT_NUMBER, 0u}, {"empties", REDDO2D_PRINT_EMPTIES, STATEMENT_NUMBER, 0u},
    {"fit", REDDO2D_PRINT_FIT, STATEMENT_NUMBER, 0u},         {"wide", REDDO2D_PRINT_WIDE, STATEMENT_NUMBER, 0u},
    {"order", REDDO2D_PRINT_ORDER, STATEMENT_NUMBER, 0u},     {"braces", REDDO2D_PRINT_BRACES, STATEMENT_NUMBER, 0u},
    {"sheet", REDDO2D_PRINT_SHEET, STATEMENT_NUMBER, 0u}};
_Static_assert((EMBED_SIZEOF(s_print_keys) / EMBED_SIZEOF(s_print_keys[0])) == REDDO2D_PRINT_VALUES,
               "each number of the print must have its key");

// The form of the statement of a rule: the count of its words before its keys, then its keys with their count
typedef struct
{
    unsigned int words;
    const StatementKey *keys;
    unsigned int keys_count;
} RulesForm;
static const RulesForm s_forms[] = {{4u, STATEMENT_KEYS(s_row_keys)},
                                    {3u, STATEMENT_KEYS(s_list_keys)},
                                    {3u, STATEMENT_KEYS(s_timeline_keys)},
                                    {2u, EMBED_NULL, 0u},
                                    {2u, EMBED_NULL, 0u},
                                    {2u, EMBED_NULL, 0u},
                                    {2u, EMBED_NULL, 0u},
                                    {3u, EMBED_NULL, 0u},
                                    {3u, STATEMENT_KEYS(s_field_keys)},
                                    {4u, STATEMENT_KEYS(s_flag_keys)},
                                    {3u, EMBED_NULL, 0u},
                                    {3u, EMBED_NULL, 0u},
                                    {2u, EMBED_NULL, 0u},
                                    {3u, STATEMENT_KEYS(s_member_keys)},
                                    {1u, EMBED_NULL, 0u},
                                    {1u, EMBED_NULL, 0u}};

// the bytes of a table of `count` records of `size` bytes, aligned to 8
static unsigned long long rules_table_bytes(unsigned long long count, unsigned long long size)
{
    return ((count * size) + 7ULL) & ~7ULL;
}

// whether the terminated words `one` and `other` of a ruleset are the same
static int rules_same(const char *one, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = one, .other = other, .cap = REDDO2D_RULE_BYTES) ? 1 : 0;
}

// The word `word` into `out` of REDDO2D_RULE_BYTES, 0 after its end: REDDO2D_READ, or REDDO2D_TEXT_LONG
static unsigned int rules_word_set(char *out, StatementWord word)
{
    if (word.length >= REDDO2D_RULE_BYTES)
    {
        return REDDO2D_TEXT_LONG;
    }
    EMBED_CALL(memor.set, MemoriaCfg, .dst = out, .val = 0, .bytes = REDDO2D_RULE_BYTES);
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = out, .src = word.text, .bytes = word.length);
    return REDDO2D_READ;
}

unsigned int reddo2d_rules_counted(const Reddo2dRulesCfg *args)
{
    Reddo2dRules *const rules = args->rules;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = rules, .val = 0, .bytes = EMBED_SIZEOF(*rules));
    if (args->length > REDDO2D_FILE_BYTES)
    {
        return REDDO2D_TOO_LARGE;
    }
    if (EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = args->text, .cap = args->length) != args->length)
    {
        return REDDO2D_NOT_TEXT;
    }
    unsigned int at = 0u;
    while (at < args->length)
    {
        const StatementLine line = statement_line(args->text, args->length, at);
        rules->records_room += statement_begins(line, "record") ? 1u : 0u;
        // a line with blanks before it can be one of a block
        rules->rules_room += (line.text != (args->text + line.at)) ? 1u : 0u;
        for (unsigned int statement = 0u; statement < s_statement_words.count; statement += 1u)
        {
            rules->rules_room += statement_begins(line, s_statements[statement]) ? 1u : 0u;
        }
        at = line.next;
    }
    return REDDO2D_READ;
}

unsigned long long reddo2d_rules_bytes(const Reddo2dRulesCfg *args)
{
    const Reddo2dRules *const rules = args->rules_read;
    // a row has two keys at most
    return rules_table_bytes(rules->records_room, EMBED_SIZEOF(Reddo2dRuleRecord)) +
           rules_table_bytes(rules->rules_room, EMBED_SIZEOF(Reddo2dRule)) +
           rules_table_bytes(2ULL * rules->rules_room, EMBED_SIZEOF(StatementKey)) +
           rules_table_bytes((unsigned long long)rules->records_room * REDDO2D_RULE_VALUES, EMBED_SIZEOF(double)) +
           rules_table_bytes((unsigned long long)rules->records_room * REDDO2D_RULE_VALUES,
                             EMBED_SIZEOF(unsigned char)) +
           rules_table_bytes((unsigned long long)rules->records_room * REDDO2D_RULE_VALUES,
                             EMBED_SIZEOF(StatementLimit)) +
           rules_table_bytes(rules->records_room, EMBED_SIZEOF(StatementWords)) +
           rules_table_bytes(rules->rules_room, EMBED_SIZEOF(const char *));
}

void reddo2d_rules_laid(const Reddo2dRulesCfg *args)
{
    Reddo2dRules *const rules = args->rules;
    unsigned char *cell = (unsigned char *)args->cell;
    rules->records = (Reddo2dRuleRecord *)(void *)cell;
    cell += rules_table_bytes(rules->records_room, EMBED_SIZEOF(Reddo2dRuleRecord));
    rules->rules = (Reddo2dRule *)(void *)cell;
    cell += rules_table_bytes(rules->rules_room, EMBED_SIZEOF(Reddo2dRule));
    rules->keys = (StatementKey *)(void *)cell;
    cell += rules_table_bytes(2ULL * rules->rules_room, EMBED_SIZEOF(StatementKey));
    rules->defaults = (double *)(void *)cell;
    cell += rules_table_bytes((unsigned long long)rules->records_room * REDDO2D_RULE_VALUES, EMBED_SIZEOF(double));
    rules->limits = (StatementLimit *)(void *)cell;
    cell +=
        rules_table_bytes((unsigned long long)rules->records_room * REDDO2D_RULE_VALUES, EMBED_SIZEOF(StatementLimit));
    rules->taken = cell;
    cell +=
        rules_table_bytes((unsigned long long)rules->records_room * REDDO2D_RULE_VALUES, EMBED_SIZEOF(unsigned char));
    rules->words = (StatementWords *)(void *)cell;
    cell += rules_table_bytes(rules->records_room, EMBED_SIZEOF(StatementWords));
    rules->members = (const char **)(void *)cell;
}

// The first rule of the scope of the next rule of the last record. The scope begins after the last timeline of the
// record, or at the first rule of a record with no timeline
static unsigned int rules_scope(const Reddo2dRules *rules)
{
    const Reddo2dRuleRecord *const record = &rules->records[rules->records_count - 1u];
    unsigned int first = record->first_rule;
    for (unsigned int at = record->first_rule; at < rules->rules_count; at += 1u)
    {
        first = (rules->rules[at].statement == REDDO2D_RULE_TIMELINE) ? (at + 1u) : first;
    }
    return first;
}

// The default of the row `rule` read by its kind. The answer is REDDO2D_READ, or the refusal of the word
static unsigned int rules_default_read(Reddo2dRule *rule, StatementWord word)
{
    rule->defaulted = 1u;
    const unsigned int answer = rules_word_set(rule->fallback_word, word);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    switch (rule->kind)
    {
    case REDDO2D_RULE_NUMBER:
    case REDDO2D_RULE_BOUND:
        return statement_number(word, &rule->fallback);
    case REDDO2D_RULE_TRUTH:
        return statement_truth(word, &rule->fallback);
    case REDDO2D_RULE_COLOR:
        return statement_color(word, 8u, &rule->fallback);
    case REDDO2D_RULE_DARK:
        return statement_color(word, 6u, &rule->fallback);
    default:
        return REDDO2D_READ;
    }
}

// The rule `rule` checked against the rules of its scope. A `skip` and a `refuse` have a member and no key. The answer
// is REDDO2D_READ, or REDDO2D_TWICE for a key or such a member that the scope has. It is REDDO2D_NAME_UNKNOWN for a
// `from` that names no row before it
static unsigned int rules_checked(const Reddo2dRules *rules, const Reddo2dRule *rule)
{
    const Reddo2dRuleRecord *const record = &rules->records[rules->records_count - 1u];
    // a timeline is a rule of its record, and its scope is each timeline of that record
    const int timeline = rule->statement == REDDO2D_RULE_TIMELINE;
    int named = rule->from[0] == '\0';
    for (unsigned int at = timeline ? record->first_rule : rules_scope(rules); at < rules->rules_count; at += 1u)
    {
        const Reddo2dRule *const other = &rules->rules[at];
        const int peer = (other->statement == REDDO2D_RULE_TIMELINE) == timeline;
        const int keyless = rule->key[0] == '\0';
        if (peer && rules_same(other->key, rule->key) && (!keyless || rules_same(other->member, rule->member)))
        {
            return REDDO2D_TWICE;
        }
        named = named || ((other->statement == REDDO2D_RULE_ROW) && rules_same(other->member, rule->from));
    }
    return named ? REDDO2D_READ : REDDO2D_NAME_UNKNOWN;
}

// The rule `rule` put at the end of the table and into its record
static void rules_rule_put(Reddo2dRules *rules, const Reddo2dRule *rule)
{
    rules->rules[rules->rules_count] = *rule;
    rules->rules_count += 1u;
    rules->records[rules->records_count - 1u].rules += 1u;
}

// the rule `statement` with the text `body` of the line `line` at the end of the table, which has room for it
static void rules_body_put(Reddo2dRules *rules, unsigned int statement, StatementWord body, unsigned int line)
{
    Reddo2dRule rule;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &rule, .val = 0, .bytes = EMBED_SIZEOF(rule));
    rule.statement = statement;
    rule.line = line;
    rule.body = body;
    rules_rule_put(rules, &rule);
}

// The bits `value` of a field or a flag, or the number of a code or a type, into `bits`. The answer is REDDO2D_READ, or
// REDDO2D_RANGE for a number that one byte does not hold
static unsigned int rules_bits_read(double value, unsigned int *bits)
{
    const int held = (value >= 0.0) && (value <= 255.0);
    // the comparison comes first, and thus the cast holds the number
    *bits = held ? (unsigned int)value : 0u;
    return held ? REDDO2D_READ : REDDO2D_RANGE;
}

// The rule `rule` of the bytes of a record from its words `words`, and from the values and the texts of its keys in
// `text`. Its member can be empty, and one member can have more than one such rule. The answer is REDDO2D_READ, or a
// refusal
static unsigned int rules_bytes_read(Reddo2dRule *rule, const char *text, const StatementWord *words,
                                     const double *value, const unsigned int *texts)
{
    unsigned int answer = rules_word_set(rule->member, words[1]);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    if (rule->statement != REDDO2D_RULE_FIELD)
    {
        double number = 0.0;
        answer = statement_number(words[2], &number);
        answer = (answer == REDDO2D_READ) ? rules_bits_read(number, &rule->bits) : answer;
        const int flag = rule->statement == REDDO2D_RULE_FLAG;
        return ((answer == REDDO2D_READ) && flag) ? statement_code(words[3], &s_test_words, &rule->kind) : answer;
    }
    const StatementWord fallback = {text + texts[2u * RULES_DEFAULT], texts[(2u * RULES_DEFAULT) + 1u]};
    const StatementWord with = {text + texts[2u * RULES_FROM], texts[(2u * RULES_FROM) + 1u]};
    const StatementWord list = {text + texts[2u * RULES_OR], texts[(2u * RULES_OR) + 1u]};
    rule->first = (value[RULES_FIRST] != 0.0) ? 1u : 0u;
    rule->apart = (value[RULES_APART] != 0.0) ? 1u : 0u;
    rule->vertices = value[RULES_VERTICES];
    rule->more = value[RULES_MORE];
    rule->part = value[RULES_PART];
    answer = statement_code(words[2], &s_field_words, &rule->kind);
    answer = (answer == REDDO2D_READ) ? rules_bits_read(value[RULES_WHEN], &rule->bits) : answer;
    answer = (answer == REDDO2D_READ) ? rules_word_set(rule->from, with) : answer;
    answer = (answer == REDDO2D_READ) ? rules_word_set(rule->other, list) : answer;
    if ((answer != REDDO2D_READ) || (fallback.length == 0u))
    {
        return answer;
    }
    rule->defaulted = 1u;
    return (rule->kind == REDDO2D_FIELD_COLOR) ? statement_color(fallback, 8u, &rule->fallback)
                                               : statement_number(fallback, &rule->fallback);
}

// The member of a JSON file from the `count` words `words` of the line `line` of `text`, put at the end of the table.
// The answer is REDDO2D_READ, or a refusal
static unsigned int rules_member_read(Reddo2dRules *rules, const char *text, const StatementWord *words,
                                      unsigned int count, unsigned int line)
{
    double value[RULES_MEMBER_VALUES] = {0.0};
    unsigned int given = 0u;
    unsigned int texts[2u * RULES_MEMBER_TEXTS] = {0u};
    StatementRecord keys = statement_record(STATEMENT_KEYS(s_member_keys), value, &given);
    keys.text = texts;
    Reddo2dRule rule;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &rule, .val = 0, .bytes = EMBED_SIZEOF(rule));
    rule.statement = REDDO2D_RULE_MEMBER;
    rule.line = line;
    unsigned int answer = statement_code(words[2], &s_member_words, &rule.kind);
    answer =
        (answer == REDDO2D_READ) ? statement_keys_read(text, s_layout_words, words + 3u, count - 3u, &keys) : answer;
    // a text of a key begins after the first line of the file, and thus a place of 0 is no text
    StatementWord read[RULES_MEMBER_TEXTS];
    for (unsigned int at = 0u; at < RULES_MEMBER_TEXTS; at += 1u)
    {
        read[at] = (StatementWord){text + texts[2u * at], texts[(2u * at) + 1u]};
    }
    const int same = texts[2u * RULES_MEMBER_SAME] != 0u;
    const int columns = texts[2u * RULES_MEMBER_COLUMNS] != 0u;
    const StatementWord from = read[same ? RULES_MEMBER_SAME : (columns ? RULES_MEMBER_COLUMNS : RULES_MEMBER_PATH)];
    const StatementWord key = (texts[2u * RULES_MEMBER_KEY] != 0u) ? read[RULES_MEMBER_KEY] : words[1];
    // the code of a layout is below 7
    rule.first = (unsigned int)value[RULES_MEMBER_PRINT];
    rule.apart = (unsigned int)value[RULES_MEMBER_OTHER];
    rule.given = (value[RULES_MEMBER_GIVEN] != 0.0) ? 1u : 0u;
    answer = (answer == REDDO2D_READ) ? rules_bits_read(value[RULES_MEMBER_BIT], &rule.bits) : answer;
    rule.mapped = same ? 1u : 0u;
    rule.made = (unsigned int)value[RULES_MEMBER_MADE];
    rule.as = (unsigned int)value[RULES_MEMBER_AS];
    rule.whole = (value[RULES_MEMBER_WHOLE] != 0.0) ? 1u : 0u;
    rule.fallen = (texts[2u * RULES_MEMBER_ELSE] != 0u) ? read[RULES_MEMBER_ELSE] : rule.fallen;
    rule.unless = (texts[2u * RULES_MEMBER_UNLESS] != 0u) ? read[RULES_MEMBER_UNLESS] : rule.unless;
    const StatementWord named = (texts[2u * RULES_MEMBER_NAMED] != 0u) ? read[RULES_MEMBER_NAMED] : words[1];
    answer = (answer == REDDO2D_READ) ? rules_word_set(rule.named, named) : answer;
    rule.defaulted = (texts[2u * RULES_MEMBER_DEFAULT] != 0u) ? 1u : 0u;
    rule.until = ((rule.defaulted != 0u) && (read[RULES_MEMBER_DEFAULT].text[-1] == '"')) ? 1u : 0u;
    answer = (answer == REDDO2D_READ) ? rules_word_set(rule.member, words[1]) : answer;
    answer = (answer == REDDO2D_READ) ? rules_word_set(rule.key, key) : answer;
    answer = (answer == REDDO2D_READ) ? rules_word_set(rule.other, read[RULES_MEMBER_IN]) : answer;
    answer = (answer == REDDO2D_READ) ? rules_word_set(rule.from, from) : answer;
    answer = (answer == REDDO2D_READ) ? rules_word_set(rule.fallback_word, read[RULES_MEMBER_DEFAULT]) : answer;
    if (answer == REDDO2D_READ)
    {
        rules_rule_put(rules, &rule);
    }
    return answer;
}

// The `print` of the `count` words `words` of `text`. The answer is REDDO2D_READ, or a refusal
static unsigned int rules_print_read(Reddo2dRules *rules, const char *text, const StatementWord *words,
                                     unsigned int count)
{
    unsigned int given = 0u;
    const StatementRecord keys = statement_record(STATEMENT_KEYS(s_print_keys), rules->print, &given);
    unsigned int answer = statement_keys_read(text, EMBED_NULL, words + 1u, count - 1u, &keys);
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < REDDO2D_PRINT_VALUES); at += 1u)
    {
        unsigned int number = 0u;
        answer = rules_bits_read(rules->print[at], &number);
    }
    return answer;
}

// The rule of the statement `statement` from the `count` words `words` of the line `line` of `text`, put at the end of
// the table. The answer is REDDO2D_READ, or a refusal
static unsigned int rules_rule_read(Reddo2dRules *rules, const char *text, unsigned int statement,
                                    const StatementWord *words, unsigned int count, unsigned int line)
{
    const RulesForm *const form = &s_forms[statement];
    if (rules->records_count == 0u)
    {
        return REDDO2D_NO_HEAD;
    }
    if (count < form->words)
    {
        return REDDO2D_WORD_COUNT;
    }
    if (rules->rules_count == rules->rules_room)
    {
        return REDDO2D_TABLE_FULL;
    }
    if (statement == REDDO2D_RULE_MEMBER)
    {
        return rules_member_read(rules, text, words, count, line);
    }
    if ((statement == REDDO2D_RULE_BEGIN) || (statement == REDDO2D_RULE_END))
    {
        const int begins = statement == REDDO2D_RULE_BEGIN;
        // a `begin` has a value for each of its names, and an `end` has no other word
        if (begins ? ((count % 2u) == 0u) : (count != 1u))
        {
            return REDDO2D_WORD_COUNT;
        }
        // the words lie in one line of the text, which an unsigned int holds
        const StatementWord pairs = {
            words[(count > 1u) ? 1u : 0u].text,
            (count > 1u) ? (unsigned int)((words[count - 1u].text + words[count - 1u].length) - words[1].text) : 0u};
        rules_body_put(rules, statement, pairs, line);
        rules->open = begins ? line : 0u;
        return REDDO2D_READ;
    }
    double value[RULES_VALUES] = {[RULES_SCALE] = 1.0,
                                  [RULES_FIRST] = 1.0,
                                  [RULES_PART] = 1.0,
                                  [RULES_LEAST] = -RULES_FAR,
                                  [RULES_MOST] = RULES_FAR};
    unsigned int given = 0u;
    unsigned int texts[2u * RULES_TEXTS] = {0u};
    StatementRecord keys = statement_record(form->keys, form->keys_count, value, &given);
    keys.text = texts;
    unsigned int answer = statement_keys_read(text, s_negate_words, words + form->words, count - form->words, &keys);
    Reddo2dRule rule;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &rule, .val = 0, .bytes = EMBED_SIZEOF(rule));
    rule.statement = statement;
    rule.line = line;
    rule.nonessential = (value[RULES_NONESSENTIAL] != 0.0) ? 1u : 0u;
    if ((statement >= REDDO2D_RULE_FIELD) && (statement != REDDO2D_RULE_HOLD))
    {
        answer = (answer == REDDO2D_READ) ? rules_bytes_read(&rule, text, words, value, texts) : answer;
        if (answer == REDDO2D_READ)
        {
            rules_rule_put(rules, &rule);
        }
        return answer;
    }
    rule.scale = value[RULES_SCALE];
    rule.away = value[RULES_AWAY];
    rule.placed = (value[RULES_PLACED] != 0.0) ? 1u : 0u;
    rule.limit = (StatementLimit){value[RULES_LEAST], value[RULES_MOST], (value[RULES_WHOLE] != 0.0) ? 1u : 0u};
    rule.mapped = (value[RULES_MAPPED] != 0.0) ? 1u : 0u;
    unsigned int build = 0u;
    answer = (answer == REDDO2D_READ) ? rules_bits_read(value[RULES_POINTED], &build) : answer;
    unsigned int until = 0u;
    answer = (answer == REDDO2D_READ) ? rules_bits_read(value[RULES_UNTIL], &until) : answer;
    rule.until = until;
    rule.pointed = ((given & (1u << RULES_POINTED)) != 0u) ? (build + 1u) : 0u;
    rule.always = (value[RULES_ALWAYS] != 0.0) ? 1u : 0u;
    rule.given = (value[RULES_GIVEN] != 0.0) ? 1u : 0u;
    // the code of a word of s_negates is 0 or 1
    rule.negate = ((given & (1u << RULES_NEGATE)) != 0u) ? (1u + (unsigned int)value[RULES_NEGATE]) : REDDO2D_RULE_KEPT;
    // the comparison comes first, and thus the cast holds the count
    const int curved = (value[RULES_CURVES] >= 0.0) && (value[RULES_CURVES] <= 32.0);
    rule.curves = curved ? (unsigned int)value[RULES_CURVES] : 0u;
    answer = ((answer == REDDO2D_READ) && !curved) ? REDDO2D_RANGE : answer;
    // a row changes the sign of its one value, and a list the signs at its odd places
    const unsigned int other = (statement == REDDO2D_RULE_ROW) ? REDDO2D_RULE_NEGATED_ODD : REDDO2D_RULE_NEGATED;
    const int crossed = rule.negate == other;
    answer = ((answer == REDDO2D_READ) && crossed) ? REDDO2D_UNKNOWN : answer;
    const int keyed = (statement == REDDO2D_RULE_NOP) || (statement == REDDO2D_RULE_ERR);
    const int keyless =
        (statement == REDDO2D_RULE_SKIP) || (statement == REDDO2D_RULE_REFUSE) || (statement == REDDO2D_RULE_HOLD);
    const int curve = statement == REDDO2D_RULE_CURVE;
    static const StatementWord s_curve_key = {"curve", 5u};
    answer = ((answer == REDDO2D_READ) && !keyed) ? rules_word_set(rule.member, words[1]) : answer;
    answer = ((answer == REDDO2D_READ) && !keyless)
                 ? rules_word_set(rule.key, curve ? s_curve_key : words[keyed ? 1u : 2u])
                 : answer;
    answer = ((answer == REDDO2D_READ) && curve) ? statement_code(words[2], &s_curve_words, &rule.kind) : answer;
    if ((answer == REDDO2D_READ) && (statement == REDDO2D_RULE_ROW))
    {
        answer = statement_code(words[3], &s_kind_words, &rule.kind);
        const StatementWord fallback = {text + texts[2u * RULES_DEFAULT], texts[(2u * RULES_DEFAULT) + 1u]};
        const StatementWord from = {text + texts[2u * RULES_FROM], texts[(2u * RULES_FROM) + 1u]};
        const StatementWord other_member = {text + texts[2u * RULES_OR], texts[(2u * RULES_OR) + 1u]};
        answer = ((answer == REDDO2D_READ) && (fallback.length != 0u)) ? rules_default_read(&rule, fallback) : answer;
        const int past = (rule.fallback < rule.limit.least) || (rule.fallback > rule.limit.most);
        answer = ((answer == REDDO2D_READ) && (rule.defaulted != 0u) && past) ? REDDO2D_RANGE : answer;
        answer = (answer == REDDO2D_READ) ? rules_word_set(rule.from, from) : answer;
        answer = (answer == REDDO2D_READ) ? rules_word_set(rule.other, other_member) : answer;
    }
    answer = (answer == REDDO2D_READ) ? rules_checked(rules, &rule) : answer;
    if (answer == REDDO2D_READ)
    {
        rules_rule_put(rules, &rule);
    }
    return answer;
}

// The record of the `count` words `words` of the line `line` of `text`, put at the end of the table. The answer is
// REDDO2D_READ, or a refusal
static unsigned int rules_record_read(Reddo2dRules *rules, const char *text, const StatementWord *words,
                                      unsigned int count, unsigned int line)
{
    if ((rules->name[0] == '\0') || (rules->version[0] == '\0'))
    {
        return REDDO2D_NO_HEAD;
    }
    if (count < 2u)
    {
        return REDDO2D_WORD_COUNT;
    }
    if (rules->records_count == rules->records_room)
    {
        return REDDO2D_TABLE_FULL;
    }
    unsigned int texts[10] = {0u};
    unsigned int given = 0u;
    StatementRecord keys = statement_record(STATEMENT_KEYS(s_record_keys), EMBED_NULL, &given);
    double body = 0.0;
    keys.value = &body;
    keys.text = texts;
    Reddo2dRuleRecord *const record = &rules->records[rules->records_count];
    EMBED_CALL(memor.set, MemoriaCfg, .dst = record, .val = 0, .bytes = EMBED_SIZEOF(*record));
    record->first_rule = rules->rules_count;
    record->line = line;
    unsigned int answer = statement_keys_read(text, EMBED_NULL, words + 2u, count - 2u, &keys);
    answer = (answer == REDDO2D_READ) ? rules_word_set(record->name, words[1]) : answer;
    record->pattern = (StatementWord){.text = text + texts[0], .length = texts[1]};
    // a place of 0 is no text, and thus a byte comes before each text
    const int longer = (texts[0] != 0u) && (texts[1] >= REDDO2D_RULE_BYTES) && (record->pattern.text[-1] == '"');
    answer = ((answer == REDDO2D_READ) && !longer) ? rules_word_set(record->at, record->pattern) : answer;
    answer = (answer == REDDO2D_READ)
                 ? rules_word_set(record->type, (StatementWord){.text = text + texts[2], .length = texts[3]})
                 : answer;
    answer = (answer == REDDO2D_READ)
                 ? rules_word_set(record->other, (StatementWord){.text = text + texts[4], .length = texts[5]})
                 : answer;
    answer = (answer == REDDO2D_READ)
                 ? rules_word_set(record->bare, (StatementWord){.text = text + texts[6], .length = texts[7]})
                 : answer;
    answer = (answer == REDDO2D_READ)
                 ? rules_word_set(record->lone, (StatementWord){.text = text + texts[8], .length = texts[9]})
                 : answer;
    record->body = (body != 0.0) ? 1u : 0u;
    rules->records_count += (answer == REDDO2D_READ) ? 1u : 0u;
    return answer;
}

// The `layout` of the `count` words `words`, a count of columns or of members. The answer is REDDO2D_READ, or a refusal
static unsigned int rules_layout_read(Reddo2dRules *rules, const StatementWord *words, unsigned int count)
{
    if (count != 3u)
    {
        return REDDO2D_WORD_COUNT;
    }
    const int columns = statement_word_is(words[1], "columns");
    if (!columns && !statement_word_is(words[1], "members"))
    {
        return REDDO2D_UNKNOWN;
    }
    double number = 0.0;
    unsigned int most = 0u;
    unsigned int answer = statement_number(words[2], &number);
    answer = (answer == REDDO2D_READ) ? rules_bits_read(number, &most) : answer;
    unsigned int *const own = columns ? &rules->layout_columns : &rules->layout_members;
    *own = (answer == REDDO2D_READ) ? most : *own;
    return answer;
}

// The statement of the `count` words `words` of the line `line` of `text`. The answer is REDDO2D_READ, or a refusal
static unsigned int rules_statement_read(Reddo2dRules *rules, const char *text, const StatementWord *words,
                                         unsigned int count, unsigned int line)
{
    const int named = statement_word_is(words[0], "ruleset");
    if (named || statement_word_is(words[0], "version"))
    {
        char *const out = named ? rules->name : rules->version;
        return (count != 2u) ? REDDO2D_WORD_COUNT : ((out[0] != '\0') ? REDDO2D_TWICE : rules_word_set(out, words[1]));
    }
    if (statement_word_is(words[0], "before"))
    {
        double build = 0.0;
        unsigned int answer = (count == 3u) ? statement_number(words[1], &build) : REDDO2D_WORD_COUNT;
        answer = (answer == REDDO2D_READ) ? rules_bits_read(build, &rules->before) : answer;
        return (answer == REDDO2D_READ) ? rules_word_set(rules->before_name, words[2]) : answer;
    }
    if (statement_word_is(words[0], "handles"))
    {
        const int none = (count == 2u) && statement_word_is(words[1], "none");
        rules->uncounted = none ? 1u : 0u;
        return none ? REDDO2D_READ : REDDO2D_UNKNOWN;
    }
    if (statement_word_is(words[0], "typed"))
    {
        return (count == 2u) ? rules_word_set(rules->typed, words[1]) : REDDO2D_WORD_COUNT;
    }
    if (statement_word_is(words[0], "print"))
    {
        return rules_print_read(rules, text, words, count);
    }
    if (statement_word_is(words[0], "layout"))
    {
        return rules_layout_read(rules, words, count);
    }
    if (statement_word_is(words[0], "record"))
    {
        return rules_record_read(rules, text, words, count, line);
    }
    unsigned int statement = 0u;
    const unsigned int answer = statement_code(words[0], &s_statement_words, &statement);
    return (answer == REDDO2D_READ) ? rules_rule_read(rules, text, statement, words, count, line) : answer;
}

// The table of the words of each record `words`, from its lines of `code`. The code of a word is its place there
static void rules_words_put(Reddo2dRules *rules)
{
    rules->words_count = 0u;
    for (unsigned int at = 0u; at < rules->records_count; at += 1u)
    {
        const Reddo2dRuleRecord *const record = &rules->records[at];
        if (!rules_same(record->name, "words"))
        {
            continue;
        }
        unsigned int count = 0u;
        for (unsigned int each = record->first_rule; each < (record->first_rule + record->rules); each += 1u)
        {
            const Reddo2dRule *const code = &rules->rules[each];
            // a word whose code is not the next one ends the table
            const int next = (code->statement == REDDO2D_RULE_CODE) && (code->bits == count) &&
                             ((record->first_rule + count) == each);
            rules->members[each] = code->member;
            count += next ? 1u : 0u;
        }
        rules->words[rules->words_count] = (StatementWords){&rules->members[record->first_rule], count};
        rules->words_count += 1u;
    }
}

// the table of the words of the key `key`, REDDO2D_NONE where the ruleset has none
static unsigned int rules_words_found(const Reddo2dRules *rules, const char *key)
{
    unsigned int found = REDDO2D_NONE;
    unsigned int table = 0u;
    for (unsigned int at = 0u; (found == REDDO2D_NONE) && (at < rules->records_count); at += 1u)
    {
        const int words = rules_same(rules->records[at].name, "words");
        found = (words && rules_same(rules->records[at].at, key)) ? table : found;
        table += words ? 1u : 0u;
    }
    return found;
}

// The type and the table of words of the row `rule`, whose table has the name `key`. A word with no table is a name
static void rules_typed(const Reddo2dRules *rules, Reddo2dRule *rule, const char *key)
{
    static const unsigned char s_types[] = {STATEMENT_NUMBER, STATEMENT_TRUTH, STATEMENT_WORD, STATEMENT_TEXT,
                                            STATEMENT_COLOR,  STATEMENT_DARK,  STATEMENT_NAME, STATEMENT_NAME,
                                            STATEMENT_LIST,   STATEMENT_LIST,  STATEMENT_NAME};
    _Static_assert((EMBED_SIZEOF(s_types) / EMBED_SIZEOF(s_types[0])) == (REDDO2D_RULE_ANIMATION + 1u),
                   "rules.c: each kind of a row must have its type");
    _Static_assert((EMBED_SIZEOF(s_kinds) / EMBED_SIZEOF(s_kinds[0])) == (REDDO2D_RULE_NIBBLES + 1u),
                   "rules.c: each kind of a row must have its word");
    if (rule->kind == REDDO2D_RULE_BOUND)
    {
        rule->type = STATEMENT_BOUND;
        rule->table = 0u;
        return;
    }
    if (rule->kind > REDDO2D_RULE_ANIMATION)
    {
        // a value of a command goes into a line as text, and the record has no place for it
        rule->type = STATEMENT_NAME;
        rule->table = 0u;
        return;
    }
    const int word = rule->kind == REDDO2D_RULE_WORD;
    const unsigned int table = word ? rules_words_found(rules, key) : 0u;
    const int named = table == REDDO2D_NONE;
    rule->type = named ? STATEMENT_NAME : s_types[rule->kind];
    rule->table = named ? 0u : table;
}

// the row of the key or of the member `word` among the rows of `record` before the rule `end`, EMBED_NULL where none
// has it
static const Reddo2dRule *rules_row(const Reddo2dRules *rules, const Reddo2dRuleRecord *record, unsigned int end,
                                    const char *word, int member)
{
    for (unsigned int at = record->first_rule; at < end; at += 1u)
    {
        const Reddo2dRule *const row = &rules->rules[at];
        if ((row->statement == REDDO2D_RULE_ROW) && rules_same(member ? row->member : row->key, word))
        {
            return row;
        }
    }
    return EMBED_NULL;
}

// The default of the row `rule`. The default of a word is its code
static double rules_default(const Reddo2dRules *rules, const Reddo2dRule *rule)
{
    double fallback = rule->fallback;
    for (unsigned int at = 0u; (rule->type == STATEMENT_WORD) && (at < rules->words[rule->table].count); at += 1u)
    {
        fallback = rules_same(rules->words[rule->table].words[at], rule->fallback_word) ? (double)at : fallback;
    }
    return fallback;
}

// The keys and the defaults of the record `at` from its rows. The answer is REDDO2D_READ, or REDDO2D_TABLE_FULL for a
// record with more values than REDDO2D_RULE_VALUES
static unsigned int rules_keys_put(Reddo2dRules *rules, unsigned int at)
{
    Reddo2dRuleRecord *const record = &rules->records[at];
    double *const defaults = &rules->defaults[(embed_word)at * REDDO2D_RULE_VALUES];
    unsigned char *const taken = &rules->taken[(embed_word)at * REDDO2D_RULE_VALUES];
    StatementLimit *const limits = &rules->limits[(embed_word)at * REDDO2D_RULE_VALUES];
    EMBED_CALL(memor.set, MemoriaCfg, .dst = defaults, .val = 0, .bytes = REDDO2D_RULE_VALUES * EMBED_SIZEOF(double));
    for (unsigned int place = 0u; place < REDDO2D_RULE_VALUES; place += 1u)
    {
        // a place is below REDDO2D_RULE_VALUES, which a byte holds
        taken[place] = (unsigned char)place;
        limits[place] = (StatementLimit){-RULES_FAR, RULES_FAR, 0u};
    }
    // a record with a type has the places of the record of its name with no type
    const unsigned int shared = (record->type[0] == '\0')
                                    ? REDDO2D_NONE
                                    : EMBED_CALL(reddo2d_rules_record, Reddo2dRulesCfg, .rules_read = rules,
                                                 .name = record->name, .at = record->at, .type = "");
    const Reddo2dRuleRecord *const whole = (shared < at) ? &rules->records[shared] : EMBED_NULL;
    record->first_key = rules->keys_count;
    unsigned int values = (whole != EMBED_NULL) ? whole->values : 0u;
    unsigned int texts = 0u;
    const unsigned int end = record->first_rule + record->rules;
    for (unsigned int each = record->first_rule;
         (each < end) && (rules->rules[each].statement != REDDO2D_RULE_TIMELINE); each += 1u)
    {
        Reddo2dRule *const rule = &rules->rules[each];
        if ((rule->statement != REDDO2D_RULE_ROW) || (rule->placed != 0u))
        {
            continue;
        }
        rules_typed(rules, rule, rule->key);
        const int valued = (rule->type <= STATEMENT_WORD) || (rule->type == STATEMENT_BOUND);
        const int text = rule->type == STATEMENT_TEXT;
        const Reddo2dRule *const same = (valued && (whole != EMBED_NULL))
                                            ? rules_row(rules, whole, whole->first_rule + whole->rules, rule->key, 0)
                                            : EMBED_NULL;
        rule->place = valued ? values : (text ? texts : 0u);
        rule->place = (same != EMBED_NULL) ? same->place : rule->place;
        values += (valued && (same == EMBED_NULL)) ? 1u : 0u;
        texts += text ? 1u : 0u;
        if (rule->place >= REDDO2D_RULE_VALUES)
        {
            return REDDO2D_TABLE_FULL;
        }
        if (valued)
        {
            // the row of the member in `from` comes before this one, as rules_checked holds
            const Reddo2dRule *const from =
                (rule->from[0] != '\0') ? rules_row(rules, record, each, rule->from, 1) : EMBED_NULL;
            defaults[rule->place] = (from != EMBED_NULL) ? defaults[from->place] : rules_default(rules, rule);
            limits[rule->place] = rule->limit;
            // a place is below REDDO2D_RULE_VALUES, which a byte holds
            taken[rule->place] = (unsigned char)((from != EMBED_NULL) ? from->place : rule->place);
        }
        // a place, a type and a table of words each fit a byte: a ruleset has less than 256 records `words`
        const StatementKey key = {rule->member, (unsigned char)rule->place, (unsigned char)rule->type,
                                  (unsigned char)rule->table};
        rules->keys[rules->keys_count] = key;
        rules->keys[rules->keys_count + 1u] = (StatementKey){rule->other, key.place, key.type, key.words};
        rules->keys_count += (rule->other[0] != '\0') ? 2u : 1u;
    }
    // the key of a row of a timeline is a place, and its member has the name of the table
    embed_bool timed = EMBED_FALSE;
    for (unsigned int each = record->first_rule; each < end; each += 1u)
    {
        Reddo2dRule *const rule = &rules->rules[each];
        timed = timed || (rule->statement == REDDO2D_RULE_TIMELINE);
        if (timed && (rule->statement == REDDO2D_RULE_ROW))
        {
            rules_typed(rules, rule, rule->member);
        }
    }
    record->values = values;
    record->keys = rules->keys_count - record->first_key;
    return REDDO2D_READ;
}

unsigned int reddo2d_rules_read(const Reddo2dRulesCfg *args)
{
    Reddo2dRules *const rules = args->rules;
    rules->records_count = 0u;
    rules->rules_count = 0u;
    rules->open = 0u;
    rules->name[0] = '\0';
    rules->version[0] = '\0';
    StatementWord words[REDDO2D_WORDS];
    unsigned int line = 0u;
    unsigned int at = 0u;
    unsigned int answer = REDDO2D_READ;
    while ((answer == REDDO2D_READ) && (at < args->length))
    {
        const StatementLine read = statement_line(args->text, args->length, at);
        line += 1u;
        at = read.next;
        if (line == 1u)
        {
            const StatementWord head = {read.text, read.length};
            answer = statement_word_is(head, "rrs 1") ? REDDO2D_READ : REDDO2D_NO_HEAD;
            continue;
        }
        if ((read.length == 0u) || (read.text[0] == '#'))
        {
            continue;
        }
        // a line of a block has blanks before it, and thus the `end` of a game is not the one of the block
        const int inside = read.text != (args->text + read.at);
        const int noted = statement_begins(read, "nop") || statement_begins(read, "err");
        if ((rules->open != 0u) && inside && !noted)
        {
            answer = (rules->rules_count < rules->rules_room) ? REDDO2D_READ : REDDO2D_TABLE_FULL;
            if (answer == REDDO2D_READ)
            {
                rules_body_put(rules, REDDO2D_RULE_LINE, (StatementWord){read.text, read.length}, line);
            }
            continue;
        }
        const int closes = !inside && statement_begins(read, "end");
        if ((rules->open != 0u) ? (!inside && !closes) : closes)
        {
            answer = REDDO2D_BLOCK;
            continue;
        }
        unsigned int count = 0u;
        answer = statement_words_split(read.text, read.length, words, &count);
        answer = (answer == REDDO2D_READ) ? rules_statement_read(rules, args->text, words, count, line) : answer;
    }
    // a file with no record gives no name of its own to a refusal, and thus the end checks the head too
    const int headed = (rules->name[0] != '\0') && (rules->version[0] != '\0');
    answer = ((answer == REDDO2D_READ) && !headed) ? REDDO2D_NO_HEAD : answer;
    if ((answer == REDDO2D_READ) && (rules->open != 0u))
    {
        answer = REDDO2D_BLOCK;
        line = rules->open;
    }
    rules->keys_count = 0u;
    if (answer == REDDO2D_READ)
    {
        rules_words_put(rules);
    }
    for (unsigned int record = 0u; (answer == REDDO2D_READ) && (record < rules->records_count); record += 1u)
    {
        answer = rules_keys_put(rules, record);
        line = rules->records[record].line;
    }
    if ((answer != REDDO2D_READ) && (args->line_out != EMBED_NULL))
    {
        *args->line_out = line;
    }
    return answer;
}

unsigned int reddo2d_rules_record(const Reddo2dRulesCfg *args)
{
    const Reddo2dRules *const rules = args->rules_read;
    for (unsigned int at = 0u; at < rules->records_count; at += 1u)
    {
        const Reddo2dRuleRecord *const record = &rules->records[at];
        if (rules_same(record->name, args->name) && ((args->at == EMBED_NULL) || rules_same(record->at, args->at)) &&
            ((args->type == EMBED_NULL) || rules_same(record->type, args->type)))
        {
            return at;
        }
    }
    return REDDO2D_NONE;
}

unsigned int reddo2d_rules_found(const Reddo2dRulesCfg *args)
{
    const Reddo2dRules *const rules = args->rules_read;
    const Reddo2dRuleRecord *const record = &rules->records[args->record];
    const unsigned int end = record->first_rule + record->rules;
    // the rows after a timeline are the rows of its keys
    for (unsigned int at = record->first_rule; (at < end) && (rules->rules[at].statement != REDDO2D_RULE_TIMELINE);
         at += 1u)
    {
        if (rules_same(rules->rules[at].key, args->key))
        {
            return at;
        }
    }
    return REDDO2D_NONE;
}

unsigned int reddo2d_rules_timeline(const Reddo2dRulesCfg *args)
{
    const Reddo2dRules *const rules = args->rules_read;
    const Reddo2dRuleRecord *const record = &rules->records[args->record];
    const unsigned int end = record->first_rule + record->rules;
    unsigned int found = REDDO2D_NONE;
    unsigned int count = 0u;
    for (unsigned int at = record->first_rule; at < end; at += 1u)
    {
        const Reddo2dRule *const rule = &rules->rules[at];
        if (rule->statement == REDDO2D_RULE_TIMELINE)
        {
            if (found != REDDO2D_NONE)
            {
                break;
            }
            found = rules_same(rule->key, args->key) ? at : REDDO2D_NONE;
            continue;
        }
        count += (found != REDDO2D_NONE) ? 1u : 0u;
    }
    *args->count_out = count;
    return found;
}

unsigned int reddo2d_rules_bundled(const Reddo2dRulesCfg *args)
{
    const BundledFile *const rulesets = bundled_rulesets();
    const BundledFile *found = EMBED_NULL;
    *args->cell_out = EMBED_NULL;
    *args->line_out = 0u;
    for (unsigned int at = 0u; (found == EMBED_NULL) && (at < bundled_rulesets_count()); at += 1u)
    {
        found = rules_same(rulesets[at].name, args->name) ? &rulesets[at] : EMBED_NULL;
    }
    if (found == EMBED_NULL)
    {
        return REDDO2D_NAME_UNKNOWN;
    }
    if (found->size > REDDO2D_FILE_BYTES)
    {
        return REDDO2D_TOO_LARGE;
    }
    // the bytes of a ruleset are a text, and REDDO2D_FILE_BYTES fits an unsigned int
    const char *const text = (const char *)found->text;
    const unsigned int length = (unsigned int)found->size;
    const unsigned int counted =
        EMBED_CALL(reddo2d_rules_counted, Reddo2dRulesCfg, .text = text, .length = length, .rules = args->rules);
    if (counted != REDDO2D_READ)
    {
        return counted;
    }
    // the tables hold a rule for each line of a text below REDDO2D_FILE_BYTES at most, and thus their bytes fit a size
    const embed_word bytes = (embed_word)EMBED_CALL(reddo2d_rules_bytes, Reddo2dRulesCfg, .rules_read = args->rules);
    void *const cell = args->kept ? g_platform_guard->persistent_buf_alloc(bytes, args->owner)
                                  : g_platform_guard->temporary_buf_alloc(bytes, args->owner);
    if (cell == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    EMBED_CALL(reddo2d_rules_laid, Reddo2dRulesCfg, .rules = args->rules, .cell = cell);
    const unsigned int answer = EMBED_CALL(reddo2d_rules_read, Reddo2dRulesCfg, .text = text, .length = length,
                                           .rules = args->rules, .line_out = args->line_out);
    if (answer != REDDO2D_READ)
    {
        g_platform_guard->buf_release(cell, args->owner);
        return answer;
    }
    *args->cell_out = cell;
    return REDDO2D_READ;
}

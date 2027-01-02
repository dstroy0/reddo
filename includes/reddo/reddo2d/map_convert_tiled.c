// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_convert_tiled.c: the text of a JSON file of Tiled as a map text (map_convert.h). The file is a map, a tileset or
// a template, and the map text has the same root.
//
// The ruleset tiled_text.rrs has each statement of the map text with its keys and its body. Each comes in the order of
// the TMX writer of Tiled. The versions before 1.2 have the properties as one object, with their types in another one.
// They have the tiles of a tileset as an object with a member for each id
#include "cellularum_laboro/cellularum_laboro.h"
#include "map_convert_internal.h"
#include "map_internal.h"
#include "map_text_internal.h"
#include "memoria_operor/memoria_operor.h"

// the words that the conversion looks for and writes, each at its code in the table of the ruleset
#define TEXT_ROOT 0u
#define TEXT_VALUE 1u
#define TEXT_TYPE 2u
#define TEXT_PROPERTYTYPE 3u
#define TEXT_NAME 4u
#define TEXT_PROPERTY 5u
#define TEXT_PROPERTIES 6u
#define TEXT_PROPERTYTYPES 7u
#define TEXT_ITEM 8u
#define TEXT_LINE 9u
#define TEXT_END 10u
#define TEXT_STRING 11u
#define TEXT_CLASS 12u
#define TEXT_BOOL 13u
#define TEXT_INT 14u
#define TEXT_FLOAT 15u
#define TEXT_NULL 16u
#define TEXT_ENCODING 17u
#define TEXT_COMPRESSION 18u
#define TEXT_WIDTH 19u
#define TEXT_HEIGHT 20u
#define TEXT_X 21u
#define TEXT_Y 22u
#define TEXT_ID 23u
#define TEXT_POINTS 24u
#define TEXT_TILEPROPERTIES 25u
#define TEXT_TILEPROPERTYTYPES 26u
#define TEXT_PACKED 27u
#define TEXT_COMPRESSIONLEVEL 28u
#define TEXT_LIST 29u
#define TEXT_WORDS 30u

// A conversion to a map text: what each conversion has, and the ruleset of the statements. `coded` is the layer with
// the encoding of the tiles that the conversion is in
typedef struct
{
    const Convert *convert;
    const Reddo2dRules *rules;
    unsigned int coded;
} Tiled;

// the word `code`, a TEXT_*
static const char *tiled_word(const Tiled *tiled, unsigned int code)
{
    return tiled->rules->words[0].words[code];
}

// The value of the member `key` of the object at `at`, empty for none. A tile of an early file has no record, and thus
// the name of the member finds it and not its key
static StatementWord tiled_text(const Convert *convert, unsigned int at, const char *key)
{
    const unsigned int child = json_child(convert->tree, at, key);
    return (child != REDDO2D_NONE) ? convert->tree->nodes[child].text : (StatementWord){"", 0u};
}

// that value as a count, 0 for one that is none
static unsigned int tiled_count(const Convert *convert, unsigned int at, const char *key)
{
    double number = 0.0;
    const int read = statement_number(tiled_text(convert, at, key), &number) == REDDO2D_READ;
    // the comparisons come first, and thus the cast holds the number
    return (read && (number >= 0.0) && (number <= 65535.0)) ? (unsigned int)number : 0u;
}

static void tiled_depth(const Convert *convert, unsigned int depth)
{
    for (unsigned int at = 0u; at < depth; at += 1u)
    {
        mmgr_line_put(convert->out, "  ");
    }
}

// the start of the statement `word` at the depth `depth`
static void tiled_begun(const Convert *convert, unsigned int depth, const char *word)
{
    tiled_depth(convert, depth);
    mmgr_line_put(convert->out, word);
}

// the end of the body at the depth `depth`
static void tiled_ended(const Tiled *tiled, unsigned int depth)
{
    tiled_begun(tiled->convert, depth, tiled_word(tiled, TEXT_END));
    mmgr_line_ch(tiled->convert->out, '\n');
}

// The value of the node `node` after the key `key`. A string goes in quotes, with the entities of XML
static void tiled_value(const Convert *convert, const char *key, StatementWord value, int string)
{
    mmgr_line_ch(convert->out, ' ');
    mmgr_line_put(convert->out, key);
    mmgr_line_put(convert->out, string ? " \"" : " ");
    if (string)
    {
        map_carry_json_shown(convert->out, value);
    }
    else
    {
        (void)mmgr_line_put_n(convert->out, value.text, value.length);
    }
    mmgr_line_put(convert->out, string ? "\"" : "");
}

// The member `rule` of the object at `at` as a key of its statement. A value that is its default stays out, and not
// where the statement is `bare`. A member with no value takes its `else`
static void tiled_key(const Tiled *tiled, unsigned int at, const Reddo2dRule *rule, int bare)
{
    static const StatementWord s_truths[] = {{"0", 1u}, {"1", 1u}};
    const Convert *const convert = tiled->convert;
    const unsigned int child = json_child(convert->tree, at, rule->member);
    const JsonNode *const node = (child != REDDO2D_NONE) ? &convert->tree->nodes[child] : EMBED_NULL;
    const int single = (node != EMBED_NULL) && ((node->kind == JSON_VALUE) || (node->kind == JSON_STRING)) &&
                       !((node->kind == JSON_VALUE) && json_word_is(node->text, tiled_word(tiled, TEXT_NULL)));
    if ((rule->fallen.text != EMBED_NULL) && (!single || (node->text.length == 0u)))
    {
        tiled_value(convert, rule->key, rule->fallen, 0);
        return;
    }
    if (!single || (!bare && (rule->defaulted != 0u) && json_word_is(node->text, rule->fallback_word)))
    {
        return;
    }
    StatementWord value = node->text;
    if (rule->as == REDDO2D_AS_TRUTH)
    {
        value = s_truths[(json_word_is(value, statement_truth_word(1)) || json_word_is(value, "1")) ? 1u : 0u];
    }
    const unsigned int sign =
        ((rule->as == REDDO2D_AS_COLOR) && (value.length != 0u) && (value.text[0] == '#')) ? 1u : 0u;
    tiled_value(convert, rule->key, (StatementWord){value.text + sign, value.length - sign},
                (node->kind == JSON_STRING) && (rule->as != REDDO2D_AS_TRUTH));
}

// the member `key` of the object at `at` that has children, REDDO2D_NONE for another one
static unsigned int tiled_filled(const Convert *convert, unsigned int at, const char *key)
{
    const unsigned int child = (at != REDDO2D_NONE) ? json_child(convert->tree, at, key) : REDDO2D_NONE;
    return ((child != REDDO2D_NONE) && (convert->tree->nodes[child].next > (child + 1u))) ? child : REDDO2D_NONE;
}

// The lines of the string `text` of a JSON file as statements `line`
static void tiled_lines(const Tiled *tiled, StatementWord text, unsigned int depth)
{
    const Convert *const convert = tiled->convert;
    unsigned int from = 0u;
    unsigned int at = 0u;
    int more = 1;
    while (more)
    {
        // the span lies inside the text. An escape is two bytes, and that of a line end ends the line
        at += (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text.text + at, .cap = text.length - at,
                                       .other = "\\");
        const int ends = at >= text.length;
        const int line_end = !ends && ((at + 1u) < text.length) && (text.text[at + 1u] == 'n');
        if (ends || line_end)
        {
            tiled_begun(convert, depth, tiled_word(tiled, TEXT_LINE));
            mmgr_line_put(convert->out, " \"");
            map_carry_json_shown(convert->out, (StatementWord){text.text + from, (ends ? text.length : at) - from});
            mmgr_line_put(convert->out, "\"\n");
            from = at + 2u;
        }
        more = !ends;
        at += ends ? 0u : 2u;
    }
}

// whether the string `text` of a JSON file has a line end
static int tiled_lined(StatementWord text)
{
    static const char s_end[] = "\\n";
    return EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = text.text, .cap = text.length, .other = s_end,
                      .other_len = 2u, .other_cap = 2u) != 0;
}

// the type of a value that its file does not tell, by its form
static const char *tiled_type(const Tiled *tiled, const JsonNode *node)
{
    const int truth =
        json_word_is(node->text, statement_truth_word(1)) || json_word_is(node->text, statement_truth_word(0));
    const int whole = EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = node->text.text, .cap = node->text.length,
                                 .other = "-0123456789") == node->text.length;
    const unsigned int number = truth ? TEXT_BOOL : (whole ? TEXT_INT : TEXT_FLOAT);
    return tiled_word(tiled, (node->kind == JSON_OBJECT)  ? TEXT_CLASS
                             : (node->kind == JSON_LIST)  ? TEXT_LIST
                             : (node->kind != JSON_VALUE) ? TEXT_STRING
                                                          : number);
}

static void tiled_class(const Tiled *tiled, unsigned int at, unsigned int types, unsigned int depth);

// The property or the item with the value at `value`, after its word. `type` is the word of its type, empty for none,
// and `custom` that of its own type
static void tiled_property(const Tiled *tiled, unsigned int value, StatementWord type, StatementWord custom,
                           unsigned int depth)
{
    const Convert *const convert = tiled->convert;
    const JsonNode *const nodes = convert->tree->nodes;
    const JsonNode *const node = &nodes[value];
    const StatementWord own = (type.length != 0u) ? type : convert_word(tiled_type(tiled, node));
    if (!json_word_is(own, tiled_word(tiled, TEXT_STRING)))
    {
        tiled_value(convert, tiled_word(tiled, TEXT_TYPE), own, 0);
    }
    if (custom.length != 0u)
    {
        tiled_value(convert, tiled_word(tiled, TEXT_PROPERTYTYPE), custom, 1);
    }
    if (node->kind == JSON_OBJECT)
    {
        mmgr_line_put(convert->out, (node->count != 0u) ? " :\n" : "\n");
        if (node->count != 0u)
        {
            tiled_class(tiled, value, REDDO2D_NONE, depth + 1u);
            tiled_ended(tiled, depth);
        }
        return;
    }
    if (node->kind == JSON_LIST)
    {
        mmgr_line_put(convert->out, (node->count != 0u) ? " :\n" : "\n");
        for (unsigned int item = value + 1u; item < node->next; item = nodes[item].next)
        {
            const unsigned int inside = json_child(convert->tree, item, tiled_word(tiled, TEXT_VALUE));
            if ((nodes[item].kind == JSON_OBJECT) && (inside != REDDO2D_NONE))
            {
                tiled_begun(convert, depth + 1u, tiled_word(tiled, TEXT_ITEM));
                tiled_property(tiled, inside, tiled_text(convert, item, tiled_word(tiled, TEXT_TYPE)),
                               tiled_text(convert, item, tiled_word(tiled, TEXT_PROPERTYTYPE)), depth + 1u);
            }
        }
        if (node->count != 0u)
        {
            tiled_ended(tiled, depth);
        }
        return;
    }
    if ((node->kind == JSON_STRING) && tiled_lined(node->text))
    {
        mmgr_line_put(convert->out, " :\n");
        tiled_lines(tiled, node->text, depth + 1u);
        tiled_ended(tiled, depth);
        return;
    }
    tiled_value(convert, tiled_word(tiled, TEXT_VALUE), node->text, node->kind == JSON_STRING);
    mmgr_line_ch(convert->out, '\n');
}

// The members of the object at `at` as properties. `types` is the object with the word of the type of each,
// REDDO2D_NONE for none
static void tiled_class(const Tiled *tiled, unsigned int at, unsigned int types, unsigned int depth)
{
    const Convert *const convert = tiled->convert;
    const JsonNode *const nodes = convert->tree->nodes;
    const StatementWord none = {"", 0u};
    tiled_begun(convert, depth, tiled_word(tiled, TEXT_PROPERTIES));
    mmgr_line_put(convert->out, " :\n");
    for (unsigned int child = at + 1u; child < nodes[at].next; child = nodes[child].next)
    {
        StatementWord type = none;
        for (unsigned int each = (types != REDDO2D_NONE) ? (types + 1u) : 0u;
             (types != REDDO2D_NONE) && (each < nodes[types].next); each = nodes[each].next)
        {
            const int is = (nodes[each].key.length == nodes[child].key.length) &&
                           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = nodes[each].key.text,
                                       .other = nodes[child].key.text, .bytes = nodes[child].key.length) == 0);
            type = is ? nodes[each].text : type;
        }
        tiled_begun(convert, depth + 1u, tiled_word(tiled, TEXT_PROPERTY));
        tiled_value(convert, tiled_word(tiled, TEXT_NAME), nodes[child].key, 1);
        tiled_property(tiled, child, type, none, depth + 1u);
    }
    tiled_ended(tiled, depth);
}

// the properties of the object at `at` in its member `key`
static void tiled_properties(const Tiled *tiled, unsigned int at, const char *key, unsigned int depth)
{
    const Convert *const convert = tiled->convert;
    const JsonNode *const nodes = convert->tree->nodes;
    const unsigned int list = tiled_filled(convert, at, key);
    if (list == REDDO2D_NONE)
    {
        return;
    }
    if (nodes[list].kind == JSON_OBJECT)
    {
        tiled_class(tiled, list, json_child(convert->tree, at, tiled_word(tiled, TEXT_PROPERTYTYPES)), depth);
        return;
    }
    tiled_begun(convert, depth, tiled_word(tiled, TEXT_PROPERTIES));
    mmgr_line_put(convert->out, " :\n");
    for (unsigned int item = list + 1u; item < nodes[list].next; item = nodes[item].next)
    {
        const unsigned int value = json_child(convert->tree, item, tiled_word(tiled, TEXT_VALUE));
        if (value != REDDO2D_NONE)
        {
            tiled_begun(convert, depth + 1u, tiled_word(tiled, TEXT_PROPERTY));
            tiled_value(convert, tiled_word(tiled, TEXT_NAME), tiled_text(convert, item, tiled_word(tiled, TEXT_NAME)),
                        1);
            tiled_property(tiled, value, tiled_text(convert, item, tiled_word(tiled, TEXT_TYPE)),
                           tiled_text(convert, item, tiled_word(tiled, TEXT_PROPERTYTYPE)), depth + 1u);
        }
    }
    tiled_ended(tiled, depth);
}

// The tiles of the member `key` of the object at `at` as rows of its own `width`. The answer is REDDO2D_READ, or a
// refusal of the tiles
static unsigned int tiled_rows(const Tiled *tiled, unsigned int at, const char *key, unsigned int depth)
{
    const Convert *const convert = tiled->convert;
    const unsigned int data = json_child(convert->tree, at, key);
    const unsigned int columns = tiled_count(convert, at, tiled_word(tiled, TEXT_WIDTH));
    const unsigned int rows = tiled_count(convert, at, tiled_word(tiled, TEXT_HEIGHT));
    if (data == REDDO2D_NONE)
    {
        return REDDO2D_READ;
    }
    const JsonNode *const node = &convert->tree->nodes[data];
    if (node->kind != JSON_STRING)
    {
        unsigned int place = 0u;
        unsigned int column = 0u;
        for (StatementWord number = json_number_next(node->text, &place); number.length != 0u;
             number = json_number_next(node->text, &place))
        {
            tiled_depth(convert, (column == 0u) ? depth : 0u);
            mmgr_line_put(convert->out, (column != 0u) ? " " : "");
            (void)mmgr_line_put_n(convert->out, number.text, number.length);
            column = ((column + 1u) >= columns) ? 0u : (column + 1u);
            mmgr_line_put(convert->out, (column == 0u) ? "\n" : "");
        }
        mmgr_line_put(convert->out, (column != 0u) ? "\n" : "");
        return REDDO2D_READ;
    }
    const unsigned long long places = (unsigned long long)columns * rows;
    if ((places == 0ULL) || (places > REDDO2D_MAP_PLACES))
    {
        return REDDO2D_RANGE;
    }
    unsigned int encoding = 0u;
    unsigned int compression = 0u;
    unsigned int answer =
        map_data_coded(tiled_text(convert, tiled->coded, tiled_word(tiled, TEXT_ENCODING)),
                       tiled_text(convert, tiled->coded, tiled_word(tiled, TEXT_COMPRESSION)), &encoding, &compression);
    embed_u32 *const gids = (embed_u32 *)g_platform_guard->temporary_buf_alloc(
        (embed_word)(places * EMBED_SIZEOF(embed_u32)), convert->args->owner);
    if (gids == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    // the bound above holds the places inside an unsigned int
    answer = (answer == REDDO2D_READ)
                 ? map_gids_read(node->text, encoding, compression, gids, (unsigned int)places, convert->args->owner)
                 : answer;
    for (unsigned int place = 0u; (answer == REDDO2D_READ) && (place < (unsigned int)places); place += 1u)
    {
        const unsigned int column = place % columns;
        tiled_depth(convert, (column == 0u) ? depth : 0u);
        mmgr_line_put(convert->out, (column != 0u) ? " " : "");
        mmgr_line_decimal(convert->out, gids[place], 1u);
        mmgr_line_put(convert->out, ((column + 1u) == columns) ? "\n" : "");
    }
    if ((answer == REDDO2D_READ) && (encoding == REDDO2D_MAP_BASE64))
    {
        const StatementWord level = tiled_text(convert, 0u, tiled_word(tiled, TEXT_COMPRESSIONLEVEL));
        answer = map_packed_lines_put(&(MapPacked){.gids = gids,
                                                   .places = (unsigned int)places,
                                                   .compression = compression,
                                                   .level = map_text_level(level, MAP_PACKED_LEVEL),
                                                   .system = MAP_TEXT_SYSTEM,
                                                   .owner = convert->args->owner},
                                      node->text, tiled_word(tiled, TEXT_PACKED), 2u * depth, convert->out);
    }
    g_platform_guard->buf_release(gids, convert->args->owner);
    return answer;
}

// the points of the member `key` of the object at `at` as the statement `key`
static void tiled_points(const Tiled *tiled, unsigned int at, const char *key, unsigned int depth)
{
    const Convert *const convert = tiled->convert;
    const JsonNode *const nodes = convert->tree->nodes;
    const unsigned int list = json_child(convert->tree, at, key);
    if (list == REDDO2D_NONE)
    {
        return;
    }
    tiled_begun(convert, depth, key);
    mmgr_line_ch(convert->out, ' ');
    mmgr_line_put(convert->out, tiled_word(tiled, TEXT_POINTS));
    mmgr_line_put(convert->out, " \"");
    for (unsigned int point = list + 1u; point < nodes[list].next; point = nodes[point].next)
    {
        const StatementWord x = tiled_text(convert, point, tiled_word(tiled, TEXT_X));
        const StatementWord y = tiled_text(convert, point, tiled_word(tiled, TEXT_Y));
        mmgr_line_put(convert->out, (point != (list + 1u)) ? " " : "");
        (void)mmgr_line_put_n(convert->out, x.text, x.length);
        mmgr_line_ch(convert->out, ',');
        (void)mmgr_line_put_n(convert->out, y.text, y.length);
    }
    mmgr_line_put(convert->out, "\"\n");
}

// the numbers of the member `key` of the object at `at` with a comma between two. With `empty` a number below 0 is
// empty
static void tiled_numbers(const Convert *convert, unsigned int at, const char *member, const char *key, int empty)
{
    const unsigned int child = json_child(convert->tree, at, member);
    unsigned int place = 0u;
    if ((child == REDDO2D_NONE) || (convert->tree->nodes[child].kind != JSON_NUMBERS))
    {
        return;
    }
    mmgr_line_ch(convert->out, ' ');
    mmgr_line_put(convert->out, key);
    mmgr_line_put(convert->out, " \"");
    const StatementWord text = convert->tree->nodes[child].text;
    for (StatementWord number = json_number_next(text, &place); number.length != 0u;)
    {
        (void)mmgr_line_put_n(convert->out, number.text, (empty && (number.text[0] == '-')) ? 0u : number.length);
        number = json_number_next(text, &place);
        mmgr_line_put(convert->out, (number.length != 0u) ? "," : "");
    }
    mmgr_line_ch(convert->out, '"');
}

// the keys of the object at `at` in the statement of the record `record`
static void tiled_keys(const Tiled *tiled, unsigned int at, const Reddo2dRuleRecord *record)
{
    const Convert *const convert = tiled->convert;
    const int bare = (record->bare[0] != '\0') && (json_child(convert->tree, at, record->bare) != REDDO2D_NONE);
    for (unsigned int each = 0u; each < record->rules; each += 1u)
    {
        const Reddo2dRule *const rule = &tiled->rules->rules[record->first_rule + each];
        if (rule->made == REDDO2D_MADE_ATTRIBUTE)
        {
            tiled_key(tiled, at, rule, bare);
        }
        else if ((rule->made == REDDO2D_MADE_NUMBERS) || (rule->made == REDDO2D_MADE_CORNERS))
        {
            tiled_numbers(convert, at, rule->member, rule->key, rule->made == REDDO2D_MADE_CORNERS);
        }
    }
}

static unsigned int tiled_statement(Tiled *tiled, unsigned int at, const Reddo2dRuleRecord *record, unsigned int depth);
static int tiled_bodied(const Tiled *tiled, unsigned int at, const Reddo2dRuleRecord *record);

// Whether the object at `at` has a key of the record `record`, EMBED_NULL for none. A layer with no tile still has the
// form of its tiles
static int tiled_keyed(const Tiled *tiled, unsigned int at, const Reddo2dRuleRecord *record)
{
    const unsigned int rules = (record != EMBED_NULL) ? record->rules : 0u;
    int some = 0;
    for (unsigned int each = 0u; !some && (each < rules); each += 1u)
    {
        const Reddo2dRule *const rule = &tiled->rules->rules[record->first_rule + each];
        some = (rule->made == REDDO2D_MADE_ATTRIBUTE) &&
               (json_child(tiled->convert->tree, at, rule->member) != REDDO2D_NONE);
    }
    return some;
}

// whether the member `rule` of the object at `at` gives something to the body of its statement
static int tiled_present(const Tiled *tiled, unsigned int at, const Reddo2dRule *rule)
{
    const Convert *const convert = tiled->convert;
    switch (rule->made)
    {
    case REDDO2D_MADE_PROPERTIES:
    case REDDO2D_MADE_ITEMS:
    case REDDO2D_MADE_FILLED:
        return tiled_filled(convert, at, rule->member) != REDDO2D_NONE;
    case REDDO2D_MADE_CHILD:
    case REDDO2D_MADE_POINTS:
    case REDDO2D_MADE_TILES:
        return json_child(convert->tree, at, rule->member) != REDDO2D_NONE;
    case REDDO2D_MADE_IMAGE:
    case REDDO2D_MADE_LINES:
        return tiled_text(convert, at, rule->member).length != 0u;
    case REDDO2D_MADE_SHAPE:
        return json_word_is(tiled_text(convert, at, rule->member), statement_truth_word(1));
    case REDDO2D_MADE_OWN:
        return convert->tree->nodes[at].next > (at + 1u);
    case REDDO2D_MADE_SAME:
        return tiled_bodied(tiled, at, json_record_named(tiled->rules, rule->other)) ||
               tiled_keyed(tiled, at, json_record_named(tiled->rules, rule->other));
    case REDDO2D_MADE_NUMBERED:
        return (tiled_filled(convert, at, rule->member) != REDDO2D_NONE) ||
               (tiled_filled(convert, at, tiled_word(tiled, TEXT_TILEPROPERTIES)) != REDDO2D_NONE);
    default:
        return 0;
    }
}

// whether a member of the object at `at` gives something to the body of the record `record`, EMBED_NULL for none
static int tiled_bodied(const Tiled *tiled, unsigned int at, const Reddo2dRuleRecord *record)
{
    const unsigned int rules = (record != EMBED_NULL) ? record->rules : 0u;
    int some = 0;
    for (unsigned int each = 0u; !some && (each < rules); each += 1u)
    {
        some = tiled_present(tiled, at, &tiled->rules->rules[record->first_rule + each]);
    }
    return some;
}

// The object at `at` as a statement of the record that the member `rule` names. With no such name the record is that of
// the type of the object. The answer is REDDO2D_READ, or a refusal, which is REDDO2D_UNKNOWN for a type with no record
static unsigned int tiled_thing(Tiled *tiled, unsigned int at, const Reddo2dRule *rule, unsigned int depth)
{
    const Reddo2dRuleRecord *const record =
        (rule->other[0] != '\0') ? json_record_named(tiled->rules, rule->other)
                                 : json_record_typed(tiled->rules, tiled_text(tiled->convert, at, tiled->rules->typed));
    return (record != EMBED_NULL) ? tiled_statement(tiled, at, record, depth) : REDDO2D_UNKNOWN;
}

// each item of the list at `list` as a statement: REDDO2D_READ, or a refusal
static unsigned int tiled_items(Tiled *tiled, unsigned int list, const Reddo2dRule *rule, unsigned int depth)
{
    const JsonNode *const nodes = tiled->convert->tree->nodes;
    unsigned int answer = REDDO2D_READ;
    for (unsigned int item = list + 1u; (answer == REDDO2D_READ) && (item < nodes[list].next); item = nodes[item].next)
    {
        answer = tiled_thing(tiled, item, rule, depth);
    }
    return answer;
}

static unsigned int tiled_tiles(Tiled *tiled, unsigned int at, const Reddo2dRule *rule, const Reddo2dRuleRecord *record,
                                unsigned int depth);

// The member `rule` of the object at `at` into the body of its statement. The answer is REDDO2D_READ, or a refusal
static unsigned int tiled_member(Tiled *tiled, unsigned int at, const Reddo2dRule *rule, unsigned int depth)
{
    const Convert *const convert = tiled->convert;
    const unsigned int child = json_child(convert->tree, at, rule->member);
    const Reddo2dRuleRecord *const record = json_record_named(tiled->rules, rule->other);
    switch (rule->made)
    {
    case REDDO2D_MADE_PROPERTIES:
        tiled_properties(tiled, at, rule->member, depth);
        return REDDO2D_READ;
    case REDDO2D_MADE_ITEMS:
        return tiled_items(tiled, child, rule, depth);
    case REDDO2D_MADE_OWN:
        return tiled_items(tiled, at, rule, depth);
    case REDDO2D_MADE_CHILD:
    case REDDO2D_MADE_FILLED:
        return tiled_thing(tiled, child, rule, depth);
    case REDDO2D_MADE_SAME:
        tiled->coded = at;
        return tiled_thing(tiled, at, rule, depth);
    case REDDO2D_MADE_IMAGE:
        return tiled_thing(tiled, at, rule, depth);
    case REDDO2D_MADE_NUMBERED:
        return (record != EMBED_NULL) ? tiled_tiles(tiled, at, rule, record, depth) : REDDO2D_UNKNOWN;
    case REDDO2D_MADE_TILES:
        return tiled_rows(tiled, at, rule->member, depth);
    case REDDO2D_MADE_POINTS:
        tiled_points(tiled, at, rule->key, depth);
        return REDDO2D_READ;
    case REDDO2D_MADE_SHAPE:
        tiled_begun(convert, depth, rule->key);
        mmgr_line_ch(convert->out, '\n');
        return REDDO2D_READ;
    case REDDO2D_MADE_LINES:
        tiled_lines(tiled, tiled_text(convert, at, rule->member), depth);
        return REDDO2D_READ;
    default:
        return REDDO2D_READ;
    }
}

// the body of the object at `at` in the statement of the record `record`: REDDO2D_READ, or a refusal
static unsigned int tiled_body(Tiled *tiled, unsigned int at, const Reddo2dRuleRecord *record, unsigned int depth)
{
    unsigned int answer = REDDO2D_READ;
    for (unsigned int each = 0u; (answer == REDDO2D_READ) && (each < record->rules); each += 1u)
    {
        const Reddo2dRule *const rule = &tiled->rules->rules[record->first_rule + each];
        answer = tiled_present(tiled, at, rule) ? tiled_member(tiled, at, rule, depth) : answer;
    }
    return answer;
}

// The object at `at` as the statement of the record `record`, with its keys and its body. The answer is REDDO2D_READ,
// or a refusal
static unsigned int tiled_statement(Tiled *tiled, unsigned int at, const Reddo2dRuleRecord *record, unsigned int depth)
{
    const Convert *const convert = tiled->convert;
    const int lone = (record->lone[0] != '\0') && (json_child(convert->tree, at, record->lone) != REDDO2D_NONE);
    const int body = !lone && ((record->body != 0u) || tiled_bodied(tiled, at, record));
    tiled_begun(convert, depth, record->name);
    tiled_keys(tiled, at, record);
    mmgr_line_put(convert->out, body ? " :\n" : "\n");
    const unsigned int answer = body ? tiled_body(tiled, at, record, depth + 1u) : REDDO2D_READ;
    if (body)
    {
        tiled_ended(tiled, depth);
    }
    return answer;
}

// The tile at `at` of the tileset at `tileset`, REDDO2D_NONE for one that has properties alone. `id` is the name of its
// member in a file with an object of tiles. That file has the properties of the tiles in the tileset
static unsigned int tiled_tile(Tiled *tiled, unsigned int tileset, unsigned int at, const Reddo2dRuleRecord *record,
                               StatementWord id, unsigned int depth)
{
    const Convert *const convert = tiled->convert;
    const JsonNode *const nodes = convert->tree->nodes;
    unsigned int answer = REDDO2D_READ;
    tiled_begun(convert, depth, record->name);
    if (id.length != 0u)
    {
        tiled_value(convert, tiled_word(tiled, TEXT_ID), id, 0);
    }
    if (at != REDDO2D_NONE)
    {
        tiled_keys(tiled, at, record);
    }
    mmgr_line_put(convert->out, " :\n");
    const char *const lists[2] = {tiled_word(tiled, TEXT_TILEPROPERTIES), tiled_word(tiled, TEXT_TILEPROPERTYTYPES)};
    unsigned int found[2] = {REDDO2D_NONE, REDDO2D_NONE};
    for (unsigned int which = 0u; (id.length != 0u) && (which < 2u); which += 1u)
    {
        const unsigned int list = json_child(convert->tree, tileset, lists[which]);
        for (unsigned int child = (list != REDDO2D_NONE) ? (list + 1u) : 0u;
             (list != REDDO2D_NONE) && (child < nodes[list].next); child = nodes[child].next)
        {
            const int is = (nodes[child].key.length == id.length) &&
                           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = nodes[child].key.text, .other = id.text,
                                       .bytes = id.length) == 0);
            found[which] = is ? child : found[which];
        }
    }
    if ((found[0] != REDDO2D_NONE) && (nodes[found[0]].count != 0u))
    {
        tiled_class(tiled, found[0], found[1], depth + 1u);
    }
    answer = (at != REDDO2D_NONE) ? tiled_body(tiled, at, record, depth + 1u) : answer;
    tiled_ended(tiled, depth);
    return answer;
}

// The tiles of the tileset at `at` in its member `rule`, each a statement of the record `record`. An early file has
// them by their numbers, and the properties of each in the tileset. The answer is REDDO2D_READ, or a refusal
static unsigned int tiled_tiles(Tiled *tiled, unsigned int at, const Reddo2dRule *rule, const Reddo2dRuleRecord *record,
                                unsigned int depth)
{
    const Convert *const convert = tiled->convert;
    const JsonNode *const nodes = convert->tree->nodes;
    const StatementWord none = {"", 0u};
    const unsigned int tiles = tiled_filled(convert, at, rule->member);
    const unsigned int flags = tiled_filled(convert, at, tiled_word(tiled, TEXT_TILEPROPERTIES));
    unsigned int answer = REDDO2D_READ;
    for (unsigned int tile = (tiles != REDDO2D_NONE) ? (tiles + 1u) : 0u;
         (answer == REDDO2D_READ) && (tiles != REDDO2D_NONE) && (tile < nodes[tiles].next); tile = nodes[tile].next)
    {
        answer =
            tiled_tile(tiled, at, tile, record, (nodes[tiles].kind == JSON_OBJECT) ? nodes[tile].key : none, depth);
    }
    for (unsigned int flag = (flags != REDDO2D_NONE) ? (flags + 1u) : 0u;
         (answer == REDDO2D_READ) && (flags != REDDO2D_NONE) && (flag < nodes[flags].next); flag = nodes[flag].next)
    {
        // a tile with a member of its own has its properties there
        int known = 0;
        for (unsigned int tile = (tiles != REDDO2D_NONE) ? (tiles + 1u) : 0u;
             !known && (tiles != REDDO2D_NONE) && (tile < nodes[tiles].next); tile = nodes[tile].next)
        {
            known = (nodes[tile].key.length == nodes[flag].key.length) &&
                    (EMBED_CALL(memor.cmp, MemoriaCfg, .src = nodes[tile].key.text, .other = nodes[flag].key.text,
                                .bytes = nodes[flag].key.length) == 0);
        }
        answer = known ? answer : tiled_tile(tiled, at, REDDO2D_NONE, record, nodes[flag].key, depth);
    }
    return answer;
}

// a note for each member that the ruleset does not have, as the map text has no key for it
static void tiled_unknown_noted(const Convert *convert)
{
    const JsonNode *const nodes = convert->tree->nodes;
    for (unsigned int at = 0u; at < convert->tree->count; at += 1u)
    {
        // an early file has an object in the place of a list, and its members have names of their own
        const int listed = (nodes[at].key.length != 0u) && (nodes[at].rule != EMBED_NULL) &&
                           (nodes[at].rule->kind == REDDO2D_JSON_LIST);
        for (unsigned int child = at + 1u; !listed && (nodes[at].record != EMBED_NULL) && (child < nodes[at].next);
             child = nodes[child].next)
        {
            if (nodes[child].rule == EMBED_NULL)
            {
                convert_noted(convert, nodes[child].key, "reddo2d.note.tiled-member");
            }
        }
    }
}

unsigned int convert_tiled_put(Convert *convert)
{
    static const char s_ruleset[] = "tiled_text";
    const Reddo2dRuleRecord *const from = convert->tree->nodes[0].record;
    Reddo2dRules rules;
    void *cell = EMBED_NULL;
    unsigned int line = 0u;
    tiled_unknown_noted(convert);
    unsigned int answer = EMBED_CALL(reddo2d_rules.bundled, Reddo2dRulesCfg, .name = s_ruleset, .rules = &rules,
                                     .owner = convert->args->owner, .cell_out = &cell, .line_out = &line);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    Tiled tiled = {.convert = convert, .rules = &rules, .coded = 0u};
    const int worded = (rules.words_count == 1u) && (rules.words[0].count == TEXT_WORDS);
    // the root has the name of its record in the ruleset of the JSON file
    const Reddo2dRuleRecord *const record =
        (worded && (from != EMBED_NULL)) ? json_record_named(&rules, from->name) : EMBED_NULL;
    const int root = (record != EMBED_NULL) && json_word_is(convert_word(record->at), tiled_word(&tiled, TEXT_ROOT));
    answer = root ? tiled_statement(&tiled, 0u, record, 0u) : REDDO2D_UNKNOWN;
    g_platform_guard->buf_release(cell, convert->args->owner);
    return ((answer == REDDO2D_READ) && !mmgr_line_ok(convert->out)) ? REDDO2D_TOO_LARGE : answer;
}

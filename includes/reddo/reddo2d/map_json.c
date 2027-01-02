// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_json.c: the XML file of a map text as a tree of JSON (map_json.h). The members of each thing are in the ruleset
// of the JSON files of Tiled, in the order of their names. Each row there tells where its value comes from (rules.h).
//
// The build runs two times over the file. The first run counts the nodes and makes the strings, and the second one
// fills the nodes with them. The strings lie in one text, which can move while it grows. Thus the first run keeps the
// place of the end of each one
#include "map_json.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "json_text_internal.h"
#include "map_text_internal.h"
#include "memoria_operor/memoria_operor.h"

// the words of the XML file, each at its code in the table of the ruleset
#define TILED_ROOT 0u
#define TILED_PROPERTIES 1u
#define TILED_PROPERTY 2u
#define TILED_ITEM 3u
#define TILED_NAME 4u
#define TILED_PROPERTYTYPE 5u
#define TILED_TYPE 6u
#define TILED_VALUE 7u
#define TILED_STRING 8u
#define TILED_CLASS 9u
#define TILED_LIST 10u
#define TILED_INT 11u
#define TILED_FLOAT 12u
#define TILED_OBJECT 13u
#define TILED_BOOL 14u
#define TILED_IMAGE 15u
#define TILED_POINTS 16u
#define TILED_DATA 17u
#define TILED_CHUNK 18u
#define TILED_X 19u
#define TILED_Y 20u
#define TILED_WIDTH 21u
#define TILED_HEIGHT 22u
#define TILED_ENCODING 23u
#define TILED_BASE64 24u
#define TILED_TILE 25u
#define TILED_GID 26u
#define TILED_INFINITE 27u
#define TILED_ID 28u
#define TILED_WORDS 29u

// A build: the file, the tree, the text of the strings, and the place of the end of each. `bytes` and `ends` have those
// two in the second run, and `at` is the place of the next string. `infinite` is 1 for a map with chunks.
//
// `root` is the node of the root. `coded` is the element with the encoding of the chunk that the build is in,
// REDDO2D_NONE for none
typedef struct
{
    const Reddo2dRules *rules;
    const Reddo2dXml *xml;
    JsonTree *tree;
    PlatformText words;
    PlatformText spans;
    const char *bytes;
    const unsigned int *ends;
    unsigned int at;
    int infinite;
    unsigned int root;
    unsigned int coded;
    const CellOwner *owner;
    unsigned int answer;
} MapJson;

static StatementWord json_none(void)
{
    return (StatementWord){"", 0u};
}

static StatementWord json_constant(const char *text)
{
    // a word of this file is short
    return (StatementWord){
        text, (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = REDDO2D_RULE_BYTES)};
}

// the word `code` of the XML file, a TILED_*
static const char *json_word(const MapJson *json, unsigned int code)
{
    return json->rules->words[0].words[code];
}

static StatementWord json_key(const MapJson *json, unsigned int code)
{
    return json_constant(json_word(json, code));
}

// The string that ends here: its bytes in the second run, and none in the first one. The first run keeps the place of
// its end
static StatementWord json_made(MapJson *json)
{
    json->at += 1u;
    if (json->bytes != EMBED_NULL)
    {
        const unsigned int from = (json->at > 1u) ? json->ends[json->at - 2u] : 0u;
        return (StatementWord){json->bytes + from, json->ends[json->at - 1u] - from};
    }
    // the strings are below REDDO2D_FILE_BYTES, the bound of their text
    const unsigned int end = (unsigned int)statement_put_bytes(&json->words.line);
    // Explicit cast reads the place as its bytes, which the second run copies back
    (void)mmgr_line_put_n(&json->spans.line, (const char *)&end, EMBED_SIZEOF(end));
    return json_none();
}

// the code point `code` as the escape of JSON, two of them past 16 bits
static void json_escape_put(VerbaLinea *out, unsigned int code)
{
    const unsigned int high = code - 0x10000u;
    if (code >= 0x10000u)
    {
        mmgr_line_put(out, "\\u");
        mmgr_line_hex(out, 0xd800u + (high >> 10u), 4u);
    }
    mmgr_line_put(out, "\\u");
    mmgr_line_hex(out, (code >= 0x10000u) ? (0xdc00u + (high & 0x3ffu)) : code, 4u);
}

// The `length` bytes at `text` as a string of a text of JSON onto `out`. A quote and a sign `&` are entities there.
// Each character that is not ASCII is its escape, as Tiled has it
static void json_string_made(VerbaLinea *out, const char *text, unsigned int length)
{
    static const char s_plain[] =
        " !#$%'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[]^_`abcdefghijklmnopqrstuvwxyz"
        "{|}~";
    static const struct
    {
        char byte;
        const char *word;
    } s_words[] = {{'"', "&quot;"}, {'&', "&amp;"}, {'\\', "\\\\"}, {'\n', "\\n"},
                   {'\r', "\\r"},   {'\t', "\\t"},  {'\b', "\\b"},  {'\f', "\\f"}};
    unsigned int at = 0u;
    while (at < length)
    {
        // the span lies inside the text
        const unsigned int plain = (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = text + at,
                                                            .cap = length - at, .other = s_plain);
        (void)mmgr_line_put_n(out, text + at, plain);
        at += plain;
        if (at == length)
        {
            break;
        }
        const unsigned char byte = (unsigned char)text[at];
        const char *word = EMBED_NULL;
        for (unsigned int each = 0u; each < (EMBED_SIZEOF(s_words) / EMBED_SIZEOF(s_words[0])); each += 1u)
        {
            word = (text[at] == s_words[each].byte) ? s_words[each].word : word;
        }
        // the first byte of a character tells the count of its bytes, and each other one has 6 bits
        const unsigned int more = (byte >= 0xf0u) ? 3u : ((byte >= 0xe0u) ? 2u : ((byte >= 0xc0u) ? 1u : 0u));
        unsigned int code =
            (more == 3u) ? (byte & 7u) : ((more == 2u) ? (byte & 15u) : ((more == 1u) ? (byte & 31u) : byte));
        for (unsigned int each = 1u; (each <= more) && ((at + each) < length); each += 1u)
        {
            code = (code << 6u) | ((unsigned int)(unsigned char)text[at + each] & 0x3fu);
        }
        if (word != EMBED_NULL)
        {
            mmgr_line_put(out, word);
        }
        else
        {
            json_escape_put(out, code);
        }
        at += 1u + more;
    }
}

// The piece `piece` of the file as a string, after the word `before`
static StatementWord json_piece(MapJson *json, Reddo2dXmlPiece piece, const char *before, unsigned int cdata)
{
    if (json->bytes == EMBED_NULL)
    {
        char *const cell = (char *)g_platform_guard->temporary_buf_alloc((embed_word)piece.length + 1u, json->owner);
        const unsigned int length =
            (cell != EMBED_NULL) ? EMBED_CALL(reddo2d_xml.unescaped, Reddo2dXmlCfg, .xml_read = json->xml,
                                              .piece = piece, .cdata = cdata, .out = cell, .room = piece.length + 1u)
                                 : REDDO2D_NONE;
        if (length == REDDO2D_NONE)
        {
            json->answer = (cell == EMBED_NULL) ? REDDO2D_NO_CELL : REDDO2D_MARKUP;
        }
        mmgr_line_put(&json->words.line, before);
        json_string_made(&json->words.line, (length != REDDO2D_NONE) ? cell : "",
                         (length != REDDO2D_NONE) ? length : 0u);
        if (cell != EMBED_NULL)
        {
            g_platform_guard->buf_release(cell, json->owner);
        }
    }
    return json_made(json);
}

// the attribute `name` of the element at `node` into `piece`: 1, or 0 for none
static int json_attribute(const MapJson *json, unsigned int node, const char *name, Reddo2dXmlPiece *piece)
{
    const unsigned int at = (node != REDDO2D_NONE) ? EMBED_CALL(reddo2d_xml.attribute, Reddo2dXmlCfg,
                                                                .xml_read = json->xml, .node = node, .name = name)
                                                   : REDDO2D_NONE;
    if (at != REDDO2D_NONE)
    {
        *piece = json->xml->attributes[at].value;
    }
    return at != REDDO2D_NONE;
}

static StatementWord json_raw(const MapJson *json, Reddo2dXmlPiece piece)
{
    return (StatementWord){json->xml->text + piece.at, piece.length};
}

// The next element `name` inside the element `holder` after the node `after`, which is `holder` for the first one.
// REDDO2D_NONE is none
static unsigned int json_element(const MapJson *json, unsigned int holder, unsigned int after, const char *name)
{
    const Reddo2dXmlNode *const nodes = json->xml->nodes;
    unsigned int at = (after == holder) ? (holder + 1u) : nodes[after].end;
    while (at < nodes[holder].end)
    {
        if ((nodes[at].kind != REDDO2D_XML_TEXT) &&
            EMBED_CALL(reddo2d_xml.is, Reddo2dXmlCfg, .xml_read = json->xml, .piece = nodes[at].name, .name = name))
        {
            return at;
        }
        at = nodes[at].end;
    }
    return REDDO2D_NONE;
}

// The element inside `node` that holds the last name of `path`, which is `node` for a path of one name. `a/b` is a `b`
// inside an `a`. That last name goes into `last`. The answer is REDDO2D_NONE where an element of the path is away
static unsigned int json_held(const MapJson *json, unsigned int node, const char *path, const char **last)
{
    char word[REDDO2D_RULE_BYTES];
    *last = path;
    const char *slash =
        EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = path,
                   .cap = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = path, .cap = REDDO2D_RULE_BYTES), .byte = '/');
    if (slash == EMBED_NULL)
    {
        return node;
    }
    VerbaLinea line = mmgr_line_over(word, EMBED_SIZEOF(word));
    // the mark lies inside the path
    (void)mmgr_line_put_n(&line, path, (embed_word)(slash - path));
    (void)mmgr_line_finish(&line);
    *last = slash + 1;
    return json_element(json, node, node, word);
}

// the text of the element at `node`, REDDO2D_NONE for one with no text
static unsigned int json_text_node(const MapJson *json, unsigned int node)
{
    const Reddo2dXmlNode *const nodes = json->xml->nodes;
    unsigned int at = node + 1u;
    while ((at < nodes[node].end) && (nodes[at].kind != REDDO2D_XML_TEXT))
    {
        at = nodes[at].end;
    }
    return (at < nodes[node].end) ? at : REDDO2D_NONE;
}

// Whether `text` is a number in the form of JSON: a digit at its end, and no 0 before its first digit
static int json_numbered(StatementWord text)
{
    double number = 0.0;
    const unsigned int sign = ((text.length != 0u) && (text.text[0] == '-')) ? 1u : 0u;
    const StatementWord own = {text.text + sign, text.length - sign};
    const embed_word whole =
        EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = own.text, .cap = own.length, .other = "0123456789");
    const int zero = (whole > 1u) && (own.text[0] == '0');
    return (whole != 0u) && !zero && (own.text[own.length - 1u] >= '0') && (own.text[own.length - 1u] <= '9') &&
           (statement_number(text, &number) == REDDO2D_READ);
}

// The value `piece` as a member with the name `key`: what it is comes from `as`. A text that is no such value stays a
// string, and thus the file is JSON with each value of the map
static void json_value_put(MapJson *json, StatementWord key, Reddo2dXmlPiece piece, unsigned int as)
{
    const StatementWord raw = json_raw(json, piece);
    const int truth = statement_word_is(raw, "1") || statement_word_is(raw, statement_truth_word(1));
    const int untrue = statement_word_is(raw, "0") || statement_word_is(raw, statement_truth_word(0));
    const int none = raw.length == 0u;
    if ((as == REDDO2D_AS_NUMBER) && (none || json_numbered(raw)))
    {
        (void)json_node_put(json->tree, JSON_VALUE, key, none ? json_constant("0") : raw);
    }
    else if ((as == REDDO2D_AS_TRUTH) && (none || truth || untrue))
    {
        (void)json_node_put(json->tree, JSON_VALUE, key, json_constant(statement_truth_word(truth)));
    }
    else
    {
        const int bare = (as == REDDO2D_AS_COLOR) && ((raw.length == 0u) || (raw.text[0] != '#'));
        (void)json_node_put(json->tree, JSON_STRING, key, json_piece(json, piece, bare ? "#" : "", 0u));
    }
}

static void json_property_put(MapJson *json, unsigned int node, StatementWord key);

// the members of the class at `node` as one object with the name `key`
static void json_class_put(MapJson *json, unsigned int node, StatementWord key)
{
    const unsigned int list = json_element(json, node, node, json_word(json, TILED_PROPERTIES));
    const unsigned int own = json_node_put(json->tree, JSON_OBJECT, key, json_none());
    unsigned int count = 0u;
    const char *const property = json_word(json, TILED_PROPERTY);
    for (unsigned int at = (list != REDDO2D_NONE) ? json_element(json, list, list, property) : REDDO2D_NONE;
         at != REDDO2D_NONE; at = json_element(json, list, at, property))
    {
        Reddo2dXmlPiece name = {0u, 0u, 0u};
        (void)json_attribute(json, at, json_word(json, TILED_NAME), &name);
        json_property_put(json, at, json_piece(json, name, "", 0u));
        count += 1u;
    }
    json_node_ended(json->tree, own, count);
}

// the type of the property at `node`
static StatementWord json_property_type(const MapJson *json, unsigned int node)
{
    Reddo2dXmlPiece type;
    return json_attribute(json, node, json_word(json, TILED_TYPE), &type) ? json_raw(json, type)
                                                                          : json_key(json, TILED_STRING);
}

static void json_typed_put(MapJson *json, unsigned int node, int named);

// The value of the property at `node` with the name `key`
static void json_property_put(MapJson *json, unsigned int node, StatementWord key)
{
    const StatementWord type = json_property_type(json, node);
    if (statement_word_is(type, json_word(json, TILED_CLASS)))
    {
        json_class_put(json, node, key);
        return;
    }
    if (statement_word_is(type, json_word(json, TILED_LIST)))
    {
        const unsigned int own = json_node_put(json->tree, JSON_LIST, key, json_none());
        unsigned int count = 0u;
        const char *const name = json_word(json, TILED_ITEM);
        for (unsigned int item = json_element(json, node, node, name); item != REDDO2D_NONE;
             item = json_element(json, node, item, name))
        {
            json_typed_put(json, item, 0);
            count += 1u;
        }
        json_node_ended(json->tree, own, count);
        return;
    }
    const int number = statement_word_is(type, json_word(json, TILED_INT)) ||
                       statement_word_is(type, json_word(json, TILED_FLOAT)) ||
                       statement_word_is(type, json_word(json, TILED_OBJECT));
    const unsigned int as =
        number ? REDDO2D_AS_NUMBER
               : (statement_word_is(type, json_word(json, TILED_BOOL)) ? REDDO2D_AS_TRUTH : REDDO2D_AS_STRING);
    const unsigned int text = json_text_node(json, node);
    Reddo2dXmlPiece piece = {0u, 0u, 0u};
    unsigned int cdata = 0u;
    if (!json_attribute(json, node, json_word(json, TILED_VALUE), &piece) && (text != REDDO2D_NONE))
    {
        piece = json->xml->nodes[text].text;
        cdata = json->xml->nodes[text].cdata;
    }
    if (as == REDDO2D_AS_STRING)
    {
        (void)json_node_put(json->tree, JSON_STRING, key, json_piece(json, piece, "", cdata));
    }
    else
    {
        json_value_put(json, key, piece, as);
    }
}

// The property or the item at `node` as an object with its type and its value. `named` is 1 for one with a name
static void json_typed_put(MapJson *json, unsigned int node, int named)
{
    Reddo2dXmlPiece piece = {0u, 0u, 0u};
    const unsigned int own = json_node_put(json->tree, JSON_OBJECT, json_none(), json_none());
    unsigned int count = 2u;
    if (named)
    {
        (void)json_attribute(json, node, json_word(json, TILED_NAME), &piece);
        (void)json_node_put(json->tree, JSON_STRING, json_key(json, TILED_NAME), json_piece(json, piece, "", 0u));
        count += 1u;
    }
    if (json_attribute(json, node, json_word(json, TILED_PROPERTYTYPE), &piece))
    {
        (void)json_node_put(json->tree, JSON_STRING, json_key(json, TILED_PROPERTYTYPE),
                            json_piece(json, piece, "", 0u));
        count += 1u;
    }
    (void)json_node_put(json->tree, JSON_STRING, json_key(json, TILED_TYPE), json_property_type(json, node));
    json_property_put(json, node, json_key(json, TILED_VALUE));
    json_node_ended(json->tree, own, count);
}

static void json_record_put(MapJson *json, unsigned int node, StatementWord key, const Reddo2dRuleRecord *record,
                            unsigned int whole);

// whether the record `record` is that of a root
static int json_rooted(const MapJson *json, const Reddo2dRuleRecord *record)
{
    return statement_word_is(json_constant(record->at), json_word(json, TILED_ROOT));
}

// Whether the element at `node` has more than its number and its properties. A JSON file of Tiled before version 1.2
// has a list of its own for the properties of the tiles. Thus it leaves a tile out that has no more
static int json_more(const MapJson *json, unsigned int node)
{
    const Reddo2dXmlNode *const element = &json->xml->nodes[node];
    Reddo2dXmlPiece piece;
    const unsigned int numbered = json_attribute(json, node, json_word(json, TILED_ID), &piece) ? 1u : 0u;
    int more = element->attributes > numbered;
    for (unsigned int at = node + 1u; !more && (at < element->end); at = json->xml->nodes[at].end)
    {
        more = (json->xml->nodes[at].kind != REDDO2D_XML_TEXT) &&
               !EMBED_CALL(reddo2d_xml.is, Reddo2dXmlCfg, .xml_read = json->xml, .piece = json->xml->nodes[at].name,
                           .name = json_word(json, TILED_PROPERTIES));
    }
    return more;
}

// the value of the attribute `code` of the element at `node` as the name of a member
static StatementWord json_member_name(MapJson *json, unsigned int node, unsigned int code)
{
    Reddo2dXmlPiece piece = {0u, 0u, 0u};
    (void)json_attribute(json, node, json_word(json, code), &piece);
    return json_piece(json, piece, "", 0u);
}

// The things of the member `rule` in the element at `node` as the object `key`, where the number of each is the name of
// its member. The answer is 1, or 0 for no such thing
static unsigned int json_numbered_put(MapJson *json, unsigned int node, StatementWord key, const Reddo2dRule *rule)
{
    const Reddo2dRuleRecord *const record = json_record_named(json->rules, rule->other);
    unsigned int own = REDDO2D_NONE;
    unsigned int count = 0u;
    for (unsigned int at = json_element(json, node, node, rule->named); at != REDDO2D_NONE;
         at = json_element(json, node, at, rule->named))
    {
        if (json_more(json, at))
        {
            own = (count == 0u) ? json_node_put(json->tree, JSON_OBJECT, key, json_none()) : own;
            json_record_put(json, at, json_member_name(json, at, TILED_ID), record, rule->whole);
            count += 1u;
        }
    }
    if (count != 0u)
    {
        json_node_ended(json->tree, own, count);
    }
    return (count != 0u) ? 1u : 0u;
}

// The items of the member `rule` in the element at `node` as the list `key`. The answer is 1, or 0 for no list. A
// member with an `else` has a list with no item too
static unsigned int json_items_put(MapJson *json, unsigned int node, StatementWord key, const Reddo2dRule *rule)
{
    const Reddo2dRuleRecord *const record = json_record_named(json->rules, rule->other);
    const char *item = EMBED_NULL;
    const unsigned int holder = json_held(json, node, rule->named, &item);
    unsigned int at = (holder != REDDO2D_NONE) ? json_element(json, holder, holder, item) : REDDO2D_NONE;
    if ((at == REDDO2D_NONE) && (rule->fallen.text == EMBED_NULL))
    {
        return 0u;
    }
    const unsigned int own = json_node_put(json->tree, JSON_LIST, key, json_none());
    unsigned int count = 0u;
    while (at != REDDO2D_NONE)
    {
        json_record_put(json, at, json_none(), record, rule->whole);
        at = json_element(json, holder, at, item);
        count += 1u;
    }
    json_node_ended(json->tree, own, count);
    return 1u;
}

// The layers inside the element at `node` as the list `key`. A layer is an element with the name of a record that goes
// into that list
static void json_layers_put(MapJson *json, unsigned int node, StatementWord key)
{
    const Reddo2dXmlNode *const nodes = json->xml->nodes;
    const unsigned int own = json_node_put(json->tree, JSON_LIST, key, json_none());
    unsigned int count = 0u;
    for (unsigned int at = node + 1u; at < nodes[node].end; at = nodes[at].end)
    {
        for (unsigned int each = 0u; (nodes[at].kind != REDDO2D_XML_TEXT) && (each < json->rules->records_count);
             each += 1u)
        {
            const Reddo2dRuleRecord *const record = &json->rules->records[each];
            if (statement_word_is(key, record->other) && !json_rooted(json, record) &&
                EMBED_CALL(reddo2d_xml.is, Reddo2dXmlCfg, .xml_read = json->xml, .piece = nodes[at].name,
                           .name = record->name))
            {
                json_record_put(json, at, json_none(), record, 0u);
                count += 1u;
            }
        }
    }
    json_node_ended(json->tree, own, count);
}

// the points of the element `name` of the object at `node` as the list `key`: 1, or 0 for an object with no such
// element
static unsigned int json_points_put(MapJson *json, unsigned int node, StatementWord key, const char *name)
{
    Reddo2dXmlPiece piece = {0u, 0u, 0u};
    const unsigned int shape = json_element(json, node, node, name);
    if ((shape == REDDO2D_NONE) || !json_attribute(json, shape, json_word(json, TILED_POINTS), &piece))
    {
        return 0u;
    }
    const StatementWord text = json_raw(json, piece);
    const unsigned int own = json_node_put(json->tree, JSON_LIST, key, json_none());
    unsigned int count = 0u;
    unsigned int at = 0u;
    for (StatementWord x = json_number_next(text, &at); x.length != 0u; x = json_number_next(text, &at))
    {
        const StatementWord y = json_number_next(text, &at);
        const unsigned int point = json_node_put(json->tree, JSON_OBJECT, json_none(), json_none());
        (void)json_node_put(json->tree, JSON_VALUE, json_key(json, TILED_X), x);
        (void)json_node_put(json->tree, JSON_VALUE, json_key(json, TILED_Y), (y.length != 0u) ? y : json_constant("0"));
        json_node_ended(json->tree, point, 2u);
        count += 1u;
    }
    json_node_ended(json->tree, own, count);
    return 1u;
}

// whether the element `data` has its tiles as packed bytes
static int json_packed(const MapJson *json, unsigned int data)
{
    Reddo2dXmlPiece piece;
    return json_attribute(json, data, json_word(json, TILED_ENCODING), &piece) &&
           statement_word_is(json_raw(json, piece), json_word(json, TILED_BASE64));
}

// The tiles of the element at `node`, `data` or a chunk, as the member `data`. `coded` is the element with the encoding
static void json_tiles_put(MapJson *json, unsigned int node, unsigned int coded)
{
    Reddo2dXmlPiece piece;
    const unsigned int text = json_text_node(json, node);
    const int coding = json_attribute(json, coded, json_word(json, TILED_ENCODING), &piece);
    const int packed = json_packed(json, coded);
    if (coding)
    {
        StatementWord data = (text != REDDO2D_NONE) ? json_raw(json, json->xml->nodes[text].text) : json_none();
        if (packed)
        {
            // each span lies inside the text
            const unsigned int front = (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = data.text,
                                                                .cap = data.length, .other = " \t\r\n");
            data = (StatementWord){data.text + front, data.length - front};
            data.length = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = data.text,
                                                   .cap = data.length, .other = " \t\r\n");
        }
        (void)json_node_put(json->tree, packed ? JSON_STRING : JSON_NUMBERS, json_key(json, TILED_DATA), data);
        return;
    }
    // the oldest form has an element for each tile
    const char *const name = json_word(json, TILED_TILE);
    for (unsigned int tile = json_element(json, node, node, name);
         (json->bytes == EMBED_NULL) && (tile != REDDO2D_NONE); tile = json_element(json, node, tile, name))
    {
        const StatementWord gid =
            json_attribute(json, tile, json_word(json, TILED_GID), &piece) ? json_raw(json, piece) : json_constant("0");
        (void)mmgr_line_put_n(&json->words.line, gid.text, gid.length);
        mmgr_line_ch(&json->words.line, ' ');
    }
    (void)json_node_put(json->tree, JSON_NUMBERS, json_key(json, TILED_DATA), json_made(json));
}

// The member `rule` of the tile layer or the chunk at `node` that its data gives: the count of it. The tiles of an
// infinite map are in its chunks alone
static unsigned int json_data_put(MapJson *json, unsigned int node, const Reddo2dRule *rule)
{
    if ((rule->made == REDDO2D_MADE_TILES) && (json->coded != REDDO2D_NONE))
    {
        json_tiles_put(json, node, json->coded);
        return 1u;
    }
    Reddo2dXmlPiece piece = {0u, 0u, 0u};
    const unsigned int data = json_element(json, node, node, json_word(json, TILED_DATA));
    if (data == REDDO2D_NONE)
    {
        return 0u;
    }
    if (rule->made == REDDO2D_MADE_TILES)
    {
        if (!json->infinite)
        {
            json_tiles_put(json, data, data);
        }
        return json->infinite ? 0u : 1u;
    }
    if (!json_packed(json, data))
    {
        return 0u;
    }
    // Tiled has an empty compression for packed tiles with none
    const int has = json_attribute(json, data, rule->named, &piece);
    (void)json_node_put(json->tree, JSON_STRING, json_constant(rule->member),
                        has ? json_piece(json, piece, "", 0u) : json_none());
    return 1u;
}

// The next chunk of the element `data` after the node `after`, which is REDDO2D_NONE for the first one. The answer is
// REDDO2D_NONE for none
static unsigned int json_chunk(const MapJson *json, unsigned int data, unsigned int after)
{
    return (data != REDDO2D_NONE)
               ? json_element(json, data, (after != REDDO2D_NONE) ? after : data, json_word(json, TILED_CHUNK))
               : REDDO2D_NONE;
}

// the chunks of the tile layer at `node` as the member `rule`: 1, or 0 for a map with none
static unsigned int json_chunks_put(MapJson *json, unsigned int node, StatementWord key, const Reddo2dRule *rule)
{
    const Reddo2dRuleRecord *const record = json_record_named(json->rules, rule->other);
    const unsigned int data = json_element(json, node, node, json_word(json, TILED_DATA));
    if (!json->infinite)
    {
        return 0u;
    }
    const unsigned int own = json_node_put(json->tree, JSON_LIST, key, json_none());
    unsigned int count = 0u;
    json->coded = data;
    for (unsigned int chunk = json_chunk(json, data, REDDO2D_NONE); chunk != REDDO2D_NONE;
         chunk = json_chunk(json, data, chunk))
    {
        json_record_put(json, chunk, json_none(), record, rule->whole);
        count += 1u;
    }
    json->coded = REDDO2D_NONE;
    json_node_ended(json->tree, own, count);
    return 1u;
}

// The number `rule` of the size and the start of the tile layer at `node`. An infinite map has them from its chunks.
// The answer is the count of the members
static unsigned int json_bounds_put(MapJson *json, unsigned int node, const Reddo2dRule *rule)
{
    Reddo2dXmlPiece piece = {0u, 0u, 0u};
    if (!json->infinite)
    {
        const int has = json_attribute(json, node, rule->named, &piece);
        if (has)
        {
            json_value_put(json, json_constant(rule->member), piece, REDDO2D_AS_NUMBER);
        }
        return has ? 1u : 0u;
    }
    static const unsigned int s_axes[2][2] = {{TILED_X, TILED_WIDTH}, {TILED_Y, TILED_HEIGHT}};
    const unsigned int down = ((rule->made == REDDO2D_MADE_TOP) || (rule->made == REDDO2D_MADE_HIGH)) ? 1u : 0u;
    const unsigned int data = json_element(json, node, node, json_word(json, TILED_DATA));
    double low = 0.0;
    double high = 0.0;
    int some = 0;
    for (unsigned int chunk = json_chunk(json, data, REDDO2D_NONE); chunk != REDDO2D_NONE;
         chunk = json_chunk(json, data, chunk))
    {
        double numbers[2] = {0.0, 0.0};
        for (unsigned int each = 0u; each < 2u; each += 1u)
        {
            if (json_attribute(json, chunk, json_word(json, s_axes[down][each]), &piece))
            {
                (void)statement_number(json_raw(json, piece), &numbers[each]);
            }
        }
        low = (!some || (numbers[0] < low)) ? numbers[0] : low;
        high = (!some || ((numbers[0] + numbers[1]) > high)) ? (numbers[0] + numbers[1]) : high;
        some = 1;
    }
    if (json->bytes == EMBED_NULL)
    {
        const int start = (rule->made == REDDO2D_MADE_LEFT) || (rule->made == REDDO2D_MADE_TOP);
        mmgr_line_general(&json->words.line, start ? low : (high - low), 15u, 0u, EMBED_FALSE);
    }
    (void)json_node_put(json->tree, JSON_VALUE, json_constant(rule->member), json_made(json));
    return 1u;
}

// the corners `piece` of a tile, a number or nothing for each, as a list whose empty places are -1
static StatementWord json_corners(MapJson *json, Reddo2dXmlPiece piece)
{
    const StatementWord text = json_raw(json, piece);
    unsigned int at = 0u;
    int more = json->bytes == EMBED_NULL;
    while (more)
    {
        // the span lies inside the text
        const unsigned int length = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text.text + at,
                                                             .cap = text.length - at, .other = ",");
        (void)mmgr_line_put_n(&json->words.line, text.text + at, length);
        mmgr_line_put(&json->words.line, (length != 0u) ? " " : "-1 ");
        at += length + 1u;
        more = at <= text.length;
    }
    return json_made(json);
}

// the colors `piece` of a wang id, a hex number with four bits for each, as a list
static StatementWord json_nibbles(MapJson *json, Reddo2dXmlPiece piece)
{
    const StatementWord text = json_raw(json, piece);
    char hex[REDDO2D_RULE_BYTES] = "0";
    if (text.length < EMBED_SIZEOF(hex))
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = hex, .src = text.text, .bytes = text.length);
        hex[text.length] = '\0';
    }
    const embed_u32 bits = (embed_u32)EMBED_CALL(cellul.to_ulong_in, TransfiguroCfg, .src = hex, .base = 16u);
    for (unsigned int at = 0u; (json->bytes == EMBED_NULL) && (at < 8u); at += 1u)
    {
        mmgr_line_put(&json->words.line, (at != 0u) ? " " : "");
        mmgr_line_decimal(&json->words.line, (bits >> (4u * at)) & 15u, 1u);
    }
    return json_made(json);
}

// The properties of the element at `node` as the list `key`: 1, or 0 for an element with none
static unsigned int json_properties_put(MapJson *json, unsigned int node, StatementWord key, const char *name)
{
    const char *const property = json_word(json, TILED_PROPERTY);
    const unsigned int holder = json_element(json, node, node, name);
    unsigned int at = (holder != REDDO2D_NONE) ? json_element(json, holder, holder, property) : REDDO2D_NONE;
    if (at == REDDO2D_NONE)
    {
        return 0u;
    }
    const unsigned int own = json_node_put(json->tree, JSON_LIST, key, json_none());
    unsigned int count = 0u;
    while (at != REDDO2D_NONE)
    {
        json_typed_put(json, at, 1);
        at = json_element(json, holder, at, property);
        count += 1u;
    }
    json_node_ended(json->tree, own, count);
    return 1u;
}

// The properties of the element at `node` as the object `key` of the form before version 1.2: 1, or 0 for an element
// with none. Each member has the name of its property. `types` is 1 for the type of each in place of its value
static unsigned int json_flat_put(MapJson *json, unsigned int node, StatementWord key, const Reddo2dRule *rule)
{
    const char *const property = json_word(json, TILED_PROPERTY);
    const unsigned int holder = json_element(json, node, node, rule->named);
    unsigned int at = (holder != REDDO2D_NONE) ? json_element(json, holder, holder, property) : REDDO2D_NONE;
    if (at == REDDO2D_NONE)
    {
        return 0u;
    }
    const unsigned int own = json_node_put(json->tree, JSON_OBJECT, key, json_none());
    unsigned int count = 0u;
    while (at != REDDO2D_NONE)
    {
        const StatementWord name = json_member_name(json, at, TILED_NAME);
        if (rule->made == REDDO2D_MADE_TYPES)
        {
            (void)json_node_put(json->tree, JSON_STRING, name, json_property_type(json, at));
        }
        else
        {
            json_property_put(json, at, name);
        }
        at = json_element(json, holder, at, property);
        count += 1u;
    }
    json_node_ended(json->tree, own, count);
    return 1u;
}

// The same for each element of the member `rule` in the element at `node`, as an object whose names are the numbers of
// those elements. The answer is 1, or 0 where none has a property
static unsigned int json_flats_put(MapJson *json, unsigned int node, StatementWord key, const Reddo2dRule *rule)
{
    unsigned int own = REDDO2D_NONE;
    unsigned int count = 0u;
    for (unsigned int at = json_element(json, node, node, rule->other); at != REDDO2D_NONE;
         at = json_element(json, node, at, rule->other))
    {
        const unsigned int holder = json_element(json, at, at, json_word(json, TILED_PROPERTIES));
        if ((holder != REDDO2D_NONE) &&
            (json_element(json, holder, holder, json_word(json, TILED_PROPERTY)) != REDDO2D_NONE))
        {
            own = (count == 0u) ? json_node_put(json->tree, JSON_OBJECT, key, json_none()) : own;
            (void)json_flat_put(json, at, json_member_name(json, at, TILED_ID), rule);
            count += 1u;
        }
    }
    if (count != 0u)
    {
        json_node_ended(json->tree, own, count);
    }
    return (count != 0u) ? 1u : 0u;
}

// the properties of the member `rule` in the form of its kind: the count of the member
static unsigned int json_ruled_properties_put(MapJson *json, unsigned int node, StatementWord key,
                                              const Reddo2dRule *rule)
{
    return (rule->kind != REDDO2D_JSON_OBJECT) ? json_properties_put(json, node, key, rule->named)
           : (rule->other[0] != '\0')          ? json_flats_put(json, node, key, rule)
                                               : json_flat_put(json, node, key, rule);
}

// The type of the element at `node` of the record `record`. A root has the name of its record, and the same thing
// inside another file has no type. The answer is the count of the member
static unsigned int json_type_put(MapJson *json, unsigned int node, StatementWord key, const Reddo2dRuleRecord *record)
{
    const int rooted = json_rooted(json, record);
    if (rooted && (node != json->root))
    {
        return 0u;
    }
    (void)json_node_put(json->tree, JSON_STRING, key, json_constant(rooted ? record->name : record->at));
    return 1u;
}

// The value of the member `rule` from an attribute of the element at `node`, REDDO2D_NONE for no element. With no such
// attribute it is the `else` of the member, which a `bare` element does not take. A `given` member has its `else` for
// an attribute that is there. The answer is the count of it
static unsigned int json_attributed_put(MapJson *json, unsigned int node, StatementWord key, const Reddo2dRule *rule,
                                        int bare)
{
    Reddo2dXmlPiece piece = {0u, 0u, 0u};
    const int has = json_attribute(json, node, rule->named, &piece);
    const int given = rule->given != 0u;
    if (has && !given)
    {
        json_value_put(json, key, piece, rule->as);
        return 1u;
    }
    if (given ? !has : (bare || (rule->fallen.text == EMBED_NULL)))
    {
        return 0u;
    }
    (void)json_node_put(json->tree, (rule->as == REDDO2D_AS_STRING) ? JSON_STRING : JSON_VALUE, key, rule->fallen);
    return 1u;
}

// The member `rule` of the element at `node`, a thing of the record `record`: the count of it, 0 for one that stays out
static unsigned int json_member_put(MapJson *json, unsigned int node, const Reddo2dRuleRecord *record,
                                    const Reddo2dRule *rule, int bare)
{
    const StatementWord key = json_constant(rule->member);
    Reddo2dXmlPiece piece = {0u, 0u, 0u};
    const int inside = (rule->made == REDDO2D_MADE_CHILD) || (rule->made == REDDO2D_MADE_SHAPE);
    const unsigned int child = inside ? json_element(json, node, node, rule->named) : REDDO2D_NONE;
    const unsigned int text = (rule->made == REDDO2D_MADE_TEXT) ? json_text_node(json, node) : REDDO2D_NONE;
    switch (rule->made)
    {
    case REDDO2D_MADE_ATTRIBUTE:
        return json_attributed_put(json, node, key, rule, bare);
    case REDDO2D_MADE_IMAGE:
        return json_attributed_put(json, json_element(json, node, node, json_word(json, TILED_IMAGE)), key, rule, bare);
    case REDDO2D_MADE_TYPE:
        return json_type_put(json, node, key, record);
    case REDDO2D_MADE_PROPERTIES:
    case REDDO2D_MADE_TYPES:
        return json_ruled_properties_put(json, node, key, rule);
    case REDDO2D_MADE_LAYERS:
        json_layers_put(json, node, key);
        return 1u;
    case REDDO2D_MADE_ITEMS:
        return (rule->kind == REDDO2D_JSON_OBJECT) ? json_numbered_put(json, node, key, rule)
                                                   : json_items_put(json, node, key, rule);
    case REDDO2D_MADE_CHILD:
        if (child != REDDO2D_NONE)
        {
            json_record_put(json, child, key, json_record_named(json->rules, rule->other), rule->whole);
        }
        return (child != REDDO2D_NONE) ? 1u : 0u;
    case REDDO2D_MADE_SHAPE:
        if (child != REDDO2D_NONE)
        {
            (void)json_node_put(json->tree, JSON_VALUE, key, json_constant(statement_truth_word(1)));
        }
        return (child != REDDO2D_NONE) ? 1u : 0u;
    case REDDO2D_MADE_POINTS:
        return json_points_put(json, node, key, rule->named);
    case REDDO2D_MADE_TEXT:
        (void)json_node_put(json->tree, JSON_STRING, key,
                            (text != REDDO2D_NONE)
                                ? json_piece(json, json->xml->nodes[text].text, "", json->xml->nodes[text].cdata)
                                : json_none());
        return 1u;
    case REDDO2D_MADE_TILES:
    case REDDO2D_MADE_CODING:
        return json_data_put(json, node, rule);
    case REDDO2D_MADE_CHUNKS:
        return json_chunks_put(json, node, key, rule);
    case REDDO2D_MADE_LEFT:
    case REDDO2D_MADE_TOP:
    case REDDO2D_MADE_WIDE:
    case REDDO2D_MADE_HIGH:
        return json_bounds_put(json, node, rule);
    case REDDO2D_MADE_NUMBERS:
    case REDDO2D_MADE_CORNERS:
    case REDDO2D_MADE_NIBBLES:
        if (!json_attribute(json, node, rule->named, &piece))
        {
            return 0u;
        }
        (void)json_node_put(json->tree, JSON_NUMBERS, key,
                            (rule->made == REDDO2D_MADE_NUMBERS)   ? json_raw(json, piece)
                            : (rule->made == REDDO2D_MADE_NIBBLES) ? json_nibbles(json, piece)
                                                                   : json_corners(json, piece));
        return 1u;
    default:
        return 0u;
    }
}

// whether the element at `node` has the attribute `name`, and an empty name is none
static int json_given(const MapJson *json, unsigned int node, StatementWord name)
{
    char word[REDDO2D_RULE_BYTES];
    Reddo2dXmlPiece piece;
    if (name.length == 0u)
    {
        return 0;
    }
    VerbaLinea line = mmgr_line_over(word, EMBED_SIZEOF(word));
    (void)mmgr_line_put_n(&line, name.text, name.length);
    (void)mmgr_line_finish(&line);
    return json_attribute(json, node, word, &piece);
}

// The element at `node` as an object with the name `key` and the members of `record`. With `whole` it is never `bare`:
// the maps reuse the object of a template file. A ruleset with no such record gives an empty
// object
static void json_record_put(MapJson *json, unsigned int node, StatementWord key, const Reddo2dRuleRecord *record,
                            unsigned int whole)
{
    const unsigned int rules = (record != EMBED_NULL) ? record->rules : 0u;
    const int bare = (whole == 0u) && (record != EMBED_NULL) && json_given(json, node, json_constant(record->bare));
    const unsigned int at = json_node_put(json->tree, JSON_OBJECT, key, json_none());
    unsigned int count = 0u;
    for (unsigned int each = 0u; each < rules; each += 1u)
    {
        const Reddo2dRule *const rule = &json->rules->rules[record->first_rule + each];
        count += json_given(json, node, rule->unless) ? 0u : json_member_put(json, node, record, rule, bare);
    }
    json_node_ended(json->tree, at, count);
}

// the root of the file as the tree of `json`
static void json_root_put(MapJson *json)
{
    json->at = 0u;
    json->tree->count = 0u;
    for (unsigned int each = 0u; each < json->rules->records_count; each += 1u)
    {
        const Reddo2dRuleRecord *const record = &json->rules->records[each];
        if (json_rooted(json, record) && EMBED_CALL(reddo2d_xml.is, Reddo2dXmlCfg, .xml_read = json->xml,
                                                    .piece = json->xml->nodes[json->root].name, .name = record->name))
        {
            json_record_put(json, json->root, json_none(), record, 0u);
        }
    }
}

// The file of `xml`, whose root is the node `root`, as JSON onto `out` by the ruleset `rules`. The answer is
// REDDO2D_READ, or a refusal
static unsigned int json_ruled_put(const Reddo2dXml *xml, unsigned int root, const Reddo2dRules *rules,
                                   PlatformText *out, const CellOwner *owner)
{
    JsonTree tree;
    Reddo2dXmlPiece piece;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &tree, .val = 0, .bytes = EMBED_SIZEOF(tree));
    MapJson json = {.rules = rules,
                    .xml = xml,
                    .tree = &tree,
                    .root = root,
                    .coded = REDDO2D_NONE,
                    .owner = owner,
                    .answer = REDDO2D_READ};
    tree.entities = 1;
    json.infinite = json_attribute(&json, root, json_word(&json, TILED_INFINITE), &piece) &&
                    statement_word_is(json_raw(&json, piece), "1");
    platform_text_begun(&json.words, REDDO2D_FILE_BYTES, platform_owner_place(owner), PLATFORM_TIER_MOVABLE);
    platform_text_begun(&json.spans, REDDO2D_FILE_BYTES, platform_owner_place(owner), PLATFORM_TIER_MOVABLE);
    json_root_put(&json);
    unsigned int answer = json.answer;
    const unsigned int strings = json.at;
    const embed_word spans_size = (embed_word)strings * EMBED_SIZEOF(unsigned int);
    const int fits = mmgr_line_ok(&json.words.line) && mmgr_line_ok(&json.spans.line);
    unsigned int *const ends =
        (unsigned int *)g_platform_guard->temporary_buf_alloc(spans_size + EMBED_SIZEOF(unsigned int), owner);
    JsonNode *const nodes = (JsonNode *)g_platform_guard->temporary_buf_alloc(
        ((embed_word)tree.count + 1u) * EMBED_SIZEOF(JsonNode), owner);
    const char *const bytes = fits ? platform_text_bytes(&json.words) : EMBED_NULL;
    answer = (answer != REDDO2D_READ) ? answer : (fits ? REDDO2D_READ : REDDO2D_TOO_LARGE);
    if ((answer == REDDO2D_READ) &&
        ((ends == EMBED_NULL) || (nodes == EMBED_NULL) || (bytes == EMBED_NULL) ||
         ((spans_size != 0u) && !platform_text_read(&json.spans, 0ULL, (char *)ends, spans_size))))
    {
        answer = REDDO2D_NO_CELL;
    }
    if (answer == REDDO2D_READ)
    {
        json.bytes = bytes;
        json.ends = ends;
        tree.nodes = nodes;
        tree.room = tree.count;
        json_root_put(&json);
        const JsonForm form = {.rules = rules, .owner = owner};
        json_brace_put(&form, &tree, out, 0ULL);
        answer = mmgr_line_ok(&out->line) ? REDDO2D_READ : REDDO2D_TOO_LARGE;
    }
    void *const cells[] = {nodes, ends};
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(cells) / EMBED_SIZEOF(cells[0])); at += 1u)
    {
        if (cells[at] != EMBED_NULL)
        {
            g_platform_guard->buf_release(cells[at], owner);
        }
    }
    platform_text_ended(&json.spans);
    platform_text_ended(&json.words);
    return answer;
}

// The same by the ruleset of the JSON files of Tiled, or by that of the version `version`. The answer is REDDO2D_READ,
// or a refusal. It is REDDO2D_UNKNOWN for a ruleset without the words of the XML file
static unsigned int json_built(const Reddo2dXml *xml, unsigned int root, const char *version, PlatformText *out,
                               const CellOwner *owner)
{
    const char *const ruleset = json_text_ruleset(REDDO2D_JSON_TILED, 0u);
    char name[REDDO2D_RULE_BYTES];
    if ((version != EMBED_NULL) && (map_text_version_name(ruleset, version, name) != REDDO2D_READ))
    {
        return REDDO2D_NAME_UNKNOWN;
    }
    Reddo2dRules rules;
    void *cell = EMBED_NULL;
    unsigned int line = 0u;
    unsigned int answer =
        EMBED_CALL(reddo2d_rules.bundled, Reddo2dRulesCfg, .name = (version != EMBED_NULL) ? name : ruleset,
                   .rules = &rules, .owner = owner, .cell_out = &cell, .line_out = &line);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    const int worded = (rules.words_count == 1u) && (rules.words[0].count == TILED_WORDS);
    answer = worded ? json_ruled_put(xml, root, &rules, out, owner) : REDDO2D_UNKNOWN;
    g_platform_guard->buf_release(cell, owner);
    return answer;
}

unsigned int reddo2d_map_json_put(const Reddo2dMapJsonCfg *args)
{
    static const unsigned int s_roots[] = {REDDO2D_JSON_MAP, REDDO2D_JSON_TILESET, REDDO2D_JSON_ASSET};
    PlatformText file;
    unsigned int root = REDDO2D_MAP_TEXT_MAP;
    platform_text_begun(&file, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    unsigned int answer =
        EMBED_CALL(reddo2d_map_text.exported, Reddo2dMapTextCfg, .text = args->text, .length = args->length,
                   .version = args->version, .text_out = &file, .notes_out = args->notes_out, .owner = args->owner,
                   .root_out = &root, .line_out = args->line_out);
    const char *const bytes = (answer == REDDO2D_READ) ? platform_text_bytes(&file) : EMBED_NULL;
    answer = ((answer == REDDO2D_READ) && (bytes == EMBED_NULL)) ? REDDO2D_NO_CELL : answer;
    if (answer == REDDO2D_READ)
    {
        MapParse parse;
        *args->root_out = s_roots[(root <= REDDO2D_MAP_TEXT_TEMPLATE) ? root : REDDO2D_MAP_TEXT_MAP];
        // the file is below REDDO2D_FILE_BYTES, its bound
        answer = map_parsed(bytes, (unsigned int)platform_text_size(&file), &parse, args->owner, args->line_out);
        unsigned int first = 0u;
        while ((answer == REDDO2D_READ) && (first < parse.xml.nodes_count) &&
               (parse.xml.nodes[first].kind == REDDO2D_XML_TEXT))
        {
            first += 1u;
        }
        answer = (answer == REDDO2D_READ) ? json_built(&parse.xml, first, args->version, args->text_out, args->owner)
                                          : answer;
        map_parse_ended(&parse, args->owner);
    }
    platform_text_ended(&file);
    return answer;
}

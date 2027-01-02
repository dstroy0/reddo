// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// json_text_plist.c: a property list, the XML file of an atlas of Cocos2d, as the tree of a JSON file and back. A
// `dict` is an object, an `array` is a list, and each other element is a value. Thus the text and the ruleset are those
// of json_text.h.
//
// The strings of the tree keep the entities of the XML. The variants of the ruleset are the lines of the packers:
// - 0 has four blanks for each depth, as TexturePacker writes them.
// - 1 has tabs, and the root has no depth, as the tools of Apple write them.
// - 2 has tabs, and the root has a depth.
#include "cellularum_laboro/cellularum_laboro.h"
#include "json_text_internal.h"
#include "map_internal.h"
#include "memoria_operor/memoria_operor.h"

#define PLIST_VARIANTS 3u
#define PLIST_HEAD(encoding_, owner_)                                                                                  \
    "<?xml version=\"1.0\" encoding=\"" encoding_ "\"?>\n<!DOCTYPE plist PUBLIC \"-//" owner_                          \
    "//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n<plist version=\"1.0\">\n"

// a read: the parse of the file, its tree, and the first refusal
typedef struct
{
    const Reddo2dXml *xml;
    JsonTree *tree;
    unsigned int refused;
} PlistRead;

// a write: the form, the tree, and the text with its bound, 0 for none. `unit` has the blanks of one depth
typedef struct
{
    const JsonForm *form;
    const JsonTree *tree;
    Reddo2dShadow *text;
    VerbaLinea *out;
    unsigned long long limit;
    const char *unit;
} PlistWrite;

// the text inside the element `node`, empty for none
static StatementWord plist_text(const PlistRead *read, unsigned int node)
{
    const Reddo2dXmlNode *const nodes = read->xml->nodes;
    const int held = ((node + 1u) < nodes[node].end) && (nodes[node + 1u].kind == REDDO2D_XML_TEXT);
    return held ? (StatementWord){read->xml->text + nodes[node + 1u].text.at, nodes[node + 1u].text.length}
                : (StatementWord){read->xml->text, 0u};
}

// the value of the element `node` with the name `key` into the tree, `depth` elements deep
static void plist_value_read(PlistRead *read, unsigned int node, StatementWord key, unsigned int depth)
{
    const Reddo2dXmlNode *const nodes = read->xml->nodes;
    const StatementWord name = {read->xml->text + nodes[node].name.at, nodes[node].name.length};
    const StatementWord none = {read->xml->text, 0u};
    const int object = (nodes[node].kind == REDDO2D_XML_ELEMENT) && json_word_is(name, "dict");
    const int list = (nodes[node].kind == REDDO2D_XML_ELEMENT) && json_word_is(name, "array");
    if (!object && !list)
    {
        const int number = json_word_is(name, "integer") || json_word_is(name, "real");
        const int truth = json_word_is(name, "true") || json_word_is(name, "false");
        const int known =
            (nodes[node].kind == REDDO2D_XML_ELEMENT) && (number || truth || json_word_is(name, "string"));
        read->refused = known ? read->refused : REDDO2D_UNKNOWN;
        (void)json_node_put(read->tree, (number || truth) ? JSON_VALUE : JSON_STRING, key,
                            truth ? name : plist_text(read, node));
        return;
    }
    if (depth == JSON_DEPTH)
    {
        read->refused = REDDO2D_RANGE;
        return;
    }
    const unsigned int place = json_node_put(read->tree, object ? JSON_OBJECT : JSON_LIST, key, none);
    unsigned int count = 0u;
    unsigned int child = node + 1u;
    while ((read->refused == REDDO2D_READ) && (child < nodes[node].end))
    {
        StatementWord own = none;
        if (object)
        {
            const StatementWord title = {read->xml->text + nodes[child].name.at, nodes[child].name.length};
            const int keyed = (nodes[child].kind == REDDO2D_XML_ELEMENT) && json_word_is(title, "key") &&
                              (nodes[child].end < nodes[node].end);
            read->refused = keyed ? read->refused : REDDO2D_UNKNOWN;
            own = keyed ? plist_text(read, child) : none;
            child = keyed ? nodes[child].end : child;
        }
        if (read->refused == REDDO2D_READ)
        {
            plist_value_read(read, child, own, depth + 1u);
        }
        child = nodes[child].end;
        count += 1u;
    }
    json_node_ended(read->tree, place, count);
}

// The whole parse `xml` into `tree`, with the count of its nodes. The answer is REDDO2D_READ, or a refusal
static unsigned int plist_read(const Reddo2dXml *xml, JsonTree *tree)
{
    PlistRead read = {.xml = xml, .tree = tree, .refused = REDDO2D_READ};
    const StatementWord none = {xml->text, 0u};
    tree->count = 0u;
    const StatementWord root =
        (xml->nodes_count > 1u) ? (StatementWord){xml->text + xml->nodes[0].name.at, xml->nodes[0].name.length} : none;
    // the root has one value in it
    if (!json_word_is(root, "plist") || (xml->nodes[0].end != xml->nodes_count) ||
        (xml->nodes[1].end != xml->nodes_count))
    {
        return REDDO2D_UNKNOWN;
    }
    plist_value_read(&read, 1u, none, 0u);
    return read.refused;
}

unsigned int json_plist_read(const Reddo2dJsonTextCfg *args, JsonTree *tree, JsonNode **cell)
{
    MapParse parse;
    *args->line_out = 0u;
    unsigned int answer = map_parsed(args->text, args->length, &parse, args->owner, args->line_out);
    answer = ((answer == REDDO2D_READ) && (parse.source.kind != REDDO2D_MAP_TMX)) ? REDDO2D_MARKUP : answer;
    // the first read counts the nodes
    answer = (answer == REDDO2D_READ) ? plist_read(&parse.xml, tree) : answer;
    if (answer == REDDO2D_READ)
    {
        // a node has an element of the file, and thus the bytes of the nodes fit a size
        *cell = (JsonNode *)g_platform_guard->temporary_buf_alloc((embed_word)tree->count * EMBED_SIZEOF(JsonNode),
                                                                  args->owner);
        answer = (*cell != EMBED_NULL) ? REDDO2D_READ : REDDO2D_NO_CELL;
    }
    if (answer == REDDO2D_READ)
    {
        tree->nodes = *cell;
        tree->room = tree->count;
        answer = plist_read(&parse.xml, tree);
    }
    map_parse_ended(&parse, args->owner);
    return answer;
}

void json_plist_string_put(VerbaLinea *out, StatementWord text, int entities)
{
    static const char *const s_entities[] = {"&amp;", "&quot;", "&#10;", "&#13;"};
    static const char *const s_bytes[] = {"&", "\"", "\n", "\r"};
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
        const char *byte = (at < text.length) ? "&" : "";
        unsigned int step = 1u;
        for (unsigned int each = 0u; each < (EMBED_SIZEOF(s_bytes) / EMBED_SIZEOF(s_bytes[0])); each += 1u)
        {
            const unsigned int length =
                (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = s_entities[each], .cap = 8u);
            const int is = (at < text.length) && (length <= (text.length - at)) &&
                           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = text.text + at, .other = s_entities[each],
                                       .bytes = length) == 0);
            byte = is ? s_bytes[each] : byte;
            step = is ? length : step;
        }
        mmgr_line_put(out, byte);
        at += step;
    }
}

// a line end of the file, and then the blanks of the depth `depth`
static void plist_line(const PlistWrite *write, unsigned int depth)
{
    mmgr_line_put(write->out, (write->form->crlf != 0u) ? "\r\n" : "\n");
    for (unsigned int at = 0u; at < depth; at += 1u)
    {
        mmgr_line_put(write->out, write->unit);
    }
}

// the element `name` with the text `text`, or closed in its own tag where `text` is empty and `closed` is 1
static void plist_element(const PlistWrite *write, const char *name, StatementWord text, int closed)
{
    mmgr_line_ch(write->out, '<');
    mmgr_line_put(write->out, name);
    if (closed && (text.length == 0u))
    {
        mmgr_line_put(write->out, "/>");
        return;
    }
    mmgr_line_ch(write->out, '>');
    json_plist_string_put(write->out, text, write->tree->entities);
    mmgr_line_put(write->out, "</");
    mmgr_line_put(write->out, name);
    mmgr_line_ch(write->out, '>');
}

// the number `text` as its element. `rule` is its member in the ruleset
static void plist_number(const PlistWrite *write, StatementWord text, const Reddo2dRule *rule)
{
    const int whole = EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text.text, .cap = text.length,
                                 .other = ".eE") == text.length;
    const int real = !whole || ((rule != EMBED_NULL) && (rule->first == REDDO2D_LAYOUT_REAL));
    plist_element(write, real ? "real" : "integer", text, 0);
}

// the node at `at` at the depth `depth`, whose line is open
static void plist_node(const PlistWrite *write, unsigned int at, unsigned int depth)
{
    const JsonNode *const nodes = write->tree->nodes;
    const JsonNode *const node = &nodes[at];
    const StatementWord none = {"", 0u};
    const int object = node->kind == JSON_OBJECT;
    const char *const name = object ? "dict" : "array";
    if (node->kind == JSON_VALUE)
    {
        const int truth = json_word_is(node->text, "true");
        if (truth || json_word_is(node->text, "false"))
        {
            plist_element(write, truth ? "true" : "false", none, 1);
            return;
        }
        plist_number(write, node->text, node->rule);
        return;
    }
    if (node->kind == JSON_STRING)
    {
        plist_element(write, "string", node->text, 0);
        return;
    }
    if (((node->kind != JSON_NUMBERS) && (node->next == (at + 1u))))
    {
        plist_element(write, name, none, 1);
        return;
    }
    mmgr_line_ch(write->out, '<');
    mmgr_line_put(write->out, name);
    mmgr_line_ch(write->out, '>');
    if (node->kind == JSON_NUMBERS)
    {
        unsigned int place = 0u;
        for (StatementWord number = json_number_next(node->text, &place); number.length != 0u;
             number = json_number_next(node->text, &place))
        {
            plist_line(write, depth + 1u);
            plist_number(write, number, EMBED_NULL);
        }
    }
    unsigned int child = at + 1u;
    while ((child < node->next) && ((write->limit == 0ULL) || (reddo2d_shadow_size(write->text) <= write->limit)))
    {
        plist_line(write, depth + 1u);
        if (object)
        {
            plist_element(write, "key", nodes[child].key, 0);
            plist_line(write, depth + 1u);
        }
        plist_node(write, child, depth + 1u);
        child = nodes[child].next;
    }
    plist_line(write, depth);
    mmgr_line_put(write->out, "</");
    mmgr_line_put(write->out, name);
    mmgr_line_ch(write->out, '>');
}

void json_plist_put(const JsonForm *form, const JsonTree *tree, Reddo2dShadow *out, unsigned long long limit)
{
    static const char *const s_heads[PLIST_VARIANTS] = {
        PLIST_HEAD("UTF-8", "Apple Computer"), PLIST_HEAD("UTF-8", "Apple"), PLIST_HEAD("utf-8", "Apple Computer")};
    static const char *const s_units[PLIST_VARIANTS] = {"    ", "\t", "\t"};
    static const unsigned int s_depths[PLIST_VARIANTS] = {1u, 0u, 1u};
    const unsigned int variant = (form->variant < PLIST_VARIANTS) ? form->variant : 0u;
    const PlistWrite write = {
        .form = form, .tree = tree, .text = out, .out = &out->line, .limit = limit, .unit = s_units[variant]};
    const char *const head = s_heads[variant];
    const unsigned int length = (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = head, .cap = 1024u);
    unsigned int at = 0u;
    // the head has three lines
    while (at < length)
    {
        const StatementLine line = statement_line(head, length, at);
        (void)mmgr_line_put_n(write.out, line.text, line.length);
        at = line.next;
        mmgr_line_put(write.out, (at < length) ? ((form->crlf != 0u) ? "\r\n" : "\n") : "");
    }
    plist_line(&write, s_depths[variant]);
    plist_node(&write, 0u, s_depths[variant]);
    plist_line(&write, 0u);
    mmgr_line_put(write.out, "</plist>");
}

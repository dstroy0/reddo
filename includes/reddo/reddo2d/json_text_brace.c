// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// json_text_brace.c: the lines of a JSON file of Tiled (json_text.h). They are those of its class JsonWriter.
//
// An object in another one begins with its bracket on a line of its own, with 4 blanks for each depth. Each member has
// one blank more. A list goes on, with a line end after as many items as the map has columns. A slash has a backslash
// before it. A file that went through another program has the lines of `JSON.stringify` of JavaScript, and those are
// the other variants
#include "cellularum_laboro/cellularum_laboro.h"
#include "json_text_internal.h"
#include "memoria_operor/memoria_operor.h"

// The variants of the ruleset. The first one is that of Tiled 1.4 and later, and the next one that of the versions
// before, with each list on one line. Then come the blanks of `JSON.stringify`: 2, 4, a tab, and
// none. Last are the first two with no blank at the end of a line, as an editor of texts can leave them
#define BRACE_WRAPPED 0u
#define BRACE_PLAIN 1u
#define BRACE_FOUR 3u
#define BRACE_TAB 4u
#define BRACE_WRAPPED_CUT 6u
#define BRACE_PLAIN_CUT 7u
// the columns of a chunk of an infinite map that does not name them
#define BRACE_CHUNK 16u

// A write: the form, the tree, the text with its bound, and the items of a list before a line end, 0 for no such end
typedef struct
{
    const JsonForm *form;
    const JsonTree *tree;
    Reddo2dShadow *text;
    VerbaLinea *out;
    unsigned long long limit;
    unsigned int wrap;
} JsonBrace;

int json_brace_slashed(unsigned int variant)
{
    return (variant <= BRACE_PLAIN) || (variant >= BRACE_WRAPPED_CUT);
}

// whether the file has the lines of Tiled, and not those of JavaScript
static int brace_tiled(const JsonBrace *write)
{
    return json_brace_slashed(write->form->variant);
}

// a line end, and the blanks of the depth `depth`
static void brace_line(const JsonBrace *write, unsigned int depth)
{
    static const char *const s_blanks[] = {"    ", "    ", "  ", "    ", "\t", "", "    ", "    "};
    if ((write->form->variant >= REDDO2D_PRINT_SMALL) || (s_blanks[write->form->variant][0] == '\0'))
    {
        return;
    }
    mmgr_line_put(write->out, (write->form->crlf != 0u) ? "\r\n" : "\n");
    for (unsigned int at = 0u; at < depth; at += 1u)
    {
        mmgr_line_put(write->out, s_blanks[write->form->variant]);
    }
}

// the string `text` of the tree in quotes. A string of a text gets a backslash before each slash where Tiled has one
static void brace_string(const JsonBrace *write, StatementWord text)
{
    const int slashed = write->tree->entities && brace_tiled(write);
    unsigned int at = 0u;
    mmgr_line_ch(write->out, '"');
    while (at < text.length)
    {
        // the span lies inside the text
        const unsigned int plain =
            slashed ? (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text.text + at,
                                               .cap = text.length - at, .other = "/")
                    : (text.length - at);
        json_string_put(write->out, (StatementWord){text.text + at, plain}, write->tree->entities);
        at += plain;
        mmgr_line_put(write->out, (at < text.length) ? "\\/" : "");
        at += (at < text.length) ? 1u : 0u;
    }
    mmgr_line_ch(write->out, '"');
}

// What goes before the item `which` of a list whose bracket is at the depth `depth`. `object` is 1 for an object, which
// begins a line of its own
static void brace_item(const JsonBrace *write, unsigned int which, unsigned int depth, int object)
{
    mmgr_line_put(write->out, (which != 0u) ? "," : "");
    if (!brace_tiled(write))
    {
        brace_line(write, depth + 1u);
    }
    else if ((which != 0u) && (write->form->variant != REDDO2D_PRINT_SMALL))
    {
        if ((write->wrap != 0u) && ((which % write->wrap) == 0u))
        {
            brace_line(write, depth);
        }
        else
        {
            mmgr_line_put(write->out, (object && (write->form->variant >= BRACE_WRAPPED_CUT)) ? "" : " ");
        }
    }
}

// the end of a list whose bracket is at the depth `depth`
static void brace_list_ended(const JsonBrace *write, unsigned int count, unsigned int depth)
{
    if (!brace_tiled(write) && (count != 0u))
    {
        brace_line(write, depth);
    }
    mmgr_line_ch(write->out, ']');
}

static void brace_node(const JsonBrace *write, unsigned int at, unsigned int depth);

// the object at `at`, whose bracket is at the depth `depth`
static void brace_object(const JsonBrace *write, unsigned int at, unsigned int depth)
{
    const JsonNode *const nodes = write->tree->nodes;
    const int tiled = brace_tiled(write);
    const int lined = tiled && (write->form->variant != REDDO2D_PRINT_SMALL);
    if (lined && (depth != 0u))
    {
        brace_line(write, depth);
    }
    mmgr_line_ch(write->out, '{');
    // an empty object of Tiled has an empty line inside
    if (lined && (depth != 0u))
    {
        mmgr_line_put(write->out, (write->form->crlf != 0u) ? "\r\n" : "\n");
    }
    for (unsigned int child = at + 1u; child < nodes[at].next; child = nodes[child].next)
    {
        const int first = child == (at + 1u);
        mmgr_line_put(write->out, first ? "" : ",");
        if (!tiled)
        {
            brace_line(write, depth + 1u);
        }
        else if (lined && !first)
        {
            brace_line(write, depth);
        }
        else
        {
            for (unsigned int each = 0u; lined && (each < depth); each += 1u)
            {
                mmgr_line_put(write->out, "    ");
            }
        }
        mmgr_line_put(write->out, lined ? " " : "");
        brace_string(write, nodes[child].key);
        mmgr_line_put(write->out, (!tiled && (write->form->variant <= BRACE_TAB)) ? ": " : ":");
        brace_node(write, child, depth + 1u);
        if ((write->limit != 0ULL) && (reddo2d_shadow_size(write->text) > write->limit))
        {
            return;
        }
    }
    if (lined || (!tiled && (nodes[at].count != 0u)))
    {
        brace_line(write, depth);
    }
    mmgr_line_ch(write->out, '}');
}

// The node at `at` at the depth `depth`. JavaScript does not count the depth of a member, and Tiled does
static void brace_node(const JsonBrace *write, unsigned int at, unsigned int depth)
{
    const JsonNode *const nodes = write->tree->nodes;
    const JsonNode *const node = &nodes[at];
    unsigned int which = 0u;
    if (node->kind == JSON_OBJECT)
    {
        brace_object(write, at, depth);
        return;
    }
    if (node->kind == JSON_VALUE)
    {
        (void)mmgr_line_put_n(write->out, node->text.text, node->text.length);
        return;
    }
    if ((node->kind != JSON_LIST) && (node->kind != JSON_NUMBERS))
    {
        brace_string(write, node->text);
        return;
    }
    mmgr_line_ch(write->out, '[');
    if (node->kind == JSON_NUMBERS)
    {
        unsigned int place = 0u;
        for (StatementWord number = json_number_next(node->text, &place); number.length != 0u;
             number = json_number_next(node->text, &place))
        {
            brace_item(write, which, depth, 0);
            (void)mmgr_line_put_n(write->out, number.text, number.length);
            which += 1u;
        }
    }
    for (unsigned int child = at + 1u; child < node->next; child = nodes[child].next)
    {
        brace_item(write, which, depth, nodes[child].kind == JSON_OBJECT);
        brace_node(write, child, depth + 1u);
        which += 1u;
        if ((write->limit != 0ULL) && (reddo2d_shadow_size(write->text) > write->limit))
        {
            return;
        }
    }
    brace_list_ended(write, which, depth);
}

// the number of the member `key` of the object at `at` as a count, `other` for none
static unsigned int brace_count(const JsonTree *tree, unsigned int at, const char *key, unsigned int other)
{
    const unsigned int child = (at != REDDO2D_NONE) ? json_child(tree, at, key) : REDDO2D_NONE;
    double number = 0.0;
    const int read = (child != REDDO2D_NONE) && (tree->nodes[child].kind == JSON_VALUE) &&
                     (statement_number(tree->nodes[child].text, &number) == REDDO2D_READ) && (number >= 1.0) &&
                     (number <= 1048576.0);
    // the comparisons come first, and thus the cast holds the number
    return read ? (unsigned int)number : other;
}

void json_brace_put(const JsonForm *form, const JsonTree *tree, Reddo2dShadow *out, unsigned long long limit)
{
    const unsigned int infinite = json_child(tree, 0u, "infinite");
    const int chunked = (infinite != REDDO2D_NONE) && json_word_is(tree->nodes[infinite].text, "true");
    const unsigned int settings = json_child(tree, 0u, "editorsettings");
    const unsigned int chunk = (settings != REDDO2D_NONE) ? json_child(tree, settings, "chunksize") : REDDO2D_NONE;
    // a tileset and a template have no columns, and their lists have no such line end
    const unsigned int layers = json_child(tree, 0u, "layers");
    const unsigned int columns =
        chunked ? brace_count(tree, chunk, "width", BRACE_CHUNK) : brace_count(tree, 0u, "width", 0u);
    const JsonBrace write = {
        .form = form,
        .tree = tree,
        .text = out,
        .out = &out->line,
        .limit = limit,
        .wrap = (((form->variant == BRACE_WRAPPED) || (form->variant == BRACE_WRAPPED_CUT)) && (layers != REDDO2D_NONE))
                    ? columns
                    : 0u};
    brace_node(&write, 0u, 0u);
}

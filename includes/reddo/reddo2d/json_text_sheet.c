// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// json_text_sheet.c: the lines of a JSON atlas (json_text.h), as TexturePacker, Aseprite and Adobe Flash write them.
//
// TexturePacker has a line for each member of a sprite, with a tab before it. Each object in a sprite is on that line
// with no blanks. Aseprite has blanks for a depth, and blanks inside the brackets of an object on a line. Adobe Flash
// has the lines of TexturePacker, with the comma between two sprites at the start of a line.
//
// The data format `Phaser 3` has the lines of `JSON.stringify` of JavaScript with a tab. A file that went through
// another program has those lines with other blanks
#include "json_text_internal.h"

// The variants of the ruleset. Those from SHEET_SCRIPT on have the lines of JavaScript, each with its own blanks
#define SHEET_PACKER 0u
#define SHEET_FLASH 1u
#define SHEET_ASEPRITE 2u
#define SHEET_SCRIPT 3u

// a write: the form, the tree, and the text with its bound, 0 for none
typedef struct
{
    const JsonForm *form;
    const JsonTree *tree;
    Reddo2dShadow *text;
    VerbaLinea *out;
    unsigned long long limit;
} JsonSheet;

// whether the write is past its bound
static int sheet_full(const JsonSheet *write)
{
    return (write->limit != 0ULL) && (reddo2d_shadow_size(write->text) > write->limit);
}

// a line end, and then `blanks`
static void sheet_line(const JsonSheet *write, const char *blanks)
{
    mmgr_line_put(write->out, (write->form->crlf != 0u) ? "\r\n" : "\n");
    mmgr_line_put(write->out, blanks);
}

static void sheet_string(const JsonSheet *write, StatementWord text)
{
    mmgr_line_ch(write->out, '"');
    json_string_put(write->out, text, write->tree->entities);
    mmgr_line_ch(write->out, '"');
}

// the name of the member `node` with its colon, and then `gap`
static void sheet_name(const JsonSheet *write, const JsonNode *node, const char *gap)
{
    sheet_string(write, node->key);
    mmgr_line_ch(write->out, ':');
    mmgr_line_put(write->out, gap);
}

// The node `node`, which holds no other node. The numbers of a list have `between` between them
static void sheet_leaf(const JsonSheet *write, const JsonNode *node, const char *between)
{
    if (node->kind == JSON_VALUE)
    {
        (void)mmgr_line_put_n(write->out, node->text.text, node->text.length);
        return;
    }
    if (node->kind != JSON_NUMBERS)
    {
        sheet_string(write, node->text);
        return;
    }
    unsigned int place = 0u;
    unsigned int which = 0u;
    mmgr_line_ch(write->out, '[');
    for (StatementWord number = json_number_next(node->text, &place); number.length != 0u;
         number = json_number_next(node->text, &place))
    {
        mmgr_line_put(write->out, (which != 0u) ? between : "");
        (void)mmgr_line_put_n(write->out, number.text, number.length);
        which += 1u;
    }
    mmgr_line_ch(write->out, ']');
}

// whether the node holds other nodes, or is an empty object or list
static int sheet_holds(const JsonNode *node)
{
    return (node->kind == JSON_OBJECT) || (node->kind == JSON_LIST);
}

// The node at `at` on one line. Aseprite has a blank after each comma and colon, and inside the brackets of an object.
// `item` is 1 inside an item of a list, where a member of Aseprite has no blank after its open bracket
static void sheet_small(const JsonSheet *write, unsigned int at, int item)
{
    const JsonNode *const nodes = write->tree->nodes;
    const JsonNode *const node = &nodes[at];
    const int wide = write->form->variant == SHEET_ASEPRITE;
    const int object = node->kind == JSON_OBJECT;
    if (!sheet_holds(node))
    {
        sheet_leaf(write, node, wide ? ", " : ",");
        return;
    }
    const int padded = wide && object && (node->count != 0u);
    mmgr_line_ch(write->out, object ? '{' : '[');
    mmgr_line_put(write->out, (padded && !(item && (node->key.length != 0u))) ? " " : "");
    for (unsigned int child = at + 1u; (child < node->next) && !sheet_full(write); child = nodes[child].next)
    {
        mmgr_line_put(write->out, (child == (at + 1u)) ? "" : (wide ? ", " : ","));
        if (object)
        {
            sheet_name(write, &nodes[child], wide ? " " : "");
        }
        sheet_small(write, child, item);
    }
    mmgr_line_put(write->out, padded ? " " : "");
    mmgr_line_ch(write->out, object ? '}' : ']');
}

// The list at `at` of the member `meta` of Aseprite, with a line for each item
static void sheet_items(const JsonSheet *write, unsigned int at)
{
    const JsonNode *const nodes = write->tree->nodes;
    mmgr_line_ch(write->out, '[');
    for (unsigned int child = at + 1u; (child < nodes[at].next) && !sheet_full(write); child = nodes[child].next)
    {
        mmgr_line_put(write->out, (child == (at + 1u)) ? "" : ",");
        sheet_line(write, "   ");
        sheet_small(write, child, 1);
    }
    sheet_line(write, "  ]");
}

// The object at `at` with a line for each member. `blanks` goes before each member, and `end` has the blanks before
// the last bracket with that bracket
static void sheet_members(const JsonSheet *write, unsigned int at, const char *blanks, const char *end)
{
    const JsonNode *const nodes = write->tree->nodes;
    const int wide = write->form->variant == SHEET_ASEPRITE;
    if (nodes[at].kind != JSON_OBJECT)
    {
        sheet_small(write, at, 0);
        return;
    }
    mmgr_line_ch(write->out, '{');
    for (unsigned int child = at + 1u; (child < nodes[at].next) && !sheet_full(write); child = nodes[child].next)
    {
        mmgr_line_put(write->out, (child == (at + 1u)) ? "" : ",");
        sheet_line(write, blanks);
        sheet_name(write, &nodes[child], " ");
        if (wide && (nodes[child].kind == JSON_LIST))
        {
            sheet_items(write, child);
        }
        else
        {
            sheet_small(write, child, 0);
        }
    }
    sheet_line(write, end);
}

// The sprites in the object or the list at `at`, the member `frames` of the root
static void sheet_frames(const JsonSheet *write, unsigned int at)
{
    const JsonNode *const nodes = write->tree->nodes;
    const unsigned int variant = write->form->variant;
    const int wide = variant == SHEET_ASEPRITE;
    const int object = nodes[at].kind == JSON_OBJECT;
    mmgr_line_ch(write->out, object ? '{' : '[');
    sheet_line(write, "");
    if (!wide)
    {
        sheet_line(write, "");
    }
    for (unsigned int child = at + 1u; (child < nodes[at].next) && !sheet_full(write); child = nodes[child].next)
    {
        if (child != (at + 1u))
        {
            mmgr_line_put(write->out, (variant == SHEET_FLASH) ? "" : ",");
            sheet_line(write, (variant == SHEET_FLASH) ? "," : "");
        }
        mmgr_line_put(write->out, wide ? "   " : "");
        if (object)
        {
            sheet_name(write, &nodes[child], wide ? " " : "");
            if (!wide)
            {
                sheet_line(write, "");
            }
        }
        sheet_members(write, child, wide ? "    " : "\t", wide ? "   }" : "}");
    }
    if (wide)
    {
        if (nodes[at].count != 0u)
        {
            sheet_line(write, "");
        }
        mmgr_line_ch(write->out, ' ');
    }
    mmgr_line_ch(write->out, object ? '}' : ']');
}

// The root of a file with the lines of TexturePacker, Adobe Flash or Aseprite
static void sheet_root(const JsonSheet *write)
{
    const JsonNode *const nodes = write->tree->nodes;
    const int wide = write->form->variant == SHEET_ASEPRITE;
    mmgr_line_put(write->out, wide ? "{ " : "{");
    for (unsigned int child = 1u; (child < nodes[0].next) && !sheet_full(write); child = nodes[child].next)
    {
        if (child != 1u)
        {
            mmgr_line_ch(write->out, ',');
            sheet_line(write, wide ? " " : "");
        }
        sheet_name(write, &nodes[child], " ");
        if (sheet_holds(&nodes[child]) && json_word_is(nodes[child].key, "frames"))
        {
            sheet_frames(write, child);
        }
        else
        {
            sheet_members(write, child, wide ? "  " : "\t", wide ? " }" : "}");
        }
    }
    sheet_line(write, "}");
}

// a line end and the blanks of the depth `depth` in the lines of JavaScript, none for a file with no blanks
static void sheet_script_line(const JsonSheet *write, unsigned int depth)
{
    static const char *const s_blanks[] = {"\t", "  ", "    ", " ", "   "};
    if (write->form->variant >= REDDO2D_PRINT_SMALL)
    {
        return;
    }
    sheet_line(write, "");
    for (unsigned int at = 0u; at < depth; at += 1u)
    {
        mmgr_line_put(write->out, s_blanks[write->form->variant - SHEET_SCRIPT]);
    }
}

// the node at `at` at the depth `depth` in the lines of JavaScript
static void sheet_script(const JsonSheet *write, unsigned int at, unsigned int depth)
{
    const JsonNode *const nodes = write->tree->nodes;
    const JsonNode *const node = &nodes[at];
    const int object = node->kind == JSON_OBJECT;
    if (node->kind == JSON_NUMBERS)
    {
        unsigned int place = 0u;
        unsigned int which = 0u;
        mmgr_line_ch(write->out, '[');
        for (StatementWord number = json_number_next(node->text, &place); number.length != 0u;
             number = json_number_next(node->text, &place))
        {
            mmgr_line_put(write->out, (which != 0u) ? "," : "");
            sheet_script_line(write, depth + 1u);
            (void)mmgr_line_put_n(write->out, number.text, number.length);
            which += 1u;
        }
        sheet_script_line(write, depth);
        mmgr_line_ch(write->out, ']');
        return;
    }
    if (!sheet_holds(node))
    {
        sheet_leaf(write, node, ",");
        return;
    }
    mmgr_line_ch(write->out, object ? '{' : '[');
    for (unsigned int child = at + 1u; (child < node->next) && !sheet_full(write); child = nodes[child].next)
    {
        mmgr_line_put(write->out, (child == (at + 1u)) ? "" : ",");
        sheet_script_line(write, depth + 1u);
        if (object)
        {
            sheet_name(write, &nodes[child], (write->form->variant < REDDO2D_PRINT_SMALL) ? " " : "");
        }
        sheet_script(write, child, depth + 1u);
    }
    if (node->count != 0u)
    {
        sheet_script_line(write, depth);
    }
    mmgr_line_ch(write->out, object ? '}' : ']');
}

void json_sheet_put(const JsonForm *form, const JsonTree *tree, Reddo2dShadow *out, unsigned long long limit)
{
    const JsonSheet write = {.form = form, .tree = tree, .text = out, .out = &out->line, .limit = limit};
    if ((form->variant >= SHEET_SCRIPT) || (tree->nodes[0].kind != JSON_OBJECT))
    {
        const JsonForm small = {.rules = form->rules, .owner = form->owner, .variant = REDDO2D_PRINT_SMALL};
        const JsonSheet script = {.form = (form->variant >= SHEET_SCRIPT) ? form : &small,
                                  .tree = tree,
                                  .text = out,
                                  .out = &out->line,
                                  .limit = limit};
        sheet_script(&script, 0u, 0u);
        return;
    }
    sheet_root(&write);
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// spine_write_layout.c: the lines of a JSON of Spine. The write of the rows gives a JSON on one line, and this file
// puts it on lines. The rule is that of the class JsonValue of libGDX.
//
// An object or a list that holds one of the two has a line for each member. The others stay on one line up to the bound
// that `layout` of the ruleset gives. The bound is the bytes of the line up to version 3.6, and the count of the
// members of an object from version 3.7. A list of numbers stays on one line at each length
#include "formats/cfg_json/cfg_json.h"
#include "spine_write_internal.h"

// the bytes that a bracket and the blank after it take, and those of the colon after a name
#define LAYOUT_OPENED 2u
#define LAYOUT_NAMED 2u

// The JSON on one line, its tokens, and the write that takes the lines. Then the bytes of the longest line and the most
// members of an object on one line, each 0 for no bound
typedef struct
{
    const char *text;
    const CfgJsonToken *tokens;
    SpineWrite *write;
    unsigned int columns;
    unsigned int members;
} SpineLayout;

// whether the token at `node` is an object or a list
static int layout_bracket(const SpineLayout *layout, unsigned int node)
{
    const CfgJsonType type = layout->tokens[node].type;
    return (type == CFG_JSON_OBJECT) || (type == CFG_JSON_ARRAY);
}

// the bytes of the value or of the name at `node` in the format of the write
static unsigned int layout_length(const SpineLayout *layout, unsigned int node, int named)
{
    const CfgJsonToken *const token = &layout->tokens[node];
    // the text is REDDO2D_FILE_BYTES at most, which an unsigned int holds
    const unsigned int length = (unsigned int)(token->end - token->start);
    const int quoted = (token->type == CFG_JSON_STRING) &&
                       !spine_write_bare(layout->write, layout->text + token->start, length, named);
    return length + (quoted ? 2u : 0u);
}

// The value or the name at `node` put as it is, with its quotes where the format needs them. Its escapes are there
static void layout_text_put(const SpineLayout *layout, unsigned int node, int named)
{
    VerbaLinea *const out = layout->write->out;
    const CfgJsonToken *const token = &layout->tokens[node];
    // the text is REDDO2D_FILE_BYTES at most, which an unsigned int holds
    const unsigned int length = (unsigned int)(token->end - token->start);
    const int quoted = (token->type == CFG_JSON_STRING) &&
                       !spine_write_bare(layout->write, layout->text + token->start, length, named);
    mmgr_line_put(out, quoted ? "\"" : "");
    (void)mmgr_line_put_n(out, layout->text + token->start, length);
    mmgr_line_put(out, quoted ? "\"" : "");
}

// Whether each member of the bracket `node` has a line of its own
static int layout_broken(const SpineLayout *layout, unsigned int node)
{
    const CfgJsonToken *const token = &layout->tokens[node];
    const unsigned int object = (token->type == CFG_JSON_OBJECT) ? 1u : 0u;
    unsigned int length = LAYOUT_OPENED;
    int numbers = object == 0u;
    unsigned int element = node + 1u;
    for (unsigned int at = 0u; at < token->count; at += 1u)
    {
        const unsigned int value = element + object;
        if (layout_bracket(layout, value))
        {
            return 1;
        }
        length += (object != 0u) ? (layout_length(layout, element, 1) + LAYOUT_NAMED) : 0u;
        // a blank comes after each value, and a comma before it but after the last one
        length += layout_length(layout, value, 0) + (((at + 1u) < token->count) ? 2u : 1u);
        numbers = numbers && (layout->tokens[value].type == CFG_JSON_NUMBER);
        element = layout->tokens[value].next;
    }
    const unsigned int members = layout->members;
    const unsigned int columns = layout->columns;
    return ((object != 0u) && (members != 0u) && (token->count > members)) ||
           (!numbers && (columns != 0u) && (length > columns));
}

// a tab for each of the `count` brackets round a line
static void layout_tabs_put(const SpineLayout *layout, unsigned int count)
{
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        mmgr_line_ch(layout->write->out, '\t');
    }
}

// The value at `node`, with `depth` brackets round it. The members of the outermost object have no tab. The parse holds
// the depth to CFG_JSON_DEPTH, and thus the calls of this one from itself have that bound
static void layout_put(const SpineLayout *layout, unsigned int node, unsigned int depth)
{
    if (!layout_bracket(layout, node))
    {
        layout_text_put(layout, node, 0);
        return;
    }
    VerbaLinea *const out = layout->write->out;
    const CfgJsonToken *const token = &layout->tokens[node];
    const unsigned int object = (token->type == CFG_JSON_OBJECT) ? 1u : 0u;
    if (token->count == 0u)
    {
        mmgr_line_put(out, (object != 0u) ? "{}" : "[]");
        return;
    }
    const int broken = layout_broken(layout, node);
    // a member on a line of its own needs no comma in the Minimal format
    const int parted = !broken || (layout->write->data_format != REDDO2D_DATA_MINIMAL);
    mmgr_line_ch(out, (object != 0u) ? '{' : '[');
    mmgr_line_ch(out, broken ? '\n' : ' ');
    unsigned int element = node + 1u;
    for (unsigned int at = 0u; at < token->count; at += 1u)
    {
        layout_tabs_put(layout, broken ? depth : 0u);
        if (object != 0u)
        {
            layout_text_put(layout, element, 1);
            mmgr_line_put(out, ": ");
        }
        layout_put(layout, element + object, depth + 1u);
        mmgr_line_put(out, (parted && ((at + 1u) < token->count)) ? "," : "");
        mmgr_line_ch(out, broken ? '\n' : ' ');
        element = layout->tokens[element + object].next;
    }
    layout_tabs_put(layout, (broken && (depth != 0u)) ? (depth - 1u) : 0u);
    mmgr_line_ch(out, (object != 0u) ? '}' : ']');
}

unsigned int spine_write_laid(const Reddo2dSpineWriteCfg *args)
{
    const unsigned long long size = platform_text_size(args->text_out);
    // the JSON grows across many writes, and so it takes the movable tier, as the JSON of a binary does (spine.c)
    PlatformText json;
    // the place of an owner is a row of the list of owners, which an unsigned int holds
    platform_text_begun(&json, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    Reddo2dSpineWriteCfg whole = *args;
    whole.text_out = &json;
    whole.data_format = REDDO2D_DATA_JSON;
    whole.pretty = 0;
    unsigned int answer = reddo2d_spine_written(&whole);
    const char *const text = (answer == REDDO2D_READ) ? platform_text_bytes(&json) : EMBED_NULL;
    // the text is REDDO2D_FILE_BYTES at most, which an unsigned int holds
    const unsigned int length = (unsigned int)platform_text_size(&json);
    const unsigned int bound = (text != EMBED_NULL) ? cfg_json_tokens_counted(text, length) : 0u;
    // the tokens are no more than the bytes of the text, and so their bytes fit a size
    CfgJsonToken *const tokens = (text != EMBED_NULL)
                                     ? (CfgJsonToken *)g_platform_guard->temporary_buf_alloc(
                                           ((embed_word)bound * EMBED_SIZEOF(CfgJsonToken)) + 8u, args->owner)
                                     : EMBED_NULL;
    answer = ((answer == REDDO2D_READ) && (tokens == EMBED_NULL)) ? REDDO2D_NO_CELL : answer;
    CfgJsonParse parsed;
    answer = ((answer == REDDO2D_READ) && !cfg_json_parse_metadata(text, length, tokens, bound, &parsed))
                 ? REDDO2D_MARKUP
                 : answer;
    if (answer == REDDO2D_READ)
    {
        SpineWrite write = {.out = &args->text_out->line,
                            .data_format = args->data_format,
                            .skeleton = args->skeleton_read,
                            .rules = args->rules_read};
        // a skeleton with a layout of its own has it for the version that it comes from
        const int own = ((args->skeleton_read->layout_columns | args->skeleton_read->layout_members) != 0u) &&
                        (spine_version_whole(&write) == args->skeleton_read->spine);
        const SpineLayout layout = {
            .text = text,
            .tokens = tokens,
            .write = &write,
            .columns = own ? args->skeleton_read->layout_columns : args->rules_read->layout_columns,
            .members = own ? args->skeleton_read->layout_members : args->rules_read->layout_members};
        layout_put(&layout, 0u, 0u);
        // the line of a text past its bound fills, and its bytes are then not whole
        answer = mmgr_line_ok(write.out) ? REDDO2D_READ : REDDO2D_TOO_LARGE;
    }
    if (tokens != EMBED_NULL)
    {
        g_platform_guard->buf_release(tokens, args->owner);
    }
    if (answer != REDDO2D_READ)
    {
        platform_text_cut(args->text_out, size);
    }
    platform_text_ended(&json);
    return answer;
}

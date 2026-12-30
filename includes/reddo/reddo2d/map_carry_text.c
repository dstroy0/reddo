// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_carry_text.c: a text of a JSON file as a value of a map of Tiled, and the way back (map_carry.h).
//
// The text of a JSON file has the escapes of JSON (RFC 8259, section 7), and `&quot;` and `&amp;` for their bytes. A
// value of a map has the entities of XML. A line end is `&#10;` there, or the value is a body with a `line` for each
#include "cellularum_laboro/cellularum_laboro.h"
#include "map_carry.h"
#include "memoria_operor/memoria_operor.h"

// a part of a text, and what takes its place
typedef struct
{
    const char *part;
    unsigned int length;
    const char *other;
} CarrySwap;

// the escapes of JSON as a map has them, and a double quote is an entity in both texts
static const CarrySwap s_escapes[] = {{"\\\\", 2u, "\\"},   {"\\/", 2u, "/"},     {"\\n", 2u, "&#10;"},
                                      {"\\t", 2u, "&#9;"},  {"\\r", 2u, "&#13;"}, {"\\b", 2u, "&#8;"},
                                      {"\\f", 2u, "&#12;"}, {"<", 1u, "&lt;"},    {">", 1u, "&gt;"}};
static const CarrySwap s_parts[] = {
    {"&lt;", 4u, "<"},   {"&gt;", 4u, ">"},    {"&apos;", 6u, "'"}, {"&#10;", 5u, "\\n"}, {"&#xA;", 5u, "\\n"},
    {"&#9;", 4u, "\\t"}, {"&#13;", 5u, "\\r"}, {"&#8;", 4u, "\\b"}, {"&#12;", 5u, "\\f"}, {"\\", 1u, "\\\\"}};

// The part of `text` at `at` that a row of `swaps` has: its other form goes onto `out`. The answer is the length of the
// part, 0 for none
static unsigned int carry_swapped(VerbaLinea *out, StatementWord text, unsigned int at, const CarrySwap *swaps,
                                  unsigned int count)
{
    for (unsigned int each = 0u; each < count; each += 1u)
    {
        if (((text.length - at) >= swaps[each].length) &&
            (EMBED_CALL(memor.cmp, MemoriaCfg, .src = text.text + at, .other = swaps[each].part,
                        .bytes = swaps[each].length) == 0))
        {
            mmgr_line_put(out, swaps[each].other);
            return swaps[each].length;
        }
    }
    return 0u;
}

// `text` onto `out` with each part that a row of `swaps` has in its other form. `marks` has the first bytes of the
// parts
static void carry_swaps_put(VerbaLinea *out, StatementWord text, const CarrySwap *swaps, unsigned int count,
                            const char *marks)
{
    unsigned int at = 0u;
    while (at < text.length)
    {
        // the span lies inside the text
        const unsigned int plain = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text.text + at,
                                                            .cap = text.length - at, .other = marks);
        (void)mmgr_line_put_n(out, text.text + at, plain);
        at += plain;
        if (at < text.length)
        {
            const unsigned int taken = carry_swapped(out, text, at, swaps, count);
            // a part that no row has goes as it is
            (void)mmgr_line_put_n(out, text.text + at, (taken == 0u) ? 1u : 0u);
            at += (taken == 0u) ? 1u : taken;
        }
    }
}

// the 4 hex digits after the `\\u` at `at` of `text` into `code`: 1, or 0 for another part
static int carry_code(StatementWord text, unsigned int at, unsigned int *code)
{
    double number = 0.0;
    const int is = ((text.length - at) >= 6u) && (text.text[at] == '\\') && (text.text[at + 1u] == 'u') &&
                   (statement_color((StatementWord){text.text + at + 2u, 4u}, 4u, &number) == REDDO2D_READ);
    // 4 hex digits are 16 bits
    *code = is ? (unsigned int)number : 0u;
    return is;
}

// the code point `code` onto `out` in UTF-8, and one that a value can not have as its entity
static void carry_code_put(VerbaLinea *out, unsigned int code)
{
    const int plain = code >= 0x20u;
    const char *const entity = (code == 0x22u)   ? "&quot;"
                               : (code == 0x26u) ? "&amp;"
                               : (code == 0x3cu) ? "&lt;"
                               : (code == 0x3eu) ? "&gt;"
                                                 : EMBED_NULL;
    if (entity != EMBED_NULL)
    {
        mmgr_line_put(out, entity);
        return;
    }
    const unsigned int more = (code >= 0x10000u) ? 3u : ((code >= 0x800u) ? 2u : ((code >= 0x80u) ? 1u : 0u));
    static const unsigned int s_first[] = {0u, 0xc0u, 0xe0u, 0xf0u};
    if (!plain)
    {
        mmgr_line_put(out, "&#");
        mmgr_line_decimal(out, code, 1u);
        mmgr_line_ch(out, ';');
        return;
    }
    // the first byte has the count of the bytes, and each other one has 6 bits of the code
    mmgr_line_ch(out, (char)(s_first[more] | (code >> (6u * more))));
    for (unsigned int left = more; left > 0u; left -= 1u)
    {
        mmgr_line_ch(out, (char)(0x80u | ((code >> (6u * (left - 1u))) & 0x3fu)));
    }
}

void map_carry_json_shown(VerbaLinea *out, StatementWord text)
{
    unsigned int from = 0u;
    while (from < text.length)
    {
        // a backslash can be a part of the escape before it, and the walk goes over each escape
        unsigned int at = from;
        unsigned int code = 0u;
        int found = 0;
        while (!found && (at < text.length))
        {
            at += (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text.text + at,
                                           .cap = text.length - at, .other = "\\");
            found = (at < text.length) && carry_code(text, at, &code);
            at += found ? 0u : 2u;
        }
        at = (at < text.length) ? at : text.length;
        carry_swaps_put(out, (StatementWord){text.text + from, at - from}, s_escapes,
                        EMBED_SIZEOF(s_escapes) / EMBED_SIZEOF(s_escapes[0]), "\\<>");
        from = at;
        if (found)
        {
            unsigned int low = 0u;
            // a code point past 16 bits is two escapes, the high part and the low part
            const int pair = (code >= 0xd800u) && (code < 0xdc00u) && carry_code(text, at + 6u, &low) &&
                             (low >= 0xdc00u) && (low < 0xe000u);
            carry_code_put(out, pair ? (0x10000u + ((code - 0xd800u) << 10u) + (low - 0xdc00u)) : code);
            from += pair ? 12u : 6u;
        }
    }
}

void map_carry_json_put(VerbaLinea *out, StatementWord value)
{
    const unsigned int count = EMBED_SIZEOF(s_parts) / EMBED_SIZEOF(s_parts[0]);
    const char *const line_end =
        EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = value.text, .cap = value.length, .byte = '\n');
    if (line_end == EMBED_NULL)
    {
        carry_swaps_put(out, value, s_parts, count, "&\\");
        return;
    }
    // a value of one word has no line end, and one with it is the lines of a body
    unsigned int next = 0u;
    unsigned int lines = 0u;
    while (next < value.length)
    {
        StatementWord words[REDDO2D_WORDS];
        unsigned int words_count = 0u;
        const StatementLine line = statement_line(value.text, value.length, next);
        next = line.next;
        if ((line.length == 0u) ||
            (statement_words_split(line.text, line.length, words, &words_count) != REDDO2D_READ) || (words_count < 2u))
        {
            continue;
        }
        mmgr_line_put(out, (lines != 0u) ? "\\n" : "");
        carry_swaps_put(out, words[1], s_parts, count, "&\\");
        lines += 1u;
    }
}

StatementWord map_carry_lines(const char *text, unsigned int length, unsigned int at)
{
    unsigned int next = at;
    unsigned int end = at;
    int inside = 1;
    while (inside && (next < length))
    {
        const StatementLine line = statement_line(text, length, next);
        inside = statement_begins(line, "line");
        end = inside ? line.next : end;
        next = line.next;
    }
    return (StatementWord){text + at, end - at};
}

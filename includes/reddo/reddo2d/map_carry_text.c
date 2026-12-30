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

void map_carry_json_shown(VerbaLinea *out, StatementWord text)
{
    carry_swaps_put(out, text, s_escapes, EMBED_SIZEOF(s_escapes) / EMBED_SIZEOF(s_escapes[0]), "\\<>");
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

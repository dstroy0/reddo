// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// json_text_blank.c: the blanks of a JSON file that are not those of its ruleset, as in a file that a person changed by
// hand. The text has a statement for each place between two words of the file with other blanks:
//
//     blank <place> "<blanks>"
//
// The place counts the words of the file before it. A word is a string, a number, `true`, `false`, `null`, or one of
// the marks of the format, as those of JSON are. In the blanks, `\t` is a tab, `\n` a line end and `\r` a return. A
// change of the text moves the places, and the file is then the same JSON with its blanks in other places
#include "cellularum_laboro/cellularum_laboro.h"
#include "json_text_internal.h"
#include "memoria_operor/memoria_operor.h"

#define BLANK_BYTES " \t\r\n"
// the marks of a format at most
#define BLANK_MARKS_MOST 16u

// A walk over the words of a file: its bytes and the place in them. `blanks` has the blanks before the word, and `word`
// has the word, which is empty at the end of the file. `marks` has each byte that is a word of its own. With `;` among
// them a comment is one word, from that byte to the end of its line. `ends` has each byte that ends another word
typedef struct
{
    const char *marks;
    char ends[BLANK_MARKS_MOST + EMBED_SIZEOF(BLANK_BYTES) + 1u];
    const char *text;
    unsigned long long length;
    unsigned long long at;
    StatementWord blanks;
    StatementWord word;
} BlankWalk;

// the bytes of `walk` from its place on that are of the set `set`, or with `other` those that are not
static unsigned int blank_span(const BlankWalk *walk, const char *set, int other)
{
    const char *const from = walk->text + walk->at;
    const embed_word left = (embed_word)(walk->length - walk->at);
    // the span lies inside the file, which is below REDDO2D_FILE_BYTES
    return (unsigned int)(other ? EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = from, .cap = left, .other = set)
                                : EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = from, .cap = left, .other = set));
}

// the bytes of the comment at the place of `walk`, with no line end
static unsigned int blank_comment(const BlankWalk *walk)
{
    const unsigned int length = blank_span(walk, "\n", 1);
    return length - ((walk->text[walk->at + length - 1u] == '\r') ? 1u : 0u);
}

// the bytes of the word at the place of `walk` that is no string, which is not at the end of the file
static unsigned int blank_word(const BlankWalk *walk)
{
    // Explicit cast reads the byte with no sign, as a search of a byte takes it
    const embed_u8 first = (embed_u8)walk->text[walk->at];
    const embed_word marks = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = walk->marks, .cap = BLANK_MARKS_MOST);
    const int mark =
        EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = walk->marks, .cap = marks, .byte = first) != EMBED_NULL;
    return mark ? ((first == ';') ? blank_comment(walk) : 1u) : blank_span(walk, walk->ends, 1);
}

// the walk over the words of `file`, a format with the marks `marks`
static BlankWalk blank_walk(StatementWord file, const char *marks)
{
    BlankWalk walk = {.marks = marks, .text = file.text, .length = file.length};
    VerbaLinea line = mmgr_line_over(walk.ends, EMBED_SIZEOF(walk.ends));
    mmgr_line_put(&line, BLANK_BYTES "\"");
    mmgr_line_put(&line, marks);
    (void)mmgr_line_finish(&line);
    return walk;
}

// the next word of the walk with the blanks before it
static void blank_next(BlankWalk *walk)
{
    const unsigned int blanks = blank_span(walk, BLANK_BYTES, 0);
    walk->blanks = (StatementWord){walk->text + walk->at, blanks};
    walk->at += blanks;
    const unsigned long long from = walk->at;
    const char first = (from < walk->length) ? walk->text[from] : '\0';
    if (first == '"')
    {
        walk->at += 1ULL;
        int open = 1;
        while (open)
        {
            walk->at += blank_span(walk, "\"\\", 1);
            // an escape has two bytes at least, and the second one can be a quote
            const int escape = ((walk->at + 1ULL) < walk->length) && (walk->text[walk->at] == '\\');
            open = escape;
            walk->at += escape ? 2ULL : 0ULL;
        }
        walk->at += (walk->at < walk->length) ? 1ULL : 0ULL;
    }
    else
    {
        walk->at += (from < walk->length) ? blank_word(walk) : 0u;
    }
    // the word is below REDDO2D_FILE_BYTES
    walk->word = (StatementWord){walk->text + from, (unsigned int)(walk->at - from)};
}

static int blank_same(StatementWord one, StatementWord other)
{
    return (one.length == other.length) &&
           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = one.text, .other = other.text, .bytes = one.length) == 0);
}

int json_blanks_found(StatementWord file, StatementWord made, const char *marks, VerbaLinea *out)
{
    BlankWalk own = blank_walk(file, marks);
    BlankWalk other = blank_walk(made, marks);
    unsigned int place = 0u;
    int same = 1;
    int more = 1;
    while (same && more)
    {
        blank_next(&own);
        blank_next(&other);
        same = blank_same(own.word, other.word);
        more = own.word.length != 0u;
        if (same && !blank_same(own.blanks, other.blanks))
        {
            mmgr_line_put(out, JSON_BLANK " ");
            mmgr_line_decimal(out, place, 1u);
            mmgr_line_put(out, " \"");
            // each blank is a step, as each has its own letter
            for (unsigned int at = 0u; at < own.blanks.length; at += 1u)
            {
                const char byte = own.blanks.text[at];
                mmgr_line_put(out, (byte == '\t') ? "\\t" : ((byte == '\n') ? "\\n" : ((byte == '\r') ? "\\r" : " ")));
            }
            mmgr_line_put(out, "\"\n");
        }
        place += 1u;
    }
    return same;
}

// the blanks of the word `word` of a statement onto `out`
static void blank_put(VerbaLinea *out, StatementWord word)
{
    unsigned int at = 0u;
    while (at < word.length)
    {
        // the span lies inside the word
        const unsigned int plain = (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = word.text + at,
                                                            .cap = word.length - at, .other = " ");
        (void)mmgr_line_put_n(out, word.text + at, plain);
        at += plain;
        if ((at + 1u) < word.length)
        {
            const char letter = word.text[at + 1u];
            mmgr_line_put(out, (letter == 't') ? "\t" : ((letter == 'n') ? "\n" : ((letter == 'r') ? "\r" : "")));
        }
        at += (at < word.length) ? 2u : 0u;
    }
}

void json_blanks_put(StatementWord statements, StatementWord made, const char *marks, VerbaLinea *out)
{
    BlankWalk walk = blank_walk(made, marks);
    unsigned int next = 0u;
    unsigned int place = 0u;
    double wanted = -1.0;
    StatementWord blanks = {"", 0u};
    int more = 1;
    while (more)
    {
        blank_next(&walk);
        // the places go up from statement to statement
        while ((wanted < (double)place) && (next < statements.length))
        {
            StatementWord words[REDDO2D_WORDS];
            unsigned int count = 0u;
            const StatementLine line = statement_line(statements.text, statements.length, next);
            next = line.next;
            const int read = (statement_words_split(line.text, line.length, words, &count) == REDDO2D_READ) &&
                             (count == 3u) && (statement_number(words[1], &wanted) == REDDO2D_READ);
            blanks = read ? words[2] : blanks;
        }
        if (wanted == (double)place)
        {
            blank_put(out, blanks);
        }
        else
        {
            (void)mmgr_line_put_n(out, walk.blanks.text, walk.blanks.length);
        }
        (void)mmgr_line_put_n(out, walk.word.text, walk.word.length);
        more = walk.word.length != 0u;
        place += 1u;
    }
}

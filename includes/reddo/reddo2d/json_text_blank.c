// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// json_text_blank.c: the blanks of a JSON file that are not those of its ruleset, as in a file that a person changed by
// hand. The text has a statement for each place between two words of the file with other blanks:
//
//     blank <place> "<blanks>"
//
// The place counts the words of the file before it. A word is a string, a number, `true`, `false`, `null`, or one of
// the marks of JSON. In the blanks, `\t` is a tab, `\n` a line end and `\r` a return. A change of the text moves the
// places, and the file is then the same JSON with its blanks in other places
#include "cellularum_laboro/cellularum_laboro.h"
#include "json_text_internal.h"
#include "memoria_operor/memoria_operor.h"

#define BLANK_BYTES " \t\r\n"
#define BLANK_MARKS "{}[],:"

// A walk over the words of a file: its bytes and the place in them. `blanks` has the blanks before the word, and `word`
// has the word, which is empty at the end of the file
typedef struct
{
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
        const unsigned int other = (from < walk->length) ? blank_span(walk, BLANK_BYTES BLANK_MARKS "\"", 1) : 0u;
        walk->at += (other != 0u) ? other : ((from < walk->length) ? 1u : 0u);
    }
    // the word is below REDDO2D_FILE_BYTES
    walk->word = (StatementWord){walk->text + from, (unsigned int)(walk->at - from)};
}

static int blank_same(StatementWord one, StatementWord other)
{
    return (one.length == other.length) &&
           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = one.text, .other = other.text, .bytes = one.length) == 0);
}

int json_blanks_found(StatementWord file, StatementWord made, VerbaLinea *out)
{
    BlankWalk own = {.text = file.text, .length = file.length};
    BlankWalk other = {.text = made.text, .length = made.length};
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

void json_blanks_put(StatementWord statements, StatementWord made, VerbaLinea *out)
{
    BlankWalk walk = {.text = made.text, .length = made.length};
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

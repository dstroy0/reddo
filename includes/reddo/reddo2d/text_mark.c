// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// text_mark.c: the marks in a text that a cutscene shows. The first byte of a mark tells its kind. A bracket holds the
// name of a variable, and a brace holds a tag with a number or a color after its sign of equality
#include "text_mark.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "game_internal.h"
#include "memoria_operor/memoria_operor.h"
#include "text/utf8/utf8.h"

// the front of a variable of the game
static const char s_global_front[] = "global.";
#define MARK_GLOBAL (EMBED_SIZEOF(s_global_front) - 1u)

// a tag: its word, its kind, whether it takes a value, and the most of its number
typedef struct
{
    const char *word;
    unsigned int kind;
    unsigned int valued;
    double most;
} MarkTag;

// A `w` with a number waits that many seconds. `cps` is the count of the characters in a second, as Ren'Py names it
static const MarkTag s_tags[] = {{"w", REDDO2D_MARK_WAIT, 0u, 0.0},           {"w", REDDO2D_MARK_WAIT, 1u, 3600.0},
                                 {"nw", REDDO2D_MARK_NO_WAIT, 0u, 0.0},       {"color", REDDO2D_MARK_COLOR, 1u, 0.0},
                                 {"/color", REDDO2D_MARK_COLOR_END, 0u, 0.0}, {"cps", REDDO2D_MARK_SPEED, 1u, 10000.0},
                                 {"/cps", REDDO2D_MARK_SPEED, 0u, 0.0}};
#define MARK_TAGS (EMBED_SIZEOF(s_tags) / EMBED_SIZEOF(s_tags[0]))

// the entities of a text, and the character of each
static const struct
{
    const char *word;
    unsigned int code;
} s_entities[] = {{"&quot;", '"'}, {"&amp;", '&'}, {"&#10;", '\n'}};
#define MARK_ENTITIES (EMBED_SIZEOF(s_entities) / EMBED_SIZEOF(s_entities[0]))

// The word between the bracket or the brace at `open` and the one that closes it, with no text where it does not close.
// A bracket can have the index of an array inside it
static StatementWord mark_inside(const char *open, char close)
{
    const embed_word room = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = open, .cap = REDDO2D_CHAIN_BYTES);
    const char marks[3] = {open[0], close, '\0'};
    unsigned int depth = 1u;
    embed_word at = 1u;
    while (at < room)
    {
        at += EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = open + at, .cap = room - at, .other = marks);
        if (at >= room)
        {
            break;
        }
        depth = (open[at] == close) ? (depth - 1u) : (depth + 1u);
        if (depth == 0u)
        {
            // the word lies inside a text below REDDO2D_CHAIN_BYTES
            return (StatementWord){open + 1, (unsigned int)at - 1u};
        }
        at += 1u;
    }
    return (StatementWord){EMBED_NULL, 0u};
}

// the variable of the word `word` into `mark`
static unsigned int mark_variable(const Reddo2dGame *game, StatementWord word, Reddo2dTextMark *mark)
{
    if ((word.length <= MARK_GLOBAL) ||
        (EMBED_CALL(memor.cmp, MemoriaCfg, .src = word.text, .other = s_global_front, .bytes = MARK_GLOBAL) != 0))
    {
        return REDDO2D_NAME_UNKNOWN;
    }
    mark->kind = REDDO2D_MARK_VALUE;
    return game_reference_read(game, (StatementWord){word.text + MARK_GLOBAL, word.length - (unsigned int)MARK_GLOBAL},
                               &mark->source, &mark->value, mark->element);
}

unsigned int reddo2d_text_plain(StatementWord word, char *plain)
{
    unsigned int bytes = 0u;
    unsigned int at = 0u;
    while (at < word.length)
    {
        // a span lies inside the word
        const unsigned int run = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = word.text + at,
                                                          .cap = word.length - at, .other = "&");
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = plain + bytes, .src = word.text + at, .bytes = run);
        bytes += run;
        at += run;
        if (at >= word.length)
        {
            break;
        }
        unsigned int code = '&';
        unsigned int length = 1u;
        for (unsigned int each = 0u; each < MARK_ENTITIES; each += 1u)
        {
            if (EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = word.text + at, .cap = word.length - at,
                           .other = s_entities[each].word))
            {
                code = s_entities[each].code;
                // an entity has a few bytes
                length = (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = s_entities[each].word,
                                                  .cap = REDDO2D_CHAIN_BYTES);
            }
        }
        // the character of an entity is of ASCII
        plain[bytes] = (char)code;
        bytes += 1u;
        at += length;
    }
    plain[bytes] = '\0';
    return bytes;
}

// the value `value` of the tag `tag` into `mark`
static unsigned int mark_valued(const MarkTag *tag, StatementWord value, Reddo2dTextMark *mark)
{
    double number = 0.0;
    if (tag->kind == REDDO2D_MARK_COLOR)
    {
        const int hashed = (value.length != 0u) && (value.text[0] == '#');
        const unsigned int answer =
            hashed ? statement_color((StatementWord){value.text + 1, value.length - 1u}, 6u, &number) : REDDO2D_NUMBER;
        // a color of 6 digits is below 2^24
        mark->value = 0xff000000u | (unsigned int)number;
        return answer;
    }
    const unsigned int answer = statement_number(value, &number);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    return ((number < 0.0) || (number > tag->most)) ? REDDO2D_RANGE : statement_fixed(number, &mark->number);
}

// the tag of the word `word` into `mark`
static unsigned int mark_tagged(StatementWord word, Reddo2dTextMark *mark)
{
    const unsigned int name =
        (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = word.text, .cap = word.length, .other = "=");
    const unsigned int valued = (name < word.length) ? 1u : 0u;
    for (unsigned int at = 0u; at < MARK_TAGS; at += 1u)
    {
        const MarkTag *const tag = &s_tags[at];
        if ((tag->valued == valued) && statement_word_is((StatementWord){word.text, name}, tag->word))
        {
            mark->kind = tag->kind;
            // the end of a speed gives the speed of a text with no tag
            mark->number = (tag->kind == REDDO2D_MARK_SPEED) ? REDDO2D_FIXED(REDDO2D_MARK_SPEED_DEFAULT) : 0;
            return (valued != 0u)
                       ? mark_valued(tag, (StatementWord){word.text + name + 1u, word.length - name - 1u}, mark)
                       : REDDO2D_READ;
        }
    }
    return REDDO2D_UNKNOWN;
}

// the character at `at` of `text` into `mark`, one of UTF-8 or that of an entity
static unsigned int mark_character(const char *text, unsigned int at, Reddo2dTextMark *mark)
{
    const embed_word size = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = REDDO2D_CHAIN_BYTES);
    for (unsigned int each = 0u; (text[at] == '&') && (each < MARK_ENTITIES); each += 1u)
    {
        if (EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = text + at, .cap = size - at,
                       .other = s_entities[each].word))
        {
            mark->value = s_entities[each].code;
            // an entity has a few bytes
            mark->bytes = (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = s_entities[each].word,
                                                   .cap = REDDO2D_CHAIN_BYTES);
            return REDDO2D_READ;
        }
    }
    unsigned long long bytes = 0ULL;
    mark->value = EMBED_CALL(utf8_at.character, Utf8AtCfg, .text = text, .at = at, .size = size, .length = &bytes);
    // a character has 4 bytes at most
    mark->bytes = (unsigned int)bytes;
    return REDDO2D_READ;
}

unsigned int reddo2d_text_mark_read(const Reddo2dGame *game, const char *text, unsigned int at, Reddo2dTextMark *mark)
{
    const char first = text[at];
    *mark = (Reddo2dTextMark){.kind = REDDO2D_MARK_CHARACTER, .bytes = 1u};
    if (first == '\0')
    {
        mark->kind = REDDO2D_MARK_END;
        mark->bytes = 0u;
        return REDDO2D_READ;
    }
    if (first == '\n')
    {
        mark->kind = REDDO2D_MARK_LINE;
        return REDDO2D_READ;
    }
    if ((first != '[') && (first != '{'))
    {
        return mark_character(text, at, mark);
    }
    if (text[at + 1u] == first)
    {
        // a bracket and a brace are characters of ASCII
        mark->value = (unsigned int)first;
        mark->bytes = 2u;
        return REDDO2D_READ;
    }
    const StatementWord word = mark_inside(text + at, (first == '[') ? ']' : '}');
    if (word.text == EMBED_NULL)
    {
        return REDDO2D_UNKNOWN;
    }
    mark->bytes = word.length + 2u;
    return (first == '[') ? mark_variable(game, word, mark) : mark_tagged(word, mark);
}

unsigned int reddo2d_text_marks_checked(const Reddo2dGame *game, const char *text)
{
    Reddo2dTextMark mark = {.kind = REDDO2D_MARK_LINE};
    unsigned int answer = REDDO2D_READ;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (mark.kind != REDDO2D_MARK_END); at += mark.bytes)
    {
        answer = reddo2d_text_mark_read(game, text, at, &mark);
    }
    return answer;
}

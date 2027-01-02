// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_text_blank.c: the bytes between the words of an XML file that are not those of an export. They are the blanks,
// the comments, the declaration, and the quote before a value. The text has these statements after the `end` of its
// root:
//
//     indent "<blanks>"
//     blank <place> "<bytes>"
//
// `indent` has the blanks of one depth, where they are not one blank. `blank` has the bytes before the word at the
// place, and the place counts the words of the file before it. A word is a name with the mark of its tag, `=`, a value,
// `>`, `/>`, or a part of a text with no blank in it. A value closes with the quote that opened it.
//
// A word of the file can have other bytes than that of an export and still read the same. Those are a double quote with
// no entity, a line end in a value, and tiles with other bytes between them. Then `blank <place> "<bytes>" "<word>"`
// keeps the word of the file. A text with CDATA in it is one word up to the next tag.
//
// In the bytes, `\t` is a tab, `\n` a line end, `\r` a return, `\q` a double quote and `\\` a backslash.
//
//     between "<bytes>"
//
// `between` has the bytes between two tiles of a line, where they are not one comma.
//
// A change of the text moves the places. The bytes then go only where the file stays the same XML with them. A comment
// waits for the next place between two tags, and thus the file keeps it
#include "map_text_internal.h"
#include "map_words.h"
#include "memoria_operor/memoria_operor.h"

#define BLANK_BYTES " \t\r\n"
#define BLANK_LETTERS " \\tnr"
#define BLANK_ENTITY "&quot;"
#define BLANK_CDATA "<![CDATA["
#define BLANK_CDATA_END "]]>"
#define BLANK_TILES "0123456789"
#define BLANK_BETWEEN ","

// how the bytes of a word read: as a text, as a value with a blank for each line end, or as tiles
#define READ_TEXT 0u
#define READ_VALUE 1u
#define READ_TILES 2u
// what a read gives past the last byte, and for a `&` that begins another entity than the five of XML
#define READ_END 0xffffu
#define READ_MARK 0x100u
// the bytes that a read does not take as they are
#define READ_ODD " \t\r\n&<]-,\\\""

// The bytes between two words at most. Each of them has two bytes in a statement at most, and thus the statement fits
#define BLANK_MOST 32000u
_Static_assert(((2u * BLANK_MOST) + 64u) < REDDO2D_STATEMENT, "each statement must fit its line");
// the bytes of the blanks of one depth at most
#define BLANK_INDENT 64u

// where a walk is: between two tags, inside a tag, or after the `=` of a value
#define WALK_CONTENT 0u
#define WALK_TAG 1u
#define WALK_VALUE 2u

// A walk over the words of a file: its bytes and the place in them. `before` has the bytes before the word, and `where`
// tells where they are. `ended` is 1 past the last word. `fresh` is 1 after the end of a tag, and `first` is 1 for a
// word right after one. `tiles` is 1 inside an element of tiles, whose words are whole lines. `joined` is 1 for a
// word that is all the text up to the next tag
typedef struct
{
    const char *text;
    unsigned int length;
    unsigned int at;
    unsigned int next;
    unsigned int where;
    StatementWord before;
    StatementWord word;
    int ended;
    int fresh;
    int first;
    int tiles;
    int joined;
} BlankWalk;

// The bytes of a word as a reader of XML takes them. With `letters` the word is in the letters of a statement. `cdata`
// is 1 inside CDATA, and `begun` is 1 after the first tile
typedef struct
{
    StatementWord word;
    unsigned int at;
    unsigned int mode;
    int letters;
    int cdata;
    int begun;
} BlankRead;

// A statement `blank`: its place, its bytes, and its word with no bytes for none. `is` is 0 past the last one
typedef struct
{
    double place;
    StatementWord bytes;
    StatementWord word;
    int is;
} BlankStatement;

// the bytes from the place of `walk` on that are of the set `set`, or with `other` those that are not
static unsigned int walk_span(const BlankWalk *walk, const char *set, int other)
{
    const char *const from = walk->text + walk->at;
    const embed_word left = walk->length - walk->at;
    // the span lies inside the file, whose length is an unsigned int
    return (unsigned int)(other ? EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = from, .cap = left, .other = set)
                                : EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = from, .cap = left, .other = set));
}

// whether the terminated `mark` is at the place of `walk`
static int walk_begins(const BlankWalk *walk, const char *mark)
{
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = mark, .cap = 16u);
    return (length <= (walk->length - walk->at)) &&
           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = walk->text + walk->at, .other = mark, .bytes = length) == 0);
}

// the place of `walk` past the next terminated `mark`, or at the end of the file
static void walk_past(BlankWalk *walk, const char *mark)
{
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = mark, .cap = 16u);
    const char *const found =
        EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = walk->text + walk->at, .cap = walk->length - walk->at,
                   .other = mark, .other_len = length, .other_cap = length);
    // the mark lies inside the file, whose length is an unsigned int
    walk->at = (found != EMBED_NULL) ? (unsigned int)((found - walk->text) + (long long)length) : walk->length;
}

// the blanks and the markup with no element at the place of `walk`: comments, declarations and a DOCTYPE
static void walk_content_passed(BlankWalk *walk)
{
    int more = 1;
    while (more)
    {
        walk->at += walk_span(walk, BLANK_BYTES, 0);
        const int comment = walk_begins(walk, "<!--");
        const int typed = walk_begins(walk, "<!DOCTYPE");
        more = comment || typed || walk_begins(walk, "<?");
        if (typed)
        {
            // a DOCTYPE can hold declarations in brackets
            const unsigned int plain = walk_span(walk, "[>", 1);
            const int held = ((walk->at + plain) < walk->length) && (walk->text[walk->at + plain] == '[');
            walk_past(walk, held ? "]" : ">");
            if (held)
            {
                walk_past(walk, ">");
            }
        }
        else if (more)
        {
            walk_past(walk, comment ? "-->" : "?>");
        }
    }
}

// The place of the next tag after the text at the place of `walk`. CDATA and markup with no element are in that text.
// `joined` is then 1 where its words are not those of an export: it has CDATA, or a comment with no blank round it
static unsigned int walk_tag_found(const BlankWalk *walk, int *joined)
{
    BlankWalk ahead = *walk;
    int more = 1;
    int touched = 0;
    *joined = 0;
    while (more)
    {
        const unsigned int text = walk_span(&ahead, "<", 1);
        const unsigned int blanks = walk_span(&ahead, BLANK_BYTES, 0);
        *joined = *joined || (touched && (text != 0u) && (blanks == 0u));
        ahead.at += text;
        // a comment right after another one keeps what the first one touched
        touched = (text == 0u) ? touched
                               : (EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = BLANK_BYTES, .cap = 4u,
                                             .byte = ahead.text[ahead.at - 1u]) == EMBED_NULL);
        const int raw = walk_begins(&ahead, BLANK_CDATA);
        const int comment = walk_begins(&ahead, "<!--");
        more = raw || comment || walk_begins(&ahead, "<?");
        *joined = *joined || raw;
        if (more)
        {
            walk_past(&ahead, raw ? BLANK_CDATA_END : (comment ? "-->" : "?>"));
        }
    }
    return ahead.at;
}

// The next word of the walk with the bytes before it. With `whole` the text up to the next tag is one word, and so is
// a text that walk_tag_found joins
static void walk_next(BlankWalk *walk, int whole)
{
    const unsigned int from = walk->at;
    int joined = 0;
    walk->where = walk->next;
    walk->first = walk->fresh && (walk->where == WALK_CONTENT);
    walk->fresh = 0;
    const unsigned int tag_at = walk->first ? walk_tag_found(walk, &joined) : from;
    walk->joined = walk->first && (whole || joined);
    if (walk->joined)
    {
        walk->before = (StatementWord){walk->text + from, 0u};
        walk->word = (StatementWord){walk->text + from, tag_at - from};
        walk->at = tag_at;
        walk->ended = 0;
        return;
    }
    if (walk->where == WALK_CONTENT)
    {
        // the mark of UTF-8 is before the first tag of a file
        walk->at += (from == 0u) ? walk_span(walk, "<", 1) : 0u;
        walk_content_passed(walk);
    }
    else
    {
        walk->at += walk_span(walk, BLANK_BYTES, 0);
        const int quoted = (walk->where == WALK_VALUE) && (walk->at < walk->length);
        walk->at += (quoted && ((walk->text[walk->at] == '"') || (walk->text[walk->at] == '\''))) ? 1u : 0u;
    }
    const unsigned int word = walk->at;
    walk->before = (StatementWord){walk->text + from, word - from};
    walk->ended = word >= walk->length;
    unsigned int past = 0u;
    if (walk->ended)
    {
        walk->word = (StatementWord){walk->text + word, 0u};
        return;
    }
    if (walk->where == WALK_VALUE)
    {
        const char quote[2] = {(word != from) ? walk->text[word - 1u] : '"', '\0'};
        walk->at += walk_span(walk, quote, 1);
        // the closing quote is no part of the word
        past = (walk->at < walk->length) ? 1u : 0u;
        walk->next = WALK_TAG;
    }
    else if (walk->where == WALK_TAG)
    {
        const char first = walk->text[word];
        const unsigned int name = walk_span(walk, BLANK_BYTES "=/>\"'", 1);
        const unsigned int mark = walk_begins(walk, "/>") ? 2u : 1u;
        walk->at += (name != 0u) ? name : mark;
        walk->next = (first == '=') ? WALK_VALUE : (((first == '>') || (mark == 2u)) ? WALK_CONTENT : WALK_TAG);
        walk->fresh = walk->next == WALK_CONTENT;
    }
    else
    {
        const int tag = walk->text[word] == '<';
        walk->at += tag ? 2u : 0u;
        walk->at = (walk->at < walk->length) ? walk->at : walk->length;
        walk->at += walk_span(walk, tag ? (BLANK_BYTES "/>") : (walk->tiles ? "\r\n<" : (BLANK_BYTES "<")), 1);
        walk->next = tag ? WALK_TAG : WALK_CONTENT;
        if (tag)
        {
            const StatementWord name = {walk->text + word + 1u, walk->at - word - 1u};
            walk->tiles = statement_word_is(name, map_word_at(MAP_WORD_DATA)) ||
                          statement_word_is(name, map_word_at(MAP_WORD_CHUNK));
        }
        // the blanks at the end of a line of tiles are before the next word
        while (!tag && ((walk->text[walk->at - 1u] == ' ') || (walk->text[walk->at - 1u] == '\t')))
        {
            walk->at -= 1u;
        }
    }
    walk->word = (StatementWord){walk->text + word, walk->at - word};
    walk->at += past;
}

static int blank_same(StatementWord one, StatementWord other)
{
    return (one.length == other.length) &&
           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = one.text, .other = other.text, .bytes = one.length) == 0);
}

// The blanks of the depth before the word of `walk`, which is a tag that begins a line of an export. The answer is 0
// for another word
static unsigned int walk_depth(const BlankWalk *walk)
{
    const int tag = (walk->where == WALK_CONTENT) && (walk->word.length != 0u) && (walk->word.text[0] == '<');
    const int line = tag && (walk->before.length > 1u) && (walk->before.text[0] == '\n');
    const embed_word blanks = line ? EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = walk->before.text + 1u,
                                                .cap = walk->before.length - 1u, .other = " ")
                                   : 0u;
    // the blanks lie inside the file, whose length is an unsigned int
    return (blanks == (walk->before.length - 1u)) ? (unsigned int)blanks : 0u;
}

// Whether the bytes `own` are those that an export with the blanks `indent` of a depth has before the word of `made`
static int blank_indented(const BlankWalk *made, StatementWord own, StatementWord indent)
{
    const unsigned int depth = walk_depth(made);
    if (depth == 0u)
    {
        return blank_same(own, made->before);
    }
    int same = (own.length == (1ULL + ((unsigned long long)depth * indent.length))) && (own.text[0] == '\n');
    for (unsigned int at = 0u; same && (at < depth); at += 1u)
    {
        same = blank_same((StatementWord){own.text + 1u + (at * indent.length), indent.length}, indent);
    }
    return same;
}

void map_bare_put(VerbaLinea *out, StatementWord bytes)
{
    unsigned int at = 0u;
    while (at < bytes.length)
    {
        // the span lies inside the bytes
        const unsigned int plain = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = bytes.text + at,
                                                            .cap = bytes.length - at, .other = "\"");
        (void)mmgr_line_put_n(out, bytes.text + at, plain);
        at += plain;
        mmgr_line_put(out, (at < bytes.length) ? BLANK_ENTITY : "");
        at += (at < bytes.length) ? 1u : 0u;
    }
}

// the byte of a file that the letter `letter` stands for after a backslash
static char blank_byte(char letter)
{
    return (letter == 't') ? '\t' : (letter == 'n') ? '\n' : (letter == 'r') ? '\r' : (letter == 'q') ? '"' : '\\';
}

// whether the terminated `mark` is the next of `read`, and the read then goes past it
static int read_begins(BlankRead *read, const char *mark)
{
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = mark, .cap = 16u);
    const int is =
        (length <= (read->word.length - read->at)) &&
        (EMBED_CALL(memor.cmp, MemoriaCfg, .src = read->word.text + read->at, .other = mark, .bytes = length) == 0);
    // a mark has a few bytes
    read->at += is ? (unsigned int)length : 0u;
    return is;
}

// the next byte of `read`, with no entity read, or READ_END
static unsigned int read_byte(BlankRead *read)
{
    if (read->at >= read->word.length)
    {
        return READ_END;
    }
    const char byte = read->word.text[read->at];
    const int letter = read->letters && (byte == '\\') && ((read->at + 1u) < read->word.length);
    const char own = letter ? blank_byte(read->word.text[read->at + 1u]) : byte;
    read->at += letter ? 2u : 1u;
    return (unsigned char)own;
}

// The next byte that a reader of XML takes from `read`, or READ_END. CDATA has no entities
static unsigned int read_taken(BlankRead *read)
{
    static const struct
    {
        const char *word;
        unsigned int byte;
    } s_entities[] = {{BLANK_ENTITY, '"'}, {"&amp;", '&'}, {"&lt;", '<'}, {"&gt;", '>'}, {"&apos;", '\''}};
    int marks = 1;
    while (marks)
    {
        const int opens = !read->cdata && read_begins(read, BLANK_CDATA);
        const int closes = read->cdata && read_begins(read, BLANK_CDATA_END);
        const int comment = !read->cdata && !opens && (read->mode != READ_VALUE) && read_begins(read, "<!--");
        const int other = !read->cdata && !opens && !comment && (read->mode != READ_VALUE) && read_begins(read, "<?");
        if (comment || other)
        {
            const char *const from = read->word.text + read->at;
            const embed_word left = read->word.length - read->at;
            const unsigned int mark = comment ? 3u : 2u;
            const char *const end = EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = from, .cap = left,
                                               .other = comment ? "-->" : "?>", .other_len = mark, .other_cap = mark);
            // the end lies inside the word
            read->at += (end != EMBED_NULL) ? ((unsigned int)(end - from) + mark) : (unsigned int)left;
        }
        read->cdata = (read->cdata || opens) && !closes;
        marks = opens || closes || comment || other;
    }
    for (unsigned int at = 0u; !read->cdata && (at < (EMBED_SIZEOF(s_entities) / EMBED_SIZEOF(s_entities[0])));
         at += 1u)
    {
        if (read_begins(read, s_entities[at].word))
        {
            return s_entities[at].byte;
        }
    }
    const unsigned int byte = read_byte(read);
    if ((byte == '&') && !read->cdata)
    {
        return READ_MARK;
    }
    if (byte == '\r')
    {
        // a return with a line feed after it is one line end
        const BlankRead kept = *read;
        *read = (read_byte(read) == '\n') ? *read : kept;
    }
    const int line = (byte == '\r') || (byte == '\n');
    return line ? ((read->mode == READ_VALUE) ? ' ' : '\n') : byte;
}

// the same for tiles, with one comma for all the bytes between two of them, and none before the first or after the last
static unsigned int read_next(BlankRead *read)
{
    unsigned int byte = read_taken(read);
    int parted = 0;
    while ((read->mode == READ_TILES) && ((byte == ',') || (byte == ' ') || (byte == '\t') || (byte == '\n')))
    {
        const BlankRead kept = *read;
        parted = read->begun;
        byte = read_taken(read);
        const int ends = (byte != ',') && (byte != ' ') && (byte != '\t') && (byte != '\n');
        if (ends && parted && (byte != READ_END))
        {
            *read = kept;
            return ',';
        }
    }
    read->begun = 1;
    return byte;
}

// the bytes at the place of `read` that go as they are
static unsigned int read_plain(const BlankRead *read)
{
    // the span lies inside the word
    return (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = read->word.text + read->at,
                                    .cap = read->word.length - read->at, .other = READ_ODD);
}

// Whether the word `word` of a file reads as the word `made` of an export does in the mode `mode`. With `letters` the
// word is in the letters of a statement
static int blank_reads_same(StatementWord word, StatementWord made, unsigned int mode, int letters)
{
    BlankRead own = {.word = word, .mode = mode, .letters = letters};
    BlankRead other = {.word = made, .mode = mode};
    unsigned int byte = 0u;
    int same = 1;
    while (same && (byte != READ_END))
    {
        const unsigned int one = read_plain(&own);
        const unsigned int two = read_plain(&other);
        const unsigned int plain = (one < two) ? one : two;
        if (plain != 0u)
        {
            same = blank_same((StatementWord){own.word.text + own.at, plain},
                              (StatementWord){other.word.text + other.at, plain});
            own.at += plain;
            other.at += plain;
            own.begun = 1;
            other.begun = 1;
            continue;
        }
        byte = read_next(&own);
        same = read_next(&other) == byte;
    }
    return same;
}

// the mode of the word of `walk`
static unsigned int walk_mode(const BlankWalk *walk)
{
    return (walk->where == WALK_VALUE) ? READ_VALUE : (walk->tiles ? READ_TILES : READ_TEXT);
}

// whether the letters `word` of a statement have a double quote with no entity
static int blank_quote_in(StatementWord word)
{
    unsigned int at = 0u;
    int found = 0;
    while (!found && (at < word.length))
    {
        // the span lies inside the word, and two letters stand for a byte after it
        at += (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = word.text + at, .cap = word.length - at,
                                       .other = "\\");
        found = ((at + 1u) < word.length) && (word.text[at + 1u] == 'q');
        at += 2u;
    }
    return found;
}

void map_quoted_put(VerbaLinea *out, StatementWord bytes)
{
    unsigned int at = 0u;
    mmgr_line_ch(out, '"');
    while (at < bytes.length)
    {
        // the span lies inside the bytes
        const unsigned int plain = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = bytes.text + at,
                                                            .cap = bytes.length - at, .other = "\t\r\n\"\\");
        (void)mmgr_line_put_n(out, bytes.text + at, plain);
        at += plain;
        if (at < bytes.length)
        {
            const char byte = bytes.text[at];
            mmgr_line_put(out, (byte == '\t')   ? "\\t"
                               : (byte == '\n') ? "\\n"
                               : (byte == '\r') ? "\\r"
                               : (byte == '"')  ? "\\q"
                                                : "\\\\");
            at += 1u;
        }
    }
    mmgr_line_ch(out, '"');
}

void map_unquoted_put(VerbaLinea *out, StatementWord bytes)
{
    unsigned int at = 0u;
    while (at < bytes.length)
    {
        // the span lies inside the word
        const unsigned int plain = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = bytes.text + at,
                                                            .cap = bytes.length - at, .other = "\\");
        (void)mmgr_line_put_n(out, bytes.text + at, plain);
        at += plain;
        if ((at + 1u) < bytes.length)
        {
            mmgr_line_ch(out, blank_byte(bytes.text[at + 1u]));
        }
        at += (at < bytes.length) ? 2u : 0u;
    }
}

// the bytes of the word of `walk` from the byte `at` on up to the next place between two tiles, or to its end
static unsigned int walk_tile_span(const BlankWalk *walk, unsigned int at)
{
    unsigned int next = at;
    int more = walk->where == WALK_CONTENT;
    while (more)
    {
        // the span lies inside the word
        next += (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = walk->word.text + next,
                                         .cap = walk->word.length - next, .other = BLANK_BETWEEN);
        const int tile =
            ((next + 1u) < walk->word.length) &&
            (EMBED_CALL(cellul.digit, CatenaFinitaCfg, .src = walk->word.text, .at = next + 1u) != EMBED_FALSE);
        more = !tile && (next < walk->word.length);
        next += more ? 1u : 0u;
    }
    return (walk->where == WALK_CONTENT) ? (next - at) : (walk->word.length - at);
}

// Whether the word `own` of a file is that of `made`, with the bytes `between` between two tiles
static int blank_word_same(const BlankWalk *made, StatementWord own, StatementWord between)
{
    if (!made->tiles || statement_word_is(between, BLANK_BETWEEN))
    {
        return blank_same(own, made->word);
    }
    unsigned int at = 0u;
    unsigned int place = 0u;
    int same = 1;
    while (same && (at < made->word.length))
    {
        const unsigned int span = walk_tile_span(made, at);
        const unsigned int gap = ((at + span) < made->word.length) ? between.length : 0u;
        same = ((span + gap) <= (own.length - place)) &&
               blank_same((StatementWord){own.text + place, span}, (StatementWord){made->word.text + at, span}) &&
               blank_same((StatementWord){own.text + place + span, gap}, (StatementWord){between.text, gap});
        at += span + ((gap != 0u) ? 1u : 0u);
        place += span + gap;
    }
    return same && (place == own.length);
}

// The bytes between the first two tiles of a line of the file `file`, whose words are those of `made`
static StatementWord blank_between_found(StatementWord file, StatementWord made)
{
    BlankWalk own = {.text = file.text, .length = file.length};
    BlankWalk other = {.text = made.text, .length = made.length};
    StatementWord between = {BLANK_BETWEEN, 1u};
    int more = 1;
    while (more)
    {
        walk_next(&own, 0);
        walk_next(&other, own.joined);
        const int line = own.tiles && (own.where == WALK_CONTENT);
        // the spans lie inside the word
        const unsigned int tile = (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = own.word.text,
                                                           .cap = own.word.length, .other = BLANK_TILES);
        const unsigned int gap = (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = own.word.text + tile,
                                                          .cap = own.word.length - tile, .other = ", \t");
        const int two =
            line && (tile != 0u) && (gap != 0u) && ((tile + gap) < own.word.length) && (gap <= BLANK_INDENT);
        between = two ? (StatementWord){own.word.text + tile, gap} : between;
        more = !two && !own.ended && !other.ended;
    }
    return between;
}

// The blanks of one depth of the file `file`, whose words are those of `made`. They are the blanks of its first line at
// the depth 1
static StatementWord blank_indent_found(StatementWord file, StatementWord made)
{
    BlankWalk own = {.text = file.text, .length = file.length};
    BlankWalk other = {.text = made.text, .length = made.length};
    StatementWord indent = {" ", 1u};
    int more = 1;
    while (more)
    {
        walk_next(&own, 0);
        walk_next(&other, own.joined);
        const int line = (walk_depth(&other) == 1u) && (own.before.length != 0u) &&
                         (own.before.length <= BLANK_INDENT) && (own.before.text[0] == '\n') &&
                         (EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = own.before.text + 1u,
                                     .cap = own.before.length - 1u, .other = " \t") == (own.before.length - 1u));
        indent = line ? (StatementWord){own.before.text + 1u, own.before.length - 1u} : indent;
        more = !line && !own.ended && !other.ended;
    }
    return indent;
}

int map_blanks_found(StatementWord file, StatementWord made, VerbaLinea *out)
{
    BlankWalk own = {.text = file.text, .length = file.length};
    BlankWalk other = {.text = made.text, .length = made.length};
    const StatementWord indent = blank_indent_found(file, made);
    const StatementWord between = blank_between_found(file, made);
    unsigned int place = 0u;
    int same = 1;
    int more = 1;
    if (!statement_word_is(indent, " "))
    {
        mmgr_line_put(out, map_word_at(MAP_WORD_INDENT));
        mmgr_line_ch(out, ' ');
        map_quoted_put(out, indent);
        mmgr_line_ch(out, '\n');
    }
    if (!statement_word_is(between, BLANK_BETWEEN))
    {
        mmgr_line_put(out, map_word_at(MAP_WORD_BETWEEN));
        mmgr_line_ch(out, ' ');
        map_quoted_put(out, between);
        mmgr_line_ch(out, '\n');
    }
    while (same && more)
    {
        walk_next(&own, 0);
        walk_next(&other, own.joined);
        const int bare = !blank_word_same(&other, own.word, between);
        const unsigned long long bytes = (unsigned long long)own.before.length + (bare ? own.word.length : 0u);
        same = (!bare || blank_reads_same(own.word, other.word, walk_mode(&other), 0)) && (own.where == other.where) &&
               (own.ended == other.ended) && (bytes <= BLANK_MOST);
        more = !own.ended;
        if (same && (bare || !blank_indented(&other, own.before, indent)))
        {
            mmgr_line_put(out, map_word_at(MAP_WORD_BLANKS));
            mmgr_line_ch(out, ' ');
            mmgr_line_decimal(out, place, 1u);
            mmgr_line_ch(out, ' ');
            map_quoted_put(out, own.before);
            if (bare)
            {
                mmgr_line_ch(out, ' ');
                map_quoted_put(out, own.word);
            }
            mmgr_line_ch(out, '\n');
        }
        place += 1u;
    }
    return same;
}

// the next statement `blank` of the text `statements` from `next` on
static BlankStatement blank_statement_next(StatementWord statements, unsigned int *next)
{
    BlankStatement statement = {.is = 0};
    while (!statement.is && (*next < statements.length))
    {
        StatementWord words[REDDO2D_WORDS];
        unsigned int count = 0u;
        const StatementLine line = statement_line(statements.text, statements.length, *next);
        *next = line.next;
        statement.is = (statement_words_split(line.text, line.length, words, &count) == REDDO2D_READ) &&
                       ((count == 3u) || (count == 4u)) && statement_word_is(words[0], map_word_at(MAP_WORD_BLANKS)) &&
                       (statement_number(words[1], &statement.place) == REDDO2D_READ);
        statement.bytes = statement.is ? words[2] : statement.bytes;
        statement.word = (statement.is && (count == 4u)) ? words[3] : (StatementWord){"", 0u};
    }
    return statement;
}

// The bytes that the text `statements` gives in its statement `word`, and `none` where it has none
static StatementWord blank_bytes_read(StatementWord statements, unsigned int word, StatementWord none)
{
    StatementWord bytes = none;
    unsigned int next = 0u;
    while (next < statements.length)
    {
        StatementWord words[REDDO2D_WORDS];
        unsigned int count = 0u;
        const StatementLine line = statement_line(statements.text, statements.length, next);
        next = line.next;
        const int is = (statement_words_split(line.text, line.length, words, &count) == REDDO2D_READ) &&
                       (count == 2u) && statement_word_is(words[0], map_word_at(word));
        bytes = is ? words[1] : bytes;
    }
    return bytes;
}

// whether the letters `bytes` of a statement have markup in them, which goes between two tags alone
static int blank_marked(StatementWord bytes)
{
    return EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = bytes.text, .cap = bytes.length, .byte = '<') != EMBED_NULL;
}

// whether the file stays the same XML with the letters `bytes` of a statement before the word of `made`
static int blank_fits(const BlankWalk *made, StatementWord bytes)
{
    if (made->where == WALK_CONTENT)
    {
        const int tag = (made->word.length != 0u) && (made->word.text[0] == '<');
        // a word right after a tag needs no blank
        return (bytes.length != 0u) || (made->before.length == 0u) || made->ended || tag || made->first;
    }
    // the value of an attribute has its quote as the last byte before it
    const int value = made->where == WALK_VALUE;
    const int one = value && (bytes.length != 0u) && (bytes.text[bytes.length - 1u] == '\'');
    const int two = value && (bytes.length > 1u) && (bytes.text[bytes.length - 1u] == 'q');
    const unsigned int blanks = bytes.length - (one ? 1u : (two ? 2u : 0u));
    const int plain =
        EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = bytes.text, .cap = blanks, .other = BLANK_LETTERS) == blanks;
    const int held = one && (EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = made->word.text, .cap = made->word.length,
                                        .byte = '\'') != EMBED_NULL);
    return plain && (value ? ((one || two) && !held) : ((bytes.length != 0u) || (made->before.length == 0u)));
}

// the bytes of an export before the word of `made`, with the blanks `indent` for each depth
static void blank_made_put(VerbaLinea *out, const BlankWalk *made, StatementWord indent)
{
    const unsigned int depth = walk_depth(made);
    (void)mmgr_line_put_n(out, made->before.text, (depth != 0u) ? 1u : made->before.length);
    for (unsigned int at = 0u; at < depth; at += 1u)
    {
        map_unquoted_put(out, indent);
    }
}

// the word of `made` with the letters `between` between two tiles
static void blank_word_put(VerbaLinea *out, const BlankWalk *made, StatementWord between)
{
    unsigned int at = 0u;
    while (at < made->word.length)
    {
        const unsigned int span = made->tiles ? walk_tile_span(made, at) : (made->word.length - at);
        (void)mmgr_line_put_n(out, made->word.text + at, span);
        at += span;
        if (at < made->word.length)
        {
            map_unquoted_put(out, between);
            at += 1u;
        }
    }
}

void map_blanks_put(StatementWord statements, StatementWord made, VerbaLinea *out)
{
    BlankWalk walk = {.text = made.text, .length = made.length};
    const StatementWord indent = blank_bytes_read(statements, MAP_WORD_INDENT, (StatementWord){" ", 1u});
    const StatementWord given = blank_bytes_read(statements, MAP_WORD_BETWEEN, (StatementWord){BLANK_BETWEEN, 1u});
    // other bytes than blanks and commas would make other tiles
    const int parts =
        (EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = given.text, .cap = given.length, .other = ", \\t") ==
         given.length) &&
        (EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = given.text, .cap = given.length, .byte = ',') != EMBED_NULL);
    const StatementWord between = parts ? given : (StatementWord){BLANK_BETWEEN, 1u};
    unsigned int next = 0u;
    unsigned int place = 0u;
    BlankStatement statement = blank_statement_next(statements, &next);
    int more = 1;
    while (more)
    {
        int laid = 0;
        int single = 0;
        StatementWord bare = {"", 0u};
        walk_next(&walk, statement.is && (statement.place == (double)place) && blank_marked(statement.word));
        // a comment stays for the next place between two tags, and the end of the file takes the rest of them
        while (statement.is && ((statement.place <= (double)place) || walk.ended) &&
               ((walk.where == WALK_CONTENT) || !blank_marked(statement.bytes)))
        {
            const int here = statement.place == (double)place;
            const int fits = (here && !laid) ? blank_fits(&walk, statement.bytes) : blank_marked(statement.bytes);
            if (fits)
            {
                map_unquoted_put(out, statement.bytes);
                single = (statement.bytes.length != 0u) && (statement.bytes.text[statement.bytes.length - 1u] == '\'');
                bare = here ? statement.word : bare;
                laid = 1;
            }
            statement = blank_statement_next(statements, &next);
        }
        if (!laid)
        {
            blank_made_put(out, &walk, indent);
        }
        // a bare double quote would end a value in double quotes
        const int quoted = (walk.where == WALK_VALUE) && !single && blank_quote_in(bare);
        if ((bare.length != 0u) && !quoted && blank_reads_same(bare, walk.word, walk_mode(&walk), 1))
        {
            map_unquoted_put(out, bare);
        }
        else
        {
            blank_word_put(out, &walk, between);
        }
        if ((walk.where == WALK_VALUE) && !walk.ended)
        {
            mmgr_line_ch(out, single ? '\'' : '"');
        }
        more = !walk.ended;
        place += 1u;
    }
}

int map_past_root(StatementLine line)
{
    return statement_begins(line, map_word_at(MAP_WORD_BLANKS)) ||
           statement_begins(line, map_word_at(MAP_WORD_INDENT)) ||
           statement_begins(line, map_word_at(MAP_WORD_BETWEEN));
}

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
// A word of the file can have a double quote with no entity, as a text or a value in single quotes does. The text has
// the entity there, and `blank <place> "<bytes>" "<word>"` keeps the word of the file.
//
// In the bytes, `\t` is a tab, `\n` a line end, `\r` a return, `\q` a double quote and `\\` a backslash.
//
//     file <hash> "<bytes>"
//
// A file can have words that an export does not give in any form, as CDATA, or tiles in lines of another length. Then
// the statements `file` have all the bytes of it, and each goes on from the one before. The export gives them while the
// text before them has that hash, and after a change it writes the text.
//
// A change of the text moves the places. The bytes then go only where the file stays the same XML with them. A comment
// waits for the next place between two tags, and thus the file keeps it
#include "map_text_internal.h"
#include "map_words.h"
#include "memoria_operor/memoria_operor.h"

#define BLANK_BYTES " \t\r\n"
#define BLANK_LETTERS " \\tnr"
#define BLANK_ENTITY "&quot;"

// the bytes of the hash of a text in a statement `file`, with two letters each
#define BLANK_HASH 16u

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
// tells where they are. `ended` is 1 past the last word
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
} BlankWalk;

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

// the next word of the walk with the bytes before it
static void walk_next(BlankWalk *walk)
{
    const unsigned int from = walk->at;
    walk->where = walk->next;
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
    }
    else if (walk_begins(walk, "<![CDATA["))
    {
        walk_past(walk, "]]>");
    }
    else
    {
        const int tag = walk->text[word] == '<';
        walk->at += tag ? 2u : 0u;
        walk->at = (walk->at < walk->length) ? walk->at : walk->length;
        walk->at += walk_span(walk, tag ? (BLANK_BYTES "/>") : (BLANK_BYTES "<"), 1);
        walk->next = tag ? WALK_TAG : WALK_CONTENT;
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

// Whether `made` is the word `word` of a file with each bare double quote as its entity. With `letters` the word is in
// the letters of a statement
static int blank_bare_is(StatementWord word, StatementWord made, int letters)
{
    unsigned int at = 0u;
    unsigned int place = 0u;
    int same = 1;
    while (same && (at < word.length))
    {
        const char *const other = letters ? "\\" : "\"";
        // the span lies inside the word
        const unsigned int plain = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = word.text + at,
                                                            .cap = word.length - at, .other = other);
        same = (plain <= (made.length - place)) &&
               blank_same((StatementWord){word.text + at, plain}, (StatementWord){made.text + place, plain});
        at += plain;
        place += plain;
        if (same && (at < word.length))
        {
            const char letter = ((at + 1u) < word.length) ? word.text[at + 1u] : '\\';
            const char byte = letters ? blank_byte(letter) : '"';
            const StatementWord own = (byte == '"') ? statement_word_of(BLANK_ENTITY) : (StatementWord){&byte, 1u};
            same = (own.length <= (made.length - place)) &&
                   blank_same(own, (StatementWord){made.text + place, own.length});
            at += letters ? 2u : 1u;
            place += own.length;
        }
    }
    return same && (place == made.length);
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
        walk_next(&own);
        walk_next(&other);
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
    while (same && more)
    {
        walk_next(&own);
        walk_next(&other);
        const int bare = !blank_same(own.word, other.word);
        const unsigned long long bytes = (unsigned long long)own.before.length + (bare ? own.word.length : 0u);
        same = (!bare || blank_bare_is(own.word, other.word, 0)) && (own.where == other.where) &&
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

// the blanks of one depth that the text `statements` gives
static StatementWord blank_indent_read(StatementWord statements)
{
    StatementWord indent = {" ", 1u};
    unsigned int next = 0u;
    while (next < statements.length)
    {
        StatementWord words[REDDO2D_WORDS];
        unsigned int count = 0u;
        const StatementLine line = statement_line(statements.text, statements.length, next);
        next = line.next;
        const int is = (statement_words_split(line.text, line.length, words, &count) == REDDO2D_READ) &&
                       (count == 2u) && statement_word_is(words[0], map_word_at(MAP_WORD_INDENT));
        indent = is ? words[1] : indent;
    }
    return indent;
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
        return (bytes.length != 0u) || (made->before.length == 0u) || made->ended || tag;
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

void map_blanks_put(StatementWord statements, StatementWord made, VerbaLinea *out)
{
    BlankWalk walk = {.text = made.text, .length = made.length};
    const StatementWord indent = blank_indent_read(statements);
    unsigned int next = 0u;
    unsigned int place = 0u;
    BlankStatement statement = blank_statement_next(statements, &next);
    int more = 1;
    while (more)
    {
        int laid = 0;
        int single = 0;
        StatementWord bare = {"", 0u};
        walk_next(&walk);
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
        if ((bare.length != 0u) && (single || (walk.where == WALK_CONTENT)) && blank_bare_is(bare, walk.word, 1))
        {
            map_unquoted_put(out, bare);
        }
        else
        {
            (void)mmgr_line_put_n(out, walk.word.text, walk.word.length);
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
           statement_begins(line, map_word_at(MAP_WORD_INDENT)) || statement_begins(line, map_word_at(MAP_WORD_FILE));
}

void map_file_hash(StatementWord text, unsigned char *hash)
{
    Blake3 digest;
    blake3_begun(&digest);
    blake3_taken(&digest, text.text, text.length);
    blake3_digest(&digest, hash);
}

// the word of the hash `hash` onto `out`
static void blank_hash_put(VerbaLinea *out, const unsigned char *hash)
{
    for (unsigned int at = 0u; at < BLANK_HASH; at += 1u)
    {
        mmgr_line_hex(out, hash[at], 2u);
    }
}

void map_file_put(StatementWord file, const unsigned char *hash, VerbaLinea *out)
{
    for (unsigned int at = 0u; at < file.length; at += BLANK_MOST)
    {
        const unsigned int left = file.length - at;
        mmgr_line_put(out, map_word_at(MAP_WORD_FILE));
        mmgr_line_ch(out, ' ');
        blank_hash_put(out, hash);
        mmgr_line_ch(out, ' ');
        map_quoted_put(out, (StatementWord){file.text + at, (left < BLANK_MOST) ? left : BLANK_MOST});
        mmgr_line_ch(out, '\n');
    }
}

int map_file_kept(StatementWord text, StatementWord statements, VerbaLinea *out)
{
    unsigned char hash[BLAKE3_BYTES];
    char name[(2u * BLANK_HASH) + 1u];
    VerbaLinea line = mmgr_line_over(name, EMBED_SIZEOF(name));
    unsigned int next = 0u;
    int kept = 0;
    int is = 1;
    while (is && (next < statements.length))
    {
        StatementWord words[REDDO2D_WORDS];
        unsigned int count = 0u;
        const StatementLine read = statement_line(statements.text, statements.length, next);
        next = read.next;
        is = (statement_words_split(read.text, read.length, words, &count) == REDDO2D_READ) && (count == 3u) &&
             statement_word_is(words[0], map_word_at(MAP_WORD_FILE));
        if (is && !kept)
        {
            // a text with no such statement needs no hash
            map_file_hash(text, hash);
            blank_hash_put(&line, hash);
            (void)mmgr_line_finish(&line);
        }
        is = is && statement_word_is(words[1], name);
        map_unquoted_put(out, is ? words[2] : (StatementWord){"", 0u});
        kept = kept || is;
    }
    return kept && is;
}

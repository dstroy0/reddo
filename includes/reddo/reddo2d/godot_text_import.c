// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// godot_text_import.c: the import of a text file of Godot (godot_text.h). It reads the words of the file in their order
// and writes the statements as it goes. A value whose items are all numbers and strings is on the line of its key, and
// each other value has a body.
//
// The import then makes the file again from its own statements, with each ruleset of the version. The ruleset with the
// fewest differences names the format, and each difference is a statement `blank`
#include "godot_text_internal.h"

#include "text/messages/messages.h"

// the kinds of a word of the file
#define GODOT_TOKEN_END 0u
#define GODOT_TOKEN_MARK 1u
#define GODOT_TOKEN_TEXT 2u
#define GODOT_TOKEN_PLAIN 3u
#define GODOT_TOKEN_COMMENT 4u

// the items of a value on one line, and their bytes, at most
#define GODOT_ITEMS 64u
#define GODOT_ITEMS_BYTES 4096u
// the numbers of one row of a long list
#define GODOT_ROW_NUMBERS 32u
// the bytes of a string on one line at most, and those of a piece of a longer one
#define GODOT_PIECE 4096u

#define GODOT_BLANKS " \t\r\n"

// A walk over the words of a file: the place after the last word, and that word with its kind. `from` is the place of
// the word with its quote. The word of a string has no quotes. `broken` is 1 for a string with no end
typedef struct
{
    StatementWord file;
    unsigned int at;
    unsigned int from;
    unsigned int kind;
    int broken;
    StatementWord word;
} GodotWalk;

// An import on its way: its walk, its output, the line end of the file, and the first refusal
typedef struct
{
    GodotWalk walk;
    VerbaLinea *out;
    const char *end;
    unsigned int answer;
} GodotRead;

// the bytes of `file` from `at` on that are of the set `set`, or with `other` those that are not
static unsigned int read_span(StatementWord file, unsigned int at, const char *set, int other)
{
    const char *const from = file.text + at;
    const embed_word left = file.length - at;
    // the span lies inside the file, whose length is an unsigned int
    return (unsigned int)(other ? EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = from, .cap = left, .other = set)
                                : EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = from, .cap = left, .other = set));
}

// the string whose quote is at the place of `walk`
static void walk_text(GodotWalk *walk)
{
    unsigned int at = walk->at + 1u;
    int open = 1;
    while (open)
    {
        at += read_span(walk->file, at, "\"\\", 1);
        // an escape has two bytes at least, and the second one can be a quote
        open = ((at + 1u) < walk->file.length) && (walk->file.text[at] == '\\');
        at += open ? 2u : 0u;
    }
    walk->broken = walk->broken || (at >= walk->file.length) || (walk->file.text[at] != '"');
    walk->kind = GODOT_TOKEN_TEXT;
    walk->word = (StatementWord){walk->file.text + walk->at + 1u, at - walk->at - 1u};
    walk->at = at + ((at < walk->file.length) ? 1u : 0u);
}

// The next word of the walk. With `keyed` a word goes up to the `=` after it, as the key of a property does
static void walk_next(GodotWalk *walk, int keyed)
{
    walk->at += read_span(walk->file, walk->at, GODOT_BLANKS, 0);
    walk->from = walk->at;
    if (walk->at >= walk->file.length)
    {
        walk->kind = GODOT_TOKEN_END;
        walk->word = (StatementWord){walk->file.text + walk->at, 0u};
        return;
    }
    // Explicit cast reads the byte with no sign, as a search of a byte takes it
    const embed_u8 first = (embed_u8)walk->file.text[walk->at];
    if (first == '"')
    {
        walk_text(walk);
        return;
    }
    unsigned int length = 1u;
    walk->kind = GODOT_TOKEN_MARK;
    if (first == ';')
    {
        length = read_span(walk->file, walk->at, "\n", 1);
        length -= (walk->file.text[walk->at + length - 1u] == '\r') ? 1u : 0u;
        walk->kind = GODOT_TOKEN_COMMENT;
    }
    else if (EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = GODOT_MARKS "&@^",
                        .cap = EMBED_SIZEOF(GODOT_MARKS "&@^") - 1u, .byte = first) == EMBED_NULL)
    {
        length = read_span(walk->file, walk->at, keyed ? (GODOT_BLANKS "=\"") : (GODOT_BLANKS GODOT_MARKS "\"&@^"), 1);
        walk->kind = GODOT_TOKEN_PLAIN;
    }
    walk->word = (StatementWord){walk->file.text + walk->at, length};
    walk->at += length;
}

static int walk_is(const GodotWalk *walk, char mark)
{
    return (walk->kind == GODOT_TOKEN_MARK) && (walk->word.text[0] == mark);
}

// whether the word of the walk is the sign before a string, as in `&"idle"`
static int walk_prefix_is(const GodotWalk *walk)
{
    return (walk_is(walk, '&') || walk_is(walk, '@') || walk_is(walk, '^')) && (walk->at < walk->file.length) &&
           (walk->file.text[walk->at] == '"');
}

static void read_refused(GodotRead *read, unsigned int answer)
{
    read->answer = (read->answer == REDDO2D_READ) ? answer : read->answer;
}

// The word of the walk is `mark`, and the walk goes past it. Another word is a refusal
static void read_mark(GodotRead *read, char mark)
{
    if (walk_is(&read->walk, mark))
    {
        walk_next(&read->walk, 0);
    }
    else
    {
        read_refused(read, REDDO2D_UNREAD);
    }
}

static void read_indent(GodotRead *read, unsigned int depth)
{
    for (unsigned int at = 0u; at < depth; at += 1u)
    {
        mmgr_line_put(read->out, "  ");
    }
}

static void read_ended(GodotRead *read)
{
    mmgr_line_put(read->out, read->end);
}

// the bytes `text` of a string onto the text, with an entity for each quote, `&`, line end and return
void godot_entities_put(VerbaLinea *out, StatementWord text)
{
    unsigned int at = 0u;
    while (at < text.length)
    {
        const unsigned int plain = read_span(text, at, "\"&\r\n", 1);
        const unsigned int next = at + plain;
        const char byte = (next < text.length) ? text.text[next] : '\0';
        // a quote inside a string has its escape before it, and the entity stands for both
        (void)mmgr_line_put_n(out, text.text + at, plain - (((byte == '"') && (plain != 0u)) ? 1u : 0u));
        mmgr_line_put(out,
                      (byte == '"')
                          ? "&quot;"
                          : ((byte == '&') ? "&amp;" : ((byte == '\n') ? "&#10;" : ((byte == '\r') ? "&#13;" : ""))));
        at = next + 1u;
    }
}

static void read_text_put(GodotRead *read, StatementWord text)
{
    mmgr_line_ch(read->out, '"');
    godot_entities_put(read->out, text);
    mmgr_line_ch(read->out, '"');
}

static void read_word_put(GodotRead *read, StatementWord word)
{
    (void)mmgr_line_put_n(read->out, word.text, word.length);
}

// The items of a list or a call: whether they all go on one line, whether they are all plain words, and their count.
// `comma` is 1 for a comma after the last one
typedef struct
{
    int flat;
    int plain;
    int comma;
    unsigned int count;
    unsigned int bytes;
} GodotItems;

// The items up to the mark `close`, from the walk `walk` past the open mark. `headed` is 1 for a value in the head of a
// section, whose strings can have line ends
static GodotItems read_items(GodotWalk walk, char close, int headed)
{
    GodotItems items = {.flat = 1, .plain = 1};
    while (items.flat && !walk_is(&walk, close))
    {
        const int prefix = walk_prefix_is(&walk);
        if (walk_is(&walk, ','))
        {
            items.comma = 1;
            walk_next(&walk, 0);
            continue;
        }
        if (prefix)
        {
            walk_next(&walk, 0);
        }
        const int text = walk.kind == GODOT_TOKEN_TEXT;
        const int lines = text && !headed && (read_span(walk.word, 0u, "\n", 1) != walk.word.length);
        items.flat =
            !walk.broken && !lines && (text || ((walk.kind == GODOT_TOKEN_PLAIN) && godot_scalar_is(walk.word)));
        items.plain = items.plain && !text;
        items.comma = 0;
        items.count += 1u;
        items.bytes += walk.word.length;
        walk_next(&walk, 0);
        // the key of an entry has a colon after it
        items.flat = items.flat && (walk_is(&walk, ',') || walk_is(&walk, close));
    }
    return items;
}

// whether the value at the walk `walk` goes on the line of its key
static int read_flat_is(GodotWalk walk, int headed)
{
    if (walk_prefix_is(&walk))
    {
        return 1;
    }
    if (walk.kind == GODOT_TOKEN_TEXT)
    {
        return headed || ((read_span(walk.word, 0u, "\n", 1) == walk.word.length) && (walk.word.length <= GODOT_PIECE));
    }
    if ((walk.kind == GODOT_TOKEN_PLAIN) && godot_scalar_is(walk.word))
    {
        return 1;
    }
    char close = ')';
    if (walk.kind == GODOT_TOKEN_PLAIN)
    {
        walk_next(&walk, 0);
    }
    else
    {
        close = walk_is(&walk, '[') ? ']' : '}';
    }
    if (!walk_is(&walk, (close == ')') ? '(' : ((close == ']') ? '[' : '{')))
    {
        return 0;
    }
    walk_next(&walk, 0);
    if (close == '}')
    {
        return walk_is(&walk, '}');
    }
    const GodotItems items = read_items(walk, close, headed);
    return items.flat && (items.count <= GODOT_ITEMS) && (items.bytes <= GODOT_ITEMS_BYTES);
}

// The value at the walk onto the line of its key, for a value that goes there
static void read_flat_put(GodotRead *read)
{
    GodotWalk *const walk = &read->walk;
    if (walk_prefix_is(walk))
    {
        read_word_put(read, walk->word);
        walk_next(walk, 0);
        mmgr_line_ch(read->out, ' ');
    }
    if (walk->kind == GODOT_TOKEN_TEXT)
    {
        read_text_put(read, walk->word);
        walk_next(walk, 0);
        return;
    }
    if (walk->kind == GODOT_TOKEN_PLAIN)
    {
        const int scalar = godot_scalar_is(walk->word);
        read_word_put(read, walk->word);
        walk_next(walk, 0);
        if (scalar)
        {
            return;
        }
    }
    else
    {
        mmgr_line_put(read->out, walk_is(walk, '[') ? JSON_WORD_LIST : GODOT_DICTIONARY);
    }
    // the walk is at the open mark, and the look at the items found its close mark
    int comma = 0;
    walk_next(walk, 0);
    while ((read->answer == REDDO2D_READ) && !walk_is(walk, ')') && !walk_is(walk, ']') && !walk_is(walk, '}'))
    {
        comma = walk_is(walk, ',');
        if (!comma)
        {
            mmgr_line_ch(read->out, ' ');
            read_flat_put(read);
        }
        else
        {
            walk_next(walk, 0);
        }
    }
    mmgr_line_put(read->out, comma ? (" " GODOT_COMMA) : "");
    walk_next(walk, 0);
}

static void read_value(GodotRead *read, unsigned int depth);

// the `end` of a body at `depth`
static void read_body_ended(GodotRead *read, unsigned int depth)
{
    read_indent(read, depth);
    mmgr_line_put(read->out, JSON_END);
    read_ended(read);
}

// the statement `word` of a body at `depth` with the value at the walk
static void read_item_put(GodotRead *read, const char *word, unsigned int depth)
{
    read_indent(read, depth);
    mmgr_line_put(read->out, word);
    read_value(read, depth);
}

// The string at the walk as a body with a statement for each of its lines
static void read_text_body(GodotRead *read, unsigned int depth)
{
    const StatementWord text = read->walk.word;
    const unsigned int width = (read->end[0] == '\r') ? 2u : 1u;
    unsigned int at = 0u;
    mmgr_line_put(read->out, " " GODOT_STRING " " JSON_BODY);
    read_ended(read);
    while (at < text.length)
    {
        const unsigned int line = read_span(text, at, "\n", 1);
        const int ended = (at + line) < text.length;
        // a line end of the string is that of the file, or it stays in the statement as an entity
        const int own = ended && ((width == 1u) || ((line != 0u) && (text.text[at + line - 1u] == '\r')));
        unsigned int length = own ? (line + 1u - width) : (line + (ended ? 1u : 0u));
        const int lined = own && (length <= GODOT_PIECE);
        length = (length > GODOT_PIECE) ? GODOT_PIECE : length;
        // an escape stays whole
        while (!lined && ((at + length) < text.length) && (text.text[at + length - 1u] == '\\'))
        {
            length += 1u;
        }
        read_indent(read, depth + 1u);
        mmgr_line_put(read->out, lined ? (GODOT_LINE " ") : (GODOT_PART " "));
        read_text_put(read, (StatementWord){text.text + at, length});
        read_ended(read);
        at += length + (lined ? width : 0u);
    }
    walk_next(&read->walk, 0);
    read_body_ended(read, depth);
}

// The numbers at the walk up to the mark `close` as rows at `depth`
static void read_rows(GodotRead *read, char close, unsigned int depth)
{
    unsigned int count = 0u;
    int comma = 0;
    while (!walk_is(&read->walk, close))
    {
        comma = walk_is(&read->walk, ',');
        if (!comma)
        {
            if ((count % GODOT_ROW_NUMBERS) == 0u)
            {
                if (count != 0u)
                {
                    read_ended(read);
                }
                read_indent(read, depth);
                mmgr_line_put(read->out, GODOT_ROW);
            }
            mmgr_line_ch(read->out, ' ');
            read_word_put(read, read->walk.word);
            count += 1u;
        }
        walk_next(&read->walk, 0);
    }
    read_ended(read);
    if (comma)
    {
        read_indent(read, depth);
        mmgr_line_put(read->out, GODOT_COMMA);
        read_ended(read);
    }
}

// whether the string `text` can be the key of an entry with no quotes
static int read_key_plain(StatementWord text)
{
    static const char s_letters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz_";
    return (text.length != 0u) && (read_span((StatementWord){text.text, 1u}, 0u, s_letters, 0) == 1u) &&
           (read_span(text, 0u, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz_0123456789./-", 0) ==
            text.length) &&
           !godot_scalar_is(text) && !godot_statement_is(text);
}

// The entry at the walk, a key with a colon after it, as a statement at `depth`
static void read_entry_put(GodotRead *read, unsigned int depth)
{
    GodotWalk *const walk = &read->walk;
    const int text = walk->kind == GODOT_TOKEN_TEXT;
    const int scalar = (walk->kind == GODOT_TOKEN_PLAIN) && godot_scalar_is(walk->word);
    if (!text && !scalar)
    {
        read_indent(read, depth);
        mmgr_line_put(read->out, GODOT_PAIR " " JSON_BODY);
        read_ended(read);
        read_item_put(read, JSON_ITEM, depth + 1u);
        read_mark(read, ':');
        read_item_put(read, JSON_ITEM, depth + 1u);
        read_body_ended(read, depth);
        return;
    }
    read_indent(read, depth);
    if (scalar || read_key_plain(walk->word))
    {
        read_word_put(read, walk->word);
    }
    else
    {
        read_text_put(read, walk->word);
    }
    walk_next(walk, 0);
    read_mark(read, ':');
    read_value(read, depth);
}

// whether the walk `walk` is at a string or a plain word with a colon after it
static int read_entry_is(GodotWalk walk)
{
    const int key = (walk.kind == GODOT_TOKEN_TEXT) || (walk.kind == GODOT_TOKEN_PLAIN);
    walk_next(&walk, 0);
    return key && walk_is(&walk, ':');
}

// whether the walk `walk` is at a word that is no number and no call
static int read_word_is(GodotWalk walk)
{
    const int plain = (walk.kind == GODOT_TOKEN_PLAIN) && !godot_scalar_is(walk.word);
    walk_next(&walk, 0);
    return plain && !walk_is(&walk, '(') && !walk_is(&walk, '[');
}

// the word at the walk as the statement `word` at `depth`
static void read_name_put(GodotRead *read, const char *word, unsigned int depth)
{
    read_indent(read, depth);
    mmgr_line_put(read->out, word);
    mmgr_line_ch(read->out, ' ');
    read_word_put(read, read->walk.word);
    read_ended(read);
    walk_next(&read->walk, 0);
}

// The items at the walk up to the mark `close` as statements at `depth`, and the walk past that mark
static void read_items_put(GodotRead *read, char close, unsigned int depth)
{
    const GodotItems items = read_items(read->walk, close, 0);
    int comma = 0;
    if (items.flat && items.plain && (items.count != 0u))
    {
        read_rows(read, close, depth);
    }
    while ((read->answer == REDDO2D_READ) && !walk_is(&read->walk, close))
    {
        if ((read->walk.kind == GODOT_TOKEN_END) || (read->walk.kind == GODOT_TOKEN_COMMENT))
        {
            read_refused(read, REDDO2D_UNREAD);
        }
        else if ((close == '}') || read_entry_is(read->walk))
        {
            read_entry_put(read, depth);
        }
        else if (read_word_is(read->walk))
        {
            read_name_put(read, GODOT_WORD, depth);
        }
        else
        {
            read_item_put(read, JSON_ITEM, depth);
        }
        comma = walk_is(&read->walk, ',');
        if (!comma && !walk_is(&read->walk, close))
        {
            read_refused(read, REDDO2D_UNREAD);
        }
        if (comma)
        {
            walk_next(&read->walk, 0);
        }
    }
    if (comma)
    {
        read_indent(read, depth);
        mmgr_line_put(read->out, GODOT_COMMA);
        read_ended(read);
    }
    read_mark(read, close);
}

// The types of a typed list at the walk, which is past the open bracket, as statements at `depth`
static void read_types_put(GodotRead *read, unsigned int depth)
{
    while ((read->answer == REDDO2D_READ) && !walk_is(&read->walk, ']'))
    {
        if (read_word_is(read->walk))
        {
            read_name_put(read, GODOT_OF, depth);
        }
        else
        {
            read_item_put(read, GODOT_OF, depth);
        }
        if (walk_is(&read->walk, ','))
        {
            walk_next(&read->walk, 0);
        }
        else if (!walk_is(&read->walk, ']'))
        {
            read_refused(read, REDDO2D_UNREAD);
        }
    }
    read_mark(read, ']');
}

// The value at the walk onto the text after its key, with its line end. The body of a value is a depth more than
// `depth`. The walk goes past the value
static void read_value(GodotRead *read, unsigned int depth)
{
    GodotWalk *const walk = &read->walk;
    if ((read->answer != REDDO2D_READ) || (depth >= GODOT_DEPTH))
    {
        read_refused(read, REDDO2D_BLOCK);
        return;
    }
    if (read_flat_is(*walk, 0))
    {
        mmgr_line_ch(read->out, ' ');
        read_flat_put(read);
        read_ended(read);
        return;
    }
    if (walk->kind == GODOT_TOKEN_TEXT)
    {
        read_text_body(read, depth);
        return;
    }
    const int call = walk->kind == GODOT_TOKEN_PLAIN;
    const char close = walk_is(walk, '{') ? '}' : ']';
    if (!call && !walk_is(walk, '{') && !walk_is(walk, '['))
    {
        read_refused(read, REDDO2D_UNREAD);
        return;
    }
    mmgr_line_ch(read->out, ' ');
    if (call)
    {
        read_word_put(read, walk->word);
    }
    else
    {
        mmgr_line_put(read->out, (close == '}') ? GODOT_DICTIONARY : JSON_WORD_LIST);
    }
    mmgr_line_put(read->out, " " JSON_BODY);
    read_ended(read);
    walk_next(walk, 0);
    if (call && walk_is(walk, '['))
    {
        walk_next(walk, 0);
        read_types_put(read, depth + 1u);
    }
    if (call)
    {
        read_mark(read, '(');
    }
    read_items_put(read, call ? ')' : close, depth + 1u);
    read_body_ended(read, depth);
}

// the comment at the walk as a line at `depth`
static void read_comment_put(GodotRead *read, unsigned int depth)
{
    read_indent(read, depth);
    read_word_put(read, read->walk.word);
    read_ended(read);
}

// the head of the section at the walk, which is past its open bracket. The answer is 1 where it began its body
static int read_head(GodotRead *read)
{
    GodotWalk *const walk = &read->walk;
    int body = 0;
    if (walk->kind != GODOT_TOKEN_PLAIN)
    {
        read_refused(read, REDDO2D_UNREAD);
        return 0;
    }
    read_word_put(read, walk->word);
    walk_next(walk, 0);
    while ((read->answer == REDDO2D_READ) && !walk_is(walk, ']'))
    {
        const StatementWord key = walk->word;
        if (walk->kind != GODOT_TOKEN_PLAIN)
        {
            read_refused(read, REDDO2D_UNREAD);
        }
        walk_next(walk, 0);
        read_mark(read, '=');
        if (!body && !read_flat_is(*walk, 1))
        {
            mmgr_line_put(read->out, " " JSON_BODY);
            read_ended(read);
            body = 1;
        }
        if (body)
        {
            read_indent(read, 1u);
        }
        mmgr_line_put(read->out, body ? (GODOT_HEAD " ") : " ");
        read_word_put(read, key);
        if (body)
        {
            read_value(read, 1u);
        }
        else
        {
            mmgr_line_ch(read->out, ' ');
            read_flat_put(read);
        }
    }
    return body;
}

// The section at the walk, which is past its open bracket, with its properties
static void read_section(GodotRead *read)
{
    GodotWalk *const walk = &read->walk;
    int body = read_head(read);
    // the walk is at the close bracket, and the key of a property comes after it
    GodotWalk look = *walk;
    walk_next(&look, 1);
    while (look.kind == GODOT_TOKEN_COMMENT)
    {
        walk_next(&look, 1);
    }
    const int filled = (read->answer == REDDO2D_READ) && !walk_is(&look, '[') && (look.kind != GODOT_TOKEN_END);
    if (filled && !body)
    {
        mmgr_line_put(read->out, " " JSON_BODY);
        read_ended(read);
        body = 1;
    }
    walk_next(walk, 1);
    while (filled && (read->answer == REDDO2D_READ) && !walk_is(walk, '[') && (walk->kind != GODOT_TOKEN_END))
    {
        if (walk->kind == GODOT_TOKEN_COMMENT)
        {
            read_comment_put(read, 1u);
            walk_next(walk, 1);
            continue;
        }
        const int text = walk->kind == GODOT_TOKEN_TEXT;
        if (!text && (walk->kind != GODOT_TOKEN_PLAIN))
        {
            read_refused(read, REDDO2D_UNREAD);
        }
        read_indent(read, 1u);
        mmgr_line_put(read->out, (!text && godot_statement_is(walk->word)) ? (JSON_SET " ") : "");
        if (text)
        {
            read_text_put(read, walk->word);
        }
        else
        {
            read_word_put(read, walk->word);
        }
        walk_next(walk, 1);
        read_mark(read, '=');
        read_value(read, 1u);
        // the word after a value is a key, which has other bytes than a value
        walk->at = walk->from;
        walk_next(walk, 1);
    }
    if (body)
    {
        read_body_ended(read, 0u);
    }
    else
    {
        read_ended(read);
    }
}

// The file of `args` as statements onto `text`. The version of its format goes into `version`. The answer is
// REDDO2D_READ, or a refusal whose line goes into the `line_out` of `args`
static unsigned int read_file(const Reddo2dGodotTextCfg *args, const char *end, PlatformText *text)
{
    GodotRead read = {.walk = {.file = {args->text, args->length}}, .out = &text->line, .end = end};
    GodotWalk *const walk = &read.walk;
    int first = 1;
    walk_next(walk, 1);
    while ((read.answer == REDDO2D_READ) && (walk->kind != GODOT_TOKEN_END))
    {
        if (walk->kind == GODOT_TOKEN_COMMENT)
        {
            read_comment_put(&read, 0u);
            walk_next(walk, 1);
            continue;
        }
        if (!walk_is(walk, '['))
        {
            read_refused(&read, first ? REDDO2D_NO_HEAD : REDDO2D_UNREAD);
            break;
        }
        walk_next(walk, 0);
        if (first && !statement_word_is(walk->word, GODOT_SCENE) && !statement_word_is(walk->word, GODOT_RESOURCE))
        {
            read_refused(&read, REDDO2D_NO_HEAD);
            break;
        }
        first = 0;
        read_section(&read);
    }
    read_refused(&read, first ? REDDO2D_NO_HEAD : (walk->broken ? REDDO2D_UNREAD : REDDO2D_READ));
    const Reddo2dXml file = {.text = args->text, .length = args->length};
    *args->line_out = (read.answer != REDDO2D_READ)
                          ? EMBED_CALL(reddo2d_xml.line, Reddo2dXmlCfg, .xml_read = &file, .at = walk->from)
                          : 0u;
    return ((read.answer == REDDO2D_READ) && !mmgr_line_ok(read.out)) ? REDDO2D_TOO_LARGE : read.answer;
}

// The version of the file `file`, the value of the key `format` in its first section, empty for none
static StatementWord read_version(StatementWord file)
{
    GodotWalk walk = {.file = file};
    StatementWord version = {"", 0u};
    walk_next(&walk, 0);
    while ((walk.kind != GODOT_TOKEN_END) && !walk_is(&walk, ']'))
    {
        const int is = statement_word_is(walk.word, "format");
        walk_next(&walk, 0);
        if (is && walk_is(&walk, '='))
        {
            walk_next(&walk, 0);
            version = walk.word;
        }
    }
    return version;
}

// A try of a ruleset: its place, the count of its differences, and whether its file has the same words
typedef struct
{
    unsigned int ruleset;
    unsigned int count;
    int same;
} GodotTry;

// The rulesets with the version of the `format` that each is for. A version of none here takes the last ones
typedef struct
{
    const char *name;
    const char *version;
} GodotRuleset;
static const GodotRuleset s_rulesets[] = {{"godot1", "1"},       {"godot1_line", "1"}, {"godot2", "2"},
                                          {"godot2_early", "2"}, {"godot3", "3"},      {"godot3", "4"}};
#define GODOT_RULESETS (EMBED_SIZEOF(s_rulesets) / EMBED_SIZEOF(s_rulesets[0]))

// The statements `text` as the file of the ruleset at `place`, and its differences from the file of `args` onto
// `blanks`. Their count goes into `tried`. The answer is REDDO2D_READ, or a refusal
static unsigned int read_tried(const Reddo2dGodotTextCfg *args, StatementWord text, const char *end, unsigned int place,
                               PlatformText *blanks, GodotTry *tried)
{
    Reddo2dRules rules;
    PlatformText made;
    void *cell = EMBED_NULL;
    unsigned int line = 0u;
    unsigned int answer = EMBED_CALL(reddo2d_rules.bundled, Reddo2dRulesCfg, .name = s_rulesets[place].name,
                                     .rules = &rules, .owner = args->owner, .cell_out = &cell, .line_out = &line);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    platform_text_begun(&made, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    answer = godot_file_put(text, &rules, end, &made, args->root_out, &line);
    const char *const bytes = (answer == REDDO2D_READ) ? platform_text_bytes(&made) : EMBED_NULL;
    *tried = (GodotTry){.ruleset = place};
    if (bytes != EMBED_NULL)
    {
        // the text is below REDDO2D_FILE_BYTES, its bound
        tried->same = json_blanks_found((StatementWord){args->text, args->length},
                                        (StatementWord){bytes, (unsigned int)platform_text_size(&made)}, GODOT_MARKS,
                                        &blanks->line) &&
                      mmgr_line_ok(&blanks->line);
        const unsigned long long size = tried->same ? platform_text_size(blanks) : 0ULL;
        const char *const lines = (size != 0ULL) ? platform_text_bytes(blanks) : "";
        // the text is below REDDO2D_FILE_BYTES, its bound
        const StatementWord whole = {(lines != EMBED_NULL) ? lines : "",
                                     (lines != EMBED_NULL) ? (unsigned int)size : 0u};
        for (unsigned int at = 0u; at < whole.length; at += read_span(whole, at, "\n", 1) + 1u)
        {
            tried->count += 1u;
        }
    }
    platform_text_ended(&made);
    g_platform_guard->buf_release(cell, args->owner);
    return ((answer == REDDO2D_READ) && (bytes == EMBED_NULL)) ? REDDO2D_NO_CELL : answer;
}

// The statements of `text` with their format and their blanks onto the output of `args`. `version` is that of the file.
// The answer is REDDO2D_READ, or a refusal
static unsigned int read_checked_put(const Reddo2dGodotTextCfg *args, PlatformText *text, const char *end,
                                     StatementWord version)
{
    const char *const bytes = platform_text_bytes(text);
    if (bytes == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    // the text is below REDDO2D_FILE_BYTES, its bound
    const StatementWord body = {bytes, (unsigned int)platform_text_size(text)};
    PlatformText blanks[GODOT_RULESETS];
    GodotTry best = {.ruleset = GODOT_RULESETS - 1u};
    unsigned int answer = REDDO2D_READ;
    for (unsigned int at = 0u; at < GODOT_RULESETS; at += 1u)
    {
        platform_text_begun(&blanks[at], REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    }
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < GODOT_RULESETS); at += 1u)
    {
        GodotTry tried = {.ruleset = at};
        if (statement_word_is(version, s_rulesets[at].version))
        {
            answer = read_tried(args, body, end, at, &blanks[at], &tried);
        }
        const int better = tried.same && (!best.same || (tried.count < best.count));
        best = better ? tried : best;
    }
    VerbaLinea *const out = &args->text_out->line;
    mmgr_line_put(out, JSON_FORMAT " ");
    mmgr_line_put(out, s_rulesets[best.ruleset].name);
    mmgr_line_put(out, end);
    if (best.count != 0u)
    {
        const char *const lines = platform_text_bytes(&blanks[best.ruleset]);
        // the text is below REDDO2D_FILE_BYTES, which a size holds
        (void)mmgr_line_put_n(out, (lines != EMBED_NULL) ? lines : "",
                              (lines != EMBED_NULL) ? (embed_word)platform_text_size(&blanks[best.ruleset]) : 0u);
        answer = (lines != EMBED_NULL) ? answer : REDDO2D_NO_CELL;
    }
    (void)mmgr_line_put_n(out, body.text, body.length);
    for (unsigned int at = 0u; at < GODOT_RULESETS; at += 1u)
    {
        platform_text_ended(&blanks[at]);
    }
    return ((answer == REDDO2D_READ) && !mmgr_line_ok(out)) ? REDDO2D_TOO_LARGE : answer;
}

// A note where the export of the text of `args` from the byte `from` on does not give each byte of the file. The answer
// is REDDO2D_READ, or REDDO2D_NO_CELL
static unsigned int read_trip_noted(const Reddo2dGodotTextCfg *args, unsigned long long from)
{
    PlatformText again;
    unsigned int line = 0u;
    unsigned int root = 0u;
    const char *const text = platform_text_bytes(args->text_out);
    if (text == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    platform_text_begun(&again, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    // the text is below REDDO2D_FILE_BYTES, its bound
    const unsigned int answer =
        EMBED_CALL(reddo2d_godot_text_exported, Reddo2dGodotTextCfg, .text = text + from,
                   .length = (unsigned int)(platform_text_size(args->text_out) - from), .text_out = &again,
                   .owner = args->owner, .root_out = &root, .line_out = &line);
    const char *const bytes = platform_text_bytes(&again);
    const int same = (answer == REDDO2D_READ) && (bytes != EMBED_NULL) &&
                     (platform_text_size(&again) == args->length) &&
                     (EMBED_CALL(memor.cmp, MemoriaCfg, .src = bytes, .other = args->text, .bytes = args->length) == 0);
    if (!same && (args->notes_out != EMBED_NULL))
    {
        mmgr_line_put(&args->notes_out->line, "0: ");
        mmgr_line_put(&args->notes_out->line, command_line_message("reddo2d.note.bytes-differ"));
        mmgr_line_ch(&args->notes_out->line, '\n');
    }
    platform_text_ended(&again);
    return REDDO2D_READ;
}

unsigned int reddo2d_godot_text_imported(const Reddo2dGodotTextCfg *args)
{
    const StatementWord file = {args->text, args->length};
    const unsigned long long from = platform_text_size(args->text_out);
    const unsigned int first = read_span(file, 0u, "\n", 1);
    const char *const end = ((first != 0u) && (first < file.length) && (file.text[first - 1u] == '\r')) ? "\r\n" : "\n";
    PlatformText text;
    platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    unsigned int answer = read_file(args, end, &text);
    answer = (answer == REDDO2D_READ) ? read_checked_put(args, &text, end, read_version(file)) : answer;
    platform_text_ended(&text);
    return (answer == REDDO2D_READ) ? read_trip_noted(args, from) : answer;
}

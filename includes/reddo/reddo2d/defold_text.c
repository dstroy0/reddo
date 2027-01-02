// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// defold_text.c: a file of Defold as statements, and back (defold_text.h). Both directions go through the file once and
// write as they go.
//
// A string that holds a text of the format goes into its own statements. Such a string has an escape for each quote and
// each line end, and the editor of Defold breaks it after each `\n`. The import reads the text inside it, and makes the
// string again from the statements. Where that is not the same string, the string stays as it is
#include "defold_text.h"
#include "font_text_internal.h"
#include "godot_text_internal.h"

#include "text/messages/messages.h"

// the messages inside each other at most
#define DEFOLD_DEPTH 48u
// the marks of a file, each a word of its own. The last one begins a comment
#define DEFOLD_MARKS "{}[]:,<>#"
#define DEFOLD_FORMAT "defold"

// The words after the name of a field: a message with a colon before it, and a string in single quotes. The other two
// are for a string that holds a text of the format, and `packed` has it in one piece. Then come the statement of a
// comment, and the codes of the ruleset
#define DEFOLD_COLON "colon"
#define DEFOLD_SINGLE "single"
#define DEFOLD_MESSAGE "message"
#define DEFOLD_PACKED "packed"
#define DEFOLD_COMMENT "comment"
#define DEFOLD_INDENT 0u
#define DEFOLD_MORE 1u

// the kinds of a word of the file
#define DEFOLD_TOKEN_END 0u
#define DEFOLD_TOKEN_MARK 1u
#define DEFOLD_TOKEN_TEXT 2u
#define DEFOLD_TOKEN_SINGLE 3u
#define DEFOLD_TOKEN_PLAIN 4u
#define DEFOLD_TOKEN_COMMENT 5u

// What both directions have: the fields with a text inside their string, and the owner of the cells
typedef struct
{
    const Reddo2dRules *rules;
    const CellOwner *owner;
    unsigned int code[2];
} DefoldForm;

// An import on its way: the file, the place after the last word, and that word with its kind and its place. Then come
// the output, its line end, and the first refusal
typedef struct
{
    const DefoldForm *form;
    StatementWord file;
    unsigned int at;
    unsigned int from;
    unsigned int kind;
    StatementWord word;
    VerbaLinea *out;
    const char *end;
    unsigned int answer;
} DefoldRead;

// An export on its way: the statements, the place of the next one and its line, and the words of the last one. `body`
// is 1 where it began one. Then come the output, its line end, the count of the open bodies, and the first refusal
typedef struct
{
    const DefoldForm *form;
    StatementWord text;
    unsigned int at;
    unsigned int number;
    unsigned int count;
    unsigned int depth;
    unsigned int answer;
    int body;
    VerbaLinea *out;
    const char *end;
    StatementWord words[REDDO2D_WORDS];
} DefoldMake;

static void make_fields(DefoldMake *make, unsigned int level);

// the bytes of `file` from `at` on that are of the set `set`, or with `other` those that are not
static unsigned int defold_span(StatementWord file, unsigned int at, const char *set, int other)
{
    const char *const from = file.text + at;
    const embed_word left = file.length - at;
    // the span lies inside the file, whose length is an unsigned int
    return (unsigned int)(other ? EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = from, .cap = left, .other = set)
                                : EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = from, .cap = left, .other = set));
}

// whether the string of the field `name` holds a text of the format
static int defold_nested(const DefoldForm *form, StatementWord name)
{
    const unsigned int place =
        EMBED_CALL(reddo2d_rules.record, Reddo2dRulesCfg, .rules_read = form->rules, .name = "nested");
    int is = 0;
    for (unsigned int at = 0u; (place != REDDO2D_NONE) && !is && (at < form->rules->records[place].rules); at += 1u)
    {
        is = statement_word_is(name, form->rules->rules[form->rules->records[place].first_rule + at].member);
    }
    return is;
}

// `text` as the inside of a string onto `out`, with an escape for each quote, each backslash, each line end and each
// tab
static void defold_escaped(VerbaLinea *out, StatementWord text)
{
    unsigned int at = 0u;
    while (at < text.length)
    {
        const unsigned int plain = defold_span(text, at, "\"\\\n\t\r", 1);
        (void)mmgr_line_put_n(out, text.text + at, plain);
        at += plain;
        const char byte = (at < text.length) ? text.text[at] : '\0';
        mmgr_line_put(out, (byte == '"')    ? "\\\""
                           : (byte == '\\') ? "\\\\"
                           : (byte == '\n') ? "\\n"
                           : (byte == '\t') ? "\\t"
                           : (byte == '\r') ? "\\r"
                                            : "");
        at += 1u;
    }
}

// The inside `text` of a string onto `out` with no escape. The answer is 1, or 0 for an escape that defold_escaped does
// not write
static int defold_unescaped(VerbaLinea *out, StatementWord text)
{
    static const char s_letters[] = "\"\\ntr";
    static const char s_bytes[] = "\"\\\n\t\r";
    unsigned int at = 0u;
    int whole = 1;
    while (whole && (at < text.length))
    {
        const unsigned int plain = defold_span(text, at, "\\", 1);
        (void)mmgr_line_put_n(out, text.text + at, plain);
        at += plain;
        if (at >= text.length)
        {
            break;
        }
        const char *const letter = ((at + 1u) < text.length) ? EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = s_letters,
                                                                          .cap = EMBED_SIZEOF(s_letters) - 1u,
                                                                          .byte = (embed_u8)text.text[at + 1u])
                                                             : EMBED_NULL;
        whole = letter != EMBED_NULL;
        if (whole)
        {
            mmgr_line_ch(out, s_bytes[letter - s_letters]);
        }
        at += 2u;
    }
    return whole;
}

// the bytes of the next piece of the inside `text` of a string from `at` on: up to its next `\n`, or all of it
static unsigned int defold_piece(StatementWord text, unsigned int at)
{
    const char *const found = EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = text.text + at, .cap = text.length - at,
                                         .other = "\\n", .other_len = 2u, .other_cap = 2u);
    // the find lies inside the text, whose length is an unsigned int
    return (found != EMBED_NULL) ? ((unsigned int)(found - (text.text + at)) + 2u) : (text.length - at);
}

// ---- the import ----

static void read_refused(DefoldRead *read, unsigned int answer)
{
    read->answer = (read->answer == REDDO2D_READ) ? answer : read->answer;
}

// the next word of the file into `read`
static void read_next(DefoldRead *read)
{
    read->at += defold_span(read->file, read->at, " \t\r\n\v\f", 0);
    read->from = read->at;
    if (read->at >= read->file.length)
    {
        read->kind = DEFOLD_TOKEN_END;
        read->word = (StatementWord){read->file.text + read->at, 0u};
        return;
    }
    // Explicit cast reads the byte with no sign, as a search of a byte takes it
    const embed_u8 first = (embed_u8)read->file.text[read->at];
    if ((first == '"') || (first == '\''))
    {
        unsigned int at = read->at + 1u;
        int open = 1;
        while (open)
        {
            at += defold_span(read->file, at, (first == '"') ? "\"\\\n" : "'\\\n", 1);
            // an escape has two bytes at least, and the second one can be a quote
            open = ((at + 1u) < read->file.length) && (read->file.text[at] == '\\');
            at += open ? 2u : 0u;
        }
        const int closed = (at < read->file.length) && ((embed_u8)read->file.text[at] == first);
        read->kind = (first == '"') ? DEFOLD_TOKEN_TEXT : DEFOLD_TOKEN_SINGLE;
        read->word = (StatementWord){read->file.text + read->at + 1u, at - read->at - 1u};
        read->at = at + (closed ? 1u : 0u);
        if (!closed)
        {
            read_refused(read, REDDO2D_UNREAD);
        }
        return;
    }
    unsigned int length = 1u;
    read->kind = DEFOLD_TOKEN_MARK;
    if (first == '#')
    {
        length = defold_span(read->file, read->at, "\n", 1);
        length -= (read->file.text[read->at + length - 1u] == '\r') ? 1u : 0u;
        read->kind = DEFOLD_TOKEN_COMMENT;
    }
    else if (EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = DEFOLD_MARKS, .cap = EMBED_SIZEOF(DEFOLD_MARKS) - 1u,
                        .byte = first) == EMBED_NULL)
    {
        length = defold_span(read->file, read->at, " \t\r\n\v\f" DEFOLD_MARKS "\"'", 1);
        read->kind = DEFOLD_TOKEN_PLAIN;
    }
    read->word = (StatementWord){read->file.text + read->at, length};
    read->at += length;
}

static int read_is(const DefoldRead *read, char mark)
{
    return (read->kind == DEFOLD_TOKEN_MARK) && (read->word.text[0] == mark);
}

static void read_indent(DefoldRead *read, unsigned int depth)
{
    for (unsigned int at = 0u; at < depth; at += 1u)
    {
        mmgr_line_put(read->out, "  ");
    }
}

static void read_quoted(DefoldRead *read, StatementWord text)
{
    mmgr_line_ch(read->out, '"');
    godot_entities_put(read->out, text);
    mmgr_line_ch(read->out, '"');
}

// the line `word` at `depth`
static void read_line(DefoldRead *read, unsigned int depth, const char *word)
{
    read_indent(read, depth);
    mmgr_line_put(read->out, word);
    mmgr_line_put(read->out, read->end);
}

static void read_fields(DefoldRead *read, unsigned int depth);

// The text of the format inside the string of `whole`, as statements at `depth` onto `body`. The answer is 1 where the
// statements give that string again, and 0 for a string with no such text
static int read_nested(const DefoldRead *read, StatementWord whole, unsigned int depth, PlatformText *body)
{
    PlatformText inside;
    PlatformText again;
    const int place = platform_owner_place(read->form->owner);
    platform_text_begun(&inside, REDDO2D_FILE_BYTES, place, PLATFORM_TIER_MOVABLE);
    platform_text_begun(&again, REDDO2D_FILE_BYTES, place, PLATFORM_TIER_MOVABLE);
    int is = defold_unescaped(&inside.line, whole) && (depth < DEFOLD_DEPTH);
    const char *const text = is ? platform_text_bytes(&inside) : EMBED_NULL;
    // the text is below REDDO2D_FILE_BYTES, its bound
    const StatementWord file = {(text != EMBED_NULL) ? text : "",
                                (text != EMBED_NULL) ? (unsigned int)platform_text_size(&inside) : 0u};
    is = is && (file.length > 1u) && (file.text[file.length - 1u] == '\n');
    if (is)
    {
        DefoldRead own = {.form = read->form, .file = file, .out = &body->line, .end = read->end};
        read_next(&own);
        read_fields(&own, depth);
        is = (own.answer == REDDO2D_READ) && (own.kind == DEFOLD_TOKEN_END);
    }
    const char *const statements = is ? platform_text_bytes(body) : EMBED_NULL;
    if (statements != EMBED_NULL)
    {
        DefoldMake *const make =
            (DefoldMake *)g_platform_guard->temporary_buf_alloc(EMBED_SIZEOF(DefoldMake), read->form->owner);
        is = make != EMBED_NULL;
        if (is)
        {
            *make = (DefoldMake){.form = read->form,
                                 // the text is below REDDO2D_FILE_BYTES, its bound
                                 .text = {statements, (unsigned int)platform_text_size(body)},
                                 .out = &again.line,
                                 .end = "\n"};
            make_fields(make, 0u);
            const char *const back = (make->answer == REDDO2D_READ) ? platform_text_bytes(&again) : EMBED_NULL;
            is = (back != EMBED_NULL) && (platform_text_size(&again) == file.length) &&
                 (EMBED_CALL(memor.cmp, MemoriaCfg, .src = back, .other = file.text, .bytes = file.length) == 0);
            g_platform_guard->buf_release(make, read->form->owner);
        }
    }
    platform_text_ended(&again);
    platform_text_ended(&inside);
    return is && (statements != EMBED_NULL);
}

// The string at the word of `read` with its pieces, after the name `name` of its field, with its line end
static void read_string(DefoldRead *read, StatementWord name, unsigned int depth)
{
    PlatformText whole;
    PlatformText body;
    const DefoldRead first = *read;
    unsigned int count = 0u;
    int broken = 1;
    platform_text_begun(&whole, REDDO2D_FILE_BYTES, platform_owner_place(read->form->owner), PLATFORM_TIER_MOVABLE);
    platform_text_begun(&body, REDDO2D_FILE_BYTES, platform_owner_place(read->form->owner), PLATFORM_TIER_MOVABLE);
    while (read->kind == DEFOLD_TOKEN_TEXT)
    {
        const unsigned int piece = defold_piece(read->word, 0u);
        // each piece but the last one ends with a line end, and it has no other
        broken = broken && (piece == read->word.length) && ((count == 0u) || (platform_text_size(&whole) != 0ULL));
        (void)mmgr_line_put_n(&whole.line, read->word.text, read->word.length);
        count += 1u;
        read_next(read);
    }
    const char *const bytes = platform_text_bytes(&whole);
    // the text is below REDDO2D_FILE_BYTES, its bound
    const StatementWord joined = {(bytes != EMBED_NULL) ? bytes : "",
                                  (bytes != EMBED_NULL) ? (unsigned int)platform_text_size(&whole) : 0u};
    // the pieces of the editor are one more than the line ends of the string
    unsigned int pieces = 1u;
    for (unsigned int at = defold_piece(joined, 0u); at < joined.length; at += defold_piece(joined, at))
    {
        pieces += 1u;
    }
    const int ends =
        (joined.length >= 2u) && (joined.text[joined.length - 2u] == '\\') && (joined.text[joined.length - 1u] == 'n');
    pieces += ends ? 1u : 0u;
    const int nested = ((count == 1u) || (broken && (count == pieces))) && defold_nested(read->form, name) &&
                       read_nested(read, joined, depth + 1u, &body);
    if (nested)
    {
        const char *const statements = platform_text_bytes(&body);
        mmgr_line_put(read->out,
                      (count == 1u) ? (" " DEFOLD_PACKED " " JSON_BODY) : (" " DEFOLD_MESSAGE " " JSON_BODY));
        mmgr_line_put(read->out, read->end);
        // the text is below REDDO2D_FILE_BYTES, which a size holds
        (void)mmgr_line_put_n(read->out, (statements != EMBED_NULL) ? statements : "",
                              (statements != EMBED_NULL) ? (embed_word)platform_text_size(&body) : 0u);
        read_line(read, depth, JSON_END);
    }
    else if (count == 1u)
    {
        mmgr_line_ch(read->out, ' ');
        read_quoted(read, first.word);
        mmgr_line_put(read->out, read->end);
    }
    else
    {
        DefoldRead again = first;
        mmgr_line_put(read->out, " " GODOT_STRING " " JSON_BODY);
        mmgr_line_put(read->out, read->end);
        for (unsigned int at = 0u; at < count; at += 1u)
        {
            read_indent(read, depth + 1u);
            mmgr_line_put(read->out, GODOT_PART " ");
            read_quoted(read, again.word);
            mmgr_line_put(read->out, read->end);
            read_next(&again);
        }
        read_line(read, depth, JSON_END);
    }
    platform_text_ended(&body);
    platform_text_ended(&whole);
}

// the message at the word of `read`, its open bracket, after the word `word` of its statement
static void read_message(DefoldRead *read, const char *word, unsigned int depth)
{
    mmgr_line_put(read->out, word);
    mmgr_line_put(read->out, " " JSON_BODY);
    mmgr_line_put(read->out, read->end);
    read_next(read);
    if (depth >= DEFOLD_DEPTH)
    {
        read_refused(read, REDDO2D_BLOCK);
        return;
    }
    read_fields(read, depth + 1u);
    if (!read_is(read, '}'))
    {
        read_refused(read, REDDO2D_UNREAD);
    }
    read_next(read);
    read_line(read, depth, JSON_END);
}

// The list at the word of `read`, which is past its open bracket. A list of messages has a body with an item for each
static void read_list(DefoldRead *read, unsigned int depth)
{
    const int messages = read_is(read, '{');
    mmgr_line_put(read->out, messages ? (" " JSON_WORD_LIST " " JSON_BODY) : (" " JSON_WORD_LIST));
    mmgr_line_put(read->out, messages ? read->end : "");
    while ((read->answer == REDDO2D_READ) && !read_is(read, ']'))
    {
        if (messages && read_is(read, '{'))
        {
            read_indent(read, depth + 1u);
            read_message(read, JSON_ITEM, depth + 1u);
        }
        else if (!messages && ((read->kind == DEFOLD_TOKEN_PLAIN) || (read->kind == DEFOLD_TOKEN_TEXT)))
        {
            mmgr_line_ch(read->out, ' ');
            if (read->kind == DEFOLD_TOKEN_TEXT)
            {
                read_quoted(read, read->word);
            }
            else
            {
                (void)mmgr_line_put_n(read->out, read->word.text, read->word.length);
            }
            read_next(read);
        }
        else
        {
            read_refused(read, REDDO2D_UNREAD);
        }
        if (read_is(read, ','))
        {
            read_next(read);
        }
        else if (!read_is(read, ']'))
        {
            read_refused(read, REDDO2D_UNREAD);
        }
    }
    read_next(read);
    if (messages)
    {
        read_line(read, depth, JSON_END);
    }
    else
    {
        mmgr_line_put(read->out, read->end);
    }
}

// whether `word` is one of the statements in a body, whose name a field then has after JSON_SET
static int defold_statement_is(StatementWord word)
{
    return godot_statement_is(word) || statement_word_is(word, DEFOLD_COMMENT);
}

// the field at the word of `read` as a statement at `depth`
static void read_field(DefoldRead *read, unsigned int depth)
{
    const StatementWord name = read->word;
    read_indent(read, depth);
    mmgr_line_put(read->out, defold_statement_is(name) ? (JSON_SET " ") : "");
    (void)mmgr_line_put_n(read->out, name.text, name.length);
    read_next(read);
    const int colon = read_is(read, ':');
    if (colon)
    {
        read_next(read);
    }
    if (read_is(read, '{'))
    {
        read_message(read, colon ? (" " DEFOLD_COLON) : "", depth);
        return;
    }
    if (!colon)
    {
        read_refused(read, REDDO2D_UNREAD);
        return;
    }
    if (read->kind == DEFOLD_TOKEN_TEXT)
    {
        read_string(read, name, depth);
        return;
    }
    if (read_is(read, '['))
    {
        read_next(read);
        read_list(read, depth);
        return;
    }
    if ((read->kind != DEFOLD_TOKEN_PLAIN) && (read->kind != DEFOLD_TOKEN_SINGLE))
    {
        read_refused(read, REDDO2D_UNREAD);
        return;
    }
    mmgr_line_ch(read->out, ' ');
    if (read->kind == DEFOLD_TOKEN_SINGLE)
    {
        mmgr_line_put(read->out, DEFOLD_SINGLE " \"");
        font_entities_put(read->out, read->word);
        mmgr_line_ch(read->out, '"');
    }
    else
    {
        (void)mmgr_line_put_n(read->out, read->word.text, read->word.length);
    }
    mmgr_line_put(read->out, read->end);
    read_next(read);
}

// the fields from the word of `read` on, up to a close bracket or the end of the file, as statements at `depth`
static void read_fields(DefoldRead *read, unsigned int depth)
{
    while ((read->answer == REDDO2D_READ) &&
           ((read->kind == DEFOLD_TOKEN_PLAIN) || (read->kind == DEFOLD_TOKEN_COMMENT)))
    {
        if (read->kind == DEFOLD_TOKEN_PLAIN)
        {
            read_field(read, depth);
            continue;
        }
        read_indent(read, depth);
        mmgr_line_put(read->out, DEFOLD_COMMENT " \"");
        font_entities_put(read->out, read->word);
        mmgr_line_ch(read->out, '"');
        mmgr_line_put(read->out, read->end);
        read_next(read);
    }
}

// ---- the export ----

static void make_refused(DefoldMake *make, unsigned int answer)
{
    make->answer = (make->answer == REDDO2D_READ) ? answer : make->answer;
}

// whether the word at `at` of the statement is in quotes
static int make_quoted(const DefoldMake *make, unsigned int at)
{
    return (at != 0u) && (at < make->count) && (make->words[at].text[-1] == '"');
}

// whether the word at `at` of the statement is `word` with no quotes
static int make_is(const DefoldMake *make, unsigned int at, const char *word)
{
    return (at < make->count) && !make_quoted(make, at) && statement_word_is(make->words[at], word);
}

// The next statement of the text into `make`. A line with no word and a comment of the text go by. The answer is 1, or
// 0 at the end of the text and after a refusal
static int make_next(DefoldMake *make)
{
    make->count = 0u;
    make->body = 0;
    while ((make->answer == REDDO2D_READ) && (make->count == 0u) && (make->at < make->text.length))
    {
        const StatementLine line = statement_line(make->text.text, make->text.length, make->at);
        make->at = line.next;
        make->number += 1u;
        make_refused(make, statement_words_split(line.text, line.length, make->words, &make->count));
        make->count = ((make->count != 0u) && (make->words[0].text[0] == ';')) ? 0u : make->count;
    }
    const int is = (make->answer == REDDO2D_READ) && (make->count != 0u);
    make->body = is && (make->count > 1u) && make_is(make, make->count - 1u, JSON_BODY);
    make->count -= make->body ? 1u : 0u;
    return is;
}

static void make_blanks(DefoldMake *make, unsigned int count)
{
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        mmgr_line_ch(make->out, ' ');
    }
}

// the word at `at` of the statement as a value of the file
static void make_value(DefoldMake *make, unsigned int at)
{
    const int quoted = make_quoted(make, at);
    mmgr_line_put(make->out, quoted ? "\"" : "");
    if (quoted)
    {
        godot_plain_put(make->out, make->words[at]);
    }
    else
    {
        (void)mmgr_line_put_n(make->out, make->words[at].text, make->words[at].length);
    }
    mmgr_line_put(make->out, quoted ? "\"" : "");
}

// the pieces of a string up to the `end` of its body, each on a line of its own
static void make_pieces(DefoldMake *make)
{
    int more = make_next(make);
    int first = 1;
    while (more && !make_is(make, 0u, JSON_END))
    {
        if (!make_is(make, 0u, GODOT_PART) || (make->count != 2u) || !make_quoted(make, 1u))
        {
            make_refused(make, REDDO2D_UNKNOWN);
        }
        else
        {
            mmgr_line_put(make->out, first ? "" : make->end);
            make_blanks(make, first ? 0u : make->form->code[DEFOLD_MORE]);
            make_value(make, 1u);
            first = 0;
        }
        more = make_next(make);
    }
    make_refused(make, more ? REDDO2D_READ : REDDO2D_BLOCK);
}

// The text of the format whose statements are the body of the field, as a string. With `packed` it is one piece, and
// else it has a piece for each of its lines
static void make_nested(DefoldMake *make, int packed)
{
    PlatformText inside;
    PlatformText escaped;
    VerbaLinea *const out = make->out;
    const char *const end = make->end;
    const int place = platform_owner_place(make->form->owner);
    platform_text_begun(&inside, REDDO2D_FILE_BYTES, place, PLATFORM_TIER_MOVABLE);
    platform_text_begun(&escaped, REDDO2D_FILE_BYTES, place, PLATFORM_TIER_MOVABLE);
    make->out = &inside.line;
    make->end = "\n";
    make_fields(make, 0u);
    make_refused(make, make_is(make, 0u, JSON_END) ? REDDO2D_READ : REDDO2D_BLOCK);
    make->out = out;
    make->end = end;
    const char *const text = platform_text_bytes(&inside);
    if (text != EMBED_NULL)
    {
        // the text is below REDDO2D_FILE_BYTES, its bound
        defold_escaped(&escaped.line, (StatementWord){text, (unsigned int)platform_text_size(&inside)});
    }
    const char *const bytes = platform_text_bytes(&escaped);
    // the text is below REDDO2D_FILE_BYTES, its bound
    const StatementWord whole = {(bytes != EMBED_NULL) ? bytes : "",
                                 (bytes != EMBED_NULL) ? (unsigned int)platform_text_size(&escaped) : 0u};
    unsigned int at = 0u;
    mmgr_line_ch(out, '"');
    while (at < whole.length)
    {
        const unsigned int piece = packed ? whole.length : defold_piece(whole, at);
        const int ends = (piece >= 2u) && (whole.text[at + piece - 2u] == '\\') && (whole.text[at + piece - 1u] == 'n');
        (void)mmgr_line_put_n(out, whole.text + at, piece);
        at += piece;
        if (!packed && ends)
        {
            mmgr_line_ch(out, '"');
            mmgr_line_put(out, end);
            make_blanks(make, make->form->code[DEFOLD_MORE]);
            mmgr_line_ch(out, '"');
        }
    }
    mmgr_line_ch(out, '"');
    platform_text_ended(&escaped);
    platform_text_ended(&inside);
    make_refused(make, ((text == EMBED_NULL) || (bytes == EMBED_NULL)) ? REDDO2D_NO_CELL : REDDO2D_READ);
}

// the message in the body of the statement, at the depth `level` of the file, with its two brackets
static void make_message(DefoldMake *make, unsigned int level)
{
    mmgr_line_ch(make->out, '{');
    mmgr_line_put(make->out, make->end);
    make_fields(make, level + 1u);
    make_refused(make, make_is(make, 0u, JSON_END) ? REDDO2D_READ : REDDO2D_BLOCK);
    make_blanks(make, level * make->form->code[DEFOLD_INDENT]);
    mmgr_line_ch(make->out, '}');
}

// the list of the statement from its word `at` on, or the messages in its body
static void make_list(DefoldMake *make, unsigned int at, unsigned int level)
{
    int first = 1;
    mmgr_line_ch(make->out, '[');
    if (!make->body)
    {
        for (unsigned int item = at; item < make->count; item += 1u)
        {
            mmgr_line_put(make->out, first ? "" : ", ");
            make_value(make, item);
            first = 0;
        }
        mmgr_line_ch(make->out, ']');
        return;
    }
    int more = make_next(make);
    while (more && !make_is(make, 0u, JSON_END))
    {
        if (!make_is(make, 0u, JSON_ITEM) || !make->body || (make->count != 1u))
        {
            make_refused(make, REDDO2D_UNKNOWN);
            break;
        }
        mmgr_line_put(make->out, first ? "" : ", ");
        make_message(make, level);
        first = 0;
        more = make_next(make);
    }
    make_refused(make, more ? REDDO2D_READ : REDDO2D_BLOCK);
    mmgr_line_ch(make->out, ']');
}

// the field of the statement, at the depth `level` of the file
static void make_field(DefoldMake *make, unsigned int level)
{
    const unsigned int at = make_is(make, 0u, JSON_SET) ? 1u : 0u;
    const int body = make->body;
    const unsigned int words = make->count - at;
    if ((words == 0u) || ((words == 1u) && !body) || ((at == 0u) && defold_statement_is(make->words[0])))
    {
        make_refused(make, ((words == 0u) || (words == 1u)) ? REDDO2D_WORD_COUNT : REDDO2D_UNKNOWN);
        return;
    }
    (void)mmgr_line_put_n(make->out, make->words[at].text, make->words[at].length);
    const int two = words == 2u;
    if (body && ((words == 1u) || (two && make_is(make, at + 1u, DEFOLD_COLON))))
    {
        mmgr_line_put(make->out, two ? ": " : " ");
        make_message(make, level);
        return;
    }
    mmgr_line_put(make->out, ": ");
    if (make_is(make, at + 1u, JSON_WORD_LIST))
    {
        make_list(make, at + 2u, level);
    }
    else if (body && two && make_is(make, at + 1u, GODOT_STRING))
    {
        make_pieces(make);
    }
    else if (body && two && (make_is(make, at + 1u, DEFOLD_MESSAGE) || make_is(make, at + 1u, DEFOLD_PACKED)))
    {
        make_nested(make, make_is(make, at + 1u, DEFOLD_PACKED));
    }
    else if (!body && (words == 3u) && make_is(make, at + 1u, DEFOLD_SINGLE) && make_quoted(make, at + 2u))
    {
        mmgr_line_ch(make->out, '\'');
        font_plain_put(make->out, make->words[at + 2u]);
        mmgr_line_ch(make->out, '\'');
    }
    else if (!body && two)
    {
        make_value(make, at + 1u);
    }
    else
    {
        make_refused(make, REDDO2D_WORD_COUNT);
    }
}

// The statements up to the `end` of their body, or up to the end of the text, as fields at the depth `level` of the
// file
static void make_fields(DefoldMake *make, unsigned int level)
{
    make->depth += 1u;
    make_refused(make, (make->depth > (2u * DEFOLD_DEPTH)) ? REDDO2D_BLOCK : REDDO2D_READ);
    int more = make_next(make);
    while (more && !make_is(make, 0u, JSON_END))
    {
        make_blanks(make, level * make->form->code[DEFOLD_INDENT]);
        if (make_is(make, 0u, DEFOLD_COMMENT) && (make->count == 2u) && make_quoted(make, 1u))
        {
            font_plain_put(make->out, make->words[1]);
        }
        else
        {
            make_field(make, level);
        }
        mmgr_line_put(make->out, make->end);
        more = make_next(make);
    }
    make->depth -= 1u;
}

// The statements `text` as a file onto `out` with the line end `end`. The line of a refusal goes into `line`. The
// answer is that of the export
static unsigned int make_file(const DefoldForm *form, StatementWord text, const char *end, PlatformText *out,
                              unsigned int *line)
{
    DefoldMake *const make = (DefoldMake *)g_platform_guard->temporary_buf_alloc(EMBED_SIZEOF(DefoldMake), form->owner);
    if (make == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    *make = (DefoldMake){.form = form, .text = text, .out = &out->line, .end = end};
    make_fields(make, 0u);
    // an `end` with no body before it is no statement of a file
    make_refused(make, (make->count != 0u) ? REDDO2D_BLOCK : REDDO2D_READ);
    *line = make->number;
    const unsigned int answer = make->answer;
    g_platform_guard->buf_release(make, form->owner);
    return ((answer == REDDO2D_READ) && !mmgr_line_ok(&out->line)) ? REDDO2D_TOO_LARGE : answer;
}

// The form of the ruleset into `form`, with its rules in `rules`, whose cell goes into `cell`: the answer
static unsigned int defold_form(DefoldForm *form, Reddo2dRules *rules, void **cell, const CellOwner *owner)
{
    unsigned int line = 0u;
    const unsigned int answer = EMBED_CALL(reddo2d_rules.bundled, Reddo2dRulesCfg, .name = "defold", .rules = rules,
                                           .owner = owner, .cell_out = cell, .line_out = &line);
    *form = (DefoldForm){.rules = rules, .owner = owner};
    if (answer == REDDO2D_READ)
    {
        const unsigned int layout =
            EMBED_CALL(reddo2d_rules.record, Reddo2dRulesCfg, .rules_read = rules, .name = GODOT_LAYOUT);
        for (unsigned int at = 0u; (layout != REDDO2D_NONE) && (at < 2u) && (at < rules->records[layout].rules);
             at += 1u)
        {
            form->code[at] = rules->rules[rules->records[layout].first_rule + at].bits;
        }
    }
    return answer;
}

// The statements `body` as the text of the file of `args`, with its format and a statement for each blank that is not
// that of the ruleset. The answer is REDDO2D_READ, or a refusal
static unsigned int read_checked_put(const Reddo2dDefoldTextCfg *args, const DefoldForm *form, StatementWord body,
                                     const char *end)
{
    PlatformText made;
    PlatformText blanks;
    unsigned int line = 0u;
    const int place = platform_owner_place(args->owner);
    platform_text_begun(&made, REDDO2D_FILE_BYTES, place, PLATFORM_TIER_MOVABLE);
    platform_text_begun(&blanks, REDDO2D_FILE_BYTES, place, PLATFORM_TIER_MOVABLE);
    const unsigned int answer = make_file(form, body, end, &made, &line);
    const char *const bytes = (answer == REDDO2D_READ) ? platform_text_bytes(&made) : EMBED_NULL;
    // the text is below REDDO2D_FILE_BYTES, its bound
    const StatementWord own = {(bytes != EMBED_NULL) ? bytes : "",
                               (bytes != EMBED_NULL) ? (unsigned int)platform_text_size(&made) : 0u};
    const StatementWord file = {args->text, args->length};
    const int alike = json_blanks_found(file, own, DEFOLD_MARKS, &blanks.line) && mmgr_line_ok(&blanks.line);
    const char *const lines = (alike && (platform_text_size(&blanks) != 0ULL)) ? platform_text_bytes(&blanks) : "";
    VerbaLinea *const out = &args->text_out->line;
    mmgr_line_put(out, JSON_FORMAT " " DEFOLD_FORMAT);
    mmgr_line_put(out, end);
    // the texts are below REDDO2D_FILE_BYTES, which a size holds
    (void)mmgr_line_put_n(out, (lines != EMBED_NULL) ? lines : "",
                          (alike && (lines != EMBED_NULL)) ? (embed_word)platform_text_size(&blanks) : 0u);
    (void)mmgr_line_put_n(out, body.text, body.length);
    // the statements for the blanks are not there where the two files have other words, and the file is then not the
    // same
    const int same = alike && (answer == REDDO2D_READ);
    if (!same && (args->notes_out != EMBED_NULL))
    {
        mmgr_line_put(&args->notes_out->line, "0: ");
        mmgr_line_put(&args->notes_out->line, command_line_message("reddo2d.note.bytes-differ"));
        mmgr_line_ch(&args->notes_out->line, '\n');
    }
    platform_text_ended(&blanks);
    platform_text_ended(&made);
    return mmgr_line_ok(out) ? REDDO2D_READ : REDDO2D_TOO_LARGE;
}

unsigned int reddo2d_defold_text_imported(const Reddo2dDefoldTextCfg *args)
{
    const StatementWord file = {args->text, args->length};
    const unsigned int first = defold_span(file, 0u, "\n", 1);
    const char *const end = ((first != 0u) && (first < file.length) && (file.text[first - 1u] == '\r')) ? "\r\n" : "\n";
    DefoldForm form;
    Reddo2dRules rules;
    PlatformText text;
    void *cell = EMBED_NULL;
    *args->line_out = 0u;
    unsigned int answer = defold_form(&form, &rules, &cell, args->owner);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    DefoldRead read = {.form = &form, .file = file, .out = &text.line, .end = end};
    read_next(&read);
    read_fields(&read, 0u);
    read_refused(&read, (read.kind == DEFOLD_TOKEN_END) ? REDDO2D_READ : REDDO2D_UNREAD);
    answer = ((read.answer == REDDO2D_READ) && !mmgr_line_ok(read.out)) ? REDDO2D_TOO_LARGE : read.answer;
    if (answer != REDDO2D_READ)
    {
        const Reddo2dXml whole = {.text = args->text, .length = args->length};
        *args->line_out = EMBED_CALL(reddo2d_xml.line, Reddo2dXmlCfg, .xml_read = &whole, .at = read.from);
    }
    const unsigned long long size = platform_text_size(&text);
    const char *const bytes = ((answer == REDDO2D_READ) && (size != 0ULL)) ? platform_text_bytes(&text) : "";
    answer = ((answer == REDDO2D_READ) && (bytes == EMBED_NULL)) ? REDDO2D_NO_CELL : answer;
    if (answer == REDDO2D_READ)
    {
        // the text is below REDDO2D_FILE_BYTES, its bound
        answer = read_checked_put(args, &form, (StatementWord){bytes, (unsigned int)size}, end);
    }
    platform_text_ended(&text);
    g_platform_guard->buf_release(cell, args->owner);
    return answer;
}

unsigned int reddo2d_defold_text_exported(const Reddo2dDefoldTextCfg *args)
{
    StatementWord words[REDDO2D_WORDS];
    DefoldForm form;
    Reddo2dRules rules;
    void *cell = EMBED_NULL;
    unsigned int count = 0u;
    unsigned int lines = 1u;
    StatementLine line = statement_line(args->text, args->length, 0u);
    // a comment before the head is no part of the file
    while (((line.length == 0u) || (line.text[0] == ';')) && (line.next < args->length))
    {
        line = statement_line(args->text, args->length, line.next);
        lines += 1u;
    }
    *args->line_out = lines;
    if ((statement_words_split(line.text, line.length, words, &count) != REDDO2D_READ) || (count != 2u) ||
        !statement_word_is(words[0], JSON_FORMAT) || !statement_word_is(words[1], DEFOLD_FORMAT))
    {
        return REDDO2D_NO_HEAD;
    }
    unsigned int answer = defold_form(&form, &rules, &cell, args->owner);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    // the line end of the first statement is that of the file
    const int returned =
        (line.next >= 2u) && (args->text[line.next - 1u] == '\n') && (args->text[line.next - 2u] == '\r');
    unsigned int at = line.next;
    while ((at < args->length) && statement_begins(statement_line(args->text, args->length, at), JSON_BLANK))
    {
        at = statement_line(args->text, args->length, at).next;
        lines += 1u;
    }
    const StatementWord blanks = {args->text + line.next, at - line.next};
    PlatformText made;
    platform_text_begun(&made, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    PlatformText *const out = (blanks.length != 0u) ? &made : args->text_out;
    answer = make_file(&form, (StatementWord){args->text + at, args->length - at}, returned ? "\r\n" : "\n", out,
                       args->line_out);
    *args->line_out = (answer != REDDO2D_READ) ? (*args->line_out + lines) : 0u;
    if ((answer == REDDO2D_READ) && (blanks.length != 0u))
    {
        const unsigned long long size = platform_text_size(&made);
        const char *const bytes = (size != 0ULL) ? platform_text_bytes(&made) : "";
        answer = (bytes == EMBED_NULL) ? REDDO2D_NO_CELL : answer;
        if (bytes != EMBED_NULL)
        {
            // the text is below REDDO2D_FILE_BYTES, its bound
            json_blanks_put(blanks, (StatementWord){bytes, (unsigned int)size}, DEFOLD_MARKS, &args->text_out->line);
            answer = mmgr_line_ok(&args->text_out->line) ? REDDO2D_READ : REDDO2D_TOO_LARGE;
        }
    }
    platform_text_ended(&made);
    g_platform_guard->buf_release(cell, args->owner);
    return answer;
}

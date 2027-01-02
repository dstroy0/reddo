// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// renpy_text.c: a script of Ren'Py as statements, and back (renpy_text.h). The source is `lexer.py` of Ren'Py.
//
// A line of a script goes on while a bracket or a string is open, or after a backslash. A block is the lines with more
// blanks before them than the line with the colon. The import finds the end of each such line first. Then it writes the
// line as words, or as its bytes where the words would not give it again.
//
// Both directions go through their text once and write as they go
#include "renpy_text.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "rules.h"
#include "statement.h"
#include "text/messages/messages.h"
#include "xml.h"

// the blocks inside each other, the words of a statement, and the bytes of a line at most
#define RENPY_DEPTH 100u
#define RENPY_WORDS 400u
#define RENPY_LINE 60000u
#define RENPY_MARK "\xef\xbb\xbf"
#define RENPY_MARK_BYTES 3u

// The words of the first statement: `format renpy`, and then what the file has. RENPY_BOM is the mark of UTF-8, and
// RENPY_CRLF is the line end of Windows. RENPY_OPEN is a last line with no line end, and RENPY_INDENT is before the
// count of the blanks of a block
#define RENPY_FORMAT "format"
#define RENPY_NAME "renpy"
#define RENPY_BOM "bom"
#define RENPY_CRLF "crlf"
#define RENPY_OPEN "open"
#define RENPY_INDENT "indent"

// The words of a statement that a script does not have. RENPY_CODE is before a part of a line in quotes, which stands
// in the script with no quotes. RENPY_COMMENT is before what comes after the words of a line, a comment or blanks.
// RENPY_RAW is a line with its blanks
#define RENPY_BODY ":"
#define RENPY_END "end"
#define RENPY_CODE "code"
#define RENPY_COMMENT "comment"
#define RENPY_RAW "line"
#define RENPY_PYTHON "python"

// A line of the script: its place, the blanks before it, its end with no blanks after it, and the place after its line
// end. `colon` is 1 for one with a colon at the end of its words
typedef struct
{
    unsigned int from;
    unsigned int blanks;
    unsigned int end;
    unsigned int next;
    int colon;
} RenpyLine;

// An import on its way: the script, and the blanks of a block. `blocks` has the blanks of each open block, with their
// count in `depth`, and `python` is the count of the blocks up to one of Python. `ahead` is the next line with words,
// and its `next` is 0 before the first look
typedef struct
{
    const Reddo2dRules *rules;
    const char *file;
    unsigned int length;
    unsigned int step;
    int crlf;
    unsigned int blocks[RENPY_DEPTH];
    unsigned int depth;
    unsigned int python;
    RenpyLine ahead;
    unsigned int answer;
    unsigned int refused;
    VerbaLinea *out;
} RenpyRead;

// An export on its way: the text with the place of its next line, and the depth and the blanks of a block
typedef struct
{
    StatementWord text;
    unsigned int at;
    unsigned int number;
    unsigned int depth;
    unsigned int step;
    unsigned int answer;
    const char *end;
    VerbaLinea *out;
    unsigned int count;
    StatementWord words[REDDO2D_WORDS];
} RenpyMake;

// the bytes of the `length` bytes at `text` from `at` on that are of `set`, or with `other` those that are not
static unsigned int renpy_span(const char *text, unsigned int length, unsigned int at, const char *set, int other)
{
    const embed_word left = length - at;
    // the span lies inside the text, whose length is an unsigned int
    return (
        unsigned int)(other ? EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text + at, .cap = left, .other = set)
                            : EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = text + at, .cap = left, .other = set));
}

// the text `text` onto `out` with an entity for each quote, `&` and return
static void renpy_entities_put(VerbaLinea *out, StatementWord text)
{
    unsigned int at = 0u;
    while (at < text.length)
    {
        const unsigned int plain = renpy_span(text.text, text.length, at, "\"&\r", 1);
        (void)mmgr_line_put_n(out, text.text + at, plain);
        at += plain;
        if (at < text.length)
        {
            mmgr_line_put(out, (text.text[at] == '"') ? "&quot;" : ((text.text[at] == '&') ? "&amp;" : "&#13;"));
            at += 1u;
        }
    }
}

// the word `word` of a statement onto `out` with the byte of each entity. `escaped` puts a backslash before a quote
static void renpy_plain_put(VerbaLinea *out, StatementWord word, int escaped)
{
    static const char *const s_entities[] = {"&quot;", "&amp;", "&#13;"};
    unsigned int at = 0u;
    while (at < word.length)
    {
        const unsigned int plain = renpy_span(word.text, word.length, at, "&", 1);
        (void)mmgr_line_put_n(out, word.text + at, plain);
        at += plain;
        unsigned int length = (at < word.length) ? 1u : 0u;
        const char *bytes = (length != 0u) ? "&" : "";
        for (unsigned int entity = 0u; (length == 1u) && (entity < 3u); entity += 1u)
        {
            const unsigned int own = (entity == 0u) ? 6u : 5u;
            const int is = (own <= (word.length - at)) && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = word.text + at,
                                                                      .other = s_entities[entity], .bytes = own) == 0);
            length = is ? own : length;
            bytes = is ? ((entity == 0u) ? (escaped ? "\\\"" : "\"") : ((entity == 1u) ? "&" : "\r")) : bytes;
        }
        mmgr_line_put(out, bytes);
        at += length;
    }
}

// whether `word` is a member of the record `record` of the ruleset
static int renpy_ruled(const Reddo2dRules *rules, const char *record, StatementWord word)
{
    const unsigned int place = EMBED_CALL(reddo2d_rules.record, Reddo2dRulesCfg, .rules_read = rules, .name = record);
    int is = 0;
    for (unsigned int at = 0u; (place != REDDO2D_NONE) && !is && (at < rules->records[place].rules); at += 1u)
    {
        is = statement_word_is(word, rules->rules[rules->records[place].first_rule + at].member);
    }
    return is;
}

// ---- the lines of a script ----

static void read_refused(RenpyRead *read, unsigned int answer, unsigned int at)
{
    read->refused = (read->answer == REDDO2D_READ) ? at : read->refused;
    read->answer = (read->answer == REDDO2D_READ) ? answer : read->answer;
}

// The end of the line of the file at `at`: the place of its line end, or the end of the file
static unsigned int read_stop(const RenpyRead *read, unsigned int at)
{
    const char *const end =
        EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = read->file + at, .cap = read->length - at, .byte = '\n');
    // the line end lies inside the file
    return (end != EMBED_NULL) ? (unsigned int)(end - read->file) : read->length;
}

// The place after the string whose quote is at `at`. Three quotes hold a string of more lines
static unsigned int read_string_end(RenpyRead *read, unsigned int at)
{
    const char quote = read->file[at];
    const int triple = ((at + 2u) < read->length) && (read->file[at + 1u] == quote) && (read->file[at + 2u] == quote);
    const char set[3] = {quote, '\\', '\0'};
    unsigned int to = at + (triple ? 3u : 1u);
    while (to < read->length)
    {
        to += renpy_span(read->file, read->length, to, set, 1);
        if (to >= read->length)
        {
            break;
        }
        if (read->file[to] == '\\')
        {
            to += 2u;
            continue;
        }
        const int ends =
            !triple || (((to + 2u) < read->length) && (read->file[to + 1u] == quote) && (read->file[to + 2u] == quote));
        to += ends ? (triple ? 3u : 1u) : 1u;
        if (ends)
        {
            return to;
        }
    }
    read_refused(read, REDDO2D_UNREAD, at);
    return read->length;
}

// The line with words that begins at `at`, up to the line end where no bracket and no string is open
static RenpyLine read_logical(RenpyRead *read, unsigned int at)
{
    RenpyLine line = {.from = at, .blanks = renpy_span(read->file, read->length, at, " ", 0)};
    unsigned int to = at + line.blanks;
    unsigned int open = 0u;
    unsigned int words = to;
    while (to < read->length)
    {
        const unsigned int plain = renpy_span(read->file, read->length, to, "\"'`#\n()[]{}\\", 1);
        const unsigned int back = (unsigned int)EMBED_CALL(cellul.span_last, CatenaFinitaCfg, .src = read->file + to,
                                                           .cap = plain, .other = " \r");
        words = (plain != back) ? (to + plain - back) : words;
        to += plain;
        if (to >= read->length)
        {
            break;
        }
        const char byte = read->file[to];
        if (byte == '#')
        {
            to = read_stop(read, to);
            continue;
        }
        if (byte == '\n')
        {
            if (open == 0u)
            {
                break;
            }
            to += 1u;
            continue;
        }
        if ((byte == '"') || (byte == '\'') || (byte == '`'))
        {
            to = read_string_end(read, to);
        }
        else if (byte == '\\')
        {
            // a backslash at the end of a line takes the next line, and the line end has one byte or two
            to += 1u;
            to += ((to < read->length) && (read->file[to] == '\r')) ? 1u : 0u;
            to += (to < read->length) ? 1u : 0u;
        }
        else
        {
            const int begins = (byte == '(') || (byte == '[') || (byte == '{');
            if (!begins && (open == 0u))
            {
                read_refused(read, REDDO2D_UNREAD, to);
            }
            open += begins ? 1u : 0u;
            open -= (!begins && (open != 0u)) ? 1u : 0u;
            to += 1u;
        }
        words = to;
    }
    if (open != 0u)
    {
        read_refused(read, REDDO2D_UNREAD, at);
    }
    line.end = words;
    line.colon = (words > (at + line.blanks)) && (read->file[words - 1u] == ':');
    line.next = (to < read->length) ? (to + 1u) : read->length;
    return line;
}

// whether the line of the file at `at` has no words, and 1 into `comment` for one with a comment alone
static int read_empty(const RenpyRead *read, unsigned int at, int *comment)
{
    const unsigned int blanks = renpy_span(read->file, read->length, at, " \t\r", 0);
    const char byte = ((at + blanks) < read->length) ? read->file[at + blanks] : '\n';
    *comment = byte == '#';
    return (byte == '\n') || (byte == '#');
}

// The next line with words from `at` on into `ahead`, which keeps the last answer. The end of the file has no blanks
static const RenpyLine *read_ahead(RenpyRead *read, unsigned int at)
{
    if ((read->ahead.next != 0u) && (read->ahead.from >= at))
    {
        return &read->ahead;
    }
    unsigned int to = at;
    int comment = 0;
    while ((to < read->length) && read_empty(read, to, &comment))
    {
        const unsigned int stop = read_stop(read, to);
        to = (stop < read->length) ? (stop + 1u) : read->length;
    }
    read->ahead =
        (to < read->length) ? read_logical(read, to) : (RenpyLine){.from = read->length, .next = read->length};
    return &read->ahead;
}

// ---- the import ----

static void read_indent(const RenpyRead *read)
{
    for (unsigned int at = 0u; at < read->depth; at += 1u)
    {
        mmgr_line_put(read->out, "  ");
    }
}

// the blocks past the first `depth` ones closed
static void read_closed(RenpyRead *read, unsigned int depth)
{
    while (read->depth > depth)
    {
        read->depth -= 1u;
        read->python = (read->python > read->depth) ? 0u : read->python;
        read_indent(read);
        mmgr_line_put(read->out, RENPY_END "\n");
    }
}

// the count of the open blocks that a line with `blanks` blanks before it is in
static unsigned int read_depth(const RenpyRead *read, unsigned int blanks)
{
    unsigned int depth = read->depth;
    while ((depth != 0u) && (read->blocks[depth - 1u] > blanks))
    {
        depth -= 1u;
    }
    return depth;
}

// The bytes from `from` to `to` in quotes, after the word `word` and a blank
static void read_quoted(const RenpyRead *read, const char *word, unsigned int from, unsigned int to)
{
    mmgr_line_put(read->out, word);
    mmgr_line_put(read->out, " \"");
    renpy_entities_put(read->out, (StatementWord){read->file + from, to - from});
    mmgr_line_ch(read->out, '"');
}

// Whether the comment at `at` can be one line of the text: its bytes with no blank and no return at the end
static int read_comment_plain(const RenpyRead *read, unsigned int at, unsigned int end)
{
    const char last = read->file[end - 1u];
    return (last != ' ') && (last != '\t') && (last != '\r') &&
           (EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = read->file + at, .cap = end - at, .byte = '\r') ==
            EMBED_NULL);
}

// The lines of the file from `from` to `to`, each with its blanks. With `code` a line that has the blanks of its block
// goes without them. `body` begins a body at the last one
static void read_raw(RenpyRead *read, unsigned int from, unsigned int to, int code, int body)
{
    unsigned int at = from;
    while (at < to)
    {
        const unsigned int stop = read_stop(read, at);
        const int returned = read->crlf && (stop > at) && (stop < read->length) && (read->file[stop - 1u] == '\r');
        const unsigned int end = stop - (returned ? 1u : 0u);
        const unsigned int next = (stop < read->length) ? (stop + 1u) : read->length;
        const unsigned int blanks = renpy_span(read->file, end, at, " ", 0);
        const unsigned int own = read->depth * read->step;
        const int whole = code && (blanks >= own) && ((at + blanks) < end);
        if ((end - at) > RENPY_LINE)
        {
            read_refused(read, REDDO2D_TEXT_LONG, at);
            return;
        }
        if (at == end)
        {
            mmgr_line_ch(read->out, '\n');
        }
        else if (whole && (blanks == own) && (read->file[at + blanks] == '#') && read_comment_plain(read, at, end))
        {
            read_indent(read);
            mmgr_line_ch(read->out, ';');
            (void)mmgr_line_put_n(read->out, read->file + at + blanks + 1u, end - at - blanks - 1u);
            mmgr_line_ch(read->out, '\n');
        }
        else
        {
            read_indent(read);
            read_quoted(read, whole ? RENPY_CODE : RENPY_RAW, whole ? (at + own) : at, end);
            mmgr_line_put(read->out, (body && (next >= to)) ? " " RENPY_BODY "\n" : "\n");
        }
        at = next;
    }
}

// The line at `at` with no words: an empty one, a comment, or blanks alone. The answer is the place after it
static unsigned int read_empty_put(RenpyRead *read, unsigned int at, int comment)
{
    const unsigned int stop = read_stop(read, at);
    const int returned = read->crlf && (stop > at) && (stop < read->length) && (read->file[stop - 1u] == '\r');
    const unsigned int end = stop - (returned ? 1u : 0u);
    const unsigned int next = (stop < read->length) ? (stop + 1u) : read->length;
    const RenpyLine *const ahead = read_ahead(read, next);
    const unsigned int after = read_depth(read, (ahead->from < read->length) ? ahead->blanks : 0u);
    const unsigned int blanks = renpy_span(read->file, end, at, " ", 0);
    const unsigned int depth = blanks / read->step;
    // a comment closes the blocks that neither it nor the next line is in
    const int plain = comment && ((blanks % read->step) == 0u) && (depth <= read->depth) && (depth >= after) &&
                      (read->file[at + blanks] == '#') && read_comment_plain(read, at, end);
    if (plain)
    {
        read_closed(read, depth);
        read_indent(read);
        mmgr_line_ch(read->out, ';');
        (void)mmgr_line_put_n(read->out, read->file + at + blanks + 1u, end - at - blanks - 1u);
        mmgr_line_ch(read->out, '\n');
        return next;
    }
    if (!comment)
    {
        // a comment that comes next can still be in a block, and an empty line then closes none
        int other = 0;
        unsigned int to = next;
        while ((to < read->length) && read_empty(read, to, &other) && !other)
        {
            const unsigned int each = read_stop(read, to);
            to = (each < read->length) ? (each + 1u) : read->length;
        }
        if (!other || (to >= read->length))
        {
            read_closed(read, after);
        }
    }
    // a comment deeper in a block of Python goes without the blanks of the block, as the lines round it do
    read_raw(read, at, next, comment && (read->python != 0u), 0);
    return next;
}

// The part of the line from `at` to `to` up to the next blank that is in no string and in no bracket: its end
static unsigned int read_part_end(RenpyRead *read, unsigned int at, unsigned int to)
{
    unsigned int open = 0u;
    unsigned int end = at;
    while (end < to)
    {
        end += renpy_span(read->file, to, end, "\"'`()[]{} ", 1);
        if (end >= to)
        {
            break;
        }
        const char byte = read->file[end];
        if ((byte == ' ') && (open == 0u))
        {
            break;
        }
        if ((byte == '"') || (byte == '\'') || (byte == '`'))
        {
            end = read_string_end(read, end);
            continue;
        }
        open += ((byte == '(') || (byte == '[') || (byte == '{')) ? 1u : 0u;
        open -= (((byte == ')') || (byte == ']') || (byte == '}')) && (open != 0u)) ? 1u : 0u;
        end += 1u;
    }
    return end;
}

// Whether the part `part` is a word of a statement as it is. Such a part has no quote and no mark, and it is no word of
// the text
static int read_plain(StatementWord part, int first)
{
    const int own = statement_word_is(part, RENPY_BODY) || statement_word_is(part, RENPY_CODE) ||
                    statement_word_is(part, RENPY_COMMENT) || statement_word_is(part, RENPY_RAW) ||
                    (first && statement_word_is(part, RENPY_END));
    return !own && (renpy_span(part.text, part.length, 0u, "\"'`()[]{},;&\t\\", 1) == part.length);
}

// Whether the part `part` is a string in double quotes with nothing round it. Each quote inside it has a backslash
static int read_string(StatementWord part)
{
    if ((part.length < 2u) || (part.text[0] != '"') || (part.text[part.length - 1u] != '"') ||
        ((part.length > 2u) && (part.text[1] == '"')))
    {
        return 0;
    }
    unsigned int at = 1u;
    while (at < (part.length - 1u))
    {
        at += renpy_span(part.text, part.length - 1u, at, "\"\\", 1);
        if ((at < (part.length - 1u)) && (part.text[at] == '"'))
        {
            return 0;
        }
        at += (at < (part.length - 1u)) ? 2u : 0u;
    }
    return at == (part.length - 1u);
}

// Whether the line `line` is its words with one blank between them. The count of the words goes into `count`
static int read_canonical(RenpyRead *read, const RenpyLine *line, unsigned int end, unsigned int *count)
{
    unsigned int at = line->from + line->blanks;
    const unsigned int stop = read_stop(read, at);
    int is = (line->blanks == (read->depth * read->step)) && (line->end <= stop) && (end > at) &&
             ((line->next - line->from) <= RENPY_LINE) && (read->file[end - 1u] != ' ');
    *count = 0u;
    while (is && (at < end))
    {
        const unsigned int to = read_part_end(read, at, end);
        is = (to > at) && (*count < RENPY_WORDS);
        *count += 1u;
        at = to + ((to < end) ? 1u : 0u);
    }
    return is;
}

// whether the line `line` with the words up to `end` has a block of Python
static int read_python(RenpyRead *read, const RenpyLine *line, unsigned int end)
{
    unsigned int at = line->from + line->blanks;
    int first = 1;
    int is = 0;
    int could = 1;
    while (could && !is && (at < end))
    {
        const unsigned int to = read_part_end(read, at, end);
        const StatementWord part = {read->file + at, to - at};
        could = !first || renpy_ruled(read->rules, RENPY_PYTHON, part);
        is = could && statement_word_is(part, RENPY_PYTHON);
        first = 0;
        at = to + renpy_span(read->file, end, to, " ", 0);
    }
    return is;
}

// The line `line` with words as a statement, or as its bytes. Its block opens where the next line has more blanks
static void read_words_put(RenpyRead *read, const RenpyLine *line)
{
    read_closed(read, read_depth(read, line->blanks));
    if (read->python != 0u)
    {
        read_raw(read, line->from, line->next, 1, 0);
        return;
    }
    const RenpyLine *const ahead = read_ahead(read, line->next);
    const int blocked = line->colon && (ahead->from < read->length) && (ahead->blanks > line->blanks);
    const unsigned int end = line->end - (line->colon ? 1u : 0u);
    const int python = blocked && read_python(read, line, end);
    unsigned int count = 0u;
    // the rest of the line after its words: nothing, blanks, or a comment with the blanks before it
    const unsigned int stop = read_stop(read, line->end);
    const int returned = read->crlf && (stop > line->end) && (stop < read->length) && (read->file[stop - 1u] == '\r');
    const unsigned int last = stop - (returned ? 1u : 0u);
    const int noted = last != line->end;
    const int whole = read_canonical(read, line, end, &count);
    if (!whole)
    {
        read_raw(read, line->from, line->next, 0, line->colon);
    }
    else
    {
        unsigned int at = line->from + line->blanks;
        read_indent(read);
        for (unsigned int each = 0u; each < count; each += 1u)
        {
            const unsigned int to = read_part_end(read, at, end);
            const StatementWord part = {read->file + at, to - at};
            mmgr_line_put(read->out, (each != 0u) ? " " : "");
            if (read_plain(part, each == 0u))
            {
                (void)mmgr_line_put_n(read->out, part.text, part.length);
            }
            else if (read_string(part))
            {
                // the entity of a quote stands for its backslash too
                mmgr_line_ch(read->out, '"');
                unsigned int from = at + 1u;
                while (from < (to - 1u))
                {
                    const unsigned int plain = renpy_span(read->file, to - 1u, from, "\\", 1);
                    const int quote = ((from + plain + 1u) < (to - 1u)) && (read->file[from + plain + 1u] == '"');
                    const unsigned int size = plain + (((from + plain) < (to - 1u)) ? (quote ? 0u : 2u) : 0u);
                    renpy_entities_put(read->out, (StatementWord){read->file + from, size});
                    mmgr_line_put(read->out, quote ? "&quot;" : "");
                    from += size + (quote ? 2u : 0u);
                }
                mmgr_line_ch(read->out, '"');
            }
            else
            {
                read_quoted(read, RENPY_CODE, at, to);
            }
            at = to + 1u;
        }
        if (noted)
        {
            read_quoted(read, " " RENPY_COMMENT, line->end, last);
        }
        mmgr_line_put(read->out, line->colon ? " " RENPY_BODY "\n" : "\n");
    }
    if (!line->colon)
    {
        return;
    }
    if (!blocked)
    {
        read_indent(read);
        mmgr_line_put(read->out, RENPY_END "\n");
        return;
    }
    if (read->depth >= RENPY_DEPTH)
    {
        read_refused(read, REDDO2D_BLOCK, line->from);
        return;
    }
    read->blocks[read->depth] = ahead->blanks;
    read->depth += 1u;
    read->python = python ? read->depth : 0u;
}

// Whether each line of the file ends as those of Windows do
static int read_returns(const RenpyRead *read)
{
    unsigned int at = 0u;
    unsigned int lines = 0u;
    int returns = 1;
    while (returns && (at < read->length))
    {
        const unsigned int stop = read_stop(read, at);
        returns = (stop >= read->length) || ((stop > at) && (read->file[stop - 1u] == '\r'));
        lines += (stop < read->length) ? 1u : 0u;
        at = stop + 1u;
    }
    return returns && (lines != 0u);
}

// The blanks before the lines of the first block of the file, or those of the ruleset for a file with none
static unsigned int read_step(RenpyRead *read, unsigned int own)
{
    unsigned int step = 0u;
    const RenpyLine *line = read_ahead(read, 0u);
    while ((step == 0u) && (line->from < read->length) && (read->answer == REDDO2D_READ))
    {
        const unsigned int blanks = line->blanks;
        const int colon = line->colon;
        line = read_ahead(read, line->next);
        step = (colon && (blanks == 0u) && (line->from < read->length)) ? line->blanks : 0u;
    }
    read->ahead = (RenpyLine){0};
    return ((step != 0u) && (step <= 16u)) ? step : own;
}

// a note where the export of the text of `args` does not give each byte of the file again
static void read_trip_noted(const Reddo2dRenpyTextCfg *args)
{
    PlatformText again;
    unsigned int line = 0u;
    const char *const text = platform_text_bytes(args->text_out);
    platform_text_begun(&again, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    const unsigned int answer = (text != EMBED_NULL)
                                    ? EMBED_CALL(reddo2d_renpy_text_exported, Reddo2dRenpyTextCfg, .text = text,
                                                 // the text is below REDDO2D_FILE_BYTES, its bound
                                                 .length = (unsigned int)platform_text_size(args->text_out),
                                                 .text_out = &again, .owner = args->owner, .line_out = &line)
                                    : REDDO2D_NO_CELL;
    const unsigned long long size = platform_text_size(&again);
    const char *const back =
        (answer == REDDO2D_READ) ? ((size != 0ULL) ? platform_text_bytes(&again) : "") : EMBED_NULL;
    const int same = (back != EMBED_NULL) && (size == args->length) &&
                     (EMBED_CALL(memor.cmp, MemoriaCfg, .src = back, .other = args->text, .bytes = args->length) == 0);
    if (!same && (args->notes_out != EMBED_NULL))
    {
        mmgr_line_put(&args->notes_out->line, "0: ");
        mmgr_line_put(&args->notes_out->line, command_line_message("reddo2d.note.bytes-differ"));
        mmgr_line_ch(&args->notes_out->line, '\n');
    }
    platform_text_ended(&again);
}

// The script of `read` as statements, after the first statement. The mark of UTF-8 is not in it
static void read_file(RenpyRead *read)
{
    unsigned int at = 0u;
    while ((at < read->length) && (read->answer == REDDO2D_READ) && mmgr_line_ok(read->out))
    {
        int comment = 0;
        if (read_empty(read, at, &comment))
        {
            at = read_empty_put(read, at, comment);
            continue;
        }
        const RenpyLine line = *read_ahead(read, at);
        if (read->answer == REDDO2D_READ)
        {
            read_words_put(read, &line);
        }
        at = line.next;
    }
    read_closed(read, 0u);
}

unsigned int reddo2d_renpy_text_imported(const Reddo2dRenpyTextCfg *args)
{
    Reddo2dRules rules;
    void *cell = EMBED_NULL;
    *args->line_out = 0u;
    unsigned int answer = EMBED_CALL(reddo2d_rules.bundled, Reddo2dRulesCfg, .name = RENPY_NAME, .rules = &rules,
                                     .owner = args->owner, .cell_out = &cell, .line_out = args->line_out);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    const int marked =
        (args->length >= RENPY_MARK_BYTES) &&
        (EMBED_CALL(memor.cmp, MemoriaCfg, .src = args->text, .other = RENPY_MARK, .bytes = RENPY_MARK_BYTES) == 0);
    const unsigned int mark = marked ? RENPY_MARK_BYTES : 0u;
    RenpyRead *const read = (RenpyRead *)g_platform_guard->temporary_buf_alloc(EMBED_SIZEOF(RenpyRead), args->owner);
    if (read == EMBED_NULL)
    {
        g_platform_guard->buf_release(cell, args->owner);
        return REDDO2D_NO_CELL;
    }
    *read = (RenpyRead){
        .rules = &rules, .file = args->text + mark, .length = args->length - mark, .out = &args->text_out->line};
    if ((read->length != 0u) &&
        (EMBED_CALL(memor.chr, MemoriaCfg, .src = read->file, .val = 0, .bytes = read->length) != EMBED_NULL))
    {
        read_refused(read, REDDO2D_NOT_TEXT, 0u);
    }
    const unsigned int layout =
        EMBED_CALL(reddo2d_rules.record, Reddo2dRulesCfg, .rules_read = &rules, .name = "layout");
    const unsigned int own = (layout != REDDO2D_NONE) ? rules.rules[rules.records[layout].first_rule].bits : 4u;
    if (read->answer == REDDO2D_READ)
    {
        read->crlf = read_returns(read);
        read->step = read_step(read, own);
        const int open = (read->length != 0u) && (read->file[read->length - 1u] != '\n');
        mmgr_line_put(read->out, RENPY_FORMAT " " RENPY_NAME);
        mmgr_line_put(read->out, marked ? " " RENPY_BOM : "");
        mmgr_line_put(read->out, read->crlf ? " " RENPY_CRLF : "");
        mmgr_line_put(read->out, open ? " " RENPY_OPEN : "");
        if (read->step != own)
        {
            mmgr_line_put(read->out, " " RENPY_INDENT " ");
            mmgr_line_decimal(read->out, read->step, 1u);
        }
        mmgr_line_ch(read->out, '\n');
        read_file(read);
    }
    answer = ((read->answer == REDDO2D_READ) && !mmgr_line_ok(read->out)) ? REDDO2D_TOO_LARGE : read->answer;
    if (answer != REDDO2D_READ)
    {
        const Reddo2dXml whole = {.text = args->text, .length = args->length};
        *args->line_out = EMBED_CALL(reddo2d_xml.line, Reddo2dXmlCfg, .xml_read = &whole, .at = read->refused + mark);
    }
    g_platform_guard->buf_release(read, args->owner);
    if (answer == REDDO2D_READ)
    {
        read_trip_noted(args);
    }
    g_platform_guard->buf_release(cell, args->owner);
    return answer;
}

// ---- the export ----

static void make_refused(RenpyMake *make, unsigned int answer)
{
    make->answer = (make->answer == REDDO2D_READ) ? answer : make->answer;
}

static int make_quoted(const RenpyMake *make, unsigned int at)
{
    return (at < make->count) && (make->words[at].text > make->text.text) && (make->words[at].text[-1] == '"');
}

static int make_is(const RenpyMake *make, unsigned int at, const char *word)
{
    return (at < make->count) && !make_quoted(make, at) && statement_word_is(make->words[at], word);
}

static void make_indent(const RenpyMake *make)
{
    for (unsigned int at = 0u; at < (make->depth * make->step); at += 1u)
    {
        mmgr_line_ch(make->out, ' ');
    }
}

// the words of the statement from `at` to `to` as the words of a line of the script
static void make_words(RenpyMake *make, unsigned int at, unsigned int to)
{
    for (unsigned int each = at; each < to; each += 1u)
    {
        const int code = make_is(make, each, RENPY_CODE) && make_quoted(make, each + 1u) && ((each + 1u) < to);
        mmgr_line_put(make->out, (each != at) ? " " : "");
        each += code ? 1u : 0u;
        const int string = !code && make_quoted(make, each);
        mmgr_line_put(make->out, string ? "\"" : "");
        renpy_plain_put(make->out, make->words[each], string);
        mmgr_line_put(make->out, string ? "\"" : "");
    }
}

// The statement of the line `line` as a line of the script, with no line end. The answer is 1, or 0 for an `end`
static int make_line(RenpyMake *make, StatementLine line)
{
    if (line.length == 0u)
    {
        return 1;
    }
    if (line.text[0] == ';')
    {
        make_indent(make);
        mmgr_line_ch(make->out, '#');
        (void)mmgr_line_put_n(make->out, line.text + 1u, line.length - 1u);
        return 1;
    }
    make_refused(make, statement_words_split(line.text, line.length, make->words, &make->count));
    if (make->answer != REDDO2D_READ)
    {
        return 1;
    }
    if (make_is(make, 0u, RENPY_END))
    {
        make_refused(make, (make->depth != 0u) ? REDDO2D_READ : REDDO2D_BLOCK);
        make->depth -= (make->depth != 0u) ? 1u : 0u;
        return 0;
    }
    const int body = make_is(make, make->count - 1u, RENPY_BODY);
    make->count -= body ? 1u : 0u;
    if (make_is(make, 0u, RENPY_RAW))
    {
        make_refused(make, ((make->count == 2u) && make_quoted(make, 1u)) ? REDDO2D_READ : REDDO2D_WORD_COUNT);
        renpy_plain_put(make->out, make->words[(make->count > 1u) ? 1u : 0u], 0);
    }
    else
    {
        const int noted =
            (make->count > 2u) && make_is(make, make->count - 2u, RENPY_COMMENT) && make_quoted(make, make->count - 1u);
        const unsigned int words = make->count - (noted ? 2u : 0u);
        make_refused(make, (words != 0u) ? REDDO2D_READ : REDDO2D_WORD_COUNT);
        make_indent(make);
        make_words(make, 0u, words);
        mmgr_line_put(make->out, body ? ":" : "");
        if (noted)
        {
            renpy_plain_put(make->out, make->words[make->count - 1u], 0);
        }
    }
    make->depth += body ? 1u : 0u;
    make_refused(make, (make->depth <= RENPY_DEPTH) ? REDDO2D_READ : REDDO2D_BLOCK);
    return 1;
}

// The first statement of the text into `make`. `mark` is then 1 for a file with the mark of UTF-8, and `open` is 1 for
// one with no line end after its last line
static void make_head(RenpyMake *make, int *mark, int *open)
{
    StatementLine line = statement_line(make->text.text, make->text.length, 0u);
    make->number = 1u;
    // a comment before the head is no part of the file
    while (((line.length == 0u) || (line.text[0] == ';')) && (line.next < make->text.length))
    {
        line = statement_line(make->text.text, make->text.length, line.next);
        make->number += 1u;
    }
    make->at = line.next;
    if ((statement_words_split(line.text, line.length, make->words, &make->count) != REDDO2D_READ) ||
        !make_is(make, 0u, RENPY_FORMAT) || !make_is(make, 1u, RENPY_NAME))
    {
        make_refused(make, REDDO2D_NO_HEAD);
        return;
    }
    for (unsigned int at = 2u; at < make->count; at += 1u)
    {
        double number = 0.0;
        const int indent = make_is(make, at, RENPY_INDENT) && ((at + 1u) < make->count);
        *mark = *mark || make_is(make, at, RENPY_BOM);
        *open = *open || make_is(make, at, RENPY_OPEN);
        make->end = make_is(make, at, RENPY_CRLF) ? "\r\n" : make->end;
        if (indent)
        {
            at += 1u;
            const unsigned int read = statement_number(make->words[at], &number);
            const int fits = (read == REDDO2D_READ) && (number >= 1.0) && (number <= 16.0);
            make_refused(make, fits ? REDDO2D_READ : ((read != REDDO2D_READ) ? read : REDDO2D_RANGE));
            // the comparison comes first, and thus the cast holds the number
            make->step = fits ? (unsigned int)number : make->step;
        }
        else if (!make_is(make, at, RENPY_BOM) && !make_is(make, at, RENPY_OPEN) && !make_is(make, at, RENPY_CRLF))
        {
            make_refused(make, REDDO2D_NO_HEAD);
        }
    }
}

unsigned int reddo2d_renpy_text_exported(const Reddo2dRenpyTextCfg *args)
{
    Reddo2dRules rules;
    void *cell = EMBED_NULL;
    *args->line_out = 0u;
    unsigned int answer = EMBED_CALL(reddo2d_rules.bundled, Reddo2dRulesCfg, .name = RENPY_NAME, .rules = &rules,
                                     .owner = args->owner, .cell_out = &cell, .line_out = args->line_out);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    const unsigned int layout =
        EMBED_CALL(reddo2d_rules.record, Reddo2dRulesCfg, .rules_read = &rules, .name = "layout");
    const unsigned int step = (layout != REDDO2D_NONE) ? rules.rules[rules.records[layout].first_rule].bits : 4u;
    g_platform_guard->buf_release(cell, args->owner);
    RenpyMake *const make = (RenpyMake *)g_platform_guard->temporary_buf_alloc(EMBED_SIZEOF(RenpyMake), args->owner);
    if (make == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    int mark = 0;
    int open = 0;
    int lines = 0;
    *make = (RenpyMake){.text = {args->text, args->length}, .step = step, .end = "\n", .out = &args->text_out->line};
    make_head(make, &mark, &open);
    mmgr_line_put(make->out, mark ? RENPY_MARK : "");
    while ((make->answer == REDDO2D_READ) && (make->at < make->text.length))
    {
        const StatementLine line = statement_line(make->text.text, make->text.length, make->at);
        make->at = line.next;
        make->number += 1u;
        // the line end goes before the next line, and thus the last one can have none
        if (!((line.length != 0u) && statement_begins(line, RENPY_END)))
        {
            mmgr_line_put(make->out, lines ? make->end : "");
            lines = 1;
        }
        (void)make_line(make, line);
    }
    mmgr_line_put(make->out, (lines && !open) ? make->end : "");
    make_refused(make, (make->depth == 0u) ? REDDO2D_READ : REDDO2D_BLOCK);
    answer = make->answer;
    *args->line_out = (answer != REDDO2D_READ) ? make->number : 0u;
    answer = ((answer == REDDO2D_READ) && !mmgr_line_ok(make->out)) ? REDDO2D_TOO_LARGE : answer;
    g_platform_guard->buf_release(make, args->owner);
    return answer;
}

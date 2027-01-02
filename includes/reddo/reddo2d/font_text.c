// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// font_text.c: a bitmap font as a font text and back (font_text.h), with the text form of a `.fnt` file.
//
// A line of that form is a tag with its attributes, `char id=32   x=155  letter="a"`. Its statement has the same words
// with the same blanks, and a blank for each `=`. A value has quotes in the text where it has them in the file.
//
// A value with no quotes in the file can be empty or have blanks in it. The text needs quotes there, and the statement
// `bare <tag> <key>` then tells that the file has none. A line of another form is a statement `line` with its bytes
#include "font_text_internal.h"

#include "text/messages/messages.h"

#define FONT_BLANKS " \t\r"
// the attributes of a line at most, and the attributes of a file at most that have `bare`
#define FONT_PAIRS ((REDDO2D_WORDS - 1u) / 2u)
#define FONT_BARES 32u

// An attribute of a line: the blanks before it, its key and its value, and 1 for a value with quotes
typedef struct
{
    StatementWord blanks;
    StatementWord key;
    StatementWord value;
    int quoted;
} FontPair;

// A line of a file: its bytes with no line end, the blanks before its tag, its tag, its attributes, and the blanks
// after them. `odd` is 1 for a line of another form, whose bytes are in `whole`
typedef struct
{
    StatementWord whole;
    StatementWord lead;
    StatementWord tag;
    StatementWord tail;
    FontPair pairs[FONT_PAIRS];
    unsigned int count;
    int odd;
} FontLine;

// the attributes that have `bare`, each with its tag
typedef struct
{
    StatementWord tag[FONT_BARES];
    StatementWord key[FONT_BARES];
    unsigned int count;
} FontBares;

static int font_same(StatementWord one, StatementWord other)
{
    return (one.length == other.length) &&
           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = one.text, .other = other.text, .bytes = one.length) == 0);
}

// the bytes of `text` from `at` on that are of `set`, or with `other` those that are not
static unsigned int font_span(StatementWord text, unsigned int at, const char *set, int other)
{
    const embed_word left = text.length - at;
    // the span lies inside the text, whose length is an unsigned int
    return (unsigned int)(other ? EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text.text + at, .cap = left,
                                             .other = set)
                                : EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = text.text + at, .cap = left,
                                             .other = set));
}

static void font_word_put(VerbaLinea *out, StatementWord word)
{
    (void)mmgr_line_put_n(out, word.text, word.length);
}

void font_entities_put(VerbaLinea *out, StatementWord value)
{
    unsigned int at = 0u;
    while (at < value.length)
    {
        const unsigned int plain = font_span(value, at, "\"&", 1);
        (void)mmgr_line_put_n(out, value.text + at, plain);
        at += plain;
        mmgr_line_put(out, (at < value.length) ? ((value.text[at] == '&') ? "&amp;" : "&quot;") : "");
        at += (at < value.length) ? 1u : 0u;
    }
}

void font_plain_put(VerbaLinea *out, StatementWord value)
{
    unsigned int at = 0u;
    while (at < value.length)
    {
        const unsigned int plain = font_span(value, at, "&", 1);
        (void)mmgr_line_put_n(out, value.text + at, plain);
        at += plain;
        if (at < value.length)
        {
            const embed_word left = value.length - at;
            const int quote = (left >= 6u) && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = value.text + at,
                                                          .other = "&quot;", .bytes = 6u) == 0);
            const int mark = (left >= 5u) && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = value.text + at,
                                                         .other = "&amp;", .bytes = 5u) == 0);
            mmgr_line_ch(out, quote ? '"' : '&');
            at += quote ? 6u : (mark ? 5u : 1u);
        }
    }
}

// The value with quotes of `text` whose first quote is at `at`, into `pair`. The answer is the place after its last
// quote, or 0 for none. A quote inside the value has no blank after it, as in `letter="""`
static unsigned int font_quoted_read(StatementWord text, unsigned int at, FontPair *pair)
{
    unsigned int close = at + 1u;
    int found = 0;
    // each step is a quote, and a span jumps to the next one
    while (!found && (close < text.length))
    {
        close += font_span(text, close, "\"", 1);
        found =
            (close < text.length) && (((close + 1u) == text.length) || (font_span(text, close + 1u, " \t", 0) != 0u));
        close += found ? 0u : 1u;
    }
    pair->value = (StatementWord){text.text + at + 1u, found ? (close - at - 1u) : 0u};
    pair->quoted = 1;
    return found ? (close + 1u) : 0u;
}

// The value with no quotes of `text` at `at`, into `pair`. It ends at the blanks before the next `<key>=`, or at the
// end of the text. The answer is the place after it
static unsigned int font_bare_read(StatementWord text, unsigned int at, FontPair *pair)
{
    const char *const from = text.text + at;
    const unsigned int sign = font_span(text, at, "=", 1);
    const char *const space = EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = from, .cap = sign, .byte = ' ');
    const char *const tab = EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = from, .cap = sign, .byte = '\t');
    const char *const blank = ((space == EMBED_NULL) || ((tab != EMBED_NULL) && (tab > space))) ? tab : space;
    // a value with a sign of its own and no blank goes to the end of the text
    const int key = ((at + sign) < text.length) && (blank != EMBED_NULL);
    const embed_word room = key ? (embed_word)(blank - from) : (embed_word)(text.length - at);
    const embed_word tail = EMBED_CALL(cellul.span_last, CatenaFinitaCfg, .src = from, .cap = room, .other = " \t");
    // the value lies inside the text, whose length is an unsigned int
    pair->value = (StatementWord){from, (unsigned int)(room - tail)};
    pair->quoted = 0;
    return at + pair->value.length;
}

// whether the tag `tag` is a word that a font text has for itself, or the begin of a comment
static int font_tag_own(StatementWord tag)
{
    return (tag.length == 0u) || (tag.text[0] == ';') || (tag.text[0] == '"') ||
           statement_word_is(tag, FONT_TEXT_ROOT) || statement_word_is(tag, FONT_TEXT_BARE) ||
           statement_word_is(tag, FONT_TEXT_LINE);
}

// the line `whole` of a file into `line`
static void font_line_read(StatementWord whole, FontLine *line)
{
    const unsigned int lead = font_span(whole, 0u, FONT_BLANKS, 0);
    const embed_word back = (lead == whole.length)
                                ? 0u
                                : EMBED_CALL(cellul.span_last, CatenaFinitaCfg, .src = whole.text + lead,
                                             .cap = whole.length - lead, .other = FONT_BLANKS);
    // the blanks lie inside the line
    const unsigned int tail = (unsigned int)back;
    const StatementWord body = {whole.text, whole.length - tail};
    unsigned int at = lead + font_span(body, lead, FONT_BLANKS "=", 1);
    line->whole = whole;
    line->lead = (StatementWord){whole.text, lead};
    line->tag = (StatementWord){whole.text + lead, at - lead};
    line->tail = (StatementWord){whole.text + body.length, tail};
    line->count = 0u;
    line->odd = (lead != whole.length) && font_tag_own(line->tag);
    while (!line->odd && (at < body.length))
    {
        FontPair *const pair = &line->pairs[line->count];
        const unsigned int blanks = font_span(body, at, " \t", 0);
        const unsigned int key = font_span(body, at + blanks, FONT_BLANKS "=\"", 1);
        const unsigned int sign = at + blanks + key;
        line->odd = (blanks == 0u) || (key == 0u) || (sign >= body.length) || (body.text[sign] != '=');
        if (!line->odd)
        {
            pair->blanks = (StatementWord){body.text + at, blanks};
            pair->key = (StatementWord){body.text + at + blanks, key};
            const int quoted = ((sign + 1u) < body.length) && (body.text[sign + 1u] == '"');
            at = quoted ? font_quoted_read(body, sign + 1u, pair) : font_bare_read(body, sign + 1u, pair);
            line->count += 1u;
            line->odd = (at == 0u) || ((line->count == FONT_PAIRS) && (at < body.length));
        }
    }
}

// whether the attribute `key` of the tag `tag` has `bare`
static int font_bare_is(const FontBares *bares, StatementWord tag, StatementWord key)
{
    int is = 0;
    for (unsigned int at = 0u; !is && (at < bares->count); at += 1u)
    {
        is = font_same(bares->key[at], key) && font_same(bares->tag[at], tag);
    }
    return is;
}

// whether the text needs quotes for the value `value`
static int font_quotes_needed(StatementWord value)
{
    return (value.length == 0u) || (font_span(value, 0u, " \t", 1) != value.length);
}

// The attributes of the file of `args` whose value has no quotes and needs them in the text, into `bares`. Each goes
// onto the text as a statement `bare`. The lines end with `end`
static void font_bares_put(const Reddo2dFontTextCfg *args, FontBares *bares, FontLine *line, const char *end)
{
    VerbaLinea *const out = &args->text_out->line;
    unsigned int at = 0u;
    bares->count = 0u;
    while (at < args->length)
    {
        const unsigned int length = font_span((StatementWord){args->text, args->length}, at, "\n", 1);
        font_line_read((StatementWord){args->text + at, length}, line);
        for (unsigned int pair = 0u; !line->odd && (pair < line->count); pair += 1u)
        {
            const FontPair *const own = &line->pairs[pair];
            if (!own->quoted && font_quotes_needed(own->value) && (bares->count < FONT_BARES) &&
                !font_bare_is(bares, line->tag, own->key))
            {
                bares->tag[bares->count] = line->tag;
                bares->key[bares->count] = own->key;
                bares->count += 1u;
                mmgr_line_put(out, FONT_TEXT_BARE " ");
                font_word_put(out, line->tag);
                mmgr_line_ch(out, ' ');
                font_word_put(out, own->key);
                mmgr_line_put(out, end);
            }
        }
        at += length + 1u;
    }
}

// a note on the word `word` of the line `number` of the file
static void font_noted(const Reddo2dFontTextCfg *args, unsigned int number, const char *text, StatementWord word)
{
    if (args->notes_out == EMBED_NULL)
    {
        return;
    }
    VerbaLinea *const notes = &args->notes_out->line;
    mmgr_line_decimal(notes, number, 1u);
    mmgr_line_put(notes, ": ");
    command_line_message_put(&(MessageCfg){.id = text,
                                           .out = notes,
                                           .names = (const char *const[]){"name"},
                                           .values = (const char *const[]){word.text},
                                           .sizes = (const unsigned long long[]){word.length},
                                           .count = 1u});
    mmgr_line_ch(notes, '\n');
}

// The line `line` of the file, its `number`, as a statement onto the text. A line where the quotes of a value do not
// agree with its `bare` goes as its bytes. The answer is 1 for a line of the tag `info`, `common` or `char`
static int font_statement_put(const Reddo2dFontTextCfg *args, const Reddo2dRules *rules, const FontBares *bares,
                              const FontLine *line, unsigned int number)
{
    VerbaLinea *const out = &args->text_out->line;
    int odd = line->odd;
    for (unsigned int at = 0u; !odd && (at < line->count); at += 1u)
    {
        const FontPair *const pair = &line->pairs[at];
        const int bare = font_bare_is(bares, line->tag, pair->key);
        odd = bare ? pair->quoted : (!pair->quoted && font_quotes_needed(pair->value));
    }
    if (odd)
    {
        const unsigned int back =
            ((line->whole.length != 0u) && (line->whole.text[line->whole.length - 1u] == '\r')) ? 1u : 0u;
        // a line of a comment of the program that made the font needs no note
        if ((line->tag.length == 0u) || (line->tag.text[0] != '#'))
        {
            font_noted(args, number, "reddo2d.note.line-no-tag", (StatementWord){"", 0u});
        }
        mmgr_line_put(out, FONT_TEXT_LINE " \"");
        font_entities_put(out, (StatementWord){line->whole.text, line->whole.length - back});
        mmgr_line_put(out, (back != 0u) ? "\"\r" : "\"");
        return 0;
    }
    const Reddo2dRuleRecord *const record = map_text_record(rules, line->tag, 1);
    font_word_put(out, line->lead);
    font_word_put(out, line->tag);
    if ((record == EMBED_NULL) && (line->tag.length != 0u))
    {
        font_noted(args, number, "reddo2d.note.unknown-tag", line->tag);
    }
    for (unsigned int at = 0u; at < line->count; at += 1u)
    {
        const FontPair *const pair = &line->pairs[at];
        const int quoted = pair->quoted || font_quotes_needed(pair->value);
        if ((record != EMBED_NULL) && (map_text_row(rules, record, pair->key, 1) == EMBED_NULL))
        {
            font_noted(args, number, "reddo2d.note.unknown-attribute", pair->key);
        }
        font_word_put(out, pair->blanks);
        font_word_put(out, pair->key);
        mmgr_line_put(out, quoted ? " \"" : " ");
        font_entities_put(out, pair->value);
        mmgr_line_put(out, quoted ? "\"" : "");
    }
    font_word_put(out, line->tail);
    return statement_word_is(line->tag, "info") || statement_word_is(line->tag, "common") ||
           statement_word_is(line->tag, "char");
}

// The text file of `args` as a font text. The answer is REDDO2D_READ, or a refusal
static unsigned int font_lines_import(const Reddo2dFontTextCfg *args, const Reddo2dRules *rules)
{
    VerbaLinea *const out = &args->text_out->line;
    const StatementWord file = {args->text, args->length};
    FontLine line;
    FontBares bares;
    const unsigned int first = font_span(file, 0u, "\n", 1);
    const char *const end = ((first != 0u) && (args->text[first - 1u] == '\r')) ? "\r\n" : "\n";
    int is = 0;
    unsigned int number = 0u;
    unsigned int at = 0u;
    mmgr_line_put(out, FONT_TEXT_ROOT " " FONT_TEXT_LINES);
    mmgr_line_put(out, end);
    font_bares_put(args, &bares, &line, end);
    while (at < args->length)
    {
        const unsigned int length = font_span(file, at, "\n", 1);
        number += 1u;
        const embed_word before = statement_put_bytes(out);
        font_line_read((StatementWord){args->text + at, length}, &line);
        is = font_statement_put(args, rules, &bares, &line, number) || is;
        if ((statement_put_bytes(out) - before) >= REDDO2D_STATEMENT)
        {
            *args->line_out = number;
            return REDDO2D_TEXT_LONG;
        }
        at += length;
        mmgr_line_put(out, (at < args->length) ? "\n" : "");
        at += 1u;
    }
    return is ? REDDO2D_READ : REDDO2D_UNKNOWN;
}

// The statement of the `count` words `words` on the line `whole` of the text as its line of a file. The answer is
// REDDO2D_READ, or REDDO2D_WORD_COUNT
static unsigned int font_line_put(const Reddo2dFontTextCfg *args, const FontBares *bares, StatementWord whole,
                                  const StatementWord *words, unsigned int count)
{
    VerbaLinea *const out = &args->text_out->line;
    const char *const end = whole.text + whole.length;
    if (statement_word_is(words[0], FONT_TEXT_LINE))
    {
        const char *const past = statement_word_end(end, words[(count == 2u) ? 1u : 0u]);
        font_plain_put(out, (count == 2u) ? words[1] : (StatementWord){"", 0u});
        (void)mmgr_line_put_n(out, past, (embed_word)(end - past));
        return (count == 2u) ? REDDO2D_READ : REDDO2D_WORD_COUNT;
    }
    const char *past = statement_word_end(end, words[0]);
    (void)mmgr_line_put_n(out, whole.text, (embed_word)(past - whole.text));
    for (unsigned int at = 1u; (at + 1u) < count; at += 2u)
    {
        const char *const key = statement_word_from(whole.text, words[at]);
        const int quoted = (words[at + 1u].text[-1] == '"') && !font_bare_is(bares, words[0], words[at]);
        (void)mmgr_line_put_n(out, past, (embed_word)(key - past));
        font_word_put(out, words[at]);
        mmgr_line_put(out, quoted ? "=\"" : "=");
        font_plain_put(out, words[at + 1u]);
        mmgr_line_put(out, quoted ? "\"" : "");
        past = statement_word_end(end, words[at + 1u]);
    }
    (void)mmgr_line_put_n(out, past, (embed_word)(end - past));
    return ((count % 2u) == 1u) ? REDDO2D_READ : REDDO2D_WORD_COUNT;
}

// The font text of `args` as a text file. The answer is REDDO2D_READ, or a refusal
static unsigned int font_lines_export(const Reddo2dFontTextCfg *args)
{
    const StatementWord text = {args->text, args->length};
    StatementWord words[REDDO2D_WORDS];
    FontBares bares = {.count = 0u};
    unsigned int answer = REDDO2D_READ;
    unsigned int number = 0u;
    unsigned int at = 0u;
    int headed = 0;
    while ((answer == REDDO2D_READ) && (at < args->length))
    {
        unsigned int count = 0u;
        const StatementWord whole = {args->text + at, font_span(text, at, "\n", 1)};
        const int ended = (at + whole.length) < args->length;
        at += whole.length + 1u;
        number += 1u;
        answer = statement_words_split(whole.text, whole.length, words, &count);
        const int comment = (count != 0u) && (words[0].text[0] == ';');
        const int bare = (count != 0u) && statement_word_is(words[0], FONT_TEXT_BARE);
        if ((answer != REDDO2D_READ) || comment || !headed)
        {
            // the first statement is the root, which the caller read
            headed = headed || ((count != 0u) && !comment);
        }
        else if (bare)
        {
            answer =
                (count != 3u) ? REDDO2D_WORD_COUNT : ((bares.count == FONT_BARES) ? REDDO2D_TABLE_FULL : REDDO2D_READ);
            if (answer == REDDO2D_READ)
            {
                bares.tag[bares.count] = words[1];
                bares.key[bares.count] = words[2];
                bares.count += 1u;
            }
        }
        else
        {
            if (count == 0u)
            {
                font_word_put(&args->text_out->line, whole);
            }
            else
            {
                answer = font_line_put(args, &bares, whole, words, count);
            }
            mmgr_line_put(&args->text_out->line, ended ? "\n" : "");
        }
    }
    *args->line_out = (answer != REDDO2D_READ) ? number : 0u;
    return answer;
}

// The first statement of the text of `args` into `words` with its count, and its line into `number`
static void font_root_read(const Reddo2dFontTextCfg *args, StatementWord *words, unsigned int *count,
                           unsigned int *number)
{
    unsigned int at = 0u;
    *count = 0u;
    *number = 0u;
    while ((at < args->length) && (*count == 0u))
    {
        const StatementLine line = statement_line(args->text, args->length, at);
        const unsigned int answer = statement_words_split(line.text, line.length, words, count);
        *count = ((answer != REDDO2D_READ) || ((*count != 0u) && (words[0].text[0] == ';'))) ? 0u : *count;
        *number += 1u;
        at = (answer == REDDO2D_READ) ? line.next : args->length;
    }
}

// The form of the file of `args`: 0 for a text, 1 for a binary and 2 for an XML file
static unsigned int font_form(const Reddo2dFontTextCfg *args)
{
    static const char s_utf8[] = "\xef\xbb\xbf";
    const StatementWord file = {args->text, args->length};
    const int marked = (args->length > 3u) &&
                       (EMBED_CALL(memor.cmp, MemoriaCfg, .src = args->text, .other = s_utf8, .bytes = 3u) == 0);
    const unsigned int from = marked ? 3u : 0u;
    const unsigned int at = from + font_span(file, from, FONT_BLANKS "\n", 0);
    const int binary = (args->length > 3u) && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = args->text,
                                                          .other = FONT_BINARY_MARK, .bytes = 3u) == 0);
    return binary ? 1u : (((at < args->length) && (args->text[at] == '<')) ? 2u : 0u);
}

static Reddo2dMapTextCfg font_xml(const Reddo2dFontTextCfg *args)
{
    return (Reddo2dMapTextCfg){.text = args->text,
                               .length = args->length,
                               .program = REDDO2D_MAP_TEXT_BMFONT,
                               .keeps = args->keeps,
                               .text_out = args->text_out,
                               .notes_out = args->notes_out,
                               .owner = args->owner,
                               .line_out = args->line_out};
}

// A note where the export of the text of `args` from the byte `from` on does not give each byte of the file. The answer
// is REDDO2D_READ, or REDDO2D_NO_CELL
static unsigned int font_trip_noted(const Reddo2dFontTextCfg *args, unsigned long long from)
{
    PlatformText again;
    unsigned int line = 0u;
    const char *const text = platform_text_bytes(args->text_out);
    if (text == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    platform_text_begun(&again, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    // the text is below REDDO2D_FILE_BYTES, its bound
    const unsigned int answer = EMBED_CALL(reddo2d_font_text_exported, Reddo2dFontTextCfg, .text = text + from,
                                           .length = (unsigned int)(platform_text_size(args->text_out) - from),
                                           .text_out = &again, .owner = args->owner, .line_out = &line);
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

unsigned int reddo2d_font_text_imported(const Reddo2dFontTextCfg *args)
{
    const unsigned long long from = platform_text_size(args->text_out);
    const unsigned int form = font_form(args);
    Reddo2dRules rules;
    void *cell = EMBED_NULL;
    *args->line_out = 0u;
    if (form == 2u)
    {
        const Reddo2dMapTextCfg xml = font_xml(args);
        return reddo2d_map_text.imported(&xml);
    }
    unsigned int answer = map_text_rules(REDDO2D_MAP_TEXT_BMFONT, EMBED_NULL, &rules, &cell, args->owner);
    if (answer == REDDO2D_READ)
    {
        answer = (form == 1u) ? font_binary_import(args, &rules) : font_lines_import(args, &rules);
        answer = ((answer == REDDO2D_READ) && !mmgr_line_ok(&args->text_out->line)) ? REDDO2D_TOO_LARGE : answer;
        answer = (answer == REDDO2D_READ) ? font_trip_noted(args, from) : answer;
    }
    if (cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(cell, args->owner);
    }
    return answer;
}

unsigned int reddo2d_font_text_exported(const Reddo2dFontTextCfg *args)
{
    StatementWord words[REDDO2D_WORDS];
    unsigned int count = 0u;
    unsigned int number = 0u;
    font_root_read(args, words, &count, &number);
    *args->line_out = number;
    if ((count == 0u) || !statement_word_is(words[0], FONT_TEXT_ROOT))
    {
        return REDDO2D_NO_HEAD;
    }
    const int binary = (count == 2u) && statement_word_is(words[1], FONT_TEXT_BINARY);
    if (!binary && !((count == 2u) && statement_word_is(words[1], FONT_TEXT_LINES)))
    {
        const Reddo2dMapTextCfg xml = font_xml(args);
        return reddo2d_map_text.exported(&xml);
    }
    Reddo2dRules rules;
    void *cell = EMBED_NULL;
    unsigned int answer = map_text_rules(REDDO2D_MAP_TEXT_BMFONT, EMBED_NULL, &rules, &cell, args->owner);
    if (answer == REDDO2D_READ)
    {
        answer = binary ? font_binary_export(args, &rules) : font_lines_export(args);
        answer = ((answer == REDDO2D_READ) && !mmgr_line_ok(&args->text_out->line)) ? REDDO2D_TOO_LARGE : answer;
    }
    if (cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(cell, args->owner);
    }
    return answer;
}

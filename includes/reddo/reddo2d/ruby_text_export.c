// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// ruby_text_export.c: a text of reddo as a file of the Marshal format of Ruby (ruby_text.h). The export goes through
// the text once and writes as it goes.
//
// The file has the count of the items before them. Thus the export counts the statements of a body before it writes
// that body. A name goes into the table of the names at its first place, and it is a number after that
#include "codecs/base64/base64.h"
#include "codecs/deflate/deflate.h"
#include "ruby_text_internal.h"

// the bytes of a file that one word gives at most, and the shortest text of a label
#define MAKE_ROW 4096u
#define MAKE_LABEL 8u

// An export on its way: the text, the place of the next statement and its line, and the words of the last one. `body`
// is 1 where it begins one. Then come the names so far, the number of the object of each label, and the count of the
// objects. `bare` is 1 where a plain string has no encoding
typedef struct
{
    StatementWord text;
    unsigned int at;
    unsigned int number;
    unsigned int count;
    unsigned int answer;
    int body;
    int bare;
    const CellOwner *owner;
    VerbaLinea *out;
    StatementWord *symbols;
    unsigned int symbols_count;
    unsigned int *labels;
    unsigned int labels_room;
    unsigned int objects;
    StatementWord words[REDDO2D_WORDS];
} RubyMake;

static void make_refused(RubyMake *make, unsigned int answer)
{
    make->answer = (make->answer == REDDO2D_READ) ? answer : make->answer;
}

static int make_quoted(const RubyMake *make, unsigned int at)
{
    return (at < make->count) && (at != 0u) && (make->words[at].text[-1] == '"');
}

// whether the word at `at` is `word` with no quotes
static int make_is(const RubyMake *make, unsigned int at, const char *word)
{
    return (at < make->count) && !make_quoted(make, at) && statement_word_is(make->words[at], word);
}

// whether the first word of the statement has quotes, as the name of a member can
static int make_first_quoted(const RubyMake *make)
{
    return (make->count != 0u) && (make->words[0].text > make->text.text) && (make->words[0].text[-1] == '"');
}

static int make_begins(const RubyMake *make, const char *word)
{
    return (make->count != 0u) && !make_first_quoted(make) && statement_word_is(make->words[0], word);
}

// The next statement of the text into `make`. A line with no word and a comment go by. The answer is 1, or 0 at the end
// of the text and after a refusal
static int make_next(RubyMake *make)
{
    make->count = 0u;
    make->body = 0;
    while ((make->answer == REDDO2D_READ) && (make->count == 0u) && (make->at < make->text.length))
    {
        const StatementLine line = statement_line(make->text.text, make->text.length, make->at);
        make->at = line.next;
        make->number += 1u;
        make_refused(make, statement_words_split(line.text, line.length, make->words, &make->count));
        make->count = ((make->count != 0u) && (line.text[0] == ';')) ? 0u : make->count;
    }
    const int is = (make->answer == REDDO2D_READ) && (make->count != 0u);
    make->body = is && (make->count > 1u) && make_is(make, make->count - 1u, RUBY_BODY);
    make->count -= make->body ? 1u : 0u;
    return is;
}

// the next statement of a body: 1, or 0 at its `end`. A text with no `end` is a refusal
static int make_inside(RubyMake *make)
{
    const int more = make_next(make);
    make_refused(make, more ? REDDO2D_READ : REDDO2D_BLOCK);
    return more && !make_begins(make, RUBY_END);
}

// The statements of the body that begins at the place of `make`, up to its `end`. The one that begins with `apart` does
// not count, EMBED_NULL for none, and `has` is then 1. The look reads the ends of a line alone, and it moves nothing
static unsigned int make_counted(const RubyMake *make, const char *apart, int *has)
{
    unsigned int at = make->at;
    unsigned int depth = 0u;
    unsigned int count = 0u;
    int open = 1;
    *has = 0;
    while (open && (at < make->text.length))
    {
        const StatementLine line = statement_line(make->text.text, make->text.length, at);
        at = line.next;
        if ((line.length == 0u) || (line.text[0] == ';'))
        {
            continue;
        }
        const int body = (line.length > 1u) && (line.text[line.length - 1u] == ':') &&
                         ((line.text[line.length - 2u] == ' ') || (line.text[line.length - 2u] == '\t'));
        const int end = statement_begins(line, RUBY_END);
        const int is = (apart != EMBED_NULL) && (depth == 0u) && !end && statement_begins(line, apart);
        *has = *has || is;
        count += ((depth == 0u) && !end && !is) ? 1u : 0u;
        open = !end || (depth != 0u);
        depth = end ? (depth - ((depth != 0u) ? 1u : 0u)) : (depth + (body ? 1u : 0u));
    }
    return count;
}

// ---- the parts of a file ----

static void make_byte(const RubyMake *make, char byte)
{
    mmgr_line_ch(make->out, byte);
}

// The number `number` in the least bytes: itself, 5 away from 0, or the count of its bytes and then those
static void make_long(const RubyMake *make, int number)
{
    if ((number == 0) || ((number > -124) && (number < 123)))
    {
        // the sum is inside a byte
        make_byte(make, (char)((number == 0) ? 0 : ((number > 0) ? (number + 5) : (number - 5))));
        return;
    }
    // the cast keeps the 32 bits
    unsigned int left = (unsigned int)number;
    const unsigned int done = (number < 0) ? 0xffffffffu : 0u;
    char bytes[4];
    unsigned int count = 0u;
    while ((count < 4u) && (left != done))
    {
        // the lowest byte alone
        bytes[count] = (char)(left & 0xffu);
        left = (left >> 8u) | (done & 0xff000000u);
        count += 1u;
    }
    make_byte(make, (char)((number > 0) ? (int)count : -(int)count));
    (void)mmgr_line_put_n(make->out, bytes, count);
}

// the bytes `bytes` with their count before them
static void make_bytes(const RubyMake *make, const char *bytes, embed_word size)
{
    // a part of a file is below REDDO2D_FILE_BYTES
    make_long(make, (int)size);
    (void)mmgr_line_put_n(make->out, bytes, size);
}

// The plain text of the word `word` of a statement onto `out`, with the byte of each entity
static void make_plain_put(VerbaLinea *out, StatementWord word)
{
    static const char *const s_entities[] = {"&quot;", "&amp;", "&#10;", "&#13;"};
    static const char *const s_bytes[] = {"\"", "&", "\n", "\r"};
    unsigned int at = 0u;
    while (at < word.length)
    {
        // the span lies inside the word
        const unsigned int plain = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = word.text + at,
                                                            .cap = word.length - at, .other = "&");
        (void)mmgr_line_put_n(out, word.text + at, plain);
        at += plain;
        unsigned int length = (at < word.length) ? 1u : 0u;
        const char *bytes = (length != 0u) ? "&" : "";
        for (unsigned int entity = 0u; (length == 1u) && (entity < 4u); entity += 1u)
        {
            const unsigned int own = (entity == 0u) ? 6u : 5u;
            const int is = (own <= (word.length - at)) && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = word.text + at,
                                                                      .other = s_entities[entity], .bytes = own) == 0);
            length = is ? own : length;
            bytes = is ? s_bytes[entity] : bytes;
        }
        mmgr_line_put(out, bytes);
        at += length;
    }
}

// the bytes that the word `word` gives with no entity, with their count before them
static void make_word_bytes(const RubyMake *make, StatementWord word)
{
    unsigned int size = 0u;
    unsigned int at = 0u;
    while (at < word.length)
    {
        // the span lies inside the word
        const unsigned int plain = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = word.text + at,
                                                            .cap = word.length - at, .other = "&");
        size += plain;
        at += plain;
        if (at < word.length)
        {
            char byte[2];
            unsigned int length = 1u;
            for (unsigned int own = 6u; (own > 4u) && (length == 1u); own -= 1u)
            {
                VerbaLinea line = mmgr_line_over(byte, EMBED_SIZEOF(byte));
                if (own <= (word.length - at))
                {
                    make_plain_put(&line, (StatementWord){word.text + at, own});
                }
                length = ((own <= (word.length - at)) && (mmgr_line_finish(&line) == 1u)) ? own : length;
            }
            size += 1u;
            at += length;
        }
    }
    // a word is below REDDO2D_STATEMENT
    make_long(make, (int)size);
    make_plain_put(make->out, word);
}

// The name `word` of a class or a member. `own` is 1 for a plain name of a member, which has `@` before it in the file.
// The first place of a name has its bytes, and each other one has its number
static void make_symbol(RubyMake *make, StatementWord word, int own)
{
    unsigned int found = REDDO2D_NONE;
    // a name in quotes with that sign is the same one as the plain name after it
    const unsigned int sign = (!own && (word.length > 1u) && (word.text[0] == '@')) ? 1u : 0u;
    const StatementWord plain = {word.text + sign, word.length - sign};
    // a name of the table with the sign has its length with the highest bit
    const unsigned int length = plain.length | ((own || (sign != 0u)) ? 0x80000000u : 0u);
    for (unsigned int at = 0u; (found == REDDO2D_NONE) && (at < make->symbols_count); at += 1u)
    {
        const StatementWord *const each = &make->symbols[at];
        found = ((each->length == length) && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = each->text, .other = plain.text,
                                                         .bytes = plain.length) == 0))
                    ? at
                    : found;
    }
    if (found != REDDO2D_NONE)
    {
        make_byte(make, ';');
        // the table is far below 2^31
        make_long(make, (int)found);
        return;
    }
    if (make->symbols_count >= RUBY_SYMBOLS)
    {
        make_refused(make, REDDO2D_TABLE_FULL);
        return;
    }
    make->symbols[make->symbols_count] = (StatementWord){plain.text, length};
    make->symbols_count += 1u;
    make_byte(make, ':');
    if (own)
    {
        // a word is below REDDO2D_STATEMENT, and a plain name has no entity
        make_long(make, (int)word.length + 1);
        make_byte(make, '@');
        (void)mmgr_line_put_n(make->out, word.text, word.length);
        return;
    }
    make_word_bytes(make, word);
}

// the word at `at` as the name of a class
static void make_class(RubyMake *make, unsigned int at)
{
    if (at >= make->count)
    {
        make_refused(make, REDDO2D_WORD_COUNT);
        return;
    }
    make_symbol(make, make->words[at], 0);
}

// the word at `at` as the name of a member
static void make_member(RubyMake *make, unsigned int at)
{
    const int quoted = (at == 0u) ? make_first_quoted(make) : make_quoted(make, at);
    make_symbol(make, make->words[at], !quoted);
}

// the word at `at` as a whole number from `least` to `most`
static int make_whole(RubyMake *make, unsigned int at, double least, double most)
{
    double number = 0.0;
    const unsigned int read =
        ((at < make->count) && !make_quoted(make, at)) ? statement_number(make->words[at], &number) : REDDO2D_NUMBER;
    const int fits = (read == REDDO2D_READ) && (number >= least) && (number <= most);
    // the comparison comes first, and thus the cast holds the number
    const int whole = fits ? (int)number : 0;
    const unsigned int other = ((double)whole != number) ? REDDO2D_RANGE : REDDO2D_READ;
    make_refused(make, (read != REDDO2D_READ) ? read : (fits ? other : REDDO2D_RANGE));
    return whole;
}

// The hex digits `word` as bytes onto `out`. An odd count or another byte is a refusal
static void make_hex(RubyMake *make, StatementWord word, VerbaLinea *out)
{
    static const char s_digits[] = "0123456789abcdef";
    unsigned int byte = 0u;
    make_refused(make, ((word.length % 2u) == 0u) ? REDDO2D_READ : REDDO2D_NUMBER);
    // each byte is a step: it is one digit of a number
    for (unsigned int at = 0u; (make->answer == REDDO2D_READ) && (at < word.length); at += 1u)
    {
        const char *const digit =
            EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = s_digits, .cap = 16u, .byte = (embed_u8)word.text[at]);
        make_refused(make, (digit != EMBED_NULL) ? REDDO2D_READ : REDDO2D_NUMBER);
        byte = (byte * 16u) + ((digit != EMBED_NULL) ? (unsigned int)(digit - s_digits) : 0u);
        if ((at % 2u) == 1u)
        {
            // the lowest byte alone
            mmgr_line_ch(out, (char)(byte & 0xffu));
            byte = 0u;
        }
    }
}

// The word at `at` as a float: its digits, and after a colon the hex of the bytes that Ruby 1.8 puts after them
static void make_float(RubyMake *make, unsigned int at)
{
    if (!make_quoted(make, at))
    {
        make_refused(make, REDDO2D_WORD_COUNT);
        return;
    }
    const StatementWord word = make->words[at];
    // the span lies inside the word
    const unsigned int digits =
        (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = word.text, .cap = word.length, .other = ":");
    const int more = digits < word.length;
    const unsigned int hex = more ? (word.length - digits - 1u) : 0u;
    make->objects += 1u;
    make_byte(make, 'f');
    // a word is below REDDO2D_STATEMENT
    make_long(make, (int)(digits + (more ? 1u : 0u) + (hex / 2u)));
    (void)mmgr_line_put_n(make->out, word.text, digits);
    if (more)
    {
        make_byte(make, '\0');
        make_hex(make, (StatementWord){word.text + digits + 1u, hex}, make->out);
    }
}

// the end of a string with the encoding UTF-8: one member, `E` with true
static void make_encoded(RubyMake *make)
{
    make_long(make, 1);
    make_symbol(make, (StatementWord){"E", 1u}, 0);
    make_byte(make, 'T');
}

// Whether the string whose first word is at `at` has the encoding UTF-8. A word for it goes by
static int make_encoding(const RubyMake *make, unsigned int *at)
{
    const int utf8 = make_is(make, *at, RUBY_UTF8);
    const int bare = make_is(make, *at, RUBY_BARE);
    *at += (utf8 || bare) ? 1u : 0u;
    return utf8 || (!bare && !make->bare);
}

// The label of the words at `at`, if there is one, for the object that comes next
static void make_label(RubyMake *make, unsigned int *at)
{
    if (make_is(make, *at, RUBY_LABEL))
    {
        // the room of the labels is far below 2^31
        const int label = make_whole(make, *at + 1u, 1.0, (double)(make->labels_room - 1u));
        if (make->answer == REDDO2D_READ)
        {
            make->labels[label] = make->objects + 1u;
        }
        *at += 2u;
    }
}

// The place after the flat value at `at`, or 0 for words that are none. `depth` counts the lists round it
static unsigned int make_flat_end(const RubyMake *make, unsigned int at, unsigned int depth)
{
    unsigned int to = at + (make_is(make, at, RUBY_LABEL) ? 2u : 0u);
    double number = 0.0;
    if (to >= make->count)
    {
        return 0u;
    }
    if (make_is(make, to, RUBY_UTF8) || make_is(make, to, RUBY_BARE))
    {
        return make_quoted(make, to + 1u) ? (to + 2u) : 0u;
    }
    if (make_is(make, to, RUBY_SYMBOL) || make_is(make, to, RUBY_LINK) || make_is(make, to, RUBY_FLOAT))
    {
        return ((to + 1u) < make->count) ? (to + 2u) : 0u;
    }
    if (make_is(make, to, RUBY_OPEN))
    {
        to += 1u;
        while ((to != 0u) && (to < make->count) && !make_is(make, to, RUBY_CLOSE))
        {
            to = (depth < RUBY_DEPTH) ? make_flat_end(make, to, depth + 1u) : 0u;
        }
        return ((to != 0u) && (to < make->count)) ? (to + 1u) : 0u;
    }
    const int is = make_quoted(make, to) || make_is(make, to, RUBY_NIL) || make_is(make, to, RUBY_TRUE) ||
                   make_is(make, to, RUBY_FALSE) || (statement_number(make->words[to], &number) == REDDO2D_READ);
    return is ? (to + 1u) : 0u;
}

// The flat value at `at`, which make_flat_end knows
static void make_flat(RubyMake *make, unsigned int at)
{
    make_label(make, &at);
    if (make_quoted(make, at) || make_is(make, at, RUBY_UTF8) || make_is(make, at, RUBY_BARE))
    {
        const int utf8 = make_encoding(make, &at);
        make->objects += 1u;
        mmgr_line_put(make->out, utf8 ? "I\"" : "\"");
        make_word_bytes(make, make->words[at]);
        if (utf8)
        {
            make_encoded(make);
        }
        return;
    }
    if (make_is(make, at, RUBY_NIL) || make_is(make, at, RUBY_TRUE) || make_is(make, at, RUBY_FALSE))
    {
        make_byte(make, make_is(make, at, RUBY_NIL) ? '0' : (make_is(make, at, RUBY_TRUE) ? 'T' : 'F'));
    }
    else if (make_is(make, at, RUBY_SYMBOL))
    {
        make_class(make, at + 1u);
    }
    else if (make_is(make, at, RUBY_LINK))
    {
        const int label = make_whole(make, at + 1u, 1.0, (double)(make->labels_room - 1u));
        const unsigned int object = make->labels[label];
        make_refused(make, (object != 0u) ? REDDO2D_READ : REDDO2D_NAME_UNKNOWN);
        make_byte(make, '@');
        // an object has a byte of the file at least
        make_long(make, (int)((object != 0u) ? (object - 1u) : 0u));
    }
    else if (make_is(make, at, RUBY_FLOAT))
    {
        make_float(make, at + 1u);
    }
    else if (make_is(make, at, RUBY_OPEN))
    {
        unsigned int count = 0u;
        for (unsigned int to = at + 1u; !make_is(make, to, RUBY_CLOSE); to = make_flat_end(make, to, 0u))
        {
            count += 1u;
        }
        make->objects += 1u;
        make_byte(make, '[');
        // a statement has REDDO2D_WORDS words at most
        make_long(make, (int)count);
        for (unsigned int to = at + 1u; !make_is(make, to, RUBY_CLOSE); to = make_flat_end(make, to, 0u))
        {
            make_flat(make, to);
        }
    }
    else
    {
        const int number = make_whole(make, at, -2147483648.0, 2147483647.0);
        make_byte(make, 'i');
        make_long(make, number);
    }
}

// ---- the values with a body ----

static void make_value(RubyMake *make, unsigned int at, unsigned int depth);

// The rows of base64 of a body onto `bytes`
static void make_rows(RubyMake *make, PlatformText *bytes)
{
    unsigned char row[MAKE_ROW];
    while (make_inside(make))
    {
        for (unsigned int at = 0u; at < make->count; at += 1u)
        {
            // a char and an unsigned char have the same bytes
            const long long made =
                base64_decode(&(EngineBytesRequest){.in = (const unsigned char *)make->words[at].text,
                                                    .in_bytes = make->words[at].length,
                                                    .out = row,
                                                    .out_capacity = EMBED_SIZEOF(row)});
            make_refused(make, (made >= 0LL) ? REDDO2D_READ : REDDO2D_NUMBER);
            (void)mmgr_line_put_n(&bytes->line, (const char *)row, (made > 0LL) ? (embed_word)made : 0u);
        }
    }
}

// the lines of a text in a body onto `text`
static void make_lines(RubyMake *make, PlatformText *text, int crlf)
{
    while (make_inside(make))
    {
        const int line = make_begins(make, RUBY_LINE);
        if ((!line && !make_begins(make, RUBY_PART)) || (make->count != 2u) || !make_quoted(make, 1u))
        {
            make_refused(make, REDDO2D_UNKNOWN);
            return;
        }
        make_plain_put(&text->line, make->words[1]);
        mmgr_line_put(&text->line, line ? (crlf ? "\r\n" : "\n") : "");
    }
}

// the text `text` packed by zlib with the settings `recipe`, and its count before it
static void make_packed(RubyMake *make, const char *text, unsigned long long size, const DeflateZlibRecipe *recipe)
{
    // each setting takes less than this room, as a part that does not pack goes with 5 bytes for each 127 of it
    const unsigned long long room = size + (size >> 3u) + 64ULL;
    unsigned char *const cell = (unsigned char *)g_platform_guard->temporary_buf_alloc((embed_word)room, make->owner);
    // a char and an unsigned char have the same bytes
    const long long made = (cell != EMBED_NULL)
                               ? deflate_zlib_encode(&(DeflateZlibRequest){.in = (const unsigned char *)text,
                                                                           .in_bytes = size,
                                                                           .out = cell,
                                                                           .out_capacity = room,
                                                                           .recipe = *recipe})
                               : ENGINE_BYTES_ERROR;
    make_refused(make, (cell == EMBED_NULL) ? REDDO2D_NO_CELL : ((made >= 0LL) ? REDDO2D_READ : REDDO2D_RANGE));
    if (made >= 0LL)
    {
        // a count that is not an error is not negative
        make_bytes(make, (const char *)cell, (embed_word)made);
    }
    if (cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(cell, make->owner);
    }
}

// The string with a body whose word is at `at`: `string`, `bytes` or `packed`
static void make_string(RubyMake *make, unsigned int at, int utf8)
{
    const int packed = make_is(make, at, RUBY_PACKED);
    const int rows = make_is(make, at, RUBY_BYTES);
    unsigned int values[RUBY_RECIPE] = {0u, 0u, 0u, 0u};
    for (unsigned int each = 0u; packed && (each < RUBY_RECIPE); each += 1u)
    {
        // the bounds keep the number positive
        values[each] = (unsigned int)make_whole(make, at + 1u + each, 0.0, 15.0);
    }
    const unsigned int last = at + 1u + (packed ? RUBY_RECIPE : 0u);
    const int crlf = !rows && make_is(make, last, RUBY_CRLF);
    if (!make->body || (make->count != (last + (crlf ? 1u : 0u))))
    {
        make_refused(make, REDDO2D_WORD_COUNT);
        return;
    }
    PlatformText text;
    platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(make->owner), PLATFORM_TIER_MOVABLE);
    if (rows)
    {
        make_rows(make, &text);
    }
    else
    {
        make_lines(make, &text, crlf);
    }
    const unsigned long long size = platform_text_size(&text);
    const char *const bytes = (size != 0ULL) ? platform_text_bytes(&text) : "";
    make_refused(make, (bytes != EMBED_NULL) ? REDDO2D_READ : REDDO2D_NO_CELL);
    if (make->answer == REDDO2D_READ)
    {
        const DeflateZlibRecipe recipe = {values[0], values[1], values[2], values[3]};
        make->objects += 1u;
        mmgr_line_put(make->out, utf8 ? "I\"" : "\"");
        if (packed)
        {
            make_packed(make, bytes, size, &recipe);
        }
        else
        {
            // the text is below REDDO2D_FILE_BYTES, which a size holds
            make_bytes(make, bytes, (embed_word)size);
        }
        if (utf8)
        {
            make_encoded(make);
        }
    }
    platform_text_ended(&text);
}

// the bytes of an object that its class wrote, after the name of that class
static void make_dumped(RubyMake *make, PlatformText *bytes)
{
    const unsigned long long size = platform_text_size(bytes);
    const char *const text = (size != 0ULL) ? platform_text_bytes(bytes) : "";
    make_refused(make, (text != EMBED_NULL) ? REDDO2D_READ : REDDO2D_NO_CELL);
    if (make->answer == REDDO2D_READ)
    {
        make->objects += 1u;
        // the bytes are below REDDO2D_FILE_BYTES, which a size holds
        make_bytes(make, text, (embed_word)size);
    }
}

// the 4 bytes of `number`, the lowest one first
static void make_uint32(VerbaLinea *out, unsigned int number)
{
    char bytes[4];
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = bytes, .src = &number, .bytes = 4u);
    (void)mmgr_line_put_n(out, bytes, 4u);
}

// The table whose class is at `at`, with its sizes after that and its numbers in the body
static void make_table(RubyMake *make, unsigned int at, PlatformText *bytes)
{
    unsigned int size[RUBY_TABLE_SIZES] = {1u, 1u, 1u};
    const unsigned int sides = (make->count > (at + 1u)) ? (make->count - at - 1u) : 0u;
    unsigned long long entries = 1ULL;
    unsigned long long given = 0ULL;
    if ((sides == 0u) || (sides > RUBY_TABLE_SIZES))
    {
        make_refused(make, REDDO2D_WORD_COUNT);
        return;
    }
    for (unsigned int each = 0u; each < sides; each += 1u)
    {
        // the bounds keep the number positive
        size[each] = (unsigned int)make_whole(make, at + 1u + each, 0.0, (double)REDDO2D_FILE_BYTES);
        entries *= size[each];
        make_refused(make, (entries < REDDO2D_FILE_BYTES) ? REDDO2D_READ : REDDO2D_TOO_LARGE);
        entries = (make->answer == REDDO2D_READ) ? entries : 0ULL;
    }
    make_uint32(&bytes->line, sides);
    for (unsigned int each = 0u; each < RUBY_TABLE_SIZES; each += 1u)
    {
        make_uint32(&bytes->line, size[each]);
    }
    make_uint32(&bytes->line, (unsigned int)entries);
    while (make->body && make_inside(make))
    {
        for (unsigned int each = 0u; each < make->count; each += 1u)
        {
            double number = 0.0;
            const unsigned int read = statement_number(make->words[each], &number);
            const int fits = (read == REDDO2D_READ) && (number >= -32768.0) && (number <= 32767.0);
            // the comparison comes first, and thus the cast holds the number
            const embed_i16 whole = fits ? (embed_i16)number : (embed_i16)0;
            char own[2];
            EMBED_CALL(memor.cpy, MemoriaCfg, .dst = own, .src = &whole, .bytes = 2u);
            (void)mmgr_line_put_n(&bytes->line, own, 2u);
            make_refused(make, (read != REDDO2D_READ) ? read : (fits ? REDDO2D_READ : REDDO2D_RANGE));
        }
        given += make->count;
        // the statement of a row has no body of its own, and the loop goes on
        make->body = 1;
    }
    make_refused(make, (given == entries) ? REDDO2D_READ : REDDO2D_WORD_COUNT);
}

// The object of a class that wrote its bytes: a table, numbers of 64 bits, or rows of base64
static void make_dump(RubyMake *make, unsigned int at)
{
    const int table = make_is(make, at, RUBY_TABLE);
    const int doubles = make_is(make, at, RUBY_DOUBLES);
    PlatformText bytes;
    platform_text_begun(&bytes, REDDO2D_FILE_BYTES, platform_owner_place(make->owner), PLATFORM_TIER_MOVABLE);
    make_byte(make, 'u');
    make_class(make, at + 1u);
    if (table)
    {
        make_table(make, at + 1u, &bytes);
    }
    for (unsigned int each = at + 2u; doubles && (each < make->count); each += 1u)
    {
        double number = 0.0;
        char own[8];
        make_refused(make, statement_number(make->words[each], &number));
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = own, .src = &number, .bytes = 8u);
        (void)mmgr_line_put_n(&bytes.line, own, 8u);
    }
    if (!table && !doubles)
    {
        make_refused(make, (make->body && (make->count == (at + 2u))) ? REDDO2D_READ : REDDO2D_WORD_COUNT);
        make_rows(make, &bytes);
    }
    make_dumped(make, &bytes);
    platform_text_ended(&bytes);
}

// The members of an object. The words from `at` on are the first ones, and the statements of the body are the others
static void make_members(RubyMake *make, unsigned int at, unsigned int depth)
{
    const int body = make->body;
    unsigned int count = 0u;
    int has = 0;
    unsigned int to = at;
    while (to < make->count)
    {
        const unsigned int next = make_flat_end(make, to + 1u, 0u);
        count += 1u;
        if (next == 0u)
        {
            make_refused(make, REDDO2D_WORD_COUNT);
            return;
        }
        to = next;
    }
    // a member has a name of its own, and thus no statement goes apart
    count += body ? make_counted(make, EMBED_NULL, &has) : 0u;
    // each member has a word of the text
    make_long(make, (int)count);
    for (to = at; to < make->count; to = make_flat_end(make, to + 1u, 0u))
    {
        make_member(make, to);
        make_flat(make, to + 1u);
    }
    while (body && make_inside(make))
    {
        make_member(make, 0u);
        make_value(make, 1u, depth + 1u);
    }
}

// The items of a list, or the pairs of a hash with its default
static void make_items(RubyMake *make, int hash, unsigned int depth)
{
    int has = 0;
    if (!make->body)
    {
        make_refused(make, REDDO2D_WORD_COUNT);
        return;
    }
    const unsigned int count = make_counted(make, hash ? RUBY_DEFAULT : EMBED_NULL, &has);
    make->objects += 1u;
    make_byte(make, hash ? (has ? '}' : '{') : '[');
    // each item has a line of the text
    make_long(make, (int)count);
    int last = 0;
    while (make_inside(make))
    {
        if (last || (!hash && !make_begins(make, RUBY_ITEM)))
        {
            make_refused(make, REDDO2D_UNKNOWN);
        }
        else if (!hash)
        {
            make_value(make, 1u, depth + 1u);
        }
        else if (make_begins(make, RUBY_KEY))
        {
            const unsigned int after = make_flat_end(make, 1u, 0u);
            if (after == 0u)
            {
                make_refused(make, REDDO2D_WORD_COUNT);
                return;
            }
            make_flat(make, 1u);
            make_value(make, after, depth + 1u);
        }
        else if (make_begins(make, RUBY_PAIR) && make->body && (make->count == 1u))
        {
            unsigned int each = 0u;
            for (; make_inside(make); each += 1u)
            {
                make_refused(make, make_begins(make, RUBY_ITEM) ? REDDO2D_READ : REDDO2D_UNKNOWN);
                make_value(make, 1u, depth + 1u);
            }
            make_refused(make, (each == 2u) ? REDDO2D_READ : REDDO2D_WORD_COUNT);
        }
        else if (make_begins(make, RUBY_DEFAULT))
        {
            // the default is the last thing of a hash
            last = 1;
            make_value(make, 1u, depth + 1u);
        }
        else
        {
            make_refused(make, REDDO2D_UNKNOWN);
        }
    }
}

// a value with members of its own, in the statements of a body: the value as an `item`, and then the members
static void make_with(RubyMake *make, unsigned int depth)
{
    int has = 0;
    const unsigned int count = make->body ? make_counted(make, RUBY_ITEM, &has) : 0u;
    make_byte(make, 'I');
    if (!make->body || !make_inside(make) || !make_begins(make, RUBY_ITEM))
    {
        make_refused(make, REDDO2D_WORD_COUNT);
        return;
    }
    make_value(make, 1u, depth + 1u);
    // each member has a line of the text
    make_long(make, (int)count);
    while (make_inside(make))
    {
        make_member(make, 0u);
        make_value(make, 1u, depth + 1u);
    }
}

// The big number, the regular expression, or the name of a class or a module at `at`
static void make_other(RubyMake *make, unsigned int at)
{
    const int big = make_is(make, at, RUBY_BIG);
    const int regexp = make_is(make, at, RUBY_REGEXP);
    if (make->body || (make->count != (at + ((big || regexp) ? 3u : 2u))) ||
        ((big || regexp) && !make_quoted(make, at + 2u)))
    {
        make_refused(make, REDDO2D_WORD_COUNT);
        return;
    }
    make->objects += 1u;
    if (big)
    {
        const StatementWord hex = make->words[at + 2u];
        make_refused(make, ((hex.length % 4u) == 0u) ? REDDO2D_READ : REDDO2D_NUMBER);
        make_byte(make, 'l');
        make_byte(make, make_is(make, at + 1u, "-") ? '-' : '+');
        // a word is below REDDO2D_STATEMENT, and the count is that of the halves of 32 bits
        make_long(make, (int)(hex.length / 4u));
        make_hex(make, hex, make->out);
        return;
    }
    make_byte(make,
              regexp ? '/' : (make_is(make, at, RUBY_CLASS) ? 'c' : (make_is(make, at, RUBY_MODULE) ? 'm' : 'M')));
    make_word_bytes(make, make->words[at + (regexp ? 2u : 1u)]);
    if (regexp)
    {
        // the bounds keep the number inside a byte
        make_byte(make, (char)make_whole(make, at + 1u, 0.0, 255.0));
    }
}

// The value whose words begin at `at` of the statement, up to the end of its line, with its body
static void make_value(RubyMake *make, unsigned int at, unsigned int depth)
{
    static const struct
    {
        const char *word;
        char kind;
        int object;
    } s_named[] = {{RUBY_EXTENDED, 'e', 0}, {RUBY_SUBCLASS, 'C', 0}, {RUBY_MARSHAL, 'U', 1}, {RUBY_DATA, 'd', 1}};
    make_refused(make, (at < make->count) ? REDDO2D_READ : REDDO2D_WORD_COUNT);
    make_refused(make, (depth < RUBY_DEPTH) ? REDDO2D_READ : REDDO2D_BLOCK);
    if (make->answer != REDDO2D_READ)
    {
        return;
    }
    if (!make->body && (make_flat_end(make, at, 0u) == make->count))
    {
        make_flat(make, at);
        return;
    }
    make_label(make, &at);
    for (unsigned int each = 0u; each < (EMBED_SIZEOF(s_named) / EMBED_SIZEOF(s_named[0])); each += 1u)
    {
        if (make_is(make, at, s_named[each].word))
        {
            make->objects += s_named[each].object ? 1u : 0u;
            make_byte(make, s_named[each].kind);
            make_class(make, at + 1u);
            make_value(make, at + 2u, depth + 1u);
            return;
        }
    }
    const int structure = make_is(make, at, RUBY_STRUCT);
    if (structure || make_is(make, at, RUBY_OBJECT))
    {
        make->objects += 1u;
        make_byte(make, structure ? 'S' : 'o');
        make_class(make, at + 1u);
        make_members(make, at + 2u, depth);
        return;
    }
    if (make_is(make, at, RUBY_LIST) || make_is(make, at, RUBY_HASH))
    {
        make_refused(make, (make->count == (at + 1u)) ? REDDO2D_READ : REDDO2D_WORD_COUNT);
        make_items(make, make_is(make, at, RUBY_HASH), depth);
        return;
    }
    if (make_is(make, at, RUBY_TABLE) || make_is(make, at, RUBY_DOUBLES) || make_is(make, at, RUBY_DUMP))
    {
        make_dump(make, at);
        return;
    }
    if (make_is(make, at, RUBY_WITH))
    {
        make_with(make, depth);
        return;
    }
    if (make_is(make, at, RUBY_BIG) || make_is(make, at, RUBY_REGEXP) || make_is(make, at, RUBY_CLASS) ||
        make_is(make, at, RUBY_MODULE) || make_is(make, at, RUBY_OLD))
    {
        make_other(make, at);
        return;
    }
    const int utf8 = make_encoding(make, &at);
    if (make_is(make, at, RUBY_STRING) || make_is(make, at, RUBY_BYTES) || make_is(make, at, RUBY_PACKED))
    {
        make_string(make, at, utf8);
        return;
    }
    make_refused(make, REDDO2D_UNKNOWN);
}

unsigned int reddo2d_ruby_text_exported(const Reddo2dRubyTextCfg *args)
{
    // a label has its word and its number, and thus the text bounds their count
    const unsigned int labels = (args->length / MAKE_LABEL) + 2u;
    const embed_word names = RUBY_SYMBOLS * EMBED_SIZEOF(StatementWord);
    const embed_word own = names + ((embed_word)labels * EMBED_SIZEOF(unsigned int));
    *args->line_out = 0u;
    RubyMake *const make = (RubyMake *)g_platform_guard->temporary_buf_alloc(EMBED_SIZEOF(RubyMake), args->owner);
    unsigned char *const cell =
        (make != EMBED_NULL) ? (unsigned char *)g_platform_guard->temporary_buf_alloc(own, args->owner) : EMBED_NULL;
    if (cell == EMBED_NULL)
    {
        if (make != EMBED_NULL)
        {
            g_platform_guard->buf_release(make, args->owner);
        }
        return REDDO2D_NO_CELL;
    }
    // a name begins with a pointer, and so the numbers of 32 bits follow the names in line
    *make = (RubyMake){.text = {args->text, args->length},
                       .owner = args->owner,
                       .out = &args->text_out->line,
                       .symbols = (StatementWord *)(void *)cell,
                       .labels = (unsigned int *)(void *)(cell + names),
                       .labels_room = labels};
    const int headed = make_next(make) && (make->count == 5u) && !make->body && make_begins(make, RUBY_FORMAT) &&
                       make_is(make, 1u, RUBY_NAME) && make_is(make, 2u, RUBY_EDITION) &&
                       make_is(make, 3u, RUBY_STRINGS) &&
                       (make_is(make, 4u, RUBY_BARE) || make_is(make, 4u, RUBY_UTF8));
    make->bare = headed && make_is(make, 4u, RUBY_BARE);
    make->answer = headed ? make->answer : REDDO2D_NO_HEAD;
    unsigned int values = 0u;
    while (make_next(make))
    {
        if (!make_begins(make, RUBY_VALUE))
        {
            // a line after the end of a value is no part of the file
            make_refused(make, (values != 0u)                ? REDDO2D_READ
                               : make_begins(make, RUBY_END) ? REDDO2D_BLOCK
                                                             : REDDO2D_UNKNOWN);
            continue;
        }
        // each value of a file has its own names and objects
        EMBED_CALL(memor.set, MemoriaCfg, .dst = make->labels, .val = 0,
                   .bytes = (embed_word)labels * EMBED_SIZEOF(unsigned int));
        make->symbols_count = 0u;
        make->objects = 0u;
        (void)mmgr_line_put_n(make->out, RUBY_VERSION, RUBY_VERSION_BYTES);
        make_value(make, 1u, 0u);
        values += 1u;
    }
    make_refused(make, (values != 0u) ? REDDO2D_READ : REDDO2D_WORD_COUNT);
    const unsigned int answer = make->answer;
    *args->line_out = (answer != REDDO2D_READ) ? ((make->number != 0u) ? make->number : 1u) : 0u;
    g_platform_guard->buf_release(cell, args->owner);
    g_platform_guard->buf_release(make, args->owner);
    return ((answer == REDDO2D_READ) && !mmgr_line_ok(&args->text_out->line)) ? REDDO2D_TOO_LARGE : answer;
}

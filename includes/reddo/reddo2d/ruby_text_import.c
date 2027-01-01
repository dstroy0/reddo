// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// ruby_text_import.c: a file of the Marshal format as a text of reddo (ruby_text.h). The source is the document of the
// format and `marshal.c` of Ruby.
//
// Two walks go over the values before the text. The first one counts the objects, and the second one marks those that
// a link names. The write then puts a label before each of them.
//
// A value is flat where it is a number, a short string or another thing of a few words. A list of flat values is flat
// too. Flat values share a line, and each other value has a body
#include "codecs/base64/base64.h"
#include "codecs/deflate/deflate.h"
#include "codecs/inflate/inflate.h"
#include "ruby_text_internal.h"
#include "text/messages/messages.h"
#include "text/text.h"
#include "text/utf8/utf8.h"

// The bytes of a string on a line at most. Then come the words at most of a flat value, and of the members on the line
// of an object
#define READ_INLINE 200u
#define READ_FLAT 48u
#define READ_FLAT_DEPTH 4u
// the bytes of a line of a long string, and those of a row of base64
#define READ_PIECE 8000u
#define READ_ROW 72u
// the numbers on a row of a table with one side, and on a row at most
#define READ_ROW_NUMBERS 32u
#define READ_ROW_MOST 256u
// the first and the last room for a packed text, as a count of its own bytes
#define READ_ROOM_FIRST 8ULL

// A place in the file. `failed` is the first refusal
typedef struct
{
    const char *file;
    unsigned int length;
    unsigned int at;
    unsigned int failed;
} RubyCursor;

// An import on its way: the file, its names, and a mark for each object. A mark is REDDO2D_NONE for an object that a
// link names, and then its label. `labels` counts the labels, and `bare` is 1 where a plain string has no encoding
typedef struct
{
    RubyCursor cursor;
    const Reddo2dRules *rules;
    const CellOwner *owner;
    StatementWord *symbols;
    unsigned int symbols_count;
    unsigned int *marks;
    unsigned int objects;
    unsigned int objects_count;
    unsigned int labels;
    int bare;
    VerbaLinea *out;
} RubyRead;

static void cursor_failed(RubyCursor *cursor, unsigned int answer)
{
    cursor->failed = (cursor->failed == REDDO2D_READ) ? answer : cursor->failed;
}

// the next byte of the file, 0 past its end
static unsigned char cursor_byte(RubyCursor *cursor)
{
    if (cursor->at >= cursor->length)
    {
        cursor_failed(cursor, REDDO2D_UNREAD);
        return 0u;
    }
    cursor->at += 1u;
    // Explicit cast reads the byte with no sign
    return (unsigned char)cursor->file[cursor->at - 1u];
}

// The next number: its first byte is the number itself, 5 away from 0, or the count of the bytes after it
static int cursor_long(RubyCursor *cursor)
{
    const unsigned int first = cursor_byte(cursor);
    const int sign = (first >= 128u) ? ((int)first - 256) : (int)first;
    if ((sign > 4) || (sign < -4) || (sign == 0))
    {
        return (sign == 0) ? 0 : ((sign > 0) ? (sign - 5) : (sign + 5));
    }
    const unsigned int count = (unsigned int)((sign < 0) ? -sign : sign);
    unsigned int value = (sign < 0) ? 0xffffffffu : 0u;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        const unsigned int place = 8u * at;
        value = (value & ~(0xffu << place)) | ((unsigned int)cursor_byte(cursor) << place);
    }
    // the cast keeps the 32 bits of the number with its sign
    return (int)value;
}

// a count that the file has bytes for, 0 with a refusal for another one
static unsigned int cursor_count(RubyCursor *cursor)
{
    const int count = cursor_long(cursor);
    const int fits = (count >= 0) && ((unsigned int)count <= (cursor->length - cursor->at));
    if (!fits)
    {
        cursor_failed(cursor, REDDO2D_UNREAD);
    }
    return fits ? (unsigned int)count : 0u;
}

// the next bytes with their count before them
static StatementWord cursor_bytes(RubyCursor *cursor)
{
    const unsigned int count = cursor_count(cursor);
    const StatementWord bytes = {cursor->file + cursor->at, count};
    cursor->at += count;
    return bytes;
}

// ---- the walks before the text ----

// the next name, a new one or the number of an old one, with no look at the table
static void walk_symbol(RubyRead *read)
{
    const unsigned char kind = cursor_byte(&read->cursor);
    if (kind == ':')
    {
        (void)cursor_bytes(&read->cursor);
    }
    else if (kind == ';')
    {
        (void)cursor_long(&read->cursor);
    }
    else
    {
        cursor_failed(&read->cursor, REDDO2D_UNREAD);
    }
}

// The next value. The walk counts its objects, and with a table of marks it marks each object of a link
static void walk_value(RubyRead *read, unsigned int depth)
{
    RubyCursor *const cursor = &read->cursor;
    const unsigned char kind = cursor_byte(cursor);
    unsigned int members = 0u;
    if (depth >= RUBY_DEPTH)
    {
        cursor_failed(cursor, REDDO2D_BLOCK);
    }
    if (cursor->failed != REDDO2D_READ)
    {
        return;
    }
    switch (kind)
    {
    case '0':
    case 'T':
    case 'F':
        return;
    case 'i':
        (void)cursor_long(cursor);
        return;
    case ':':
    case ';':
        cursor->at -= 1u;
        walk_symbol(read);
        return;
    case '@': {
        const int link = cursor_long(cursor);
        // an object of a link comes before the link
        const int known = (link >= 0) && ((unsigned int)link < read->objects);
        if (!known)
        {
            cursor_failed(cursor, REDDO2D_UNREAD);
        }
        else if (read->marks != EMBED_NULL)
        {
            read->marks[link] = REDDO2D_NONE;
        }
        return;
    }
    case 'I':
        walk_value(read, depth + 1u);
        members = cursor_count(cursor);
        break;
    case 'e':
    case 'C':
        walk_symbol(read);
        walk_value(read, depth + 1u);
        return;
    case 'U':
    case 'd':
        read->objects += 1u;
        walk_symbol(read);
        walk_value(read, depth + 1u);
        return;
    case 'u':
        walk_symbol(read);
        (void)cursor_bytes(cursor);
        read->objects += 1u;
        return;
    case '"':
    case 'f':
    case 'c':
    case 'm':
    case 'M':
    case '/':
        read->objects += 1u;
        (void)cursor_bytes(cursor);
        cursor->at += (kind == '/') ? 1u : 0u;
        break;
    case 'l':
        read->objects += 1u;
        (void)cursor_byte(cursor);
        members = cursor_count(cursor);
        cursor->at += 2u * members;
        members = 0u;
        break;
    case '[':
        read->objects += 1u;
        for (unsigned int left = cursor_count(cursor); (left != 0u) && (cursor->failed == REDDO2D_READ); left -= 1u)
        {
            walk_value(read, depth + 1u);
        }
        return;
    case '{':
    case '}':
        read->objects += 1u;
        for (unsigned int left = cursor_count(cursor); (left != 0u) && (cursor->failed == REDDO2D_READ); left -= 1u)
        {
            walk_value(read, depth + 1u);
            walk_value(read, depth + 1u);
        }
        if (kind == '}')
        {
            walk_value(read, depth + 1u);
        }
        return;
    case 'o':
    case 'S':
        read->objects += 1u;
        walk_symbol(read);
        members = cursor_count(cursor);
        break;
    default:
        cursor_failed(cursor, REDDO2D_UNREAD);
        return;
    }
    for (; (members != 0u) && (cursor->failed == REDDO2D_READ); members -= 1u)
    {
        walk_symbol(read);
        walk_value(read, depth + 1u);
    }
    if (cursor->at > cursor->length)
    {
        cursor_failed(cursor, REDDO2D_UNREAD);
    }
}

// each value of the file, one after the other. Each has the version before it, and its names and objects are its own
static void walk_file(RubyRead *read)
{
    RubyCursor *const cursor = &read->cursor;
    cursor->at = 0u;
    read->objects_count = 0u;
    while ((cursor->failed == REDDO2D_READ) && (cursor->at < cursor->length))
    {
        const int versioned = ((cursor->length - cursor->at) > RUBY_VERSION_BYTES) &&
                              (EMBED_CALL(memor.cmp, MemoriaCfg, .src = cursor->file + cursor->at,
                                          .other = RUBY_VERSION, .bytes = RUBY_VERSION_BYTES) == 0);
        if (!versioned)
        {
            cursor_failed(cursor, (cursor->at == 0u) ? REDDO2D_NO_HEAD : REDDO2D_UNREAD);
            return;
        }
        cursor->at += RUBY_VERSION_BYTES;
        read->objects = 0u;
        unsigned int *const marks = read->marks;
        read->marks = (marks != EMBED_NULL) ? (marks + read->objects_count) : EMBED_NULL;
        walk_value(read, 0u);
        read->marks = marks;
        read->objects_count += read->objects;
    }
    if (read->objects_count == 0u)
    {
        cursor_failed(cursor, (cursor->length == 0u) ? REDDO2D_NO_HEAD : cursor->failed);
    }
}

// ---- the words of a value ----

static void read_indent(const RubyRead *read, unsigned int depth)
{
    for (unsigned int at = 0u; at < depth; at += 1u)
    {
        mmgr_line_put(read->out, "  ");
    }
}

// a line of the text at `depth` with the word `word` alone
static void read_line(const RubyRead *read, unsigned int depth, const char *word)
{
    read_indent(read, depth);
    mmgr_line_put(read->out, word);
    mmgr_line_ch(read->out, '\n');
}

// the bytes `text` in quotes, with an entity for each quote, `&`, line end and return
static void read_quoted(const RubyRead *read, StatementWord text)
{
    unsigned int at = 0u;
    mmgr_line_ch(read->out, '"');
    while (at < text.length)
    {
        // the span lies inside the text
        const unsigned int plain = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text.text + at,
                                                            .cap = text.length - at, .other = "\"&\r\n");
        (void)mmgr_line_put_n(read->out, text.text + at, plain);
        at += plain;
        const char byte = (at < text.length) ? text.text[at] : '\0';
        mmgr_line_put(read->out, (byte == '"')    ? "&quot;"
                                 : (byte == '&')  ? "&amp;"
                                 : (byte == '\n') ? "&#10;"
                                 : (byte == '\r') ? "&#13;"
                                                  : "");
        at += 1u;
    }
    mmgr_line_ch(read->out, '"');
}

// Whether the bytes `text` are a text: UTF-8 with no control byte but a tab, a line end and a return
static int read_is_text(StatementWord text)
{
    static const char s_controls[] = "\x01\x02\x03\x04\x05\x06\x07\x08\x0b\x0c\x0e\x0f\x10\x11\x12\x13\x14\x15\x16\x17"
                                     "\x18\x19\x1a\x1b\x1c\x1d\x1e\x1f\x7f";
    if (text.length == 0u)
    {
        return 1;
    }
    const int ended = EMBED_CALL(memor.chr, MemoriaCfg, .src = text.text, .val = 0, .bytes = text.length) != EMBED_NULL;
    return !ended &&
           (EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text.text, .cap = text.length, .other = s_controls) ==
            text.length) &&
           // a char and an unsigned char have the same bytes
           EMBED_CALL(text_size_type.utf8_valid, TextSizeTypeCfg, .size = text.length,
                      .text_bytes = (const unsigned char *)text.text);
}

// whether `name` is letters, digits and `_` with no other byte, or with `other` those of `other` too
static int read_plain_name(StatementWord name, const char *other)
{
    return (name.length != 0u) && (EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = name.text, .cap = name.length,
                                              .other = other) == name.length);
}
#define READ_NAME "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_"

static int read_word_is(StatementWord word, const char *other)
{
    return statement_word_is(word, other);
}

// the next name of the file, which a first one adds to the table
static StatementWord read_symbol(RubyRead *read)
{
    const unsigned char kind = cursor_byte(&read->cursor);
    const StatementWord none = {"", 0u};
    if (kind == ':')
    {
        const StatementWord name = cursor_bytes(&read->cursor);
        if ((read->symbols_count >= RUBY_SYMBOLS) || !read_is_text(name))
        {
            cursor_failed(&read->cursor, (read->symbols_count >= RUBY_SYMBOLS) ? REDDO2D_TABLE_FULL : REDDO2D_UNREAD);
            return none;
        }
        read->symbols[read->symbols_count] = name;
        read->symbols_count += 1u;
        return name;
    }
    const int link = (kind == ';') ? cursor_long(&read->cursor) : -1;
    if ((link < 0) || ((unsigned int)link >= read->symbols_count))
    {
        cursor_failed(&read->cursor, REDDO2D_UNREAD);
        return none;
    }
    return read->symbols[link];
}

// The name `name` of a class or a symbol, in quotes where it has another byte than those of a class
static void read_class_put(const RubyRead *read, StatementWord name)
{
    if (read_plain_name(name, READ_NAME ":") && !read_word_is(name, RUBY_BODY))
    {
        (void)mmgr_line_put_n(read->out, name.text, name.length);
    }
    else
    {
        read_quoted(read, name);
    }
}

// The name `name` of a member. The plain name `x` is `@x` in the file, and a name in quotes is as the file has it
static void read_member_put(const RubyRead *read, StatementWord name)
{
    const int own = (name.length > 1u) && (name.text[0] == '@');
    const StatementWord plain = {name.text + (own ? 1u : 0u), name.length - (own ? 1u : 0u)};
    if (own && read_plain_name(plain, READ_NAME) && !read_word_is(plain, RUBY_END))
    {
        (void)mmgr_line_put_n(read->out, plain.text, plain.length);
    }
    else
    {
        read_quoted(read, name);
    }
}

// The encoding of the string at `cursor`, whose kind byte is past. It has one member, `E` with true, where `utf8` is 1.
// The answer is 1, or 0 for a string with other members
static int read_encoded(const RubyRead *read, RubyCursor *cursor, StatementWord *text)
{
    if (cursor_byte(cursor) != '"')
    {
        return 0;
    }
    *text = cursor_bytes(cursor);
    int is = cursor_long(cursor) == 1;
    const unsigned char kind = is ? cursor_byte(cursor) : 0u;
    const StatementWord name = (kind == ':') ? cursor_bytes(cursor) : (StatementWord){"", 0u};
    const int link = (kind == ';') ? cursor_long(cursor) : -1;
    const int known = (link >= 0) && ((unsigned int)link < read->symbols_count);
    is = is && read_word_is(known ? read->symbols[link] : name, "E");
    return is && (cursor_byte(cursor) == 'T') && (cursor->failed == REDDO2D_READ);
}

// The words that the value at `cursor` takes on a line, with the cursor past it. The answer is 0 for a value that is
// not flat
static unsigned int read_flat(const RubyRead *read, RubyCursor *cursor, unsigned int depth)
{
    const unsigned char kind = cursor_byte(cursor);
    unsigned int words = 0u;
    if (cursor->failed != REDDO2D_READ)
    {
        return 0u;
    }
    switch (kind)
    {
    case '0':
    case 'T':
    case 'F':
        words = 1u;
        break;
    case 'i':
        (void)cursor_long(cursor);
        words = 1u;
        break;
    case ':':
        words = (cursor_bytes(cursor).length <= READ_INLINE) ? 2u : 0u;
        break;
    case ';':
    case '@':
        (void)cursor_long(cursor);
        words = 2u;
        break;
    case 'f':
        words = (cursor_bytes(cursor).length <= READ_INLINE) ? 4u : 0u;
        break;
    case 'I':
    case '"': {
        StatementWord text = {"", 0u};
        const int is = (kind == 'I') ? read_encoded(read, cursor, &text) : 1;
        text = (kind == 'I') ? text : cursor_bytes(cursor);
        const int lined = EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text.text, .cap = text.length,
                                     .other = "\r\n") == text.length;
        words = (is && lined && (text.length <= READ_INLINE) && read_is_text(text)) ? 4u : 0u;
        break;
    }
    case '[': {
        unsigned int left = cursor_count(cursor);
        words = (depth < READ_FLAT_DEPTH) ? 4u : 0u;
        for (; (left != 0u) && (words != 0u) && (words <= READ_FLAT); left -= 1u)
        {
            const unsigned int more = read_flat(read, cursor, depth + 1u);
            words = (more != 0u) ? (words + more) : 0u;
        }
        words = (left == 0u) ? words : 0u;
        break;
    }
    default:
        break;
    }
    return ((words <= READ_FLAT) && (cursor->failed == REDDO2D_READ)) ? words : 0u;
}

// the words of the value of the import that are flat, 0 for none
static unsigned int read_flat_is(const RubyRead *read)
{
    RubyCursor cursor = read->cursor;
    return read_flat(read, &cursor, 0u);
}

// the object that begins here, with its label where a link names it
static void read_object_begun(RubyRead *read)
{
    unsigned int *const mark = &read->marks[read->objects];
    read->objects += 1u;
    if (*mark == REDDO2D_NONE)
    {
        read->labels += 1u;
        *mark = read->labels;
        mmgr_line_put(read->out, " " RUBY_LABEL " ");
        mmgr_line_decimal(read->out, read->labels, 1u);
    }
}

// The number `text` of a float. The bytes after its 0 are more of its fraction, which Ruby 1.8 writes. They go as hex
// after a colon
static void read_float_put(const RubyRead *read, StatementWord text)
{
    const char *const end = EMBED_CALL(memor.chr, MemoriaCfg, .src = text.text, .val = 0, .bytes = text.length);
    // the 0 lies inside the text
    const unsigned int digits = (end != EMBED_NULL) ? (unsigned int)(end - text.text) : text.length;
    mmgr_line_put(read->out, " " RUBY_FLOAT " \"");
    (void)mmgr_line_put_n(read->out, text.text, digits);
    mmgr_line_put(read->out, (end != EMBED_NULL) ? ":" : "");
    for (unsigned int at = digits + 1u; at < text.length; at += 1u)
    {
        // Explicit cast reads the byte with no sign
        mmgr_line_hex(read->out, (unsigned char)text.text[at], 2u);
    }
    mmgr_line_ch(read->out, '"');
}

// the word before a string whose encoding is `utf8`, where it is not that of the first statement
static void read_encoding_put(const RubyRead *read, int utf8)
{
    mmgr_line_put(read->out, (utf8 == read->bare) ? (utf8 ? " " RUBY_UTF8 : " " RUBY_BARE) : "");
}

// The flat value of the import as words, each with a blank before it
static void read_flat_put(RubyRead *read)
{
    RubyCursor *const cursor = &read->cursor;
    const unsigned char kind = cursor_byte(cursor);
    switch (kind)
    {
    case '0':
    case 'T':
    case 'F':
        mmgr_line_put(read->out, (kind == '0') ? " " RUBY_NIL : ((kind == 'T') ? " " RUBY_TRUE : " " RUBY_FALSE));
        break;
    case 'i':
        mmgr_line_ch(read->out, ' ');
        mmgr_line_decimal_signed(read->out, cursor_long(cursor));
        break;
    case ':':
    case ';':
        cursor->at -= 1u;
        mmgr_line_put(read->out, " " RUBY_SYMBOL " ");
        read_class_put(read, read_symbol(read));
        break;
    case '@': {
        const int link = cursor_long(cursor);
        mmgr_line_put(read->out, " " RUBY_LINK " ");
        // the walk before the text checked the number
        mmgr_line_decimal(read->out, read->marks[link], 1u);
        break;
    }
    case 'f':
        read_object_begun(read);
        read_float_put(read, cursor_bytes(cursor));
        break;
    case 'I':
    case '"': {
        const int utf8 = kind == 'I';
        read_object_begun(read);
        read_encoding_put(read, utf8);
        cursor->at += utf8 ? 1u : 0u;
        mmgr_line_ch(read->out, ' ');
        read_quoted(read, cursor_bytes(cursor));
        if (utf8)
        {
            // the members are `E` with true, as read_encoded found
            (void)cursor_long(cursor);
            (void)read_symbol(read);
            (void)cursor_byte(cursor);
        }
        break;
    }
    default: {
        read_object_begun(read);
        mmgr_line_put(read->out, " " RUBY_OPEN);
        for (unsigned int left = cursor_count(cursor); (left != 0u) && (cursor->failed == REDDO2D_READ); left -= 1u)
        {
            read_flat_put(read);
        }
        mmgr_line_put(read->out, " " RUBY_CLOSE);
        break;
    }
    }
}

// ---- the values with a body ----

static void read_value_put(RubyRead *read, unsigned int depth);

// the bytes `text` as rows of base64 at `depth`
static void read_rows_put(const RubyRead *read, StatementWord text, unsigned int depth)
{
    unsigned char row[READ_ROW * 2u];
    for (unsigned int at = 0u; at < text.length; at += READ_ROW)
    {
        const unsigned int left = text.length - at;
        // a char and an unsigned char have the same bytes
        const long long made = base64_encode(&(EngineBytesRequest){.in = (const unsigned char *)text.text + at,
                                                                   .in_bytes = (left < READ_ROW) ? left : READ_ROW,
                                                                   .out = row,
                                                                   .out_capacity = EMBED_SIZEOF(row)});
        read_indent(read, depth);
        // a row has room for its base64
        (void)mmgr_line_put_n(read->out, (const char *)row, (made > 0LL) ? (embed_word)made : 0u);
        mmgr_line_ch(read->out, '\n');
    }
}

// The lines of the text `text` as the statements of a body, after the word of its value. `crlf` begins the body where
// the first line ends as those of Windows do, and a line end of the other kind stays inside its line
static void read_lines_put(const RubyRead *read, StatementWord text, unsigned int depth)
{
    // the span lies inside the text
    const unsigned int first = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text.text,
                                                        .cap = text.length, .other = "\r\n");
    const int crlf = ((first + 1u) < text.length) && (text.text[first] == '\r') && (text.text[first + 1u] == '\n');
    const char *const end = crlf ? "\r\n" : "\n";
    const unsigned int size = crlf ? 2u : 1u;
    unsigned int at = 0u;
    mmgr_line_put(read->out, crlf ? " " RUBY_CRLF " " RUBY_BODY "\n" : " " RUBY_BODY "\n");
    while (at < text.length)
    {
        const unsigned int left = text.length - at;
        const char *const found = EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = text.text + at, .cap = left,
                                             .other = end, .other_len = size, .other_cap = size);
        // the line end lies inside the text
        const unsigned int own = (found != EMBED_NULL) ? (unsigned int)(found - (text.text + at)) : left;
        const int whole = (found != EMBED_NULL) && (own <= READ_PIECE);
        // a cut lies at a character, as a text of UTF-8 has no byte of another kind
        const unsigned int take =
            (own <= READ_PIECE)
                ? own
                : (unsigned int)EMBED_CALL(utf8_cut, Utf8AtCfg, .text = text.text + at, .at = READ_PIECE, .size = left);
        read_indent(read, depth + 1u);
        mmgr_line_put(read->out, whole ? RUBY_LINE " " : RUBY_PART " ");
        read_quoted(read, (StatementWord){text.text + at, take});
        mmgr_line_ch(read->out, '\n');
        at += take + (whole ? size : 0u);
    }
    read_line(read, depth, RUBY_END);
}

// The packed text `packed` with its settings and its lines. The answer is 1, or 0 for bytes that are no such text or
// that no settings of zlib give
static int read_packed_put(const RubyRead *read, StatementWord packed, unsigned int depth)
{
    unsigned char *cell = EMBED_NULL;
    long long made = ENGINE_BYTES_ERROR;
    unsigned long long room = packed.length * READ_ROOM_FIRST;
    // a char and an unsigned char have the same bytes
    const unsigned char *const bytes = (const unsigned char *)packed.text;
    const int marked =
        (packed.length > 6u) && (packed.text[0] == 'x') && ((((unsigned int)bytes[0] << 8u) | bytes[1]) % 31u == 0u);
    while (marked && (made < 0LL) && (room < REDDO2D_FILE_BYTES))
    {
        cell = (unsigned char *)g_platform_guard->temporary_buf_alloc((embed_word)room, read->owner);
        made = (cell != EMBED_NULL) ? inflate_zlib_decode(&(EngineBytesRequest){
                                          .in = bytes, .in_bytes = packed.length, .out = cell, .out_capacity = room})
                                    : ENGINE_BYTES_ERROR;
        if ((made < 0LL) && (cell != EMBED_NULL))
        {
            g_platform_guard->buf_release(cell, read->owner);
            cell = EMBED_NULL;
        }
        room *= READ_ROOM_FIRST;
    }
    DeflateZlibRecipe recipe = {0u, 0u, 0u, 0u};
    // the text is below REDDO2D_FILE_BYTES, its room
    const StatementWord text = {(cell != EMBED_NULL) ? (const char *)cell : "", (made > 0LL) ? (unsigned int)made : 0u};
    const int found = (made >= 0LL) && read_is_text(text) &&
                      (deflate_zlib_found(cell, text.length, bytes, packed.length, &recipe) != 0);
    if (found)
    {
        const unsigned int values[RUBY_RECIPE] = {recipe.level, recipe.memory_level, recipe.window_bits,
                                                  recipe.strategy};
        mmgr_line_put(read->out, " " RUBY_PACKED);
        for (unsigned int at = 0u; at < RUBY_RECIPE; at += 1u)
        {
            mmgr_line_ch(read->out, ' ');
            mmgr_line_decimal(read->out, values[at], 1u);
        }
        read_lines_put(read, text, depth);
    }
    if (cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(cell, read->owner);
    }
    return found;
}

// the string `text` as the end of a line, with a body where it needs one
static void read_string_put(const RubyRead *read, StatementWord text, unsigned int depth)
{
    if (read_is_text(text))
    {
        mmgr_line_put(read->out, " " RUBY_STRING);
        read_lines_put(read, text, depth);
    }
    else if (!read_packed_put(read, text, depth))
    {
        mmgr_line_put(read->out, " " RUBY_BYTES " " RUBY_BODY "\n");
        read_rows_put(read, text, depth + 1u);
        read_line(read, depth, RUBY_END);
    }
}

// The `count` members of an object, after the words of its value. The first ones that are flat go on its line, and each
// other one is a statement of its body
static void read_members_put(RubyRead *read, unsigned int count, unsigned int depth)
{
    unsigned int words = 0u;
    unsigned int left = count;
    int lined = 1;
    while ((left != 0u) && lined && (read->cursor.failed == REDDO2D_READ))
    {
        RubyCursor ahead = read->cursor;
        const unsigned char kind = cursor_byte(&ahead);
        if (kind == ':')
        {
            (void)cursor_bytes(&ahead);
        }
        else
        {
            (void)cursor_long(&ahead);
        }
        const unsigned int more = read_flat(read, &ahead, 0u);
        lined = (more != 0u) && ((words + more) <= READ_FLAT);
        if (lined)
        {
            words += more + 1u;
            mmgr_line_ch(read->out, ' ');
            read_member_put(read, read_symbol(read));
            read_flat_put(read);
            left -= 1u;
        }
    }
    mmgr_line_put(read->out, (left != 0u) ? " " RUBY_BODY "\n" : "\n");
    if (left == 0u)
    {
        return;
    }
    for (; (left != 0u) && (read->cursor.failed == REDDO2D_READ); left -= 1u)
    {
        read_indent(read, depth + 1u);
        read_member_put(read, read_symbol(read));
        read_value_put(read, depth + 1u);
    }
    read_line(read, depth, RUBY_END);
}

// a number of 32 bits of `bytes`, the lowest byte first
static unsigned int read_uint32(const char *bytes)
{
    unsigned int value = 0u;
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &value, .src = bytes, .bytes = 4u);
    return value;
}

// The table `bytes` of the class `name` with its sizes, and a row for each row of it. The answer is 1, or 0 for bytes
// that are no table
static int read_table_put(const RubyRead *read, StatementWord name, StatementWord bytes, unsigned int depth)
{
    unsigned int size[RUBY_TABLE_SIZES] = {1u, 1u, 1u};
    const unsigned int sides = (bytes.length >= RUBY_TABLE_HEAD) ? read_uint32(bytes.text) : 0u;
    unsigned long long entries = 1ULL;
    int is = (sides >= 1u) && (sides <= RUBY_TABLE_SIZES);
    for (unsigned int at = 0u; is && (at < RUBY_TABLE_SIZES); at += 1u)
    {
        size[at] = read_uint32(bytes.text + 4u + (4u * at));
        entries *= size[at];
        is = (size[at] <= bytes.length) && ((at < sides) || (size[at] == 1u)) && (entries <= bytes.length);
    }
    is = is && (read_uint32(bytes.text + 16u) == entries) && ((RUBY_TABLE_HEAD + (2ULL * entries)) == bytes.length);
    if (!is)
    {
        return 0;
    }
    mmgr_line_put(read->out, " " RUBY_TABLE " ");
    read_class_put(read, name);
    for (unsigned int at = 0u; at < sides; at += 1u)
    {
        mmgr_line_ch(read->out, ' ');
        mmgr_line_decimal(read->out, size[at], 1u);
    }
    mmgr_line_put(read->out, (entries != 0ULL) ? " " RUBY_BODY "\n" : "\n");
    if (entries == 0ULL)
    {
        return 1;
    }
    const unsigned int row = (sides == 1u) ? READ_ROW_NUMBERS : size[0];
    for (unsigned int at = 0u; at < (unsigned int)entries; at += 1u)
    {
        const unsigned int place = (at % row) % READ_ROW_MOST;
        embed_i16 number = 0;
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &number, .src = bytes.text + RUBY_TABLE_HEAD + (2u * at), .bytes = 2u);
        if (place == 0u)
        {
            mmgr_line_put(read->out, (at != 0u) ? "\n" : "");
            read_indent(read, depth + 1u);
        }
        mmgr_line_put(read->out, (place != 0u) ? " " : "");
        mmgr_line_decimal_signed(read->out, number);
    }
    mmgr_line_ch(read->out, '\n');
    read_line(read, depth, RUBY_END);
    return 1;
}

// The numbers `bytes` of 64 bits of the class `name` as words. The answer is 1, or 0 for bytes that are no such numbers
static int read_doubles_put(const RubyRead *read, StatementWord name, StatementWord bytes)
{
    char words[READ_INLINE];
    VerbaLinea line = mmgr_line_over(words, EMBED_SIZEOF(words));
    int is = (bytes.length != 0u) && ((bytes.length % 8u) == 0u) && (bytes.length <= 64u);
    for (unsigned int at = 0u; is && (at < bytes.length); at += 8u)
    {
        double number = 0.0;
        double back = 0.0;
        char own[64];
        VerbaLinea one = mmgr_line_over(own, EMBED_SIZEOF(own));
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &number, .src = bytes.text + at, .bytes = 8u);
        mmgr_line_general(&one, number, 17u, 0u, EMBED_FALSE);
        // the word is far below 64 bytes
        const StatementWord word = {own, (unsigned int)mmgr_line_finish(&one)};
        is = (statement_number(word, &back) == REDDO2D_READ) &&
             (EMBED_CALL(memor.cmp, MemoriaCfg, .src = &back, .other = bytes.text + at, .bytes = 8u) == 0);
        mmgr_line_ch(&line, ' ');
        mmgr_line_put(&line, own);
    }
    is = is && (mmgr_line_finish(&line) != 0u);
    if (is)
    {
        mmgr_line_put(read->out, " " RUBY_DOUBLES " ");
        read_class_put(read, name);
        mmgr_line_put(read->out, words);
        mmgr_line_ch(read->out, '\n');
    }
    return is;
}

// whether the class `name` is a member of the record `record` of the ruleset
static int read_ruled(const RubyRead *read, const char *record, StatementWord name)
{
    const unsigned int place =
        EMBED_CALL(reddo2d_rules.record, Reddo2dRulesCfg, .rules_read = read->rules, .name = record);
    int is = 0;
    for (unsigned int at = 0u; (place != REDDO2D_NONE) && !is && (at < read->rules->records[place].rules); at += 1u)
    {
        is = read_word_is(name, read->rules->rules[read->rules->records[place].first_rule + at].member);
    }
    return is;
}

// the bytes that a class gave for its object: a table, numbers, or the bytes themselves
static void read_dump_put(RubyRead *read, unsigned int depth)
{
    const StatementWord name = read_symbol(read);
    const StatementWord bytes = cursor_bytes(&read->cursor);
    read_object_begun(read);
    if ((read_ruled(read, "table", name) && read_table_put(read, name, bytes, depth)) ||
        (read_ruled(read, "doubles", name) && read_doubles_put(read, name, bytes)))
    {
        return;
    }
    mmgr_line_put(read->out, " " RUBY_DUMP " ");
    read_class_put(read, name);
    mmgr_line_put(read->out, " " RUBY_BODY "\n");
    read_rows_put(read, bytes, depth + 1u);
    read_line(read, depth, RUBY_END);
}

// the `count` items of a list, or the pairs of a hash with its default
static void read_items_put(RubyRead *read, unsigned int count, unsigned char kind, unsigned int depth)
{
    for (unsigned int left = count; (left != 0u) && (read->cursor.failed == REDDO2D_READ); left -= 1u)
    {
        read_indent(read, depth + 1u);
        if (kind == '[')
        {
            mmgr_line_put(read->out, RUBY_ITEM);
            read_value_put(read, depth + 1u);
        }
        else if (read_flat_is(read) != 0u)
        {
            mmgr_line_put(read->out, RUBY_KEY);
            read_flat_put(read);
            read_value_put(read, depth + 1u);
        }
        else
        {
            mmgr_line_put(read->out, RUBY_PAIR " " RUBY_BODY "\n");
            for (unsigned int each = 0u; each < 2u; each += 1u)
            {
                read_indent(read, depth + 2u);
                mmgr_line_put(read->out, RUBY_ITEM);
                read_value_put(read, depth + 2u);
            }
            read_line(read, depth + 1u, RUBY_END);
        }
    }
    if (kind == '}')
    {
        read_indent(read, depth + 1u);
        mmgr_line_put(read->out, RUBY_DEFAULT);
        read_value_put(read, depth + 1u);
    }
    read_line(read, depth, RUBY_END);
}

// a value with members, which is no string with an encoding: `with`, the value itself, and its members
static void read_with_put(RubyRead *read, unsigned int depth)
{
    mmgr_line_put(read->out, " " RUBY_WITH " " RUBY_BODY "\n");
    read_indent(read, depth + 1u);
    mmgr_line_put(read->out, RUBY_ITEM);
    read_value_put(read, depth + 1u);
    for (unsigned int left = cursor_count(&read->cursor); (left != 0u) && (read->cursor.failed == REDDO2D_READ);
         left -= 1u)
    {
        read_indent(read, depth + 1u);
        read_member_put(read, read_symbol(read));
        read_value_put(read, depth + 1u);
    }
    read_line(read, depth, RUBY_END);
}

// The big number of the file as its sign and the hex of its bytes, or a regular expression with its options
static void read_other_put(RubyRead *read, unsigned char kind)
{
    RubyCursor *const cursor = &read->cursor;
    if (kind == 'l')
    {
        const unsigned char sign = cursor_byte(cursor);
        const unsigned int bytes = 2u * cursor_count(cursor);
        mmgr_line_put(read->out, (sign == '-') ? " " RUBY_BIG " - \"" : " " RUBY_BIG " + \"");
        for (unsigned int at = 0u; (at < bytes) && (cursor->failed == REDDO2D_READ); at += 1u)
        {
            mmgr_line_hex(read->out, cursor_byte(cursor), 2u);
        }
        mmgr_line_put(read->out, "\"\n");
        return;
    }
    const StatementWord text = cursor_bytes(cursor);
    const unsigned char options = (kind == '/') ? cursor_byte(cursor) : 0u;
    if (!read_is_text(text))
    {
        cursor_failed(cursor, REDDO2D_UNREAD);
    }
    mmgr_line_put(read->out, (kind == '/')   ? " " RUBY_REGEXP " "
                             : (kind == 'c') ? " " RUBY_CLASS " "
                             : (kind == 'm') ? " " RUBY_MODULE " "
                                             : " " RUBY_OLD " ");
    if (kind == '/')
    {
        mmgr_line_decimal(read->out, options, 1u);
        mmgr_line_ch(read->out, ' ');
        read_quoted(read, text);
    }
    else
    {
        read_class_put(read, text);
    }
    mmgr_line_ch(read->out, '\n');
}

// the next value as the rest of a line, with its line end, and with its body at `depth`
static void read_value_put(RubyRead *read, unsigned int depth)
{
    RubyCursor *const cursor = &read->cursor;
    if (read_flat_is(read) != 0u)
    {
        read_flat_put(read);
        mmgr_line_ch(read->out, '\n');
        return;
    }
    const unsigned char kind = cursor_byte(cursor);
    if (cursor->failed != REDDO2D_READ)
    {
        return;
    }
    if (kind == 'I')
    {
        RubyCursor ahead = *cursor;
        StatementWord text;
        if (!read_encoded(read, &ahead, &text))
        {
            read_with_put(read, depth);
            return;
        }
        read_object_begun(read);
        read_encoding_put(read, 1);
        // the members come after the text. Thus a name of the first statement goes into the table here
        cursor->at += 1u;
        (void)cursor_bytes(cursor);
        (void)cursor_long(cursor);
        (void)read_symbol(read);
        (void)cursor_byte(cursor);
        read_string_put(read, text, depth);
        return;
    }
    if ((kind == 'e') || (kind == 'C') || (kind == 'U') || (kind == 'd'))
    {
        if ((kind == 'U') || (kind == 'd'))
        {
            read_object_begun(read);
        }
        mmgr_line_put(read->out, (kind == 'e')   ? " " RUBY_EXTENDED " "
                                 : (kind == 'C') ? " " RUBY_SUBCLASS " "
                                 : (kind == 'U') ? " " RUBY_MARSHAL " "
                                                 : " " RUBY_DATA " ");
        read_class_put(read, read_symbol(read));
        read_value_put(read, depth);
        return;
    }
    if (kind == 'u')
    {
        read_dump_put(read, depth);
        return;
    }
    read_object_begun(read);
    if ((kind == 'o') || (kind == 'S'))
    {
        mmgr_line_put(read->out, (kind == 'o') ? " " RUBY_OBJECT " " : " " RUBY_STRUCT " ");
        read_class_put(read, read_symbol(read));
        read_members_put(read, cursor_count(cursor), depth);
    }
    else if ((kind == '[') || (kind == '{') || (kind == '}'))
    {
        const unsigned int count = cursor_count(cursor);
        mmgr_line_put(read->out, (kind == '[') ? " " RUBY_LIST " " RUBY_BODY "\n" : " " RUBY_HASH " " RUBY_BODY "\n");
        read_items_put(read, count, kind, depth);
    }
    else if (kind == '"')
    {
        read_encoding_put(read, 0);
        read_string_put(read, cursor_bytes(cursor), depth);
    }
    else if (kind == 'f')
    {
        read_float_put(read, cursor_bytes(cursor));
        mmgr_line_ch(read->out, '\n');
    }
    else
    {
        read_other_put(read, kind);
    }
}

// ---- the text ----

// Whether the first string of the file has no encoding, as those of XP and VX have none
static int read_bare(const RubyCursor *whole)
{
    const char *const encoded = EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = whole->file, .cap = whole->length,
                                           .other = "I\"", .other_len = 2u, .other_cap = 2u);
    return encoded == EMBED_NULL;
}

// The values of the file as statements. The marks have their cell
static void read_text_put(RubyRead *read)
{
    RubyCursor *const cursor = &read->cursor;
    unsigned int *const marks = read->marks;
    unsigned int from = 0u;
    cursor->at = 0u;
    mmgr_line_put(read->out, RUBY_FORMAT " " RUBY_NAME " " RUBY_EDITION " " RUBY_STRINGS " ");
    mmgr_line_put(read->out, read->bare ? RUBY_BARE "\n" : RUBY_UTF8 "\n");
    while ((cursor->failed == REDDO2D_READ) && (cursor->at < cursor->length) && mmgr_line_ok(read->out))
    {
        cursor->at += RUBY_VERSION_BYTES;
        read->objects = 0u;
        read->labels = 0u;
        read->symbols_count = 0u;
        read->marks = marks + from;
        mmgr_line_put(read->out, RUBY_VALUE);
        read_value_put(read, 0u);
        from += read->objects;
    }
    read->marks = marks;
}

// a note where the export of the text of `args` does not give each byte of the file again
static void read_trip_noted(const Reddo2dRubyTextCfg *args, unsigned long long from)
{
    PlatformText again;
    unsigned int line = 0u;
    const char *const text = platform_text_bytes(args->text_out);
    platform_text_begun(&again, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    const unsigned int answer = (text != EMBED_NULL)
                                    ? EMBED_CALL(reddo2d_ruby_text_exported, Reddo2dRubyTextCfg, .text = text + from,
                                                 // the text is below REDDO2D_FILE_BYTES, its bound
                                                 .length = (unsigned int)(platform_text_size(args->text_out) - from),
                                                 .text_out = &again, .owner = args->owner, .line_out = &line)
                                    : REDDO2D_NO_CELL;
    const char *const back = (answer == REDDO2D_READ) ? platform_text_bytes(&again) : EMBED_NULL;
    const int same = (back != EMBED_NULL) && (platform_text_size(&again) == args->length) &&
                     (EMBED_CALL(memor.cmp, MemoriaCfg, .src = back, .other = args->text, .bytes = args->length) == 0);
    if (!same && (args->notes_out != EMBED_NULL))
    {
        mmgr_line_put(&args->notes_out->line, "0: ");
        mmgr_line_put(&args->notes_out->line, command_line_message("reddo2d.note.bytes-differ"));
        mmgr_line_ch(&args->notes_out->line, '\n');
    }
    platform_text_ended(&again);
}

unsigned int reddo2d_ruby_text_imported(const Reddo2dRubyTextCfg *args)
{
    Reddo2dRules rules;
    void *ruled = EMBED_NULL;
    unsigned int line = 0u;
    RubyRead read = {.cursor = {args->text, args->length, 0u, REDDO2D_READ},
                     .rules = &rules,
                     .owner = args->owner,
                     .out = &args->text_out->line};
    *args->line_out = 0u;
    walk_file(&read);
    if (read.cursor.failed != REDDO2D_READ)
    {
        *args->line_out = read.cursor.at;
        return read.cursor.failed;
    }
    unsigned int answer = EMBED_CALL(reddo2d_rules.bundled, Reddo2dRulesCfg, .name = RUBY_NAME, .rules = &rules,
                                     .owner = args->owner, .cell_out = &ruled, .line_out = &line);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    const unsigned long long from = platform_text_size(args->text_out);
    // each object has a byte of the file at least, and thus the marks fit a size
    const embed_word marks = ((embed_word)read.objects_count + 1u) * EMBED_SIZEOF(unsigned int);
    const embed_word names = RUBY_SYMBOLS * EMBED_SIZEOF(StatementWord);
    unsigned char *const cell = (unsigned char *)g_platform_guard->temporary_buf_alloc(names + marks, args->owner);
    answer = (cell != EMBED_NULL) ? REDDO2D_READ : REDDO2D_NO_CELL;
    if (answer == REDDO2D_READ)
    {
        EMBED_CALL(memor.set, MemoriaCfg, .dst = cell, .val = 0, .bytes = names + marks);
        // a name begins with a pointer, and so the marks of 32 bits follow the names in line
        read.symbols = (StatementWord *)(void *)cell;
        read.marks = (unsigned int *)(void *)(cell + names);
        walk_file(&read);
        read.bare = read_bare(&read.cursor);
        read_text_put(&read);
        answer = read.cursor.failed;
        *args->line_out = (answer != REDDO2D_READ) ? read.cursor.at : 0u;
        answer = ((answer == REDDO2D_READ) && !mmgr_line_ok(read.out)) ? REDDO2D_TOO_LARGE : answer;
        g_platform_guard->buf_release(cell, args->owner);
    }
    if (answer == REDDO2D_READ)
    {
        read_trip_noted(args, from);
    }
    g_platform_guard->buf_release(ruled, args->owner);
    return answer;
}

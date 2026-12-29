// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// sprite_text_export.c: a sprite text as a file of Aseprite. Each statement becomes the chunk of its record, and the
// fields of the record in the ruleset give its bytes in their order. The size of a chunk, of a frame and of the file
// go in after their bytes are there.
//
// A statement with a key that its record does not have is a refusal, as the file has no place for that key
#include "codecs/deflate/deflate.h"
#include "sprite_text_internal.h"

const char *const sprite_type_words[SPRITE_TYPES] = {"mixed",  "bool",  "int8",   "uint8",  "int16", "uint16", "int32",
                                                     "uint32", "int64", "uint64", "fixed",  "float", "double", "string",
                                                     "point",  "size",  "rect",   "vector", "map",   "uuid"};
const unsigned char sprite_type_bytes[SPRITE_TYPES] = {0u, 1u, 1u, 1u, 2u, 2u, 4u, 4u, 8u, 8u};
static const StatementWords s_types = {sprite_type_words, SPRITE_TYPES};

// the bytes of a uuid, and the hex digits of a text
#define SPRITE_UUID 16u
static const char s_hex[] = "0123456789abcdefABCDEF";
// the blanks between the words of a row
static const char s_blanks[] = " \t";

// A statement of the text: its words, without the mark of its body. `used` counts the keys that a field took. `body` is
// 1 until a field takes the body
typedef struct
{
    StatementWord words[REDDO2D_WORDS];
    unsigned int count;
    unsigned int used;
    int body;
} SpriteStatement;

unsigned int sprite_text_rules(Reddo2dRules *rules, void **cell, const CellOwner *owner)
{
    unsigned int line = 0u;
    return EMBED_CALL(reddo2d_rules.bundled, Reddo2dRulesCfg, .name = "aseprite", .rules = rules, .owner = owner,
                      .cell_out = cell, .line_out = &line);
}

static int sprite_same(const char *one, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = one, .other = other, .cap = REDDO2D_RULE_BYTES) != 0;
}

const Reddo2dRuleRecord *sprite_record_at(const Reddo2dRules *rules, const char *at, const char *type)
{
    for (unsigned int record = 0u; record < rules->records_count; record += 1u)
    {
        if (sprite_same(rules->records[record].at, at) && sprite_same(rules->records[record].type, type))
        {
            return &rules->records[record];
        }
    }
    return EMBED_NULL;
}

const Reddo2dRuleRecord *sprite_record_named(const Reddo2dRules *rules, StatementWord name)
{
    for (unsigned int record = 0u; record < rules->records_count; record += 1u)
    {
        if (statement_word_is(name, rules->records[record].name) && (rules->records[record].type[0] == '\0'))
        {
            return &rules->records[record];
        }
    }
    return EMBED_NULL;
}

const Reddo2dRuleRecord *sprite_record_typed(const Reddo2dRules *rules, const char *name, double type)
{
    char word[REDDO2D_RULE_BYTES];
    VerbaLinea line = mmgr_line_over(word, EMBED_SIZEOF(word));
    // a type of a chunk has 2 bytes
    mmgr_line_decimal(&line, (embed_u64)type, 1u);
    (void)mmgr_line_finish(&line);
    for (unsigned int record = 0u; record < rules->records_count; record += 1u)
    {
        if (sprite_same(rules->records[record].name, name) && sprite_same(rules->records[record].type, word))
        {
            return &rules->records[record];
        }
    }
    return EMBED_NULL;
}

double sprite_value(const SpriteForm *form, const SpriteValues *values, const char *member)
{
    double value = 0.0;
    for (unsigned int at = 0u; (at < values->record->rules) && (at < SPRITE_FIELDS); at += 1u)
    {
        const Reddo2dRule *const rule = &form->rules->rules[values->record->first_rule + at];
        value =
            ((rule->statement == REDDO2D_RULE_FIELD) && sprite_same(rule->member, member)) ? values->value[at] : value;
    }
    return value;
}

int sprite_field_held(const SpriteForm *form, const SpriteValues *values, const Reddo2dRule *rule)
{
    if (rule->bits == 0u)
    {
        return 1;
    }
    const int above = sprite_same(rule->from, "above");
    const int header = sprite_same(rule->from, "header");
    // the flags of a chunk have 4 bytes at most
    const unsigned int value = above    ? values->above
                               : header ? form->flags
                                        : (unsigned int)sprite_value(form, values, rule->from);
    return (value & rule->bits) != 0u;
}

unsigned int sprite_number_bytes(unsigned int kind, int *sign)
{
    static const struct
    {
        unsigned int kind;
        unsigned int bytes;
        int sign;
    } s_numbers[] = {{REDDO2D_FIELD_UINT8, 1u, 0}, {REDDO2D_FIELD_INT16, 2u, 1},  {REDDO2D_FIELD_UINT16, 2u, 0},
                     {REDDO2D_FIELD_INT32, 4u, 1}, {REDDO2D_FIELD_UINT32, 4u, 0}, {REDDO2D_FIELD_FIXED32, 4u, 1}};
    unsigned int bytes = 0u;
    *sign = 0;
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_numbers) / EMBED_SIZEOF(s_numbers[0])); at += 1u)
    {
        const int is = s_numbers[at].kind == kind;
        bytes = is ? s_numbers[at].bytes : bytes;
        *sign = is ? s_numbers[at].sign : *sign;
    }
    return bytes;
}

// the `bytes` low bytes of `value` onto `out`, the lowest first
static void export_bytes_put(PlatformText *out, embed_u64 value, unsigned int bytes)
{
    for (unsigned int at = 0u; at < bytes; at += 1u)
    {
        // the mask keeps the 8 bits that a char holds
        mmgr_line_ch(&out->line, (char)(unsigned char)((value >> (8u * at)) & 0xffu));
    }
}

static void export_zeros_put(PlatformText *out, unsigned int count)
{
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        mmgr_line_ch(&out->line, '\0');
    }
}

// The bytes `value` of 4 bytes over those at the place `from` of `out`. The answer is REDDO2D_READ, or
// REDDO2D_TOO_LARGE for a text past its bound
static unsigned int export_size_put(PlatformText *out, unsigned long long from, unsigned long long value)
{
    unsigned char bytes[4];
    for (unsigned int at = 0u; at < EMBED_SIZEOF(bytes); at += 1u)
    {
        bytes[at] = (unsigned char)((value >> (8u * at)) & 0xffu);
    }
    const int fits = (value <= 0xffffffffULL) && mmgr_line_ok(&out->line);
    return (fits && platform_text_rewritten(out, from, bytes, EMBED_SIZEOF(bytes))) ? REDDO2D_READ : REDDO2D_TOO_LARGE;
}

// The next statement of `cursor` into `statement`. The answer is REDDO2D_READ, a refusal of the split, or
// REDDO2D_MARKUP at the end of the text
static unsigned int export_next(SpriteCursor *cursor, SpriteStatement *statement)
{
    statement->used = 0u;
    statement->count = 0u;
    statement->body = 0;
    while (cursor->at < cursor->length)
    {
        const StatementLine line = statement_line(cursor->text, cursor->length, cursor->at);
        cursor->line = line.at;
        cursor->at = line.next;
        const unsigned int answer = statement_words_split(line.text, line.length, statement->words, &statement->count);
        if (answer != REDDO2D_READ)
        {
            return answer;
        }
        if ((statement->count == 0u) || (statement->words[0].text[0] == ';'))
        {
            continue;
        }
        const StatementWord last = statement->words[statement->count - 1u];
        statement->body = (statement->count > 1u) && statement_word_is(last, SPRITE_BODY) && (last.text[-1] != '"');
        statement->count -= statement->body ? 1u : 0u;
        return REDDO2D_READ;
    }
    cursor->line = cursor->length;
    return REDDO2D_MARKUP;
}

// The count of the statements `name` of the body that `cursor` is in, into `count`. The cursor stays. The answer is
// REDDO2D_READ, or a refusal of a statement
static unsigned int export_counted(const SpriteCursor *cursor, const char *name, unsigned int *count)
{
    SpriteCursor ahead = *cursor;
    SpriteStatement statement;
    unsigned int depth = 0u;
    unsigned int answer = REDDO2D_READ;
    *count = 0u;
    int open = 1;
    while (open && (answer == REDDO2D_READ))
    {
        // a row has more words than a statement, and its first word is enough here
        const StatementLine line = statement_line(ahead.text, ahead.length, ahead.at);
        if (statement_begins(line, SPRITE_ROW))
        {
            ahead.at = line.next;
            continue;
        }
        answer = export_next(&ahead, &statement);
        const int ends = (answer == REDDO2D_READ) && statement_word_is(statement.words[0], SPRITE_END);
        open = !(ends && (depth == 0u));
        *count += ((answer == REDDO2D_READ) && (depth == 0u) && statement_word_is(statement.words[0], name)) ? 1u : 0u;
        depth = depth + (statement.body ? 1u : 0u) - ((ends && open) ? 1u : 0u);
    }
    return answer;
}

// The value of the key `key` of `statement` into `word`. 1, or 0 for a statement with no such key. A key counts as used
static int export_key_found(SpriteStatement *statement, const char *key, StatementWord *word)
{
    for (unsigned int at = 1u; (at + 1u) < statement->count; at += 2u)
    {
        if (statement_word_is(statement->words[at], key))
        {
            *word = statement->words[at + 1u];
            statement->used += 1u;
            return 1;
        }
    }
    return 0;
}

// The text `word` with its count of bytes, each entity as its byte. The answer is REDDO2D_READ, or REDDO2D_TEXT_LONG
static unsigned int export_name_put(PlatformText *out, StatementWord word)
{
    static const struct
    {
        const char *entity;
        unsigned int length;
        char byte;
    } s_entities[] = {{"&quot;", 6u, '"'}, {"&amp;", 5u, '&'}, {"&#10;", 5u, '\n'}, {"&#13;", 5u, '\r'}};
    const unsigned long long from = platform_text_size(out);
    unsigned int at = 0u;
    export_bytes_put(out, 0u, 2u);
    while (at < word.length)
    {
        // the span lies inside the word
        const unsigned int plain = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = word.text + at,
                                                            .cap = word.length - at, .other = "&");
        (void)mmgr_line_put_n(&out->line, word.text + at, plain);
        at += plain;
        if (at == word.length)
        {
            break;
        }
        unsigned int taken = 1u;
        char byte = '&';
        for (unsigned int each = 0u; each < (EMBED_SIZEOF(s_entities) / EMBED_SIZEOF(s_entities[0])); each += 1u)
        {
            const int is = ((word.length - at) >= s_entities[each].length) &&
                           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = word.text + at, .other = s_entities[each].entity,
                                       .bytes = s_entities[each].length) == 0);
            taken = is ? s_entities[each].length : taken;
            byte = is ? s_entities[each].byte : byte;
        }
        mmgr_line_ch(&out->line, byte);
        at += taken;
    }
    const unsigned long long length = platform_text_size(out) - from - 2ULL;
    const unsigned char bytes[2] = {(unsigned char)(length & 0xffu), (unsigned char)((length >> 8u) & 0xffu)};
    return ((length <= 0xffffULL) && platform_text_rewritten(out, from, bytes, EMBED_SIZEOF(bytes)))
               ? REDDO2D_READ
               : REDDO2D_TEXT_LONG;
}

// The hex digits of `word` as bytes onto `out`. The answer is their count, or REDDO2D_NONE for a word with another byte
// or an odd count of digits
static unsigned int export_hex_put(PlatformText *out, StatementWord word)
{
    const embed_word digits =
        EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = word.text, .cap = word.length, .other = s_hex);
    if ((digits != word.length) || ((word.length % 2u) != 0u))
    {
        return REDDO2D_NONE;
    }
    for (unsigned int at = 0u; at < word.length; at += 2u)
    {
        const char pair[3] = {word.text[at], word.text[at + 1u], '\0'};
        // two hex digits are 8 bits
        export_bytes_put(out, EMBED_CALL(cellul.to_ulong_in, TransfiguroCfg, .src = pair, .base = 16u), 1u);
    }
    return word.length / 2u;
}

// The word as a whole number of `bytes` bytes onto `out`, below 0 where `sign` is 1. The answer is REDDO2D_READ,
// REDDO2D_NUMBER, or REDDO2D_RANGE
static unsigned int export_whole_put(PlatformText *out, StatementWord word, unsigned int bytes, int sign)
{
    char digits[24];
    const unsigned int minus = ((word.length != 0u) && (word.text[0] == '-')) ? 1u : 0u;
    const unsigned int length = word.length - minus;
    if ((length == 0u) || (length > 20u) ||
        (EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = word.text + minus, .cap = length, .other = "0123456789") !=
         length))
    {
        return REDDO2D_NUMBER;
    }
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = digits, .src = word.text + minus, .bytes = length);
    digits[length] = '\0';
    const embed_u64 value = EMBED_CALL(cellul.to_ulong, TransfiguroCfg, .src = digits);
    // the top of a number with no sign, and the most below 0 of one with a sign
    const embed_u64 top = (bytes == 8u) ? ~0ULL : ((1ULL << (8u * bytes)) - 1ULL);
    const embed_u64 low = (top >> 1u) + 1ULL;
    const int fits = sign ? (minus ? (value <= low) : (value < low)) : ((minus == 0u) && (value <= top));
    export_bytes_put(out, minus ? (0ULL - value) : value, bytes);
    return fits ? REDDO2D_READ : REDDO2D_RANGE;
}

// The word as a real number, which can have an exponent, into `value`. The answer is REDDO2D_READ, or REDDO2D_NUMBER
static unsigned int export_real_read(StatementWord word, double *value)
{
    char digits[64];
    if ((word.length == 0u) || (word.length >= EMBED_SIZEOF(digits)) ||
        (EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = word.text, .cap = word.length, .other = "+-.0123456789eE") !=
         word.length))
    {
        return REDDO2D_NUMBER;
    }
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = digits, .src = word.text, .bytes = word.length);
    digits[word.length] = '\0';
    const char *end = EMBED_NULL;
    *value = EMBED_CALL(cellul.to_double, TransfiguroCfg, .src = digits, .end = &end);
    return (end == (digits + word.length)) ? REDDO2D_READ : REDDO2D_NUMBER;
}

// The word as a number of 16.16 onto `out`, with its value into `value`. The answer is as above
static unsigned int export_fixed_put(PlatformText *out, StatementWord word, double *value)
{
    const unsigned int answer = export_real_read(word, value);
    const double fixed = *value * 65536.0;
    const int fits = (fixed >= -2147483648.0) && (fixed <= 2147483647.0);
    // the comparison comes first, and a number between two steps takes the nearer one
    const long long whole = fits ? (long long)(fixed + ((fixed < 0.0) ? -0.5 : 0.5)) : 0LL;
    export_bytes_put(out, (embed_u64)whole, 4u);
    return (answer != REDDO2D_READ) ? answer : (fits ? REDDO2D_READ : REDDO2D_RANGE);
}

// The rows of the body that `cursor` is in as bytes onto `out`: hex digits, or whole numbers of 4 bytes where `whole`
// is
// 1. The cursor goes past the `end` of the body. The answer is REDDO2D_READ, or a refusal
static unsigned int export_rows_put(SpriteCursor *cursor, PlatformText *out, int whole)
{
    unsigned int answer = REDDO2D_READ;
    while ((answer == REDDO2D_READ) && (cursor->at < cursor->length))
    {
        const StatementLine line = statement_line(cursor->text, cursor->length, cursor->at);
        cursor->line = line.at;
        cursor->at = line.next;
        if (line.length == 0u)
        {
            continue;
        }
        if (!statement_begins(line, SPRITE_ROW))
        {
            return statement_begins(line, SPRITE_END) ? REDDO2D_READ : REDDO2D_UNKNOWN;
        }
        unsigned int at = EMBED_SIZEOF(SPRITE_ROW) - 1u;
        // a word is a step, and a row has more of them than a statement
        while (answer == REDDO2D_READ)
        {
            // each span lies inside the line
            at += (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = line.text + at, .cap = line.length - at,
                                           .other = s_blanks);
            if (at == line.length)
            {
                break;
            }
            const StatementWord word = {
                line.text + at, (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = line.text + at,
                                                         .cap = line.length - at, .other = s_blanks)};
            answer = whole ? export_whole_put(out, word, 4u, 0)
                           : ((export_hex_put(out, word) == REDDO2D_NONE) ? REDDO2D_NUMBER : REDDO2D_READ);
            at += word.length;
        }
    }
    return (answer == REDDO2D_READ) ? REDDO2D_MARKUP : answer;
}

// The `bytes` bytes of an image from the rows of the body of `statement`, packed by zlib where `packed` is 1. The
// answer is REDDO2D_READ, or a refusal. It is REDDO2D_RANGE for another count of bytes
static unsigned int export_image_put(const SpriteForm *form, SpriteCursor *cursor, SpriteStatement *statement,
                                     PlatformText *out, double bytes, int whole, int packed)
{
    if (bytes >= (double)REDDO2D_FILE_BYTES)
    {
        return REDDO2D_TOO_LARGE;
    }
    PlatformText rows;
    platform_text_begun(&rows, REDDO2D_FILE_BYTES, platform_owner_place(form->owner), PLATFORM_TIER_MOVABLE);
    unsigned int answer = statement->body ? export_rows_put(cursor, &rows, whole) : REDDO2D_READ;
    statement->body = 0;
    const unsigned long long size = platform_text_size(&rows);
    answer = ((answer == REDDO2D_READ) && ((double)size != bytes)) ? REDDO2D_RANGE : answer;
    const char *const raw = (answer == REDDO2D_READ) ? platform_text_bytes(&rows) : EMBED_NULL;
    answer = ((answer == REDDO2D_READ) && (raw == EMBED_NULL)) ? REDDO2D_NO_CELL : answer;
    if ((answer == REDDO2D_READ) && !packed)
    {
        // the rows are below REDDO2D_FILE_BYTES, which a size holds
        (void)mmgr_line_put_n(&out->line, raw, (embed_word)size);
    }
    if ((answer == REDDO2D_READ) && packed)
    {
        // the bound is that of compressBound of zlib for its own settings
        const unsigned long long room = size + (size >> 12u) + (size >> 14u) + (size >> 25u) + 13ULL;
        unsigned char *const cell =
            (unsigned char *)g_platform_guard->temporary_buf_alloc((embed_word)room, form->owner);
        // a char and an unsigned char have the same bytes. Aseprite takes the level of zlib by itself, which is 6
        const long long made =
            (cell == EMBED_NULL)
                ? ENGINE_BYTES_ERROR
                : deflate_zlib_encode(&(DeflateZlibRequest){.in = (const unsigned char *)raw,
                                                            .in_bytes = size,
                                                            .out = cell,
                                                            .out_capacity = room,
                                                            .recipe = {6u, 8u, 15u, DEFLATE_ZLIB_DEFAULT}});
        answer = (made < 0LL) ? REDDO2D_NO_CELL : REDDO2D_READ;
        // a count that is not an error is not negative
        (void)mmgr_line_put_n(&out->line, (const char *)cell, (made < 0LL) ? 0u : (embed_word)made);
        if (cell != EMBED_NULL)
        {
            g_platform_guard->buf_release(cell, form->owner);
        }
    }
    platform_text_ended(&rows);
    return answer;
}

static unsigned int export_record_put(const SpriteForm *form, SpriteCursor *cursor, SpriteStatement *statement,
                                      SpriteValues *values, PlatformText *out);

// The statements of the body of `statement`, each by the record `name`, up to its `end`. The answer is REDDO2D_READ, or
// a refusal
static unsigned int export_records_put(const SpriteForm *form, SpriteCursor *cursor, SpriteStatement *statement,
                                       const char *name, unsigned int above, PlatformText *out)
{
    // the name of a record is a text of the ruleset with a 0 at its end
    const StatementWord word = {
        name, (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = name, .cap = REDDO2D_RULE_BYTES)};
    const Reddo2dRuleRecord *const record = sprite_record_named(form->rules, word);
    unsigned int answer = (record != EMBED_NULL) ? REDDO2D_READ : REDDO2D_UNKNOWN;
    int open = statement->body;
    statement->body = 0;
    while (open && (answer == REDDO2D_READ))
    {
        SpriteStatement inside;
        answer = export_next(cursor, &inside);
        open = (answer == REDDO2D_READ) && !statement_word_is(inside.words[0], SPRITE_END);
        if (open)
        {
            SpriteValues values = {.record = record, .above = above};
            answer = statement_word_is(inside.words[0], name) ? export_record_put(form, cursor, &inside, &values, out)
                                                              : REDDO2D_UNKNOWN;
        }
    }
    return answer;
}

static unsigned int export_properties_put(SpriteCursor *cursor, PlatformText *out, unsigned int depth);

// The value of the type `type` from the word `first` of `statement` on. A vector and a map have their elements in the
// body. The answer is REDDO2D_READ, or a refusal
static unsigned int export_value_put(SpriteCursor *cursor, SpriteStatement *statement, unsigned int type,
                                     unsigned int first, PlatformText *out, unsigned int depth)
{
    static const unsigned char s_words[SPRITE_TYPES] = {0u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u, 1u,
                                                        1u, 1u, 1u, 1u, 2u, 2u, 4u, 1u, 0u, 1u};
    const StatementWord *const words = &statement->words[first];
    if ((depth >= SPRITE_DEPTH) || ((first + s_words[type]) != statement->count))
    {
        return (depth >= SPRITE_DEPTH) ? REDDO2D_TABLE_FULL : REDDO2D_WORD_COUNT;
    }
    double number = 0.0;
    unsigned int answer = REDDO2D_READ;
    switch (type)
    {
    case SPRITE_TYPE_BOOL:
        answer = statement_truth(words[0], &number);
        export_bytes_put(out, (number != 0.0) ? 1u : 0u, 1u);
        return answer;
    case SPRITE_TYPE_FIXED:
        return export_fixed_put(out, words[0], &number);
    case SPRITE_TYPE_FLOAT:
    case SPRITE_TYPE_DOUBLE: {
        answer = export_real_read(words[0], &number);
        // the text has the digits that give the same number back
        const float narrow = (float)number;
        embed_u32 low = 0u;
        embed_u64 wide = 0u;
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &low, .src = &narrow, .bytes = EMBED_SIZEOF(low));
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &wide, .src = &number, .bytes = EMBED_SIZEOF(wide));
        export_bytes_put(out, (type == SPRITE_TYPE_FLOAT) ? low : wide, (type == SPRITE_TYPE_FLOAT) ? 4u : 8u);
        return answer;
    }
    case SPRITE_TYPE_STRING:
        return export_name_put(out, words[0]);
    case SPRITE_TYPE_POINT:
    case SPRITE_TYPE_SIZE:
    case SPRITE_TYPE_RECT:
        for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < s_words[type]); at += 1u)
        {
            answer = export_whole_put(out, words[at], 4u, 1);
        }
        return answer;
    case SPRITE_TYPE_UUID:
        return (export_hex_put(out, words[0]) == SPRITE_UUID) ? REDDO2D_READ : REDDO2D_NUMBER;
    case SPRITE_TYPE_MAP: {
        const int body = statement->body;
        statement->body = 0;
        export_bytes_put(out, 0u, body ? 0u : 4u);
        return body ? export_properties_put(cursor, out, depth + 1u) : REDDO2D_READ;
    }
    case SPRITE_TYPE_VECTOR:
        break;
    default: {
        // the odd types have no sign, and the first of the numbers is 2
        const int sign = (type % 2u) == 0u;
        return export_whole_put(out, words[0], sprite_type_bytes[type], sign);
    }
    }
    unsigned int each = 0u;
    unsigned int count = 0u;
    answer = statement_code(words[0], &s_types, &each);
    answer = ((answer == REDDO2D_READ) && statement->body) ? export_counted(cursor, SPRITE_ITEM, &count) : answer;
    export_bytes_put(out, count, 4u);
    export_bytes_put(out, each, 2u);
    int open = statement->body;
    statement->body = 0;
    while (open && (answer == REDDO2D_READ))
    {
        SpriteStatement item;
        answer = export_next(cursor, &item);
        open = (answer == REDDO2D_READ) && !statement_word_is(item.words[0], SPRITE_END);
        if (!open)
        {
            continue;
        }
        unsigned int own = each;
        const int mixed = each == SPRITE_TYPE_MIXED;
        answer = statement_word_is(item.words[0], SPRITE_ITEM) ? REDDO2D_READ : REDDO2D_UNKNOWN;
        if ((answer == REDDO2D_READ) && mixed)
        {
            answer = (item.count > 1u) ? statement_code(item.words[1], &s_types, &own) : REDDO2D_WORD_COUNT;
            export_bytes_put(out, own, 2u);
        }
        answer =
            (answer == REDDO2D_READ) ? export_value_put(cursor, &item, own, mixed ? 2u : 1u, out, depth + 1u) : answer;
    }
    return answer;
}

// The properties of the body that `cursor` is in: their count, and each with its name, its type and its value. The
// answer is REDDO2D_READ, or a refusal
static unsigned int export_properties_put(SpriteCursor *cursor, PlatformText *out, unsigned int depth)
{
    unsigned int count = 0u;
    unsigned int answer = export_counted(cursor, SPRITE_PROPERTY, &count);
    export_bytes_put(out, count, 4u);
    int open = 1;
    while (open && (answer == REDDO2D_READ))
    {
        SpriteStatement property;
        unsigned int type = 0u;
        answer = export_next(cursor, &property);
        open = (answer == REDDO2D_READ) && !statement_word_is(property.words[0], SPRITE_END);
        if (!open)
        {
            continue;
        }
        answer = statement_word_is(property.words[0], SPRITE_PROPERTY)
                     ? ((property.count > 2u) ? statement_code(property.words[2], &s_types, &type) : REDDO2D_WORD_COUNT)
                     : REDDO2D_UNKNOWN;
        answer = (answer == REDDO2D_READ) ? export_name_put(out, property.words[1]) : answer;
        export_bytes_put(out, type, 2u);
        answer = (answer == REDDO2D_READ) ? export_value_put(cursor, &property, type, 3u, out, depth) : answer;
    }
    return answer;
}

// The maps of properties of the body of `statement`, with the count of their bytes and of the maps before them. The
// answer is REDDO2D_READ, or a refusal
static unsigned int export_maps_put(SpriteCursor *cursor, SpriteStatement *statement, PlatformText *out)
{
    const unsigned long long from = platform_text_size(out);
    unsigned int count = 0u;
    unsigned int answer = statement->body ? export_counted(cursor, SPRITE_PROPERTIES, &count) : REDDO2D_READ;
    export_bytes_put(out, 0u, 4u);
    export_bytes_put(out, count, 4u);
    int open = statement->body;
    statement->body = 0;
    while (open && (answer == REDDO2D_READ))
    {
        SpriteStatement map;
        answer = export_next(cursor, &map);
        open = (answer == REDDO2D_READ) && !statement_word_is(map.words[0], SPRITE_END);
        if (!open)
        {
            continue;
        }
        answer = !statement_word_is(map.words[0], SPRITE_PROPERTIES) ? REDDO2D_UNKNOWN
                 : (map.count != 2u)                                 ? REDDO2D_WORD_COUNT
                                                                     : export_whole_put(out, map.words[1], 4u, 0);
        export_bytes_put(out, 0u, map.body ? 0u : 4u);
        answer = ((answer == REDDO2D_READ) && map.body) ? export_properties_put(cursor, out, 0u) : answer;
    }
    return (answer == REDDO2D_READ) ? export_size_put(out, from, platform_text_size(out) - from) : answer;
}

// The number of the field at the place `at` of the record of `values`, from its key, its words and its flags. The
// answer is REDDO2D_READ, or a refusal
static unsigned int export_number_put(const SpriteForm *form, SpriteStatement *statement, SpriteValues *values,
                                      unsigned int at, PlatformText *out)
{
    const Reddo2dRule *const rules = &form->rules->rules[values->record->first_rule];
    const Reddo2dRule *const rule = &rules[at];
    StatementWord word = {"", 0u};
    double value = rule->fallback;
    unsigned int answer = REDDO2D_READ;
    int sign = 0;
    const unsigned int bytes = sprite_number_bytes(rule->kind, &sign);
    int coded = 0;
    if (export_key_found(statement, rule->member, &word))
    {
        for (unsigned int row = at + 1u; (row < values->record->rules) && (rules[row].statement == REDDO2D_RULE_CODE);
             row += 1u)
        {
            const int is = statement_word_is(word, rules[row].member);
            value = is ? (double)rules[row].bits : value;
            coded = coded || is;
        }
        answer = coded ? REDDO2D_READ : export_real_read(word, &value);
    }
    unsigned int flags = 0u;
    for (unsigned int row = at + 1u; (row < values->record->rules) && (rules[row].statement == REDDO2D_RULE_FLAG);
         row += 1u)
    {
        double truth = 0.0;
        const unsigned int used = statement->used;
        const int given = export_key_found(statement, rules[row].member, &word);
        if (rules[row].kind == REDDO2D_TEST_GIVEN)
        {
            // the key is of a field of its own, which counts it
            statement->used = used;
            const int body = sprite_same(rules[row].member, SPRITE_PROPERTIES) && statement->body;
            flags |= (given || body) ? rules[row].bits : 0u;
            continue;
        }
        answer = (given && (answer == REDDO2D_READ)) ? statement_truth(word, &truth) : answer;
        flags |= (truth != 0.0) ? rules[row].bits : 0u;
    }
    if (rule->kind == REDDO2D_FIELD_FIXED32)
    {
        const double fixed = value * 65536.0;
        const int fits = (fixed >= -2147483648.0) && (fixed <= 2147483647.0);
        // the comparison comes first, and a number between two steps takes the nearer one
        export_bytes_put(out, (embed_u64)(fits ? (long long)(fixed + ((fixed < 0.0) ? -0.5 : 0.5)) : 0LL), bytes);
        values->value[at] = value;
        return (answer != REDDO2D_READ) ? answer : (fits ? REDDO2D_READ : REDDO2D_RANGE);
    }
    const double top = (bytes == 1u) ? 256.0 : ((bytes == 2u) ? 65536.0 : 4294967296.0);
    const double low = sign ? (-top / 2.0) : 0.0;
    const double most = sign ? (top / 2.0) : top;
    const int fits = (value >= low) && (value < most);
    // the comparison comes first, and a field has 4 bytes at most
    const long long whole = fits ? (long long)value : 0LL;
    values->value[at] = (double)(whole | (long long)flags);
    export_bytes_put(out, (embed_u64)(whole | (long long)flags), bytes);
    return (answer != REDDO2D_READ) ? answer : ((fits && ((double)whole == value)) ? REDDO2D_READ : REDDO2D_RANGE);
}

// The records of the field `rule` with their count before them: in 2 or 4 bytes, or none for a field that has its count
// elsewhere. The answer is REDDO2D_READ, or a refusal
static unsigned int export_many_put(const SpriteForm *form, SpriteCursor *cursor, SpriteStatement *statement,
                                    const SpriteValues *values, const Reddo2dRule *rule, PlatformText *out)
{
    unsigned int count = 0u;
    const int counted = (rule->kind == REDDO2D_FIELD_MANY16) || (rule->kind == REDDO2D_FIELD_MANY32);
    const unsigned int answer =
        (counted && statement->body) ? export_counted(cursor, rule->other, &count) : REDDO2D_READ;
    if (counted)
    {
        const unsigned int bytes = (rule->kind == REDDO2D_FIELD_MANY16) ? 2u : 4u;
        export_bytes_put(out, count, bytes);
        // the zeros after a count are far below an unsigned int
        export_zeros_put(out, (unsigned int)rule->more);
        if ((bytes == 2u) && (count > 0xffffu))
        {
            return REDDO2D_TOO_LARGE;
        }
    }
    // the flags of a chunk have 4 bytes at most
    const unsigned int above = (unsigned int)sprite_value(form, values, "flags");
    return (answer == REDDO2D_READ) ? export_records_put(form, cursor, statement, rule->other, above, out) : answer;
}

// The colors of the body of `statement` with their count in one byte, 0 for 256. The answer is REDDO2D_READ, or a
// refusal
static unsigned int export_colors_put(SpriteCursor *cursor, SpriteStatement *statement, PlatformText *out)
{
    const unsigned long long from = platform_text_size(out);
    export_bytes_put(out, 0u, 1u);
    const unsigned int answer = statement->body ? export_rows_put(cursor, out, 0) : REDDO2D_READ;
    statement->body = 0;
    const unsigned long long bytes = platform_text_size(out) - from - 1ULL;
    if ((answer != REDDO2D_READ) || ((bytes % 3ULL) != 0ULL) || (bytes == 0ULL) || (bytes > 768ULL))
    {
        return (answer != REDDO2D_READ) ? answer : REDDO2D_RANGE;
    }
    // the bound above holds the count to 256, and 256 is 0 here
    const unsigned char count = (unsigned char)((bytes / 3ULL) & 0xffu);
    return platform_text_rewritten(out, from, &count, 1ULL) ? REDDO2D_READ : REDDO2D_TOO_LARGE;
}

// The field at the place `at` of the record of `values`, which is no number. The answer is REDDO2D_READ, or a refusal
static unsigned int export_field_put(const SpriteForm *form, SpriteCursor *cursor, SpriteStatement *statement,
                                     SpriteValues *values, unsigned int at, PlatformText *out)
{
    const Reddo2dRule *const rule = &form->rules->rules[values->record->first_rule + at];
    const double width = sprite_value(form, values, "width");
    const double height = sprite_value(form, values, "height");
    StatementWord word = {"", 0u};
    unsigned int count = 0u;
    unsigned int answer = REDDO2D_READ;
    switch (rule->kind)
    {
    case REDDO2D_FIELD_NAME16:
        (void)export_key_found(statement, rule->member, &word);
        return export_name_put(out, word);
    case REDDO2D_FIELD_ZERO:
        if (export_key_found(statement, rule->member, &word))
        {
            return ((double)export_hex_put(out, word) == rule->more) ? REDDO2D_READ : REDDO2D_RANGE;
        }
        // the zeros of a field are far below an unsigned int
        export_zeros_put(out, (unsigned int)rule->more);
        return REDDO2D_READ;
    case REDDO2D_FIELD_RGBA32:
    case REDDO2D_FIELD_RGB24:
    case REDDO2D_FIELD_UUID: {
        const unsigned int bytes = (rule->kind == REDDO2D_FIELD_RGBA32)  ? 4u
                                   : (rule->kind == REDDO2D_FIELD_RGB24) ? 3u
                                                                         : SPRITE_UUID;
        if (!export_key_found(statement, rule->member, &word))
        {
            export_zeros_put(out, bytes);
            return REDDO2D_READ;
        }
        return (export_hex_put(out, word) == bytes) ? REDDO2D_READ : REDDO2D_NUMBER;
    }
    case REDDO2D_FIELD_MANY16:
    case REDDO2D_FIELD_MANY32:
    case REDDO2D_FIELD_LISTED:
    case REDDO2D_FIELD_RANGED:
        return export_many_put(form, cursor, statement, values, rule, out);
    case REDDO2D_FIELD_COUNT32:
    case REDDO2D_FIELD_LAST32:
        answer = statement->body ? export_counted(cursor, rule->other, &count) : REDDO2D_READ;
        values->value[at] = (rule->kind == REDDO2D_FIELD_COUNT32)
                                ? (double)count
                                : ((sprite_value(form, values, "first") + count) - 1.0);
        // a range with no record ends before 0, and its bits go out as those of the file
        export_bytes_put(out, (embed_u64)(long long)values->value[at], 4u);
        return answer;
    case REDDO2D_FIELD_PACKED8:
        return export_colors_put(cursor, statement, out);
    case REDDO2D_FIELD_BLOB32: {
        const unsigned long long from = platform_text_size(out);
        export_bytes_put(out, 0u, 4u);
        answer = statement->body ? export_rows_put(cursor, out, 0) : REDDO2D_READ;
        statement->body = 0;
        return (answer == REDDO2D_READ) ? export_size_put(out, from, platform_text_size(out) - from - 4ULL) : answer;
    }
    case REDDO2D_FIELD_RAW:
    case REDDO2D_FIELD_PIXELS:
        return export_image_put(form, cursor, statement, out, width * height * form->pixel, 0,
                                rule->kind == REDDO2D_FIELD_PIXELS);
    case REDDO2D_FIELD_TILES:
        return export_image_put(form, cursor, statement, out, width * height * 4.0, 1, 1);
    case REDDO2D_FIELD_TILESET: {
        const double bytes = sprite_value(form, values, "tileWidth") * sprite_value(form, values, "tileHeight") *
                             sprite_value(form, values, "count") * form->pixel;
        const unsigned long long from = platform_text_size(out);
        export_bytes_put(out, 0u, 4u);
        answer = export_image_put(form, cursor, statement, out, bytes, 0, 1);
        return (answer == REDDO2D_READ) ? export_size_put(out, from, platform_text_size(out) - from - 4ULL) : answer;
    }
    case REDDO2D_FIELD_PROPERTIES:
        return export_maps_put(cursor, statement, out);
    default:
        return REDDO2D_UNKNOWN;
    }
}

// The fields of the record of `values` in their order. The answer is REDDO2D_READ, or a refusal
static unsigned int export_fields_put(const SpriteForm *form, SpriteCursor *cursor, SpriteStatement *statement,
                                      SpriteValues *values, PlatformText *out)
{
    unsigned int answer = (values->record->rules <= SPRITE_FIELDS) ? REDDO2D_READ : REDDO2D_TABLE_FULL;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < values->record->rules); at += 1u)
    {
        const Reddo2dRule *const rule = &form->rules->rules[values->record->first_rule + at];
        int sign = 0;
        if ((rule->statement != REDDO2D_RULE_FIELD) || !sprite_field_held(form, values, rule))
        {
            continue;
        }
        if (rule->kind == REDDO2D_FIELD_TYPED)
        {
            SpriteValues typed = {
                .record = sprite_record_typed(form->rules, values->record->name, sprite_value(form, values, "type"))};
            return (typed.record != EMBED_NULL) ? export_fields_put(form, cursor, statement, &typed, out)
                                                : REDDO2D_UNKNOWN;
        }
        answer = (sprite_number_bytes(rule->kind, &sign) != 0u)
                     ? export_number_put(form, statement, values, at, out)
                     : export_field_put(form, cursor, statement, values, at, out);
    }
    return answer;
}

// The statement `statement` by the record of `values`, and its body. The answer is REDDO2D_READ, or a refusal. It is
// REDDO2D_UNKNOWN for a key or a body that no field takes
static unsigned int export_record_put(const SpriteForm *form, SpriteCursor *cursor, SpriteStatement *statement,
                                      SpriteValues *values, PlatformText *out)
{
    const unsigned int line = cursor->line;
    if ((statement->count % 2u) == 0u)
    {
        return REDDO2D_WORD_COUNT;
    }
    const unsigned int answer = export_fields_put(form, cursor, statement, values, out);
    const int whole = (statement->used == ((statement->count - 1u) / 2u)) && !statement->body;
    // a key that no field takes is a refusal of the line of the statement
    cursor->line = ((answer == REDDO2D_READ) && !whole) ? line : cursor->line;
    return (answer != REDDO2D_READ) ? answer : (whole ? REDDO2D_READ : REDDO2D_UNKNOWN);
}

// the chunk `chunk <type>` as the bytes of its rows onto `out`: the answer
static unsigned int export_bare_put(SpriteCursor *cursor, SpriteStatement *statement, PlatformText *out)
{
    double type = 0.0;
    const unsigned int answer =
        (statement->count == 2u) ? statement_color(statement->words[1], 4u, &type) : REDDO2D_WORD_COUNT;
    // 4 hex digits are 16 bits
    export_bytes_put(out, (embed_u64)type, 2u);
    return ((answer == REDDO2D_READ) && statement->body) ? export_rows_put(cursor, out, 0) : answer;
}

// The statement `statement` as a chunk with its size and its type onto `out`. The answer is REDDO2D_READ, or a refusal
static unsigned int export_chunk_put(const SpriteForm *form, SpriteCursor *cursor, SpriteStatement *statement,
                                     PlatformText *out)
{
    const unsigned long long from = platform_text_size(out);
    const Reddo2dRuleRecord *const record = sprite_record_named(form->rules, statement->words[0]);
    unsigned int answer = REDDO2D_READ;
    export_bytes_put(out, 0u, 4u);
    if (statement_word_is(statement->words[0], SPRITE_CHUNK))
    {
        answer = export_bare_put(cursor, statement, out);
    }
    else
    {
        // a record of a chunk has the 4 hex digits of its type
        const int coded = (record != EMBED_NULL) &&
                          (EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = record->at, .cap = REDDO2D_RULE_BYTES,
                                      .other = s_hex) == 4u) &&
                          (record->at[4] == '\0');
        if (!coded)
        {
            return REDDO2D_UNKNOWN;
        }
        SpriteValues values = {.record = record};
        export_bytes_put(out, EMBED_CALL(cellul.to_ulong_in, TransfiguroCfg, .src = record->at, .base = 16u), 2u);
        answer = export_record_put(form, cursor, statement, &values, out);
    }
    return (answer == REDDO2D_READ) ? export_size_put(out, from, platform_text_size(out) - from) : answer;
}

unsigned int sprite_chunk_exported(const SpriteForm *form, SpriteCursor *cursor, PlatformText *out)
{
    SpriteStatement statement;
    const unsigned int answer = export_next(cursor, &statement);
    return (answer == REDDO2D_READ) ? export_chunk_put(form, cursor, &statement, out) : answer;
}

unsigned int sprite_head_exported(const SpriteForm *form, SpriteCursor *cursor, const char *at, PlatformText *out,
                                  SpriteValues *values, int *body)
{
    SpriteStatement statement;
    const unsigned int answer = export_next(cursor, &statement);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    EMBED_CALL(memor.set, MemoriaCfg, .dst = values, .val = 0, .bytes = EMBED_SIZEOF(*values));
    values->record = sprite_record_at(form->rules, at, "");
    if ((values->record == EMBED_NULL) || !statement_word_is(statement.words[0], values->record->name))
    {
        return REDDO2D_NO_HEAD;
    }
    *body = statement.body;
    statement.body = 0;
    return export_record_put(form, cursor, &statement, values, out);
}

// The frame that is next in `cursor` with its chunks onto `out`. The answer is REDDO2D_READ, or a refusal. Where the
// body of the sprite ends in place of a frame, `open` becomes 0
static unsigned int export_frame_put(const SpriteForm *form, SpriteCursor *cursor, PlatformText *out, int *open)
{
    SpriteCursor ahead = *cursor;
    SpriteStatement statement;
    unsigned int answer = export_next(&ahead, &statement);
    if ((answer != REDDO2D_READ) || statement_word_is(statement.words[0], SPRITE_END))
    {
        *cursor = ahead;
        *open = 0;
        return answer;
    }
    const unsigned long long from = platform_text_size(out);
    SpriteValues values;
    int body = 0;
    export_bytes_put(out, 0u, 4u);
    export_bytes_put(out, SPRITE_FRAME_MARK, 2u);
    export_bytes_put(out, 0u, 2u);
    answer = sprite_head_exported(form, cursor, "frame", out, &values, &body);
    // a statement of another name in the sprite is one that the format does not have
    answer = (answer == REDDO2D_NO_HEAD) ? REDDO2D_UNKNOWN : answer;
    export_bytes_put(out, 0u, 4u);
    unsigned int chunks = 0u;
    while (body && (answer == REDDO2D_READ))
    {
        answer = export_next(cursor, &statement);
        body = (answer == REDDO2D_READ) && !statement_word_is(statement.words[0], SPRITE_END);
        answer = body ? export_chunk_put(form, cursor, &statement, out) : answer;
        chunks += body ? 1u : 0u;
    }
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    const unsigned int old = (chunks < SPRITE_CHUNKS_OLD) ? chunks : SPRITE_CHUNKS_OLD;
    const unsigned char bytes[2] = {(unsigned char)(old & 0xffu), (unsigned char)(old >> 8u)};
    const int put = mmgr_line_ok(&out->line) && platform_text_rewritten(out, from + 6ULL, bytes, EMBED_SIZEOF(bytes));
    answer = put ? export_size_put(out, from + 12ULL, chunks) : REDDO2D_TOO_LARGE;
    return (answer == REDDO2D_READ) ? export_size_put(out, from, platform_text_size(out) - from) : answer;
}

// The whole text of `cursor` onto `out`. The answer is REDDO2D_READ, or a refusal
static unsigned int export_file_put(SpriteForm *form, SpriteCursor *cursor, PlatformText *out)
{
    const unsigned long long from = platform_text_size(out);
    SpriteValues values;
    int open = 0;
    export_bytes_put(out, 0u, 4u);
    export_bytes_put(out, SPRITE_FILE_MARK, 2u);
    export_bytes_put(out, 0u, 2u);
    unsigned int answer = sprite_head_exported(form, cursor, "header", out, &values, &open);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    // the depth and the flags of a header have 4 bytes at most
    const unsigned int depth = (unsigned int)sprite_value(form, &values, "depth");
    form->pixel = depth / 8u;
    form->flags = (unsigned int)sprite_value(form, &values, "flags");
    if ((depth != 8u) && (depth != 16u) && (depth != 32u))
    {
        return REDDO2D_RANGE;
    }
    unsigned int frames = 0u;
    while (open && (answer == REDDO2D_READ))
    {
        answer = export_frame_put(form, cursor, out, &open);
        frames += open ? 1u : 0u;
    }
    if ((answer != REDDO2D_READ) || (frames > 0xffffu))
    {
        return (answer != REDDO2D_READ) ? answer : REDDO2D_TOO_LARGE;
    }
    const unsigned char bytes[2] = {(unsigned char)(frames & 0xffu), (unsigned char)(frames >> 8u)};
    const int put = mmgr_line_ok(&out->line) && platform_text_rewritten(out, from + 6ULL, bytes, EMBED_SIZEOF(bytes));
    return put ? export_size_put(out, from, platform_text_size(out) - from) : REDDO2D_TOO_LARGE;
}

unsigned int reddo2d_sprite_text_exported(const Reddo2dSpriteTextCfg *args)
{
    Reddo2dRules rules;
    void *cell = EMBED_NULL;
    *args->line_out = 0u;
    unsigned int answer = sprite_text_rules(&rules, &cell, args->owner);
    if (answer == REDDO2D_READ)
    {
        SpriteForm form = {.rules = &rules, .owner = args->owner};
        SpriteCursor cursor = {.text = args->text, .length = args->length};
        answer = export_file_put(&form, &cursor, args->text_out);
        // the text after the last statement has comments alone
        SpriteStatement statement;
        if ((answer == REDDO2D_READ) && (export_next(&cursor, &statement) != REDDO2D_MARKUP))
        {
            answer = REDDO2D_NO_HEAD;
        }
        const Reddo2dXml text = {.text = args->text, .length = args->length};
        *args->line_out = (answer != REDDO2D_READ)
                              ? EMBED_CALL(reddo2d_xml.line, Reddo2dXmlCfg, .xml_read = &text, .at = cursor.line)
                              : 0u;
    }
    if (cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(cell, args->owner);
    }
    return answer;
}

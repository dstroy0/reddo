// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// lcf_text_export.c: a text of reddo as a file of RPG Maker 2000 or 2003 (lcf_text.h).
//
// The file has the count of the bytes of a part before them. The export writes the bytes of a part first. Then it moves
// them up by the bytes of its number and its count, which go before them. Thus one cell has the whole file
#include "lcf_text_internal.h"

// The bytes of a file for each byte of its text at most. The shortest number of a text has a blank and a digit, and
// with its sign it has five bytes in the file
#define MAKE_GROWTH 3u
#define MAKE_LEAST 256u
// the bytes before a part at most: the number, the count and the value of its size, and then its own number and count
#define MAKE_HEAD (5u * LCF_NUMBER)

// An export on its way: its rules, and the text with the place of its next statement and the words of the last one.
// Then come the file so far, with its room
typedef struct
{
    const Reddo2dRules *rules;
    StatementWord text;
    unsigned int at;
    unsigned int number;
    unsigned int count;
    unsigned int depth;
    unsigned int answer;
    int body;
    char *file;
    unsigned int size;
    unsigned int room;
    StatementWord words[REDDO2D_WORDS];
} LcfMake;

static void make_refused(LcfMake *make, unsigned int answer)
{
    make->answer = (make->answer == REDDO2D_READ) ? answer : make->answer;
}

static int make_quoted(const LcfMake *make, unsigned int at)
{
    return (at < make->count) && (at != 0u) && (make->words[at].text[-1] == '"');
}

static int make_is(const LcfMake *make, unsigned int at, const char *word)
{
    return (at < make->count) && !make_quoted(make, at) && statement_word_is(make->words[at], word);
}

// The next statement of the text into `make`. A line with no word and a comment go by. The answer is 1, or 0 at the end
// of the text and after a refusal
static int make_next(LcfMake *make)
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
    make->body = is && (make->count > 1u) && make_is(make, make->count - 1u, LCF_BODY);
    make->count -= make->body ? 1u : 0u;
    return is;
}

// the next statement of a body: 1, or 0 at its `end`. A text with no `end` is a refusal
static int make_inside(LcfMake *make)
{
    const int more = make_next(make);
    make_refused(make, more ? REDDO2D_READ : REDDO2D_BLOCK);
    return more && !make_is(make, 0u, LCF_END);
}

// ---- the bytes ----

static void make_put(LcfMake *make, const char *bytes, unsigned int size)
{
    if (size > (make->room - make->size))
    {
        make_refused(make, REDDO2D_TOO_LARGE);
        return;
    }
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = make->file + make->size, .src = bytes, .bytes = size);
    make->size += size;
}

static void make_varint(LcfMake *make, unsigned int number)
{
    char bytes[LCF_NUMBER];
    const unsigned int count = lcf_number_bytes(number, bytes);
    make_put(make, bytes, count);
}

// the `size` bytes at `head` before the bytes of the file from `from` on
static void make_before(LcfMake *make, unsigned int from, const char *head, unsigned int size)
{
    const unsigned int part = make->size - from;
    if (size > (make->room - make->size))
    {
        make_refused(make, REDDO2D_TOO_LARGE);
        return;
    }
    EMBED_CALL(memor.move_up, MemoriaCfg, .dst = make->file + from + size, .src = make->file + from, .bytes = part);
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = make->file + from, .src = head, .bytes = size);
    make->size += size;
}

// the word at `at` as a whole number of 32 bits. One below 0 has its bits with the sign
static unsigned int make_whole(LcfMake *make, unsigned int at)
{
    double number = 0.0;
    const unsigned int read =
        ((at < make->count) && !make_quoted(make, at)) ? statement_number(make->words[at], &number) : REDDO2D_NUMBER;
    const int fits = (read == REDDO2D_READ) && (number >= -2147483648.0) && (number <= 4294967295.0);
    // the comparison comes first, and thus each cast holds the number
    const unsigned int whole = !fits ? 0u : ((number < 0.0) ? (unsigned int)(int)number : (unsigned int)number);
    const int same = fits && (((number < 0.0) ? (double)(int)whole : (double)whole) == number);
    make_refused(make, (at >= make->count) ? REDDO2D_WORD_COUNT
                                           : ((read != REDDO2D_READ) ? read : (same ? REDDO2D_READ : REDDO2D_RANGE)));
    return whole;
}

// The value of the hex digit `byte`, 16 for another byte
static unsigned int make_digit(char byte)
{
    static const char s_digits[] = "0123456789abcdef";
    const char *const digit =
        EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = s_digits, .cap = 16u, .byte = (embed_u8)byte);
    return (digit != EMBED_NULL) ? (unsigned int)(digit - s_digits) : 16u;
}

// the bytes of a text from the word `word`, with the byte of each entity
static void make_chars(LcfMake *make, StatementWord word)
{
    unsigned int at = 0u;
    while (at < word.length)
    {
        // the span lies inside the word
        const unsigned int plain = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = word.text + at,
                                                            .cap = word.length - at, .other = "&");
        make_put(make, word.text + at, plain);
        at += plain;
        if (at < word.length)
        {
            const char *const entity = word.text + at;
            const unsigned int left = word.length - at;
            const int quote =
                (left >= 6u) && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = entity, .other = "&quot;", .bytes = 6u) == 0);
            const int mark =
                (left >= 5u) && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = entity, .other = "&amp;", .bytes = 5u) == 0);
            const unsigned int high =
                ((left >= 5u) && (entity[1] == 'x') && (entity[4] == ';')) ? make_digit(entity[2]) : 16u;
            const unsigned int low = (high < 16u) ? make_digit(entity[3]) : 16u;
            // two digits fit a byte
            const char byte = quote ? '"' : ((low < 16u) ? (char)((high * 16u) + low) : '&');
            make_put(make, &byte, 1u);
            at += quote ? 6u : ((mark || (low < 16u)) ? 5u : 1u);
        }
    }
}

// a text with its count before it, from the word at `at`
static void make_text(LcfMake *make, unsigned int at)
{
    char bytes[LCF_NUMBER];
    const unsigned int from = make->size;
    if (!make_quoted(make, at))
    {
        make_refused(make, REDDO2D_WORD_COUNT);
        return;
    }
    make_chars(make, make->words[at]);
    const unsigned int size = lcf_number_bytes(make->size - from, bytes);
    make_before(make, from, bytes, size);
}

// ---- the forms ----

// The numbers of the statement from the word `at` on, each with `bytes` bytes, or as a number of the file with 0
static void make_numbers(LcfMake *make, unsigned int at, unsigned int bytes)
{
    for (unsigned int each = at; (make->answer == REDDO2D_READ) && (each < make->count); each += 1u)
    {
        const unsigned int number = make_whole(make, each);
        // the cast keeps the 32 bits
        const int own = (int)number;
        const int fits = (bytes == 1u) ? (number < 256u) : ((bytes != 2u) || ((own >= -32768) && (own <= 32767)));
        make_refused(make, fits ? REDDO2D_READ : REDDO2D_RANGE);
        if (bytes == 0u)
        {
            make_varint(make, number);
            continue;
        }
        char part[4];
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = part, .src = &number, .bytes = 4u);
        make_put(make, part, bytes);
    }
}

// the rows of hex of a body
static void make_raw(LcfMake *make)
{
    while (make_inside(make))
    {
        const StatementWord word = make->words[0];
        make_refused(make, ((make->count == 1u) && ((word.length % 2u) == 0u)) ? REDDO2D_READ : REDDO2D_NUMBER);
        for (unsigned int at = 0u; (make->answer == REDDO2D_READ) && (at < word.length); at += 2u)
        {
            const unsigned int high = make_digit(word.text[at]);
            const unsigned int low = make_digit(word.text[at + 1u]);
            make_refused(make, ((high < 16u) && (low < 16u)) ? REDDO2D_READ : REDDO2D_NUMBER);
            // two digits fit a byte
            const char byte = (char)(((high * 16u) + low) & 0xffu);
            make_put(make, &byte, 1u);
        }
    }
}

// The commands of an event from the statements of a body. The count of the numbers of a command comes after its last
// one
static void make_commands(LcfMake *make)
{
    unsigned int from = 0u;
    unsigned int count = 0u;
    int open = 0;
    int more = make_inside(make);
    while (more || open)
    {
        const int goes = more && open && make_is(make, 0u, LCF_MORE);
        if (open && !goes)
        {
            char bytes[LCF_NUMBER];
            const unsigned int size = lcf_number_bytes(count, bytes);
            make_before(make, from, bytes, size);
            open = 0;
        }
        if (!more)
        {
            break;
        }
        if (goes)
        {
            make_numbers(make, 1u, 0u);
            count += make->count - 1u;
        }
        else if (make_is(make, 0u, LCF_COMMAND))
        {
            make_varint(make, make_whole(make, 1u));
            make_varint(make, make_whole(make, 2u));
            make_text(make, 3u);
            from = make->size;
            make_numbers(make, 4u, 0u);
            count = (make->count > 4u) ? (make->count - 4u) : 0u;
            open = 1;
        }
        else
        {
            make_refused(make, REDDO2D_UNKNOWN);
        }
        make_refused(make, make->body ? REDDO2D_UNKNOWN : REDDO2D_READ);
        more = make_inside(make);
    }
    make_put(make, "\0\0\0\0", LCF_COMMANDS_END);
}

// the moves of a route from the statements of a body
static void make_moves(LcfMake *make)
{
    while (make_inside(make))
    {
        if (!make_is(make, 0u, LCF_MOVE) || make->body)
        {
            make_refused(make, REDDO2D_UNKNOWN);
            return;
        }
        int text = 0;
        const unsigned int move = make_whole(make, 1u);
        const unsigned int numbers = lcf_move_numbers(make->rules, move, &text);
        const unsigned int first = text ? 3u : 2u;
        make_varint(make, move);
        if (text)
        {
            make_text(make, 2u);
        }
        make_refused(make, (make->count == (first + numbers)) ? REDDO2D_READ : REDDO2D_WORD_COUNT);
        make_numbers(make, first, 0u);
    }
}

static void make_record(LcfMake *make, const Reddo2dRuleRecord *record, unsigned int at);

// the records of a list from the statements of a body, with their count before them
static void make_records(LcfMake *make, const Reddo2dRuleRecord *record)
{
    char bytes[LCF_NUMBER];
    const unsigned int from = make->size;
    unsigned int count = 0u;
    while (make_inside(make))
    {
        if (!make_is(make, 0u, record->name))
        {
            make_refused(make, REDDO2D_UNKNOWN);
            return;
        }
        make_varint(make, make_whole(make, 1u));
        make_record(make, record, 2u);
        make_varint(make, 0u);
        count += 1u;
    }
    const unsigned int size = lcf_number_bytes(count, bytes);
    make_before(make, from, bytes, size);
}

// the bytes of the member `rule` from the words of the statement from `at` on, with its body where it has one
static void make_value(LcfMake *make, const Reddo2dRule *rule, unsigned int at)
{
    const int listed = (rule->kind == REDDO2D_FIELD_UINT8S) || (rule->kind == REDDO2D_FIELD_INT16S) ||
                       (rule->kind == REDDO2D_FIELD_UINT32S);
    const unsigned int bytes =
        (rule->kind == REDDO2D_FIELD_INT16S) ? 2u : ((rule->kind == REDDO2D_FIELD_UINT32S) ? 4u : 1u);
    if (!make->body && make_is(make, at, LCF_NONE) && (make->count == (at + 1u)))
    {
        return;
    }
    if (rule->kind == REDDO2D_FIELD_RECORD)
    {
        make_record(make, lcf_record(make->rules, rule->other), at);
        make_varint(make, 0u);
        return;
    }
    if (listed)
    {
        make_refused(make, ((make->count > at) != make->body) ? REDDO2D_READ : REDDO2D_WORD_COUNT);
        make_numbers(make, at, bytes);
        while (make->body && make_inside(make))
        {
            make_numbers(make, 0u, bytes);
            make->body = 1;
        }
        return;
    }
    if ((rule->kind == REDDO2D_FIELD_RECORDS) || (rule->kind == REDDO2D_FIELD_COMMANDS) ||
        (rule->kind == REDDO2D_FIELD_MOVES))
    {
        if (!make->body || (make->count != at))
        {
            make_refused(make, REDDO2D_WORD_COUNT);
        }
        else if (rule->kind == REDDO2D_FIELD_RECORDS)
        {
            make_records(make, lcf_record(make->rules, rule->other));
        }
        else if (rule->kind == REDDO2D_FIELD_COMMANDS)
        {
            make_commands(make);
        }
        else
        {
            make_moves(make);
        }
        return;
    }
    make_refused(make, REDDO2D_UNKNOWN);
}

// the single word at `at` as the bytes of the member `rule`: a number, a truth or a text
static void make_word(LcfMake *make, const Reddo2dRule *rule, unsigned int at)
{
    if (rule->kind == REDDO2D_FIELD_CHARS)
    {
        make_refused(make, make_quoted(make, at) ? REDDO2D_READ : REDDO2D_WORD_COUNT);
        if (make->answer == REDDO2D_READ)
        {
            make_chars(make, make->words[at]);
        }
        return;
    }
    if (make_is(make, at, LCF_NONE))
    {
        return;
    }
    const int truth = rule->kind == REDDO2D_FIELD_TRUTH;
    const int named = truth && (make_is(make, at, "true") || make_is(make, at, "false"));
    make_varint(make, named ? (make_is(make, at, "true") ? 1u : 0u) : make_whole(make, at));
}

// whether the value of the member `rule` is one word
static int make_single(const Reddo2dRule *rule)
{
    return (rule->kind == REDDO2D_FIELD_CHARS) || (rule->kind == REDDO2D_FIELD_VARINT) ||
           (rule->kind == REDDO2D_FIELD_TRUTH) || (rule->kind == REDDO2D_FIELD_SIZE);
}

// the member of `record` with the name in the word at `at`, EMBED_NULL with a refusal for none
static const Reddo2dRule *make_member(LcfMake *make, const Reddo2dRuleRecord *record, unsigned int at)
{
    const Reddo2dRule *found = EMBED_NULL;
    for (unsigned int each = 0u; (found == EMBED_NULL) && (each < record->rules); each += 1u)
    {
        const Reddo2dRule *const rule = &make->rules->rules[record->first_rule + each];
        found = make_is(make, at, rule->member) ? rule : found;
    }
    make_refused(make, (found != EMBED_NULL) ? REDDO2D_READ : REDDO2D_UNKNOWN);
    return found;
}

// The bytes of the file from `from` on as the part with the number `number`. `own` is the field with the count of its
// bytes, EMBED_NULL for a part with none
static void make_part(LcfMake *make, unsigned int from, unsigned int number, const Reddo2dRule *own)
{
    char head[MAKE_HEAD];
    char count[LCF_NUMBER];
    const unsigned int size = make->size - from;
    unsigned int at = 0u;
    if ((own != EMBED_NULL) && ((size != 0u) || (own->more != 0.0)))
    {
        const unsigned int bytes = lcf_number_bytes(size, count);
        at += lcf_number_bytes(own->bits, head);
        at += lcf_number_bytes(bytes, head + at);
        at += lcf_number_bytes(size, head + at);
    }
    at += lcf_number_bytes(number, head + at);
    at += lcf_number_bytes(size, head + at);
    make_before(make, from, head, at);
}

// The members of a record from the words of the statement from `at` on, and then those of its body. The caller puts the
// number 0 after them
static void make_record(LcfMake *make, const Reddo2dRuleRecord *record, unsigned int at)
{
    const int body = make->body;
    // the field of a count that the text gives, whose member comes next
    const Reddo2dRule *sized = EMBED_NULL;
    make->depth += 1u;
    make_refused(make, (make->depth < LCF_DEPTH) ? REDDO2D_READ : REDDO2D_BLOCK);
    make_refused(make, ((at <= make->count) && (((make->count - at) % 2u) == 0u)) ? REDDO2D_READ : REDDO2D_WORD_COUNT);
    for (unsigned int each = at; (make->answer == REDDO2D_READ) && (each < make->count); each += 2u)
    {
        const unsigned int from = make->size;
        const Reddo2dRule *const rule = make_member(make, record, each);
        make_refused(make, ((rule == EMBED_NULL) || make_single(rule)) ? REDDO2D_READ : REDDO2D_WORD_COUNT);
        if ((make->answer == REDDO2D_READ) && (rule != EMBED_NULL))
        {
            make_word(make, rule, each + 1u);
            make_part(make, from, rule->bits, EMBED_NULL);
        }
    }
    while (body && make_inside(make))
    {
        const unsigned int from = make->size;
        if (make_is(make, 0u, LCF_RAW))
        {
            const unsigned int number = make_whole(make, 1u);
            make_refused(make, ((make->count == 2u) && make->body) ? REDDO2D_READ : REDDO2D_WORD_COUNT);
            make_raw(make);
            make_part(make, from, number, EMBED_NULL);
            continue;
        }
        const Reddo2dRule *const rule = make_member(make, record, 0u);
        if (rule == EMBED_NULL)
        {
            break;
        }
        if (make_single(rule))
        {
            make_refused(make, ((make->count == 2u) && !make->body) ? REDDO2D_READ : REDDO2D_WORD_COUNT);
            const int size = rule->kind == REDDO2D_FIELD_SIZE;
            const int none = size && make_is(make, 1u, LCF_NONE);
            sized = size ? rule : EMBED_NULL;
            if (!none && (make->answer == REDDO2D_READ))
            {
                make_word(make, rule, 1u);
                make_part(make, from, rule->bits, EMBED_NULL);
            }
            continue;
        }
        make_value(make, rule, 1u);
        const Reddo2dRule *const own = lcf_size_field(make->rules, record, rule);
        make_part(make, from, rule->bits, (own == sized) ? EMBED_NULL : own);
        sized = EMBED_NULL;
    }
    make->depth -= 1u;
}

// The fields of a file with no numbers, in the order of the ruleset
static void make_sequence(LcfMake *make, const Reddo2dRuleRecord *record)
{
    make_refused(make, (make->body && (make->count == 1u)) ? REDDO2D_READ : REDDO2D_WORD_COUNT);
    for (unsigned int at = 0u; (make->answer == REDDO2D_READ) && (at < record->rules); at += 1u)
    {
        const Reddo2dRule *const rule = &make->rules->rules[record->first_rule + at];
        if (!make_inside(make) || !make_is(make, 0u, rule->member))
        {
            make_refused(make, REDDO2D_UNKNOWN);
            return;
        }
        if (rule->kind == REDDO2D_FIELD_VARINTS)
        {
            char bytes[LCF_NUMBER];
            const unsigned int from = make->size;
            unsigned int count = 0u;
            make_refused(make, (make->body && (make->count == 1u)) ? REDDO2D_READ : REDDO2D_WORD_COUNT);
            while (make_inside(make))
            {
                make_numbers(make, 0u, 0u);
                count += make->count;
            }
            const unsigned int size = lcf_number_bytes(count, bytes);
            make_before(make, from, bytes, size);
        }
        else if (make_single(rule))
        {
            make_refused(make, ((make->count == 2u) && !make->body) ? REDDO2D_READ : REDDO2D_WORD_COUNT);
            make_word(make, rule, 1u);
        }
        else
        {
            make_value(make, rule, 1u);
        }
    }
    make_refused(make, ((make->answer != REDDO2D_READ) || !make_inside(make)) ? REDDO2D_READ : REDDO2D_UNKNOWN);
}

// the statements of the text as the bytes of the file, whose cell `make` has
static void make_file(LcfMake *make)
{
    const Reddo2dRuleRecord *record = EMBED_NULL;
    const int headed = make_next(make) && (make->count == 2u) && !make->body && make_is(make, 0u, LCF_FORMAT) &&
                       make_is(make, 1u, LCF_NAME);
    make->answer = headed ? make->answer : REDDO2D_NO_HEAD;
    make_refused(make, make_next(make) ? REDDO2D_READ : REDDO2D_WORD_COUNT);
    for (unsigned int at = 0u; (record == EMBED_NULL) && (at < make->rules->records_count); at += 1u)
    {
        const Reddo2dRuleRecord *const each = &make->rules->records[at];
        record = ((each->at[0] != '\0') && make_is(make, 0u, each->name)) ? each : record;
    }
    make_refused(make, (record != EMBED_NULL) ? REDDO2D_READ : REDDO2D_UNKNOWN);
    if (make->answer != REDDO2D_READ)
    {
        return;
    }
    // the name of a record is below REDDO2D_RULE_BYTES
    const unsigned int size =
        (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = record->at, .cap = REDDO2D_RULE_BYTES);
    make_varint(make, size);
    make_put(make, record->at, size);
    if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = record->type, .other = LCF_SEQUENCE, .cap = REDDO2D_RULE_BYTES))
    {
        make_sequence(make, record);
    }
    else
    {
        make_record(make, record, 1u);
        if (!EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = record->type, .other = LCF_OPEN, .cap = REDDO2D_RULE_BYTES))
        {
            make_varint(make, 0u);
        }
    }
    // the lines after the root are no part of the file
}

unsigned int reddo2d_lcf_text_exported(const Reddo2dLcfTextCfg *args)
{
    Reddo2dRules rules;
    void *ruled = EMBED_NULL;
    *args->line_out = 0u;
    unsigned int answer = EMBED_CALL(reddo2d_rules.bundled, Reddo2dRulesCfg, .name = LCF_NAME, .rules = &rules,
                                     .owner = args->owner, .cell_out = &ruled, .line_out = args->line_out);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    // the text is below REDDO2D_FILE_BYTES, and thus the room fits 32 bits
    const unsigned int room = (args->length * MAKE_GROWTH) + MAKE_LEAST;
    LcfMake *const make = (LcfMake *)g_platform_guard->temporary_buf_alloc(EMBED_SIZEOF(LcfMake), args->owner);
    char *const file =
        (make != EMBED_NULL) ? (char *)g_platform_guard->temporary_buf_alloc(room, args->owner) : EMBED_NULL;
    answer = (file != EMBED_NULL) ? REDDO2D_READ : REDDO2D_NO_CELL;
    if (answer == REDDO2D_READ)
    {
        *make = (LcfMake){.rules = &rules, .text = {args->text, args->length}, .file = file, .room = room};
        make_file(make);
        answer = make->answer;
        *args->line_out = (answer != REDDO2D_READ) ? ((make->number != 0u) ? make->number : 1u) : 0u;
        if (answer == REDDO2D_READ)
        {
            (void)mmgr_line_put_n(&args->text_out->line, file, make->size);
            answer = mmgr_line_ok(&args->text_out->line) ? REDDO2D_READ : REDDO2D_TOO_LARGE;
        }
        g_platform_guard->buf_release(file, args->owner);
    }
    if (make != EMBED_NULL)
    {
        g_platform_guard->buf_release(make, args->owner);
    }
    g_platform_guard->buf_release(ruled, args->owner);
    return answer;
}

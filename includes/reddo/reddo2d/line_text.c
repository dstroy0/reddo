// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// line_text.c: a file with a record on each line as a text of reddo, and back (line_text.h). A field is a value with
// one byte before it, and the ruleset gives that byte. The line ends of the file are those of the text.
//
// The import tries the records in the order of the ruleset. A line that ends before its record or after it fits no
// record
#include "line_text.h"
#include "font_text_internal.h"

#include "text/messages/messages.h"

// the first statement of the text, and the statement for a line that no record fits
#define LINE_ROOT "format"
#define LINE_ROOT_KEY "pct"
#define LINE_RAW "line"
#define LINE_MARK "PCT:"
// the word of the ruleset for a field on the next line
#define LINE_NEXT "line"
#define LINE_DIGITS "0123456789"

// A line on its way into the text: the file, the place of the next byte, and whether its line end has a return
typedef struct
{
    StatementWord file;
    unsigned int at;
    int returned;
} LineRead;

// the bytes of `file` from `at` on that are of `set`, or with `other` those that are not
static unsigned int line_span(StatementWord file, unsigned int at, const char *set, int other)
{
    const embed_word left = file.length - at;
    const char *const from = file.text + at;
    // the span lies inside the file, whose length is an unsigned int
    return (unsigned int)(other ? EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = from, .cap = left, .other = set)
                                : EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = from, .cap = left, .other = set));
}

// the length of the line of `file` at `at`, with no line end. Whether it has a return goes into `returned`
static unsigned int line_length(StatementWord file, unsigned int at, int *returned)
{
    const unsigned int length = line_span(file, at, "\n", 1);
    *returned = (length != 0u) && (file.text[at + length - 1u] == '\r');
    return *returned ? (length - 1u) : length;
}

// whether the terminated `mark` is at `at` of `file`. Its length goes into `length`
static int line_begins(StatementWord file, unsigned int at, const char *mark, unsigned int *length)
{
    // a mark is a word of the ruleset
    *length = (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = mark, .cap = REDDO2D_RULE_BYTES);
    return (*length <= (file.length - at)) &&
           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = file.text + at, .other = mark, .bytes = *length) == 0);
}

// The byte or the line end before the field `field` read past. The answer is 1, or 0 where the file has another byte
static int line_before_read(LineRead *read, const Reddo2dRule *field)
{
    if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = field->from, .other = LINE_NEXT, .cap = REDDO2D_RULE_BYTES))
    {
        const unsigned int returns = line_span(read->file, read->at, "\r", 0);
        const unsigned int end = read->at + returns;
        const int is = (returns <= 1u) && (end < read->file.length) && (read->file.text[end] == '\n');
        read->returned = is && (returns == 1u);
        read->at = is ? (end + 1u) : read->at;
        return is;
    }
    unsigned int length = 0u;
    const int is = line_begins(read->file, read->at, field->from, &length);
    read->at += is ? length : 0u;
    return is;
}

// the value `value` as a word onto `out`, in double quotes where it is empty or has a blank or an entity
static void line_value_put(VerbaLinea *out, StatementWord value)
{
    const int plain = (value.length != 0u) && (line_span(value, 0u, " \t\"&;", 1) == value.length);
    mmgr_line_put(out, plain ? " " : " \"");
    font_entities_put(out, value);
    mmgr_line_put(out, plain ? "" : "\"");
}

// The flags of the field at `at` of `record` with the value `value`, each as a truth onto `out`. The bits with no name
// are the number of the field, which goes out where it is not 0
static void line_flags_put(VerbaLinea *out, const Reddo2dRule *rules, const Reddo2dRuleRecord *record, unsigned int at,
                           unsigned int value)
{
    unsigned int rest = value;
    for (unsigned int flag = at + 1u; (flag < record->rules) && (rules[flag].statement == REDDO2D_RULE_FLAG);
         flag += 1u)
    {
        mmgr_line_ch(out, ' ');
        mmgr_line_put(out, rules[flag].member);
        mmgr_line_put(out, ((rest & rules[flag].bits) != 0u) ? " true" : " false");
        rest &= ~rules[flag].bits;
    }
    if (rest != 0u)
    {
        mmgr_line_ch(out, ' ');
        mmgr_line_put(out, rules[at].member);
        mmgr_line_ch(out, ' ');
        mmgr_line_decimal(out, rest, 1u);
    }
}

// The line at the place of `read` as a statement of `record` onto `out`. The answer is 1, or 0 for a line that the
// record does not fit
static int line_record_put(VerbaLinea *out, LineRead *read, const Reddo2dRules *ruleset,
                           const Reddo2dRuleRecord *record)
{
    const Reddo2dRule *const rules = &ruleset->rules[record->first_rule];
    unsigned int mark = 0u;
    int whole = 0;
    // 1 while the fields of a part that the line leaves out go by
    int away = 0;
    (void)line_length(read->file, read->at, &whole);
    if (!line_begins(read->file, read->at, record->at, &mark))
    {
        return 0;
    }
    read->at += mark;
    mmgr_line_put(out, record->name);
    for (unsigned int at = 0u; at < record->rules; at += 1u)
    {
        const Reddo2dRule *const field = &rules[at];
        if (field->statement != REDDO2D_RULE_FIELD)
        {
            continue;
        }
        away = away && (field->from[0] == ',');
        if (away)
        {
            continue;
        }
        if ((field->from[0] != '\0') && !line_before_read(read, field))
        {
            away = field->apart != 0u;
            if (!away)
            {
                return 0;
            }
            continue;
        }
        const int number = field->kind == REDDO2D_FIELD_COUNT;
        int returned = 0;
        const unsigned int rest = line_length(read->file, read->at, &returned);
        unsigned int length = number ? line_span(read->file, read->at, LINE_DIGITS, 0) : rest;
        length = (field->kind == REDDO2D_FIELD_TEXT) ? line_span(read->file, read->at, field->other, 1) : length;
        const StatementWord value = {read->file.text + read->at, length};
        const int flagged = ((at + 1u) < record->rules) && (rules[at + 1u].statement == REDDO2D_RULE_FLAG);
        double read_value = 0.0;
        const int right = (length <= rest) && (!number || (length != 0u)) &&
                          (!flagged || ((length == 1u) && (statement_number(value, &read_value) == REDDO2D_READ)));
        if (!right)
        {
            return 0;
        }
        read->at += length;
        if (flagged)
        {
            // a value with flags is one digit
            line_flags_put(out, rules, record, at, (unsigned int)read_value);
            continue;
        }
        mmgr_line_ch(out, ' ');
        mmgr_line_put(out, field->member);
        line_value_put(out, value);
    }
    int returned = 0;
    const unsigned int rest = line_length(read->file, read->at, &returned);
    // a record on two lines has the same line end on both
    const int same = (record->rules == 0u) || (returned == whole) || (read->at == read->file.length);
    return (rest == 0u) && same;
}

// The line at the place of `read` as a statement onto the text of `args`, with its line end. `spare` is a text for the
// tries of the records. The answer is REDDO2D_READ, or a refusal
static unsigned int line_statement_put(const Reddo2dLineTextCfg *args, const Reddo2dRules *rules, LineRead *read,
                                       PlatformText *spare, unsigned int number)
{
    VerbaLinea *const out = &args->text_out->line;
    const unsigned int from = read->at;
    int returned = 0;
    const unsigned int length = line_length(read->file, from, &returned);
    int fits = length == 0u;
    for (unsigned int at = 0u; !fits && (at < rules->records_count); at += 1u)
    {
        platform_text_reset(spare);
        read->at = from;
        fits = line_record_put(&spare->line, read, rules, &rules->records[at]);
    }
    if (length == 0u)
    {
        platform_text_reset(spare);
    }
    else if (!fits)
    {
        platform_text_reset(spare);
        read->at = from + length;
        mmgr_line_put(&spare->line, LINE_RAW);
        line_value_put(&spare->line, (StatementWord){read->file.text + from, length});
        if (args->notes_out != EMBED_NULL)
        {
            mmgr_line_decimal(&args->notes_out->line, number, 1u);
            mmgr_line_put(&args->notes_out->line, ": ");
            mmgr_line_put(&args->notes_out->line, command_line_message("reddo2d.note.line-no-record"));
            mmgr_line_ch(&args->notes_out->line, '\n');
        }
    }
    const unsigned long long size = platform_text_size(spare);
    const char *const made = (size != 0ULL) ? platform_text_bytes(spare) : "";
    if ((made == EMBED_NULL) || (size >= (REDDO2D_STATEMENT - 1u)))
    {
        return (made == EMBED_NULL) ? REDDO2D_NO_CELL : REDDO2D_TEXT_LONG;
    }
    // the statement is below REDDO2D_STATEMENT, its bound
    (void)mmgr_line_put_n(out, made, (embed_word)size);
    (void)line_length(read->file, read->at, &returned);
    mmgr_line_put(out, returned ? "\r" : "");
    read->at += returned ? 1u : 0u;
    mmgr_line_put(out, (read->at < read->file.length) ? "\n" : "");
    read->at += 1u;
    return REDDO2D_READ;
}

// A note where the export of the text of `args` from the byte `from` on does not give each byte of the file. The answer
// is REDDO2D_READ, or REDDO2D_NO_CELL
static unsigned int line_trip_noted(const Reddo2dLineTextCfg *args, unsigned long long from)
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
    const unsigned int answer = EMBED_CALL(reddo2d_line_text_exported, Reddo2dLineTextCfg, .text = text + from,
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

// The ruleset of the format into `rules`, whose cell goes into `cell` for the caller to give back: the answer
static unsigned int line_rules(Reddo2dRules *rules, void **cell, const CellOwner *owner)
{
    unsigned int line = 0u;
    return EMBED_CALL(reddo2d_rules.bundled, Reddo2dRulesCfg, .name = "pct", .rules = rules, .owner = owner,
                      .cell_out = cell, .line_out = &line);
}

unsigned int reddo2d_line_text_imported(const Reddo2dLineTextCfg *args)
{
    const unsigned long long from = platform_text_size(args->text_out);
    const StatementWord file = {args->text, args->length};
    LineRead read = {.file = file};
    Reddo2dRules rules;
    PlatformText spare;
    void *cell = EMBED_NULL;
    unsigned int mark = 0u;
    *args->line_out = 1u;
    if (!line_begins(file, 0u, LINE_MARK, &mark))
    {
        return REDDO2D_NO_HEAD;
    }
    double major = 0.0;
    const StatementWord version = {file.text + mark, line_span(file, mark, LINE_DIGITS, 0)};
    if ((statement_number(version, &major) != REDDO2D_READ) || (major > 1.0))
    {
        return REDDO2D_RANGE;
    }
    unsigned int answer = line_rules(&rules, &cell, args->owner);
    platform_text_begun(&spare, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    unsigned int number = 1u;
    while ((answer == REDDO2D_READ) && (read.at < file.length))
    {
        const unsigned int first = read.at;
        *args->line_out = number;
        answer = line_statement_put(args, &rules, &read, &spare, number);
        // a record can take two lines
        for (unsigned int at = first; at < read.at; at += line_span(file, at, "\n", 1) + 1u)
        {
            number += 1u;
        }
    }
    platform_text_ended(&spare);
    if (cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(cell, args->owner);
    }
    answer = ((answer == REDDO2D_READ) && !mmgr_line_ok(&args->text_out->line)) ? REDDO2D_TOO_LARGE : answer;
    *args->line_out = (answer != REDDO2D_READ) ? *args->line_out : 0u;
    return (answer == REDDO2D_READ) ? line_trip_noted(args, from) : answer;
}

// The value of the key `key` of the `count` words `words` into `value`. The answer is 1, or 0 for no such key
static int line_key(const StatementWord *words, unsigned int count, const char *key, StatementWord *value)
{
    int found = 0;
    for (unsigned int at = 1u; (at + 1u) < count; at += 2u)
    {
        const int is = statement_word_is(words[at], key);
        *value = is ? words[at + 1u] : *value;
        found = found || is;
    }
    return found;
}

// The field `at` of `record` with the flags after it, from the words of the statement, onto `out`. The answer is
// REDDO2D_READ, or a refusal
static unsigned int line_field_put(VerbaLinea *out, const Reddo2dRule *rules, const Reddo2dRuleRecord *record,
                                   unsigned int at, const StatementWord *words, unsigned int count)
{
    StatementWord value = {"0", 1u};
    const int given = line_key(words, count, rules[at].member, &value);
    const int number = rules[at].kind == REDDO2D_FIELD_COUNT;
    if (number && ((value.length == 0u) || (line_span(value, 0u, LINE_DIGITS, 0) != value.length)))
    {
        return REDDO2D_NUMBER;
    }
    if (((at + 1u) == record->rules) || (rules[at + 1u].statement != REDDO2D_RULE_FLAG))
    {
        font_plain_put(out, value);
        return given ? REDDO2D_READ : REDDO2D_WORD_COUNT;
    }
    double bits = 0.0;
    unsigned int answer = statement_number(value, &bits);
    // the bits of a record are inside one digit
    unsigned int whole = (bits < 10.0) ? (unsigned int)bits : 0u;
    for (unsigned int flag = at + 1u;
         (answer == REDDO2D_READ) && (flag < record->rules) && (rules[flag].statement == REDDO2D_RULE_FLAG); flag += 1u)
    {
        StatementWord word = {"false", 5u};
        double truth = 0.0;
        (void)line_key(words, count, rules[flag].member, &word);
        answer = statement_truth(word, &truth);
        whole |= (truth != 0.0) ? rules[flag].bits : 0u;
    }
    mmgr_line_decimal(out, whole, 1u);
    return answer;
}

// The statement of the `count` words `words` as its line onto `out`, with `end` between the two lines of a record. The
// answer is REDDO2D_READ, or a refusal
static unsigned int line_put(VerbaLinea *out, const Reddo2dRules *ruleset, const StatementWord *words,
                             unsigned int count, const char *end)
{
    if (statement_word_is(words[0], LINE_RAW))
    {
        font_plain_put(out, (count == 2u) ? words[1] : (StatementWord){"", 0u});
        return (count == 2u) ? REDDO2D_READ : REDDO2D_WORD_COUNT;
    }
    const Reddo2dRuleRecord *record = EMBED_NULL;
    for (unsigned int at = 0u; at < ruleset->records_count; at += 1u)
    {
        record = statement_word_is(words[0], ruleset->records[at].name) ? &ruleset->records[at] : record;
    }
    if ((record == EMBED_NULL) || ((count % 2u) == 0u))
    {
        return (record == EMBED_NULL) ? REDDO2D_UNKNOWN : REDDO2D_WORD_COUNT;
    }
    const Reddo2dRule *const rules = &ruleset->rules[record->first_rule];
    for (unsigned int key = 1u; key < count; key += 2u)
    {
        int known = 0;
        for (unsigned int at = 0u; !known && (at < record->rules); at += 1u)
        {
            known = statement_word_is(words[key], rules[at].member);
        }
        if (!known)
        {
            return REDDO2D_UNKNOWN;
        }
    }
    unsigned int answer = REDDO2D_READ;
    int away = 0;
    mmgr_line_put(out, record->at);
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < record->rules); at += 1u)
    {
        StatementWord value = {"", 0u};
        const Reddo2dRule *const field = &rules[at];
        if (field->statement != REDDO2D_RULE_FIELD)
        {
            continue;
        }
        away = (away && (field->from[0] == ',')) ||
               ((field->apart != 0u) && !line_key(words, count, field->member, &value));
        if (!away)
        {
            const int next = EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = field->from, .other = LINE_NEXT,
                                        .cap = REDDO2D_RULE_BYTES) != 0;
            mmgr_line_put(out, next ? end : field->from);
            answer = line_field_put(out, rules, record, at, words, count);
        }
    }
    return answer;
}

unsigned int reddo2d_line_text_exported(const Reddo2dLineTextCfg *args)
{
    const StatementWord text = {args->text, args->length};
    StatementWord words[REDDO2D_WORDS];
    VerbaLinea *const out = &args->text_out->line;
    Reddo2dRules rules;
    void *cell = EMBED_NULL;
    unsigned int answer = line_rules(&rules, &cell, args->owner);
    unsigned int number = 0u;
    unsigned int at = 0u;
    int headed = 0;
    while ((answer == REDDO2D_READ) && (at < args->length))
    {
        unsigned int count = 0u;
        int returned = 0;
        const unsigned int length = line_length(text, at, &returned);
        const unsigned int next = at + length + (returned ? 1u : 0u);
        number += 1u;
        answer = statement_words_split(text.text + at, length, words, &count);
        at = next + 1u;
        const int comment = (count != 0u) && (words[0].text[0] == ';');
        if ((answer != REDDO2D_READ) || comment || ((count == 0u) && !headed))
        {
            continue;
        }
        if (!headed)
        {
            headed = 1;
            const int is =
                (count == 3u) && statement_word_is(words[0], LINE_ROOT) && statement_word_is(words[1], LINE_ROOT_KEY);
            answer = is ? REDDO2D_READ : REDDO2D_NO_HEAD;
        }
        answer = ((answer == REDDO2D_READ) && (count != 0u))
                     ? line_put(out, &rules, words, count, returned ? "\r\n" : "\n")
                     : answer;
        mmgr_line_put(out, returned ? "\r" : "");
        mmgr_line_put(out, (next < args->length) ? "\n" : "");
    }
    if (cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(cell, args->owner);
    }
    answer = ((answer == REDDO2D_READ) && !headed) ? REDDO2D_NO_HEAD : answer;
    *args->line_out = (answer != REDDO2D_READ) ? number : 0u;
    return ((answer == REDDO2D_READ) && !mmgr_line_ok(out)) ? REDDO2D_TOO_LARGE : answer;
}

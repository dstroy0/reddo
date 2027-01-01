// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// lcf_text_import.c: a file of RPG Maker 2000 or 2003 as a text of reddo (lcf_text.h). The source is liblcf of EasyRPG.
//
// Before a part goes into the text, a walk over its bytes tells whether they have its form. Each number must also have
// the fewest bytes, as the export writes it. A part with another form stays as its bytes.
//
// The members with a short value go on the line of their record, up to the first one with a body
#include "lcf_text_internal.h"
#include "text/messages/messages.h"
#include "text/text.h"

// the bytes of a text and the members that go on the line of a record at most
#define READ_INLINE 120u
#define READ_MEMBERS 12u
// the numbers of a list on a line, on a row, and on a row of a map at most
#define READ_LIST 16u
#define READ_ROW 32u
#define READ_ROW_MOST 500u
// the numbers on the line of a command, and on each line after it
#define READ_COMMAND 400u
// the bytes of a row of hex
#define READ_HEX 32u

// a part of the file: its bytes, the place in them, and 1 in `failed` for bytes with another form
typedef struct
{
    const char *bytes;
    unsigned int length;
    unsigned int at;
    int failed;
} LcfView;

// An import on its way: its rules, its text, and the numbers in a row of the map
typedef struct
{
    const Reddo2dRules *rules;
    const Reddo2dLcfTextCfg *args;
    VerbaLinea *out;
    unsigned int columns;
} LcfRead;

// ---- what both directions share ----

const Reddo2dRule *lcf_field(const Reddo2dRules *rules, const Reddo2dRuleRecord *record, unsigned int number)
{
    const Reddo2dRule *found = EMBED_NULL;
    for (unsigned int at = 0u; (found == EMBED_NULL) && (at < record->rules); at += 1u)
    {
        const Reddo2dRule *const rule = &rules->rules[record->first_rule + at];
        found = (rule->bits == number) ? rule : found;
    }
    return found;
}

const Reddo2dRule *lcf_size_field(const Reddo2dRules *rules, const Reddo2dRuleRecord *record, const Reddo2dRule *rule)
{
    const Reddo2dRule *found = EMBED_NULL;
    for (unsigned int at = 0u; (found == EMBED_NULL) && (at < record->rules); at += 1u)
    {
        const Reddo2dRule *const each = &rules->rules[record->first_rule + at];
        const int is =
            (each->kind == REDDO2D_FIELD_SIZE) &&
            EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = each->from, .other = rule->member, .cap = REDDO2D_RULE_BYTES);
        found = is ? each : found;
    }
    return found;
}

const Reddo2dRuleRecord *lcf_record(const Reddo2dRules *rules, const char *name)
{
    const unsigned int place = EMBED_CALL(reddo2d_rules.record, Reddo2dRulesCfg, .rules_read = rules, .name = name);
    return (place != REDDO2D_NONE) ? &rules->records[place] : EMBED_NULL;
}

unsigned int lcf_move_numbers(const Reddo2dRules *rules, unsigned int move, int *text)
{
    const Reddo2dRuleRecord *const record = lcf_record(rules, LCF_MOVES);
    const Reddo2dRule *const rule = (record != EMBED_NULL) ? lcf_field(rules, record, move) : EMBED_NULL;
    const char *const word = (rule != EMBED_NULL) ? rule->member : "";
    const int sound =
        EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = word, .other = LCF_MOVE_SOUND, .cap = REDDO2D_RULE_BYTES);
    *text = sound ||
            EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = word, .other = LCF_MOVE_GRAPHIC, .cap = REDDO2D_RULE_BYTES);
    return sound ? 3u : ((rule != EMBED_NULL) ? 1u : 0u);
}

unsigned int lcf_number_bytes(unsigned int number, char *bytes)
{
    unsigned int count = 0u;
    for (unsigned int shift = 7u * LCF_NUMBER; shift != 0u; shift -= 7u)
    {
        const unsigned int place = shift - 7u;
        if ((count != 0u) || (place == 0u) || ((number >> place) != 0u))
        {
            // the seven bits and the mark of a byte that is not the last one fit a byte
            bytes[count] = (char)(((number >> place) & 0x7fu) | ((place != 0u) ? 0x80u : 0u));
            count += 1u;
        }
    }
    return count;
}

// ---- the walks ----

// the next number of the view. One that has more bytes than it needs is a failure
static unsigned int view_number(LcfView *view)
{
    unsigned int number = 0u;
    unsigned int count = 0u;
    int more = !view->failed;
    const unsigned int from = view->at;
    while (more && (view->at < view->length) && (count < LCF_NUMBER))
    {
        // Explicit cast reads the byte with no sign
        const unsigned int byte = (unsigned char)view->bytes[view->at];
        number = (number << 7u) | (byte & 0x7fu);
        more = (byte & 0x80u) != 0u;
        view->at += 1u;
        count += 1u;
    }
    char again[LCF_NUMBER];
    const unsigned int bytes = lcf_number_bytes(number, again);
    view->failed = view->failed || more || (count == 0u) || (bytes != count) ||
                   (EMBED_CALL(memor.cmp, MemoriaCfg, .src = again, .other = view->bytes + from, .bytes = bytes) != 0);
    return view->failed ? 0u : number;
}

// the next `size` bytes of the view as a view of their own
static LcfView view_part(LcfView *view, unsigned int size)
{
    view->failed = view->failed || (size > (view->length - view->at));
    const LcfView part = {view->bytes + view->at, view->failed ? 0u : size, 0u, view->failed};
    view->at += part.length;
    return part;
}

// whether the walk of a part went to its end with no failure
static int view_whole(const LcfView *view)
{
    return !view->failed && (view->at == view->length);
}

// A step over the parts of a record, up to the number 0 at its end. With `open` they go to the end of the view
static void view_record(LcfView *view, int open)
{
    unsigned int number = 1u;
    while (!view->failed && (number != 0u) && !(open && (view->at == view->length)))
    {
        number = view_number(view);
        if (number != 0u)
        {
            const unsigned int size = view_number(view);
            (void)view_part(view, size);
        }
        else
        {
            view->failed = view->failed || open;
        }
    }
}

// a step over a list of records with their count
static void view_records(LcfView *view)
{
    for (unsigned int left = view_number(view); !view->failed && (left != 0u); left -= 1u)
    {
        (void)view_number(view);
        view_record(view, 0);
    }
}

// a step over a text with its count
static void view_text(LcfView *view)
{
    const unsigned int size = view_number(view);
    (void)view_part(view, size);
}

// a step over the commands of an event, with the bytes of 0 after them
static void view_commands(LcfView *view)
{
    while (!view->failed && (view->at < view->length) && (view->bytes[view->at] != '\0'))
    {
        (void)view_number(view);
        (void)view_number(view);
        view_text(view);
        for (unsigned int left = view_number(view); !view->failed && (left != 0u); left -= 1u)
        {
            (void)view_number(view);
        }
    }
    const LcfView end = view_part(view, LCF_COMMANDS_END);
    view->failed = view->failed || (EMBED_CALL(memor.cmp, MemoriaCfg, .src = end.bytes, .other = "\0\0\0\0",
                                               .bytes = LCF_COMMANDS_END) != 0);
}

// a step over the moves of a route
static void view_moves(const LcfRead *read, LcfView *view)
{
    while (!view->failed && (view->at < view->length))
    {
        int text = 0;
        const unsigned int numbers = lcf_move_numbers(read->rules, view_number(view), &text);
        if (text)
        {
            view_text(view);
        }
        for (unsigned int at = 0u; at < numbers; at += 1u)
        {
            (void)view_number(view);
        }
    }
}

// whether the bytes of the part `part` have the form of the field `rule`. An empty one has the form of each field
static int view_fits(const LcfRead *read, const Reddo2dRule *rule, LcfView part)
{
    if ((part.length == 0u) || (rule->kind == REDDO2D_FIELD_CHARS) || (rule->kind == REDDO2D_FIELD_UINT8S))
    {
        return 1;
    }
    switch (rule->kind)
    {
    case REDDO2D_FIELD_VARINT:
    case REDDO2D_FIELD_TRUTH:
    case REDDO2D_FIELD_SIZE:
        (void)view_number(&part);
        break;
    case REDDO2D_FIELD_INT16S:
        part.at = ((part.length % 2u) == 0u) ? part.length : 0u;
        break;
    case REDDO2D_FIELD_UINT32S:
        part.at = ((part.length % 4u) == 0u) ? part.length : 0u;
        break;
    case REDDO2D_FIELD_RECORD:
        view_record(&part, 0);
        break;
    case REDDO2D_FIELD_RECORDS:
        view_records(&part);
        break;
    case REDDO2D_FIELD_COMMANDS:
        view_commands(&part);
        break;
    case REDDO2D_FIELD_MOVES:
        view_moves(read, &part);
        break;
    default:
        break;
    }
    return view_whole(&part);
}

// ---- the text ----

static void read_indent(const LcfRead *read, unsigned int depth)
{
    for (unsigned int at = 0u; at < depth; at += 1u)
    {
        mmgr_line_put(read->out, "  ");
    }
}

static void read_end(const LcfRead *read, unsigned int depth)
{
    read_indent(read, depth);
    mmgr_line_put(read->out, LCF_END "\n");
}

// The bytes of a text in quotes. A quote and `&` have an entity. A text that is no UTF-8 has one for each byte past
// 126, as a file does not tell its encoding. Each byte below a blank has one too
static void read_quoted(const LcfRead *read, LcfView text)
{
    static const char s_low[] = "\"&\x01\x02\x03\x04\x05\x06\x07\x08\x09\x0a\x0b\x0c\x0d\x0e\x0f\x10\x11\x12\x13\x14"
                                "\x15\x16\x17\x18\x19\x1a\x1b\x1c\x1d\x1e\x1f";
    // a char and an unsigned char have the same bytes
    const int valid = EMBED_CALL(text_size_type.utf8_valid, TextSizeTypeCfg, .size = text.length,
                                 .text_bytes = (const unsigned char *)text.bytes);
    unsigned int at = 0u;
    mmgr_line_ch(read->out, '"');
    while (at < text.length)
    {
        // the span lies inside the text. A byte of 0 ends it too
        const unsigned int plain =
            valid ? (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text.bytes + at,
                                             .cap = text.length - at, .other = s_low)
                  : 0u;
        (void)mmgr_line_put_n(read->out, text.bytes + at, plain);
        at += plain;
        if (at < text.length)
        {
            // Explicit cast reads the byte with no sign. Each byte is a step here, as it can need an entity
            const unsigned int byte = (unsigned char)text.bytes[at];
            if ((byte == '"') || (byte == '&'))
            {
                mmgr_line_put(read->out, (byte == '"') ? "&quot;" : "&amp;");
            }
            else if ((byte < 0x20u) || (byte > 0x7eu))
            {
                mmgr_line_put(read->out, "&x");
                mmgr_line_hex(read->out, byte, 2u);
                mmgr_line_ch(read->out, ';');
            }
            else
            {
                mmgr_line_ch(read->out, text.bytes[at]);
            }
            at += 1u;
        }
    }
    mmgr_line_ch(read->out, '"');
}

// the number `number` with the sign that its highest bit gives
static void read_signed(const LcfRead *read, unsigned int number)
{
    // the cast keeps the 32 bits
    mmgr_line_decimal_signed(read->out, (int)number);
}

// the value of a part whose form is a number, a truth or a text, with a blank before it
static void read_word(const LcfRead *read, const Reddo2dRule *rule, LcfView part)
{
    mmgr_line_ch(read->out, ' ');
    if (rule->kind == REDDO2D_FIELD_CHARS)
    {
        read_quoted(read, part);
        return;
    }
    if (part.length == 0u)
    {
        mmgr_line_put(read->out, LCF_NONE);
        return;
    }
    const unsigned int number = view_number(&part);
    if ((rule->kind == REDDO2D_FIELD_TRUTH) && (number < 2u))
    {
        mmgr_line_put(read->out, (number != 0u) ? "true" : "false");
        return;
    }
    read_signed(read, number);
}

// The number at the place `at` of a list whose numbers have `bytes` bytes each
static void read_list_number(const LcfRead *read, LcfView part, unsigned int at, unsigned int bytes)
{
    embed_i16 half = 0;
    unsigned int whole = 0u;
    if (bytes == 2u)
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &half, .src = part.bytes + (2u * at), .bytes = 2u);
        mmgr_line_decimal_signed(read->out, half);
        return;
    }
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &whole, .src = part.bytes + (bytes * at), .bytes = bytes);
    mmgr_line_decimal(read->out, whole, 1u);
}

// The list of the part `part`: its numbers on the line, or a body with rows of them. A list of a map has its own rows
static void read_list(const LcfRead *read, const Reddo2dRule *rule, LcfView part, unsigned int depth)
{
    const unsigned int bytes =
        (rule->kind == REDDO2D_FIELD_INT16S) ? 2u : ((rule->kind == REDDO2D_FIELD_UINT32S) ? 4u : 1u);
    const unsigned int count = part.length / bytes;
    const int rowed = rule->from[0] != '\0';
    const unsigned int row = rowed ? read->columns : READ_ROW;
    if (count == 0u)
    {
        mmgr_line_put(read->out, " " LCF_NONE "\n");
        return;
    }
    if (!rowed && (count <= READ_LIST))
    {
        for (unsigned int at = 0u; at < count; at += 1u)
        {
            mmgr_line_ch(read->out, ' ');
            read_list_number(read, part, at, bytes);
        }
        mmgr_line_ch(read->out, '\n');
        return;
    }
    mmgr_line_put(read->out, " " LCF_BODY "\n");
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        const int begins = (at % row) == 0u;
        mmgr_line_put(read->out, (begins && (at != 0u)) ? "\n" : "");
        if (begins)
        {
            read_indent(read, depth + 1u);
        }
        mmgr_line_put(read->out, begins ? "" : " ");
        read_list_number(read, part, at, bytes);
    }
    mmgr_line_ch(read->out, '\n');
    read_end(read, depth);
}

// a part with the number `number` that stays as its bytes, in rows of hex
static void read_raw(const LcfRead *read, unsigned int number, LcfView part, unsigned int depth)
{
    read_indent(read, depth);
    mmgr_line_put(read->out, LCF_RAW " ");
    mmgr_line_decimal(read->out, number, 1u);
    mmgr_line_put(read->out, " " LCF_BODY "\n");
    for (unsigned int at = 0u; at < part.length; at += READ_HEX)
    {
        read_indent(read, depth + 1u);
        for (unsigned int each = at; (each < (at + READ_HEX)) && (each < part.length); each += 1u)
        {
            // Explicit cast reads the byte with no sign
            mmgr_line_hex(read->out, (unsigned char)part.bytes[each], 2u);
        }
        mmgr_line_ch(read->out, '\n');
    }
    read_end(read, depth);
    if (read->args->notes_out != EMBED_NULL)
    {
        VerbaLinea *const notes = &read->args->notes_out->line;
        mmgr_line_put(notes, "0: ");
        command_line_message_put(&(MessageCfg){.id = "reddo2d.note.part-bytes",
                                               .out = notes,
                                               .number_names = (const char *const[]){"number"},
                                               .numbers = (const unsigned long long[]){number},
                                               .number_count = 1u});
        mmgr_line_ch(notes, '\n');
    }
}

// the commands of an event as the statements of a body
static void read_commands(const LcfRead *read, LcfView part, unsigned int depth)
{
    while (part.bytes[part.at] != '\0')
    {
        read_indent(read, depth);
        mmgr_line_put(read->out, LCF_COMMAND " ");
        mmgr_line_decimal(read->out, view_number(&part), 1u);
        mmgr_line_ch(read->out, ' ');
        mmgr_line_decimal(read->out, view_number(&part), 1u);
        mmgr_line_ch(read->out, ' ');
        const unsigned int size = view_number(&part);
        read_quoted(read, view_part(&part, size));
        const unsigned int count = view_number(&part);
        for (unsigned int at = 0u; at < count; at += 1u)
        {
            if ((at != 0u) && ((at % READ_COMMAND) == 0u))
            {
                mmgr_line_ch(read->out, '\n');
                read_indent(read, depth);
                mmgr_line_put(read->out, LCF_MORE);
            }
            mmgr_line_ch(read->out, ' ');
            read_signed(read, view_number(&part));
        }
        mmgr_line_ch(read->out, '\n');
    }
}

// the moves of a route as the statements of a body
static void read_moves(const LcfRead *read, LcfView part, unsigned int depth)
{
    while (part.at < part.length)
    {
        int text = 0;
        const unsigned int move = view_number(&part);
        const unsigned int numbers = lcf_move_numbers(read->rules, move, &text);
        read_indent(read, depth);
        mmgr_line_put(read->out, LCF_MOVE " ");
        mmgr_line_decimal(read->out, move, 1u);
        if (text)
        {
            const unsigned int size = view_number(&part);
            mmgr_line_ch(read->out, ' ');
            read_quoted(read, view_part(&part, size));
        }
        for (unsigned int at = 0u; at < numbers; at += 1u)
        {
            mmgr_line_ch(read->out, ' ');
            read_signed(read, view_number(&part));
        }
        mmgr_line_ch(read->out, '\n');
    }
}

static void read_record(LcfRead *read, const Reddo2dRuleRecord *record, LcfView *view, int open, unsigned int depth);

// the records of a list as the statements of a body, each with its name and its number
static void read_records(LcfRead *read, const Reddo2dRuleRecord *record, LcfView *view, unsigned int depth)
{
    for (unsigned int left = view_number(view); left != 0u; left -= 1u)
    {
        read_indent(read, depth);
        mmgr_line_put(read->out, record->name);
        mmgr_line_ch(read->out, ' ');
        read_signed(read, view_number(view));
        read_record(read, record, view, 0, depth);
    }
}

// The value of the member `rule`, whose bytes have its form, after its name, with its line end and its body
static void read_value(LcfRead *read, const Reddo2dRule *rule, LcfView part, unsigned int depth)
{
    const int listed = (rule->kind == REDDO2D_FIELD_UINT8S) || (rule->kind == REDDO2D_FIELD_INT16S) ||
                       (rule->kind == REDDO2D_FIELD_UINT32S);
    if (listed)
    {
        read_list(read, rule, part, depth);
        return;
    }
    if ((rule->kind == REDDO2D_FIELD_CHARS) || (rule->kind == REDDO2D_FIELD_VARINT) ||
        (rule->kind == REDDO2D_FIELD_TRUTH) || (rule->kind == REDDO2D_FIELD_SIZE) || (part.length == 0u))
    {
        read_word(read, rule, part);
        mmgr_line_ch(read->out, '\n');
        return;
    }
    const Reddo2dRuleRecord *const inside = lcf_record(read->rules, rule->other);
    if (rule->kind == REDDO2D_FIELD_RECORD)
    {
        read_record(read, inside, &part, 0, depth);
        return;
    }
    mmgr_line_put(read->out, " " LCF_BODY "\n");
    if (rule->kind == REDDO2D_FIELD_RECORDS)
    {
        read_records(read, inside, &part, depth + 1u);
    }
    else if (rule->kind == REDDO2D_FIELD_COMMANDS)
    {
        read_commands(read, part, depth + 1u);
    }
    else
    {
        read_moves(read, part, depth + 1u);
    }
    read_end(read, depth);
}

// Whether the part `part` of the field `rule` is a single word on the line of its record. That is a number, or a short
// text with no count before it
static int read_short(const LcfRead *read, const Reddo2dRuleRecord *record, const Reddo2dRule *rule, LcfView part)
{
    const int is =
        (rule != EMBED_NULL) && ((rule->kind == REDDO2D_FIELD_VARINT) || (rule->kind == REDDO2D_FIELD_TRUTH) ||
                                 ((rule->kind == REDDO2D_FIELD_CHARS) && (part.length <= READ_INLINE)));
    return is && view_fits(read, rule, part) && (lcf_size_field(read->rules, record, rule) == EMBED_NULL);
}

// Whether the part of the field `rule`, a count of bytes, has the value that the export works out for the next part
static int read_size_known(const LcfRead *read, const Reddo2dRuleRecord *record, const Reddo2dRule *rule, LcfView part,
                           LcfView after)
{
    LcfView value = part;
    const unsigned int size = view_number(&value);
    const int whole = view_whole(&value);
    const unsigned int number = view_number(&after);
    const unsigned int bytes = view_number(&after);
    const Reddo2dRule *const member = after.failed ? EMBED_NULL : lcf_field(read->rules, record, number);
    return whole && (member != EMBED_NULL) && (lcf_size_field(read->rules, record, member) == rule) &&
           (bytes == size) && ((size != 0u) || (rule->more != 0.0));
}

// The parts of a record up to its end, after the words of its statement: the short ones first, and then a body. With
// `open` the parts go to the end of the view
static void read_record(LcfRead *read, const Reddo2dRuleRecord *record, LcfView *view, int open, unsigned int depth)
{
    // the size field that the last part gave, whose member comes next
    const Reddo2dRule *sized = EMBED_NULL;
    unsigned int members = 0u;
    int body = 0;
    int more = 1;
    while (more && !(open && (view->at == view->length)))
    {
        const unsigned int number = view_number(view);
        if (number == 0u)
        {
            break;
        }
        const unsigned int size = view_number(view);
        const LcfView part = view_part(view, size);
        const Reddo2dRule *const rule = lcf_field(read->rules, record, number);
        more = !view->failed;
        if ((rule != EMBED_NULL) && (rule->defaulted != 0u))
        {
            LcfView value = part;
            const unsigned int columns = view_number(&value);
            read->columns = ((columns != 0u) && (columns <= READ_ROW_MOST)) ? columns : read->columns;
        }
        if (!body && (members < READ_MEMBERS) && read_short(read, record, rule, part))
        {
            mmgr_line_ch(read->out, ' ');
            mmgr_line_put(read->out, rule->member);
            read_word(read, rule, part);
            members += 1u;
            continue;
        }
        mmgr_line_put(read->out, body ? "" : " " LCF_BODY "\n");
        body = 1;
        if ((rule == EMBED_NULL) || !view_fits(read, rule, part))
        {
            read_raw(read, number, part, depth + 1u);
            sized = EMBED_NULL;
            continue;
        }
        if ((rule->kind == REDDO2D_FIELD_SIZE) && read_size_known(read, record, rule, part, *view))
        {
            sized = rule;
            continue;
        }
        const Reddo2dRule *const own = lcf_size_field(read->rules, record, rule);
        if ((own != EMBED_NULL) && (own != sized) && ((size != 0u) || (own->more != 0.0)))
        {
            read_indent(read, depth + 1u);
            mmgr_line_put(read->out, own->member);
            mmgr_line_put(read->out, " " LCF_NONE "\n");
        }
        // a count with a statement belongs to the member after it
        sized = (rule->kind == REDDO2D_FIELD_SIZE) ? rule : EMBED_NULL;
        read_indent(read, depth + 1u);
        mmgr_line_put(read->out, rule->member);
        read_value(read, rule, part, depth + 1u);
    }
    if (!body)
    {
        mmgr_line_ch(read->out, '\n');
        return;
    }
    read_end(read, depth);
}

// The fields of a file with no numbers, in the order of the ruleset. The answer is 1, or 0 for bytes with another form
static int read_sequence(LcfRead *read, const Reddo2dRuleRecord *record, LcfView *view)
{
    mmgr_line_put(read->out, " " LCF_BODY "\n");
    for (unsigned int at = 0u; !view->failed && (at < record->rules); at += 1u)
    {
        const Reddo2dRule *const rule = &read->rules->rules[record->first_rule + at];
        LcfView part = *view;
        if (rule->kind == REDDO2D_FIELD_RECORDS)
        {
            view_records(view);
        }
        else if (rule->kind == REDDO2D_FIELD_RECORD)
        {
            view_record(view, 0);
        }
        else
        {
            for (unsigned int left = (rule->kind == REDDO2D_FIELD_VARINTS) ? view_number(view) : 1u;
                 !view->failed && (left != 0u); left -= 1u)
            {
                (void)view_number(view);
            }
        }
        part.bytes += part.at;
        part.length = view->at - part.at;
        part.at = 0u;
        if (view->failed)
        {
            break;
        }
        read_indent(read, 1u);
        mmgr_line_put(read->out, rule->member);
        if (rule->kind != REDDO2D_FIELD_VARINTS)
        {
            read_value(read, rule, part, 1u);
            continue;
        }
        mmgr_line_put(read->out, " " LCF_BODY);
        const unsigned int count = view_number(&part);
        for (unsigned int each = 0u; each < count; each += 1u)
        {
            const int begins = (each % READ_ROW) == 0u;
            mmgr_line_put(read->out, begins ? "\n" : " ");
            if (begins)
            {
                read_indent(read, 2u);
            }
            read_signed(read, view_number(&part));
        }
        mmgr_line_ch(read->out, '\n');
        read_end(read, 1u);
    }
    read_end(read, 0u);
    return view_whole(view);
}

// a note where the export of the text of `args` does not give each byte of the file again
static void read_trip_noted(const Reddo2dLcfTextCfg *args)
{
    PlatformText again;
    unsigned int line = 0u;
    const char *const text = platform_text_bytes(args->text_out);
    platform_text_begun(&again, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    const unsigned int answer = (text != EMBED_NULL)
                                    ? EMBED_CALL(reddo2d_lcf_text_exported, Reddo2dLcfTextCfg, .text = text,
                                                 // the text is below REDDO2D_FILE_BYTES, its bound
                                                 .length = (unsigned int)platform_text_size(args->text_out),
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

unsigned int reddo2d_lcf_text_imported(const Reddo2dLcfTextCfg *args)
{
    Reddo2dRules rules;
    void *cell = EMBED_NULL;
    LcfView view = {args->text, args->length, 0u, 0};
    *args->line_out = 0u;
    unsigned int answer = EMBED_CALL(reddo2d_rules.bundled, Reddo2dRulesCfg, .name = LCF_NAME, .rules = &rules,
                                     .owner = args->owner, .cell_out = &cell, .line_out = args->line_out);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    const unsigned int size = view_number(&view);
    const LcfView head = view_part(&view, size);
    const Reddo2dRuleRecord *record = EMBED_NULL;
    for (unsigned int at = 0u; !view.failed && (record == EMBED_NULL) && (at < rules.records_count); at += 1u)
    {
        const Reddo2dRuleRecord *const each = &rules.records[at];
        const int is = (each->at[0] != '\0') && statement_word_is((StatementWord){head.bytes, head.length}, each->at);
        record = is ? each : record;
    }
    answer = (record != EMBED_NULL) ? REDDO2D_READ : REDDO2D_NO_HEAD;
    if (answer == REDDO2D_READ)
    {
        LcfRead read = {.rules = &rules, .args = args, .out = &args->text_out->line, .columns = READ_ROW};
        const int open =
            EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = record->type, .other = LCF_OPEN, .cap = REDDO2D_RULE_BYTES);
        const int sequence = EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = record->type, .other = LCF_SEQUENCE,
                                        .cap = REDDO2D_RULE_BYTES);
        for (unsigned int at = 0u; at < record->rules; at += 1u)
        {
            const Reddo2dRule *const rule = &rules.rules[record->first_rule + at];
            // the ruleset has a count of numbers in a row that is above 0
            read.columns = (rule->defaulted != 0u) ? (unsigned int)rule->fallback : read.columns;
        }
        mmgr_line_put(read.out, LCF_FORMAT " " LCF_NAME "\n");
        mmgr_line_put(read.out, record->name);
        LcfView walk = view;
        if (sequence)
        {
            answer = read_sequence(&read, record, &view) ? REDDO2D_READ : REDDO2D_UNREAD;
            walk = view;
        }
        else
        {
            view_record(&walk, open);
            answer = view_whole(&walk) ? REDDO2D_READ : REDDO2D_UNREAD;
            if (answer == REDDO2D_READ)
            {
                read_record(&read, record, &view, open, 0u);
            }
        }
        *args->line_out = (answer != REDDO2D_READ) ? walk.at : 0u;
        answer = ((answer == REDDO2D_READ) && !mmgr_line_ok(read.out)) ? REDDO2D_TOO_LARGE : answer;
    }
    if (answer == REDDO2D_READ)
    {
        read_trip_noted(args);
    }
    g_platform_guard->buf_release(cell, args->owner);
    return answer;
}

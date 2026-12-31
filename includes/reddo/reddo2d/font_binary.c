// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// font_binary.c: the binary form of a bitmap font (font_text.h). The file is a mark, a version, and blocks. A block is
// its type, the count of its bytes, and its records. The records `bytes` of the ruleset give the bytes of each one.
//
// `info` and `common` are blocks of one record. Before the records of each other block goes a statement for the block,
// `pages`, `chars` or `kernings`, and thus a block with no record stays too
#include "font_text_internal.h"
#include "sprite_text_internal.h"

// the types of the blocks, and the bytes of the head of a block
#define FONT_BLOCKS 5u
#define FONT_BLOCK_PAGES 3u
#define FONT_BLOCK_HEAD 5u
// the numbers of a list at most, and the bytes of the mark and the version
#define FONT_LIST 8u
#define FONT_HEAD 4u

// the record of a block, and the statement that begins it, EMBED_NULL for a block of one record
static const struct
{
    const char *record;
    const char *block;
} s_blocks[FONT_BLOCKS] = {
    {"info", EMBED_NULL}, {"common", EMBED_NULL}, {"page", "pages"}, {"char", "chars"}, {"kerning", "kernings"}};

// the block of a binary that is next: its bytes, their count, and the place of the next record
typedef struct
{
    const unsigned char *bytes;
    unsigned int length;
    unsigned int at;
} FontBlock;

// The `count` low bytes at `bytes` as a number, the lowest first, 4 at most
static embed_u32 binary_number(const unsigned char *bytes, unsigned int count)
{
    embed_u32 value = 0u;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        value |= (embed_u32)bytes[at] << (8u * at);
    }
    return value;
}

// the record `bytes` of the record `name`, which the ruleset has for each block
static const Reddo2dRuleRecord *binary_record(const Reddo2dRules *rules, const char *name)
{
    const unsigned int record =
        EMBED_CALL(reddo2d_rules.record, Reddo2dRulesCfg, .rules_read = rules, .name = "bytes", .at = name);
    return (record != REDDO2D_NONE) ? &rules->records[record] : EMBED_NULL;
}

// the count of the numbers of the field `rule`
static unsigned int binary_many(const Reddo2dRule *rule)
{
    // the ruleset gives a whole number below FONT_LIST
    return ((rule->more >= 1.0) && (rule->more <= (double)FONT_LIST)) ? (unsigned int)rule->more : 1u;
}

// The next record of `block` by the fields of `record` as keys onto `out`. The answer is REDDO2D_READ, or
// REDDO2D_UNREAD past the end of the block
static unsigned int binary_record_put(VerbaLinea *out, const Reddo2dRules *rules, const Reddo2dRuleRecord *record,
                                      FontBlock *block)
{
    const Reddo2dRule *const rule = &rules->rules[record->first_rule];
    unsigned int at = 0u;
    while (at < record->rules)
    {
        const Reddo2dRule *const field = &rule[at];
        const unsigned int left = block->length - block->at;
        const unsigned char *const bytes = block->bytes + block->at;
        int sign = 0;
        const unsigned int wide = sprite_number_bytes(field->kind, &sign);
        const unsigned int many = binary_many(field);
        at += 1u;
        if (field->kind == REDDO2D_FIELD_NAME0)
        {
            // a char and an unsigned char have the same bytes
            const char *const text = (const char *)bytes;
            const char *const end = EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = text, .cap = left, .byte = '\0');
            const embed_word length = (end != EMBED_NULL) ? (embed_word)(end - text) : 0u;
            if ((end == EMBED_NULL) || (length > (REDDO2D_STATEMENT / 16u)) ||
                (EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = text, .cap = length, .byte = '\n') != EMBED_NULL))
            {
                return REDDO2D_UNREAD;
            }
            mmgr_line_ch(out, ' ');
            mmgr_line_put(out, field->member);
            mmgr_line_put(out, " \"");
            font_entities_put(out, (StatementWord){text, (unsigned int)length});
            mmgr_line_ch(out, '"');
            block->at += (unsigned int)length + 1u;
            continue;
        }
        if ((wide == 0u) || (left < (wide * many)))
        {
            return REDDO2D_UNREAD;
        }
        embed_u32 value = binary_number(bytes, wide);
        const int flagged = (at < record->rules) && (rule[at].statement == REDDO2D_RULE_FLAG);
        for (; (at < record->rules) && (rule[at].statement == REDDO2D_RULE_FLAG); at += 1u)
        {
            mmgr_line_ch(out, ' ');
            mmgr_line_put(out, rule[at].member);
            mmgr_line_put(out, ((value & rule[at].bits) != 0u) ? " 1" : " 0");
            value &= ~rule[at].bits;
        }
        if (!flagged || (value != 0u))
        {
            mmgr_line_ch(out, ' ');
            mmgr_line_put(out, field->member);
            for (unsigned int number = 0u; number < many; number += 1u)
            {
                const embed_u32 own = flagged ? value : binary_number(bytes + (number * wide), wide);
                const embed_u32 top = (embed_u32)1u << ((8u * wide) - 1u);
                const int below = sign && ((own & top) != 0u);
                mmgr_line_put(out, (number != 0u) ? "," : " ");
                mmgr_line_put(out, below ? "-" : "");
                mmgr_line_decimal(out, below ? ((2ULL * top) - own) : own, 1u);
            }
        }
        block->at += wide * many;
    }
    return REDDO2D_READ;
}

// The block of the type `type` as its statements onto `out`. The answer is REDDO2D_READ, or REDDO2D_UNREAD
static unsigned int binary_block_put(VerbaLinea *out, const Reddo2dRules *rules, unsigned int type, FontBlock *block)
{
    const char *const name = s_blocks[type - 1u].record;
    const Reddo2dRuleRecord *const record = binary_record(rules, name);
    const int many = s_blocks[type - 1u].block != EMBED_NULL;
    unsigned int answer = (record != EMBED_NULL) ? REDDO2D_READ : REDDO2D_NAME_UNKNOWN;
    unsigned int place = 0u;
    if (many)
    {
        mmgr_line_put(out, s_blocks[type - 1u].block);
        mmgr_line_ch(out, '\n');
    }
    while ((answer == REDDO2D_READ) && ((block->at < block->length) || (!many && (place == 0u))))
    {
        if (!many && (place != 0u))
        {
            // the one record of the block ends before the block
            return REDDO2D_UNREAD;
        }
        mmgr_line_put(out, name);
        if (type == FONT_BLOCK_PAGES)
        {
            mmgr_line_put(out, " id ");
            mmgr_line_decimal(out, place, 1u);
        }
        answer = binary_record_put(out, rules, record, block);
        mmgr_line_ch(out, '\n');
        place += 1u;
    }
    return answer;
}

unsigned int font_binary_import(const Reddo2dFontTextCfg *args, const Reddo2dRules *rules)
{
    VerbaLinea *const out = &args->text_out->line;
    // a char and an unsigned char have the same bytes
    const unsigned char *const bytes = (const unsigned char *)args->text;
    unsigned int at = FONT_HEAD;
    unsigned int answer = (bytes[FONT_HEAD - 1u] == FONT_BINARY_VERSION) ? REDDO2D_READ : REDDO2D_RANGE;
    mmgr_line_put(out, FONT_TEXT_ROOT " " FONT_TEXT_BINARY "\n");
    while ((answer == REDDO2D_READ) && (at < args->length))
    {
        *args->line_out = at;
        const unsigned int left = args->length - at;
        const unsigned int type = bytes[at];
        const unsigned int size = (left >= FONT_BLOCK_HEAD) ? binary_number(bytes + at + 1u, 4u) : 0u;
        if ((left < FONT_BLOCK_HEAD) || (size > (left - FONT_BLOCK_HEAD)))
        {
            return REDDO2D_UNREAD;
        }
        FontBlock block = {.bytes = bytes + at + FONT_BLOCK_HEAD, .length = size};
        answer = ((type != 0u) && (type <= FONT_BLOCKS)) ? binary_block_put(out, rules, type, &block) : REDDO2D_RANGE;
        at += FONT_BLOCK_HEAD + size;
    }
    *args->line_out = (answer == REDDO2D_READ) ? 0u : *args->line_out;
    return answer;
}

// the `count` low bytes of `value` onto `out`, the lowest first
static void binary_bytes_put(VerbaLinea *out, embed_u32 value, unsigned int count)
{
    char bytes[4];
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        // the mask keeps the 8 bits that a char holds
        bytes[at] = (char)((value >> (8u * at)) & 0xffu);
    }
    (void)mmgr_line_put_n(out, bytes, count);
}

// The value of the key `key` of the `count` words `words`, an empty word for none
static StatementWord binary_key(const StatementWord *words, unsigned int count, const char *key)
{
    StatementWord value = {"", 0u};
    for (unsigned int at = 1u; (at + 1u) < count; at += 2u)
    {
        value = statement_word_is(words[at], key) ? words[at + 1u] : value;
    }
    return value;
}

// The whole number `word` of a field of `wide` bytes into `value`, 0 for an empty word. The answer is REDDO2D_READ,
// REDDO2D_NUMBER, or REDDO2D_RANGE
static unsigned int binary_whole(StatementWord word, unsigned int wide, int sign, embed_u32 *value)
{
    double number = 0.0;
    const double top = (double)(1ULL << (8u * wide));
    const double least = sign ? (-0.5 * top) : 0.0;
    const double most = sign ? ((0.5 * top) - 1.0) : (top - 1.0);
    const unsigned int answer = (word.length != 0u) ? statement_number(word, &number) : REDDO2D_READ;
    const int held = (answer == REDDO2D_READ) && (number >= least) && (number <= most);
    // the range holds the number inside a long, and the bytes of the field are its low bytes
    const embed_i64 whole = held ? (embed_i64)number : 0;
    *value = (embed_u32)((embed_u64)whole & 0xffffffffULL);
    return (answer != REDDO2D_READ) ? answer : ((held && ((double)whole == number)) ? REDDO2D_READ : REDDO2D_RANGE);
}

// The numbers of the list `word` as the field `field` of `wide` bytes each onto `out`: the answer
static unsigned int binary_list_put(VerbaLinea *out, const Reddo2dRule *field, StatementWord word, unsigned int wide,
                                    int sign)
{
    const unsigned int many = binary_many(field);
    unsigned int answer = REDDO2D_READ;
    unsigned int at = 0u;
    for (unsigned int number = 0u; (answer == REDDO2D_READ) && (number < many); number += 1u)
    {
        // the span lies inside the word
        const unsigned int length = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = word.text + at,
                                                             .cap = word.length - at, .other = ",");
        embed_u32 value = 0u;
        answer = binary_whole((StatementWord){word.text + at, length}, wide, sign, &value);
        binary_bytes_put(out, value, wide);
        at += length;
        at += (at < word.length) ? 1u : 0u;
    }
    // a list has as many numbers as its field, and an empty one is each number at 0
    return ((answer == REDDO2D_READ) && (at != word.length)) ? REDDO2D_RANGE : answer;
}

// The statement of the `count` words `words` as the bytes of `record` onto `out`. The answer is REDDO2D_READ, or a
// refusal
static unsigned int binary_statement_put(VerbaLinea *out, const Reddo2dRules *rules, const Reddo2dRuleRecord *record,
                                         const StatementWord *words, unsigned int count)
{
    const Reddo2dRule *const rule = &rules->rules[record->first_rule];
    unsigned int answer = ((count % 2u) == 1u) ? REDDO2D_READ : REDDO2D_WORD_COUNT;
    for (unsigned int key = 1u; (answer == REDDO2D_READ) && (key < count); key += 2u)
    {
        // a page has its place in the text and not in the file
        int known = statement_word_is(words[0], "page") && statement_word_is(words[key], "id");
        for (unsigned int at = 0u; !known && (at < record->rules); at += 1u)
        {
            known = statement_word_is(words[key], rule[at].member);
        }
        answer = known ? REDDO2D_READ : REDDO2D_UNKNOWN;
    }
    unsigned int at = 0u;
    while ((answer == REDDO2D_READ) && (at < record->rules))
    {
        const Reddo2dRule *const field = &rule[at];
        const StatementWord word = binary_key(words, count, field->member);
        int sign = 0;
        const unsigned int wide = sprite_number_bytes(field->kind, &sign);
        at += 1u;
        if (field->kind == REDDO2D_FIELD_NAME0)
        {
            font_plain_put(out, word);
            mmgr_line_ch(out, '\0');
        }
        else if ((at < record->rules) && (rule[at].statement == REDDO2D_RULE_FLAG))
        {
            embed_u32 value = 0u;
            answer = binary_whole(word, wide, sign, &value);
            for (; (at < record->rules) && (rule[at].statement == REDDO2D_RULE_FLAG); at += 1u)
            {
                embed_u32 truth = 0u;
                const unsigned int read = binary_whole(binary_key(words, count, rule[at].member), 1u, 0, &truth);
                answer = (answer == REDDO2D_READ) ? ((truth > 1u) ? REDDO2D_RANGE : read) : answer;
                value |= (truth != 0u) ? rule[at].bits : 0u;
            }
            binary_bytes_put(out, value, wide);
        }
        else
        {
            answer = binary_list_put(out, field, word, wide, sign);
        }
    }
    return answer;
}

// The block `type` with the bytes `body` onto the file of `args`. The answer is REDDO2D_READ, or REDDO2D_NO_CELL
static unsigned int binary_block_ended(const Reddo2dFontTextCfg *args, unsigned int type, PlatformText *body)
{
    VerbaLinea *const out = &args->text_out->line;
    // the body is below REDDO2D_FILE_BYTES, its bound
    const unsigned int size = (unsigned int)platform_text_size(body);
    const char *const bytes = (size != 0u) ? platform_text_bytes(body) : "";
    binary_bytes_put(out, type, 1u);
    binary_bytes_put(out, size, 4u);
    (void)mmgr_line_put_n(out, (bytes != EMBED_NULL) ? bytes : "", (bytes != EMBED_NULL) ? size : 0u);
    platform_text_reset(body);
    return (bytes != EMBED_NULL) ? REDDO2D_READ : REDDO2D_NO_CELL;
}

unsigned int font_binary_export(const Reddo2dFontTextCfg *args, const Reddo2dRules *rules)
{
    static const char s_head[FONT_HEAD] = {'B', 'M', 'F', (char)FONT_BINARY_VERSION};
    StatementWord words[REDDO2D_WORDS];
    PlatformText body;
    // the type of the open block, 0 for none, and the count of its records
    unsigned int open = 0u;
    unsigned int records = 0u;
    unsigned int number = 0u;
    unsigned int at = 0u;
    int headed = 0;
    unsigned int answer = REDDO2D_READ;
    platform_text_begun(&body, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    (void)mmgr_line_put_n(&args->text_out->line, s_head, FONT_HEAD);
    while ((answer == REDDO2D_READ) && (at < args->length))
    {
        unsigned int count = 0u;
        const StatementLine line = statement_line(args->text, args->length, at);
        at = line.next;
        number += 1u;
        answer = statement_words_split(line.text, line.length, words, &count);
        if ((answer != REDDO2D_READ) || (count == 0u) || (words[0].text[0] == ';') || !headed)
        {
            // the first statement is the root, which the caller read
            headed = headed || ((count != 0u) && (words[0].text[0] != ';'));
            continue;
        }
        unsigned int type = 0u;
        int begins = 0;
        for (unsigned int block = 0u; block < FONT_BLOCKS; block += 1u)
        {
            const char *const name = s_blocks[block].block;
            const int is = (name != EMBED_NULL) && statement_word_is(words[0], name);
            type = (is || statement_word_is(words[0], s_blocks[block].record)) ? (block + 1u) : type;
            begins = begins || is || ((type == (block + 1u)) && (name == EMBED_NULL));
        }
        if ((type == 0u) || (!begins && (type != open)))
        {
            answer = REDDO2D_UNKNOWN;
            continue;
        }
        if (begins)
        {
            answer = (open != 0u) ? binary_block_ended(args, open, &body) : REDDO2D_READ;
            open = type;
            records = 0u;
        }
        const Reddo2dRuleRecord *const record = binary_record(rules, s_blocks[type - 1u].record);
        const int headline = begins && (s_blocks[type - 1u].block != EMBED_NULL);
        if (!headline && (answer == REDDO2D_READ))
        {
            embed_u32 place = 0u;
            const StatementWord id = binary_key(words, count, "id");
            const int page = (type == FONT_BLOCK_PAGES) && (id.length != 0u);
            answer = page ? binary_whole(id, 4u, 0, &place) : REDDO2D_READ;
            answer = ((answer == REDDO2D_READ) && page && (place != records)) ? REDDO2D_RANGE : answer;
            answer = (answer != REDDO2D_READ) ? answer
                     : (record != EMBED_NULL) ? binary_statement_put(&body.line, rules, record, words, count)
                                              : REDDO2D_NAME_UNKNOWN;
            records += 1u;
        }
    }
    answer = ((answer == REDDO2D_READ) && (open != 0u)) ? binary_block_ended(args, open, &body) : answer;
    platform_text_ended(&body);
    *args->line_out = (answer != REDDO2D_READ) ? number : 0u;
    return answer;
}

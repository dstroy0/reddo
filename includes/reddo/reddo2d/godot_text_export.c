// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// godot_text_export.c: the export of a text of Godot (godot_text.h). It reads the statements in their order and writes
// the file as it goes. The codes of the ruleset give each blank. The blanks that the statements `blank` have then go in
// their places (json_text_blank.c)
#include "godot_text_internal.h"

// An export on its way. `statement` is the place of the next line of `text`, and `number` is its line. `words` has the
// last statement with its `count`, and `body` is 1 where it began a block. `comment` is 1 for a comment. `code` has the
// codes of the ruleset. `depth` counts the open blocks, and `answer` is the first refusal
typedef struct
{
    StatementWord text;
    const Reddo2dRules *rules;
    const char *end;
    VerbaLinea *out;
    unsigned int at;
    unsigned int number;
    unsigned int count;
    unsigned int depth;
    unsigned int answer;
    int body;
    int comment;
    unsigned int code[GODOT_CODES];
    StatementWord words[REDDO2D_WORDS];
} GodotMake;

int godot_scalar_is(StatementWord word)
{
    static const char *const s_scalars[] = {"true", "false", "null", "nan", "inf", "inf_neg"};
    int is = (word.length != 0u) &&
             (EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = word.text, .cap = 1u, .other = "0123456789+-.#") != 0u);
    for (unsigned int at = 0u; !is && (at < (EMBED_SIZEOF(s_scalars) / EMBED_SIZEOF(s_scalars[0]))); at += 1u)
    {
        is = statement_word_is(word, s_scalars[at]);
    }
    return is;
}

int godot_statement_is(StatementWord word)
{
    static const char *const s_words[] = {JSON_END,  JSON_SET,    GODOT_HEAD, JSON_ITEM,  GODOT_WORD,
                                          GODOT_ROW, GODOT_OF,    GODOT_PAIR, GODOT_LINE, GODOT_PART,
                                          JSON_BODY, GODOT_COMMA, JSON_BLANK, JSON_FORMAT};
    int is = 0;
    for (unsigned int at = 0u; !is && (at < (EMBED_SIZEOF(s_words) / EMBED_SIZEOF(s_words[0]))); at += 1u)
    {
        is = statement_word_is(word, s_words[at]);
    }
    return is;
}

// whether the word at `at` of the statement is in quotes
static int make_quoted(const GodotMake *make, unsigned int at)
{
    return (at != 0u) ? (make->words[at].text[-1] == '"')
                      : ((make->words[0].text > make->text.text) && (make->words[0].text[-1] == '"'));
}

// whether the word at `at` of the statement is `word` with no quotes
static int make_is(const GodotMake *make, unsigned int at, const char *word)
{
    return (at < make->count) && !make_quoted(make, at) && statement_word_is(make->words[at], word);
}

static void make_refused(GodotMake *make, unsigned int answer)
{
    make->answer = (make->answer == REDDO2D_READ) ? answer : make->answer;
}

// The next statement of the text into `make`. A line with no word goes by. The answer is 1, or 0 at the end of the text
// and after a refusal
static int make_next(GodotMake *make)
{
    make->count = 0u;
    make->body = 0;
    make->comment = 0;
    while ((make->answer == REDDO2D_READ) && (make->count == 0u) && (make->at < make->text.length))
    {
        const StatementLine line = statement_line(make->text.text, make->text.length, make->at);
        make->at = line.next;
        make->number += 1u;
        make_refused(make, statement_words_split(line.text, line.length, make->words, &make->count));
    }
    const int is = (make->answer == REDDO2D_READ) && (make->count != 0u);
    make->comment = is && !make_quoted(make, 0u) && (make->words[0].text[0] == ';');
    make->body = is && (make->count > 1u) && make_is(make, make->count - 1u, JSON_BODY);
    make->count -= make->body ? 1u : 0u;
    return is;
}

// `count` line ends of the file
static void make_ends(GodotMake *make, unsigned int count)
{
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        mmgr_line_put(make->out, make->end);
    }
}

// whether the record `record` of the ruleset has the member `word`
static int make_listed(const GodotMake *make, const char *record, StatementWord word)
{
    const unsigned int place =
        EMBED_CALL(reddo2d_rules.record, Reddo2dRulesCfg, .rules_read = make->rules, .name = record);
    int is = 0;
    if (place != REDDO2D_NONE)
    {
        const Reddo2dRuleRecord *const found = &make->rules->records[place];
        for (unsigned int at = 0u; !is && (at < found->rules); at += 1u)
        {
            is = statement_word_is(word, make->rules->rules[found->first_rule + at].member);
        }
    }
    return is;
}

// The bytes of `word` as a string of the file has them, with no quotes. `&quot;` is an escaped quote, `&amp;` is `&`,
// and `&#10;` and `&#13;` are a line end and a return
static void make_plain_put(VerbaLinea *out, StatementWord word)
{
    static const char *const s_entities[] = {"&quot;", "&amp;", "&#10;", "&#13;"};
    static const char *const s_bytes[] = {"\\\"", "&", "\n", "\r"};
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

static void make_string_put(GodotMake *make, StatementWord word)
{
    mmgr_line_ch(make->out, '"');
    make_plain_put(make->out, word);
    mmgr_line_ch(make->out, '"');
}

static void make_word_put(GodotMake *make, StatementWord word)
{
    (void)mmgr_line_put_n(make->out, word.text, word.length);
}

static unsigned int make_value(GodotMake *make, unsigned int at, int headed, int tight, int lone);

// The brackets of a list, a call or a dictionary: its marks, whether it is a dictionary, and whether its items each
// have a line. `padded` is 1 for a blank inside the brackets, and `items` counts the items so far
typedef struct
{
    const char *open;
    const char *close;
    int keyed;
    int lined;
    int padded;
    unsigned int items;
} GodotBrackets;

// the blanks before the next item of `brackets`, with the comma after the last one
static void make_item(GodotMake *make, GodotBrackets *brackets)
{
    const int first = brackets->items == 0u;
    mmgr_line_put(make->out, first ? "" : ",");
    if (brackets->lined)
    {
        make_ends(make, 1u);
    }
    else
    {
        mmgr_line_put(make->out, (first && !brackets->padded) ? "" : " ");
    }
    brackets->items += 1u;
}

// the end of `brackets`. `comma` is 1 for a comma after its last item
static void make_closed(GodotMake *make, const GodotBrackets *brackets, int comma)
{
    const int none = brackets->items == 0u;
    mmgr_line_put(make->out, comma ? "," : "");
    if (none && brackets->keyed)
    {
        make_ends(make, brackets->lined ? make->code[GODOT_EMPTY] : 0u);
    }
    else if (brackets->lined)
    {
        // a list whose items each have a line has its last line end after the comma
        make_ends(make, (brackets->keyed || comma) ? 1u : 0u);
    }
    mmgr_line_put(make->out, (!brackets->lined && brackets->padded) ? (none ? "  " : " ") : "");
    mmgr_line_put(make->out, brackets->close);
}

// the brackets of a list with a blank inside as `padded` tells. `headed` is 1 for a list in the head of a section
static GodotBrackets make_list(const GodotMake *make, int headed, int padded)
{
    return (GodotBrackets){
        .open = "[", .close = "]", .lined = headed && !padded && (make->code[GODOT_GROUPS] != 0u), .padded = padded};
}

// The statement of the types of a typed list, `[` before the first one and `, ` before each other. The next statement
// that is no type is in `make` after it. The answer is that of `make_next`
static int make_types(GodotMake *make)
{
    int more = make_next(make);
    int typed = 0;
    while (more && make_is(make, 0u, GODOT_OF))
    {
        mmgr_line_put(make->out, typed ? ", " : "[");
        typed = 1;
        if ((make->count == 2u) && !make_quoted(make, 1u) && !make->body)
        {
            make_word_put(make, make->words[1]);
        }
        else if (make_value(make, 1u, 0, 0, 1) != make->count)
        {
            make_refused(make, REDDO2D_WORD_COUNT);
        }
        more = make_next(make);
    }
    mmgr_line_put(make->out, typed ? "]" : "");
    return more;
}

// the value of the statement from its word `at` on, which takes each word of it
static void make_value_whole(GodotMake *make, unsigned int at)
{
    // a value with a body changes the count of the statement, and it answers with that count
    const unsigned int past = make_value(make, at, 0, 0, 1);
    if (past != make->count)
    {
        make_refused(make, REDDO2D_WORD_COUNT);
    }
}

// the statement in `make` as an item of `brackets`
static void make_item_put(GodotMake *make, GodotBrackets *brackets)
{
    if (make_is(make, 0u, GODOT_ROW))
    {
        for (unsigned int at = 1u; at < make->count; at += 1u)
        {
            make_item(make, brackets);
            make_word_put(make, make->words[at]);
        }
        return;
    }
    make_item(make, brackets);
    if (make_is(make, 0u, JSON_ITEM))
    {
        make_value_whole(make, 1u);
        return;
    }
    if (make_is(make, 0u, GODOT_WORD) && (make->count == 2u))
    {
        make_word_put(make, make->words[1]);
        return;
    }
    if (make_is(make, 0u, GODOT_PAIR) && make->body)
    {
        if (!make_next(make) || !make_is(make, 0u, JSON_ITEM))
        {
            make_refused(make, REDDO2D_UNKNOWN);
            return;
        }
        make_value_whole(make, 1u);
        mmgr_line_put(make->out, (make->code[GODOT_COLON] != 0u) ? ": " : ":");
        if (!make_next(make) || !make_is(make, 0u, JSON_ITEM))
        {
            make_refused(make, REDDO2D_UNKNOWN);
            return;
        }
        make_value_whole(make, 1u);
        if (!make_next(make) || !make_is(make, 0u, JSON_END))
        {
            make_refused(make, REDDO2D_BLOCK);
        }
        return;
    }
    // each other statement is a key with its value
    if (!make_quoted(make, 0u) && (godot_statement_is(make->words[0]) || make->comment))
    {
        make_refused(make, REDDO2D_UNKNOWN);
        return;
    }
    if (!make_quoted(make, 0u) && godot_scalar_is(make->words[0]))
    {
        make_word_put(make, make->words[0]);
    }
    else
    {
        make_string_put(make, make->words[0]);
    }
    mmgr_line_put(make->out, (make->code[GODOT_COLON] != 0u) ? ": " : ":");
    make_value_whole(make, 1u);
}

// The block of `brackets` up to its `end`. The statement that began it is in `make`, or with `ready` its first one
static void make_block(GodotMake *make, GodotBrackets *brackets, int ready)
{
    int more = ready || make_next(make);
    int comma = 0;
    while (more && !make_is(make, 0u, JSON_END))
    {
        if (comma)
        {
            make_refused(make, REDDO2D_UNKNOWN);
        }
        else if (make_is(make, 0u, GODOT_COMMA) && (make->count == 1u))
        {
            comma = 1;
        }
        else
        {
            make_item_put(make, brackets);
        }
        more = make_next(make);
    }
    if (!more)
    {
        make_refused(make, REDDO2D_BLOCK);
    }
    make_closed(make, brackets, comma);
}

// the lines and the parts of a string up to their `end`
static void make_string_block(GodotMake *make)
{
    int more = make_next(make);
    mmgr_line_ch(make->out, '"');
    while (more && !make_is(make, 0u, JSON_END))
    {
        const int lined = make_is(make, 0u, GODOT_LINE);
        if ((!lined && !make_is(make, 0u, GODOT_PART)) || (make->count != 2u))
        {
            make_refused(make, REDDO2D_UNKNOWN);
        }
        else
        {
            make_plain_put(make->out, make->words[1]);
            make_ends(make, lined ? 1u : 0u);
        }
        more = make_next(make);
    }
    if (!more)
    {
        make_refused(make, REDDO2D_BLOCK);
    }
    mmgr_line_ch(make->out, '"');
}

// The words of the statement from `at` on that are the items of `brackets`. In the head of a section they end before
// the next key. The answer is the place after them
static unsigned int make_words(GodotMake *make, unsigned int at, GodotBrackets *brackets)
{
    unsigned int next = at;
    int comma = 0;
    int more = 1;
    while (more && (next < make->count))
    {
        const int quoted = make_quoted(make, next);
        const int prefix = !quoted && ((next + 1u) < make->count) && make_quoted(make, next + 1u) &&
                           (make_is(make, next, "&") || make_is(make, next, "@") || make_is(make, next, "^"));
        comma = make_is(make, next, GODOT_COMMA);
        more = !comma && (quoted || prefix || godot_scalar_is(make->words[next]));
        if (more)
        {
            make_item(make, brackets);
            if (prefix)
            {
                make_word_put(make, make->words[next]);
                next += 1u;
            }
            if (quoted || prefix)
            {
                make_string_put(make, make->words[next]);
            }
            else
            {
                make_word_put(make, make->words[next]);
            }
            next += 1u;
        }
    }
    make_closed(make, brackets, comma);
    return next + (comma ? 1u : 0u);
}

// The value of the statement at its word `at`. `headed` is 1 for a value in the head of a section, and `tight` for a
// list there with no blank inside its brackets. `lone` is 1 where the value can have a body, as no word comes after it.
// The answer is the place after the value, and for a value with a body the count of the last statement
static unsigned int make_value(GodotMake *make, unsigned int at, int headed, int tight, int lone)
{
    if (at >= make->count)
    {
        make_refused(make, REDDO2D_WORD_COUNT);
        return at;
    }
    const StatementWord word = make->words[at];
    const int blocked = lone && make->body && ((at + 1u) == make->count);
    if (make_quoted(make, at))
    {
        make_string_put(make, word);
        return at + 1u;
    }
    if (godot_scalar_is(word))
    {
        make_word_put(make, word);
        return at + 1u;
    }
    if (((at + 1u) < make->count) && make_quoted(make, at + 1u) &&
        (statement_word_is(word, "&") || statement_word_is(word, "@") || statement_word_is(word, "^")))
    {
        make_word_put(make, word);
        make_string_put(make, make->words[at + 1u]);
        return at + 2u;
    }
    if (blocked && (make->depth >= GODOT_DEPTH))
    {
        make_refused(make, REDDO2D_BLOCK);
        return make->count;
    }
    make->depth += 1u;
    unsigned int past = 0u;
    const int padded = make->code[GODOT_PAD] != 0u;
    if (blocked && statement_word_is(word, GODOT_STRING))
    {
        make_string_block(make);
        past = make->count;
    }
    else if (statement_word_is(word, GODOT_DICTIONARY))
    {
        GodotBrackets brackets = {
            .open = "{", .close = "}", .keyed = 1, .lined = make->code[GODOT_SPREAD] != 0u, .padded = padded};
        mmgr_line_put(make->out, brackets.open);
        if (blocked)
        {
            make_block(make, &brackets, 0);
        }
        else
        {
            make_closed(make, &brackets, 0);
        }
        past = blocked ? make->count : (at + 1u);
    }
    else
    {
        const int list = statement_word_is(word, JSON_WORD_LIST);
        GodotBrackets brackets = make_list(make, headed, padded && !tight);
        int ready = 0;
        if (!list)
        {
            brackets =
                (GodotBrackets){.open = "(", .close = ")", .padded = padded && !make_listed(make, GODOT_TIGHT, word)};
            make_word_put(make, word);
            ready = blocked && make_types(make);
        }
        mmgr_line_put(make->out, brackets.open);
        if (blocked)
        {
            make_block(make, &brackets, ready);
            past = make->count;
        }
        else
        {
            past = make_words(make, at + 1u, &brackets);
        }
    }
    make->depth -= 1u;
    return past;
}

// the key and the value from the word `at` of the statement in the head of a section: the place after them
static unsigned int make_head_put(GodotMake *make, unsigned int at, int lone)
{
    const StatementWord key = make->words[at];
    const int spaced = make_listed(make, GODOT_SPACED, key);
    mmgr_line_ch(make->out, ' ');
    make_word_put(make, key);
    mmgr_line_put(make->out, spaced ? "= " : "=");
    return make_value(make, at + 1u, 1, !spaced, lone);
}

// The property of the statement, which is in the body of a section
static void make_property_put(GodotMake *make)
{
    const unsigned int at = make_is(make, 0u, JSON_SET) ? 1u : 0u;
    if (((at + 1u) >= make->count) || (!make_quoted(make, at) && (at == 0u) && godot_statement_is(make->words[0])))
    {
        make_refused(make, ((at + 1u) >= make->count) ? REDDO2D_WORD_COUNT : REDDO2D_UNKNOWN);
        return;
    }
    if (make_quoted(make, at))
    {
        make_string_put(make, make->words[at]);
    }
    else
    {
        make_word_put(make, make->words[at]);
    }
    mmgr_line_put(make->out, " = ");
    make_value_whole(make, at + 1u);
}

// The section of the statement with its body. The answer is 1 for a section with a property
static int make_section(GodotMake *make)
{
    const int blocked = make->body;
    unsigned int at = 1u;
    int filled = 0;
    int open = 1;
    mmgr_line_ch(make->out, '[');
    make_word_put(make, make->words[0]);
    make->body = 0;
    while ((make->answer == REDDO2D_READ) && (at < make->count))
    {
        at = make_head_put(make, at, 0);
    }
    int more = blocked && make_next(make);
    while (more && !make_is(make, 0u, JSON_END))
    {
        if (open && make_is(make, 0u, GODOT_HEAD) && (make->count > 2u))
        {
            if (make_head_put(make, 1u, 1) != make->count)
            {
                make_refused(make, REDDO2D_WORD_COUNT);
            }
        }
        else
        {
            mmgr_line_put(make->out, open ? "]" : "");
            make_ends(make, open ? make->code[GODOT_BODY] : 1u);
            open = 0;
            filled = 1;
            if (make->comment)
            {
                make_word_put(make, make->words[0]);
            }
            else
            {
                make_property_put(make);
            }
        }
        more = make_next(make);
    }
    if (blocked && !more)
    {
        make_refused(make, REDDO2D_BLOCK);
    }
    mmgr_line_put(make->out, open ? "]" : "");
    return filled;
}

unsigned int godot_file_put(StatementWord text, const Reddo2dRules *rules, const char *end, PlatformText *out,
                            unsigned int *root, unsigned int *line)
{
    GodotMake make = {.text = text, .rules = rules, .end = end, .out = &out->line};
    const unsigned int layout =
        EMBED_CALL(reddo2d_rules.record, Reddo2dRulesCfg, .rules_read = rules, .name = GODOT_LAYOUT);
    for (unsigned int at = 0u; at < GODOT_CODES; at += 1u)
    {
        const int has = (layout != REDDO2D_NONE) && (at < rules->records[layout].rules);
        make.code[at] = has ? rules->rules[rules->records[layout].first_rule + at].bits : 0u;
    }
    StatementWord before = {"", 0u};
    unsigned int due = 0u;
    int first = 1;
    while (make_next(&make))
    {
        const StatementWord name = make.words[0];
        if (make.comment)
        {
            make_ends(&make, due);
            make_word_put(&make, name);
            due = 1u;
            continue;
        }
        const int scene = make_is(&make, 0u, GODOT_SCENE);
        if (first && !scene && !make_is(&make, 0u, GODOT_RESOURCE))
        {
            make_refused(&make, REDDO2D_NO_HEAD);
            break;
        }
        *root = first ? (scene ? REDDO2D_GODOT_SCENE : REDDO2D_GODOT_RESOURCE) : *root;
        const int joined =
            (before.length == name.length) &&
            (EMBED_CALL(memor.cmp, MemoriaCfg, .src = before.text, .other = name.text, .bytes = name.length) == 0) &&
            make_listed(&make, GODOT_JOINED, name);
        make_ends(&make, joined ? 1u : due);
        const int filled = make_section(&make);
        due = make.code[filled ? GODOT_NEXT
                               : ((first || make_listed(&make, GODOT_JOINED, name)) ? GODOT_FIRST : GODOT_BARE)];
        before = filled ? (StatementWord){"", 0u} : name;
        first = 0;
    }
    make_ends(&make, make.code[(*root == REDDO2D_GODOT_SCENE) ? GODOT_LAST : GODOT_RESOURCE_LAST]);
    make_refused(&make, first ? REDDO2D_NO_HEAD : REDDO2D_READ);
    *line = make.number;
    return ((make.answer == REDDO2D_READ) && !mmgr_line_ok(&out->line)) ? REDDO2D_TOO_LARGE : make.answer;
}

unsigned int reddo2d_godot_text_exported(const Reddo2dGodotTextCfg *args)
{
    StatementWord words[REDDO2D_WORDS];
    char name[REDDO2D_CHAIN_BYTES];
    Reddo2dRules rules;
    void *cell = EMBED_NULL;
    unsigned int count = 0u;
    unsigned int rule_line = 0u;
    unsigned int number = 1u;
    *args->line_out = 1u;
    StatementLine line = statement_line(args->text, args->length, 0u);
    while (((statement_words_split(line.text, line.length, words, &count) == REDDO2D_READ) &&
            (line.next < args->length)) &&
           ((count == 0u) || (words[0].text[0] == ';')))
    {
        line = statement_line(args->text, args->length, line.next);
        number += 1u;
    }
    if ((count != 2u) || !statement_word_is(words[0], JSON_FORMAT) ||
        (EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = words[1].text, .cap = words[1].length, .other = "godot") ==
         0) ||
        (statement_name_set(name, words[1]) != REDDO2D_READ))
    {
        return REDDO2D_NO_HEAD;
    }
    unsigned int answer = EMBED_CALL(reddo2d_rules.bundled, Reddo2dRulesCfg, .name = name, .rules = &rules,
                                     .owner = args->owner, .cell_out = &cell, .line_out = &rule_line);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    // the line end of the first statement is that of the file
    const int returned =
        (line.next >= 2u) && (args->text[line.next - 1u] == '\n') && (args->text[line.next - 2u] == '\r');
    // the statements for the blanks of the file come before its first section
    const unsigned int first = line.next;
    unsigned int at = first;
    unsigned int lines = number;
    while ((at < args->length) && statement_begins(statement_line(args->text, args->length, at), JSON_BLANK))
    {
        at = statement_line(args->text, args->length, at).next;
        lines += 1u;
    }
    const StatementWord blanks = {args->text + first, at - first};
    const StatementWord body = {args->text + at, args->length - at};
    PlatformText made;
    platform_text_begun(&made, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    PlatformText *const out = (blanks.length != 0u) ? &made : args->text_out;
    answer = godot_file_put(body, &rules, returned ? "\r\n" : "\n", out, args->root_out, args->line_out);
    *args->line_out = (answer != REDDO2D_READ) ? (*args->line_out + lines) : 0u;
    if ((answer == REDDO2D_READ) && (blanks.length != 0u))
    {
        const char *const bytes = platform_text_bytes(&made);
        answer = (bytes == EMBED_NULL) ? REDDO2D_NO_CELL : answer;
        if (bytes != EMBED_NULL)
        {
            // the text is below REDDO2D_FILE_BYTES, its bound
            json_blanks_put(blanks, (StatementWord){bytes, (unsigned int)platform_text_size(&made)}, GODOT_MARKS,
                            &args->text_out->line);
            answer = mmgr_line_ok(&args->text_out->line) ? REDDO2D_READ : REDDO2D_TOO_LARGE;
        }
    }
    platform_text_ended(&made);
    g_platform_guard->buf_release(cell, args->owner);
    return answer;
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// rpgmaker_js.c: a script of RPG Maker as lines of a game, and back. A record of the ruleset has the call in `at`, in
// the format of the script of MZ. Its block has the lines of the game. Both have the names of the rows, and a name
// stands for a value. Thus one record reads from either side.
//
// The kind of a row says which bytes a value can have on each side. A switch is `3` in a script and `s3` in a game
#include "rpgmaker_js.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "rpgmaker_rule.h"

// the bytes of a value of a row at most, and the bytes that a value can have
#define JS_VALUE_BYTES 128u
#define JS_LIST "0123456789.,-"
#define JS_DIGITS "0123456789"
#define JS_HEX "0123456789abcdef"
#define JS_WORD "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_"
// the two forms of a character in a script, and the front of an event
#define JS_PLAYER "$gamePlayer"
#define JS_EVENT "$gameMap.event("
// the word of a statement in a `.supp`
#define JS_STATEMENT "statement"
// a quote of a text of reddo
#define JS_QUOTE "&quot;"

// The tokens that go out of a script, each with its word in a `.supp`. The two last are the escapes of a line end and
// of a tab, as the text of a file has them
static const struct
{
    char token;
    const char *word;
} s_tokens[] = {{' ', "space"}, {'\t', "tab"}, {'\n', "line"}, {'\r', "return"}, {';', "semicolon"}};
#define JS_TOKENS (EMBED_SIZEOF(s_tokens) / EMBED_SIZEOF(s_tokens[0]))
#define JS_TOKEN_BYTES " \t\n\r;"

// A code: the place in the script with no blanks, the token, and the count of them. A count of 0 tells that the author
// has no blank at a place where the format has one
typedef struct
{
    unsigned int at;
    unsigned int run;
    char token;
} JsCode;

// A script with no blanks, and its codes, in one cell
typedef struct
{
    JsCode *codes;
    unsigned int count;
    char *text;
    unsigned int length;
} JsScript;

// the values of the rows of a record, by the numbers of the rows, each with its end
typedef struct
{
    char text[RPG_GROUPS][JS_VALUE_BYTES];
    int given[RPG_GROUPS];
} JsValues;

// the count of the bytes of `set` at the front of `word`
static unsigned int span_of(StatementWord word, const char *set)
{
    // a span lies inside the word, whose length is an unsigned int
    return (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = word.text, .cap = word.length, .other = set);
}

// the bytes of `word` without its first `count` bytes
static StatementWord past(StatementWord word, unsigned int count)
{
    const unsigned int cut = (count < word.length) ? count : word.length;
    return (StatementWord){word.text + cut, word.length - cut};
}

// the bytes of `front` where `word` begins with it, or 0
static unsigned int begins(StatementWord word, const char *front)
{
    // a front of the code is a few bytes
    const unsigned int length =
        (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = front, .cap = JS_VALUE_BYTES);
    const int is = (word.length >= length) &&
                   (EMBED_CALL(memor.cmp, MemoriaCfg, .src = word.text, .other = front, .bytes = length) == 0);
    return is ? length : 0u;
}

static StatementWord word_of(const char *text)
{
    return (StatementWord){text,
                           (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = JS_VALUE_BYTES)};
}

static double number_of(StatementWord word)
{
    double number = 0.0;
    return ((word.length != 0u) && (statement_number(word, &number) == REDDO2D_READ)) ? number : 0.0;
}

// the bytes of a number at the front of `word`: a sign, its digits, and the digits after a point. 0 for none
static unsigned int span_number(StatementWord word)
{
    const unsigned int sign = begins(word, "-");
    const unsigned int whole = span_of(past(word, sign), JS_DIGITS);
    const unsigned int point = (whole != 0u) ? begins(past(word, sign + whole), ".") : 0u;
    const unsigned int part = (point != 0u) ? span_of(past(word, sign + whole + point), JS_DIGITS) : 0u;
    return (whole != 0u) ? (sign + whole + ((part != 0u) ? (point + part) : 0u)) : 0u;
}

// ---- the codes ----

// The script `word` with no blanks into `script`, whose cell the caller gives back. A text in quotes keeps its blanks.
// The answer is 1, or 0 where the pool has no room
static int script_collapsed(StatementWord word, const CellOwner *owner, JsScript *script)
{
    // the count of the codes and that of the bytes are those of the script at most
    const embed_word room = (embed_word)word.length + 1u;
    *script = (JsScript){EMBED_NULL, 0u, EMBED_NULL, 0u};
    script->codes = (JsCode *)g_platform_guard->temporary_buf_alloc((room * EMBED_SIZEOF(JsCode)) + room, owner);
    if (script->codes == EMBED_NULL)
    {
        return 0;
    }
    script->text = (char *)(void *)(script->codes + room);
    char quote = '\0';
    unsigned int at = 0u;
    while (at < word.length)
    {
        const char byte = word.text[at];
        const StatementWord rest = past(word, at);
        const int entity = begins(rest, JS_QUOTE) != 0u;
        const int escaped = (byte == '\\') && (rest.length > 1u);
        // the text of a quote is one token, and its semicolon is not one of the script
        const unsigned int bytes = entity ? begins(rest, JS_QUOTE) : (escaped ? 2u : 1u);
        const char sign = entity ? '"' : byte;
        const int blank = !entity && !escaped && (quote == '\0') &&
                          (EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = JS_TOKEN_BYTES,
                                      .cap = EMBED_SIZEOF(JS_TOKEN_BYTES) - 1u, .byte = byte) != EMBED_NULL);
        if (blank)
        {
            JsCode *const last = (script->count != 0u) ? &script->codes[script->count - 1u] : EMBED_NULL;
            const int same = (last != EMBED_NULL) && (last->at == script->length) && (last->token == byte);
            script->count += same ? 0u : 1u;
            JsCode *const code = &script->codes[script->count - 1u];
            *code = (JsCode){script->length, same ? (code->run + 1u) : 1u, byte};
            at += 1u;
            continue;
        }
        const int quotes = !escaped && ((sign == '"') || (sign == '\'') || (sign == '`'));
        quote = (quotes && (quote == '\0')) ? sign : ((quotes && (quote == sign)) ? '\0' : quote);
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = script->text + script->length, .src = word.text + at, .bytes = bytes);
        script->length += bytes;
        at += bytes;
    }
    script->text[script->length] = '\0';
    return 1;
}

// the count of the codes of `script` from `at` on that have the place of the first of them
static unsigned int codes_here(const JsScript *script, unsigned int at, unsigned int place)
{
    unsigned int count = 0u;
    while (((at + count) < script->count) && (script->codes[at + count].at == place))
    {
        count += 1u;
    }
    return count;
}

// The codes of the script `own` that are not those of the format, `formed`, as lines of a `.supp`. Both are the same
// script with no blanks. A place goes out with each of its codes, or with `none`
static void codes_put(const JsScript *own, const JsScript *formed, VerbaLinea *out)
{
    unsigned int mine = 0u;
    unsigned int its = 0u;
    while ((mine < own->count) || (its < formed->count))
    {
        const unsigned int first = (mine < own->count) ? own->codes[mine].at : (own->length + 1u);
        const unsigned int second = (its < formed->count) ? formed->codes[its].at : (own->length + 1u);
        const unsigned int place = (first < second) ? first : second;
        const unsigned int count = codes_here(own, mine, place);
        const unsigned int others = codes_here(formed, its, place);
        int same = count == others;
        for (unsigned int at = 0u; same && (at < count); at += 1u)
        {
            same = (own->codes[mine + at].token == formed->codes[its + at].token) &&
                   (own->codes[mine + at].run == formed->codes[its + at].run);
        }
        for (unsigned int at = 0u; !same && (at < ((count != 0u) ? count : 1u)); at += 1u)
        {
            const JsCode none = {place, 0u, '\0'};
            const JsCode *const code = (count != 0u) ? &own->codes[mine + at] : &none;
            const char *word = "none";
            for (unsigned int token = 0u; token < JS_TOKENS; token += 1u)
            {
                word = ((code->run != 0u) && (s_tokens[token].token == code->token)) ? s_tokens[token].word : word;
            }
            mmgr_line_put(out, "blank ");
            mmgr_line_decimal(out, place, 1u);
            mmgr_line_ch(out, ' ');
            mmgr_line_put(out, word);
            mmgr_line_ch(out, ' ');
            mmgr_line_decimal(out, code->run, 1u);
            mmgr_line_ch(out, '\n');
        }
        mine += count;
        its += others;
    }
}

// The line `line` of a `.supp` into `code`. The answer is REDDO2D_READ, or a refusal for a line that is no code
static unsigned int code_read(StatementLine line, JsCode *code)
{
    StatementWord words[REDDO2D_WORDS];
    unsigned int count = 0u;
    if ((statement_words_split(line.text, line.length, words, &count) != REDDO2D_READ) || (count != 4u) ||
        !statement_word_is(words[0], "blank"))
    {
        return REDDO2D_UNKNOWN;
    }
    const double place = number_of(words[1]);
    const double run = number_of(words[3]);
    const int none = statement_word_is(words[2], "none");
    unsigned int token = 0u;
    while ((token < JS_TOKENS) && !statement_word_is(words[2], s_tokens[token].word))
    {
        token += 1u;
    }
    if (!none && (token == JS_TOKENS))
    {
        return REDDO2D_UNKNOWN;
    }
    if ((place < 0.0) || (place > (double)REDDO2D_FILE_BYTES) || (run < (none ? 0.0 : 1.0)) ||
        (run > (none ? 0.0 : (double)REDDO2D_FILE_BYTES)))
    {
        return REDDO2D_RANGE;
    }
    // the comparisons come first, and thus each cast holds its number
    *code = (JsCode){(unsigned int)place, (unsigned int)run, none ? '\0' : s_tokens[token].token};
    return REDDO2D_READ;
}

// whether the byte `byte` is one of a word or of a number, which no blank goes into
static int of_word(char byte)
{
    return EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = JS_WORD ".", .cap = EMBED_SIZEOF(JS_WORD), .byte = byte) !=
           EMBED_NULL;
}

static void code_put(const JsCode *code, VerbaLinea *out)
{
    for (unsigned int each = 0u; each < code->run; each += 1u)
    {
        mmgr_line_ch(out, code->token);
    }
}

// The script `formed` onto `out`, with the blanks of the author at each place that has a code in the `.supp` at `supp`.
// Each other place has those of the format. The places of the `.supp` go up.
//
// A person can change a line of the game, and the script then has other places. A place inside a word keeps the format,
// as a blank there makes another script. The answer is REDDO2D_READ, or a refusal for a line that is no code
static unsigned int codes_back(const JsScript *formed, const char *supp, unsigned int length, VerbaLinea *out)
{
    unsigned int at = 0u;
    unsigned int its = 0u;
    JsCode code = {formed->length + 1u, 0u, '\0'};
    int has = 0;
    for (unsigned int place = 0u; place <= formed->length; place += 1u)
    {
        int author = 0;
        const int inside = (place != 0u) && (place < formed->length) && of_word(formed->text[place - 1u]) &&
                           of_word(formed->text[place]);
        for (;;)
        {
            while (!has && (supp != EMBED_NULL) && (at < length))
            {
                const StatementLine line = statement_line(supp, length, at);
                at = line.next;
                if (statement_begins(line, JS_STATEMENT))
                {
                    continue;
                }
                const unsigned int answer = (line.length != 0u) ? code_read(line, &code) : REDDO2D_READ;
                if ((answer != REDDO2D_READ) || ((line.length != 0u) && (code.at < place)))
                {
                    return (answer != REDDO2D_READ) ? answer : REDDO2D_RANGE;
                }
                has = line.length != 0u;
            }
            if (!has || (code.at != place))
            {
                break;
            }
            author = author || !inside;
            if (!inside)
            {
                code_put(&code, out);
            }
            has = 0;
        }
        const unsigned int count = codes_here(formed, its, place);
        for (unsigned int each = 0u; !author && (each < count); each += 1u)
        {
            code_put(&formed->codes[its + each], out);
        }
        its += count;
        if (place < formed->length)
        {
            mmgr_line_ch(out, formed->text[place]);
        }
    }
    return mmgr_line_ok(out) ? REDDO2D_READ : REDDO2D_TOO_LARGE;
}

// ---- the values ----

// The number of the row `row` among the values, or RPG_GROUPS for a row with no such number
static unsigned int row_number(const Reddo2dRule *row)
{
    const double number = number_of(word_of(row->member));
    // the comparisons come first, and thus the cast holds the number
    return ((number >= 1.0) && (number < (double)RPG_GROUPS)) ? (unsigned int)number : RPG_GROUPS;
}

// The value `word` of the row `row` into `values`: 1, or 0 for one past its bound, or another one than the record has
// for the same name already
static int value_set(JsValues *values, const Reddo2dRule *row, StatementWord word)
{
    const unsigned int place = row_number(row);
    if ((place == RPG_GROUPS) || (word.length >= JS_VALUE_BYTES))
    {
        return 0;
    }
    if (values->given[place])
    {
        return statement_word_is(word, values->text[place]);
    }
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = values->text[place], .src = word.text, .bytes = word.length);
    values->text[place][word.length] = '\0';
    values->given[place] = 1;
    return 1;
}

// The bytes of the value of the kind `kind` at the front of `rest` of a script, and the value itself into `value`. 0
// for no value of that kind
static unsigned int script_value(unsigned int kind, StatementWord rest, StatementWord *value)
{
    if (kind == REDDO2D_RULE_OBJECT)
    {
        const unsigned int player = begins(rest, JS_PLAYER);
        const unsigned int front = begins(rest, JS_EVENT);
        const unsigned int digits = (front != 0u) ? span_of(past(rest, front), JS_DIGITS) : 0u;
        const int closes = (digits != 0u) && (rest.length > (front + digits)) && (rest.text[front + digits] == ')');
        *value = (player != 0u) ? (StatementWord){"-1", 2u} : (StatementWord){rest.text + front, digits};
        return (player != 0u) ? player : (closes ? (front + digits + 1u) : 0u);
    }
    const int lists = (kind == REDDO2D_RULE_NUMBERS) || (kind == REDDO2D_RULE_RGBA);
    const unsigned int length = lists                         ? span_of(rest, JS_LIST)
                                : (kind == REDDO2D_RULE_TEXT) ? span_of(rest, JS_WORD)
                                                              : span_number(rest);
    *value = (StatementWord){rest.text, length};
    return length;
}

// the bytes of the value of the kind `kind` at the front of `rest` of a line of a game, 0 for none
static unsigned int line_value(unsigned int kind, StatementWord rest)
{
    switch (kind)
    {
    case REDDO2D_RULE_OBJECT: {
        const unsigned int player = begins(rest, "player");
        const unsigned int map = (begins(rest, "m") != 0u) ? span_of(past(rest, 1u), JS_DIGITS) : 0u;
        const unsigned int front = (map != 0u) ? begins(past(rest, 1u + map), ".e") : 0u;
        const unsigned int event = (front != 0u) ? span_of(past(rest, 1u + map + front), JS_DIGITS) : 0u;
        return (player != 0u) ? player : ((event != 0u) ? (1u + map + front + event) : 0u);
    }
    case REDDO2D_RULE_ITEM:
    case REDDO2D_RULE_WEAPON:
    case REDDO2D_RULE_ARMOR: {
        const unsigned int name = begins(rest, reddo2d_rpgmaker_files[kind - REDDO2D_RULE_ITEM]);
        const unsigned int front = (name != 0u) ? (name + begins(past(rest, name), "[")) : 0u;
        const unsigned int digits = (front > name) ? span_of(past(rest, front), JS_DIGITS) : 0u;
        const unsigned int held = (digits != 0u) ? begins(past(rest, front + digits), REDDO2D_RPGMAKER_HELD) : 0u;
        return (held != 0u) ? (front + digits + held) : 0u;
    }
    case REDDO2D_RULE_SWITCH:
    case REDDO2D_RULE_VARIABLE: {
        const unsigned int front = begins(rest, (kind == REDDO2D_RULE_SWITCH) ? "s" : "v");
        const unsigned int digits = (front != 0u) ? span_of(past(rest, front), JS_DIGITS) : 0u;
        return (digits != 0u) ? (front + digits) : 0u;
    }
    case REDDO2D_RULE_NUMBERS: {
        // a list of a color or of a tone has four numbers
        unsigned int length = 0u;
        for (unsigned int at = 0u; at < 4u; at += 1u)
        {
            const unsigned int blank = (at != 0u) ? begins(past(rest, length), " ") : 0u;
            const unsigned int number = span_number(past(rest, length + blank));
            if ((number == 0u) || ((at != 0u) && (blank == 0u)))
            {
                return 0u;
            }
            length += blank + number;
        }
        return length;
    }
    case REDDO2D_RULE_RGBA: {
        const unsigned int length = span_of(rest, JS_HEX);
        return (length == 8u) ? length : 0u;
    }
    case REDDO2D_RULE_WORD:
    case REDDO2D_RULE_TEXT:
        return span_of(rest, JS_WORD);
    default:
        return span_number(rest);
    }
}

// The value `word` of a line of a game as the value of a script onto `out`, by the kind of the row `row`. The answer is
// 1, or 0 for a value that no script gives
static int value_back(const RpgEvents *events, const Reddo2dRule *row, StatementWord word, VerbaLinea *out)
{
    const double number = number_of(word);
    const double side = (double)events->args->side;
    switch (row->kind)
    {
    case REDDO2D_RULE_OBJECT: {
        if (statement_word_is(word, "player"))
        {
            mmgr_line_put(out, JS_PLAYER);
            return 1;
        }
        const unsigned int map = span_of(past(word, 1u), JS_DIGITS);
        const StatementWord event = past(word, map + 3u);
        mmgr_line_put(out, JS_EVENT);
        (void)mmgr_line_put_n(out, event.text, event.length);
        mmgr_line_ch(out, ')');
        // a script names the events of its own map alone
        return number_of((StatementWord){word.text + 1, map}) == (double)events->args->map;
    }
    case REDDO2D_RULE_SWITCH:
    case REDDO2D_RULE_VARIABLE:
        (void)mmgr_line_put_n(out, word.text + 1, word.length - 1u);
        return 1;
    case REDDO2D_RULE_ITEM:
    case REDDO2D_RULE_WEAPON:
    case REDDO2D_RULE_ARMOR: {
        // the word has the name of the file, a bracket, and then the number
        const StatementWord digits =
            past(word, begins(word, reddo2d_rpgmaker_files[row->kind - REDDO2D_RULE_ITEM]) + 1u);
        (void)mmgr_line_put_n(out, digits.text, span_of(digits, JS_DIGITS));
        return 1;
    }
    case REDDO2D_RULE_CELLS:
        statement_value_put(out, (side > 0.0) ? (number / side) : 0.0);
        return side > 0.0;
    case REDDO2D_RULE_PERCENT:
        statement_value_put(out, number * 100.0);
        return 1;
    case REDDO2D_RULE_ALPHA: {
        // the part of 255 is a whole number in a script, and the line has its four first places
        const int whole = (int)((number * 255.0) + 0.5);
        mmgr_line_decimal_signed(out, whole);
        return (number >= 0.0) && (number <= 1.0);
    }
    case REDDO2D_RULE_TURN:
        statement_value_put(out, -number * 2.0);
        return 1;
    case REDDO2D_RULE_SPEED:
        for (unsigned int power = 0u; power <= 8u; power += 1u)
        {
            if (((double)(1u << power) * side) == (number * 256.0))
            {
                mmgr_line_decimal(out, power, 1u);
                return 1;
            }
        }
        return 0;
    case REDDO2D_RULE_NUMBERS:
        for (unsigned int at = 0u; at < word.length; at += 1u)
        {
            mmgr_line_put(out, (word.text[at] == ' ') ? "," : "");
            mmgr_line_ch(out, word.text[at]);
        }
        return 1;
    case REDDO2D_RULE_RGBA:
        for (unsigned int at = 0u; (at + 1u) < word.length; at += 2u)
        {
            unsigned int byte = 0u;
            for (unsigned int digit = 0u; digit < 2u; digit += 1u)
            {
                const char sign = word.text[at + digit];
                // the span of the value has hex digits alone
                byte = (byte * 16u) + (unsigned int)((sign <= '9') ? (sign - '0') : (sign - 'a' + 10));
            }
            mmgr_line_put(out, (at != 0u) ? ", " : "");
            mmgr_line_decimal(out, byte, 1u);
        }
        return 1;
    case REDDO2D_RULE_WORD:
        for (int code = 0; code < 256; code += 1)
        {
            const char *const said = rpg_table_word(events, row->key, code);
            if ((said != EMBED_NULL) && statement_word_is(word, said))
            {
                mmgr_line_decimal_signed(out, code);
                return 1;
            }
        }
        return 0;
    default:
        (void)mmgr_line_put_n(out, word.text, word.length);
        return 1;
    }
}

// ---- the two ways ----

// The next part of the text `form` of a record: a row for the name of one, or its bytes. The answer is the bytes of it
static unsigned int part_next(const RpgEvents *events, const Reddo2dRuleRecord *record, StatementWord form,
                              const Reddo2dRule **row)
{
    const unsigned int word = span_of(form, JS_WORD);
    *row = (word != 0u) ? rpg_row_found(events, record, (StatementWord){form.text, word}) : EMBED_NULL;
    return (word != 0u) ? word : 1u;
}

// The bytes of `text` that the text `form` of `record` matches, with the values of its rows in `values`. `scripted` is
// 1 for the side of the script. 0 for no match
static unsigned int form_matched(const RpgEvents *events, const Reddo2dRuleRecord *record, StatementWord form,
                                 StatementWord text, int scripted, JsValues *values)
{
    unsigned int at = 0u;
    while (form.length != 0u)
    {
        const Reddo2dRule *row = EMBED_NULL;
        const unsigned int part = part_next(events, record, form, &row);
        const StatementWord rest = past(text, at);
        if (scripted && (form.text[0] == ' '))
        {
            // the script has no blank here, as its codes have them
            form = past(form, part);
            continue;
        }
        if (row == EMBED_NULL)
        {
            if ((rest.length < part) ||
                (EMBED_CALL(memor.cmp, MemoriaCfg, .src = rest.text, .other = form.text, .bytes = part) != 0))
            {
                return 0u;
            }
            at += part;
            form = past(form, part);
            continue;
        }
        StatementWord value = {EMBED_NULL, 0u};
        const unsigned int length = scripted ? script_value(row->kind, rest, &value) : line_value(row->kind, rest);
        value = scripted ? value : (StatementWord){rest.text, length};
        if ((length == 0u) || !value_set(values, row, value))
        {
            return 0u;
        }
        at += length;
        form = past(form, part);
    }
    return at;
}

// The lines of a game from `at` of `text` that the block of `record` gives, with their values. The answer is the place
// after them, or `at` for no match
static unsigned int block_matched(const RpgEvents *events, const Reddo2dRuleRecord *record, const char *text,
                                  unsigned int length, unsigned int at, JsValues *values)
{
    unsigned int next = at;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = values, .val = 0, .bytes = EMBED_SIZEOF(*values));
    for (unsigned int each = record->first_rule; each < (record->first_rule + record->rules); each += 1u)
    {
        const Reddo2dRule *const rule = &events->rules->rules[each];
        if (rule->statement != REDDO2D_RULE_LINE)
        {
            continue;
        }
        if (next >= length)
        {
            return at;
        }
        const StatementLine line = statement_line(text, length, next);
        const StatementWord whole = {line.text, line.length};
        if ((line.length == 0u) || (form_matched(events, record, rule->body, whole, 0, values) != line.length))
        {
            return at;
        }
        next = line.next;
    }
    return next;
}

// The next statement of the `.supp` at `supp` from `at` on: its text, and the number of its line in the format into
// `number`. The place after it goes into `next`. EMBED_NULL for no more
static StatementWord statement_next(const char *supp, unsigned int length, unsigned int at, unsigned int *number,
                                    unsigned int *next)
{
    StatementWord words[REDDO2D_WORDS];
    unsigned int count = 0u;
    while ((supp != EMBED_NULL) && (at < length))
    {
        const StatementLine line = statement_line(supp, length, at);
        at = line.next;
        if (statement_begins(line, JS_STATEMENT) &&
            (statement_words_split(line.text, line.length, words, &count) == REDDO2D_READ) && (count == 3u))
        {
            const double place = number_of(words[1]);
            // the comparisons come first, and thus the cast holds the number
            *number = ((place >= 1.0) && (place <= (double)REDDO2D_FILE_BYTES)) ? (unsigned int)place : 1u;
            *next = at;
            return words[2];
        }
    }
    return (StatementWord){EMBED_NULL, 0u};
}

// The lines of a game and the statements of the `.supp` at `supp` as a script in the format of MZ onto `out`. A
// statement goes at its line, and the calls of the game fill the others in their order. The answer is REDDO2D_READ, or
// REDDO2D_UNKNOWN for a line that no record gives
static unsigned int lines_back(const RpgEvents *events, const char *name, int asks, StatementWord game,
                               const char *supp, unsigned int supp_length, VerbaLinea *out)
{
    const char *const text = game.text;
    const unsigned int length = game.length;
    unsigned int at = 0u;
    unsigned int line = 1u;
    unsigned int number = 0u;
    unsigned int supp_at = 0u;
    StatementWord said = statement_next(supp, supp_length, 0u, &number, &supp_at);
    while ((at < length) || (said.text != EMBED_NULL))
    {
        mmgr_line_put(out, (line != 1u) ? "\n" : "");
        line += 1u;
        if ((said.text != EMBED_NULL) && ((number < line) || (at >= length)))
        {
            (void)mmgr_line_put_n(out, said.text, said.length);
            said = statement_next(supp, supp_length, supp_at, &number, &supp_at);
            continue;
        }
        JsValues values;
        const Reddo2dRuleRecord *found = EMBED_NULL;
        unsigned int next = at;
        for (unsigned int each = 0u; (next == at) && (each < events->rules->records_count); each += 1u)
        {
            found = &events->rules->records[each];
            next = EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = found->name, .other = name, .cap = REDDO2D_RULE_BYTES)
                       ? block_matched(events, found, text, length, at, &values)
                       : at;
        }
        if (next == at)
        {
            return REDDO2D_UNKNOWN;
        }
        StatementWord form = found->pattern;
        while (form.length != 0u)
        {
            const Reddo2dRule *row = EMBED_NULL;
            const unsigned int part = part_next(events, found, form, &row);
            const unsigned int place = (row != EMBED_NULL) ? row_number(row) : RPG_GROUPS;
            if (row == EMBED_NULL)
            {
                (void)mmgr_line_put_n(out, form.text, part);
            }
            else if ((place == RPG_GROUPS) || !values.given[place] ||
                     !value_back(events, row, word_of(values.text[place]), out))
            {
                return REDDO2D_UNKNOWN;
            }
            form = past(form, part);
        }
        // a question is a part of a command, and it has no end of its own
        mmgr_line_put(out, asks ? "" : ";");
        at = next;
    }
    return mmgr_line_ok(out) ? REDDO2D_READ : REDDO2D_TOO_LARGE;
}

// the script `script` as lines of a game onto `out`: REDDO2D_READ, or REDDO2D_UNKNOWN for a part that no record has
static unsigned int script_there(RpgEvents *events, const char *name, int whole, const JsScript *script,
                                 VerbaLinea *out)
{
    const StatementWord text = {script->text, script->length};
    unsigned int at = 0u;
    while (at < text.length)
    {
        JsValues values;
        const Reddo2dRuleRecord *found = EMBED_NULL;
        unsigned int length = 0u;
        for (unsigned int each = 0u; (length == 0u) && (each < events->rules->records_count); each += 1u)
        {
            found = &events->rules->records[each];
            if (!EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = found->name, .other = name, .cap = REDDO2D_RULE_BYTES))
            {
                continue;
            }
            EMBED_CALL(memor.set, MemoriaCfg, .dst = &values, .val = 0, .bytes = EMBED_SIZEOF(values));
            length = form_matched(events, found, found->pattern, past(text, at), 1, &values);
            // a question is one record, up to its end
            length = (whole && (length != text.length)) ? 0u : length;
        }
        if (length == 0u)
        {
            return REDDO2D_UNKNOWN;
        }
        for (unsigned int each = 0u; each < RPG_GROUPS; each += 1u)
        {
            events->group[each] = values.given[each] ? word_of(values.text[each]) : (StatementWord){"", 0u};
        }
        rpg_rule_put(events, found, out);
        // a call is one line in the format
        events->lines += 1u;
        at += length;
    }
    return mmgr_line_ok(out) ? REDDO2D_READ : REDDO2D_TOO_LARGE;
}

// What the walk over the lines of a script knows. That is the count of the open brackets, the quote that is open, and 1
// inside of a comment of more lines. Then comes the last byte that is no blank and no comment
typedef struct
{
    unsigned int depth;
    char quote;
    int comment;
    char last;
} JsWalk;

// the line `line` of a script taken by the walk `walk`
static void line_walked(JsWalk *walk, StatementWord line)
{
    unsigned int at = 0u;
    while (at < line.length)
    {
        const StatementWord rest = past(line, at);
        const unsigned int entity = begins(rest, JS_QUOTE);
        const char byte = (entity != 0u) ? '"' : line.text[at];
        const int blank = (byte == ' ') || (byte == '\t') || (byte == '\r');
        unsigned int bytes = (entity != 0u) ? entity : 1u;
        if (walk->comment)
        {
            walk->comment = begins(rest, "*/") == 0u;
            bytes = walk->comment ? bytes : 2u;
        }
        else if (walk->quote != '\0')
        {
            walk->quote = (byte == walk->quote) ? '\0' : walk->quote;
            bytes = (byte == '\\') ? 2u : bytes;
        }
        else if (begins(rest, "//") != 0u)
        {
            return;
        }
        else if (begins(rest, "/*") != 0u)
        {
            walk->comment = 1;
            bytes = 2u;
        }
        else
        {
            const int opens = (byte == '(') || (byte == '[') || (byte == '{');
            const int closes = (byte == ')') || (byte == ']') || (byte == '}');
            walk->depth += opens ? 1u : 0u;
            walk->depth -= (closes && (walk->depth != 0u)) ? 1u : 0u;
            walk->quote = ((byte == '"') || (byte == '\'') || (byte == '`')) ? byte : '\0';
            walk->last = blank ? walk->last : byte;
        }
        at += bytes;
    }
}

// The lines of `part` of a script as statements of a `.supp` onto `supp`, each with the number of its line in the
// format
static void part_quoted(RpgEvents *events, StatementWord part, VerbaLinea *supp)
{
    StatementWord rest = part;
    for (;;)
    {
        // the span lies inside the part
        const unsigned int length = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = rest.text,
                                                             .cap = rest.length, .other = "\n");
        events->lines += 1u;
        mmgr_line_put(supp, JS_STATEMENT " ");
        mmgr_line_decimal(supp, events->lines, 1u);
        mmgr_line_put(supp, " \"");
        (void)mmgr_line_put_n(supp, rest.text, length);
        mmgr_line_put(supp, "\"\n");
        if (length == rest.length)
        {
            return;
        }
        rest = past(rest, length + 1u);
    }
}

// whether `part` has the word `word`, a few bytes of the code
static int part_has(StatementWord part, const char *word)
{
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = word, .cap = JS_VALUE_BYTES);
    return EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = part.text, .cap = part.length, .other = word,
                      .other_len = length, .other_cap = length + 1u) != 0;
}

// The calls of `part` as lines of a game onto `out`: 1, or 0 with nothing on `out` for a part with more than calls
static int part_called(RpgEvents *events, StatementWord part, VerbaLinea *out)
{
    JsScript script;
    PlatformText lines;
    if (!script_collapsed(part, events->args->owner, &script))
    {
        events->answer = REDDO2D_NO_CELL;
        return 0;
    }
    platform_text_begun(&lines, REDDO2D_FILE_BYTES, platform_owner_place(events->args->owner), PLATFORM_TIER_MOVABLE);
    const unsigned int before = events->lines;
    const int called = script_there(events, "script", 0, &script, &lines.line) == REDDO2D_READ;
    events->lines = called ? events->lines : before;
    const char *const bytes = (called && (script.length != 0u)) ? platform_text_bytes(&lines) : EMBED_NULL;
    if (bytes != EMBED_NULL)
    {
        (void)mmgr_line_put_n(out, bytes, platform_text_size(&lines));
    }
    platform_text_ended(&lines);
    g_platform_guard->buf_release(script.codes, events->args->owner);
    return called;
}

// The script `script` as lines of a game onto `out`. Each call that stands for itself is an action, and each other
// statement goes onto `supp`. A call inside of a block stays with its block, as the game must not run it alone. So does
// each call after a statement that can end the script
static void script_parted(RpgEvents *events, StatementWord script, VerbaLinea *out, VerbaLinea *supp)
{
    StatementWord rest = script;
    int ends = 0;
    while (rest.length != 0u)
    {
        JsWalk walk = {0u, '\0', 0, '\0'};
        unsigned int length = 0u;
        int called = 0;
        int done = 0;
        while (!done && !called)
        {
            const StatementWord next = past(rest, length);
            const unsigned int line = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = next.text,
                                                               .cap = next.length, .other = "\n");
            line_walked(&walk, (StatementWord){next.text, line});
            length += line;
            const int open = (walk.depth != 0u) || (walk.quote != '\0') || walk.comment;
            called = !ends && !open && part_called(events, (StatementWord){rest.text, length}, out);
            // a statement goes on after a line with no end of its own, as an `if` with its call on the next line
            const int whole = !open && ((walk.last == ';') || (walk.last == '}') || (walk.last == '\0'));
            done = whole || (length == rest.length);
            length += (!done && !called) ? 1u : 0u;
        }
        const StatementWord part = {rest.text, length};
        if (!called)
        {
            part_quoted(events, part, supp);
            ends = ends || part_has(part, "return") || part_has(part, "throw");
        }
        rest = past(rest, length + 1u);
    }
}

// The ruleset into `rules`, and the place of a walk over it into `events`. The answer is REDDO2D_READ, or a refusal
// that leaves no cell
static unsigned int js_begun(const Reddo2dRpgmakerJsCfg *args, Reddo2dRpgmakerEventCfg *place, Reddo2dRules *rules,
                             RpgEvents *events, void **cell)
{
    unsigned int line = 0u;
    *place = (Reddo2dRpgmakerEventCfg){.map = args->map, .side = args->side, .used = args->used, .owner = args->owner};
    const unsigned int answer = EMBED_CALL(reddo2d_rules.bundled, Reddo2dRulesCfg, .name = "rpgmaker_plugin_js",
                                           .rules = rules, .owner = args->owner, .cell_out = cell, .line_out = &line);
    EMBED_CALL(memor.set, MemoriaCfg, .dst = events, .val = 0, .bytes = EMBED_SIZEOF(*events));
    events->args = place;
    events->rules = rules;
    events->params = REDDO2D_NONE;
    events->grouped = 1;
    // an event of a script has a number of its own, and the event 1 stands for the one that holds the script
    events->event = 1u;
    events->answer = REDDO2D_READ;
    return answer;
}

static unsigned int js_there(const Reddo2dRpgmakerJsCfg *args)
{
    Reddo2dRpgmakerEventCfg place;
    Reddo2dRules rules;
    RpgEvents events;
    void *cell = EMBED_NULL;
    unsigned int answer = js_begun(args, &place, &rules, &events, &cell);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    const int asks = args->asks != 0u;
    const char *const name = asks ? "ask" : "script";
    const StatementWord given = {args->text, args->length};
    JsScript script;
    PlatformText lines;
    PlatformText said;
    PlatformText again;
    answer = script_collapsed(given, args->owner, &script) ? REDDO2D_READ : REDDO2D_NO_CELL;
    platform_text_begun(&lines, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    platform_text_begun(&said, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    platform_text_begun(&again, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    // a statement of a `.supp` has no quote inside it, and a text of reddo has an entity for each
    const int plain =
        EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = args->text, .cap = args->length, .byte = '"') == EMBED_NULL;
    if (answer == REDDO2D_READ)
    {
        if (args->quoted != 0u)
        {
            part_quoted(&events, given, &said.line);
        }
        else if (asks)
        {
            answer = script_there(&events, name, 1, &script, &lines.line);
        }
        else
        {
            script_parted(&events, given, &lines.line, &said.line);
        }
        answer = plain ? answer : REDDO2D_UNKNOWN;
    }
    const char *const made = (answer == REDDO2D_READ) ? platform_text_bytes(&lines) : EMBED_NULL;
    const char *const quotes = (answer == REDDO2D_READ) ? platform_text_bytes(&said) : EMBED_NULL;
    // each text is below REDDO2D_FILE_BYTES
    const StatementWord game = {(made != EMBED_NULL) ? made : "",
                                (made != EMBED_NULL) ? (unsigned int)platform_text_size(&lines) : 0u};
    const unsigned int quoted = (quotes != EMBED_NULL) ? (unsigned int)platform_text_size(&said) : 0u;
    answer = (answer == REDDO2D_READ) ? lines_back(&events, name, asks, game, quotes, quoted, &again.line) : answer;
    const char *const back = (answer == REDDO2D_READ) ? platform_text_bytes(&again) : EMBED_NULL;
    JsScript formed = {EMBED_NULL, 0u, EMBED_NULL, 0u};
    // the script is below REDDO2D_FILE_BYTES
    const StatementWord whole = {(back != EMBED_NULL) ? back : "",
                                 (back != EMBED_NULL) ? (unsigned int)platform_text_size(&again) : 0u};
    const int room = (answer == REDDO2D_READ) && script_collapsed(whole, args->owner, &formed);
    answer = ((answer == REDDO2D_READ) && !room) ? REDDO2D_NO_CELL : answer;
    const int same =
        room && (formed.length == script.length) &&
        (EMBED_CALL(memor.cmp, MemoriaCfg, .src = formed.text, .other = script.text, .bytes = script.length) == 0);
    // a number with another form, as `05`, does not come back from the lines
    answer = ((answer == REDDO2D_READ) && !same) ? REDDO2D_UNKNOWN : answer;
    answer = (answer == REDDO2D_READ) ? events.answer : answer;
    if (answer == REDDO2D_READ)
    {
        (void)mmgr_line_put_n(&args->text_out->line, game.text, game.length);
        (void)mmgr_line_put_n(&args->supp_out->line, (quotes != EMBED_NULL) ? quotes : "", quoted);
        codes_put(&script, &formed, &args->supp_out->line);
    }
    g_platform_guard->buf_release(formed.codes, args->owner);
    platform_text_ended(&again);
    platform_text_ended(&said);
    platform_text_ended(&lines);
    g_platform_guard->buf_release(script.codes, args->owner);
    g_platform_guard->buf_release(cell, args->owner);
    return answer;
}

unsigned int reddo2d_rpgmaker_js_there(const Reddo2dRpgmakerJsCfg *args)
{
    const unsigned int answer = js_there(args);
    if ((answer != REDDO2D_UNKNOWN) || (args->quoted != 0u))
    {
        return answer;
    }
    // a value with a form of its own, as `05`, and a question with no record come back from a statement alone
    Reddo2dRpgmakerJsCfg whole = *args;
    whole.quoted = 1u;
    return js_there(&whole);
}

unsigned int reddo2d_rpgmaker_js_back(const Reddo2dRpgmakerJsCfg *args)
{
    Reddo2dRpgmakerEventCfg place;
    Reddo2dRules rules;
    RpgEvents events;
    void *cell = EMBED_NULL;
    unsigned int answer = js_begun(args, &place, &rules, &events, &cell);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    PlatformText plain;
    platform_text_begun(&plain, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    answer = lines_back(&events, (args->asks != 0u) ? "ask" : "script", args->asks != 0u,
                        (StatementWord){args->text, args->length}, args->supp, args->supp_length, &plain.line);
    const char *const bytes = (answer == REDDO2D_READ) ? platform_text_bytes(&plain) : EMBED_NULL;
    // the script is below REDDO2D_FILE_BYTES
    const StatementWord script = {(bytes != EMBED_NULL) ? bytes : "",
                                  (bytes != EMBED_NULL) ? (unsigned int)platform_text_size(&plain) : 0u};
    JsScript formed = {EMBED_NULL, 0u, EMBED_NULL, 0u};
    const int room = (answer == REDDO2D_READ) && script_collapsed(script, args->owner, &formed);
    answer = ((answer == REDDO2D_READ) && !room) ? REDDO2D_NO_CELL : answer;
    answer =
        (answer == REDDO2D_READ) ? codes_back(&formed, args->supp, args->supp_length, &args->text_out->line) : answer;
    g_platform_guard->buf_release(formed.codes, args->owner);
    platform_text_ended(&plain);
    g_platform_guard->buf_release(cell, args->owner);
    return answer;
}

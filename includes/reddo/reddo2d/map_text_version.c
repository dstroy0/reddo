// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_text_version.c: a map text in the words of one version of its program (map_text.h). The ruleset of the program
// gives the key of each word, and the ruleset of the version gives the word for that key.
//
// A key with a row in the version is a 1:1 map. A word of a table goes over by its code. A key with no row stays out,
// and a note tells so where its value is not the default. A block `begin` of a record is a template for a thing that
// the version does not have. Each line of it takes the things inside that one, and it gives them keys of their own.
//
// The colors of a wang set have one record in one version, and two in another. Then the numbers of a wang id change
// with them. This file knows those by the codes of the words in the ruleset of the program
#include "json_text_internal.h"
#include "map_text_internal.h"
#include "map_words.h"
#include "memoria_operor/memoria_operor.h"
#include "text/messages/messages.h"

// the pairs of a line of a template, and the words of that line
#define VERSION_PAIRS 4u
#define VERSION_LINE_WORDS (1u + (2u * VERSION_PAIRS))
// the digits of a number of a thing at most, with a 0 after them
#define VERSION_NUMBER 11u
// The places of a wang id, and the colors of one kind that it can name. The even places are the edges. An early id has
// four bits for each place
#define VERSION_WANG_PLACES 8u
#define VERSION_WANG_COLORS 256u
#define VERSION_NIBBLE 15u
// The words of the first table of the ruleset of the program. The codes of the types of a wang set are in its table of
// types
#define VERSION_WANGSET 1u
#define VERSION_WANGCOLOR 2u
#define VERSION_WANGID 3u
#define VERSION_TYPE 4u
#define VERSION_WORDS 5u
#define VERSION_CORNER 9u
#define VERSION_EDGE 10u
#define VERSION_MIXED 11u

// What a line of a template gives the statement that it takes: a word of its own, and the values of keys. `cell` has
// the bytes of the values, EMBED_NULL for none
typedef struct
{
    StatementWord name;
    StatementWord keys[VERSION_PAIRS];
    StatementWord values[VERSION_PAIRS];
    char *cell;
    unsigned int count;
} VersionGiven;

// The colors of the wang set that the text is in. `split` is 1 for a set with the two records, and `index` has the
// place of each of its edges and of its corners among all the colors. `type` is the code of its type, and `put` is 1
// after the colors went out
typedef struct
{
    int split;
    unsigned int type;
    int put;
    unsigned int counts[2];
    unsigned int index[2][VERSION_WANG_COLORS];
} VersionWang;

// A statement of the text: its line, its words, its place inside the others, and the place of its `end`. `next` is the
// place after it all. `record` is its record in the ruleset of the program. `less` counts the blanks at its start that
// stay out, as a template puts a thing of a body beside that body
typedef struct
{
    StatementLine line;
    StatementWord *words;
    unsigned int count;
    unsigned int depth;
    unsigned int less;
    int body;
    unsigned int end;
    unsigned int next;
    const Reddo2dRuleRecord *record;
} VersionStatement;

// What a frame puts. A range has the statements of a body. A template has the things in a body by its own lines. The last
// one has the colors of a wang set
#define VERSION_RANGE 0u
#define VERSION_TEMPLATE 1u
#define VERSION_COLORS 2u
// An open body. It holds `outer`, the statement of the body, and the statements from `at` up to `end`, which are at the
// depth `depth`. `first` is the place of the first one, and `used` counts the words of the statements outside of it.
//
// A range has the record `to` of the version for the body, EMBED_NULL for the whole text. `from`, `head` and `opened`
// are the sizes of the text before its element, after it, and after the mark of its body.
//
// A template has the rule of its line in `rule`, and the count of the things of that line in `number`. `given` is what
// the line gives the last one. The colors have their pass in `rule`
typedef struct
{
    unsigned int kind;
    VersionStatement outer;
    unsigned int first;
    unsigned int at;
    unsigned int end;
    unsigned int depth;
    unsigned int used;
    const Reddo2dRuleRecord *to;
    unsigned long long from;
    unsigned long long head;
    unsigned long long opened;
    unsigned int rule;
    unsigned int number;
    VersionGiven given;
} VersionFrame;

// A text on its way to a version. `from` is the ruleset of the program and `to` that of the version. `words` has room
// for the words of a statement at each depth, and the first `used` of them are those of open statements. `frames` has
// the `open` bodies. The two cells have the sizes `words_room` and `frames_room`, which the text gives
typedef struct
{
    const Reddo2dMapTextCfg *args;
    const Reddo2dRules *from;
    const Reddo2dRules *to;
    PlatformText *out;
    StatementWord *words;
    unsigned long long words_room;
    unsigned int used;
    VersionFrame *frames;
    unsigned long long frames_room;
    unsigned int open;
    VersionWang wang;
    unsigned int refused_at;
} MapTextVersion;

unsigned int map_text_version_name(const char *name, const char *version, char *out)
{
    VerbaLinea line = mmgr_line_over(out, REDDO2D_RULE_BYTES);
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = version, .cap = REDDO2D_RULE_BYTES);
    const embed_word major =
        EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = version, .cap = length, .other = "0123456789");
    const embed_word minor = (major < length) ? (length - major - 1u) : 0u;
    const int dotted = (major != 0u) && (minor != 0u) && (version[major] == '.') &&
                       (EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = version + major + 1u, .cap = minor,
                                   .other = "0123456789") == minor);
    mmgr_line_put(&line, name);
    (void)mmgr_line_put_n(&line, version, dotted ? major : 0u);
    mmgr_line_ch(&line, '_');
    (void)mmgr_line_put_n(&line, version + major + 1u, dotted ? minor : 0u);
    return (dotted && (mmgr_line_finish(&line) != 0u)) ? REDDO2D_READ : REDDO2D_NAME_UNKNOWN;
}

// the word `code` of the first table of the ruleset of the program
static StatementWord version_word(const MapTextVersion *version, unsigned int code)
{
    return statement_word_of(version->from->words[0].words[code]);
}

static int version_same(StatementWord one, StatementWord other)
{
    return (one.length == other.length) &&
           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = one.text, .other = other.text, .bytes = one.length) == 0);
}

// The note `text` on the word `word` at the line of the byte `at`, with the name of the version
static void version_noted(const MapTextVersion *version, unsigned int at, const char *text, StatementWord word)
{
    if (version->args->notes_out == EMBED_NULL)
    {
        return;
    }
    VerbaLinea *const notes = &version->args->notes_out->line;
    const Reddo2dXml whole = {.text = version->args->text, .length = version->args->length};
    const StatementWord number = statement_word_of(version->to->version);
    mmgr_line_decimal(notes, EMBED_CALL(reddo2d_xml.line, Reddo2dXmlCfg, .xml_read = &whole, .at = at), 1u);
    mmgr_line_put(notes, ": ");
    command_line_message_put(&(MessageCfg){.id = text,
                                           .out = notes,
                                           .names = (const char *const[]){"name", "version"},
                                           .values = (const char *const[]){word.text, number.text},
                                           .sizes = (const unsigned long long[]){word.length, number.length},
                                           .count = 2u});
    mmgr_line_ch(notes, '\n');
}

// the table of the types of a property and of a wang set in the ruleset of the program
static const StatementWords *version_types(const MapTextVersion *version)
{
    const Reddo2dRule *const row =
        map_text_row(version->from, map_text_record(version->from, version_word(version, VERSION_WANGSET), 0),
                     version_word(version, VERSION_TYPE), 0);
    return &version->from->words[row->table];
}

// The place of the line of the `end` of the body that begins at `at`, and the length of the text for none
static unsigned int version_body_end(const Reddo2dMapTextCfg *args, unsigned int at)
{
    unsigned int depth = 1u;
    while (at < args->length)
    {
        const StatementLine line = statement_line(args->text, args->length, at);
        depth += map_text_opens(line) ? 1u : 0u;
        depth -= statement_begins(line, map_word_at(MAP_WORD_END)) ? 1u : 0u;
        if (depth == 0u)
        {
            return line.at;
        }
        at = line.next;
    }
    return args->length;
}

// the count of the blanks before the statement of `line`
static unsigned int version_blanks(const MapTextVersion *version, StatementLine line)
{
    // the line lies inside the text
    return (unsigned int)(line.text - (version->args->text + line.at));
}

// The line `line` of the text as it is, with `less` fewer blanks at its start
static void version_line_put(const MapTextVersion *version, StatementLine line, unsigned int less)
{
    const unsigned int blanks = version_blanks(version, line);
    const unsigned int from = line.at + ((less < blanks) ? less : blanks);
    const unsigned int next = (line.next < version->args->length) ? line.next : version->args->length;
    (void)mmgr_line_put_n(&version->out->line, version->args->text + from, next - from);
}

// The statement of the line `line` at the depth `depth` into `out`. The answer is REDDO2D_READ, or a refusal
static unsigned int version_statement_read(MapTextVersion *version, StatementLine line, unsigned int depth,
                                           VersionStatement *out)
{
    version->refused_at = line.at;
    *out = (VersionStatement){.line = line, .words = version->words + version->used, .depth = depth, .next = line.next};
    const unsigned int answer = statement_words_put(line.text, line.length, EMBED_NULL, 0u, &out->count);
    // a line of a template can give the statement a few more words
    const unsigned long long room = (unsigned long long)version->used + out->count + (2ULL * VERSION_PAIRS);
    if (room > version->words_room)
    {
        return REDDO2D_TABLE_FULL;
    }
    (void)statement_words_put(line.text, line.length, out->words, out->count, &out->count);
    version->used = (unsigned int)room;
    if ((answer != REDDO2D_READ) || (out->count == 0u))
    {
        return answer;
    }
    out->body = map_text_opens(line);
    out->count -= out->body ? 1u : 0u;
    if (out->body)
    {
        out->end = version_body_end(version->args, line.next);
        out->next = statement_line(version->args->text, version->args->length, out->end).next;
    }
    out->record = map_text_record(version->from, out->words[0], 0);
    return ((out->count % 2u) == 0u) ? REDDO2D_WORD_COUNT : REDDO2D_READ;
}

// the word of the statement `statement` that the versions share: two records can be the parts of one
static StatementWord version_shared(const VersionStatement *statement)
{
    const char *const type = statement->record->type;
    return statement_word_of((type[0] != '\0') ? type : statement->record->name);
}

// The key that the versions share for the word `word` of the record of `statement`. An attribute can be the same thing
// as another one. The row of the word goes into `row`, and the answer is the word itself where the record has none
static StatementWord version_key(const MapTextVersion *version, const VersionStatement *statement, StatementWord word,
                                 const Reddo2dRule **row)
{
    *row = map_text_row(version->from, statement->record, word, 0);
    const Reddo2dRule *const same =
        ((*row != EMBED_NULL) && ((*row)->from[0] != '\0'))
            ? map_text_row(version->from, statement->record, statement_word_of((*row)->from), 1)
            : EMBED_NULL;
    return (*row == EMBED_NULL) ? word : statement_word_of((same != EMBED_NULL) ? same->key : (*row)->key);
}

// The value of the key `key` of the statement, by the key that the versions share. It is empty for none
static StatementWord version_value(const MapTextVersion *version, const VersionStatement *statement, StatementWord key)
{
    StatementWord value = {"", 0u};
    for (unsigned int at = 1u; (value.length == 0u) && ((at + 1u) < statement->count); at += 2u)
    {
        const Reddo2dRule *row = EMBED_NULL;
        value = version_same(version_key(version, statement, statement->words[at], &row), key)
                    ? statement->words[at + 1u]
                    : value;
    }
    return value;
}

// The record of the version for the word `name`, and for its part `part` where that is a word. EMBED_NULL is none
static const Reddo2dRuleRecord *version_record(const MapTextVersion *version, StatementWord name, const char *part)
{
    const Reddo2dRuleRecord *found = EMBED_NULL;
    for (unsigned int at = 0u; (found == EMBED_NULL) && (at < version->to->records_count); at += 1u)
    {
        const Reddo2dRuleRecord *const record = &version->to->records[at];
        const int table =
            (record->rules != 0u) && (version->to->rules[record->first_rule].statement == REDDO2D_RULE_CODE);
        const int parted = (record->other[0] == '\0') || statement_word_is(statement_word_of(part), record->other);
        found = (!table && parted && statement_word_is(name, record->name)) ? record : found;
    }
    return found;
}

// whether `value` is the value that the program takes where the row `row` is away
static int version_default(const Reddo2dRule *row, StatementWord value)
{
    double number = 0.0;
    const int read =
        (statement_number(value, &number) == REDDO2D_READ) || (statement_truth(value, &number) == REDDO2D_READ);
    return (value.length == 0u) ||
           ((row->defaulted != 0u) && (statement_word_is(value, row->fallback_word) ||
                                       (read && (row->kind <= REDDO2D_RULE_TRUTH) && (number == row->fallback))));
}

// one pair of a key and its value onto the text
static void version_pair_put(const MapTextVersion *version, const char *key, StatementWord value)
{
    VerbaLinea *const out = &version->out->line;
    mmgr_line_ch(out, ' ');
    mmgr_line_put(out, key);
    map_value_put(out, value);
}

// The places of the wang id `value` into `places`: numbers with commas, or an early id with four bits for each. An id
// of a set with two records has the places among all its colors where `joined` is 1
static void version_wang_read(const MapTextVersion *version, StatementWord value, int joined, unsigned int *places)
{
    const VersionWang *const wang = &version->wang;
    const int listed =
        EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = value.text, .cap = value.length, .byte = ',') != EMBED_NULL;
    char hex[REDDO2D_RULE_BYTES] = "0";
    unsigned int at = 0u;
    if (!listed && (value.length < EMBED_SIZEOF(hex)))
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = hex, .src = value.text, .bytes = value.length);
        hex[value.length] = '\0';
    }
    // 8 places of four bits are 32 bits
    const embed_u32 bits = (embed_u32)EMBED_CALL(cellul.to_ulong_in, TransfiguroCfg, .src = hex, .base = 16u);
    for (unsigned int place = 0u; place < VERSION_WANG_PLACES; place += 1u)
    {
        const StatementWord number = listed ? json_number_next(value, &at) : (StatementWord){"", 0u};
        unsigned int color = listed ? 0u : (unsigned int)((bits >> (4u * place)) & VERSION_NIBBLE);
        if (number.length != 0u)
        {
            (void)map_whole(number, 255.0, &color);
        }
        // an edge is at an even place
        const int known = joined && wang->split && (color != 0u) && (color <= wang->counts[place % 2u]);
        places[place] = known ? wang->index[place % 2u][color - 1u] : color;
    }
}

// The wang id `value` in the form of the row `row` of the version as the value of its key. An early id has no place for
// a color past 15, and a note tells so
static void version_wang_put(const MapTextVersion *version, const VersionStatement *statement, const Reddo2dRule *row,
                             StatementWord value)
{
    unsigned int places[VERSION_WANG_PLACES];
    char bytes[REDDO2D_RULE_BYTES];
    VerbaLinea line = mmgr_line_over(bytes, EMBED_SIZEOF(bytes));
    const int early = row->kind == REDDO2D_RULE_NIBBLES;
    version_wang_read(version, value, !early, places);
    embed_u32 bits = 0u;
    int past = 0;
    for (unsigned int place = 0u; place < VERSION_WANG_PLACES; place += 1u)
    {
        past = past || (places[place] > VERSION_NIBBLE);
        bits |= (places[place] <= VERSION_NIBBLE) ? ((embed_u32)places[place] << (4u * place)) : 0u;
        if (!early)
        {
            mmgr_line_put(&line, (place != 0u) ? "," : "");
            mmgr_line_decimal(&line, places[place], 1u);
        }
    }
    if (early)
    {
        mmgr_line_put(&line, "0x");
        mmgr_line_hex(&line, bits, 1u);
    }
    (void)mmgr_line_finish(&line);
    if (early && past)
    {
        version_noted(version, statement->line.at, "reddo2d.note.version-value", value);
    }
    version_pair_put(version, row->member, statement_word_of(bytes));
}

// The value `value` of the row `from` in the word of the row `to`, by the code of the two. A word that stands for
// another one gives a note
static StatementWord version_worded(const MapTextVersion *version, const VersionStatement *statement,
                                    const Reddo2dRule *from, const Reddo2dRule *to, StatementWord value)
{
    unsigned int code = 0u;
    if ((from == EMBED_NULL) || (from->type != STATEMENT_WORD) || (to->type != STATEMENT_WORD) ||
        (statement_code(value, &version->from->words[from->table], &code) != REDDO2D_READ) ||
        (code >= version->to->words[to->table].count))
    {
        return value;
    }
    const StatementWord word = statement_word_of(version->to->words[to->table].words[code]);
    if (!version_same(word, value))
    {
        version_noted(version, statement->line.at, "reddo2d.note.version-value", value);
    }
    return word;
}

// The pair at the word `at` of the statement by the record `to` of the version. The answer is REDDO2D_READ, or
// REDDO2D_UNKNOWN for a value that the version cannot hold
static unsigned int version_key_put(const MapTextVersion *version, const VersionStatement *statement,
                                    const Reddo2dRuleRecord *to, unsigned int at)
{
    const Reddo2dRule *from = EMBED_NULL;
    const Reddo2dRule *other = EMBED_NULL;
    const StatementWord value = statement->words[at + 1u];
    const StatementWord key = version_key(version, statement, statement->words[at], &from);
    if (from == EMBED_NULL)
    {
        // no version has this word, and the map keeps it
        mmgr_line_ch(&version->out->line, ' ');
        (void)mmgr_line_put_n(&version->out->line, key.text, key.length);
        map_value_put(&version->out->line, value);
        return REDDO2D_READ;
    }
    int twice = 0;
    for (unsigned int each = 1u; each < at; each += 2u)
    {
        twice = twice || version_same(version_key(version, statement, statement->words[each], &other), key);
    }
    const Reddo2dRule *const row = map_text_row(version->to, to, key, 0);
    const int held = (row != EMBED_NULL) && (row->statement == REDDO2D_RULE_ROW);
    if (twice || !held)
    {
        // the two records of the colors tell the type of a wang set
        const int parted = version_same(version_shared(statement), version_word(version, VERSION_WANGSET)) &&
                           version_same(key, version_word(version, VERSION_TYPE));
        const int plain = parted || version_default(from, value);
        const int refused = !twice && (row != EMBED_NULL) && !plain;
        if (!plain)
        {
            version_noted(version, statement->line.at,
                          refused ? "reddo2d.note.version-refused" : "reddo2d.note.version-lost", statement->words[at]);
        }
        return refused ? REDDO2D_UNKNOWN : REDDO2D_READ;
    }
    if (version_same(key, version_word(version, VERSION_WANGID)))
    {
        version_wang_put(version, statement, row, value);
        return REDDO2D_READ;
    }
    version_pair_put(version, row->member,
                     (row->given != 0u) ? statement_word_of(row->fallback_word)
                                        : version_worded(version, statement, from, row, value));
    return REDDO2D_READ;
}

// The text `text` of a line of a template, with its holes filled, into `line`. `{name}` is the key `name` of `outer`,
// `{/name}` is that of `inner`, and `{/}` is the number `number` of `inner`
static void version_holes_put(const MapTextVersion *version, const VersionStatement *outer,
                              const VersionStatement *inner, unsigned int number, StatementWord text, VerbaLinea *line)
{
    unsigned int at = 0u;
    while (at < text.length)
    {
        // each span lies inside the text
        const unsigned int plain = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text.text + at,
                                                            .cap = text.length - at, .other = "{");
        (void)mmgr_line_put_n(line, text.text + at, plain);
        at += plain + 1u;
        if (at >= text.length)
        {
            return;
        }
        const unsigned int length = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text.text + at,
                                                             .cap = text.length - at, .other = "}");
        const int inside = text.text[at] == '/';
        const StatementWord key = {text.text + at + (inside ? 1u : 0u), length - (inside ? 1u : 0u)};
        const StatementWord value = version_value(version, inside ? inner : outer, key);
        if (key.length == 0u)
        {
            mmgr_line_decimal(line, number, 1u);
        }
        (void)mmgr_line_put_n(line, value.text, value.length);
        at += length + 1u;
    }
}

// The template of the record `to` for the statement: a `begin` whose keys have its values. The answer is 1 with the
// place of that rule into `place`, or 0 for none
static int version_template(const MapTextVersion *version, const VersionStatement *statement,
                            const Reddo2dRuleRecord *to, unsigned int *place)
{
    for (unsigned int at = to->first_rule; at < (to->first_rule + to->rules); at += 1u)
    {
        const Reddo2dRule *const rule = &version->to->rules[at];
        if (rule->statement != REDDO2D_RULE_BEGIN)
        {
            continue;
        }
        const StatementLine line = {.text = rule->body.text, .length = rule->body.length};
        const StatementWord key = statement_line_word(line);
        // the value comes after the key and one blank
        const StatementWord value = {key.text + key.length + 1u, rule->body.length - key.length - 1u};
        if (version_same(version_value(version, statement, key), value))
        {
            *place = at;
            return 1;
        }
    }
    return 0;
}

// A new frame of the kind `kind` for the body of `outer`, or EMBED_NULL with no room. The text gave the room, with two
// frames for each body at most
static VersionFrame *version_frame_opened(MapTextVersion *version, unsigned int kind, const VersionStatement *outer)
{
    if (version->open >= version->frames_room)
    {
        return EMBED_NULL;
    }
    VersionFrame *const frame = &version->frames[version->open];
    EMBED_CALL(memor.set, MemoriaCfg, .dst = frame, .val = 0, .bytes = EMBED_SIZEOF(*frame));
    frame->kind = kind;
    frame->outer = *outer;
    frame->first = outer->line.next;
    frame->at = frame->first;
    frame->end = outer->end;
    frame->depth = outer->depth + 1u;
    frame->used = version->used;
    version->open += 1u;
    return frame;
}

// the values that a line of a template gave go back to their tier
static void version_given_ended(const MapTextVersion *version, VersionGiven *given)
{
    if (given->cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(given->cell, version->args->owner);
        given->cell = EMBED_NULL;
    }
}

// The statement by the template at the rule `place` of the version. The answer is REDDO2D_READ, or a refusal
static unsigned int version_template_put(MapTextVersion *version, const VersionStatement *statement, unsigned int place)
{
    version_noted(version, statement->line.at, "reddo2d.note.version-template",
                  version_value(version, statement,
                                statement_line_word((StatementLine){.text = version->to->rules[place].body.text,
                                                                    .length = version->to->rules[place].body.length})));
    if (!statement->body)
    {
        return REDDO2D_READ;
    }
    VersionFrame *const frame = version_frame_opened(version, VERSION_TEMPLATE, statement);
    if (frame == EMBED_NULL)
    {
        return REDDO2D_TABLE_FULL;
    }
    frame->rule = place + 1u;
    return REDDO2D_READ;
}

// The colors of the wang set `set`: their counts, and the place of each among them all
static void version_wang_counted(MapTextVersion *version, const VersionStatement *set)
{
    VersionWang *const wang = &version->wang;
    unsigned int all = 0u;
    unsigned int at = set->line.next;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = wang, .val = 0, .bytes = EMBED_SIZEOF(*wang));
    while (set->body && (at < set->end))
    {
        const StatementLine line = statement_line(version->args->text, version->args->length, at);
        const Reddo2dRuleRecord *const record = map_text_record(version->from, statement_line_word(line), 0);
        at = map_text_opens(line) ? statement_line(version->args->text, version->args->length,
                                                   version_body_end(version->args, line.next))
                                        .next
                                  : line.next;
        if ((record == EMBED_NULL) || !statement_word_is(version_word(version, VERSION_WANGCOLOR), record->type))
        {
            continue;
        }
        const StatementWords *const types = version_types(version);
        const unsigned int corner = statement_word_is(statement_word_of(record->other), types->words[VERSION_CORNER]);
        all += 1u;
        wang->split = 1;
        if (wang->counts[corner] < VERSION_WANG_COLORS)
        {
            wang->index[corner][wang->counts[corner]] = all;
            wang->counts[corner] += 1u;
        }
    }
    const StatementWord type = version_value(version, set, version_word(version, VERSION_TYPE));
    const unsigned int own = (wang->counts[1] == 0u) ? VERSION_EDGE : VERSION_CORNER;
    wang->type = (wang->split && ((wang->counts[0] == 0u) || (wang->counts[1] == 0u))) ? own : VERSION_MIXED;
    if (type.length != 0u)
    {
        (void)statement_code(type, version_types(version), &wang->type);
    }
}

// The element of the statement by the record `to` of the version, with its keys. The answer is REDDO2D_READ, or a
// refusal
static unsigned int version_element_put(const MapTextVersion *version, const VersionStatement *statement,
                                        const Reddo2dRuleRecord *to)
{
    const StatementWord name = version_shared(statement);
    unsigned int answer = REDDO2D_READ;
    const unsigned int blanks = version_blanks(version, statement->line);
    const unsigned int less = (statement->less < blanks) ? statement->less : blanks;
    (void)mmgr_line_put_n(&version->out->line, version->args->text + statement->line.at, blanks - less);
    mmgr_line_put(&version->out->line, to->at);
    for (unsigned int at = to->first_rule; (statement->depth == 0u) && (at < (to->first_rule + to->rules)); at += 1u)
    {
        // a root has each value that the writer of the version always gives
        const Reddo2dRule *const row = &version->to->rules[at];
        if ((row->given != 0u) && (version_value(version, statement, statement_word_of(row->key)).length == 0u))
        {
            version_pair_put(version, row->member, statement_word_of(row->fallback_word));
        }
    }
    for (unsigned int at = 1u; (answer == REDDO2D_READ) && ((at + 1u) < statement->count); at += 2u)
    {
        answer = version_key_put(version, statement, to, at);
    }
    const Reddo2dRule *const type = version_same(name, version_word(version, VERSION_WANGSET))
                                        ? map_text_row(version->to, to, version_word(version, VERSION_TYPE), 0)
                                        : EMBED_NULL;
    if ((type != EMBED_NULL) && (version_value(version, statement, version_word(version, VERSION_TYPE)).length == 0u))
    {
        version_pair_put(version, type->member,
                         statement_word_of(version->to->words[type->table].words[version->wang.type]));
    }
    return answer;
}

// The statement by the record `to` of the version, up to its body. The body gets a frame of its own. The answer is
// REDDO2D_READ, or a refusal
static unsigned int version_record_put(MapTextVersion *version, const VersionStatement *statement,
                                       const Reddo2dRuleRecord *to)
{
    const unsigned long long from = platform_text_size(version->out);
    const unsigned int answer = version_element_put(version, statement, to);
    if ((answer != REDDO2D_READ) || !statement->body)
    {
        mmgr_line_ch(&version->out->line, '\n');
        return answer;
    }
    VersionFrame *const frame = version_frame_opened(version, VERSION_RANGE, statement);
    if (frame == EMBED_NULL)
    {
        return REDDO2D_TABLE_FULL;
    }
    frame->to = to;
    frame->from = from;
    frame->head = platform_text_size(version->out);
    mmgr_line_put(&version->out->line, " " MAP_TEXT_BODY "\n");
    frame->opened = platform_text_size(version->out);
    return REDDO2D_READ;
}

// The end of the body of the range `frame`. A thing that has no keys goes out again where all the things in it stay out
static void version_record_ended(const MapTextVersion *version, const VersionFrame *frame)
{
    if (frame->to == EMBED_NULL)
    {
        return;
    }
    if ((platform_text_size(version->out) == frame->opened) && (frame->end > frame->first))
    {
        platform_text_cut(version->out, (frame->to->rules == 0u) ? frame->from : frame->head);
        mmgr_line_put(&version->out->line, (frame->to->rules == 0u) ? "" : "\n");
        return;
    }
    version_line_put(version, statement_line(version->args->text, version->args->length, frame->outer.end),
                     frame->outer.less);
}

// what a line of a template gives the statement `statement`
static void version_given(const MapTextVersion *version, VersionStatement *statement, const VersionGiven *given)
{
    statement->words[0] = given->name;
    statement->record = map_text_record(version->from, given->name, 0);
    for (unsigned int each = 0u; each < given->count; each += 1u)
    {
        unsigned int at = 1u;
        while ((at < statement->count) && !version_same(statement->words[at], given->keys[each]))
        {
            at += 2u;
        }
        if (at >= statement->count)
        {
            // a key that the statement does not have goes before the others, as the name of a property does in Tiled
            EMBED_CALL(memor.move_up, MemoriaCfg, .dst = statement->words + 3u, .src = statement->words + 1u,
                       .bytes = (statement->count - 1u) * EMBED_SIZEOF(StatementWord));
            statement->words[1] = given->keys[each];
            at = 1u;
            statement->count += 2u;
        }
        statement->words[at + 1u] = given->values[each];
    }
}

// The statement in the words of the version, with what the line of a template gives it in `given`, EMBED_NULL for none.
// The answer is REDDO2D_READ, or a refusal
static unsigned int version_statement_put(MapTextVersion *version, VersionStatement *statement,
                                          const VersionGiven *given)
{
    if (given != EMBED_NULL)
    {
        version_given(version, statement, given);
    }
    if (statement->record == EMBED_NULL)
    {
        // no version has this thing, and the map keeps it with all that is in it
        (void)mmgr_line_put_n(&version->out->line, version->args->text + statement->line.at,
                              statement->next - statement->line.at);
        return REDDO2D_READ;
    }
    const StatementWord name = version_shared(statement);
    const Reddo2dRuleRecord *const to = version_record(version, name, "");
    unsigned int place = 0u;
    if (to == EMBED_NULL)
    {
        version_noted(version, statement->line.at,
                      (statement->depth == 0u) ? "reddo2d.note.version-refused" : "reddo2d.note.version-lost",
                      statement->words[0]);
        return (statement->depth == 0u) ? REDDO2D_UNKNOWN : REDDO2D_READ;
    }
    if (version_template(version, statement, to, &place))
    {
        return version_template_put(version, statement, place);
    }
    if (version_same(name, version_word(version, VERSION_WANGSET)))
    {
        version_wang_counted(version, statement);
    }
    return version_record_put(version, statement, to);
}

// The bytes of the longest value of the statement `statement`
static unsigned int version_longest(const VersionStatement *statement)
{
    unsigned int longest = 0u;
    for (unsigned int at = 0u; at < statement->count; at += 1u)
    {
        longest = (statement->words[at].length > longest) ? statement->words[at].length : longest;
    }
    return longest;
}

// What the line `line` of the template of `frame` gives the thing `inner`, into the frame. Each value is the text of
// the line with its holes filled. The answer is REDDO2D_READ, or a refusal
static unsigned int version_line_given(const MapTextVersion *version, VersionFrame *frame,
                                       const VersionStatement *inner, StatementWord line)
{
    StatementWord words[VERSION_LINE_WORDS];
    VersionGiven *const given = &frame->given;
    unsigned int count = 0u;
    unsigned int answer = statement_words_put(line.text, line.length, words, VERSION_LINE_WORDS, &count);
    if ((answer != REDDO2D_READ) || ((count % 2u) == 0u) || (count > VERSION_LINE_WORDS))
    {
        return (answer != REDDO2D_READ) ? answer : REDDO2D_WORD_COUNT;
    }
    // A hole takes 2 bytes of its text at least, and it gets a value of one of the two statements or a number. Thus
    // each byte of a text gives no more than the longest of them
    const unsigned int outer = version_longest(&frame->outer);
    const unsigned int own = version_longest(inner);
    const unsigned long long each_most = (unsigned long long)((outer > own) ? outer : own) + VERSION_NUMBER;
    const unsigned long long room = ((unsigned long long)line.length * each_most) + VERSION_PAIRS;
    version_given_ended(version, given);
    given->name = words[0];
    given->count = count / 2u;
    given->cell = (char *)g_platform_guard->temporary_buf_alloc(room, version->args->owner);
    if (given->cell == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    unsigned long long used = 0ULL;
    for (unsigned int each = 0u; each < given->count; each += 1u)
    {
        char *const bytes = given->cell + used;
        VerbaLinea value = mmgr_line_over(bytes, (embed_word)(room - used));
        version_holes_put(version, &frame->outer, inner, frame->number, words[(2u * each) + 2u], &value);
        const embed_word length = mmgr_line_finish(&value);
        answer = mmgr_line_ok(&value) ? answer : REDDO2D_TEXT_LONG;
        given->keys[each] = words[(2u * each) + 1u];
        given->values[each] = (StatementWord){bytes, (unsigned int)length};
        used += length + 1ULL;
    }
    return answer;
}

// The next thing in the body of `frame` as the line of its template gives it. A thing with no keys of its own only has
// others in it. The answer is REDDO2D_READ, or a refusal
static unsigned int version_template_next(MapTextVersion *version, VersionFrame *frame)
{
    const Reddo2dRule *const rule = &version->to->rules[frame->rule];
    if (frame->at >= frame->end)
    {
        frame->rule += 1u;
        frame->at = frame->first;
        frame->number = 0u;
        return REDDO2D_READ;
    }
    VersionStatement inner;
    unsigned int answer = version_statement_read(
        version, statement_line(version->args->text, version->args->length, frame->at), frame->depth, &inner);
    frame->at = inner.next;
    if ((answer != REDDO2D_READ) || (inner.count == 0u) || (inner.record == EMBED_NULL))
    {
        return answer;
    }
    if (inner.record->rules == 0u)
    {
        frame->at = inner.line.next;
        return REDDO2D_READ;
    }
    const unsigned int blanks = version_blanks(version, inner.line) + frame->outer.less;
    const unsigned int beside = version_blanks(version, frame->outer.line);
    inner.less = (blanks > beside) ? (blanks - beside) : 0u;
    answer = version_line_given(version, frame, &inner, rule->body);
    frame->number += 1u;
    return (answer == REDDO2D_READ) ? version_statement_put(version, &inner, &frame->given) : answer;
}

// The next color of the wang set of `frame`. A version with two records has all the edges, and then all the corners. A
// set of both kinds has each color in the two. The answer is REDDO2D_READ, or a refusal
static unsigned int version_color_next(MapTextVersion *version, VersionFrame *frame)
{
    const StatementWord name = version_word(version, VERSION_WANGCOLOR);
    const int joined = version_record(version, name, "") != EMBED_NULL;
    const unsigned int code = (frame->rule == 0u) ? VERSION_EDGE : VERSION_CORNER;
    const char *const part = version_types(version)->words[code];
    const Reddo2dRuleRecord *const to = version_record(version, name, joined ? "" : part);
    if ((to == EMBED_NULL) || (frame->at >= frame->end))
    {
        frame->rule += joined ? 2u : 1u;
        frame->at = frame->first;
        return REDDO2D_READ;
    }
    VersionStatement color;
    const unsigned int answer = version_statement_read(
        version, statement_line(version->args->text, version->args->length, frame->at), frame->depth, &color);
    color.less = frame->outer.less;
    frame->at = color.next;
    if ((answer != REDDO2D_READ) || (color.record == EMBED_NULL) || !version_same(version_shared(&color), name))
    {
        return answer;
    }
    const int own = version->wang.split ? statement_word_is(statement_word_of(color.record->other), part)
                                        : ((version->wang.type == VERSION_MIXED) || (version->wang.type == code));
    return (joined || own) ? version_record_put(version, &color, to) : REDDO2D_READ;
}

// whether the line `line` is no statement: a blank one, a comment, a row of tiles, a text, or a line of packed tiles
static int version_plain(const MapTextVersion *version, StatementLine line)
{
    return (line.length == 0u) || (line.text[0] == ';') ||
           (EMBED_CALL(cellul.digit, CatenaFinitaCfg, .src = line.text, .at = 0u) != EMBED_FALSE) ||
           statement_begins(line, map_word_at(MAP_WORD_LINE)) ||
           statement_begins(line, map_word_at(MAP_WORD_DOCTYPE)) ||
           statement_begins(line, version->from->words[0].words[MAP_TEXT_PACKED]);
}

// The next statement of the range `frame` in the words of the version. The bytes between the words of the file, after
// the root, are those of the other version, and they stay out. The answer is REDDO2D_READ, or a refusal
static unsigned int version_range_next(MapTextVersion *version, VersionFrame *frame)
{
    const StatementLine line = statement_line(version->args->text, version->args->length, frame->at);
    if (version_plain(version, line))
    {
        version_line_put(version, line, frame->outer.less);
        frame->at = line.next;
        return REDDO2D_READ;
    }
    if ((frame->depth == 0u) && map_past_root(line))
    {
        frame->at = line.next;
        return REDDO2D_READ;
    }
    VersionStatement statement;
    const unsigned int answer = version_statement_read(version, line, frame->depth, &statement);
    statement.less = frame->outer.less;
    frame->at = statement.next;
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    if ((statement.record == EMBED_NULL) ||
        !version_same(version_shared(&statement), version_word(version, VERSION_WANGCOLOR)))
    {
        return version_statement_put(version, &statement, EMBED_NULL);
    }
    if (version->wang.put)
    {
        return REDDO2D_READ;
    }
    // the first color has all of them go out
    version->wang.put = 1;
    version->used = frame->used;
    VersionFrame *const colors = version_frame_opened(version, VERSION_COLORS, &frame->outer);
    if (colors == EMBED_NULL)
    {
        return REDDO2D_TABLE_FULL;
    }
    colors->first = line.at;
    colors->at = line.at;
    colors->end = frame->end;
    colors->depth = frame->depth;
    return REDDO2D_READ;
}

// whether the frame `frame` has no more to put
static int version_frame_done(const MapTextVersion *version, const VersionFrame *frame)
{
    if (frame->kind == VERSION_TEMPLATE)
    {
        return (frame->rule >= version->to->rules_count) ||
               (version->to->rules[frame->rule].statement != REDDO2D_RULE_LINE);
    }
    return (frame->kind == VERSION_COLORS) ? (frame->rule > 1u) : (frame->at >= frame->end);
}

// The frames from the first one on, until each body has its end. The answer is REDDO2D_READ, or a refusal
static unsigned int version_frames_put(MapTextVersion *version)
{
    unsigned int answer = REDDO2D_READ;
    while ((answer == REDDO2D_READ) && (version->open != 0u))
    {
        VersionFrame *const frame = &version->frames[version->open - 1u];
        version->used = frame->used;
        if (version_frame_done(version, frame))
        {
            if (frame->kind == VERSION_RANGE)
            {
                version_record_ended(version, frame);
            }
            version_given_ended(version, &frame->given);
            version->open -= 1u;
            continue;
        }
        answer = (frame->kind == VERSION_RANGE)      ? version_range_next(version, frame)
                 : (frame->kind == VERSION_TEMPLATE) ? version_template_next(version, frame)
                                                     : version_color_next(version, frame);
    }
    for (; version->open != 0u; version->open -= 1u)
    {
        version_given_ended(version, &version->frames[version->open - 1u].given);
    }
    return answer;
}

// The rooms of the words and of the frames, from the text. The open statements have one line each. Thus the
// whole text has room for their words, and so does the longest statement at each depth
static void version_measured(MapTextVersion *version)
{
    const Reddo2dMapTextCfg *const args = version->args;
    const unsigned long long bodies = map_text_bodies(args->text, args->length) + 1ULL;
    unsigned long long whole = 0ULL;
    unsigned long long longest = 0ULL;
    unsigned int at = 0u;
    while (at < args->length)
    {
        const StatementLine line = statement_line(args->text, args->length, at);
        unsigned int count = 0u;
        if (!version_plain(version, line))
        {
            (void)statement_words_put(line.text, line.length, EMBED_NULL, 0u, &count);
        }
        const unsigned long long room = count + (2ULL * VERSION_PAIRS);
        whole += room;
        longest = (room > longest) ? room : longest;
        at = line.next;
    }
    const unsigned long long deep = (bodies + 1ULL) * longest;
    version->words_room = (whole < deep) ? whole : deep;
    version->frames_room = 2ULL * (bodies + 1ULL);
}

// The text of `args` by the rulesets `from` and `to` onto `out`. The answer is REDDO2D_READ, or a refusal, whose line
// goes into `line_out`
static unsigned int version_put(const Reddo2dMapTextCfg *args, const Reddo2dRules *from, const Reddo2dRules *to,
                                PlatformText *out)
{
    MapTextVersion version;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &version, .val = 0, .bytes = EMBED_SIZEOF(version));
    version.args = args;
    version.from = from;
    version.to = to;
    version.out = out;
    version_measured(&version);
    version.frames = (VersionFrame *)g_platform_guard->temporary_buf_alloc(
        version.frames_room * EMBED_SIZEOF(VersionFrame), args->owner);
    version.words = (StatementWord *)g_platform_guard->temporary_buf_alloc(
        (version.words_room + 1ULL) * EMBED_SIZEOF(StatementWord), args->owner);
    unsigned int answer = REDDO2D_NO_CELL;
    if ((version.frames != EMBED_NULL) && (version.words != EMBED_NULL))
    {
        // the whole text is the first range, and it has no statement round it
        const VersionStatement none = {.end = args->length};
        VersionFrame *const whole = version_frame_opened(&version, VERSION_RANGE, &none);
        whole->depth = 0u;
        answer = version_frames_put(&version);
    }
    if (version.words != EMBED_NULL)
    {
        g_platform_guard->buf_release(version.words, args->owner);
    }
    if (version.frames != EMBED_NULL)
    {
        g_platform_guard->buf_release(version.frames, args->owner);
    }
    if (answer != REDDO2D_READ)
    {
        const Reddo2dXml text = {.text = args->text, .length = args->length};
        *args->line_out = EMBED_CALL(reddo2d_xml.line, Reddo2dXmlCfg, .xml_read = &text, .at = version.refused_at);
        return answer;
    }
    return mmgr_line_ok(&out->line) ? REDDO2D_READ : REDDO2D_TOO_LARGE;
}

// The text `made` of a version as its file. A refusal has the line of the text of `args`, as the
// caller has that text alone
static unsigned int version_file_put(const Reddo2dMapTextCfg *args, PlatformText *made)
{
    const char *const bytes = platform_text_bytes(made);
    Reddo2dMapTextCfg own = *args;
    own.version = EMBED_NULL;
    own.text = bytes;
    // the text is below REDDO2D_FILE_BYTES, its bound
    own.length = (unsigned int)platform_text_size(made);
    const unsigned int answer = (bytes != EMBED_NULL) ? map_text_export(&own) : REDDO2D_NO_CELL;
    if (answer != REDDO2D_READ)
    {
        PlatformText none;
        platform_text_begun(&none, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
        own.text = args->text;
        own.length = args->length;
        own.text_out = &none;
        own.out = EMBED_NULL;
        (void)map_text_export(&own);
        platform_text_ended(&none);
    }
    return answer;
}

unsigned int map_text_versioned(const Reddo2dMapTextCfg *args)
{
    Reddo2dRules from;
    Reddo2dRules to;
    void *cells[2] = {EMBED_NULL, EMBED_NULL};
    PlatformText made;
    *args->line_out = 0u;
    platform_text_begun(&made, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    unsigned int answer = map_text_rules(args->program, EMBED_NULL, &from, &cells[0], args->owner);
    answer =
        (answer == REDDO2D_READ) ? map_text_rules(args->program, args->version, &to, &cells[1], args->owner) : answer;
    // the first table of a program with versions has the words that this file knows
    const int worded = (answer == REDDO2D_READ) && (from.words_count != 0u) && (from.words[0].count == VERSION_WORDS);
    answer = ((answer == REDDO2D_READ) && !worded) ? REDDO2D_UNKNOWN : answer;
    answer = (answer == REDDO2D_READ) ? version_put(args, &from, &to, &made) : answer;
    for (unsigned int at = 0u; at < 2u; at += 1u)
    {
        if (cells[at] != EMBED_NULL)
        {
            g_platform_guard->buf_release(cells[at], args->owner);
        }
    }
    answer = (answer == REDDO2D_READ) ? version_file_put(args, &made) : answer;
    platform_text_ended(&made);
    return answer;
}

// The number of the version in the name `own` of a ruleset after the name `name`, as 10008 for `tiled1_8`. 0 is for the
// name of another ruleset
static unsigned int version_number(const char *own, const char *name)
{
    const embed_word front = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = name, .cap = REDDO2D_RULE_BYTES);
    const embed_word whole = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = own, .cap = REDDO2D_RULE_BYTES);
    unsigned int major = 0u;
    unsigned int minor = 0u;
    if ((whole <= front) || (EMBED_CALL(memor.cmp, MemoriaCfg, .src = own, .other = name, .bytes = front) != 0))
    {
        return 0u;
    }
    const StatementWord rest = {own + front, (unsigned int)(whole - front)};
    const unsigned int first =
        (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = rest.text, .cap = rest.length, .other = "_");
    const int read =
        (first + 1u < rest.length) && (map_whole((StatementWord){rest.text, first}, 99.0, &major) == REDDO2D_READ) &&
        (map_whole((StatementWord){rest.text + first + 1u, rest.length - first - 1u}, 9999.0, &minor) == REDDO2D_READ);
    return read ? ((major * 10000u) + minor) : 0u;
}

int reddo2d_map_text_versions(const Reddo2dMapTextCfg *args)
{
    const BundledFile *const rulesets = bundled_rulesets();
    char wanted[REDDO2D_RULE_BYTES];
    const int named = map_text_version_name(args->name, args->version, wanted) == REDDO2D_READ;
    const unsigned int asked = named ? version_number(wanted, args->name) : 0u;
    unsigned int last = 0u;
    unsigned int next = 0u;
    int known = 0;
    do
    {
        // each pass finds the lowest version above the last one
        next = 0u;
        for (unsigned int at = 0u; at < bundled_rulesets_count(); at += 1u)
        {
            const unsigned int number = version_number(rulesets[at].name, args->name);
            next = ((number > last) && ((next == 0u) || (number < next))) ? number : next;
        }
        if (next != 0u)
        {
            mmgr_line_put(args->words_out, (last != 0u) ? ", " : "");
            mmgr_line_decimal(args->words_out, next / 10000u, 1u);
            mmgr_line_ch(args->words_out, '.');
            mmgr_line_decimal(args->words_out, next % 10000u, 1u);
        }
        known = known || ((next != 0u) && (next == asked));
        last = next;
    } while (next != 0u);
    return known;
}

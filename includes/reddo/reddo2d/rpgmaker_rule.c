// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// rpgmaker_rule.c: a record of the ruleset of the events put out as lines. The lines from a `begin` to its `end` go out
// with the values of the command in the place of the names of its rows. The head of rpgmaker_event.rrs tells each name
// and each kind.
//
// The code holds no command of RPG Maker. It holds the ways that a value goes out, as the number of a switch or the
// pixels of a cell
#include "rpgmaker_rule.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "number.h"
#include "text/messages/messages.h"

// the bytes of a value of a `begin` at most
#define RULE_VALUE_BYTES 512u
// the letters and the digits, which a name keeps as they are
#define RULE_NAME_BYTES "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789"
// the bytes of a name of a row in a line
#define RULE_KEY_BYTES RULE_NAME_BYTES "_"
// the parts of a cell that the script counts a speed in, and the steps of a frequency less than 5
#define RULE_SPEED_PARTS 256.0
#define RULE_PAUSE_STEPS 30

// the words of the assets and the folders of their files, in the order of REDDO2D_RPGMAKER_BGM and on
static const char *const s_assets[] = {"bgm", "bgs", "me", "se", "chars", "faces", "pictures", "tiles"};

// the fronts of the names of the things that the party has, in the order of their kinds
const char *const reddo2d_rpgmaker_files[REDDO2D_RPGMAKER_FILES] = {"items", "weapons", "armors", "states"};

// the digits that a double holds of any decimal number
#define RULE_DIGITS 15u

static int record_put(RpgEvents *events, const Reddo2dRuleRecord *record, int inlined, VerbaLinea *out);

// whether the record `record` has the name `name`
static int rules_named(const Reddo2dRuleRecord *record, const char *name)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = record->name, .other = name, .cap = REDDO2D_RULE_BYTES) ? 1
                                                                                                                 : 0;
}

// ---- the values ----

// the bytes of `word` up to the first byte of `marks`, or all of them
static unsigned int until(StatementWord word, const char *marks)
{
    // a span lies inside the word, whose length is an unsigned int
    return (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = word.text, .cap = word.length,
                                    .other = marks);
}

// `word` without its first `count` bytes
static StatementWord after(StatementWord word, unsigned int count)
{
    const unsigned int cut = (count < word.length) ? count : word.length;
    return (StatementWord){word.text + cut, word.length - cut};
}

static int whole_of(StatementWord word, int other)
{
    double number = 0.0;
    const int is = (word.length != 0u) && (statement_number(word, &number) == REDDO2D_READ);
    // the comparisons come first, and thus the cast holds its number
    return (is && (number >= -2147483647.0) && (number <= 2147483647.0)) ? (int)number : other;
}

static double number_of(StatementWord word)
{
    double number = 0.0;
    return ((word.length != 0u) && (statement_number(word, &number) == REDDO2D_READ)) ? number : 0.0;
}

unsigned int rpg_node(const RpgEvents *events, unsigned int at, const char *member)
{
    return ((at != REDDO2D_NONE) && (events->tree->nodes[at].kind == JSON_OBJECT))
               ? json_child(events->tree, at, member)
               : REDDO2D_NONE;
}

StatementWord rpg_value(const RpgEvents *events, unsigned int at, StatementWord path)
{
    const StatementWord none = {"", 0u};
    StatementWord rest = path;
    unsigned int node = at;
    while (rest.length != 0u)
    {
        const unsigned int length = until(rest, ".");
        const StatementWord part = {rest.text, length};
        rest = after(rest, length + 1u);
        if (node == REDDO2D_NONE)
        {
            return none;
        }
        const JsonNode *const held = &events->tree->nodes[node];
        if (held->kind == JSON_OBJECT)
        {
            char member[REDDO2D_RULE_BYTES];
            VerbaLinea line = mmgr_line_over(member, EMBED_SIZEOF(member));
            (void)mmgr_line_put_n(&line, part.text, part.length);
            node = (mmgr_line_finish(&line) != 0u) ? json_child(events->tree, node, member) : REDDO2D_NONE;
            continue;
        }
        const int place = whole_of(part, -1);
        if (held->kind == JSON_NUMBERS)
        {
            unsigned int byte = 0u;
            StatementWord number = json_number_next(held->text, &byte);
            for (int passed = 0; (passed < place) && (number.length != 0u); passed += 1)
            {
                number = json_number_next(held->text, &byte);
            }
            return (place >= 0) ? number : none;
        }
        unsigned int child = node + 1u;
        for (int passed = 0; (held->kind == JSON_LIST) && (passed < place) && (child < held->next); passed += 1)
        {
            child = events->tree->nodes[child].next;
        }
        node = ((held->kind == JSON_LIST) && (place >= 0) && (child < held->next)) ? child : REDDO2D_NONE;
    }
    if (node == REDDO2D_NONE)
    {
        return none;
    }
    const JsonNode *const found = &events->tree->nodes[node];
    const int empty = (found->kind == JSON_VALUE) && statement_word_is(found->text, "null");
    return ((found->kind <= JSON_NUMBERS) && !empty) ? found->text : none;
}

int rpg_value_whole(const RpgEvents *events, unsigned int at, const char *path, int other)
{
    // a path of the code is a few bytes
    const StatementWord word = {
        path, (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = path, .cap = REDDO2D_RULE_BYTES)};
    return whole_of(rpg_value(events, at, word), other);
}

// ---- the notes and the names ----

void rpg_event_noted(RpgEvents *events, StatementWord thing)
{
    events->args->used->errs += 1u;
    if (events->args->notes_out == EMBED_NULL)
    {
        return;
    }
    VerbaLinea *const line = &events->args->notes_out->line;
    mmgr_line_put(line, "0: ");
    command_line_message_put(&(MessageCfg){
        .id = "reddo2d.note.event-command",
        .out = line,
        .names = (const char *const[]){"name"},
        .values = (const char *const[]){thing.text},
        .sizes = (const unsigned long long[]){thing.length},
        .count = 1u,
        .number_names = (const char *const[]){"map", "event", "page", "code"},
        .numbers = (const unsigned long long[]){events->args->map, events->event, events->page, events->command},
        .number_count = 4u});
    mmgr_line_ch(line, '\n');
}

// the note of the ruleset for the thing `thing`, whose text is the `err` of its record
static void noted(RpgEvents *events, const char *thing)
{
    (void)rpg_record_put(events, "note", thing);
}

// The bit `number` of the table `words` of `count` bits set. A number past the table is a refusal
static void marked(RpgEvents *events, embed_u32 *words, int number, unsigned int count)
{
    // the comparison comes first, and thus the number is no negative one
    if ((number < 0) || ((unsigned int)number >= count))
    {
        events->answer = REDDO2D_TABLE_FULL;
        return;
    }
    words[(unsigned int)number / 32u] |= 1u << ((unsigned int)number % 32u);
}

// The name `word` as a part of a name of a `.game`. Each byte that is no letter and no digit goes as `_` and two hex
// digits. Thus two names never become one
static void name_put(VerbaLinea *out, StatementWord word)
{
    static const char digits[] = "0123456789abcdef";
    StatementWord rest = word;
    while (rest.length != 0u)
    {
        // the span lies inside the word
        const unsigned int plain = (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = rest.text,
                                                            .cap = rest.length, .other = RULE_NAME_BYTES);
        (void)mmgr_line_put_n(out, rest.text, plain);
        rest = after(rest, plain);
        if (rest.length != 0u)
        {
            // the value of a byte, without a sign
            const unsigned int byte = (unsigned int)(unsigned char)rest.text[0];
            mmgr_line_ch(out, '_');
            mmgr_line_ch(out, digits[byte >> 4u]);
            mmgr_line_ch(out, digits[byte & 15u]);
            rest = after(rest, 1u);
        }
    }
}

// the asset `word` of the kind `kind` kept among those that the lines name
static void asset_kept(RpgEvents *events, unsigned int kind, StatementWord word)
{
    Reddo2dRpgmakerUsed *const used = events->args->used;
    for (unsigned int at = 0u; at < used->assets_count; at += 1u)
    {
        if ((used->assets[at].kind == kind) && statement_word_is(word, used->assets[at].name))
        {
            return;
        }
    }
    if ((used->assets_count == REDDO2D_RPGMAKER_ASSETS) ||
        (statement_name_set(used->assets[used->assets_count].name, word) != REDDO2D_READ))
    {
        events->answer = (used->assets_count == REDDO2D_RPGMAKER_ASSETS) ? REDDO2D_TABLE_FULL : REDDO2D_TEXT_LONG;
        return;
    }
    used->assets[used->assets_count].kind = kind;
    used->assets_count += 1u;
}

// the name of the asset `word` of the kind `kind`: a sound `bgm_Theme1`, or a region `chars.Actor1`
static void asset_put(VerbaLinea *out, unsigned int kind, StatementWord word)
{
    mmgr_line_put(out, s_assets[kind]);
    mmgr_line_ch(out, (kind <= REDDO2D_RPGMAKER_SE) ? '_' : '.');
    name_put(out, word);
}

// ---- the texts ----

// the records that have a regular expression in the place of a code
static int is_pattern(const Reddo2dRuleRecord *record)
{
    return rules_named(record, "text") || rules_named(record, "plugin");
}

unsigned int rpg_patterns_begun(RpgEvents *events)
{
    const Reddo2dRules *const rules = events->rules;
    unsigned int count = 0u;
    for (unsigned int at = 0u; at < rules->records_count; at += 1u)
    {
        count += is_pattern(&rules->records[at]) ? 1u : 0u;
    }
    events->patterns_count = 0u;
    // the count of the records is that of the lines of a ruleset at most
    events->patterns = (RpgPattern *)g_platform_guard->temporary_buf_alloc(
        ((embed_word)count + 1u) * EMBED_SIZEOF(RpgPattern), events->args->owner);
    if (events->patterns == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    for (unsigned int at = 0u; at < rules->records_count; at += 1u)
    {
        const Reddo2dRuleRecord *const record = &rules->records[at];
        if (!is_pattern(record))
        {
            continue;
        }
        char why[RULE_VALUE_BYTES];
        VerbaLinea err_msg = mmgr_line_over(why, EMBED_SIZEOF(why));
        RpgPattern *const pattern = &events->patterns[events->patterns_count];
        // the source with its end, which the text of the ruleset does not have
        char *const source =
            (char *)g_platform_guard->temporary_buf_alloc((embed_word)record->pattern.length + 1u, events->args->owner);
        if (source == EMBED_NULL)
        {
            rpg_patterns_ended(events);
            return REDDO2D_NO_CELL;
        }
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = source, .src = record->pattern.text, .bytes = record->pattern.length);
        source[record->pattern.length] = '\0';
        pattern->record = at;
        EMBED_CALL(regexp_capacity.capacity, RegexpWorkStateCfg, .regexp_out = &pattern->regexp,
                   .work_state = &pattern->work_state);
        const int read = EMBED_CALL(regexp_source.read, RegexpSourceCfg, .regexp_out = &pattern->regexp,
                                    .source = source, .flags = "", .err_msg = &err_msg);
        g_platform_guard->buf_release(source, events->args->owner);
        if (!read || (pattern->regexp.groups >= RPG_GROUPS))
        {
            *events->args->line_out = record->line;
            rpg_patterns_ended(events);
            return REDDO2D_UNKNOWN;
        }
        events->patterns_count += 1u;
    }
    return REDDO2D_READ;
}

void rpg_patterns_ended(RpgEvents *events)
{
    g_platform_guard->buf_release(events->patterns, events->args->owner);
    events->patterns = EMBED_NULL;
    events->patterns_count = 0u;
}

// The first pattern of the records `name` that matches the `length` characters at `characters` from `at`, with the
// spans of its groups in `found`. EMBED_NULL for none, and a match of no character is none
static const RpgPattern *pattern_found(const RpgEvents *events, const char *name, const unsigned int *characters,
                                       unsigned int length, unsigned int at, RegexpSpan *found)
{
    for (unsigned int each = 0u; each < events->patterns_count; each += 1u)
    {
        const RpgPattern *const pattern = &events->patterns[each];
        if (rules_named(&events->rules->records[pattern->record], name) &&
            EMBED_CALL(regexp_first_set.allows, RegexpCfg, .first = &pattern->regexp.first,
                       .character = characters[at]) &&
            EMBED_CALL(regexp_text_u_32s.match_into, RegexpTextU32sCfg, .regexp = &pattern->regexp,
                       .text_u32s = characters, .length = length, .at = at, .groups = found) &&
            (found[0].to > found[0].from))
        {
            return pattern;
        }
    }
    return EMBED_NULL;
}

// the lines of the record of `pattern` onto `out`, for the match in `word` whose groups have the spans `found`
static void pattern_put(RpgEvents *events, const RpgPattern *pattern, StatementWord word, const RegexpSpan *found,
                        int inlined, VerbaLinea *out)
{
    StatementWord kept[RPG_GROUPS];
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = kept, .src = events->group, .bytes = EMBED_SIZEOF(kept));
    for (unsigned int at = 0u; at < RPG_GROUPS; at += 1u)
    {
        const int set = (at <= pattern->regexp.groups) && found[at].set;
        // a span lies inside the word, whose length is an unsigned int
        events->group[at] =
            set ? (StatementWord){word.text + found[at].from, (unsigned int)(found[at].to - found[at].from)}
                : (StatementWord){"", 0u};
    }
    const int grouped = events->grouped;
    events->grouped = 1;
    record_put(events, &events->rules->records[pattern->record], inlined, out);
    events->grouped = grouped;
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = events->group, .src = kept, .bytes = EMBED_SIZEOF(kept));
}

// The characters of the text `word`, one for each byte. Thus a span of a match is a span of the bytes. The caller gives
// the cell back, and it is EMBED_NULL with a refusal where the pool has no room
static unsigned int *characters_of(RpgEvents *events, StatementWord word)
{
    unsigned int *const characters = (unsigned int *)g_platform_guard->temporary_buf_alloc(
        ((embed_word)word.length + 1u) * EMBED_SIZEOF(unsigned int), events->args->owner);
    if (characters == EMBED_NULL)
    {
        events->answer = REDDO2D_NO_CELL;
        return EMBED_NULL;
    }
    for (unsigned int at = 0u; at < word.length; at += 1u)
    {
        // the value of a byte, without a sign
        characters[at] = (unsigned int)(unsigned char)word.text[at];
    }
    characters[word.length] = 0u;
    return characters;
}

int rpg_matched_put(RpgEvents *events, const char *name, StatementWord word, int put)
{
    unsigned int *const characters = characters_of(events, word);
    RegexpSpan found[REGEXP_GROUPS + 1u];
    unsigned int at = 0u;
    while ((characters != EMBED_NULL) && (at < word.length))
    {
        const RpgPattern *const pattern = pattern_found(events, name, characters, word.length, at, found);
        if (pattern == EMBED_NULL)
        {
            break;
        }
        if (put)
        {
            pattern_put(events, pattern, word, found, 0, events->out);
        }
        // the end of a match lies inside the word
        at = (unsigned int)found[0].to;
    }
    g_platform_guard->buf_release(characters, events->args->owner);
    return at == word.length;
}

// The text `word` in quotes. A part of it with a pattern of a record `text` goes as the lines of that record, and each
// other part as it is. The quotes inside it are entities already
static void quoted_put(RpgEvents *events, StatementWord word, VerbaLinea *out)
{
    unsigned int *const characters = characters_of(events, word);
    RegexpSpan found[REGEXP_GROUPS + 1u];
    unsigned int at = 0u;
    mmgr_line_ch(out, '"');
    while ((characters != EMBED_NULL) && (at < word.length))
    {
        const RpgPattern *const pattern = pattern_found(events, "text", characters, word.length, at, found);
        if (pattern == EMBED_NULL)
        {
            mmgr_line_ch(out, word.text[at]);
            at += 1u;
            continue;
        }
        pattern_put(events, pattern, word, found, 1, out);
        // the end of a match lies inside the word
        at = (unsigned int)found[0].to;
    }
    mmgr_line_ch(out, '"');
    g_platform_guard->buf_release(characters, events->args->owner);
}

// The text `word` in quotes with no marks of its own, as a name. The tree has the escapes of JSON in it. The quotes
// inside it are entities already
static void plain_put(RpgEvents *events, StatementWord word, VerbaLinea *out)
{
    StatementWord rest = word;
    mmgr_line_ch(out, '"');
    while (rest.length != 0u)
    {
        const unsigned int run = until(rest, "\\");
        (void)mmgr_line_put_n(out, rest.text, run);
        rest = after(rest, run);
        if (rest.length < 2u)
        {
            break;
        }
        const char code = rest.text[1];
        const int known = (code == 'n') || (code == '\\') || (code == '/') || (code == 'r');
        mmgr_line_put(out, (code == 'n') ? "&#10;" : ((code == '\\') ? "\\" : ((code == '/') ? "/" : "")));
        if (!known)
        {
            noted(events, "escape");
        }
        rest = after(rest, 2u);
    }
    mmgr_line_ch(out, '"');
}

// ---- the kinds ----

// the number of the event `number` as its object, or the player for one below 0
static void character_put(RpgEvents *events, int number, VerbaLinea *out)
{
    if (number < 0)
    {
        mmgr_line_put(out, "player");
        return;
    }
    if ((number == 0) || (events->event == 0u))
    {
        // a common event has no event of its own, and another map has other events
        mmgr_line_put(out, events->who);
        if (events->event == 0u)
        {
            noted(events, "common_character");
        }
        return;
    }
    mmgr_line_ch(out, 'm');
    mmgr_line_decimal(out, events->args->map, 1u);
    mmgr_line_put(out, ".e");
    mmgr_line_decimal_signed(out, number);
}

// The word of the number `number` in the record `words` at `table`, EMBED_NULL for none. The codes can have gaps, and
// thus the table of words of a row does not hold them
static const char *table_word(const RpgEvents *events, const char *table, int number)
{
    const unsigned int found =
        EMBED_CALL(reddo2d_rules.record, Reddo2dRulesCfg, .rules_read = events->rules, .name = "words", .at = table);
    if (found == REDDO2D_NONE)
    {
        return EMBED_NULL;
    }
    const Reddo2dRuleRecord *const record = &events->rules->records[found];
    for (unsigned int each = record->first_rule; each < (record->first_rule + record->rules); each += 1u)
    {
        const Reddo2dRule *const code = &events->rules->rules[each];
        // the number of a code is one byte
        if ((code->statement == REDDO2D_RULE_CODE) && ((int)code->bits == number))
        {
            return code->member;
        }
    }
    return EMBED_NULL;
}

// The next number of the list `word` from `byte` on, an empty word for none. A list of a file has blanks between its
// numbers, and one of a script has commas too
static StatementWord list_next(StatementWord word, unsigned int *byte)
{
    // the spans lie inside the word
    *byte += (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = word.text + *byte,
                                      .cap = word.length - *byte, .other = " ,");
    const unsigned int length = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = word.text + *byte,
                                                         .cap = word.length - *byte, .other = " ,");
    const StatementWord number = {word.text + *byte, length};
    *byte += length;
    return number;
}

// each number of the list `word`, with a blank between two of them, or the four of them as the digits of a color
static void list_put(StatementWord word, int color, VerbaLinea *out)
{
    unsigned int byte = 0u;
    StatementWord number = list_next(word, &byte);
    for (unsigned int at = 0u; number.length != 0u; at += 1u)
    {
        if (color)
        {
            static const char digits[] = "0123456789abcdef";
            const int part = whole_of(number, 0);
            // the bounds come first, and thus the part is a byte
            const unsigned int kept = (unsigned int)((part < 0) ? 0 : ((part > 255) ? 255 : part));
            mmgr_line_ch(out, digits[kept >> 4u]);
            mmgr_line_ch(out, digits[kept & 15u]);
        }
        else
        {
            mmgr_line_put(out, (at == 0u) ? "" : " ");
            statement_value_put(out, number_of(number));
        }
        number = list_next(word, &byte);
    }
}

// the self switch `word` of the event, which a common event does not have
static void self_put(RpgEvents *events, StatementWord word, VerbaLinea *out)
{
    const int letter = (word.length == 1u) ? (word.text[0] - 'A') : -1;
    if ((events->event == 0u) || (letter < 0) || (letter >= (int)REDDO2D_RPGMAKER_SELVES))
    {
        noted(events, "self_switch");
        mmgr_line_put(out, "never");
        return;
    }
    // the letter is 0 to 3 here
    marked(events, events->args->used->selves, (int)((events->event * REDDO2D_RPGMAKER_SELVES) + (unsigned int)letter),
           REDDO2D_RPGMAKER_EVENTS * REDDO2D_RPGMAKER_SELVES);

    mmgr_line_ch(out, 'm');
    mmgr_line_decimal(out, events->args->map, 1u);
    mmgr_line_put(out, "_e");
    mmgr_line_decimal(out, events->event, 1u);
    mmgr_line_ch(out, '_');
    mmgr_line_ch(out, word.text[0]);
}

// The asset `word` of the row `row` onto `out`. An image that has more than one in its file has its place after it
static void asset_row_put(RpgEvents *events, const Reddo2dRule *row, StatementWord word, VerbaLinea *out)
{
    const unsigned int kind = row->kind - REDDO2D_RULE_BGM;
    asset_kept(events, kind, word);
    asset_put(out, kind, word);
    if (row->from[0] != '\0')
    {
        mmgr_line_ch(out, '_');
        mmgr_line_decimal_signed(out, rpg_value_whole(events, events->params, row->from, 0));
    }
}

// The text `word` as words in quotes, one for each part between two blanks. A part can be empty, and thus the words
// with one blank between them are the text again
static void words_put(StatementWord word, VerbaLinea *out)
{
    StatementWord rest = word;
    for (;;)
    {
        const unsigned int length = until(rest, " ");
        mmgr_line_ch(out, '"');
        (void)mmgr_line_put_n(out, rest.text, length);
        mmgr_line_ch(out, '"');
        if (length == rest.length)
        {
            return;
        }
        mmgr_line_ch(out, ' ');
        rest = after(rest, length + 1u);
    }
}

// the arguments of the command, the name and the value of each in quotes, with a blank before each name
static void pairs_put(const RpgEvents *events, VerbaLinea *out)
{
    const JsonNode *const nodes = events->tree->nodes;
    const unsigned int params = events->params;
    const int listed = (params != REDDO2D_NONE) && (nodes[params].kind == JSON_LIST);
    for (unsigned int node = params + 1u; listed && (node < nodes[params].next); node = nodes[node].next)
    {
        const int named = nodes[node].kind == JSON_OBJECT;
        for (unsigned int each = node + 1u; named && (each < nodes[node].next); each = nodes[each].next)
        {
            mmgr_line_put(out, " \"");
            (void)mmgr_line_put_n(out, nodes[each].key.text, nodes[each].key.length);
            mmgr_line_put(out, "\" \"");
            (void)mmgr_line_put_n(out, nodes[each].text.text, nodes[each].text.length);
            mmgr_line_ch(out, '"');
        }
    }
}

// The image of the tile `tile` of the tileset of the map onto `out`, as the region `tiles.<tileset>_<tile>`
static void tile_put(RpgEvents *events, int tile, VerbaLinea *out)
{
    char name[RPG_NAME_BYTES];
    VerbaLinea line = mmgr_line_over(name, EMBED_SIZEOF(name));
    mmgr_line_decimal(&line, events->tileset, 1u);
    mmgr_line_ch(&line, '_');
    mmgr_line_decimal_signed(&line, tile);
    // the two numbers are a few bytes
    asset_kept(events, REDDO2D_RPGMAKER_TILES, (StatementWord){name, (unsigned int)mmgr_line_finish(&line)});
    mmgr_line_put(out, "tiles.");
    mmgr_line_put(out, name);
}

// The value `word` by the kind of the row `row` onto `out`
static void value_put(RpgEvents *events, const Reddo2dRule *row, StatementWord word, VerbaLinea *out)
{
    const double number = number_of(word);
    const double side = (double)events->args->side;
    const int whole = whole_of(word, 0);
    switch (row->kind)
    {
    case REDDO2D_RULE_WORD: {
        const char *const said = table_word(events, row->key, whole);
        if (said == EMBED_NULL)
        {
            noted(events, "number");
        }
        mmgr_line_put(out, (said != EMBED_NULL) ? said : "0");
        break;
    }
    case REDDO2D_RULE_SWITCH:
        marked(events, events->args->used->switches, whole, REDDO2D_RPGMAKER_NUMBERS);
        mmgr_line_ch(out, 's');
        mmgr_line_decimal_signed(out, whole);
        break;
    case REDDO2D_RULE_VARIABLE:
        marked(events, events->args->used->variables, whole, REDDO2D_RPGMAKER_NUMBERS);
        mmgr_line_ch(out, 'v');
        mmgr_line_decimal_signed(out, whole);
        break;
    case REDDO2D_RULE_ITEM:
    case REDDO2D_RULE_WEAPON:
    case REDDO2D_RULE_ARMOR:
        events->args->used->files |= 1u << (row->kind - REDDO2D_RULE_ITEM);
        mmgr_line_put(out, reddo2d_rpgmaker_files[row->kind - REDDO2D_RULE_ITEM]);
        mmgr_line_ch(out, '[');
        mmgr_line_decimal_signed(out, whole);
        mmgr_line_put(out, REDDO2D_RPGMAKER_HELD);
        break;
    case REDDO2D_RULE_SECONDS:
        // the script of MZ counts a second as 60 steps
        statement_value_put(out, number * 60.0);
        break;
    case REDDO2D_RULE_TILE:
        tile_put(events, whole, out);
        break;
    case REDDO2D_RULE_SELF:
        self_put(events, word, out);
        break;
    case REDDO2D_RULE_OBJECT:
        character_put(events, whole, out);
        break;
    case REDDO2D_RULE_CELLS:
        statement_value_put(out, number * side);
        break;
    case REDDO2D_RULE_PERCENT:
        statement_value_put(out, number / 100.0);
        break;
    case REDDO2D_RULE_ALPHA:
        statement_value_put(out, number / 255.0);
        break;
    case REDDO2D_RULE_TURN:
        // the script adds half of the speed in each step, and it turns with the clock
        statement_value_put(out, -number / 2.0);
        break;
    case REDDO2D_RULE_SPEED: {
        // the script goes 2 to the power of the speed in 256 parts of a cell for each step. The bounds come first, and
        // thus the shift is no negative one
        const unsigned int kept = (unsigned int)((whole < 0) ? 0 : ((whole > 8) ? 8 : whole));
        statement_value_put(out, ((double)(1u << kept) * side) / RULE_SPEED_PARTS);
        break;
    }
    case REDDO2D_RULE_PAUSE: {
        const int steps = RULE_PAUSE_STEPS * (5 - whole);
        mmgr_line_decimal_signed(out, (steps > 0) ? steps : 1);
        break;
    }
    case REDDO2D_RULE_NUMBERS:
    case REDDO2D_RULE_RGBA:
        list_put(word, row->kind == REDDO2D_RULE_RGBA, out);
        break;
    case REDDO2D_RULE_QUOTE:
        quoted_put(events, word, out);
        break;
    case REDDO2D_RULE_BEFORE:
        // a project counts from 1, and an array from 0
        mmgr_line_decimal_signed(out, (whole > 0) ? (whole - 1) : 0);
        break;
    case REDDO2D_RULE_PLAIN:
        plain_put(events, word, out);
        break;
    case REDDO2D_RULE_WORDS:
        words_put(word, out);
        break;
    case REDDO2D_RULE_PAIRS:
        pairs_put(events, out);
        break;
    case REDDO2D_RULE_LABEL:
        mmgr_line_put(out, "l_");
        name_put(out, word);
        break;
    case REDDO2D_RULE_MAP:
    case REDDO2D_RULE_COMMON:
        mmgr_line_put(out, (row->kind == REDDO2D_RULE_MAP) ? "map" : "common");
        mmgr_line_decimal_signed(out, whole);
        break;
    default:
        if (row->kind >= REDDO2D_RULE_BGM)
        {
            asset_row_put(events, row, word, out);
            break;
        }
        (void)mmgr_line_put_n(out, word.text, word.length);
        break;
    }
}

// the texts of a message, each in quotes
static void lines_put(RpgEvents *events, VerbaLinea *out)
{
    unsigned int node = events->first_line;
    for (unsigned int at = 0u; at < events->lines; at += 1u)
    {
        const unsigned int params = rpg_node(events, node, "parameters");
        mmgr_line_put(out, (at == 0u) ? "" : " ");
        quoted_put(events, rpg_value(events, params, (StatementWord){"0", 1u}), out);
        node = events->tree->nodes[node].next;
    }
}

// the number `number` onto `out` with the fewest digits that give the same double back
static void exact_put(VerbaLinea *out, double number)
{
    const Reddo2dNumber kept = reddo2d_number_of(number);
    if (kept.kind == REDDO2D_NUMBER_WHOLE)
    {
        mmgr_line_decimal_signed(out, kept.whole);
        return;
    }
    char digits[RULE_VALUE_BYTES];
    double read = 0.0;
    unsigned int length = 0u;
    for (unsigned int count = RULE_DIGITS; (count <= (RULE_DIGITS + 2u)) && ((length == 0u) || (read != number));
         count += 1u)
    {
        VerbaLinea line = mmgr_line_over(digits, EMBED_SIZEOF(digits));
        mmgr_line_general(&line, number, count, 0u, EMBED_FALSE);
        // the digits are a few bytes
        length = (unsigned int)mmgr_line_finish(&line);
        (void)statement_number((StatementWord){digits, length}, &read);
    }
    (void)mmgr_line_put_n(out, digits, length);
}

// The name `word` that has no row onto `out`: 1, or 0 for another word
static int named_put(const RpgEvents *events, StatementWord word, VerbaLinea *out)
{
    const RpgMenu *const menu = (events->menus_open != 0u) ? &events->menus[events->menus_open - 1u] : EMBED_NULL;
    const int cancels = (menu != EMBED_NULL) && (menu->cancel >= 0);
    const int leaves = (menu != EMBED_NULL) && (menu->cancel == -2) && !menu->branched;
    // a name goes out as its text, and then its number where it has one
    const struct
    {
        const char *name;
        const char *text;
        const char *behind;
        int numbered;
        double number;
    } names[] = {{"actor", events->actor, "", 0, 0},
                 {"scene", events->scene, "", 0, 0},
                 {"scene_run", events->scene, "_run", 0, 0},
                 {"scene_walk", events->scene, "_walk", 0, 0},
                 // the number of a menu is a place in a list, and each other number has a bound far below an int
                 {"scene_menu", events->scene, "_c", 1, (menu != EMBED_NULL) ? (int)menu->number : 0},
                 {"map_object", "", "m", 1, (int)events->args->map},
                 {"page_number", "", "", 1, (int)events->page},
                 {"cell_size", "", "", 1, (int)events->args->side},
                 {"map_number", "", "", 1, (int)events->args->map},
                 {"class_count", "", "", 1, (int)events->args->used->classes},
                 {"slot_count", "", "", 1, (events->args->slots != 0u) ? events->args->slots : REDDO2D_RPGMAKER_SLOTS},
                 {"key_place", "", "", 1, events->place},
                 {"gear_first", "", "", 1, events->gear},
                 {"traits_from", "", "", 1, events->first[RPG_TRAITS]},
                 {"traits_to", "", "", 1, events->past[RPG_TRAITS]},
                 {"effects_from", "", "", 1, events->first[RPG_EFFECTS]},
                 {"effects_to", "", "", 1, events->past[RPG_EFFECTS]},
                 {"lessons_from", "", "", 1, events->first[RPG_LESSONS]},
                 {"lessons_to", "", "", 1, events->past[RPG_LESSONS]},
                 {"level_exp", "", "", 1, events->experience},
                 {"level_0", "", "", 1, events->level[0]},
                 {"level_1", "", "", 1, events->level[1]},
                 {"level_2", "", "", 1, events->level[2]},
                 {"level_3", "", "", 1, events->level[3]},
                 {"level_4", "", "", 1, events->level[4]},
                 {"level_5", "", "", 1, events->level[5]},
                 {"level_6", "", "", 1, events->level[6]},
                 {"level_7", "", "", 1, events->level[7]},
                 {"currency", (events->args->currency != EMBED_NULL) ? events->args->currency : "", "", 0, 0},
                 {"menu_cancel", "", "", 1, cancels ? menu->cancel : -1},
                 {"menu_cancels", cancels ? "true" : "false", "", 0, 0},
                 {"menu_leaves", leaves ? "true" : "false", "", 0, 0},
                 {"speaks", (events->lines != 0u) ? "true" : "false", "", 0, 0},
                 {"skips", events->skips ? "skip" : "", "", 0, 0}};
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(names) / EMBED_SIZEOF(names[0])); at += 1u)
    {
        if (statement_word_is(word, names[at].name))
        {
            mmgr_line_put(out, names[at].text);
            mmgr_line_put(out, names[at].behind);
            if (names[at].numbered)
            {
                exact_put(out, names[at].number);
            }
            return 1;
        }
    }
    return 0;
}

// the row of `record` with the key `word`, EMBED_NULL for none
static const Reddo2dRule *row_found(const RpgEvents *events, const Reddo2dRuleRecord *record, StatementWord word)
{
    for (unsigned int each = record->first_rule; each < (record->first_rule + record->rules); each += 1u)
    {
        const Reddo2dRule *const rule = &events->rules->rules[each];
        if ((rule->statement == REDDO2D_RULE_ROW) && statement_word_is(word, rule->key))
        {
            return rule;
        }
    }
    return EMBED_NULL;
}

// The value of the command at the row `row`, or the default of the row for none
static StatementWord row_value(const RpgEvents *events, const Reddo2dRule *row)
{
    // a word of a rule is below REDDO2D_RULE_BYTES
    const StatementWord path = {row->member, (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = row->member,
                                                                      .cap = REDDO2D_RULE_BYTES)};
    const StatementWord fallback = {
        row->fallback_word,
        (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = row->fallback_word, .cap = REDDO2D_RULE_BYTES)};
    // a row of a pattern has the number of a group
    const int group = events->grouped ? whole_of(path, -1) : -1;
    const int grouped = (group >= 0) && (group < (int)RPG_GROUPS);
    const StatementWord value = grouped ? events->group[group] : rpg_value(events, events->params, path);
    return ((value.length == 0u) && (row->defaulted != 0u)) ? fallback : value;
}

// The line `body` of a block of `record` onto `out`, with a value in the place of each name
static void line_put(RpgEvents *events, const Reddo2dRuleRecord *record, StatementWord body, VerbaLinea *out)
{
    StatementWord rest = body;
    while (rest.length != 0u)
    {
        const unsigned int apart = until(rest, RULE_KEY_BYTES);
        const StatementWord behind = after(rest, apart);
        // the span lies inside the line
        const unsigned int length = (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = behind.text,
                                                             .cap = behind.length, .other = RULE_KEY_BYTES);
        const StatementWord word = {behind.text, length};
        // a name with no text takes the blank before it away
        const int gone = !events->skips && statement_word_is(word, "skips") && (apart != 0u);
        (void)mmgr_line_put_n(out, rest.text, apart - (gone ? 1u : 0u));
        rest = after(behind, length);
        // the variables of the gold and of the timer are in the game where a line has them
        events->args->used->gold |= statement_word_is(word, "gold") ? 1u : 0u;
        events->args->used->timer |= statement_word_is(word, "timer") ? 1u : 0u;
        events->args->used->party |= statement_word_is(word, "party") ? 1u : 0u;
        for (unsigned int file = 0u; file < REDDO2D_RPGMAKER_FILES; file += 1u)
        {
            events->args->used->files |= statement_word_is(word, reddo2d_rpgmaker_files[file]) ? (1u << file) : 0u;
        }
        // the arrays and the cutscenes of the actors have names that begin so. `actor` alone is the object of an event
        static const char actors[] = "actor";
        events->args->used->actors |= ((length >= EMBED_SIZEOF(actors)) &&
                                       statement_word_is((StatementWord){word.text, EMBED_SIZEOF(actors) - 1u}, actors))
                                          ? 1u
                                          : 0u;
        const Reddo2dRule *const row = row_found(events, record, word);
        if ((row != EMBED_NULL) && (row->until != 0u))
        {
            char number[16];
            VerbaLinea line = mmgr_line_over(number, EMBED_SIZEOF(number));
            mmgr_line_decimal(&line, events->number, 1u);
            // the digits are a few bytes
            const unsigned int digits = (unsigned int)mmgr_line_finish(&line);
            value_put(events, row, (StatementWord){number, digits}, out);
        }
        else if (row != EMBED_NULL)
        {
            value_put(events, row, row_value(events, row), out);
        }
        else if (statement_word_is(word, "lines"))
        {
            lines_put(events, out);
        }
        else if (!named_put(events, word, out))
        {
            (void)mmgr_line_put_n(out, word.text, word.length);
        }
    }
}

// ---- the records ----

// The word `word` of a `begin` as a value onto `out`: that of a row, that of a name with no row, or the word itself
static void asked_put(const RpgEvents *events, const Reddo2dRuleRecord *record, StatementWord word, VerbaLinea *out)
{
    const Reddo2dRule *const row = row_found(events, record, word);
    if (row != EMBED_NULL)
    {
        const StatementWord value = row_value(events, row);
        const char *const said =
            (row->kind == REDDO2D_RULE_WORD) ? table_word(events, row->key, whole_of(value, 0)) : EMBED_NULL;
        if (said != EMBED_NULL)
        {
            mmgr_line_put(out, said);
            return;
        }
        (void)mmgr_line_put_n(out, value.text, value.length);
        return;
    }
    if (!named_put(events, word, out))
    {
        (void)mmgr_line_put_n(out, word.text, word.length);
    }
}

// Whether the words `asked` and `wanted` have the same value. `none` is an empty value, and `some` is one
// that is not empty and not 0
static int value_is(const RpgEvents *events, const Reddo2dRuleRecord *record, StatementWord asked, StatementWord wanted)
{
    char value[RULE_VALUE_BYTES];
    char other[RULE_VALUE_BYTES];
    VerbaLinea line = mmgr_line_over(value, EMBED_SIZEOF(value));
    asked_put(events, record, asked, &line);
    const int whole = mmgr_line_ok(&line);
    // a value past the bound is a long text, which is some value and no number
    const unsigned int length = whole ? (unsigned int)mmgr_line_finish(&line) : 0u;
    const StatementWord held = {value, length};
    const int empty = whole && ((length == 0u) || statement_word_is(held, "none"));
    if (statement_word_is(wanted, "none"))
    {
        return empty;
    }
    if (statement_word_is(wanted, "some"))
    {
        return !empty && !(whole && statement_word_is(held, "0"));
    }
    VerbaLinea second = mmgr_line_over(other, EMBED_SIZEOF(other));
    asked_put(events, record, wanted, &second);
    return whole && (mmgr_line_finish(&second) != 0u) && statement_word_is(held, other);
}

// whether the command has each value of the `begin` with the text `body`
static int begin_holds(const RpgEvents *events, const Reddo2dRuleRecord *record, StatementWord body)
{
    StatementWord words[REDDO2D_WORDS];
    unsigned int count = 0u;
    // the read of the ruleset split the same words, and each name has its value
    int holds = (body.length == 0u) || (statement_words_split(body.text, body.length, words, &count) == REDDO2D_READ);
    for (unsigned int at = 0u; holds && ((at + 1u) < count); at += 2u)
    {
        holds = value_is(events, record, words[at], words[at + 1u]);
    }
    return holds;
}

// The row with an `until` whose name is in a line of the block after the rule `begin`, EMBED_NULL for none
static const Reddo2dRule *range_found(const RpgEvents *events, const Reddo2dRuleRecord *record, unsigned int begin)
{
    const Reddo2dRule *const rules = events->rules->rules;
    for (unsigned int each = begin + 1u; rules[each].statement != REDDO2D_RULE_END; each += 1u)
    {
        StatementWord rest = rules[each].body;
        while (rest.length != 0u)
        {
            rest = after(rest, until(rest, RULE_KEY_BYTES));
            // the span lies inside the line
            const unsigned int length = (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = rest.text,
                                                                 .cap = rest.length, .other = RULE_KEY_BYTES);
            const Reddo2dRule *const row = row_found(events, record, (StatementWord){rest.text, length});
            if ((row != EMBED_NULL) && (row->until != 0u))
            {
                return row;
            }
            rest = after(rest, length);
        }
    }
    return EMBED_NULL;
}

// The last number of the row `row` with an `until`, and its first one into the walk
static int range_begun(RpgEvents *events, const Reddo2dRule *row)
{
    char path[16];
    VerbaLinea line = mmgr_line_over(path, EMBED_SIZEOF(path));
    mmgr_line_decimal(&line, row->until, 1u);
    // the digits are a few bytes
    const unsigned int length = (unsigned int)mmgr_line_finish(&line);
    const int first = whole_of(row_value(events, row), 0);
    // a first number below 0 is no number of a switch
    events->number = (first > 0) ? (unsigned int)first : 0u;
    return whole_of(rpg_value(events, events->params, (StatementWord){path, length}), -1);
}

// The lines of the record `record` onto `out`, with no line end where they are a part of a text. The answer is 1, or 0
// where nothing of it applies
static int record_put(RpgEvents *events, const Reddo2dRuleRecord *record, int inlined, VerbaLinea *out)
{
    int holds = 1;
    int applied = 0;
    unsigned int begins = REDDO2D_NONE;
    int last = 0;
    for (unsigned int each = record->first_rule; each < (record->first_rule + record->rules); each += 1u)
    {
        const Reddo2dRule *const rule = &events->rules->rules[each];
        switch (rule->statement)
        {
        case REDDO2D_RULE_BEGIN: {
            holds = begin_holds(events, record, rule->body);
            const Reddo2dRule *const row = holds ? range_found(events, record, each) : EMBED_NULL;
            begins = (row != EMBED_NULL) ? each : REDDO2D_NONE;
            last = (row != EMBED_NULL) ? range_begun(events, row) : 0;
            // a range that ends before it begins has no number
            applied = holds ? 1 : applied;
            holds = holds && ((row == EMBED_NULL) || ((int)events->number <= last));
            break;
        }
        case REDDO2D_RULE_END:
            // the block comes again for the next number, which is no more than the last one
            if (holds && (begins != REDDO2D_NONE) && ((int)events->number < last))
            {
                events->number += 1u;
                each = begins;
                break;
            }
            begins = REDDO2D_NONE;
            holds = 1;
            break;
        case REDDO2D_RULE_LINE:
            if (holds)
            {
                line_put(events, record, rule->body, out);
                mmgr_line_put(out, inlined ? "" : "\n");
                events->args->used->marks += 1u;
            }
            break;
        case REDDO2D_RULE_ERR:
            if (holds)
            {
                rpg_event_noted(events, (StatementWord){rule->key, (unsigned int)EMBED_CALL(
                                                                       cellul.len, CatenaFinitaCfg, .src = rule->key,
                                                                       .cap = REDDO2D_RULE_BYTES)});
                applied = 1;
            }
            break;
        case REDDO2D_RULE_NOP:
            applied = holds ? 1 : applied;
            break;
        default:
            break;
        }
    }
    return applied;
}

const Reddo2dRule *rpg_row_found(const RpgEvents *events, const Reddo2dRuleRecord *record, StatementWord word)
{
    return row_found(events, record, word);
}

const char *rpg_table_word(const RpgEvents *events, const char *table, int number)
{
    return table_word(events, table, number);
}

void rpg_rule_put(RpgEvents *events, const Reddo2dRuleRecord *record, VerbaLinea *out)
{
    (void)record_put(events, record, 0, out);
}

int rpg_record_put(RpgEvents *events, const char *name, const char *at)
{
    const unsigned int found = EMBED_CALL(reddo2d_rules.record, Reddo2dRulesCfg, .rules_read = events->rules,
                                          .name = name, .at = (at != EMBED_NULL) ? at : "");
    return (found != REDDO2D_NONE) && record_put(events, &events->rules->records[found], 0, events->out);
}

int rpg_number_put(RpgEvents *events, const char *name, unsigned int at)
{
    char word[16];
    VerbaLinea line = mmgr_line_over(word, EMBED_SIZEOF(word));
    mmgr_line_decimal(&line, at, 1u);
    return (mmgr_line_finish(&line) != 0u) && rpg_record_put(events, name, word);
}

// ---- the lines of the names ----

// a line `global <name><number> 0` for each bit of `words`, `count` of them
static void bits_put(VerbaLinea *out, const char *name, const embed_u32 *words, unsigned int count)
{
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        if (((words[at / 32u] >> (at % 32u)) & 1u) != 0u)
        {
            mmgr_line_put(out, "global ");
            mmgr_line_put(out, name);
            mmgr_line_decimal(out, at, 1u);
            mmgr_line_put(out, " 0\n");
        }
    }
}

void reddo2d_rpgmaker_globals_put(const Reddo2dRpgmakerEventCfg *args)
{
    VerbaLinea *const out = &args->text_out->line;
    const Reddo2dRpgmakerUsed *const used = args->used;
    bits_put(out, "s", used->switches, REDDO2D_RPGMAKER_NUMBERS);
    bits_put(out, "v", used->variables, REDDO2D_RPGMAKER_NUMBERS);
    mmgr_line_put(out, (used->gold != 0u) ? "global gold 0\n" : "");
    // the cutscenes of the actors go over the party
    if ((used->party | used->actors) != 0u)
    {
        mmgr_line_put(out, "array party ");
        mmgr_line_put(out, (args->party != EMBED_NULL) ? args->party : "");
        mmgr_line_ch(out, '\n');
    }
    // the timer goes down by one in each step while it runs, as in the script of MZ
    mmgr_line_put(out, (used->timer != 0u)
                           ? "global timer 0\nglobal timer_runs 0\n"
                             "step global.timer_runs.equal(1) global.timer.above(0) global.timer.add(-1)\n"
                           : "");
    for (unsigned int at = 0u; at < (REDDO2D_RPGMAKER_EVENTS * REDDO2D_RPGMAKER_SELVES); at += 1u)
    {
        if (((used->selves[at / 32u] >> (at % 32u)) & 1u) != 0u)
        {
            mmgr_line_put(out, "global m");
            mmgr_line_decimal(out, args->map, 1u);
            mmgr_line_put(out, "_e");
            mmgr_line_decimal(out, at / REDDO2D_RPGMAKER_SELVES, 1u);
            mmgr_line_ch(out, '_');
            // the rest is 0 to 3
            mmgr_line_ch(out, (char)('A' + (int)(at % REDDO2D_RPGMAKER_SELVES)));
            mmgr_line_put(out, " 0\n");
        }
    }
    for (unsigned int at = 0u; at < used->assets_count; at += 1u)
    {
        const Reddo2dRpgmakerAsset *const asset = &used->assets[at];
        if (asset->kind <= REDDO2D_RPGMAKER_SE)
        {
            // a name of an asset is below REDDO2D_CHAIN_BYTES
            const StatementWord name = {
                asset->name,
                (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = asset->name, .cap = REDDO2D_CHAIN_BYTES)};
            mmgr_line_put(out, "sound ");
            asset_put(out, asset->kind, name);
            mmgr_line_put(out, " \"audio/");
            mmgr_line_put(out, s_assets[asset->kind]);
            mmgr_line_ch(out, '/');
            mmgr_line_put(out, asset->name);
            mmgr_line_put(out, ".ogg\"\n");
        }
    }
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_text_export.c: a map text as a file of its program. Each statement goes out as an element, in the lines of the
// writer of Tiled. A line has a blank for each depth, and an element with no body closes itself.
//
// The rows of tiles from the first one to the `end` of their body are one text of numbers. CSV goes out line by line. A
// packed form reads the numbers as the gids of the layer, and packs them (map_data.c)
#include "json_text_internal.h"
#include "map_text_internal.h"
#include "map_words.h"
#include "memoria_operor/memoria_operor.h"
#include "text/messages/messages.h"

// An export. It holds the ruleset and the text. `open` has the element of each open body, as a word of the ruleset or
// of the text, with their count in `depth`. Its cell has the `bodies` that the text has inside each other. `text` is 1
// where the last thing of the open body is a text, whose end tag then follows with no line end.
//
// Then come the size of the last layer or chunk, and the form of the last data with the system of its gzip. `level` is
// the level of the packed tiles. `blanks` is the place of the statements after the root, 0 for none
typedef struct
{
    const Reddo2dRules *rules;
    VerbaLinea *out;
    const CellOwner *owner;
    StatementWord *open;
    unsigned int bodies;
    unsigned int depth;
    int text;
    unsigned int columns;
    unsigned int rows;
    unsigned int encoding;
    unsigned int compression;
    unsigned int system;
    unsigned int level;
    unsigned int blanks;
} MapTextExport;

unsigned int map_text_rules(unsigned int program, const char *version, Reddo2dRules *rules, void **cell,
                            const CellOwner *owner)
{
    static const char *const s_rulesets[] = {"tiled", "starling", "bmfont"};
    unsigned int line = 0u;
    if (program >= (EMBED_SIZEOF(s_rulesets) / EMBED_SIZEOF(s_rulesets[0])))
    {
        return REDDO2D_UNKNOWN;
    }
    char name[REDDO2D_RULE_BYTES];
    const unsigned int named =
        (version != EMBED_NULL) ? map_text_version_name(s_rulesets[program], version, name) : REDDO2D_READ;
    return (named == REDDO2D_READ) ? EMBED_CALL(reddo2d_rules.bundled, Reddo2dRulesCfg,
                                                .name = (version != EMBED_NULL) ? name : s_rulesets[program],
                                                .rules = rules, .owner = owner, .cell_out = cell, .line_out = &line)
                                   : named;
}

StatementWord map_text_doctype(const Reddo2dRules *rules)
{
    const Reddo2dRuleRecord *const record = map_text_record(rules, statement_word_of(map_word_at(MAP_WORD_DOCTYPE)), 0);
    for (unsigned int at = 0u; (record != EMBED_NULL) && (at < record->rules); at += 1u)
    {
        const Reddo2dRule *const rule = &rules->rules[record->first_rule + at];
        if (rule->statement == REDDO2D_RULE_LINE)
        {
            return rule->body;
        }
    }
    return (StatementWord){"", 0u};
}

const Reddo2dRuleRecord *map_text_record(const Reddo2dRules *rules, StatementWord word, int element)
{
    for (unsigned int at = 0u; at < rules->records_count; at += 1u)
    {
        const Reddo2dRuleRecord *const record = &rules->records[at];
        // a table of words is no statement
        const int table = (record->rules != 0u) && (rules->rules[record->first_rule].statement == REDDO2D_RULE_CODE);
        if (!table && statement_word_is(word, element ? record->at : record->name))
        {
            return record;
        }
    }
    return EMBED_NULL;
}

const Reddo2dRule *map_text_row(const Reddo2dRules *rules, const Reddo2dRuleRecord *record, StatementWord word,
                                int attribute)
{
    for (unsigned int at = 0u; (record != EMBED_NULL) && (at < record->rules); at += 1u)
    {
        const Reddo2dRule *const rule = &rules->rules[record->first_rule + at];
        if (statement_word_is(word, attribute ? rule->member : rule->key))
        {
            return rule;
        }
    }
    return EMBED_NULL;
}

unsigned int map_text_root(StatementWord word)
{
    return map_words_code(MAP_WORDS_ROOT, word);
}

unsigned int map_text_rooted(const Reddo2dRules *rules, StatementWord word, int element)
{
    const Reddo2dRuleRecord *const record = map_text_record(rules, word, element);
    unsigned int root = REDDO2D_NONE;
    if (record != EMBED_NULL)
    {
        // the name of a record is a text of the ruleset with a 0 at its end
        const embed_word length =
            EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = record->name, .cap = REDDO2D_RULE_BYTES);
        const StatementWord name = {record->name, (unsigned int)length};
        root = statement_word_is(name, map_word_at(MAP_WORD_ATLAS))  ? REDDO2D_MAP_TEXT_ATLAS
               : statement_word_is(name, map_word_at(MAP_WORD_FONT)) ? REDDO2D_MAP_TEXT_FONT
                                                                     : map_text_root(name);
    }
    return root;
}

int map_text_opens(StatementLine line)
{
    return (line.length > 1u) && (line.text[0] != ';') && !statement_begins(line, map_word_at(MAP_WORD_END)) &&
           statement_word_is((StatementWord){line.text + line.length - 1u, 1u}, MAP_TEXT_BODY) &&
           ((line.text[line.length - 2u] == ' ') || (line.text[line.length - 2u] == '\t'));
}

unsigned int map_text_bodies(const char *text, unsigned int length)
{
    unsigned int open = 0u;
    unsigned int most = 0u;
    unsigned int at = 0u;
    while (at < length)
    {
        const StatementLine line = statement_line(text, length, at);
        open += map_text_opens(line) ? 1u : 0u;
        most = (open > most) ? open : most;
        open -= ((open != 0u) && statement_begins(line, map_word_at(MAP_WORD_END))) ? 1u : 0u;
        at = line.next;
    }
    return most;
}

// the blanks of the depth `depth` onto the file
static void export_depth_put(const MapTextExport *export, unsigned int depth)
{
    mmgr_line_put_columns(export->out, "", depth);
}

unsigned int map_text_level(StatementWord value, unsigned int level)
{
    double number = 0.0;
    const int read = statement_number(value, &number) == REDDO2D_READ;
    return (read && (number >= 1.0) && (number <= 9.0)) ? (unsigned int)number : level;
}

// The values of the statement `words` that the tiles after it need. They are the size of a layer or of a chunk, the
// form of the data, and the level of the map. The answer is REDDO2D_READ, or a refusal of a value
static unsigned int export_sized(MapTextExport *export, const StatementWord *words, unsigned int count)
{
    const int data = statement_word_is(words[0], map_word_at(MAP_WORD_DATA));
    const int sized = statement_word_is(words[0], map_word_at(MAP_WORD_LAYER)) ||
                      statement_word_is(words[0], map_word_at(MAP_WORD_CHUNK));
    StatementWord encoding = {"", 0u};
    StatementWord compression = {"", 0u};
    unsigned int answer = REDDO2D_READ;
    export->system = data ? MAP_TEXT_SYSTEM : export->system;
    for (unsigned int at = 1u; (answer == REDDO2D_READ) && ((at + 1u) < count); at += 2u)
    {
        const StatementWord value = words[at + 1u];
        if (sized && statement_word_is(words[at], map_word_at(MAP_WORD_WIDTH)))
        {
            answer = map_whole(value, MAP_SIDE_MOST, &export->columns);
        }
        else if (sized && statement_word_is(words[at], map_word_at(MAP_WORD_HEIGHT)))
        {
            answer = map_whole(value, MAP_SIDE_MOST, &export->rows);
        }
        else if (data && statement_word_is(words[at], map_word_at(MAP_WORD_SYSTEM)))
        {
            answer = map_whole(value, 255.0, &export->system);
        }
        else if (statement_word_is(words[at], map_word_at(MAP_WORD_COMPRESSIONLEVEL)))
        {
            double level = 0.0;
            answer = statement_number(value, &level);
            // zlib takes a level of its own for a number that is no level
            export->level = map_text_level(value, export->level);
        }
        encoding = statement_word_is(words[at], map_word_at(MAP_WORD_ENCODING)) ? value : encoding;
        compression = statement_word_is(words[at], map_word_at(MAP_WORD_COMPRESSION)) ? value : compression;
    }
    if ((answer == REDDO2D_READ) && data && (encoding.length != 0u))
    {
        answer = map_data_coded(encoding, compression, &export->encoding, &export->compression);
    }
    return answer;
}

// The element of the `count` words `words`, with a body where `body` is 1. The answer is REDDO2D_READ, or a refusal
static unsigned int export_element_put(MapTextExport *export, const StatementWord *words, unsigned int count, int body)
{
    const Reddo2dRuleRecord *const record = map_text_record(export->rules, words[0], 0);
    // the member of a record is a text of the ruleset with a 0 at its end
    const StatementWord named =
        (record != EMBED_NULL)
            ? (StatementWord){record->at, (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = record->at,
                                                                   .cap = REDDO2D_RULE_BYTES)}
            : words[0];
    if ((count % 2u) == 0u)
    {
        return REDDO2D_WORD_COUNT;
    }
    if (body && (export->depth == export->bodies))
    {
        return REDDO2D_TABLE_FULL;
    }
    export_depth_put(export, export->depth);
    mmgr_line_ch(export->out, '<');
    (void)mmgr_line_put_n(export->out, named.text, named.length);
    for (unsigned int at = 1u; at < count; at += 2u)
    {
        const Reddo2dRule *const row = map_text_row(export->rules, record, words[at], 0);
        if (statement_word_is(words[0], map_word_at(MAP_WORD_DATA)) &&
            statement_word_is(words[at], map_word_at(MAP_WORD_SYSTEM)))
        {
            // the system goes into the head of the packed tiles
            continue;
        }
        mmgr_line_ch(export->out, ' ');
        (void)mmgr_line_put_n(export->out, words[at].text, (row != EMBED_NULL) ? 0u : words[at].length);
        mmgr_line_put(export->out, (row != EMBED_NULL) ? row->member : "");
        mmgr_line_put(export->out, "=\"");
        (void)mmgr_line_put_n(export->out, words[at + 1u].text, words[at + 1u].length);
        mmgr_line_ch(export->out, '"');
    }
    mmgr_line_put(export->out, body ? ">" : "/>\n");
    if (body)
    {
        export->open[export->depth] = named;
        export->depth += 1u;
    }
    export->text = body;
    return export_sized(export, words, count);
}

// the end tag of the last open body. A body with no text has a line of its own for the tag
static void export_body_ended(MapTextExport *export)
{
    export->depth -= 1u;
    if (!export->text)
    {
        export_depth_put(export, export->depth);
    }
    mmgr_line_put(export->out, "</");
    (void)mmgr_line_put_n(export->out, export->open[export->depth].text, export->open[export->depth].length);
    mmgr_line_put(export->out, ">\n");
    export->text = 0;
}

// the rows `rows` of numbers as CSV, a line for each of them
static void export_csv_put(const MapTextExport *export, StatementWord rows)
{
    unsigned int at = 0u;
    int first = 1;
    while (at < rows.length)
    {
        const StatementLine line = statement_line(rows.text, rows.length, at);
        unsigned int place = 0u;
        if (line.length != 0u)
        {
            mmgr_line_put(export->out, first ? "\n" : ",\n");
            first = 0;
        }
        // a number is a step, and a span jumps over the blanks between two of them
        while (place < line.length)
        {
            const unsigned int number =
                (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = line.text + place,
                                         .cap = line.length - place, .other = MAP_CSV_BETWEEN);
            (void)mmgr_line_put_n(export->out, line.text + place, number);
            place += number;
            place += (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = line.text + place,
                                              .cap = line.length - place, .other = MAP_CSV_BETWEEN);
            mmgr_line_put(export->out, (place < line.length) ? "," : "");
        }
        at = line.next;
    }
    mmgr_line_ch(export->out, '\n');
}

// The rows `rows` of numbers as the packed tiles of the last layer or chunk. The statements `lines` can keep the bytes
// of the file for them (map_text_packed.c). The answer is REDDO2D_READ, or a refusal of the tiles
static unsigned int export_packed_put(const MapTextExport *export, StatementWord rows, StatementWord lines)
{
    const unsigned long long places = (unsigned long long)export->columns * export->rows;
    if ((places == 0ULL) || (places >= REDDO2D_NONE))
    {
        return REDDO2D_RANGE;
    }
    embed_u32 *const gids = (embed_u32 *)g_platform_guard->temporary_buf_alloc(
        (embed_word)(places * EMBED_SIZEOF(embed_u32)), export->owner);
    if (gids == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    // the bound above holds the places inside an unsigned int
    const unsigned int count = (unsigned int)places;
    unsigned int answer = map_gids_read(rows, REDDO2D_MAP_CSV, REDDO2D_MAP_PLAIN, gids, count, export->owner);
    const MapPacked packed = {.gids = gids,
                              .places = count,
                              .compression = export->compression,
                              .level = export->level,
                              .system = export->system,
                              .owner = export->owner};
    int kept = 0;
    // the writer of Tiled has these blanks at each depth
    mmgr_line_put(export->out, "\n   ");
    answer = (answer == REDDO2D_READ) ? map_packed_lines_kept(&packed, lines, export->out, &kept) : answer;
    const int packs = (answer == REDDO2D_READ) && !kept;
    const unsigned long long room = map_packed_bound(&packed);
    char *const cell =
        packs ? (char *)g_platform_guard->temporary_buf_alloc((embed_word)room, export->owner) : EMBED_NULL;
    unsigned long long length = 0ULL;
    if (packs)
    {
        answer = (cell != EMBED_NULL) ? map_packed_put(&packed, cell, room, &length) : REDDO2D_NO_CELL;
    }
    if (cell != EMBED_NULL)
    {
        (void)mmgr_line_put_n(export->out, cell, (answer == REDDO2D_READ) ? (embed_word)length : 0u);
        g_platform_guard->buf_release(cell, export->owner);
    }
    mmgr_line_put(export->out, "\n  ");
    g_platform_guard->buf_release(gids, export->owner);
    return answer;
}

// The rows of tiles from the line `first` up to the `end` of their body, in the form of their data. The place of that
// `end` goes into `next`. The answer is REDDO2D_READ, or a refusal
static unsigned int export_tiles_put(MapTextExport *export, const Reddo2dMapTextCfg *args, StatementLine first,
                                     unsigned int *next)
{
    unsigned int at = first.at;
    StatementLine line = first;
    const char *const word =
        (export->rules->words_count != 0u) ? export->rules->words[0].words[MAP_TEXT_PACKED] : EMBED_NULL;
    unsigned int past = 0u;
    while ((at < args->length) && !statement_begins(line, map_word_at(MAP_WORD_END)))
    {
        past = ((past == 0u) && (word != EMBED_NULL) && statement_begins(line, word)) ? at : past;
        at = line.next;
        line = statement_line(args->text, args->length, at);
    }
    *next = at;
    export->text = 1;
    // the kept bytes of the file come after the rows
    past = (past != 0u) ? past : at;
    const StatementWord rows = {args->text + first.at, past - first.at};
    if (export->encoding == REDDO2D_MAP_CSV)
    {
        export_csv_put(export, rows);
        return REDDO2D_READ;
    }
    return export_packed_put(export, rows, (StatementWord){args->text + past, at - past});
}

// The note `id` on the line `line` of the text of `args`, which has words that are no part of the map
static void past_noted(const Reddo2dMapTextCfg *args, const char *id, StatementLine line)
{
    VerbaLinea *const notes = &args->notes_out->line;
    const Reddo2dXml text = {.text = args->text, .length = args->length};
    mmgr_line_decimal(notes, EMBED_CALL(reddo2d_xml.line, Reddo2dXmlCfg, .xml_read = &text, .at = line.at), 1u);
    mmgr_line_put(notes, ": ");
    command_line_message_put(&(MessageCfg){.id = id,
                                           .out = notes,
                                           .names = (const char *const[]){"name"},
                                           .values = (const char *const[]){line.text},
                                           .sizes = (const unsigned long long[]){line.length},
                                           .count = 1u});
    mmgr_line_ch(notes, '\n');
}

void map_past_noted(const Reddo2dMapTextCfg *args)
{
    const char *const end = map_word_at(MAP_WORD_END);
    unsigned int depth = 0u;
    unsigned int at = 0u;
    int rooted = 0;
    // the text of a JSON file has a head, and its statements for the blanks come before the root
    int headed = 0;
    while ((args->notes_out != EMBED_NULL) && (at < args->length))
    {
        const StatementLine line = statement_line(args->text, args->length, at);
        const int said = (line.length != 0u) && (line.text[0] != ';');
        const int ends = (depth != 0u) && statement_begins(line, end);
        const unsigned int word = statement_line_word(line).length;
        // the blanks after the word lie inside the line
        const unsigned int more = word + (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = line.text + word,
                                                                  .cap = line.length - word, .other = " \t\r");
        if (ends && (more < line.length) && (line.text[more] != ';'))
        {
            past_noted(args, "reddo2d.note.after-end", line);
        }
        if (rooted && said && (depth == 0u) && (headed || !map_past_root(line)))
        {
            past_noted(args, "reddo2d.note.after-root", line);
        }
        depth += map_text_opens(line) ? 1u : 0u;
        depth -= ends ? 1u : 0u;
        const int head = (depth == 0u) && !rooted && statement_begins(line, JSON_FORMAT);
        headed = headed || head;
        rooted = rooted || (said && !ends && !head && !map_past_root(line) &&
                            !statement_begins(line, map_word_at(MAP_WORD_DOCTYPE)));
        at = line.next;
    }
}

// The statement of the line `line`, whose words are `words`, `count` of them. The answer is REDDO2D_READ, or a refusal
static unsigned int export_statement_put(MapTextExport *export, const StatementWord *words, unsigned int count,
                                         unsigned int *lines)
{
    const int marked =
        (count > 1u) && statement_word_is(words[count - 1u], MAP_TEXT_BODY) && (words[count - 1u].text[-1] != '"');
    if (statement_word_is(words[0], map_word_at(MAP_WORD_END)))
    {
        if (export->depth == 0u)
        {
            return REDDO2D_UNKNOWN;
        }
        export_body_ended(export);
        return REDDO2D_READ;
    }
    if (statement_word_is(words[0], map_word_at(MAP_WORD_LINE)))
    {
        if ((export->depth == 0u) || (count != 2u))
        {
            return (count != 2u) ? REDDO2D_WORD_COUNT : REDDO2D_UNKNOWN;
        }
        // a line end parts two lines of one text
        mmgr_line_put(export->out, (*lines != 0u) ? "\n" : "");
        (void)mmgr_line_put_n(export->out, words[1].text, words[1].length);
        *lines += 1u;
        return REDDO2D_READ;
    }
    // an element after the tag of its body begins a line of its own
    mmgr_line_put(export->out, ((export->depth != 0u) && export->text) ? "\n" : "");
    export->text = 0;
    return export_element_put(export, words, marked ? (count - 1u) : count, marked);
}

// The text of `args` from its root on, statement by statement. The answer is REDDO2D_READ, or a refusal
static unsigned int export_text_put(MapTextExport *export, const Reddo2dMapTextCfg *args, StatementRoom *room,
                                    unsigned int *refused_at)
{
    unsigned int answer = REDDO2D_READ;
    unsigned int root = REDDO2D_NONE;
    unsigned int lines = 0u;
    unsigned int at = 0u;
    while ((answer == REDDO2D_READ) && (at < args->length))
    {
        const StatementLine line = statement_line(args->text, args->length, at);
        *refused_at = line.at;
        at = line.next;
        if ((export->depth == 0u) && (root != REDDO2D_NONE) && map_past_root(line))
        {
            // the statements from here on give the bytes between the words of the file
            export->blanks = (export->blanks != 0u) ? export->blanks : line.at;
            continue;
        }
        if ((export->depth == 0u) && (root != REDDO2D_NONE))
        {
            continue;
        }
        const int number = (line.length != 0u) &&
                           (EMBED_CALL(cellul.digit, CatenaFinitaCfg, .src = line.text, .at = 0u) != EMBED_FALSE);
        if (number)
        {
            answer = (export->depth != 0u) ? export_tiles_put(export, args, line, &at) : REDDO2D_UNKNOWN;
            continue;
        }
        unsigned int count = 0u;
        answer = statement_room_split(room, line.text, line.length, &count);
        const StatementWord *const words = room->words;
        if ((answer != REDDO2D_READ) || (count == 0u) || (words[0].text[0] == ';'))
        {
            continue;
        }
        if ((root == REDDO2D_NONE) && statement_word_is(words[0], map_word_at(MAP_WORD_DOCTYPE)))
        {
            const StatementWord own = map_text_doctype(export->rules);
            (void)mmgr_line_put_n(export->out, own.text, own.length);
            mmgr_line_ch(export->out, '\n');
            continue;
        }
        if (export->depth == 0u)
        {
            // the first statement is the root, and what comes after its end is no part of the map
            const unsigned int found = map_text_rooted(export->rules, words[0], 0);
            answer = (found == REDDO2D_NONE) ? REDDO2D_NO_HEAD : REDDO2D_READ;
            root = found;
        }
        lines = statement_word_is(words[0], map_word_at(MAP_WORD_LINE)) ? lines : 0u;
        answer = (answer == REDDO2D_READ) ? export_statement_put(export, words, count, &lines) : answer;
    }
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    *refused_at = args->length;
    if (args->root_out != EMBED_NULL)
    {
        *args->root_out = root;
    }
    return (root == REDDO2D_NONE) ? REDDO2D_NO_HEAD : ((export->depth != 0u) ? REDDO2D_MARKUP : REDDO2D_READ);
}

// The file on the text of `args` from the byte `from` on, with the bytes that the statements at `blanks` give. The
// answer is REDDO2D_READ, or REDDO2D_NO_CELL
static unsigned int export_blanks_put(const Reddo2dMapTextCfg *args, unsigned long long from, unsigned int blanks)
{
    PlatformText laid;
    const char *const made = platform_text_bytes(args->text_out);
    if (made == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    platform_text_begun(&laid, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    // the file is below REDDO2D_FILE_BYTES, its bound
    const StatementWord statements = {args->text + blanks, args->length - blanks};
    map_blanks_put(statements, (StatementWord){made + from, (unsigned int)(platform_text_size(args->text_out) - from)},
                   &laid.line);
    const char *const bytes = platform_text_bytes(&laid);
    if (bytes != EMBED_NULL)
    {
        platform_text_cut(args->text_out, from);
        // the text is below REDDO2D_FILE_BYTES, which a size holds
        (void)mmgr_line_put_n(&args->text_out->line, bytes, (embed_word)platform_text_size(&laid));
    }
    platform_text_ended(&laid);
    return (bytes != EMBED_NULL) ? REDDO2D_READ : REDDO2D_NO_CELL;
}

unsigned int map_text_export(const Reddo2dMapTextCfg *args)
{
    const unsigned long long from = (args->out == EMBED_NULL) ? platform_text_size(args->text_out) : 0ULL;
    Reddo2dRules rules;
    void *cell = EMBED_NULL;
    unsigned int refused_at = 0u;
    *args->line_out = 0u;
    unsigned int answer =
        map_words_ready() ? map_text_rules(args->program, EMBED_NULL, &rules, &cell, args->owner) : REDDO2D_UNKNOWN;
    if (answer == REDDO2D_READ)
    {
        MapTextExport export;
        EMBED_CALL(memor.set, MemoriaCfg, .dst = &export, .val = 0, .bytes = EMBED_SIZEOF(export));
        export.rules = &rules;
        export.out = (args->out != EMBED_NULL) ? args->out : &args->text_out->line;
        export.owner = args->owner;
        export.level = MAP_PACKED_LEVEL;
        StatementRoom room = {.words = EMBED_NULL, .room = 0u, .owner = args->owner};
        export.bodies = map_text_bodies(args->text, args->length);
        // a cell has one body at least, and thus EMBED_NULL is a refusal alone
        export.open = (StatementWord *)g_platform_guard->temporary_buf_alloc(
            ((unsigned long long)export.bodies + 1ULL) * EMBED_SIZEOF(StatementWord), args->owner);
        mmgr_line_put(export.out, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
        answer = (export.open != EMBED_NULL) ? export_text_put(&export, args, &room, &refused_at) : REDDO2D_NO_CELL;
        statement_room_ended(&room);
        if (export.open != EMBED_NULL)
        {
            g_platform_guard->buf_release(export.open, args->owner);
        }
        if ((answer == REDDO2D_READ) && (export.blanks != 0u))
        {
            answer = (args->out == EMBED_NULL) ? export_blanks_put(args, from, export.blanks) : REDDO2D_UNKNOWN;
        }
        answer =
            ((answer == REDDO2D_READ) && args->keeps && (args->out == EMBED_NULL)) ? map_kept_put(args, from) : answer;
        answer = ((answer == REDDO2D_READ) && !mmgr_line_ok(export.out)) ? REDDO2D_TOO_LARGE : answer;
    }
    if (answer != REDDO2D_READ)
    {
        const Reddo2dXml text = {.text = args->text, .length = args->length};
        *args->line_out = EMBED_CALL(reddo2d_xml.line, Reddo2dXmlCfg, .xml_read = &text, .at = refused_at);
    }
    if (cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(cell, args->owner);
    }
    return answer;
}

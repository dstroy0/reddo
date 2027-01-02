// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_text_import.c: a file of Tiled as a map text. The walk goes over the nodes of the file in their order. A node
// whose parent is not the open one closes each body up to that parent.
//
// A value keeps the bytes of the file, with its entities. A double quote becomes an entity, and thus each value fits
// the quotes of a word. The export has the bare quote again (map_text_blank.c). The tiles of a layer come out of their
// packed form, a line for each row of the layer
#include "map_text_internal.h"
#include "memoria_operor/memoria_operor.h"
#include "text/messages/messages.h"

// An import: the parse of the file, the ruleset, the texts, and the node of the last read for the line of a refusal.
// `level` is the level of the packed tiles that the map names, and `system` is that of the last data
typedef struct
{
    const Reddo2dXml *xml;
    const MapSource *source;
    const Reddo2dRules *rules;
    VerbaLinea *out;
    PlatformText *notes;
    const CellOwner *owner;
    unsigned int node;
    unsigned int level;
    unsigned int system;
} MapTextImport;

// the bytes of the piece `piece` of the file as a word
static StatementWord import_word(const MapTextImport *import, Reddo2dXmlPiece piece)
{
    return (StatementWord){import->xml->text + piece.at, piece.length};
}

// a note on the word `word` at the line of the node `node`
static void import_noted(const MapTextImport *import, unsigned int node, const char *text, StatementWord word)
{
    if (import->notes == EMBED_NULL)
    {
        return;
    }
    VerbaLinea *const notes = &import->notes->line;
    mmgr_line_decimal(notes, map_line(import->source, node), 1u);
    mmgr_line_put(notes, ": ");
    command_line_message_put(&(MessageCfg){.id = text,
                                           .out = notes,
                                           .names = (const char *const[]){"name"},
                                           .values = (const char *const[]){word.text},
                                           .sizes = (const unsigned long long[]){word.length},
                                           .count = 1u});
    mmgr_line_ch(notes, '\n');
}

// The value `value` onto the line, in double quotes where it is empty or has a blank, or where it is the mark of a
// body. The answer is REDDO2D_READ, or REDDO2D_UNKNOWN for a value with a line end in it
static unsigned int import_value_put(const MapTextImport *import, StatementWord value)
{
    const embed_word plain =
        EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = value.text, .cap = value.length, .other = "\r\n");
    const embed_word whole =
        EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = value.text, .cap = value.length, .other = " \t,()");
    const int quoted = (value.length == 0u) || (whole != value.length) || statement_word_is(value, MAP_TEXT_BODY);
    mmgr_line_ch(import->out, ' ');
    (void)mmgr_line_put_n(import->out, "\"", quoted ? 1u : 0u);
    map_bare_put(import->out, value);
    (void)mmgr_line_put_n(import->out, "\"", quoted ? 1u : 0u);
    return (plain == value.length) ? REDDO2D_READ : REDDO2D_UNKNOWN;
}

// the depth `depth` of a statement as blanks onto the line
static void import_depth_put(const MapTextImport *import, unsigned int depth)
{
    static const char s_blank[] = "                                                                ";
    const unsigned int most = (unsigned int)(EMBED_SIZEOF(s_blank) - 1u);
    const unsigned int blanks = 2u * depth;
    (void)mmgr_line_put_n(import->out, s_blank, (blanks < most) ? blanks : most);
}

// The system of a gzip file, the tenth byte of its head, of the base64 `data` into `system`. The answer is
// REDDO2D_READ, or REDDO2D_NUMBER for data that does not read
static unsigned int import_system_read(StatementWord data, unsigned int *system)
{
    // 16 characters give 12 bytes
    unsigned char head[MAP_TEXT_GZIP_HEAD];
    const embed_word blanks =
        EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = data.text, .cap = data.length, .other = " \t\r\n");
    if ((data.length - blanks) < 16u)
    {
        return REDDO2D_NUMBER;
    }
    // a char and an unsigned char have the same bytes
    const long long read = base64_decode(&(EngineBytesRequest){.in = (const unsigned char *)data.text + blanks,
                                                               .in_bytes = 16u,
                                                               .out = head,
                                                               .out_capacity = EMBED_SIZEOF(head)});
    *system = head[9];
    return (read == (long long)EMBED_SIZEOF(head)) ? REDDO2D_READ : REDDO2D_NUMBER;
}

// The rows of the numbers `data` of CSV, a line for each line of the file
static void import_csv_put(const MapTextImport *import, StatementWord data, unsigned int depth)
{
    unsigned int at = 0u;
    while (at < data.length)
    {
        const StatementLine line = statement_line(data.text, data.length, at);
        unsigned int place = 0u;
        if (line.length != 0u)
        {
            import_depth_put(import, depth);
        }
        // a number is a step, and a span jumps over the bytes between two of them
        while (place < line.length)
        {
            const unsigned int number =
                (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = line.text + place,
                                         .cap = line.length - place, .other = MAP_CSV_BETWEEN);
            (void)mmgr_line_put_n(import->out, line.text + place, number);
            place += number;
            place += (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = line.text + place,
                                              .cap = line.length - place, .other = MAP_CSV_BETWEEN);
            mmgr_line_put(import->out, (place < line.length) ? " " : "\n");
        }
        at = line.next;
    }
}

// The rows of the packed tiles `data` of `columns` by `rows` tiles. The answer is REDDO2D_READ, or a refusal of the
// tiles
static unsigned int import_packed_put(const MapTextImport *import, StatementWord data, unsigned int compression,
                                      unsigned int columns, unsigned int rows, unsigned int depth)
{
    const unsigned long long places = (unsigned long long)columns * rows;
    if ((places == 0ULL) || (places > REDDO2D_MAP_PLACES))
    {
        return REDDO2D_RANGE;
    }
    embed_u32 *const gids = (embed_u32 *)g_platform_guard->temporary_buf_alloc(
        (embed_word)(places * EMBED_SIZEOF(embed_u32)), import->owner);
    if (gids == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    // the bound above holds the places inside an unsigned int
    unsigned int answer =
        map_gids_read(data, REDDO2D_MAP_BASE64, compression, gids, (unsigned int)places, import->owner);
    for (unsigned int row = 0u; (answer == REDDO2D_READ) && (row < rows); row += 1u)
    {
        import_depth_put(import, depth);
        for (unsigned int column = 0u; column < columns; column += 1u)
        {
            mmgr_line_put(import->out, (column != 0u) ? " " : "");
            mmgr_line_decimal(import->out, gids[(row * columns) + column], 1u);
        }
        mmgr_line_ch(import->out, '\n');
    }
    if ((answer == REDDO2D_READ) && (import->rules->words_count != 0u))
    {
        answer = map_packed_lines_put(&(MapPacked){.gids = gids,
                                                   .places = (unsigned int)places,
                                                   .compression = compression,
                                                   .level = import->level,
                                                   .system = import->system,
                                                   .owner = import->owner},
                                      data, import->rules->words[0].words[MAP_TEXT_PACKED], 2u * depth, import->out);
    }
    g_platform_guard->buf_release(gids, import->owner);
    return answer;
}

// The text of the node `node` as the tiles of the element `data`, whose size the element `sized` gives. The answer is
// REDDO2D_READ, or a refusal
static unsigned int import_tiles_put(const MapTextImport *import, unsigned int node, unsigned int data,
                                     unsigned int sized, unsigned int depth)
{
    unsigned int encoding = 0u;
    unsigned int compression = 0u;
    unsigned int columns = 0u;
    unsigned int rows = 0u;
    const StatementWord text = import_word(import, import->xml->nodes[node].text);
    unsigned int answer = map_data_coded(map_word(import->source, data, "encoding"),
                                         map_word(import->source, data, "compression"), &encoding, &compression);
    answer = (answer == REDDO2D_READ) ? map_whole(map_word(import->source, sized, "width"), 65535.0, &columns) : answer;
    answer = (answer == REDDO2D_READ) ? map_whole(map_word(import->source, sized, "height"), 65535.0, &rows) : answer;
    if ((answer != REDDO2D_READ) || (encoding == REDDO2D_MAP_CSV))
    {
        if (answer == REDDO2D_READ)
        {
            import_csv_put(import, text, depth);
        }
        return answer;
    }
    return import_packed_put(import, text, compression, columns, rows, depth);
}

// The text of the node `node` as lines of `line`, a statement for each line of the text. The answer is as for a value
static unsigned int import_lines_put(const MapTextImport *import, unsigned int node, unsigned int depth)
{
    const StatementWord text = import_word(import, import->xml->nodes[node].text);
    unsigned int answer = REDDO2D_READ;
    unsigned int at = 0u;
    int more = 1;
    while (more && (answer == REDDO2D_READ))
    {
        const embed_word length =
            EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text.text + at, .cap = text.length - at, .other = "\n");
        // the line lies inside the text of the file
        const StatementWord line = {text.text + at, (unsigned int)length};
        import_depth_put(import, depth);
        mmgr_line_put(import->out, MAP_TEXT_LINE);
        answer = import_value_put(import, line);
        mmgr_line_ch(import->out, '\n');
        at += line.length + 1u;
        more = at <= text.length;
    }
    return answer;
}

// The element `node` as a statement: its word, and each attribute as a key with its value. The answer is REDDO2D_READ,
// or a refusal
static unsigned int import_element_put(const MapTextImport *import, unsigned int node, unsigned int depth)
{
    const Reddo2dXmlNode *const element = &import->xml->nodes[node];
    const StatementWord name = import_word(import, element->name);
    const Reddo2dRuleRecord *const record = map_text_record(import->rules, name, 1);
    unsigned int answer = REDDO2D_READ;
    import_depth_put(import, depth);
    if (record == EMBED_NULL)
    {
        import_noted(import, node, "reddo2d.note.unknown-element", name);
        (void)mmgr_line_put_n(import->out, name.text, name.length);
    }
    else
    {
        mmgr_line_put(import->out, record->name);
    }
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < element->attributes); at += 1u)
    {
        const Reddo2dXmlAttribute *const attribute = &import->xml->attributes[element->first_attribute + at];
        const StatementWord key = import_word(import, attribute->name);
        const Reddo2dRule *const row = map_text_row(import->rules, record, key, 1);
        mmgr_line_ch(import->out, ' ');
        if (row == EMBED_NULL)
        {
            // an element with no record gave its note above
            if (record != EMBED_NULL)
            {
                import_noted(import, node, "reddo2d.note.unknown-attribute", key);
            }
            (void)mmgr_line_put_n(import->out, key.text, key.length);
        }
        else
        {
            mmgr_line_put(import->out, row->key);
        }
        answer = import_value_put(import, import_word(import, attribute->value));
    }
    return answer;
}

// The system of the gzip data inside the element `node` as the key `system`, where it is not the one of an export. The
// first chunk of an infinite map gives that of each. The answer is REDDO2D_READ, or a refusal
static unsigned int import_packed_keyed(MapTextImport *import, unsigned int node)
{
    const Reddo2dXmlNode *const nodes = import->xml->nodes;
    if (!statement_word_is(import_word(import, nodes[node].name), "data") ||
        !statement_word_is(map_word(import->source, node, "compression"), "gzip"))
    {
        import->system = MAP_TEXT_SYSTEM;
        return REDDO2D_READ;
    }
    unsigned int text = node + 1u;
    while ((text < nodes[node].end) && (nodes[text].kind != REDDO2D_XML_TEXT))
    {
        text += 1u;
    }
    unsigned int system = MAP_TEXT_SYSTEM;
    const unsigned int answer =
        (text < nodes[node].end) ? import_system_read(import_word(import, nodes[text].text), &system) : REDDO2D_READ;
    import->system = system;
    if ((answer == REDDO2D_READ) && (system != MAP_TEXT_SYSTEM))
    {
        mmgr_line_put(import->out, " " MAP_TEXT_SYSTEM_KEY " ");
        mmgr_line_decimal(import->out, system, 1u);
    }
    return answer;
}

// The text of the node `node`: the tiles of a layer or of a chunk, or the lines of a text. The answer is REDDO2D_READ,
// or a refusal
static unsigned int import_text_put(const MapTextImport *import, unsigned int node, unsigned int depth)
{
    const Reddo2dXmlNode *const nodes = import->xml->nodes;
    const unsigned int parent = nodes[node].parent;
    const unsigned int above = (parent != REDDO2D_NONE) ? nodes[parent].parent : REDDO2D_NONE;
    const int held = above != REDDO2D_NONE;
    const int chunk = held && statement_word_is(import_word(import, nodes[parent].name), "chunk");
    const int data = held && statement_word_is(import_word(import, nodes[parent].name), "data") &&
                     statement_word_is(import_word(import, nodes[above].name), "layer");
    if (!chunk && !data)
    {
        return import_lines_put(import, node, depth);
    }
    // a chunk has a size of its own, and its data has the encoding
    return import_tiles_put(import, node, chunk ? above : parent, chunk ? parent : above, depth);
}

// Whether the element `node` has an end tag. An element with nothing in it can have one, and its statement then has an
// empty body. The parse found the end of the tag, and it is after the last attribute
static int import_tag_open(const MapTextImport *import, unsigned int node)
{
    const Reddo2dXmlNode *const element = &import->xml->nodes[node];
    const int bare = element->attributes == 0u;
    const Reddo2dXmlPiece last =
        bare ? element->name : import->xml->attributes[element->first_attribute + element->attributes - 1u].value;
    // the quote of a value comes before the end of the tag
    const unsigned int from = last.at + last.length + (bare ? 0u : 1u);
    const embed_word blanks = EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = import->xml->text + from,
                                         .cap = import->xml->length - from, .other = " \t\r\n");
    return ((from + blanks) < import->xml->length) && (import->xml->text[from + blanks] == '>');
}

// Each node of the file as its statement. The answer is REDDO2D_READ, or a refusal at `node` of the import
static unsigned int import_nodes_put(MapTextImport *import)
{
    const Reddo2dXmlNode *const nodes = import->xml->nodes;
    unsigned int open = REDDO2D_NONE;
    unsigned int answer = REDDO2D_READ;
    for (unsigned int node = 0u; (answer == REDDO2D_READ) && (node <= import->xml->nodes_count); node += 1u)
    {
        const unsigned int parent = (node < import->xml->nodes_count) ? nodes[node].parent : REDDO2D_NONE;
        while (open != parent)
        {
            // each open body lies inside the parent of the node, as the nodes come in the order of the file
            import_depth_put(import, nodes[open].depth);
            mmgr_line_put(import->out, MAP_TEXT_END "\n");
            open = nodes[open].parent;
        }
        if (node == import->xml->nodes_count)
        {
            continue;
        }
        import->node = node;
        if (nodes[node].kind == REDDO2D_XML_TEXT)
        {
            answer = import_text_put(import, node, nodes[node].depth);
            continue;
        }
        answer = import_element_put(import, node, nodes[node].depth);
        answer = (answer == REDDO2D_READ) ? import_packed_keyed(import, node) : answer;
        const int body = (nodes[node].end > (node + 1u)) || import_tag_open(import, node);
        mmgr_line_put(import->out, body ? " " MAP_TEXT_BODY "\n" : "\n");
        open = body ? node : open;
    }
    return answer;
}

// The export of the text that `args` has from the byte `from` on, onto `again`. The answer is 1 where it gives each
// byte of the file
static int import_trip_is(const Reddo2dMapTextCfg *args, unsigned long long from, PlatformText *again)
{
    unsigned int line = 0u;
    const char *const text = platform_text_bytes(args->text_out);
    platform_text_reset(again);
    if (text == EMBED_NULL)
    {
        return 0;
    }
    // the text is below REDDO2D_FILE_BYTES, its bound
    const unsigned int length = (unsigned int)(platform_text_size(args->text_out) - from);
    const unsigned int answer =
        EMBED_CALL(reddo2d_map_text_exported, Reddo2dMapTextCfg, .text = text + from, .length = length,
                   .program = args->program, .text_out = again, .owner = args->owner, .line_out = &line);
    const char *const bytes = platform_text_bytes(again);
    return (answer == REDDO2D_READ) && (bytes != EMBED_NULL) && (platform_text_size(again) == args->length) &&
           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = bytes, .other = args->text, .bytes = args->length) == 0);
}

// The statements for the bytes between the words of the file onto the text of `args`, where its export has others. A
// note goes out where the export does not give each byte of the file with them too. The answer is REDDO2D_READ, or
// REDDO2D_NO_CELL
static unsigned int import_trip_kept(const Reddo2dMapTextCfg *args, unsigned long long from)
{
    PlatformText again;
    platform_text_begun(&again, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    int same = import_trip_is(args, from, &again);
    const char *const made = platform_text_bytes(&again);
    const unsigned int answer = (made != EMBED_NULL) ? REDDO2D_READ : REDDO2D_NO_CELL;
    if ((answer == REDDO2D_READ) && !same)
    {
        const unsigned long long whole = platform_text_size(args->text_out);
        // the export is below REDDO2D_FILE_BYTES, its bound
        const StatementWord back = {made, (unsigned int)platform_text_size(&again)};
        same = map_blanks_found((StatementWord){args->text, args->length}, back, &args->text_out->line) &&
               import_trip_is(args, from, &again);
        if (!same)
        {
            platform_text_cut(args->text_out, whole);
        }
    }
    if ((answer == REDDO2D_READ) && !same && (args->notes_out != EMBED_NULL))
    {
        mmgr_line_put(&args->notes_out->line, "0: ");
        mmgr_line_put(&args->notes_out->line, command_line_message("reddo2d.note.bytes-differ"));
        mmgr_line_ch(&args->notes_out->line, '\n');
    }
    platform_text_ended(&again);
    return answer;
}

unsigned int map_text_import(const Reddo2dMapTextCfg *args)
{
    const unsigned long long from = platform_text_size(args->text_out);
    MapParse parse;
    Reddo2dRules rules;
    void *cell = EMBED_NULL;
    *args->line_out = 0u;
    unsigned int answer = map_parsed(args->text, args->length, &parse, args->owner, args->line_out);
    answer = ((answer == REDDO2D_READ) && (parse.source.kind != REDDO2D_MAP_TMX)) ? REDDO2D_UNKNOWN : answer;
    if (answer == REDDO2D_READ)
    {
        answer = map_text_rules(args->program, EMBED_NULL, &rules, &cell, args->owner);
    }
    if (answer == REDDO2D_READ)
    {
        MapTextImport import = {.xml = &parse.xml,
                                .source = &parse.source,
                                .rules = &rules,
                                .out = &args->text_out->line,
                                .notes = args->notes_out,
                                .owner = args->owner,
                                .system = MAP_TEXT_SYSTEM};
        import.level = map_text_level(map_word(&parse.source, 0u, "compressionlevel"), MAP_PACKED_LEVEL);
        // the reader passes over the DOCTYPE, and a file of an early Tiled has one before its root
        const embed_word before = (parse.xml.nodes_count != 0u) ? parse.xml.nodes[0].at : 0u;
        const int typed =
            EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = args->text, .cap = before, .other = MAP_TEXT_DOCTYPE_FILE,
                       .other_len = EMBED_SIZEOF(MAP_TEXT_DOCTYPE_FILE) - 1u) != EMBED_NULL;
        mmgr_line_put(import.out, typed ? MAP_TEXT_DOCTYPE "\n" : "");
        const int rooted = (parse.xml.nodes_count != 0u) &&
                           (map_text_rooted(&rules, import_word(&import, parse.xml.nodes[0].name), 1) != REDDO2D_NONE);
        answer = rooted ? import_nodes_put(&import) : REDDO2D_UNKNOWN;
        *args->line_out = (answer != REDDO2D_READ) ? map_line(&parse.source, import.node) : 0u;
    }
    map_parse_ended(&parse, args->owner);
    if (cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(cell, args->owner);
    }
    answer = ((answer == REDDO2D_READ) && !mmgr_line_ok(&args->text_out->line)) ? REDDO2D_TOO_LARGE : answer;
    return (answer == REDDO2D_READ) ? import_trip_kept(args, from) : answer;
}

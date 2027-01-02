// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_text_import.c: a file of Tiled as a map text. The walk goes over the nodes of the file in their order. A node
// whose parent is not the open one closes each body up to that parent.
//
// A value keeps the bytes of the file, with its entities. A double quote becomes an entity, and thus each value fits
// the quotes of a word. The export has the bare quote again (map_text_blank.c). The tiles of a layer come out of their
// packed form, a line for each row of the layer
#include "map_carry.h"
#include "map_text_internal.h"
#include "map_words.h"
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

// the count of the bytes of the line end that `text` begins with, 0 for none
static unsigned int import_line_end(StatementWord text)
{
    const int back = (text.length != 0u) && (text.text[0] == '\r');
    const unsigned int feed = back ? 1u : 0u;
    return feed + (((feed < text.length) && (text.text[feed] == '\n')) ? 1u : 0u);
}

// Whether the value `value` needs double quotes: it is empty, it has a blank or a line end, or it is the mark of a body
static int import_quoted(StatementWord value)
{
    const embed_word whole =
        EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = value.text, .cap = value.length, .other = " \t\r\n,()");
    return (value.length == 0u) || (whole != value.length) || statement_word_is(value, MAP_TEXT_BODY);
}

// The value `value` of an attribute onto the line. A line end in it is a blank for each reader of XML (XML 1.0, 3.3.3)
void map_value_put(VerbaLinea *out, StatementWord value)
{
    const int quoted = import_quoted(value);
    unsigned int at = 0u;
    mmgr_line_put(out, quoted ? " \"" : " ");
    while (at < value.length)
    {
        // the span lies inside the value
        const unsigned int plain = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = value.text + at,
                                                            .cap = value.length - at, .other = "\r\n");
        map_bare_put(out, (StatementWord){value.text + at, plain});
        at += plain;
        mmgr_line_put(out, (at < value.length) ? " " : "");
        at += import_line_end((StatementWord){value.text + at, value.length - at});
    }
    mmgr_line_put(out, quoted ? "\"" : "");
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
    if ((places == 0ULL) || (places >= REDDO2D_NONE))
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
            mmgr_line_decimal(import->out, gids[((embed_word)row * columns) + column], 1u);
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
    unsigned int answer = map_data_coded(map_word(import->source, data, MAP_WORD_ENCODING),
                                         map_word(import->source, data, MAP_WORD_COMPRESSION), &encoding, &compression);
    answer = (answer == REDDO2D_READ)
                 ? map_whole(map_word(import->source, sized, MAP_WORD_WIDTH), MAP_SIDE_MOST, &columns)
                 : answer;
    answer = (answer == REDDO2D_READ)
                 ? map_whole(map_word(import->source, sized, MAP_WORD_HEIGHT), MAP_SIDE_MOST, &rows)
                 : answer;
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

// whether the node before the text `node` is a text of the same element, as with CDATA next to a text
static int import_text_follows(const MapTextImport *import, unsigned int node)
{
    const Reddo2dXmlNode *const nodes = import->xml->nodes;
    return (node != 0u) && (node < import->xml->nodes_count) && (nodes[node].kind == REDDO2D_XML_TEXT) &&
           (nodes[node - 1u].kind == REDDO2D_XML_TEXT) && (nodes[node - 1u].parent == nodes[node].parent);
}

// The next part of a text from the byte `at` of the file on, into `part`, with `at` past it. A comment is no part.
// CDATA is a part of its own, with 1 into `cdata`. The answer is 0 at a tag
static int import_part_next(const MapTextImport *import, unsigned int *at, StatementWord *part, int *cdata)
{
    static const struct
    {
        const char *opens;
        const char *closes;
    } s_marks[] = {{"<![CDATA[", "]]>"}, {"<!--", "-->"}, {"<?", "?>"}};
    const char *const text = import->xml->text;
    while (*at < import->xml->length)
    {
        const char *const from = text + *at;
        const embed_word left = import->xml->length - *at;
        if (from[0] != '<')
        {
            // the part lies inside the file
            const unsigned int length =
                (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = from, .cap = left, .other = "<");
            *part = (StatementWord){from, length};
            *cdata = 0;
            *at += length;
            return 1;
        }
        unsigned int mark = 0u;
        embed_word front = 0u;
        for (; mark < (EMBED_SIZEOF(s_marks) / EMBED_SIZEOF(s_marks[0])); mark += 1u)
        {
            front = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = s_marks[mark].opens, .cap = REDDO2D_RULE_BYTES);
            if ((front <= left) &&
                (EMBED_CALL(memor.cmp, MemoriaCfg, .src = from, .other = s_marks[mark].opens, .bytes = front) == 0))
            {
                break;
            }
        }
        if (mark == (EMBED_SIZEOF(s_marks) / EMBED_SIZEOF(s_marks[0])))
        {
            return 0;
        }
        const embed_word back =
            EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = s_marks[mark].closes, .cap = REDDO2D_RULE_BYTES);
        const char *const close = EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = from + front, .cap = left - front,
                                             .other = s_marks[mark].closes, .other_len = back, .other_cap = back);
        if (close == EMBED_NULL)
        {
            return 0;
        }
        // each place lies inside the file, whose length is an unsigned int
        *at = (unsigned int)((close + back) - text);
        if (mark == 0u)
        {
            *part = (StatementWord){from + front, (unsigned int)(close - (from + front))};
            *cdata = 1;
            return 1;
        }
    }
    return 0;
}

// The text that has the node `node`, as lines of `line`, a statement for each line of the text. The bytes of CDATA are
// the text itself, and each mark of XML in them becomes an entity
static void import_lines_put(const MapTextImport *import, unsigned int node, unsigned int depth)
{
    unsigned int from = import->xml->nodes[node].text_at;
    StatementWord text = {"", 0u};
    unsigned int parts = 0u;
    int cdata = 0;
    int marked = 0;
    int begun = 0;
    int quoted = 0;
    while (import_part_next(import, &from, &text, &cdata))
    {
        parts += 1u;
        marked = marked || cdata;
    }
    from = import->xml->nodes[node].text_at;
    while (import_part_next(import, &from, &text, &cdata))
    {
        unsigned int at = 0u;
        int ends = 1;
        while (ends)
        {
            const embed_word length = EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text.text + at,
                                                 .cap = text.length - at, .other = "\r\n");
            // the line lies inside the text of the file
            const StatementWord line = {text.text + at, (unsigned int)length};
            if (!begun)
            {
                quoted = (parts > 1u) || marked || import_quoted(line);
                import_depth_put(import, depth);
                mmgr_line_put(import->out, map_word_at(MAP_WORD_LINE));
                mmgr_line_put(import->out, quoted ? " \"" : " ");
            }
            if (cdata)
            {
                map_carry_escaped_put(import->out, line);
            }
            else
            {
                map_bare_put(import->out, line);
            }
            at += line.length;
            const unsigned int end = import_line_end((StatementWord){text.text + at, text.length - at});
            ends = end != 0u;
            mmgr_line_put(import->out, ends ? (quoted ? "\"\n" : "\n") : "");
            begun = !ends;
            at += end;
        }
    }
    mmgr_line_put(import->out, quoted ? "\"\n" : "\n");
}

// the element `node` as a statement: its word, and each attribute as a key with its value
static void import_element_put(const MapTextImport *import, unsigned int node, unsigned int depth)
{
    const Reddo2dXmlNode *const element = &import->xml->nodes[node];
    const StatementWord name = import_word(import, element->name);
    const Reddo2dRuleRecord *const record = map_text_record(import->rules, name, 1);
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
    for (unsigned int at = 0u; at < element->attributes; at += 1u)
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
        map_value_put(import->out, import_word(import, attribute->value));
    }
}

// The system of the gzip data inside the element `node` as the key `system`, where it is not the one of an export. The
// first chunk of an infinite map gives that of each. The answer is REDDO2D_READ, or a refusal
static unsigned int import_packed_keyed(MapTextImport *import, unsigned int node)
{
    const Reddo2dXmlNode *const nodes = import->xml->nodes;
    if (!statement_word_is(import_word(import, nodes[node].name), map_word_at(MAP_WORD_DATA)) ||
        !statement_word_is(map_word(import->source, node, MAP_WORD_COMPRESSION), map_word_at(MAP_WORD_GZIP)))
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
        mmgr_line_ch(import->out, ' ');
        mmgr_line_put(import->out, map_word_at(MAP_WORD_SYSTEM));
        mmgr_line_ch(import->out, ' ');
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
    const int chunk = held && statement_word_is(import_word(import, nodes[parent].name), map_word_at(MAP_WORD_CHUNK));
    const int data = held && statement_word_is(import_word(import, nodes[parent].name), map_word_at(MAP_WORD_DATA)) &&
                     statement_word_is(import_word(import, nodes[above].name), map_word_at(MAP_WORD_LAYER));
    if (!chunk && !data)
    {
        if (!import_text_follows(import, node))
        {
            import_lines_put(import, node, depth);
        }
        return REDDO2D_READ;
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
            mmgr_line_put(import->out, map_word_at(MAP_WORD_END));
            mmgr_line_ch(import->out, '\n');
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
        import_element_put(import, node, nodes[node].depth);
        answer = import_packed_keyed(import, node);
        const int body = (nodes[node].end > (node + 1u)) || import_tag_open(import, node);
        mmgr_line_put(import->out, body ? " " MAP_TEXT_BODY "\n" : "\n");
        open = body ? node : open;
    }
    return answer;
}

// Whether the export of the text that `args` has from the byte `from` on gives each byte of the file
static int import_trip_same(const Reddo2dMapTextCfg *args, unsigned long long from)
{
    const char *const text = platform_text_bytes(args->text_out);
    // the text is below REDDO2D_FILE_BYTES, its bound
    return (text != EMBED_NULL) &&
           EMBED_CALL(reddo2d_map_text_export_gives, Reddo2dMapTextCfg, .text = text + from,
                      .length = (unsigned int)(platform_text_size(args->text_out) - from), .program = args->program,
                      .file = args->text, .file_length = args->length, .owner = args->owner);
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

// The statements for the bytes between the words of the file onto the text of `args`, where its export has others.
// A note goes out where the export does not give each byte of it. The answer is REDDO2D_READ, or REDDO2D_NO_CELL
static unsigned int import_trip_kept(const Reddo2dMapTextCfg *args, unsigned long long from)
{
    PlatformText again;
    // the export of most files gives each byte again, and then there is nothing to keep
    if (import_trip_same(args, from))
    {
        return REDDO2D_READ;
    }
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
    const int whole = args->out == EMBED_NULL;
    const unsigned long long from = whole ? platform_text_size(args->text_out) : 0ULL;
    Reddo2dKept comment;
    int taken = 0;
    *args->line_out = 0u;
    if (!whole && map_kept_split((StatementWord){args->text, args->length}, &comment))
    {
        return REDDO2D_UNKNOWN;
    }
    const unsigned int kept = (whole && map_words_ready()) ? map_kept_import(args, &taken) : REDDO2D_READ;
    if (taken)
    {
        *args->line_out = 0u;
        return kept;
    }
    MapParse parse;
    Reddo2dRules rules;
    void *cell = EMBED_NULL;
    *args->line_out = 0u;
    unsigned int answer = map_parsed(args->text, args->length, &parse, args->owner, args->line_out);
    const int ready = (parse.source.kind == REDDO2D_MAP_TMX) && map_words_ready();
    answer = ((answer == REDDO2D_READ) && !ready) ? REDDO2D_UNKNOWN : answer;
    if (answer == REDDO2D_READ)
    {
        answer = map_text_rules(args->program, EMBED_NULL, &rules, &cell, args->owner);
    }
    if (answer == REDDO2D_READ)
    {
        MapTextImport import = {.xml = &parse.xml,
                                .source = &parse.source,
                                .rules = &rules,
                                .out = whole ? &args->text_out->line : args->out,
                                .notes = args->notes_out,
                                .owner = args->owner,
                                .system = MAP_TEXT_SYSTEM};
        import.level = map_text_level(map_word(&parse.source, 0u, MAP_WORD_COMPRESSIONLEVEL), MAP_PACKED_LEVEL);
        // the reader passes over the DOCTYPE, and a file of an early Tiled has one before its root
        const embed_word before = (parse.xml.nodes_count != 0u) ? parse.xml.nodes[0].at : 0u;
        const StatementWord doctype = map_text_doctype(&rules);
        const int typed =
            (doctype.length != 0u) &&
            (EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = args->text, .cap = before, .other = doctype.text,
                        .other_len = doctype.length, .other_cap = doctype.length) != EMBED_NULL);
        mmgr_line_put(import.out, typed ? map_word_at(MAP_WORD_DOCTYPE) : "");
        mmgr_line_put(import.out, typed ? "\n" : "");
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
    answer = ((answer == REDDO2D_READ) && !mmgr_line_ok(whole ? &args->text_out->line : args->out)) ? REDDO2D_TOO_LARGE
                                                                                                    : answer;
    return ((answer == REDDO2D_READ) && whole) ? import_trip_kept(args, from) : answer;
}

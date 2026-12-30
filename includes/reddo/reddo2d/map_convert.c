// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_convert.c: a level of LDtk as a map text of Tiled, and the start of the conversion of a room of GameMaker
// (map_convert_room.c). The text goes into its tree (json_text_internal.h), and the
// read takes each value by its key in the ruleset. Thus no name of a member of LDtk is here.
//
// The layers go as in the exporter to Tiled in the sources of LDtk. Its first layer is the top one,
// and that of Tiled is the bottom one. The tiles of one place lie on each other in the order of the file
#include "map_convert.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "map_carry.h"
#include "map_convert_internal.h"
#include "memoria_operor/memoria_operor.h"

// the bits of a tile of LDtk: a flip across, and one down
#define CONVERT_ACROSS 1u
#define CONVERT_DOWN 2u
// the values of a layer at most, and the size of a tile of a level with no layer
#define CONVERT_COLORS 1024u
#define CONVERT_SIZE 16u

unsigned int convert_member(const Convert *convert, unsigned int at, const char *key)
{
    const JsonNode *const nodes = convert->tree->nodes;
    unsigned int found = REDDO2D_NONE;
    for (unsigned int child = at + 1u; (found == REDDO2D_NONE) && (child < nodes[at].next); child = nodes[child].next)
    {
        const Reddo2dRule *const rule = nodes[child].rule;
        if ((rule != EMBED_NULL) && (rule->kind == REDDO2D_JSON_FLAT) && (nodes[child].kind == JSON_OBJECT))
        {
            // the members of a flat object go with those of the object that holds it
            found = convert_member(convert, child, key);
            continue;
        }
        const int is = (rule != EMBED_NULL) && EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = rule->key, .other = key,
                                                          .cap = REDDO2D_RULE_BYTES);
        found = is ? child : found;
    }
    return found;
}

// the text of the key `key` in the object at `at`, empty for none and for `null`
StatementWord convert_text(const Convert *convert, unsigned int at, const char *key)
{
    const unsigned int member = convert_member(convert, at, key);
    const StatementWord none = {"", 0u};
    const JsonNode *const node = (member != REDDO2D_NONE) ? &convert->tree->nodes[member] : EMBED_NULL;
    // a reference is an object whose first member is its name
    const int named = (node != EMBED_NULL) && (node->kind == JSON_OBJECT) && (node->count != 0u) &&
                      json_word_is(node[1].key, "name") && (node[1].kind == JSON_STRING);
    const StatementWord text = (node != EMBED_NULL) ? (named ? node[1].text : node->text) : none;
    return json_word_is(text, "null") ? none : text;
}

StatementWord convert_word(const char *text)
{
    // a path and a word of a ruleset are below REDDO2D_MAP_PATH_BYTES
    return (StatementWord){
        text, (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = REDDO2D_MAP_PATH_BYTES)};
}

// The number at the place `which` of the key `key` in the object at `at`, `other` for none. A list has more than one
double convert_number(const Convert *convert, unsigned int at, const char *key, unsigned int which, double other)
{
    const StatementWord text = convert_text(convert, at, key);
    unsigned int place = 0u;
    StatementWord word = json_number_next(text, &place);
    for (unsigned int each = 0u; each < which; each += 1u)
    {
        word = json_number_next(text, &place);
    }
    double number = other;
    return ((word.length != 0u) && (statement_number(word, &number) == REDDO2D_READ)) ? number : other;
}

// the number of the key `key` as a count, 0 for one that is no count
unsigned int convert_count(const Convert *convert, unsigned int at, const char *key)
{
    const double number = convert_number(convert, at, key, 0u, 0.0);
    // the comparisons come first, and thus the cast holds the number
    return ((number >= 0.0) && (number <= 1048576.0)) ? (unsigned int)number : 0u;
}

// The key `key` with the text `text` onto the map. The text goes in quotes, and a bracket of XML as its entity
void convert_text_put(const Convert *convert, const char *key, StatementWord text)
{
    unsigned int at = 0u;
    mmgr_line_ch(convert->out, ' ');
    mmgr_line_put(convert->out, key);
    mmgr_line_put(convert->out, " \"");
    while (at < text.length)
    {
        // the span lies inside the text
        const unsigned int plain = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = text.text + at,
                                                            .cap = text.length - at, .other = "<");
        (void)mmgr_line_put_n(convert->out, text.text + at, plain);
        at += plain;
        mmgr_line_put(convert->out, (at < text.length) ? "&lt;" : "");
        at += (at < text.length) ? 1u : 0u;
    }
    mmgr_line_ch(convert->out, '"');
}

// the key `key` with the number `number` onto the map
void convert_number_put(const Convert *convert, const char *key, double number)
{
    mmgr_line_ch(convert->out, ' ');
    mmgr_line_put(convert->out, key);
    mmgr_line_ch(convert->out, ' ');
    mmgr_line_general(convert->out, number, 9u, 0u, EMBED_FALSE);
}

// a note of the thing `name` onto the notes: `<name>: <text>`
void convert_noted(const Convert *convert, StatementWord name, const char *text)
{
    if (convert->notes != EMBED_NULL)
    {
        (void)mmgr_line_put_n(&convert->notes->line, name.text, name.length);
        mmgr_line_put(&convert->notes->line, ": ");
        mmgr_line_put(&convert->notes->line, text);
        mmgr_line_ch(&convert->notes->line, '\n');
    }
}

void convert_traced(Convert *convert, unsigned int kind, unsigned int id, const ConvertTrace *from)
{
    if ((convert->trace != EMBED_NULL) && (convert->trace_count < convert->trace_room))
    {
        convert->trace[convert->trace_count] = (ConvertTrace){id, from->node, from->layer, from->part, kind};
    }
    convert->trace_count += 1u;
}

int convert_file_loaded(const Convert *convert, const char *path, unsigned int program, ConvertFile *file)
{
    char *bytes = EMBED_NULL;
    embed_word size = 0u;
    unsigned int root = 0u;
    unsigned int line = 0u;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = file, .val = 0, .bytes = EMBED_SIZEOF(*file));
    platform_text_begun(&file->text, REDDO2D_FILE_BYTES, platform_owner_place(convert->args->owner),
                        PLATFORM_TIER_MOVABLE);
    const int loaded =
        (convert->args->file != EMBED_NULL) && convert->args->file(convert->args->context, path, &bytes, &size);
    // the caller loads a file below REDDO2D_FILE_BYTES, which an unsigned int holds
    Reddo2dJsonTextCfg json = {.text = bytes,
                               .length = (unsigned int)size,
                               .program = program,
                               .text_out = &file->text,
                               .owner = convert->args->owner,
                               .root_out = &root,
                               .line_out = &line};
    int read = loaded && (reddo2d_json_text.imported(&json) == REDDO2D_READ);
    if (bytes != EMBED_NULL)
    {
        g_platform_guard->buf_release(bytes, convert->args->owner);
    }
    json.text = read ? platform_text_bytes(&file->text) : EMBED_NULL;
    json.length = (unsigned int)platform_text_size(&file->text);
    read = (json.text != EMBED_NULL) && (json_text_built(&json, &file->built) == REDDO2D_READ);
    file->read = read;
    return read;
}

void convert_file_ended(const Convert *convert, ConvertFile *file)
{
    if (file->read)
    {
        json_text_built_ended(&file->built, convert->args->owner);
    }
    platform_text_ended(&file->text);
}

// the conversion that has the definitions of the project
static const Convert *convert_project(const Convert *convert)
{
    return (convert->defs != EMBED_NULL) ? convert->defs : convert;
}

unsigned int convert_value_place(const Convert *convert, const ConvertTileset *tileset, double value)
{
    const Convert *const own = convert_project(convert);
    const JsonNode *const nodes = own->tree->nodes;
    unsigned int place = 0u;
    for (unsigned int at = tileset->values + 1u; at < nodes[tileset->values].next; at = nodes[at].next)
    {
        if (convert_number(own, at, "value", 0u, -1.0) == value)
        {
            return place;
        }
        place += 1u;
    }
    return REDDO2D_NONE;
}

const ConvertTileset *convert_value_tileset(const Convert *convert, unsigned int at)
{
    const double uid = convert_number(convert, at, "layerDefUid", 0u, -1.0);
    const ConvertTileset *found = EMBED_NULL;
    for (unsigned int each = 0u; each < convert->tilesets_count; each += 1u)
    {
        const int is = (convert->tilesets[each].values != 0u) && (convert->tilesets[each].uid == uid);
        found = is ? &convert->tilesets[each] : found;
    }
    return found;
}

// The first gid after the tilesets of the map
static unsigned int convert_gid_next(const Convert *convert)
{
    const ConvertTileset *const last =
        (convert->tilesets_count != 0u) ? &convert->tilesets[convert->tilesets_count - 1u] : EMBED_NULL;
    return (last != EMBED_NULL) ? (last->first + last->count) : 1u;
}

// The colors of the values of each layer of the project as a tileset, with an image from the caller. The answer is
// REDDO2D_READ, or REDDO2D_TOO_LARGE for more than a map holds
static unsigned int convert_values(Convert *convert)
{
    const JsonNode *const nodes = convert->tree->nodes;
    const unsigned int defs = convert_member(convert, 0u, "defs");
    const unsigned int list = (defs != REDDO2D_NONE) ? convert_member(convert, defs, "layers") : REDDO2D_NONE;
    const int some = (convert->args->values != EMBED_NULL) && (list != REDDO2D_NONE);
    for (unsigned int at = some ? (list + 1u) : 0u; some && (at < nodes[list].next); at = nodes[at].next)
    {
        embed_u32 colors[CONVERT_COLORS];
        char image[REDDO2D_MAP_PATH_BYTES];
        const unsigned int values = convert_member(convert, at, "intGridValues");
        const unsigned int size = convert_count(convert, at, "gridSize");
        const unsigned int count =
            ((values != REDDO2D_NONE) && (nodes[values].kind == JSON_LIST)) ? nodes[values].count : 0u;
        if ((count == 0u) || (size == 0u))
        {
            continue;
        }
        const StatementWord name = convert_text(convert, at, "identifier");
        const unsigned int first = convert_gid_next(convert);
        if ((convert->tilesets_count == MAP_CARRY_TILESETS) || (count > CONVERT_COLORS) ||
            ((first + count) > REDDO2D_MAP_GID))
        {
            return REDDO2D_TOO_LARGE;
        }
        unsigned int each = 0u;
        for (unsigned int value = values + 1u; value < nodes[values].next; value = nodes[value].next)
        {
            const StatementWord color = convert_text(convert, value, "color");
            const unsigned int sharp = ((color.length != 0u) && (color.text[0] == '#')) ? 1u : 0u;
            const StatementWord digits = {color.text + sharp, color.length - sharp};
            double number = 0.0;
            const int read = (digits.length == 6u) && (statement_color(digits, 6u, &number) == REDDO2D_READ);
            // 6 hex digits are 24 bits
            colors[each] = 0xff000000u | (read ? (embed_u32)number : 0u);
            each += 1u;
        }
        VerbaLinea line = mmgr_line_over(image, EMBED_SIZEOF(image));
        mmgr_line_put(&line, convert->args->values);
        mmgr_line_ch(&line, '.');
        (void)mmgr_line_put_n(&line, name.text, name.length);
        mmgr_line_put(&line, ".png");
        const StatementWord source = {image, (unsigned int)mmgr_line_finish(&line)};
        const int written = (convert->args->level != 0u) || (convert->args->picture == EMBED_NULL) ||
                            convert->args->picture(convert->args->context, image, colors, count, size);
        if ((source.length == 0u) || !written)
        {
            return REDDO2D_UNWRITTEN;
        }
        convert->tilesets[convert->tilesets_count] =
            (ConvertTileset){.uid = convert_number(convert, at, "uid", 0u, -1.0),
                             .name = name,
                             .first = first,
                             .size = size,
                             .down = size,
                             .count = count,
                             .values = values};
        convert->tilesets_count += 1u;
        mmgr_line_put(convert->out, "  tileset");
        convert_number_put(convert, "firstgid", (double)first);
        convert_text_put(convert, "name", name);
        mmgr_line_put(convert->out, " class values");
        convert_number_put(convert, "tilewidth", (double)size);
        convert_number_put(convert, "tileheight", (double)size);
        convert_number_put(convert, "tilecount", (double)count);
        convert_number_put(convert, "columns", (double)count);
        mmgr_line_put(convert->out, " :\n    image");
        convert_text_put(convert, "source", source);
        convert_number_put(convert, "width", (double)size * count);
        convert_number_put(convert, "height", (double)size);
        mmgr_line_put(convert->out, "\n  end\n");
    }
    return REDDO2D_READ;
}

// The tilesets of the project onto the map, each with its image. The answer is REDDO2D_READ, or REDDO2D_TOO_LARGE for
// more than a map holds
static unsigned int convert_tilesets(Convert *convert)
{
    const JsonNode *const nodes = convert->tree->nodes;
    const unsigned int defs = convert_member(convert, 0u, "defs");
    const unsigned int list = (defs != REDDO2D_NONE) ? convert_member(convert, defs, "tilesets") : REDDO2D_NONE;
    unsigned int first = 1u;
    for (unsigned int at = (list != REDDO2D_NONE) ? (list + 1u) : 0u; (list != REDDO2D_NONE) && (at < nodes[list].next);
         at = nodes[at].next)
    {
        const StatementWord name = convert_text(convert, at, "name");
        const StatementWord image = convert_text(convert, at, "image");
        const unsigned int size = convert_count(convert, at, "tilewidth");
        // an early version gives no count of columns and rows, and the size of the image has them
        const unsigned int whole = (size != 0u) ? size : 1u;
        const unsigned int own_columns = convert_count(convert, at, "columns");
        const unsigned int own_rows = convert_count(convert, at, "rows");
        const unsigned int columns =
            (own_columns != 0u) ? own_columns : ((convert_count(convert, at, "imagewidth") + whole - 1u) / whole);
        const unsigned int rows =
            (own_rows != 0u) ? own_rows : ((convert_count(convert, at, "imageheight") + whole - 1u) / whole);
        if ((image.length == 0u) || (size == 0u) || (columns == 0u) || (rows == 0u))
        {
            convert_noted(convert, name, "a tileset with no image of its own stays out");
            continue;
        }
        const unsigned int spacing = convert_count(convert, at, "spacing");
        const unsigned int margin = convert_count(convert, at, "margin");
        const unsigned int across = convert_count(convert, at, "imagewidth") + spacing;
        const unsigned int fit = (across > margin) ? ((across - margin) / (size + spacing)) : 0u;
        // a project with no size of the image has its own count alone
        const unsigned int wide = ((fit != 0u) && (fit < columns)) ? fit : columns;
        const unsigned long long tiles = (unsigned long long)wide * rows;
        if ((convert->tilesets_count == MAP_CARRY_TILESETS) || ((first + tiles) > REDDO2D_MAP_GID))
        {
            return REDDO2D_TOO_LARGE;
        }
        convert->tilesets[convert->tilesets_count] =
            (ConvertTileset){convert_number(convert, at, "uid", 0u, -1.0), name, first, size, size, 0u, 0u};
        // the comparison above holds the count
        ConvertTileset *const own = &convert->tilesets[convert->tilesets_count];
        own->count = (unsigned int)tiles;
        own->columns = columns;
        own->wide = wide;
        own->spacing = spacing;
        own->margin = margin;
        convert->tilesets_count += 1u;
        mmgr_line_put(convert->out, "  tileset");
        convert_number_put(convert, "firstgid", (double)first);
        convert_text_put(convert, "name", name);
        convert_number_put(convert, "tilewidth", (double)size);
        convert_number_put(convert, "tileheight", (double)size);
        convert_number_put(convert, "spacing", convert_number(convert, at, "spacing", 0u, 0.0));
        convert_number_put(convert, "margin", convert_number(convert, at, "margin", 0u, 0.0));
        convert_number_put(convert, "tilecount", (double)tiles);
        convert_number_put(convert, "columns", (double)wide);
        mmgr_line_put(convert->out, " :\n    image");
        convert_text_put(convert, "source", image);
        convert_number_put(convert, "width", convert_number(convert, at, "imagewidth", 0u, 0.0));
        convert_number_put(convert, "height", convert_number(convert, at, "imageheight", 0u, 0.0));
        mmgr_line_put(convert->out, "\n  end\n");
        // the comparison above holds the gid below REDDO2D_MAP_GID
        first += (unsigned int)tiles;
    }
    return REDDO2D_READ;
}

const ConvertTileset *convert_tileset(const Convert *convert, unsigned int at)
{
    const double uid = convert_number(convert, at, "tileset", 0u, -1.0);
    const ConvertTileset *found = EMBED_NULL;
    for (unsigned int each = 0u; each < convert->tilesets_count; each += 1u)
    {
        const int is = (convert->tilesets[each].values == 0u) && (convert->tilesets[each].uid == uid);
        found = is ? &convert->tilesets[each] : found;
    }
    return found;
}

// The gid of the tile at `at` of the tileset `tileset`, with its flips. A tile in a column that Tiled does not have
// gives 0
static embed_u32 convert_gid(const Convert *convert, unsigned int at, const ConvertTileset *tileset)
{
    const unsigned int flips = convert_count(convert, at, "flip");
    const unsigned int tile = convert_count(convert, at, "tile");
    const unsigned int column = tile % tileset->columns;
    if (column >= tileset->wide)
    {
        return 0u;
    }
    return (tileset->first + ((tile / tileset->columns) * tileset->wide) + column) |
           (((flips & CONVERT_ACROSS) != 0u) ? REDDO2D_MAP_FLIP_ACROSS : 0u) |
           (((flips & CONVERT_DOWN) != 0u) ? REDDO2D_MAP_FLIP_DOWN : 0u);
}

// The part of the move of the view that the layer at `at` takes, by the key `key` of its definition. LDtk has 0 for a
// layer that moves with the level, and Tiled has 1
static double convert_parallax(const Convert *convert, unsigned int at, const char *key)
{
    const Convert *const defs = (convert->defs != EMBED_NULL) ? convert->defs : convert;
    const JsonNode *const nodes = defs->tree->nodes;
    const double uid = convert_number(convert, at, "layerDefUid", 0u, -1.0);
    const unsigned int root = convert_member(defs, 0u, "defs");
    const unsigned int list = (root != REDDO2D_NONE) ? convert_member(defs, root, "layers") : REDDO2D_NONE;
    double factor = 0.0;
    for (unsigned int each = (list != REDDO2D_NONE) ? (list + 1u) : 0u;
         (list != REDDO2D_NONE) && (each < nodes[list].next); each = nodes[each].next)
    {
        factor =
            (convert_number(defs, each, "uid", 0u, -2.0) == uid) ? convert_number(defs, each, key, 0u, 0.0) : factor;
    }
    return 1.0 - factor;
}

// The head of the layer at `at` as the statement `word`, with the class `kind`, empty for none. With `hidden` the layer
// does not show
static void convert_head_put(Convert *convert, unsigned int at, const char *word, const char *kind, int hidden)
{
    mmgr_line_put(convert->out, "  ");
    mmgr_line_put(convert->out, word);
    convert_number_put(convert, "id", (double)convert->layer);
    convert->layer += 1u;
    convert_text_put(convert, "name", convert_text(convert, at, "name"));
    mmgr_line_put(convert->out, (kind[0] != '\0') ? " class " : "");
    mmgr_line_put(convert->out, kind);
    const double opacity = convert_number(convert, at, "opacity", 0u, 1.0);
    if (opacity != 1.0)
    {
        convert_number_put(convert, "opacity", opacity);
    }
    if (hidden || json_word_is(convert_text(convert, at, "visible"), "false"))
    {
        mmgr_line_put(convert->out, " visible 0");
    }
    const double across = convert_number(convert, at, "offsetx", 0u, 0.0);
    const double down = convert_number(convert, at, "offsety", 0u, 0.0);
    if ((across != 0.0) || (down != 0.0))
    {
        convert_number_put(convert, "offsetx", across);
        convert_number_put(convert, "offsety", down);
    }
    static const char *const s_parallax[][2] = {{"parallaxFactorX", "parallaxx"}, {"parallaxFactorY", "parallaxy"}};
    for (unsigned int each = 0u; each < 2u; each += 1u)
    {
        const double part = convert_parallax(convert, at, s_parallax[each][0]);
        if (part != 1.0)
        {
            convert_number_put(convert, s_parallax[each][1], part);
        }
    }
}

unsigned int convert_place(const Convert *convert, unsigned int at, unsigned int size, unsigned int columns,
                           unsigned int rows)
{
    const double x = convert_number(convert, at, "at", 0u, -1.0);
    const double y = convert_number(convert, at, "at", 1u, -1.0);
    if ((size == 0u) || (x < 0.0) || (y < 0.0) || (x >= ((double)columns * size)) || (y >= ((double)rows * size)))
    {
        return REDDO2D_NONE;
    }
    // the comparisons come first, and thus each cast holds the place
    const unsigned int across = (unsigned int)x;
    const unsigned int down = (unsigned int)y;
    return (((across % size) == 0u) && ((down % size) == 0u)) ? (((down / size) * columns) + (across / size))
                                                              : REDDO2D_NONE;
}

// The tile `gid` of the tileset `tileset` with its top left at `x` and `y`, as an object. An object of a tile has its
// place at its bottom left
static void convert_tile_object_put(Convert *convert, embed_u32 gid, const ConvertTileset *tileset, double x, double y)
{
    mmgr_line_put(convert->out, "    object");
    convert_number_put(convert, "id", (double)convert->object);
    convert->object += 1u;
    mmgr_line_put(convert->out, " gid ");
    mmgr_line_decimal(convert->out, gid, 1u);
    convert_number_put(convert, "x", x);
    convert_number_put(convert, "y", y + tileset->size);
    convert_number_put(convert, "width", (double)tileset->size);
    convert_number_put(convert, "height", (double)tileset->size);
    mmgr_line_ch(convert->out, '\n');
}

// The tiles of the list at `list` that are not on the grid, as objects with a gid. With `all` each tile goes there, as
// those of a layer with another size of tile
static void convert_loose_put(Convert *convert, unsigned int at, unsigned int list, const ConvertTileset *tileset,
                              unsigned int columns, unsigned int rows, int all)
{
    const JsonNode *const nodes = convert->tree->nodes;
    int open = 0;
    for (unsigned int tile = list + 1u; tile < nodes[list].next; tile = nodes[tile].next)
    {
        if (!all && (convert_place(convert, tile, convert->grid, columns, rows) != REDDO2D_NONE))
        {
            continue;
        }
        if (!open)
        {
            convert_traced(convert, CONVERT_LOOSE, convert->layer, &(ConvertTrace){.node = list, .layer = at});
            convert_head_put(convert, at, "objectgroup", "tiles", 0);
            mmgr_line_put(convert->out, " :\n");
            open = 1;
        }
        convert_traced(convert, CONVERT_TILE, convert->object, &(ConvertTrace){.node = tile, .layer = at});
        convert_tile_object_put(convert, convert_gid(convert, tile, tileset), tileset,
                                convert_number(convert, tile, "at", 0u, 0.0),
                                convert_number(convert, tile, "at", 1u, 0.0));
    }
    mmgr_line_put(convert->out, open ? "  end\n" : "");
}

// The tiles of the list at `list` of the layer at `at`, a layer of Tiled for each tile that lies on another one. The
// answer is REDDO2D_READ, or REDDO2D_TOO_LARGE for more places than the cell holds
static unsigned int convert_tiles_put(Convert *convert, unsigned int at, unsigned int list)
{
    const JsonNode *const nodes = convert->tree->nodes;
    const ConvertTileset *const tileset = convert_tileset(convert, at);
    const unsigned int columns = convert_count(convert, at, "width");
    const unsigned int rows = convert_count(convert, at, "height");
    const unsigned long long places = (unsigned long long)columns * rows;
    if ((tileset == EMBED_NULL) || (places == 0ULL))
    {
        convert_noted(convert, convert_text(convert, at, "name"),
                      "a layer with no tileset of the project does not show");
        return REDDO2D_READ;
    }
    if ((convert_count(convert, at, "tilewidth") != convert->grid) || (tileset->size != convert->grid))
    {
        convert_loose_put(convert, at, list, tileset, columns, rows, 1);
        return REDDO2D_READ;
    }
    if (places > convert->places)
    {
        return REDDO2D_TOO_LARGE;
    }
    int more = 1;
    for (unsigned int pass = 0u; more; pass += 1u)
    {
        more = 0;
        // the places are inside the cell
        EMBED_CALL(memor.set, MemoriaCfg, .dst = convert->gids, .val = 0,
                   .bytes = (embed_word)places * EMBED_SIZEOF(embed_u32));
        EMBED_CALL(memor.set, MemoriaCfg, .dst = convert->seen, .val = 0,
                   .bytes = (embed_word)places * EMBED_SIZEOF(embed_u32));
        for (unsigned int tile = list + 1u; tile < nodes[list].next; tile = nodes[tile].next)
        {
            const unsigned int place = convert_place(convert, tile, convert->grid, columns, rows);
            if (place != REDDO2D_NONE)
            {
                convert->gids[place] =
                    (convert->seen[place] == pass) ? convert_gid(convert, tile, tileset) : convert->gids[place];
                convert->seen[place] += 1u;
                more = more || (convert->seen[place] > (pass + 1u));
            }
        }
        // a layer that lies on another one of its name has the class of a part
        convert_traced(convert, CONVERT_TILES, convert->layer,
                       &(ConvertTrace){.node = list, .layer = at, .part = pass});
        convert_head_put(convert, at, "layer", (pass != 0u) ? "part" : "", 0);
        convert_number_put(convert, "width", (double)columns);
        convert_number_put(convert, "height", (double)rows);
        mmgr_line_put(convert->out, " :\n    data encoding csv :\n");
        for (unsigned int place = 0u; place < places; place += 1u)
        {
            mmgr_line_put(convert->out, ((place % columns) == 0u) ? "      " : " ");
            mmgr_line_decimal(convert->out, convert->gids[place], 1u);
            mmgr_line_put(convert->out, (((place + 1u) % columns) == 0u) ? "\n" : "");
        }
        mmgr_line_put(convert->out, "    end\n  end\n");
    }
    convert_loose_put(convert, at, list, tileset, columns, rows, 0);
    return REDDO2D_READ;
}

// The values of the list at `data` of the layer at `at` as their colors. A layer with tiles has them on the values, and
// then the values do not show. Values of another size than the tiles of the map are objects
static void convert_values_put(Convert *convert, unsigned int at, unsigned int data, int drawn)
{
    const ConvertTileset *const tileset = convert_value_tileset(convert, at);
    const unsigned int columns = convert_count(convert, at, "width");
    const unsigned int rows = convert_count(convert, at, "height");
    const StatementWord text = convert->tree->nodes[data].text;
    if ((tileset == EMBED_NULL) || (columns == 0u))
    {
        if (text.length != 0u)
        {
            convert_noted(convert, convert_text(convert, at, "name"), "a grid of values with no tile stays out");
        }
        return;
    }
    const int gridded = tileset->size == convert->grid;
    unsigned int place = 0u;
    convert_traced(convert, CONVERT_VALUES, convert->layer, &(ConvertTrace){.node = data, .layer = at});
    convert_head_put(convert, at, gridded ? "layer" : "objectgroup", "values", drawn);
    if (gridded)
    {
        convert_number_put(convert, "width", (double)columns);
        convert_number_put(convert, "height", (double)rows);
    }
    mmgr_line_put(convert->out, gridded ? " :\n    data encoding csv :\n" : " :\n");
    for (unsigned int row = 0u; row < rows; row += 1u)
    {
        for (unsigned int column = 0u; column < columns; column += 1u)
        {
            double value = 0.0;
            const StatementWord word = json_number_next(text, &place);
            const int read = (word.length != 0u) && (statement_number(word, &value) == REDDO2D_READ) && (value != 0.0);
            const unsigned int own = read ? convert_value_place(convert, tileset, value) : REDDO2D_NONE;
            const unsigned int gid = (own != REDDO2D_NONE) ? (tileset->first + own) : 0u;
            if (gridded)
            {
                mmgr_line_put(convert->out, (column == 0u) ? "      " : " ");
                mmgr_line_decimal(convert->out, gid, 1u);
            }
            else if (gid != 0u)
            {
                convert_traced(convert, CONVERT_VALUE, convert->object,
                               &(ConvertTrace){.node = data, .layer = at, .part = (row * columns) + column});
                convert_tile_object_put(convert, gid, tileset, (double)column * tileset->size,
                                        (double)row * tileset->size);
            }
        }
        mmgr_line_put(convert->out, gridded ? "\n" : "");
    }
    mmgr_line_put(convert->out, gridded ? "    end\n  end\n" : "  end\n");
}

// The fields of the list `key` of the entity or of the level at `at` as properties. A field with a list or an object
// has no value in Tiled. `begins` is the start of the properties. The answer is 1 where the statement has a body
static int convert_fields_put(const Convert *convert, unsigned int at, const char *key, const char *begins,
                              StatementWord id)
{
    // the types of LDtk that Tiled has under another word. A field of each other type is a text
    static const char *const s_types[][2] = {{"Int", "int"},     {"Float", "float"},   {"Bool", "bool"},
                                             {"Color", "color"}, {"FilePath", "file"}, {"String", "string"}};
    const JsonNode *const nodes = convert->tree->nodes;
    const unsigned int list = convert_member(convert, at, key);
    int open = id.length != 0u;
    if (open)
    {
        // a copy of the object in Tiled has it too, and thus the way back knows what it is a copy of
        mmgr_line_put(convert->out, begins);
        mmgr_line_put(convert->out, "        property name ldtk.iid type string");
        convert_text_put(convert, "value", id);
        mmgr_line_ch(convert->out, '\n');
    }
    for (unsigned int field = (list != REDDO2D_NONE) ? (list + 1u) : 0u;
         (list != REDDO2D_NONE) && (field < nodes[list].next); field = nodes[field].next)
    {
        const unsigned int value = convert_member(convert, field, "value");
        const int whole = (value != REDDO2D_NONE) &&
                          ((nodes[value].kind == JSON_VALUE) || (nodes[value].kind == JSON_STRING)) &&
                          !((nodes[value].kind == JSON_VALUE) && json_word_is(nodes[value].text, "null"));
        if (!whole)
        {
            continue;
        }
        const StatementWord type = convert_text(convert, field, "type");
        const char *word = "string";
        for (unsigned int each = 0u; each < (EMBED_SIZEOF(s_types) / EMBED_SIZEOF(s_types[0])); each += 1u)
        {
            word = json_word_is(type, s_types[each][0]) ? s_types[each][1] : word;
        }
        mmgr_line_put(convert->out, open ? "" : begins);
        open = 1;
        mmgr_line_put(convert->out, "        property");
        convert_text_put(convert, "name", convert_text(convert, field, "name"));
        mmgr_line_put(convert->out, " type ");
        mmgr_line_put(convert->out, word);
        mmgr_line_put(convert->out, " value \"");
        map_carry_json_shown(convert->out, nodes[value].text);
        mmgr_line_put(convert->out, "\"\n");
    }
    mmgr_line_put(convert->out, open ? "      end\n" : "");
    return open;
}

// The entities of the list at `list` of the layer at `at` as an object group
static void convert_objects_put(Convert *convert, unsigned int at, unsigned int list)
{
    const JsonNode *const nodes = convert->tree->nodes;
    convert_traced(convert, CONVERT_ENTITIES, convert->layer, &(ConvertTrace){.node = list, .layer = at});
    convert_head_put(convert, at, "objectgroup", "", 0);
    mmgr_line_put(convert->out, " :\n");
    for (unsigned int entity = list + 1u; entity < nodes[list].next; entity = nodes[entity].next)
    {
        const StatementWord name = convert_text(convert, entity, "name");
        const double width = convert_number(convert, entity, "width", 0u, 0.0);
        const double height = convert_number(convert, entity, "height", 0u, 0.0);
        convert_traced(convert, CONVERT_ENTITY, convert->object, &(ConvertTrace){.node = entity, .layer = at});
        // a project below 1.0 has no ids, and the number of the object is the id there
        char number[REDDO2D_CHAIN_BYTES];
        VerbaLinea line = mmgr_line_over(number, EMBED_SIZEOF(number));
        mmgr_line_ch(&line, '#');
        mmgr_line_decimal(&line, convert->object, 1u);
        const StatementWord numbered = {number, (unsigned int)mmgr_line_finish(&line)};
        const StatementWord iid = convert_text(convert, entity, "iid");
        const StatementWord id = (convert->args->values == EMBED_NULL) ? convert_word("")
                                 : (iid.length != 0u)                  ? iid
                                                                       : numbered;
        mmgr_line_put(convert->out, "    object");
        convert_number_put(convert, "id", (double)convert->object);
        convert->object += 1u;
        convert_text_put(convert, "name", name);
        convert_text_put(convert, "type", name);
        // the place of an entity is that of its pivot, and the place of an object is its top left
        convert_number_put(convert, "x",
                           convert_number(convert, entity, "at", 0u, 0.0) -
                               (width * convert_number(convert, entity, "pivot", 0u, 0.0)));
        convert_number_put(convert, "y",
                           convert_number(convert, entity, "at", 1u, 0.0) -
                               (height * convert_number(convert, entity, "pivot", 1u, 0.0)));
        convert_number_put(convert, "width", width);
        convert_number_put(convert, "height", height);
        mmgr_line_put(convert->out, convert_fields_put(convert, entity, "fields", " :\n      properties :\n", id)
                                        ? "    end\n"
                                        : "\n");
    }
    mmgr_line_put(convert->out, "  end\n");
}

// The layer at `at` onto the map. The answer is REDDO2D_READ, or a refusal
static unsigned int convert_layer_put(Convert *convert, unsigned int at)
{
    static const char *const s_lists[] = {"tiles", "autotiles"};
    const JsonNode *const nodes = convert->tree->nodes;
    const unsigned int objects = convert_member(convert, at, "objects");
    if (json_word_is(convert_text(convert, at, "type"), "Entities") && (objects != REDDO2D_NONE))
    {
        convert_objects_put(convert, at, objects);
        return REDDO2D_READ;
    }
    unsigned int lists[EMBED_SIZEOF(s_lists) / EMBED_SIZEOF(s_lists[0])];
    const unsigned int lists_count = EMBED_SIZEOF(lists) / EMBED_SIZEOF(lists[0]);
    int drawn = 0;
    for (unsigned int each = 0u; each < lists_count; each += 1u)
    {
        const unsigned int list = convert_member(convert, at, s_lists[each]);
        // a layer for the tiles of a person shows with no tile too, as Tiled can then put one there
        const int placed = (each == 0u) && json_word_is(convert_text(convert, at, "type"), "Tiles") &&
                           (convert_tileset(convert, at) != EMBED_NULL);
        const int some =
            (list != REDDO2D_NONE) && (nodes[list].kind == JSON_LIST) && ((nodes[list].count != 0u) || placed);
        lists[each] = some ? list : REDDO2D_NONE;
        drawn = drawn || some;
    }
    // the tiles of a layer lie on its values
    const unsigned int data = convert_member(convert, at, "data");
    if ((data != REDDO2D_NONE) && (nodes[data].kind == JSON_NUMBERS))
    {
        convert_values_put(convert, at, data, drawn);
    }
    unsigned int answer = REDDO2D_READ;
    for (unsigned int each = 0u; (answer == REDDO2D_READ) && (each < lists_count); each += 1u)
    {
        answer = (lists[each] != REDDO2D_NONE) ? convert_tiles_put(convert, at, lists[each]) : answer;
    }
    return answer;
}

// The size of a tile that the most layers of the list at `list` have, 0 for no layer. The places of the largest layer
// go into `places`
static unsigned int convert_grid(const Convert *convert, unsigned int list, unsigned long long *places)
{
    const JsonNode *const nodes = convert->tree->nodes;
    unsigned int grid = 0u;
    unsigned int most = 0u;
    *places = 0ULL;
    for (unsigned int layer = list + 1u; layer < nodes[list].next; layer = nodes[layer].next)
    {
        const unsigned int size = convert_count(convert, layer, "tilewidth");
        const unsigned long long own =
            (unsigned long long)convert_count(convert, layer, "width") * convert_count(convert, layer, "height");
        unsigned int count = 0u;
        for (unsigned int other = list + 1u; other < nodes[list].next; other = nodes[other].next)
        {
            count += (convert_count(convert, other, "tilewidth") == size) ? 1u : 0u;
        }
        grid = (count > most) ? size : grid;
        most = (count > most) ? count : most;
        *places = (own > *places) ? own : *places;
    }
    return grid;
}

// The background image of the level at `level` as an image layer. LDtk can scale an image and cut it, and Tiled can not
static void convert_background_put(Convert *convert, unsigned int level)
{
    const StatementWord image = convert_text(convert, level, "bgRelPath");
    const unsigned int place = convert_member(convert, level, "__bgPos");
    if ((image.length == 0u) || (place == REDDO2D_NONE) || (convert->tree->nodes[place].kind != JSON_OBJECT))
    {
        return;
    }
    const int whole = (convert_number(convert, place, "scale", 0u, 1.0) == 1.0) &&
                      (convert_number(convert, place, "scale", 1u, 1.0) == 1.0) &&
                      (convert_number(convert, place, "cropRect", 0u, 0.0) == 0.0) &&
                      (convert_number(convert, place, "cropRect", 1u, 0.0) == 0.0);
    if (!whole)
    {
        convert_noted(convert, image, "a background that LDtk scales or cuts has the size of its image in Tiled");
    }
    convert_traced(convert, CONVERT_BACKGROUND, convert->layer, &(ConvertTrace){.node = level, .layer = level});
    mmgr_line_put(convert->out, "  imagelayer");
    convert_number_put(convert, "id", (double)convert->layer);
    convert->layer += 1u;
    mmgr_line_put(convert->out, " name Background");
    convert_number_put(convert, "offsetx", convert_number(convert, place, "topLeftPx", 0u, 0.0));
    convert_number_put(convert, "offsety", convert_number(convert, place, "topLeftPx", 1u, 0.0));
    mmgr_line_put(convert->out, " :\n    image");
    convert_text_put(convert, "source", image);
    mmgr_line_put(convert->out, "\n  end\n");
}

// The level at `level`, whose layers are in a file of its own, onto the map. The answer is that of convert_level_put,
// or REDDO2D_UNKNOWN for a file that does not read
static unsigned int convert_apart_put(Convert *convert, unsigned int level)
{
    char path[REDDO2D_MAP_PATH_BYTES];
    ConvertFile file;
    const StatementWord source = convert_text(convert, level, "externalRelPath");
    VerbaLinea line = mmgr_line_over(path, EMBED_SIZEOF(path));
    (void)mmgr_line_put_n(&line, source.text, source.length);
    if ((source.length == 0u) || (convert->args->file == EMBED_NULL) || (mmgr_line_finish(&line) == 0u))
    {
        convert_noted(convert, convert_text(convert, level, "name"),
                      "a level with a file of its own needs its project beside it");
        return REDDO2D_UNKNOWN;
    }
    if (!convert_file_loaded(convert, path, REDDO2D_JSON_LDTK, &file))
    {
        convert_file_ended(convert, &file);
        convert_noted(convert, source, "the file of the level does not read");
        return REDDO2D_UNKNOWN;
    }
    Convert own = *convert;
    own.tree = &file.built.tree;
    own.rules = &file.built.rules;
    own.defs = convert;
    const unsigned int answer = convert_level_put(&own, 0u);
    convert->trace_count = own.trace_count;
    convert_file_ended(convert, &file);
    return answer;
}

unsigned int convert_level_put(Convert *convert, unsigned int level)
{
    const CellOwner *const owner = convert->args->owner;
    const JsonNode *const nodes = convert->tree->nodes;
    const unsigned int list = convert_member(convert, level, "layers");
    unsigned long long places = 0ULL;
    const int listed = (list != REDDO2D_NONE) && (nodes[list].kind == JSON_LIST);
    if (!listed && (convert->defs == EMBED_NULL))
    {
        return convert_apart_put(convert, level);
    }
    const int some = listed && (nodes[list].count != 0u);
    convert->grid = some ? convert_grid(convert, list, &places) : CONVERT_SIZE;
    if (convert->grid == 0u)
    {
        convert_noted(convert, convert_text(convert, level, "name"),
                      "the layers of a level need the size of their tiles");
        return REDDO2D_UNKNOWN;
    }
    if (places > REDDO2D_MAP_PLACES)
    {
        return REDDO2D_TOO_LARGE;
    }
    // the count of the places is at most REDDO2D_MAP_PLACES
    convert->places = (unsigned int)places;
    embed_u32 *const cell = (embed_u32 *)g_platform_guard->temporary_buf_alloc(
        ((embed_word)convert->places + 1u) * (2u * EMBED_SIZEOF(embed_u32)), owner);
    if (cell == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    convert->gids = cell;
    convert->seen = &cell[convert->places];
    const double width = convert_number(convert, level, "width", 0u, 0.0);
    const double height = convert_number(convert, level, "height", 0u, 0.0);
    // a level is some pixels wide, and thus each cast holds its tiles
    const unsigned int columns = (convert_count(convert, level, "width") + convert->grid - 1u) / convert->grid;
    const unsigned int rows = (convert_count(convert, level, "height") + convert->grid - 1u) / convert->grid;
    mmgr_line_put(convert->out, "map version 1.10 orientation orthogonal renderorder right-down");
    convert_number_put(convert, "width", (double)columns);
    convert_number_put(convert, "height", (double)rows);
    convert_number_put(convert, "tilewidth", (double)convert->grid);
    convert_number_put(convert, "tileheight", (double)convert->grid);
    mmgr_line_put(convert->out, " infinite 0");
    const StatementWord color = convert_text(convert, level, "backgroundcolor");
    if (color.length != 0u)
    {
        convert_text_put(convert, "backgroundcolor", color);
    }
    mmgr_line_put(convert->out, " :\n");
    if (((columns * (double)convert->grid) != width) || ((rows * (double)convert->grid) != height))
    {
        convert_noted(convert, convert_text(convert, level, "name"), "the size of the level goes up to a whole tile");
    }
    (void)convert_fields_put(convert, level, "fieldInstances", "  properties :\n", convert_word(""));
    // the definitions are in the project, also for a level with a file of its own
    Convert own = *convert_project(convert);
    own.out = convert->out;
    unsigned int answer = convert_tilesets(&own);
    answer = (answer == REDDO2D_READ) ? convert_values(&own) : answer;
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = convert->tilesets, .src = own.tilesets,
               .bytes = EMBED_SIZEOF(own.tilesets));
    convert->tilesets_count = own.tilesets_count;
    convert_background_put(convert, level);
    // the last layer is the bottom one, and it goes first
    for (unsigned int left = some ? nodes[list].count : 0u; (answer == REDDO2D_READ) && (left > 0u); left -= 1u)
    {
        unsigned int layer = list + 1u;
        for (unsigned int each = 1u; each < left; each += 1u)
        {
            layer = nodes[layer].next;
        }
        answer = convert_layer_put(convert, layer);
    }
    mmgr_line_put(convert->out, "end\n");
    g_platform_guard->buf_release(cell, owner);
    return ((answer == REDDO2D_READ) && !mmgr_line_ok(convert->out)) ? REDDO2D_TOO_LARGE : answer;
}

unsigned int convert_found(const Convert *convert, unsigned int which, unsigned int *count)
{
    const JsonNode *const nodes = convert->tree->nodes;
    unsigned int found = REDDO2D_NONE;
    *count = 0u;
    for (unsigned int at = 0u; at < convert->tree->count; at += 1u)
    {
        const int level =
            (nodes[at].record != EMBED_NULL) && EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = nodes[at].record->name,
                                                           .other = "level", .cap = REDDO2D_RULE_BYTES);
        found = (level && (*count == which)) ? at : found;
        *count += level ? 1u : 0u;
    }
    return found;
}

int reddo2d_map_convert_is(const Reddo2dMapConvertCfg *args)
{
    StatementLine line = statement_line(args->text, args->length, 0u);
    while ((line.next < args->length) && ((line.length == 0u) || (line.text[0] == ';')))
    {
        line = statement_line(args->text, args->length, line.next);
    }
    return statement_begins(line, JSON_FORMAT);
}

unsigned int convert_program(const Reddo2dMapConvertCfg *args)
{
    unsigned int at = 0u;
    StatementLine line = statement_line(args->text, args->length, at);
    while ((line.next < args->length) && !statement_begins(line, JSON_FORMAT))
    {
        line = statement_line(args->text, args->length, line.next);
    }
    const unsigned int head = EMBED_SIZEOF(JSON_FORMAT) - 1u;
    const StatementWord rest = {line.text + head, (line.length > head) ? (line.length - head) : 0u};
    const StatementLine names = {rest.text, rest.length, 0u, 0u};
    // the blanks before the name are no part of it
    at = (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = names.text, .cap = names.length, .other = " \t");
    static const char s_gamemaker[] = "gamemaker";
    const int room = ((names.length - at) >= (EMBED_SIZEOF(s_gamemaker) - 1u)) &&
                     (EMBED_CALL(memor.cmp, MemoriaCfg, .src = names.text + at, .other = s_gamemaker,
                                 .bytes = EMBED_SIZEOF(s_gamemaker) - 1u) == 0);
    static const char s_tiled[] = "tiled_json";
    const int tiled = ((names.length - at) >= (EMBED_SIZEOF(s_tiled) - 1u)) &&
                      (EMBED_CALL(memor.cmp, MemoriaCfg, .src = names.text + at, .other = s_tiled,
                                  .bytes = EMBED_SIZEOF(s_tiled) - 1u) == 0);
    return tiled ? REDDO2D_JSON_TILED : (room ? REDDO2D_JSON_GAMEMAKER : REDDO2D_JSON_LDTK);
}

int reddo2d_map_convert_roomed(const Reddo2dMapConvertCfg *args)
{
    return convert_program(args) == REDDO2D_JSON_GAMEMAKER;
}

int reddo2d_map_convert_tiled(const Reddo2dMapConvertCfg *args)
{
    return convert_program(args) == REDDO2D_JSON_TILED;
}

unsigned int reddo2d_map_convert_level(const Reddo2dMapConvertCfg *args)
{
    unsigned int root = 0u;
    JsonBuilt built;
    const unsigned int program = convert_program(args);
    const unsigned int read = json_text_built(&(Reddo2dJsonTextCfg){.text = args->text,
                                                                    .length = args->length,
                                                                    .program = program,
                                                                    .owner = args->owner,
                                                                    .root_out = &root,
                                                                    .line_out = args->line_out},
                                              &built);
    if (read != REDDO2D_READ)
    {
        return read;
    }
    Convert convert;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &convert, .val = 0, .bytes = EMBED_SIZEOF(convert));
    convert.args = args;
    convert.tree = &built.tree;
    convert.rules = &built.rules;
    convert.out = &args->text_out->line;
    convert.notes = args->notes_out;
    convert.layer = 1u;
    convert.object = 1u;
    if (program == REDDO2D_JSON_TILED)
    {
        // the name of a file of Tiled is not in it
        args->name_out[0] = '\0';
        *args->count_out = 1u;
        const unsigned int put = (args->level == 0u) ? convert_tiled_put(&convert) : REDDO2D_NAME_UNKNOWN;
        json_text_built_ended(&built, args->owner);
        return put;
    }
    // a file of GameMaker has one room, and it is the root

    const int room = (program == REDDO2D_JSON_GAMEMAKER) && (root == REDDO2D_JSON_MAP);
    unsigned int count = room ? 1u : 0u;
    const unsigned int level =
        room ? ((args->level == 0u) ? 0u : REDDO2D_NONE) : convert_found(&convert, args->level, &count);
    unsigned int answer = REDDO2D_NAME_UNKNOWN;
    if (level != REDDO2D_NONE)
    {
        const StatementWord name = convert_text(&convert, level, "name");
        VerbaLinea line = mmgr_line_over(args->name_out, REDDO2D_CHAIN_BYTES);
        (void)mmgr_line_put_n(&line, name.text, name.length);
        answer = (mmgr_line_finish(&line) != 0u) ? REDDO2D_READ : REDDO2D_TEXT_LONG;
        answer = (answer != REDDO2D_READ) ? answer
                 : room                   ? convert_room_put(&convert)
                                          : convert_level_put(&convert, level);
    }
    *args->count_out = count;
    json_text_built_ended(&built, args->owner);
    return answer;
}

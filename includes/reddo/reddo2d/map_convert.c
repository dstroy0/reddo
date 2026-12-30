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
#include "map_convert_internal.h"
#include "memoria_operor/memoria_operor.h"

// the bits of a tile of LDtk: a flip across, and one down
#define CONVERT_ACROSS 1u
#define CONVERT_DOWN 2u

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
        const unsigned long long tiles = (unsigned long long)columns * rows;
        if ((convert->tilesets_count == REDDO2D_MAP_TILESETS) || ((first + tiles) > REDDO2D_MAP_GID))
        {
            return REDDO2D_TOO_LARGE;
        }
        convert->tilesets[convert->tilesets_count] =
            (ConvertTileset){convert_number(convert, at, "uid", 0u, -1.0), name, first, size, size};
        convert->tilesets_count += 1u;
        mmgr_line_put(convert->out, "  tileset");
        convert_number_put(convert, "firstgid", (double)first);
        convert_text_put(convert, "name", name);
        convert_number_put(convert, "tilewidth", (double)size);
        convert_number_put(convert, "tileheight", (double)size);
        convert_number_put(convert, "spacing", convert_number(convert, at, "spacing", 0u, 0.0));
        convert_number_put(convert, "margin", convert_number(convert, at, "margin", 0u, 0.0));
        convert_number_put(convert, "tilecount", (double)tiles);
        convert_number_put(convert, "columns", (double)columns);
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

// the tileset of the layer at `at`, EMBED_NULL for none
static const ConvertTileset *convert_tileset(const Convert *convert, unsigned int at)
{
    const double uid = convert_number(convert, at, "tileset", 0u, -1.0);
    const ConvertTileset *found = EMBED_NULL;
    for (unsigned int each = 0u; each < convert->tilesets_count; each += 1u)
    {
        found = (convert->tilesets[each].uid == uid) ? &convert->tilesets[each] : found;
    }
    return found;
}

// The gid of the tile at `at` of the tileset `tileset`, with its flips
static embed_u32 convert_gid(const Convert *convert, unsigned int at, const ConvertTileset *tileset)
{
    const unsigned int flips = convert_count(convert, at, "flip");
    return (tileset->first + convert_count(convert, at, "tile")) |
           (((flips & CONVERT_ACROSS) != 0u) ? REDDO2D_MAP_FLIP_ACROSS : 0u) |
           (((flips & CONVERT_DOWN) != 0u) ? REDDO2D_MAP_FLIP_DOWN : 0u);
}

// the head of the layer at `at` as the statement `word`. `part` is above 1 for a layer that lies on another one of its
// name
static void convert_head_put(Convert *convert, unsigned int at, const char *word, unsigned int part)
{
    mmgr_line_put(convert->out, "  ");
    mmgr_line_put(convert->out, word);
    convert_number_put(convert, "id", (double)convert->layer);
    convert->layer += 1u;
    convert_text_put(convert, "name", convert_text(convert, at, "name"));
    // a layer that lies on another one of its name has the class of a part
    mmgr_line_put(convert->out, (part > 1u) ? " class part" : "");
    const double opacity = convert_number(convert, at, "opacity", 0u, 1.0);
    if (opacity != 1.0)
    {
        convert_number_put(convert, "opacity", opacity);
    }
    if (json_word_is(convert_text(convert, at, "visible"), "false"))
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
}

// the place of the tile at `at` in a layer of `columns` by `rows` tiles of `size` pixels, REDDO2D_NONE for a tile that
// is not on the grid
static unsigned int convert_place(const Convert *convert, unsigned int at, unsigned int size, unsigned int columns,
                                  unsigned int rows)
{
    const double x = convert_number(convert, at, "at", 0u, -1.0);
    const double y = convert_number(convert, at, "at", 1u, -1.0);
    if ((x < 0.0) || (y < 0.0) || (x >= ((double)columns * size)) || (y >= ((double)rows * size)))
    {
        return REDDO2D_NONE;
    }
    // the comparisons come first, and thus each cast holds the place
    const unsigned int across = (unsigned int)x;
    const unsigned int down = (unsigned int)y;
    return (((across % size) == 0u) && ((down % size) == 0u)) ? (((down / size) * columns) + (across / size))
                                                              : REDDO2D_NONE;
}

// The tiles of the list at `list` that are not on the grid, as objects with a gid. An object of a tile has its place at
// its bottom left
static void convert_loose_put(Convert *convert, unsigned int at, unsigned int list, const ConvertTileset *tileset,
                              unsigned int columns, unsigned int rows)
{
    const JsonNode *const nodes = convert->tree->nodes;
    int open = 0;
    for (unsigned int tile = list + 1u; tile < nodes[list].next; tile = nodes[tile].next)
    {
        if (convert_place(convert, tile, convert->grid, columns, rows) != REDDO2D_NONE)
        {
            continue;
        }
        if (!open)
        {
            convert_head_put(convert, at, "objectgroup", 1u);
            mmgr_line_put(convert->out, " :\n");
            open = 1;
        }
        mmgr_line_put(convert->out, "    object");
        convert_number_put(convert, "id", (double)convert->object);
        convert->object += 1u;
        mmgr_line_put(convert->out, " gid ");
        mmgr_line_decimal(convert->out, convert_gid(convert, tile, tileset), 1u);
        convert_number_put(convert, "x", convert_number(convert, tile, "at", 0u, 0.0));
        convert_number_put(convert, "y", convert_number(convert, tile, "at", 1u, 0.0) + tileset->size);
        convert_number_put(convert, "width", (double)tileset->size);
        convert_number_put(convert, "height", (double)tileset->size);
        mmgr_line_ch(convert->out, '\n');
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
    if ((tileset == EMBED_NULL) || (convert_count(convert, at, "tilewidth") != convert->grid) ||
        (tileset->size != convert->grid) || (places == 0ULL))
    {
        convert_noted(convert, convert_text(convert, at, "name"),
                      "a layer with another tile size than the map, or with no tileset, stays out");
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
        convert_head_put(convert, at, "layer", pass + 1u);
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
    convert_loose_put(convert, at, list, tileset, columns, rows);
    return REDDO2D_READ;
}

// The fields of the entity at `at` as properties. A field with a list or an object has no value in Tiled
static void convert_fields_put(const Convert *convert, unsigned int at)
{
    // the types of LDtk that Tiled has under another word. A field of each other type is a text
    static const char *const s_types[][2] = {{"Int", "int"},     {"Float", "float"},   {"Bool", "bool"},
                                             {"Color", "color"}, {"FilePath", "file"}, {"String", "string"}};
    const JsonNode *const nodes = convert->tree->nodes;
    const unsigned int list = convert_member(convert, at, "fields");
    int open = 0;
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
        mmgr_line_put(convert->out, open ? "" : " :\n      properties :\n");
        open = 1;
        mmgr_line_put(convert->out, "        property");
        convert_text_put(convert, "name", convert_text(convert, field, "name"));
        mmgr_line_put(convert->out, " type ");
        mmgr_line_put(convert->out, word);
        convert_text_put(convert, "value", nodes[value].text);
        mmgr_line_ch(convert->out, '\n');
    }
    mmgr_line_put(convert->out, open ? "      end\n    end\n" : "\n");
}

// The entities of the list at `list` of the layer at `at` as an object group
static void convert_objects_put(Convert *convert, unsigned int at, unsigned int list)
{
    const JsonNode *const nodes = convert->tree->nodes;
    convert_head_put(convert, at, "objectgroup", 1u);
    mmgr_line_put(convert->out, " :\n");
    for (unsigned int entity = list + 1u; entity < nodes[list].next; entity = nodes[entity].next)
    {
        const StatementWord name = convert_text(convert, entity, "name");
        const double width = convert_number(convert, entity, "width", 0u, 0.0);
        const double height = convert_number(convert, entity, "height", 0u, 0.0);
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
        convert_fields_put(convert, entity);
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
    unsigned int answer = REDDO2D_READ;
    int drawn = 0;
    for (unsigned int each = 0u;
         (answer == REDDO2D_READ) && (each < (EMBED_SIZEOF(s_lists) / EMBED_SIZEOF(s_lists[0]))); each += 1u)
    {
        const unsigned int list = convert_member(convert, at, s_lists[each]);
        const int some = (list != REDDO2D_NONE) && (nodes[list].kind == JSON_LIST) && (nodes[list].count != 0u);
        answer = some ? convert_tiles_put(convert, at, list) : answer;
        drawn = drawn || some;
    }
    const unsigned int data = convert_member(convert, at, "data");
    if ((data != REDDO2D_NONE) && (nodes[data].kind == JSON_NUMBERS))
    {
        convert_noted(convert, convert_text(convert, at, "name"),
                      drawn ? "the values of the grid stay out, and its tiles go in"
                            : "a grid of values with no tile stays out");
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

// The level at `level` of the tree onto the map. The answer is REDDO2D_READ, or a refusal
static unsigned int convert_level_put(Convert *convert, unsigned int level, const CellOwner *owner)
{
    const JsonNode *const nodes = convert->tree->nodes;
    const unsigned int list = convert_member(convert, level, "layers");
    unsigned long long places = 0ULL;
    const int some = (list != REDDO2D_NONE) && (nodes[list].kind == JSON_LIST) && (nodes[list].count != 0u);
    convert->grid = some ? convert_grid(convert, list, &places) : 0u;
    if (convert->grid == 0u)
    {
        convert_noted(convert, convert_text(convert, level, "name"),
                      "a level with no layer here, as one with a file of its own, has no map");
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
    unsigned int answer = convert_tilesets(convert);
    // the last layer is the bottom one, and it goes first
    for (unsigned int left = nodes[list].count; (answer == REDDO2D_READ) && (left > 0u); left -= 1u)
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

// The level `which` of the project, which can lie in a world. The count of the levels goes into `count`. The answer is
// its place, or REDDO2D_NONE
static unsigned int convert_found(const Convert *convert, unsigned int which, unsigned int *count)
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

// the program of the format that the first statement of the text of `args` names
static unsigned int convert_program(const Reddo2dMapConvertCfg *args)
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
    return room ? REDDO2D_JSON_GAMEMAKER : REDDO2D_JSON_LDTK;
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
                                          : convert_level_put(&convert, level, args->owner);
    }
    *args->count_out = count;
    json_text_built_ended(&built, args->owner);
    return answer;
}

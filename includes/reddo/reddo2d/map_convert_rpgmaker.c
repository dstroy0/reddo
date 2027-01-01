// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_convert_rpgmaker.c: a map of RPG Maker as a map text that a game reads (map_text.h), with the image of its tiles.
// It takes those of MV and MZ, of VX Ace, of XP, and of 2000 and 2003. The source is `Tilemap` of rmmz_core.js and
// `Game_Map` of rmmz_objects.js.
//
// RPG Maker makes an autotile from four quarters of its image. The number of the tile tells which quarters. Thus the
// image of the map has each tile whole, and only the tiles that the map shows. A tile of water has its three pictures
// there, one after the other.
//
// A map has four layers of tiles, then its shadows, then its regions. The tileset tells which tiles draw over the
// characters. These go into layers of their own after the events. The flags of the tiles of a cell give one passage for
// the cell, and a layer that does not show has it
#include "cellularum_laboro/cellularum_laboro.h"
#include "godot_text_internal.h"
#include "map.h"
#include "map_convert_rpgmaker_internal.h"
#include "png_write.h"
#include "text/messages/messages.h"

// the tile of a map with no size of its own, and the side of a tile at most
#define RPG_SIDE 48u
#define RPG_SIDE_MOST 256u
// the tiles in a row of the image, and the time of a picture of the water: 30 steps of 60 in a second
#define RPG_COLUMNS 32u
#define RPG_TIME 500u
// the time of a picture of a tile of 2000 and 2003 that is no water: 6 steps of 60 in a second
#define RPG_TIME_CHIPSET 100u

// The keys of what the image has: a tile, the edge of a table, a shadow, a passage and a region. A passage is its
// sides, then its kinds, then its terrain, then its vehicles, each of four bits
#define RPG_KEY_EDGE RPGMAKER_TILES
#define RPG_KEY_SHADOW (RPG_KEY_EDGE + RPGMAKER_TILES)
#define RPG_KEY_PASSAGE (RPG_KEY_SHADOW + 16u)
#define RPG_REGION_NUMBERS 65536u
#define RPG_KEY_REGION (RPG_KEY_PASSAGE + 65536u)
#define RPG_KEYS (RPG_KEY_REGION + RPG_REGION_NUMBERS)
#define RPG_KINDS_AT 4u
#define RPG_TERRAIN_AT 8u
#define RPG_CELL_VEHICLES_AT 12u

// The layers of the map text in their order: what goes under the events, then what goes over them, then the passages
// and the regions. VX and VX Ace draw the edge of a table with the layer of the table, and MV after the shadow
#define RPG_LAYER_UNDER 0u
#define RPG_LAYER_EDGE_1 1u
#define RPG_LAYER_EDGE_2 3u
#define RPG_LAYER_SHADOW 4u
#define RPG_LAYER_EDGE 5u
#define RPG_LAYER_OVER 8u
#define RPG_LAYER_PASSAGE 12u
#define RPG_LAYER_REGION 13u
#define RPG_LAYERS 14u

static const char *const s_layers[RPG_LAYERS] = {"layer 1",    "table edge 1", "layer 2", "table edge 2", "shadow",
                                                 "table edge", "layer 3",      "layer 4", "over 1",       "over 2",
                                                 "over 3",     "over 4",       "passage", "region"};
// the layer of the data of each layer of tiles
static const unsigned int s_data[RPG_LAYER_PASSAGE] = {0u, 0u, 1u, 1u, 0u, 1u, 2u, 3u, 0u, 1u, 2u, 3u};
static const char *const s_sides[] = {"no_down", "no_left", "no_right", "no_up"};
static const char *const s_kinds[] = {"ladder", "bush", "counter", "damage"};
static const char *const s_vehicles[] = {"no_boat", "no_ship", "no_landing", "no_airship"};

// ---- the read ----

// a reader of a map: its map, its tileset and its events, as map_convert_rpgmaker_internal.h has them
typedef struct
{
    const char *format;
    void (*map)(RpgMap *map);
    unsigned int (*tileset)(RpgMap *map);
    void (*events)(const RpgMap *map, VerbaLinea *out);
} RpgReader;

static const RpgReader s_readers[] = {{"ruby", rpg_ruby_map_read, rpg_ruby_tileset_read, rpg_ruby_events_put},
                                      {"lcf", rpg_lcf_map_read, rpg_lcf_tileset_read, rpg_lcf_events_put},
                                      {"rpgmaker", rpg_json_map_read, rpg_json_tileset_read, rpg_json_events_put}};
#define RPG_READERS (EMBED_SIZEOF(s_readers) / EMBED_SIZEOF(s_readers[0]))

// the reader of the text of the map by its first statement, that of MV for a text of another program
static const RpgReader *rpg_reader(const RpgMap *map)
{
    AtlasWalk walk = {.text = {map->args->text, map->args->length}};
    const int is = atlas_walk_next(&walk) && (walk.count > 1u) && statement_word_is(walk.words[0], "format");
    unsigned int at = 0u;
    while (((at + 1u) < RPG_READERS) && !(is && statement_word_is(walk.words[1], s_readers[at].format)))
    {
        at += 1u;
    }
    return &s_readers[at];
}

unsigned int rpg_whole(StatementWord word, unsigned int most)
{
    double number = 0.0;
    const int is = statement_number(word, &number) == REDDO2D_READ;
    // the comparisons come first, and thus the cast holds its number
    return (is && (number >= 0.0) && (number <= (double)most)) ? (unsigned int)number : 0u;
}

unsigned int rpg_member(const AtlasWalk *walk, unsigned int from, const char *member, unsigned int value)
{
    for (unsigned int at = from; (at + 1u) < walk->count; at += 2u)
    {
        value =
            statement_word_is(walk->words[at], member) ? rpg_whole(walk->words[at + 1u], REDDO2D_MAP_PLACES) : value;
    }
    return value;
}

int rpg_cell(StatementWord word, int value)
{
    double number = 0.0;
    const int is = (word.length != 0u) && (statement_number(word, &number) == REDDO2D_READ);
    // the comparisons come first, and thus the cast holds its number
    return (is && (number >= -32768.0) && (number <= 32767.0)) ? (int)number : value;
}

int rpg_cell_member(const AtlasWalk *walk, unsigned int from, const char *member, int value)
{
    for (unsigned int at = from; (at + 1u) < walk->count; at += 2u)
    {
        value = statement_word_is(walk->words[at], member) ? rpg_cell(walk->words[at + 1u], value) : value;
    }
    return value;
}

void rpg_numbers(AtlasWalk *walk, embed_u32 *numbers, embed_word count)
{
    const unsigned int own = walk->inside;
    embed_word put = 0u;
    while (atlas_walk_next(walk) && (walk->inside >= own))
    {
        for (unsigned int at = 0u; (at < walk->count) && (put < count); at += 1u)
        {
            double number = 0.0;
            const int below = (statement_number(walk->words[at], &number) == REDDO2D_READ) && (number < 0.0);
            // the comparison comes first, and thus the cast holds its number
            numbers[put] = (below && (number >= -32768.0)) ? (embed_u32)(number + 65536.0)
                                                           : rpg_whole(walk->words[at], RPG_NUMBER);
            put += 1u;
        }
    }
}

int rpg_path(const char *folder, StatementWord name, const char *end, char *path)
{
    path[0] = '\0';
    if ((name.length == 0u) || statement_word_is(name, "null"))
    {
        return 1;
    }
    VerbaLinea line = mmgr_line_over(path, RPG_PATH);
    mmgr_line_put(&line, folder);
    godot_plain_put(&line, name);
    mmgr_line_put(&line, end);
    return mmgr_line_finish(&line) != 0u;
}

int rpg_loaded(const RpgMap *map, const char *name, char **bytes, unsigned int *length)
{
    embed_word size = 0u;
    const int is = (map->args->file != EMBED_NULL) && map->args->file(map->args->context, name, bytes, &size);
    // a file is below REDDO2D_FILE_BYTES
    *length = is ? (unsigned int)size : 0u;
    return is;
}

// ---- the cells ----

// the number of the layer `layer` of the data at a cell, 0 outside the map
static unsigned int rpg_at(const RpgMap *map, unsigned int layer, unsigned int column, unsigned int row)
{
    return map->data[((((embed_word)layer * map->height) + row) * map->width) + column];
}

static unsigned int rpg_flags(const RpgMap *map, unsigned int tile)
{
    return (tile < RPGMAKER_TILES) ? map->flags[tile] : 0u;
}

// the image of a tile, RPGMAKER_IMAGES for one that does not draw
static unsigned int rpg_image(const RpgMap *map, unsigned int tile)
{
    return (map->form == RPG_FORM_CHIPSET) ? rpgmaker_chip_image(tile)
           : (map->form == RPG_FORM_XP)    ? rpgmaker_xp_image(tile)
                                           : rpgmaker_tile_image(tile);
}

// the tile where it draws and has an image, else 0
static unsigned int rpg_drawn(const RpgMap *map, unsigned int tile)
{
    const unsigned int image = rpg_image(map, tile);
    return ((image < RPGMAKER_IMAGES) && (map->paths[image][0] != '\0')) ? tile : 0u;
}

// Whether the tile is a counter that draws its legs, as a tile of the second image does. VX has them in one column
static int rpg_table(const RpgMap *map, unsigned int tile)
{
    const int marked = (map->vx != 0u) ? rpgmaker_tile_table(tile) : ((rpg_flags(map, tile) & RPG_FLAG_COUNTER) != 0u);
    return (map->form == RPG_FORM_AUTOTILES) && (rpgmaker_tile_image(tile) == RPGMAKER_IMAGE_A2) && marked;
}

// whether the map is of VX or VX Ace, which have three layers of tiles where MV has four
static int rpg_ruby(const RpgMap *map)
{
    return (map->form == RPG_FORM_AUTOTILES) && (map->levels == 3u);
}

// The key of the edge of a table that goes down into the cell from the cell above it, 0 for none. The table is in the
// layer `layer` of the data. In MV another table and a wall in the cell stop the edge. In VX and VX Ace only a table
// with no legs has none
static unsigned int rpg_edge(const RpgMap *map, unsigned int layer, unsigned int column, unsigned int row)
{
    const int loops = (map->scroll == 1u) || (map->scroll == 3u);
    if ((row == 0u) && !loops)
    {
        return 0u;
    }
    const unsigned int above = rpg_at(map, layer, column, (row != 0u) ? (row - 1u) : (map->height - 1u));
    const unsigned int ground = rpgmaker_tile_image(rpg_at(map, 0u, column, row));
    const int wall = (ground == RPGMAKER_IMAGE_A3) || (ground == RPGMAKER_IMAGE_A4);
    RpgmakerPart parts[RPGMAKER_PARTS];
    const int open = rpg_ruby(map) ? (rpgmaker_edge_parts(above, 1, parts) != 0u)
                                   : (!rpg_table(map, rpg_at(map, layer, column, row)) && !wall);
    const int is = open && rpg_table(map, above);
    return (is && (rpg_drawn(map, above) != 0u)) ? (RPG_KEY_EDGE + above) : 0u;
}

// Whether the tiles of a cell are open for the marks `marks`, as `check_passage` of `Game_Map` has it. The first tile
// from the top with no star tells of them, where it has all of them or none. A cell with no such tile is not open
static int rpg_open(const RpgMap *map, unsigned int column, unsigned int row, unsigned int marks)
{
    for (unsigned int layer = map->levels; layer != 0u; layer -= 1u)
    {
        const unsigned int flags = rpg_flags(map, rpg_at(map, layer - 1u, column, row));
        const unsigned int own = flags & marks;
        if (((flags & RPG_FLAG_OVER) == 0u) && ((own == 0u) || (own == marks)))
        {
            return own == 0u;
        }
    }
    return 0;
}

// The closed sides of a cell of XP, 2000 or 2003. A tile with a priority can close a side, and only one with none can
// open it. A side that no tile tells of is open
static unsigned int rpg_closed(const RpgMap *map, unsigned int column, unsigned int row)
{
    unsigned int open = 0u;
    unsigned int closed = 0u;
    for (unsigned int layer = map->levels; layer != 0u; layer -= 1u)
    {
        const unsigned int flags = rpg_flags(map, rpg_at(map, layer - 1u, column, row));
        closed |= RPG_FLAG_SIDES & ~open & flags;
        open |= ((flags & RPG_FLAG_OVER) != 0u) ? 0u : (RPG_FLAG_SIDES & ~closed);
    }
    return closed;
}

// What a cell tells of the vehicles. 2000 and 2003 have it in the terrain, and XP has no vehicle
static unsigned int rpg_vehicles(const RpgMap *map, unsigned int column, unsigned int row)
{
    if (map->form != RPG_FORM_AUTOTILES)
    {
        return (rpg_at(map, RPG_REGIONS, column, row) >> RPG_VEHICLES_AT) & 0x0fu;
    }
    const int landing =
        rpg_open(map, column, row, RPG_FLAG_LANDING) && ((map->vx != 0u) || rpg_open(map, column, row, RPG_FLAG_SIDES));
    return (rpg_open(map, column, row, RPG_FLAG_BOAT) ? 0u : RPG_NO_BOAT) |
           (rpg_open(map, column, row, RPG_FLAG_SHIP) ? 0u : RPG_NO_SHIP) | (landing ? 0u : RPG_NO_LANDING);
}

// the passage of a cell, 0 for one with nothing of its own
static unsigned int rpg_passage(const RpgMap *map, unsigned int column, unsigned int row)
{
    unsigned int sides = 0u;
    unsigned int kinds = 0u;
    unsigned int terrain = 0u;
    for (unsigned int layer = map->levels; layer != 0u; layer -= 1u)
    {
        const unsigned int flags = rpg_flags(map, rpg_at(map, layer - 1u, column, row));
        kinds |= flags & map->kinds[layer - 1u];
        terrain = (terrain == 0u) ? ((flags >> RPG_FLAG_TERRAIN) & 0x0fu) : terrain;
    }
    for (unsigned int side = 0u; (map->form == RPG_FORM_AUTOTILES) && (side < 4u); side += 1u)
    {
        sides |= rpg_open(map, column, row, 1u << side) ? 0u : (1u << side);
    }
    sides = (map->form == RPG_FORM_AUTOTILES) ? sides : rpg_closed(map, column, row);
    return sides | ((kinds >> 5u) << RPG_KINDS_AT) | (terrain << RPG_TERRAIN_AT) |
           (rpg_vehicles(map, column, row) << RPG_CELL_VEHICLES_AT);
}

// the key of what the layer `layer` of the map text has at a cell, 0 for nothing
static unsigned int rpg_key(const RpgMap *map, unsigned int layer, unsigned int column, unsigned int row)
{
    unsigned int number = 0u;
    switch (layer)
    {
    case RPG_LAYER_SHADOW:
        number = rpg_at(map, RPG_SHADOWS, column, row) & 0x0fu;
        return (number != 0u) ? (RPG_KEY_SHADOW + number) : 0u;
    case RPG_LAYER_EDGE_1:
    case RPG_LAYER_EDGE_2:
        return rpg_ruby(map) ? rpg_edge(map, s_data[layer], column, row) : 0u;
    case RPG_LAYER_EDGE:
        return rpg_ruby(map) ? 0u : rpg_edge(map, s_data[layer], column, row);
    case RPG_LAYER_PASSAGE:
        number = rpg_passage(map, column, row);
        return (number != 0u) ? (RPG_KEY_PASSAGE + number) : 0u;
    case RPG_LAYER_REGION:
        number = rpg_at(map, RPG_REGIONS, column, row) % RPG_REGION_NUMBERS;
        return (number != 0u) ? (RPG_KEY_REGION + number) : 0u;
    default:
        number = rpg_at(map, s_data[layer], column, row);
        return (((rpg_flags(map, number) & RPG_FLAG_OVER) != 0u) == (layer >= RPG_LAYER_OVER)) ? rpg_drawn(map, number)
                                                                                               : 0u;
    }
}

// the pictures of the key: more than one for a tile of water
static unsigned int rpg_pictures(const RpgMap *map, unsigned int key)
{
    if (map->form == RPG_FORM_CHIPSET)
    {
        return (key < RPG_KEY_EDGE) ? rpgmaker_chip_pictures(key) : 1u;
    }
    if (map->form == RPG_FORM_XP)
    {
        const unsigned int image = (key < RPG_KEY_EDGE) ? rpgmaker_xp_image(key) : RPGMAKER_IMAGES;
        return (image < RPGMAKER_XP_AUTOTILES) ? map->pictures[image] : 1u;
    }
    return (key < RPG_KEY_EDGE) ? rpgmaker_tile_pictures(key) : 1u;
}

// the steps of the animation of the key, 1 for a tile that stands still
static unsigned int rpg_steps(const RpgMap *map, unsigned int key)
{
    const unsigned int pictures = rpg_pictures(map, key);
    if (map->form == RPG_FORM_CHIPSET)
    {
        // the water of 2000 and 2003 goes there and back, or in a circle
        return ((pictures == 3u) && (map->cyclic == 0u)) ? 4u : pictures;
    }
    return ((map->form == RPG_FORM_AUTOTILES) && (key < RPG_KEY_EDGE)) ? rpgmaker_tile_steps(key) : pictures;
}

// The picture of the step `step`. The water goes over its three pictures and back
static unsigned int rpg_step(const RpgMap *map, unsigned int key, unsigned int step)
{
    return ((step == 3u) && (rpg_pictures(map, key) == 3u)) ? 1u : step;
}

// the time of a picture of the key in milliseconds. The tiles with four pictures of 2000 and 2003 have a time of their
// own
static unsigned int rpg_time(const RpgMap *map, unsigned int key)
{
    return ((map->form == RPG_FORM_CHIPSET) && (rpg_pictures(map, key) == 4u)) ? RPG_TIME_CHIPSET : map->time;
}

// the flags of the text that the passages of the map have, each a bit: the sides, `solid`, the kinds, and the terrains
static unsigned int rpg_flags_count(const RpgMap *map)
{
    embed_u32 has = 0u;
    unsigned int count = 0u;
    for (unsigned int number = 1u; number < (RPG_KEY_REGION - RPG_KEY_PASSAGE); number += 1u)
    {
        if (map->slots[RPG_KEY_PASSAGE + number] != 0u)
        {
            const unsigned int sides = number & RPG_FLAG_SIDES;
            has |= (sides == RPG_FLAG_SIDES) ? 0x10u : sides;
            has |= ((number >> RPG_KINDS_AT) & 0x0fu) << 5u;
            has |= 1u << (9u + ((number >> RPG_TERRAIN_AT) & 0x0fu));
            has |= (number >> RPG_CELL_VEHICLES_AT) << 25u;
        }
    }
    // a terrain of 0 has no flag
    has &= ~(1u << 9u);
    for (; has != 0u; has &= has - 1u)
    {
        count += 1u;
    }
    return count;
}

// The place of each key in the image. A map has REDDO2D_MAP_FLAGS flags at most, and thus the regions stay out where
// the flags of the passages leave no room for them. 1, or 0 for that
static int rpg_slots(RpgMap *map)
{
    unsigned int regions = 0u;
    for (unsigned int layer = 0u; layer < RPG_LAYERS; layer += 1u)
    {
        for (unsigned int row = 0u; row < map->height; row += 1u)
        {
            for (unsigned int column = 0u; column < map->width; column += 1u)
            {
                map->slots[rpg_key(map, layer, column, row)] = 1u;
            }
        }
    }
    map->slots[0] = 0u;
    for (unsigned int key = RPG_KEY_REGION; key < RPG_KEYS; key += 1u)
    {
        regions += map->slots[key];
    }
    const int fits = (rpg_flags_count(map) + regions) <= REDDO2D_MAP_FLAGS;
    map->tiles = 0u;
    for (unsigned int key = 0u; key < RPG_KEYS; key += 1u)
    {
        const int is = (map->slots[key] != 0u) && (fits || (key < RPG_KEY_REGION));
        map->slots[key] = is ? (map->tiles + 1u) : 0u;
        map->tiles += is ? rpg_pictures(map, key) : 0u;
    }
    return fits;
}

// ---- the image ----

// The straight color `over` put over the straight color `under`
static Color rpg_over(Color under, Color over)
{
    const unsigned int cover = ALPHA_OF(over);
    // the share of the color under it, in 255 times 255
    const unsigned int rest = ALPHA_OF(under) * (255u - cover);
    const unsigned int whole = (cover * 255u) + rest;
    if (whole == 0u)
    {
        return 0u;
    }
    const unsigned int half = whole / 2u;
    const unsigned int red = ((RED_OF(over) * cover * 255u) + (RED_OF(under) * rest) + half) / whole;
    const unsigned int green = ((GREEN_OF(over) * cover * 255u) + (GREEN_OF(under) * rest) + half) / whole;
    const unsigned int blue = ((BLUE_OF(over) * cover * 255u) + (BLUE_OF(under) * rest) + half) / whole;
    return RGBA(red, green, blue, (whole + 127u) / 255u);
}

// The part `part` of `image` put over the tile `slot` of `page`. A pixel outside the image is clear
static void rpg_part_put(const RpgMap *map, const Raster *image, const RpgmakerPart *part, unsigned int slot,
                         Raster *page)
{
    // the parts count in quarters of a tile, and the side of a tile has four of them
    const unsigned int unit = map->side / 4u;
    const unsigned int left = ((slot % RPG_COLUMNS) * map->side) + (part->x * unit);
    const unsigned int top = ((slot / RPG_COLUMNS) * map->side) + (part->y * unit);
    const unsigned int from = part->from_x * unit;
    const unsigned int wide = (from < image->width) ? (image->width - from) : 0u;
    const unsigned int width = ((part->width * unit) < wide) ? (part->width * unit) : wide;
    for (unsigned int row = 0u; row < (part->height * unit); row += 1u)
    {
        const unsigned int down = (part->from_y * unit) + row;
        for (unsigned int column = 0u; (down < image->height) && (column < width); column += 1u)
        {
            Color *const pixel = &page->pixels[(((embed_word)top + row) * page->width) + left + column];
            *pixel = rpg_over(*pixel, image->pixels[((embed_word)down * image->width) + from + column]);
        }
    }
}

// each tile and each edge of the image `at` of the tileset onto `page`
static void rpg_image_put(const RpgMap *map, unsigned int at, const Raster *image, Raster *page)
{
    for (unsigned int key = 1u; key < RPG_KEY_SHADOW; key += 1u)
    {
        const int edge = key >= RPG_KEY_EDGE;
        const unsigned int tile = edge ? (key - RPG_KEY_EDGE) : key;
        const int is = (map->slots[key] != 0u) && (rpg_image(map, tile) == at);
        const unsigned int pictures = is ? rpg_pictures(map, key) : 0u;
        for (unsigned int picture = 0u; picture < pictures; picture += 1u)
        {
            RpgmakerPart parts[RPGMAKER_PARTS];
            unsigned int count = 0u;
            if (map->form == RPG_FORM_CHIPSET)
            {
                count = rpgmaker_chip_parts(tile, picture, parts);
            }
            else if (map->form == RPG_FORM_XP)
            {
                const int small = (at < RPGMAKER_XP_AUTOTILES) && (map->small[at] != 0u);
                count = rpgmaker_xp_parts(tile, picture, small, parts);
            }
            else
            {
                count = edge ? rpgmaker_edge_parts(tile, rpg_ruby(map), parts)
                             : rpgmaker_tile_parts(tile, picture, rpg_table(map, tile), parts);
            }
            for (unsigned int part = 0u; part < count; part += 1u)
            {
                rpg_part_put(map, image, &parts[part], map->slots[key] - 1u + picture, page);
            }
        }
    }
}

// The shadows onto `page`: a black of half cover on each quarter of the tile that has its bit
static void rpg_shadows_put(const RpgMap *map, Raster *page)
{
    const unsigned int half = map->side / 2u;
    for (unsigned int bits = 1u; bits < 16u; bits += 1u)
    {
        const unsigned int slot = map->slots[RPG_KEY_SHADOW + bits];
        for (unsigned int at = 0u; (slot != 0u) && (at < (map->side * map->side)); at += 1u)
        {
            const unsigned int column = at % map->side;
            const unsigned int row = at / map->side;
            const unsigned int quarter = ((row / half) * 2u) + (column / half);
            const unsigned int left = (((slot - 1u) % RPG_COLUMNS) * map->side) + column;
            const unsigned int top = (((slot - 1u) / RPG_COLUMNS) * map->side) + row;
            page->pixels[((embed_word)top * page->width) + left] =
                (((bits >> quarter) & 1u) != 0u) ? RGBA(0u, 0u, 0u, 128u) : 0u;
        }
    }
}

// whether the image `at` of the tileset has a tile of the map
static int rpg_image_used(const RpgMap *map, unsigned int at)
{
    int used = 0;
    for (unsigned int key = 1u; !used && (key < RPG_KEY_SHADOW); key += 1u)
    {
        used = (map->slots[key] != 0u) && (rpg_image(map, key % RPGMAKER_TILES) == at);
    }
    return used;
}

// The image of the map, which goes to the caller. The answer is REDDO2D_READ, REDDO2D_NO_IMAGE, REDDO2D_TOO_LARGE,
// REDDO2D_NO_CELL, or a refusal of the caller
static unsigned int rpg_page_put(const RpgMap *map)
{
    Raster page = {.width = RPG_COLUMNS * map->side,
                   .height = ((map->tiles + RPG_COLUMNS - 1u) / RPG_COLUMNS) * map->side};
    if ((page.height > REDDO2D_PNG_SIDE) || (page.height == 0u))
    {
        return REDDO2D_TOO_LARGE;
    }
    // each side is REDDO2D_PNG_SIDE at most, and thus the bytes fit a size
    const embed_word bytes = (embed_word)page.width * page.height * EMBED_SIZEOF(Color);
    page.pixels = (Color *)g_platform_guard->temporary_buf_alloc(bytes, map->args->owner);
    if (page.pixels == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    EMBED_CALL(memor.set, MemoriaCfg, .dst = page.pixels, .val = 0, .bytes = bytes);
    unsigned int answer = REDDO2D_READ;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < RPGMAKER_IMAGES); at += 1u)
    {
        if (rpg_image_used(map, at))
        {
            Raster image = {.pixels = EMBED_NULL};
            int (*const loaded)(void *, const char *, Raster *) =
                (map->form == RPG_FORM_CHIPSET) ? map->args->keyed : map->args->pixels;
            answer = ((loaded != EMBED_NULL) && loaded(map->args->context, map->paths[at], &image)) ? REDDO2D_READ
                                                                                                    : REDDO2D_NO_IMAGE;
            if (answer == REDDO2D_READ)
            {
                rpg_image_put(map, at, &image, &page);
                g_platform_guard->buf_release(image.pixels, map->args->owner);
            }
        }
    }
    rpg_shadows_put(map, &page);
    answer = (answer == REDDO2D_READ) ? map->args->page_put(map->args->context, &page) : answer;
    g_platform_guard->buf_release(page.pixels, map->args->owner);
    return answer;
}

// ---- the text ----

// ` <key> <number>` onto the text
static void rpg_number_put(VerbaLinea *out, const char *key, unsigned int number)
{
    mmgr_line_ch(out, ' ');
    mmgr_line_put(out, key);
    mmgr_line_ch(out, ' ');
    mmgr_line_decimal(out, number, 1u);
}

// a flag with the name `name`, and with `number` after it where that is not 0
static void rpg_flag_put(VerbaLinea *out, const char *name, unsigned int number)
{
    mmgr_line_put(out, "        property name ");
    mmgr_line_put(out, name);
    if (number != 0u)
    {
        mmgr_line_ch(out, '_');
        mmgr_line_decimal(out, number, 1u);
    }
    mmgr_line_put(out, " type bool value true\n");
}

// the flags of the passage `number` onto the text
static void rpg_passage_put(VerbaLinea *out, unsigned int number)
{
    const unsigned int sides = number & RPG_FLAG_SIDES;
    const unsigned int kinds = number >> RPG_KINDS_AT;
    const unsigned int terrain = (number >> RPG_TERRAIN_AT) & 0x0fu;
    if (sides == RPG_FLAG_SIDES)
    {
        rpg_flag_put(out, "solid", 0u);
    }
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        if ((sides != RPG_FLAG_SIDES) && (((sides >> at) & 1u) != 0u))
        {
            rpg_flag_put(out, s_sides[at], 0u);
        }
    }
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        if (((kinds >> at) & 1u) != 0u)
        {
            rpg_flag_put(out, s_kinds[at], 0u);
        }
    }
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        if (((number >> (RPG_CELL_VEHICLES_AT + at)) & 1u) != 0u)
        {
            rpg_flag_put(out, s_vehicles[at], 0u);
        }
    }
    if (terrain != 0u)
    {
        rpg_flag_put(out, "terrain", terrain);
    }
}

// the tileset of the map onto the text: its image, the flags of its passages and its regions, and its water
static void rpg_tileset_put(const RpgMap *map, VerbaLinea *out)
{
    const unsigned int rows = (map->tiles + RPG_COLUMNS - 1u) / RPG_COLUMNS;
    mmgr_line_put(out, "  tileset firstgid 1 name tiles");
    rpg_number_put(out, "tilewidth", map->side);
    rpg_number_put(out, "tileheight", map->side);
    rpg_number_put(out, "tilecount", rows * RPG_COLUMNS);
    rpg_number_put(out, "columns", RPG_COLUMNS);
    mmgr_line_put(out, " :\n    image source \"");
    mmgr_line_put(out, map->args->image);
    mmgr_line_put(out, "\"");
    rpg_number_put(out, "width", RPG_COLUMNS * map->side);
    rpg_number_put(out, "height", rows * map->side);
    mmgr_line_ch(out, '\n');
    for (unsigned int key = 1u; key < RPG_KEYS; key += 1u)
    {
        const unsigned int slot = map->slots[key];
        const unsigned int steps = rpg_steps(map, key);
        const int flagged = key > RPG_KEY_PASSAGE;
        if ((slot == 0u) || (!flagged && (steps == 1u)))
        {
            continue;
        }
        mmgr_line_put(out, "    tile");
        rpg_number_put(out, "id", slot - 1u);
        mmgr_line_put(out, flagged ? " :\n      properties :\n" : " :\n      animation :\n");
        if (key > RPG_KEY_REGION)
        {
            rpg_flag_put(out, map->regions, key - RPG_KEY_REGION);
        }
        else if (flagged)
        {
            rpg_passage_put(out, key - RPG_KEY_PASSAGE);
        }
        for (unsigned int step = 0u; !flagged && (step < steps); step += 1u)
        {
            mmgr_line_put(out, "        frame");
            rpg_number_put(out, "tileid", slot - 1u + rpg_step(map, key, step));
            rpg_number_put(out, "duration", rpg_time(map, key));
            mmgr_line_ch(out, '\n');
        }
        mmgr_line_put(out, "      end\n    end\n");
    }
    mmgr_line_put(out, "  end\n");
}

// The place plus 1 in the image of what a layer has at a cell. With a `priority` only the tiles of that priority are in
// the layer. A priority past the last one counts as the last one
static unsigned int rpg_slot(const RpgMap *map, unsigned int layer, unsigned int priority, unsigned int column,
                             unsigned int row)
{
    const unsigned int key = rpg_key(map, layer, column, row);
    const unsigned int own = (key < RPG_KEY_EDGE) ? (map->flags[key] >> RPG_FLAG_PRIORITY) : 0u;
    const int is = (priority == 0u) || (((own < RPG_PRIORITIES) ? own : RPG_PRIORITIES) == priority);
    return is ? map->slots[key] : 0u;
}

// The layer `layer` onto the text, where it has something: 1, or 0. With a `priority` it has the tiles of that one
static int rpg_layer_put(const RpgMap *map, unsigned int layer, unsigned int priority, unsigned int number,
                         VerbaLinea *out)
{
    int has = 0;
    for (unsigned int place = 0u; !has && (place < (map->width * map->height)); place += 1u)
    {
        has = rpg_slot(map, layer, priority, place % map->width, place / map->width) != 0u;
    }
    if (!has)
    {
        return 0;
    }
    mmgr_line_put(out, "  layer");
    rpg_number_put(out, "id", number);
    mmgr_line_put(out, " name \"");
    mmgr_line_put(out, (layer == RPG_LAYER_REGION) ? map->regions : s_layers[layer]);
    if (priority != 0u)
    {
        mmgr_line_put(out, " priority ");
        mmgr_line_decimal(out, priority, 1u);
    }
    mmgr_line_put(out, "\"");
    rpg_number_put(out, "width", map->width);
    rpg_number_put(out, "height", map->height);
    mmgr_line_put(out, (layer >= RPG_LAYER_PASSAGE) ? " visible 0 :\n" : " :\n");
    if (priority != 0u)
    {
        // a tile of XP stands at the foot of its cell, and each priority past the first moves it down by a cell
        mmgr_line_put(out, "    properties :\n      property name tilemap_mode value individual\n"
                           "      property name sort_offset_y type int value ");
        mmgr_line_decimal(out, (priority - 1u) * map->side, 1u);
        mmgr_line_put(out, "\n    end\n");
    }
    mmgr_line_put(out, "    data encoding csv :\n");
    for (unsigned int row = 0u; row < map->height; row += 1u)
    {
        mmgr_line_put(out, "     ");
        for (unsigned int column = 0u; column < map->width; column += 1u)
        {
            mmgr_line_ch(out, ' ');
            mmgr_line_decimal(out, rpg_slot(map, layer, priority, column, row), 1u);
        }
        mmgr_line_ch(out, '\n');
    }
    mmgr_line_put(out, "    end\n  end\n");
    return 1;
}

void rpg_object_put(const RpgMap *map, unsigned int number, StatementWord name, int column, int row, VerbaLinea *out)
{
    mmgr_line_put(out, "    object");
    rpg_number_put(out, "id", number);
    // a name of a map is below REDDO2D_CHAIN_BYTES, and a longer one gives way to the number
    if ((name.length != 0u) && (name.length < REDDO2D_CHAIN_BYTES))
    {
        mmgr_line_put(out, " name \"");
        (void)mmgr_line_put_n(out, name.text, name.length);
        mmgr_line_put(out, "\"");
    }
    else if ((name.length != 0u) && (map->args->notes_out != EMBED_NULL))
    {
        VerbaLinea *const notes = &map->args->notes_out->line;
        mmgr_line_put(notes, "0: ");
        command_line_message_put(&(MessageCfg){.id = "reddo2d.note.event-name-long",
                                               .out = notes,
                                               .number_names = (const char *const[]){"number"},
                                               .numbers = (const unsigned long long[]){number},
                                               .number_count = 1u});
        mmgr_line_ch(notes, '\n');
    }
    // a place is a number of 16 bits, and a side is RPG_SIDE_MOST at most
    const int places[2] = {column * (int)map->side, row * (int)map->side};
    mmgr_line_put(out, " x ");
    mmgr_line_decimal_signed(out, places[0]);
    mmgr_line_put(out, " y ");
    mmgr_line_decimal_signed(out, places[1]);
    rpg_number_put(out, "width", map->side);
    rpg_number_put(out, "height", map->side);
    mmgr_line_ch(out, '\n');
}

// the events of the map as a layer of objects
static void rpg_events_put(const RpgMap *map, unsigned int number, VerbaLinea *out)
{
    mmgr_line_put(out, "  objectgroup");
    rpg_number_put(out, "id", number);
    mmgr_line_put(out, " name events :\n");
    rpg_reader(map)->events(map, out);
    mmgr_line_put(out, "  end\n");
}

static void rpg_text_put(const RpgMap *map, VerbaLinea *out)
{
    unsigned int number = 1u;
    mmgr_line_put(out, "map version 1.10 orientation orthogonal renderorder right-down");
    rpg_number_put(out, "width", map->width);
    rpg_number_put(out, "height", map->height);
    rpg_number_put(out, "tilewidth", map->side);
    rpg_number_put(out, "tileheight", map->side);
    mmgr_line_put(out, " infinite 0 :\n");
    rpg_tileset_put(map, out);
    for (unsigned int layer = RPG_LAYER_UNDER; layer < RPG_LAYERS; layer += 1u)
    {
        if (layer == RPG_LAYER_OVER)
        {
            rpg_events_put(map, number, out);
            number += 1u;
        }
        const int sorted = (map->form == RPG_FORM_XP) && (layer >= RPG_LAYER_OVER) && (layer < RPG_LAYER_PASSAGE);
        // Tiles of one depth with two priorities are in two rows. Thus the order of the priorities shows nothing
        for (unsigned int priority = sorted ? RPG_PRIORITIES : 0u; sorted && (priority != 0u); priority -= 1u)
        {
            number += rpg_layer_put(map, layer, priority, number, out) ? 1u : 0u;
        }
        number += (!sorted && rpg_layer_put(map, layer, 0u, number, out)) ? 1u : 0u;
    }
    mmgr_line_put(out, "end\n");
}

unsigned int reddo2d_map_rpgmaker_converted(const Reddo2dAtlasConvertCfg *args)
{
    RpgMap map;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &map, .val = 0, .bytes = EMBED_SIZEOF(map));
    map.args = args;
    map.side = RPG_SIDE;
    map.levels = RPG_SHADOWS;
    for (unsigned int level = 0u; level < RPG_SHADOWS; level += 1u)
    {
        map.kinds[level] = RPG_FLAG_KINDS;
    }
    map.time = RPG_TIME;
    map.regions = "region";
    *args->line_out = 0u;
    const RpgReader *const reader = rpg_reader(&map);
    reader->map(&map);
    // each side is REDDO2D_MAP_PLACES at most, and thus the product fits
    const embed_u64 places = (embed_u64)map.width * map.height;
    if ((places == 0u) || (places > REDDO2D_MAP_PLACES))
    {
        return (places == 0u) ? REDDO2D_READ : REDDO2D_TOO_LARGE;
    }
    // the bound of the places comes first, and thus the numbers fit a size
    const embed_word numbers = ((embed_word)places * RPG_DATA) + RPGMAKER_TILES + RPG_KEYS;
    embed_u32 *const cell =
        (embed_u32 *)g_platform_guard->temporary_buf_alloc(numbers * EMBED_SIZEOF(embed_u32), args->owner);
    if (cell == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    EMBED_CALL(memor.set, MemoriaCfg, .dst = cell, .val = 0, .bytes = numbers * EMBED_SIZEOF(embed_u32));
    map.slots = cell;
    map.flags = cell + RPG_KEYS;
    map.data = map.flags + RPGMAKER_TILES;
    reader->map(&map);
    unsigned int answer = reader->tileset(&map);
    const int sided = (map.side != 0u) && (map.side <= RPG_SIDE_MOST) && ((map.side % 4u) == 0u);
    answer = ((answer == REDDO2D_READ) && !sided) ? REDDO2D_RANGE : answer;
    for (embed_word at = 0u; (map.form == RPG_FORM_XP) && (at < (embed_word)(places * map.levels)); at += 1u)
    {
        answer = ((answer == REDDO2D_READ) && (map.data[at] >= RPGMAKER_TILES)) ? REDDO2D_TOO_LARGE : answer;
    }
    if (answer == REDDO2D_READ)
    {
        if (!rpg_slots(&map) && (args->notes_out != EMBED_NULL))
        {
            mmgr_line_put(&args->notes_out->line, "0: ");
            mmgr_line_put(&args->notes_out->line, command_line_message("reddo2d.note.flags-regions"));
            mmgr_line_ch(&args->notes_out->line, '\n');
        }
        answer = (map.tiles != 0u) ? rpg_page_put(&map) : REDDO2D_READ;
        if ((answer == REDDO2D_READ) && (map.tiles != 0u))
        {
            rpg_text_put(&map, &args->text_out->line);
            answer = mmgr_line_ok(&args->text_out->line) ? REDDO2D_READ : REDDO2D_TOO_LARGE;
        }
    }
    g_platform_guard->buf_release(cell, args->owner);
    return answer;
}

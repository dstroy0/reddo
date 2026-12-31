// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_convert_rpgmaker.c: a map of RPG Maker MV or MZ (json_text.h) as a map text that a game reads (map_text.h), with
// the image of its tiles. The source is `Tilemap` of rmmz_core.js and `Game_Map` of rmmz_objects.js.
//
// RPG Maker makes an autotile from four quarters of its image. The number of the tile tells which quarters. Thus the
// image of the map has each tile whole, and only the tiles that the map shows. A tile of water has its three pictures
// there, one after the other.
//
// A map has four layers of tiles, then its shadows, then its regions. The tileset tells which tiles draw over the
// characters. These go into layers of their own after the events. The flags of the tiles of a cell give one passage for
// the cell, and a layer that does not show has it
#include "atlas_convert_internal.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "godot_text_internal.h"
#include "json_text.h"
#include "json_text_internal.h"
#include "map.h"
#include "png_write.h"
#include "rpgmaker_tiles.h"

// the bytes of the path of an image at most, its end among them
#define RPG_PATH 512u
// the layers of the data of a map: the tiles, the shadows and the regions
#define RPG_DATA 6u
#define RPG_SHADOWS 4u
#define RPG_REGIONS 5u
// a number of a map or of a tileset at most
#define RPG_NUMBER 0xffffffffu
// the tile of a map with no size of its own, and the side of a tile at most
#define RPG_SIDE 48u
#define RPG_SIDE_MOST 256u
// the tiles in a row of the image, and the time of a picture of the water: 30 steps of 60 in a second
#define RPG_COLUMNS 32u
#define RPG_TIME 500u

// The flags of a tile: its closed sides, over the characters, a ladder, a bush, a counter and a floor that hurts. The
// tag of its terrain is in the bits from RPG_FLAG_TERRAIN up
#define RPG_FLAG_SIDES 0x0fu
#define RPG_FLAG_OVER 0x10u
#define RPG_FLAG_KINDS 0x1e0u
#define RPG_FLAG_COUNTER 0x80u
#define RPG_FLAG_TERRAIN 12u

// The keys of what the image has: a tile, the edge of a table, a shadow, a passage and a region. A passage is its
// sides, then its kinds, then its terrain, each of four bits
#define RPG_KEY_EDGE RPGMAKER_TILES
#define RPG_KEY_SHADOW (RPG_KEY_EDGE + RPGMAKER_TILES)
#define RPG_KEY_PASSAGE (RPG_KEY_SHADOW + 16u)
#define RPG_KEY_REGION (RPG_KEY_PASSAGE + 4096u)
#define RPG_KEYS (RPG_KEY_REGION + 256u)
#define RPG_KINDS_AT 4u
#define RPG_TERRAIN_AT 8u

// The layers of the map text in their order: what goes under the events, then what goes over them, then the passages
// and the regions
#define RPG_LAYER_UNDER 0u
#define RPG_LAYER_SHADOW 2u
#define RPG_LAYER_EDGE 3u
#define RPG_LAYER_OVER 6u
#define RPG_LAYER_PASSAGE 10u
#define RPG_LAYER_REGION 11u
#define RPG_LAYERS 12u

static const char *const s_layers[RPG_LAYERS] = {"layer 1", "layer 2", "shadow", "table edge", "layer 3", "layer 4",
                                                 "over 1",  "over 2",  "over 3", "over 4",     "passage", "region"};
// the layer of the data of each layer of tiles
static const unsigned int s_data[RPG_LAYER_PASSAGE] = {0u, 1u, 0u, 0u, 2u, 3u, 0u, 1u, 2u, 3u};
static const char *const s_sides[] = {"no_down", "no_left", "no_right", "no_up"};
static const char *const s_kinds[] = {"ladder", "bush", "counter", "damage"};

// The map on its way: its numbers, then its data, the flags of its tiles, and the place plus 1 of each key in the
// image. `paths` are the images of its tileset, empty for none. The image has `tiles` tiles
typedef struct
{
    const Reddo2dAtlasConvertCfg *args;
    unsigned int width;
    unsigned int height;
    unsigned int tileset;
    unsigned int scroll;
    unsigned int side;
    embed_u32 *data;
    embed_u32 *flags;
    embed_u32 *slots;
    unsigned int tiles;
    char paths[RPGMAKER_IMAGES][RPG_PATH];
} RpgMap;

// ---- the read ----

// `word` as a whole number from 0 to `most`, or 0
static unsigned int rpg_whole(StatementWord word, unsigned int most)
{
    double number = 0.0;
    const int is = statement_number(word, &number) == REDDO2D_READ;
    // the comparisons come first, and thus the cast holds its number
    return (is && (number >= 0.0) && (number <= (double)most)) ? (unsigned int)number : 0u;
}

// the value of the member `member` in the pairs of the statement of the walk from the word `from`, or `value`
static unsigned int rpg_member(const AtlasWalk *walk, unsigned int from, const char *member, unsigned int value)
{
    for (unsigned int at = from; (at + 1u) < walk->count; at += 2u)
    {
        value =
            statement_word_is(walk->words[at], member) ? rpg_whole(walk->words[at + 1u], REDDO2D_MAP_PLACES) : value;
    }
    return value;
}

// the numbers of the body of the walk into the `count` numbers at `numbers`
static void rpg_numbers(AtlasWalk *walk, embed_u32 *numbers, embed_word count)
{
    const unsigned int own = walk->inside;
    embed_word put = 0u;
    while (atlas_walk_next(walk) && (walk->inside >= own))
    {
        for (unsigned int at = 0u; (at < walk->count) && (put < count); at += 1u)
        {
            numbers[put] = rpg_whole(walk->words[at], RPG_NUMBER);
            put += 1u;
        }
    }
}

// The numbers of the map from its text. With a table for its data, the data go into it too
static void rpg_map_read(RpgMap *map)
{
    AtlasWalk walk = {.text = {map->args->text, map->args->length}};
    while (atlas_walk_next(&walk))
    {
        const int root = (walk.depth == 0u) && statement_word_is(walk.words[0], "map");
        const int set = (walk.depth == 1u) && statement_word_is(walk.words[0], "set");
        if (root || set)
        {
            map->width = rpg_member(&walk, 1u, "width", map->width);
            map->height = rpg_member(&walk, 1u, "height", map->height);
            map->tileset = rpg_member(&walk, 1u, "tilesetId", map->tileset);
            map->scroll = rpg_member(&walk, 1u, "scrollType", map->scroll);
        }
        else if ((map->data != EMBED_NULL) && walk.body && (walk.depth == 1u) &&
                 statement_word_is(walk.words[0], "data"))
        {
            rpg_numbers(&walk, map->data, (embed_word)map->width * map->height * RPG_DATA);
        }
    }
}

// The image `name` of the tileset into `path`, a path from the folder of the map. 1, or 0 past its bound
static int rpg_path(StatementWord name, char *path)
{
    path[0] = '\0';
    if ((name.length == 0u) || statement_word_is(name, "null"))
    {
        return 1;
    }
    VerbaLinea line = mmgr_line_over(path, RPG_PATH);
    mmgr_line_put(&line, "../img/tilesets/");
    godot_plain_put(&line, name);
    mmgr_line_put(&line, ".png");
    return mmgr_line_finish(&line) != 0u;
}

// A tileset with a few flags has them as one word, as in `flags [16,0]`. The call reads them from the pairs of the
// statement of the walk, from the word `from` on
static void rpg_flags_read(RpgMap *map, const AtlasWalk *walk, unsigned int from)
{
    for (unsigned int at = from; (at + 1u) < walk->count; at += 2u)
    {
        unsigned int byte = 0u;
        unsigned int put = 0u;
        const StatementWord word = walk->words[at + 1u];
        const int is = statement_word_is(walk->words[at], "flags") && (word.length > 2u) && (word.text[0] == '[');
        // the brackets are no part of the numbers
        const StatementWord list = is ? (StatementWord){word.text + 1, word.length - 2u} : (StatementWord){"", 0u};
        StatementWord number = json_number_next(list, &byte);
        while ((number.length != 0u) && (put < RPGMAKER_TILES))
        {
            map->flags[put] = rpg_whole(number, RPG_NUMBER);
            put += 1u;
            number = json_number_next(list, &byte);
        }
    }
}

// the names of the images and the flags of the tileset whose statements begin at the place of `walk`: 1, or 0 for a
// name past its bound
static int rpg_tileset_read(RpgMap *map, AtlasWalk *walk)
{
    const unsigned int own = walk->inside;
    int fits = 1;
    // the pairs of an item come after its two first words
    rpg_flags_read(map, walk, 2u);
    while (atlas_walk_next(walk) && (walk->inside >= own))
    {
        if ((walk->depth == own) && walk->body && statement_word_is(walk->words[0], "tilesetNames"))
        {
            const unsigned int names = walk->inside;
            unsigned int at = 0u;
            while (atlas_walk_next(walk) && (walk->inside >= names))
            {
                const int named = (walk->count == 2u) && (at < RPGMAKER_IMAGES);
                fits = (!named || rpg_path(walk->words[1], map->paths[at])) && fits;
                at += 1u;
            }
        }
        else if ((walk->depth == own) && walk->body && statement_word_is(walk->words[0], "flags"))
        {
            rpg_numbers(walk, map->flags, RPGMAKER_TILES);
        }
        else if ((walk->depth == own) && statement_word_is(walk->words[0], "set"))
        {
            rpg_flags_read(map, walk, 1u);
        }
    }
    return fits;
}

// The file `name` of the folder of the map as its text into `text`. The answer is REDDO2D_READ, or REDDO2D_NO_IMAGE for
// a file that is not there or that does not read
static unsigned int rpg_file(const RpgMap *map, const char *name, PlatformText *text)
{
    char *bytes = EMBED_NULL;
    embed_word length = 0u;
    unsigned int root = 0u;
    unsigned int line = 0u;
    if ((map->args->file == EMBED_NULL) || !map->args->file(map->args->context, name, &bytes, &length))
    {
        return REDDO2D_NO_IMAGE;
    }
    const unsigned int answer =
        EMBED_CALL(reddo2d_json_text.imported, Reddo2dJsonTextCfg, .text = bytes,
                   // a file is below REDDO2D_FILE_BYTES
                   .length = (unsigned int)length, .program = REDDO2D_JSON_RPGMAKER, .text_out = text,
                   .owner = map->args->owner, .root_out = &root, .line_out = &line);
    g_platform_guard->buf_release(bytes, map->args->owner);
    return (answer == REDDO2D_READ) ? REDDO2D_READ : REDDO2D_NO_IMAGE;
}

// The tileset of the map from the list of the tilesets. The answer is REDDO2D_READ, REDDO2D_NO_IMAGE for a list or a
// tileset that is not there, or REDDO2D_TEXT_LONG
static unsigned int rpg_tilesets_read(RpgMap *map)
{
    PlatformText text;
    platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(map->args->owner), PLATFORM_TIER_MOVABLE);
    unsigned int answer = rpg_file(map, "Tilesets.json", &text);
    const char *const bytes = (answer == REDDO2D_READ) ? platform_text_bytes(&text) : EMBED_NULL;
    // the text is below REDDO2D_FILE_BYTES, its bound
    AtlasWalk walk = {.text = {bytes, (bytes != EMBED_NULL) ? (unsigned int)platform_text_size(&text) : 0u}};
    unsigned int items = 0u;
    answer = REDDO2D_NO_IMAGE;
    while (atlas_walk_next(&walk))
    {
        if ((walk.depth == 1u) && statement_word_is(walk.words[0], "item"))
        {
            // the place of a tileset in the list is its number
            const int is = (items == map->tileset) && walk.body;
            items += 1u;
            answer = is ? (rpg_tileset_read(map, &walk) ? REDDO2D_READ : REDDO2D_TEXT_LONG) : answer;
        }
    }
    platform_text_ended(&text);
    return answer;
}

// the side of a tile of the project, which `System.json` of MZ can have
static unsigned int rpg_side(const RpgMap *map)
{
    PlatformText text;
    platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(map->args->owner), PLATFORM_TIER_MOVABLE);
    const char *const bytes =
        (rpg_file(map, "System.json", &text) == REDDO2D_READ) ? platform_text_bytes(&text) : EMBED_NULL;
    // the text is below REDDO2D_FILE_BYTES, its bound
    AtlasWalk walk = {.text = {bytes, (bytes != EMBED_NULL) ? (unsigned int)platform_text_size(&text) : 0u}};
    unsigned int side = RPG_SIDE;
    while (atlas_walk_next(&walk))
    {
        const int set = (walk.depth == 1u) && statement_word_is(walk.words[0], "set");
        // the members of the root follow its two first words
        side = set ? rpg_member(&walk, 1u, "tileSize", side) : side;
        side = (walk.depth == 0u) ? rpg_member(&walk, 2u, "tileSize", side) : side;
    }
    platform_text_ended(&text);
    return side;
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

// the tile where it draws and has an image, else 0
static unsigned int rpg_drawn(const RpgMap *map, unsigned int tile)
{
    const unsigned int image = rpgmaker_tile_image(tile);
    return ((image < RPGMAKER_IMAGES) && (map->paths[image][0] != '\0')) ? tile : 0u;
}

// whether the tile is a counter that draws its legs, as a tile of the second image does
static int rpg_table(const RpgMap *map, unsigned int tile)
{
    return (rpgmaker_tile_image(tile) == RPGMAKER_IMAGE_A2) && ((rpg_flags(map, tile) & RPG_FLAG_COUNTER) != 0u);
}

// the key of the edge of a table that goes down into the cell from the cell above it, 0 for none
static unsigned int rpg_edge(const RpgMap *map, unsigned int column, unsigned int row)
{
    const int loops = (map->scroll == 1u) || (map->scroll == 3u);
    if ((row == 0u) && !loops)
    {
        return 0u;
    }
    const unsigned int above = rpg_at(map, 1u, column, (row != 0u) ? (row - 1u) : (map->height - 1u));
    const unsigned int ground = rpgmaker_tile_image(rpg_at(map, 0u, column, row));
    const int wall = (ground == RPGMAKER_IMAGE_A3) || (ground == RPGMAKER_IMAGE_A4);
    const int is = rpg_table(map, above) && !rpg_table(map, rpg_at(map, 1u, column, row)) && !wall;
    return (is && (rpg_drawn(map, above) != 0u)) ? (RPG_KEY_EDGE + above) : 0u;
}

// The passage of a cell, 0 for one with nothing of its own. The first tile from the top with no star tells of a side
static unsigned int rpg_passage(const RpgMap *map, unsigned int column, unsigned int row)
{
    unsigned int open = 0u;
    unsigned int closed = 0u;
    unsigned int kinds = 0u;
    unsigned int terrain = 0u;
    for (unsigned int layer = RPG_SHADOWS; layer != 0u; layer -= 1u)
    {
        const unsigned int flags = rpg_flags(map, rpg_at(map, layer - 1u, column, row));
        const unsigned int told = ((flags & RPG_FLAG_OVER) != 0u) ? 0u : (RPG_FLAG_SIDES & ~(open | closed));
        open |= told & ~flags;
        closed |= told & flags;
        kinds |= flags & RPG_FLAG_KINDS;
        terrain = (terrain == 0u) ? ((flags >> RPG_FLAG_TERRAIN) & 0x0fu) : terrain;
    }
    // the game closes a side that no tile tells of
    return (RPG_FLAG_SIDES & ~open) | ((kinds >> 5u) << RPG_KINDS_AT) | (terrain << RPG_TERRAIN_AT);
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
    case RPG_LAYER_EDGE:
        return rpg_edge(map, column, row);
    case RPG_LAYER_PASSAGE:
        number = rpg_passage(map, column, row);
        return (number != 0u) ? (RPG_KEY_PASSAGE + number) : 0u;
    case RPG_LAYER_REGION:
        number = rpg_at(map, RPG_REGIONS, column, row) & 0xffu;
        return (number != 0u) ? (RPG_KEY_REGION + number) : 0u;
    default:
        number = rpg_at(map, s_data[layer], column, row);
        return (((rpg_flags(map, number) & RPG_FLAG_OVER) != 0u) == (layer >= RPG_LAYER_OVER)) ? rpg_drawn(map, number)
                                                                                               : 0u;
    }
}

// the pictures of the key: more than one for a tile of water
static unsigned int rpg_pictures(unsigned int key)
{
    return (key < RPG_KEY_EDGE) ? rpgmaker_tile_pictures(key) : 1u;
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
            has |= 1u << (9u + (number >> RPG_TERRAIN_AT));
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
        map->tiles += is ? rpg_pictures(key) : 0u;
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
        const int is = (map->slots[key] != 0u) && (rpgmaker_tile_image(tile) == at);
        const unsigned int pictures = is ? rpg_pictures(key) : 0u;
        for (unsigned int picture = 0u; picture < pictures; picture += 1u)
        {
            RpgmakerPart parts[RPGMAKER_PARTS];
            const unsigned int count = edge ? rpgmaker_edge_parts(tile, parts)
                                            : rpgmaker_tile_parts(tile, picture, rpg_table(map, tile), parts);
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
        used = (map->slots[key] != 0u) && (rpgmaker_tile_image(key % RPGMAKER_TILES) == at);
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
            answer = map->args->pixels(map->args->context, map->paths[at], &image) ? REDDO2D_READ : REDDO2D_NO_IMAGE;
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
    const unsigned int terrain = number >> RPG_TERRAIN_AT;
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
        const unsigned int steps = (key < RPG_KEY_EDGE) ? rpgmaker_tile_steps(key) : 1u;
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
            rpg_flag_put(out, "region", key - RPG_KEY_REGION);
        }
        else if (flagged)
        {
            rpg_passage_put(out, key - RPG_KEY_PASSAGE);
        }
        for (unsigned int step = 0u; !flagged && (step < steps); step += 1u)
        {
            mmgr_line_put(out, "        frame");
            // the water goes over its three pictures and back, and a fall goes over them in a circle
            rpg_number_put(out, "tileid", slot - 1u + ((step == 3u) ? 1u : step));
            rpg_number_put(out, "duration", RPG_TIME);
            mmgr_line_ch(out, '\n');
        }
        mmgr_line_put(out, "      end\n    end\n");
    }
    mmgr_line_put(out, "  end\n");
}

// The layer `layer` onto the text, where it has something: 1, or 0
static int rpg_layer_put(const RpgMap *map, unsigned int layer, unsigned int number, VerbaLinea *out)
{
    int has = 0;
    for (unsigned int place = 0u; !has && (place < (map->width * map->height)); place += 1u)
    {
        has = map->slots[rpg_key(map, layer, place % map->width, place / map->width)] != 0u;
    }
    if (!has)
    {
        return 0;
    }
    mmgr_line_put(out, "  layer");
    rpg_number_put(out, "id", number);
    mmgr_line_put(out, " name \"");
    mmgr_line_put(out, s_layers[layer]);
    mmgr_line_put(out, "\"");
    rpg_number_put(out, "width", map->width);
    rpg_number_put(out, "height", map->height);
    mmgr_line_put(out, (layer >= RPG_LAYER_PASSAGE) ? " visible 0 :\n" : " :\n");
    mmgr_line_put(out, "    data encoding csv :\n");
    for (unsigned int row = 0u; row < map->height; row += 1u)
    {
        mmgr_line_put(out, "     ");
        for (unsigned int column = 0u; column < map->width; column += 1u)
        {
            mmgr_line_ch(out, ' ');
            mmgr_line_decimal(out, map->slots[rpg_key(map, layer, column, row)], 1u);
        }
        mmgr_line_ch(out, '\n');
    }
    mmgr_line_put(out, "    end\n  end\n");
    return 1;
}

// the event whose statement the walk is at, as an object with its name and its place
static void rpg_event_put(const RpgMap *map, AtlasWalk *walk, VerbaLinea *out)
{
    const unsigned int own = walk->inside;
    StatementWord name = {"", 0u};
    for (unsigned int at = 1u; (at + 1u) < walk->count; at += 2u)
    {
        name = statement_word_is(walk->words[at], "name") ? walk->words[at + 1u] : name;
    }
    const unsigned int number = rpg_member(walk, 1u, "id", 0u);
    unsigned int column = rpg_member(walk, 1u, "x", 0u);
    unsigned int row = rpg_member(walk, 1u, "y", 0u);
    while (walk->body && atlas_walk_next(walk) && (walk->inside >= own))
    {
        // a page has members with these names too, one deeper
        const int set = (walk->depth == own) && statement_word_is(walk->words[0], "set");
        name = (set && (walk->count > 2u) && statement_word_is(walk->words[1], "name")) ? walk->words[2] : name;
        column = set ? rpg_member(walk, 1u, "x", column) : column;
        row = set ? rpg_member(walk, 1u, "y", row) : row;
        walk->body = 1;
    }
    mmgr_line_put(out, "    object");
    rpg_number_put(out, "id", number);
    // a name of a map is below REDDO2D_CHAIN_BYTES, and a longer one gives way to the number
    if ((name.length != 0u) && (name.length < REDDO2D_CHAIN_BYTES))
    {
        mmgr_line_put(out, " name \"");
        (void)mmgr_line_put_n(out, name.text, name.length);
        mmgr_line_put(out, "\"");
    }
    rpg_number_put(out, "x", column * map->side);
    rpg_number_put(out, "y", row * map->side);
    rpg_number_put(out, "width", map->side);
    rpg_number_put(out, "height", map->side);
    mmgr_line_ch(out, '\n');
}

// the events of the map as a layer of objects
static void rpg_events_put(const RpgMap *map, unsigned int number, VerbaLinea *out)
{
    AtlasWalk walk = {.text = {map->args->text, map->args->length}};
    int events = 0;
    mmgr_line_put(out, "  objectgroup");
    rpg_number_put(out, "id", number);
    mmgr_line_put(out, " name events :\n");
    while (atlas_walk_next(&walk))
    {
        events = (walk.depth == 1u) ? statement_word_is(walk.words[0], "events") : events;
        if (events && (walk.depth == 2u) && statement_word_is(walk.words[0], "event"))
        {
            rpg_event_put(map, &walk, out);
        }
    }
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
        number += rpg_layer_put(map, layer, number, out) ? 1u : 0u;
    }
    mmgr_line_put(out, "end\n");
}

unsigned int reddo2d_map_rpgmaker_converted(const Reddo2dAtlasConvertCfg *args)
{
    RpgMap map;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &map, .val = 0, .bytes = EMBED_SIZEOF(map));
    map.args = args;
    *args->line_out = 0u;
    rpg_map_read(&map);
    // each side is REDDO2D_MAP_PLACES at most, and thus the product fits
    const embed_u64 places = (embed_u64)map.width * map.height;
    if ((places == 0u) || (places > REDDO2D_MAP_PLACES))
    {
        return (places == 0u) ? REDDO2D_READ : REDDO2D_TOO_LARGE;
    }
    map.side = rpg_side(&map);
    if ((map.side == 0u) || (map.side > RPG_SIDE_MOST) || ((map.side % 4u) != 0u))
    {
        return REDDO2D_RANGE;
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
    rpg_map_read(&map);
    unsigned int answer = rpg_tilesets_read(&map);
    if (answer == REDDO2D_READ)
    {
        if (!rpg_slots(&map) && (args->notes_out != EMBED_NULL))
        {
            mmgr_line_put(&args->notes_out->line,
                          "0: the map has more regions than a game can hold flags, and thus the "
                          "map of the game has no region\n");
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

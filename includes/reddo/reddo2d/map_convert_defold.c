// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_convert_defold.c: a tile map of Defold (defold_text.h) as a map text that a game reads (map_text.h). The source
// is `comp_tilegrid.cpp` and `TileSetUtil.java` of Defold.
//
// Defold counts the rows of a map up from 0, and a cell can be below 0. The map text begins at the cell at the top left
// of them all. A tile of Defold flips first, and then it turns with the clock. Tiled turns a tile by a flip across its
// diagonal, which goes before the two others.
//
// The layers go by their `z`, the lowest one first. The tile source gives the image and the sizes of a tile. The name
// of the collision group of a tile is a flag of that tile
#include "atlas_convert_internal.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "defold_text.h"
#include "godot_text_internal.h"

// the bytes of a path at most, its end among them, and the cells of a map at most
#define TILES_PATH 1024u
#define TILES_CELLS 16777216.0
// the flips of a tile in the number of Tiled
#define TILES_FLIP_ACROSS 0x80000000u
#define TILES_FLIP_DOWN 0x40000000u
#define TILES_FLIP_DIAGONAL 0x20000000u

// A layer: its name, its height, whether it shows, and the place of its first statement with the line before that
typedef struct
{
    StatementWord name;
    double height;
    unsigned int hidden;
    unsigned int order;
    unsigned int at;
    unsigned int line;
} TilesLayer;

// The numbers of a tile source, in the order of their members
#define TILES_WIDTH 0u
#define TILES_HEIGHT 1u
#define TILES_MARGIN 2u
#define TILES_SPACING 3u
#define TILES_NUMBERS 4u

// The map on its way. It has its layers with their count, the least and the most cell of each axis, and the path of its
// tile source. `cells` is 0 for a map with no cell
typedef struct
{
    const Reddo2dAtlasConvertCfg *args;
    TilesLayer *layers;
    unsigned int layers_count;
    StatementWord source;
    double least[2];
    double most[2];
    unsigned int cells;
} TilesMap;

// whether the statement of the walk is the member `member` with one value
static int tiles_member(const AtlasWalk *walk, const char *member)
{
    return !walk->body && (walk->count == 2u) && statement_word_is(walk->words[0], member);
}

// the value of the statement of the walk as a number
static double tiles_number(const AtlasWalk *walk)
{
    double number = 0.0;
    (void)statement_number(walk->words[1], &number);
    return number;
}

static int tiles_order(const void *one, const void *other)
{
    // Explicit casts read the two records as the sort gives them
    const TilesLayer *const first = (const TilesLayer *)one;
    const TilesLayer *const second = (const TilesLayer *)other;
    const int height = (first->height > second->height) - (first->height < second->height);
    return (height != 0) ? height : ((first->order > second->order) - (first->order < second->order));
}

// The cell whose statements begin at the place of `walk`, up to the end of its body. Its place goes into `place`, and
// the answer is its tile with the flips of Tiled
static embed_u32 tiles_cell(AtlasWalk *walk, double *place)
{
    const unsigned int own = walk->inside;
    double tile = 0.0;
    int across = 0;
    int down = 0;
    int turned = 0;
    place[0] = 0.0;
    place[1] = 0.0;
    while (atlas_walk_next(walk) && (walk->inside >= own))
    {
        place[0] = tiles_member(walk, "x") ? tiles_number(walk) : place[0];
        place[1] = tiles_member(walk, "y") ? tiles_number(walk) : place[1];
        tile = tiles_member(walk, "tile") ? tiles_number(walk) : tile;
        across = tiles_member(walk, "h_flip") ? (tiles_number(walk) != 0.0) : across;
        down = tiles_member(walk, "v_flip") ? (tiles_number(walk) != 0.0) : down;
        turned = tiles_member(walk, "rotate90") ? (tiles_number(walk) != 0.0) : turned;
    }
    // a turn changes the two flips: the one down goes away from the one across, and that one becomes the one down
    const int flips[2] = {turned ? !down : across, turned ? across : down};
    // the tiles of a source are far below 2^29, and the number 0 of Tiled is no tile
    const embed_u32 number = ((tile >= 0.0) && (tile < 536870911.0)) ? ((embed_u32)tile + 1u) : 0u;
    return (number == 0u) ? 0u
                          : (number | (flips[0] ? TILES_FLIP_ACROSS : 0u) | (flips[1] ? TILES_FLIP_DOWN : 0u) |
                             (turned ? TILES_FLIP_DIAGONAL : 0u));
}

// The layer whose statements begin at the place of `walk`. A walk with no table counts it, with the cells of the map
static void tiles_layer(TilesMap *map, AtlasWalk *walk)
{
    const unsigned int own = walk->inside;
    TilesLayer layer = {.name = {"", 0u}, .order = map->layers_count, .at = walk->at, .line = walk->line};
    while (atlas_walk_next(walk) && (walk->inside >= own))
    {
        if ((walk->depth == own) && walk->body && statement_word_is(walk->words[0], "cell"))
        {
            double place[2];
            (void)tiles_cell(walk, place);
            for (unsigned int axis = 0u; axis < 2u; axis += 1u)
            {
                const int first = map->cells == 0u;
                map->least[axis] = (first || (place[axis] < map->least[axis])) ? place[axis] : map->least[axis];
                map->most[axis] = (first || (place[axis] > map->most[axis])) ? place[axis] : map->most[axis];
            }
            map->cells += 1u;
        }
        else if (walk->depth == own)
        {
            layer.name = tiles_member(walk, "id") ? walk->words[1] : layer.name;
            layer.height = tiles_member(walk, "z") ? tiles_number(walk) : layer.height;
            layer.hidden = tiles_member(walk, "is_visible") ? (tiles_number(walk) == 0.0) : layer.hidden;
        }
    }
    if (map->layers != EMBED_NULL)
    {
        map->layers[map->layers_count] = layer;
    }
    map->layers_count += 1u;
}

// each layer of the text, for the table that is there or for its count
static void tiles_walked(TilesMap *map)
{
    AtlasWalk walk = {.text = {map->args->text, map->args->length}};
    map->layers_count = 0u;
    map->cells = 0u;
    while (atlas_walk_next(&walk))
    {
        if ((walk.depth == 0u) && walk.body && statement_word_is(walk.words[0], "layers"))
        {
            tiles_layer(map, &walk);
        }
        else if (walk.depth == 0u)
        {
            map->source = tiles_member(&walk, "tile_set") ? walk.words[1] : map->source;
        }
    }
}

// ---- the tile source ----

// the path of the word `word` into `path` of TILES_PATH bytes: 1, or 0 past its bound
static int tiles_path(StatementWord word, char *path)
{
    VerbaLinea line = mmgr_line_over(path, TILES_PATH);
    godot_plain_put(&line, word);
    return mmgr_line_finish(&line) != 0u;
}

// The flags of the tiles of the source: each hull of the text is that of the next tile, and its group is a flag
static void tiles_groups_put(StatementWord text, VerbaLinea *out)
{
    AtlasWalk walk = {.text = text};
    unsigned int tile = 0u;
    while (atlas_walk_next(&walk))
    {
        if (!((walk.depth == 0u) && walk.body && statement_word_is(walk.words[0], "convex_hulls")))
        {
            continue;
        }
        const unsigned int own = walk.inside;
        // the group of a hull that gives none is `tile`, as tile_ddf.proto has it
        StatementWord group = {"tile", 4u};
        while (atlas_walk_next(&walk) && (walk.inside >= own))
        {
            group = tiles_member(&walk, "collision_group") ? walk.words[1] : group;
        }
        if (group.length != 0u)
        {
            mmgr_line_put(out, "    tile id ");
            mmgr_line_decimal(out, tile, 1u);
            mmgr_line_put(out, " :\n      properties :\n        property name \"");
            (void)mmgr_line_put_n(out, group.text, group.length);
            mmgr_line_put(out, "\" type bool value true\n      end\n    end\n");
        }
        tile += 1u;
    }
}

// The tileset of the map from the text `text` of its tile source. The size of a tile goes into `size`. The answer is
// REDDO2D_READ, REDDO2D_NO_IMAGE, REDDO2D_TEXT_LONG, or REDDO2D_RANGE for a source with no size of a tile
static unsigned int tiles_source_put(const TilesMap *map, StatementWord text, VerbaLinea *out, unsigned int *size)
{
    static const char *const s_numbers[TILES_NUMBERS] = {"tile_width", "tile_height", "tile_margin", "tile_spacing"};
    double numbers[TILES_NUMBERS] = {0.0, 0.0, 0.0, 0.0};
    StatementWord image = {"", 0u};
    AtlasWalk walk = {.text = text};
    char path[TILES_PATH];
    unsigned int up = 0u;
    unsigned int width = 0u;
    unsigned int height = 0u;
    while (atlas_walk_next(&walk))
    {
        image = ((walk.depth == 0u) && tiles_member(&walk, "image")) ? walk.words[1] : image;
        for (unsigned int at = 0u; (walk.depth == 0u) && (at < TILES_NUMBERS); at += 1u)
        {
            numbers[at] = tiles_member(&walk, s_numbers[at]) ? tiles_number(&walk) : numbers[at];
        }
    }
    if (!tiles_path(image, path))
    {
        return REDDO2D_TEXT_LONG;
    }
    if ((image.length == 0u) || !map->args->sized(map->args->context, path, &up, &width, &height))
    {
        return REDDO2D_NO_IMAGE;
    }
    const int sized = (numbers[TILES_WIDTH] >= 1.0) && (numbers[TILES_HEIGHT] >= 1.0) &&
                      (numbers[TILES_WIDTH] < 32768.0) && (numbers[TILES_HEIGHT] < 32768.0) &&
                      (numbers[TILES_MARGIN] >= 0.0) && (numbers[TILES_MARGIN] < 32768.0) &&
                      (numbers[TILES_SPACING] >= 0.0) && (numbers[TILES_SPACING] < 32768.0);
    if (!sized)
    {
        return REDDO2D_RANGE;
    }
    // the comparisons come first, and thus each cast holds its number
    size[0] = (unsigned int)numbers[TILES_WIDTH];
    size[1] = (unsigned int)numbers[TILES_HEIGHT];
    const unsigned int margin = (unsigned int)numbers[TILES_MARGIN];
    // the margin of Defold goes round each tile, and thus two of them stand between two tiles
    const unsigned int spacing = (unsigned int)numbers[TILES_SPACING] + (2u * margin);
    const unsigned int columns = (width + (unsigned int)numbers[TILES_SPACING]) / (size[0] + spacing);
    const unsigned int rows = (height + (unsigned int)numbers[TILES_SPACING]) / (size[1] + spacing);
    mmgr_line_put(out, "  tileset firstgid 1 name tiles tilewidth ");
    mmgr_line_decimal(out, size[0], 1u);
    mmgr_line_put(out, " tileheight ");
    mmgr_line_decimal(out, size[1], 1u);
    mmgr_line_put(out, " spacing ");
    mmgr_line_decimal(out, spacing, 1u);
    mmgr_line_put(out, " margin ");
    mmgr_line_decimal(out, margin, 1u);
    mmgr_line_put(out, " tilecount ");
    mmgr_line_decimal(out, (embed_u64)columns * rows, 1u);
    mmgr_line_put(out, " columns ");
    mmgr_line_decimal(out, columns, 1u);
    mmgr_line_put(out, " :\n    image source \"");
    for (unsigned int at = 0u; at < up; at += 1u)
    {
        mmgr_line_put(out, "../");
    }
    const unsigned int first = ((image.length != 0u) && (image.text[0] == '/')) ? 1u : 0u;
    (void)mmgr_line_put_n(out, image.text + first, image.length - first);
    mmgr_line_put(out, "\" width ");
    mmgr_line_decimal(out, width, 1u);
    mmgr_line_put(out, " height ");
    mmgr_line_decimal(out, height, 1u);
    mmgr_line_ch(out, '\n');
    tiles_groups_put(text, out);
    mmgr_line_put(out, "  end\n");
    return REDDO2D_READ;
}

// The tileset of the map onto `out`, from the file of its tile source, which the caller loads
static unsigned int tiles_tileset_put(const TilesMap *map, VerbaLinea *out, unsigned int *size)
{
    char path[TILES_PATH];
    char *bytes = EMBED_NULL;
    embed_word length = 0u;
    if (!tiles_path(map->source, path))
    {
        return REDDO2D_TEXT_LONG;
    }
    if ((map->args->file == EMBED_NULL) || !map->args->file(map->args->context, path, &bytes, &length))
    {
        return REDDO2D_NO_IMAGE;
    }
    PlatformText text;
    unsigned int line = 0u;
    platform_text_begun(&text, REDDO2D_FILE_BYTES, platform_owner_place(map->args->owner), PLATFORM_TIER_MOVABLE);
    unsigned int answer =
        EMBED_CALL(reddo2d_defold_text.imported, Reddo2dDefoldTextCfg, .text = bytes,
                   // a file is below REDDO2D_FILE_BYTES
                   .length = (unsigned int)length, .text_out = &text, .owner = map->args->owner, .line_out = &line);
    const char *const made = (answer == REDDO2D_READ) ? platform_text_bytes(&text) : EMBED_NULL;
    // a source that does not read gives no tiles, as one that is not there
    answer = (made != EMBED_NULL)
                 ? tiles_source_put(map, (StatementWord){made, (unsigned int)platform_text_size(&text)}, out, size)
                 : REDDO2D_NO_IMAGE;
    platform_text_ended(&text);
    g_platform_guard->buf_release(bytes, map->args->owner);
    return answer;
}

// ---- the map ----

// The layer `layer` with the number `number` onto `out`, through the `cells` numbers at `grid` of `wide` in a row
static void tiles_layer_put(const TilesMap *map, const TilesLayer *layer, unsigned int number, embed_u32 *grid,
                            unsigned int wide, unsigned int tall, VerbaLinea *out)
{
    AtlasWalk walk = {.text = {map->args->text, map->args->length}, .at = layer->at, .line = layer->line, .inside = 1u};
    EMBED_CALL(memor.set, MemoriaCfg, .dst = grid, .val = 0,
               .bytes = (embed_word)wide * tall * EMBED_SIZEOF(embed_u32));
    while (atlas_walk_next(&walk) && (walk.inside != 0u))
    {
        if ((walk.depth == 1u) && walk.body && statement_word_is(walk.words[0], "cell"))
        {
            double place[2];
            const embed_u32 tile = tiles_cell(&walk, place);
            // the place is inside the least and the most cell, and thus each difference is inside the grid
            const unsigned int column = (unsigned int)(place[0] - map->least[0]);
            const unsigned int row = (unsigned int)(map->most[1] - place[1]);
            grid[((embed_word)row * wide) + column] = tile;
        }
    }
    mmgr_line_put(out, "  layer id ");
    mmgr_line_decimal(out, number, 1u);
    mmgr_line_put(out, " name \"");
    (void)mmgr_line_put_n(out, layer->name.text, layer->name.length);
    mmgr_line_put(out, "\" width ");
    mmgr_line_decimal(out, wide, 1u);
    mmgr_line_put(out, " height ");
    mmgr_line_decimal(out, tall, 1u);
    mmgr_line_put(out, (layer->hidden != 0u) ? " visible 0 :\n" : " :\n");
    mmgr_line_put(out, "    data encoding csv :\n");
    for (unsigned int row = 0u; row < tall; row += 1u)
    {
        mmgr_line_put(out, "     ");
        for (unsigned int column = 0u; column < wide; column += 1u)
        {
            mmgr_line_ch(out, ' ');
            mmgr_line_decimal(out, grid[((embed_word)row * wide) + column], 1u);
        }
        mmgr_line_ch(out, '\n');
    }
    mmgr_line_put(out, "    end\n  end\n");
}

unsigned int reddo2d_map_defold_converted(const Reddo2dAtlasConvertCfg *args)
{
    TilesMap map = {.args = args, .source = {"", 0u}};
    *args->line_out = 0u;
    tiles_walked(&map);
    // the numbers of a cell are whole numbers of 32 bits, and thus each side is a number that a double holds
    const double sides[2] = {(map.most[0] - map.least[0]) + 1.0, (map.most[1] - map.least[1]) + 1.0};
    if ((map.cells == 0u) || (map.source.length == 0u))
    {
        return REDDO2D_READ;
    }
    if ((sides[0] * sides[1]) > TILES_CELLS)
    {
        return REDDO2D_TOO_LARGE;
    }
    // the product is inside its bound, and so is each side
    const unsigned int wide = (unsigned int)sides[0];
    const unsigned int tall = (unsigned int)sides[1];
    const embed_word layers = (embed_word)map.layers_count * EMBED_SIZEOF(TilesLayer);
    unsigned char *const cell = (unsigned char *)g_platform_guard->temporary_buf_alloc(
        layers + ((embed_word)wide * tall * EMBED_SIZEOF(embed_u32)), args->owner);
    if (cell == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    // a layer begins with a pointer, and so the numbers of 32 bits follow the layers in line
    map.layers = (TilesLayer *)(void *)cell;
    embed_u32 *const grid = (embed_u32 *)(void *)(cell + layers);
    tiles_walked(&map);
    PlatformText tileset;
    unsigned int size[2] = {0u, 0u};
    platform_text_begun(&tileset, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    unsigned int answer = tiles_tileset_put(&map, &tileset.line, size);
    if ((answer == REDDO2D_READ) && (statement_sorted(map.layers, map.layers_count, EMBED_SIZEOF(TilesLayer),
                                                      tiles_order, args->owner) == REDDO2D_NONE))
    {
        answer = REDDO2D_NO_CELL;
    }
    const char *const text = (answer == REDDO2D_READ) ? platform_text_bytes(&tileset) : EMBED_NULL;
    answer = ((answer == REDDO2D_READ) && (text == EMBED_NULL)) ? REDDO2D_NO_CELL : answer;
    if (answer == REDDO2D_READ)
    {
        VerbaLinea *const out = &args->text_out->line;
        const unsigned int values[] = {wide, tall, size[0], size[1]};
        static const char *const s_keys[] = {" width ", " height ", " tilewidth ", " tileheight "};
        mmgr_line_put(out, "map version 1.10 orientation orthogonal renderorder right-down");
        for (unsigned int at = 0u; at < (EMBED_SIZEOF(values) / EMBED_SIZEOF(values[0])); at += 1u)
        {
            mmgr_line_put(out, s_keys[at]);
            mmgr_line_decimal(out, values[at], 1u);
        }
        mmgr_line_put(out, " infinite 0 :\n");
        // the text is below REDDO2D_FILE_BYTES, which a size holds
        (void)mmgr_line_put_n(out, text, (embed_word)platform_text_size(&tileset));
        for (unsigned int at = 0u; at < map.layers_count; at += 1u)
        {
            tiles_layer_put(&map, &map.layers[at], at + 1u, grid, wide, tall, out);
        }
        mmgr_line_put(out, "end\n");
        answer = mmgr_line_ok(out) ? REDDO2D_READ : REDDO2D_TOO_LARGE;
    }
    platform_text_ended(&tileset);
    g_platform_guard->buf_release(cell, args->owner);
    return answer;
}

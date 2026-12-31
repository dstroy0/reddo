// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_convert_godot.c: the tile maps of a scene of Godot 3 or 4 (godot_text.h) as a map text that a game reads
// (map_text.h). The image of their tiles comes with it. The source is `draw_tile` of `tile_map_layer.cpp`,
// `map_to_local` of `tile_set.cpp` and `update_dirty_quadrants` of `tile_map.cpp` of Godot.
//
// A tile of Godot can have any size, and a place, turns and a color of its own. Thus the image of the map has each tile
// that a layer shows as the layer shows it. All of them stand in boxes of one size, which holds the largest of them.
// The box has one place from its cell, and the map needs one tileset alone.
//
// A pixel of a turned tile takes its place from the end of the way back. The flips go first there, and then the
// transpose, as the shader of Godot has it
#include "cellularum_laboro/cellularum_laboro.h"
#include "map_convert_godot_internal.h"
#include "memoria_operor/memoria_operor.h"
#include "png_write.h"

// The side of a box of the image, and of a cell, at most. Then the width of the image where one box does not pass it
#define TILES_SIDE 4096u
#define TILES_WIDE 4096u
// the flags of a map that are not of the custom data
#define TILES_FLAGS 3u

// The image and the grid of the map on their way. `left` and `top` are the place of a box from the top left of its
// cell. `least` is the first column and the first row of the map
typedef struct
{
    GridMap map;
    GridForm grid;
    int left;
    int top;
    unsigned int width;
    unsigned int height;
    unsigned int columns;
    unsigned int boxes;
    int least[2];
    unsigned int wide;
    unsigned int tall;
    int named;
} TilesMap;

// ---- the tables ----

static int tiles_key_order(const void *one, const void *other)
{
    // Explicit casts read the two records as the sort gives them
    const GridKey *const first = (const GridKey *)one;
    const GridKey *const second = (const GridKey *)other;
    const unsigned int left[5] = {first->set, first->source, first->x, first->y, first->other};
    const unsigned int right[5] = {second->set, second->source, second->x, second->y, second->other};
    int order = 0;
    for (unsigned int at = 0u; (order == 0) && (at < 5u); at += 1u)
    {
        order = (left[at] > right[at]) - (left[at] < right[at]);
    }
    return order;
}

// the order of two layers: by their height, and then as the scene has them
static int tiles_layer_order(const void *one, const void *other)
{
    // Explicit casts read the two records as the sort gives them
    const GridLayer *const first = (const GridLayer *)one;
    const GridLayer *const second = (const GridLayer *)other;
    const int height = (first->place.height > second->place.height) - (first->place.height < second->place.height);
    return (height != 0) ? height : ((first->order > second->order) - (first->order < second->order));
}

// The keys sorted with each one once: their count
static unsigned int tiles_keys_kept(GridKey *keys, unsigned int count)
{
    unsigned int kept = 0u;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        if ((kept == 0u) || (tiles_key_order(&keys[kept - 1u], &keys[at]) != 0))
        {
            keys[kept] = keys[at];
            kept += 1u;
        }
    }
    return kept;
}

// The table of the tiles with a record for each key, and the tile of each cell of the map. The table goes into `cell`
// for the caller to give back. 1, or 0 with no memory
static int tiles_made(GridMap *map, GridTile **cell)
{
    const embed_word bytes = (embed_word)map->cells_count * EMBED_SIZEOF(GridKey);
    GridKey *const sorted = (GridKey *)g_platform_guard->temporary_buf_alloc(bytes, map->args->owner);
    if (sorted == EMBED_NULL)
    {
        return 0;
    }
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = sorted, .src = map->keys, .bytes = bytes);
    // two cells with one tile are no refusal here
    const int put = statement_sorted(sorted, map->cells_count, EMBED_SIZEOF(GridKey), tiles_key_order,
                                     map->args->owner) != REDDO2D_NONE;
    map->tiles_count = put ? tiles_keys_kept(sorted, map->cells_count) : 0u;
    map->tiles = put ? (GridTile *)g_platform_guard->temporary_buf_alloc(
                           (embed_word)map->tiles_count * EMBED_SIZEOF(GridTile), map->args->owner)
                     : EMBED_NULL;
    *cell = map->tiles;
    for (unsigned int at = 0u; (map->tiles != EMBED_NULL) && (at < map->tiles_count); at += 1u)
    {
        map->tiles[at] = (GridTile){.key = sorted[at],
                                    .image = REDDO2D_NONE,
                                    .span = {1.0, 1.0},
                                    .color = {1.0, 1.0, 1.0, 1.0},
                                    .frames = 1u,
                                    .speed = 1.0};
        for (unsigned int frame = 0u; frame < GRID_FRAMES; frame += 1u)
        {
            map->tiles[at].durations[frame] = 1.0;
        }
    }
    for (unsigned int at = 0u; (map->tiles != EMBED_NULL) && (at < map->cells_count); at += 1u)
    {
        unsigned int low = 0u;
        unsigned int high = map->tiles_count;
        while (low < high)
        {
            const unsigned int middle = low + ((high - low) / 2u);
            const int before = tiles_key_order(&map->tiles[middle].key, &map->keys[at]) < 0;
            low = before ? (middle + 1u) : low;
            high = before ? high : middle;
        }
        map->cells[at].tile = low;
    }
    g_platform_guard->buf_release(sorted, map->args->owner);
    return map->tiles != EMBED_NULL;
}

// ---- the grid ----

// the grid of a layer, with the sides of a cell at its scale
static GridForm tiles_form(const GridMap *map, const GridLayer *layer)
{
    GridForm form = map->sets[layer->set].form;
    form.cell[0] *= layer->place.scale[0];
    form.cell[1] *= layer->place.scale[1];
    return form;
}

// `number` as a whole number, the one below it for a number with a part
static int tiles_floor(double number)
{
    const int fits = (number > -1073741824.0) && (number < 1073741824.0);
    // the comparisons come first, and thus the cast holds its number
    const int whole = fits ? (int)number : 0;
    return whole - (((double)whole > number) ? 1 : 0);
}

// whether a map can have the grid: whole sides of a cell from 1 to TILES_SIDE, and one of the four forms
static int tiles_form_fits(const GridForm *form)
{
    int fits = form->form <= GRID_HEXAGON;
    for (unsigned int axis = 0u; axis < 2u; axis += 1u)
    {
        const double side = form->cell[axis];
        fits = fits && (side >= 1.0) && (side <= (double)TILES_SIDE) && ((double)tiles_floor(side) == side);
    }
    return fits;
}

// The place of a cell of Godot in the grid of a map of Tiled, `at` with its column and its row. `map_to_local` gives
// the middle of a cell in halves of a cell along the lines, and in whole lines
static void tiles_place(const GridForm *form, const GridCell *cell, int *at)
{
    const int along = (form->axis == 0u) ? cell->x : cell->y;
    const int across = (form->axis == 0u) ? cell->y : cell->x;
    if (form->form == GRID_SQUARE)
    {
        at[0] = cell->x;
        at[1] = cell->y;
        return;
    }
    int half = 0;
    int line = 0;
    switch (form->layout)
    {
    case 0u:
        half = (2 * along) + (across & 1);
        line = across;
        break;
    case 1u:
        half = (2 * along) + (1 - (across & 1));
        line = across;
        break;
    case 2u:
        // the steps to the right are along the lines on the one axis, and across them on the other
        half = (form->axis == 0u) ? ((2 * cell->x) + cell->y) : cell->y;
        line = (form->axis == 0u) ? cell->y : ((2 * cell->x) + cell->y);
        break;
    case 3u:
        half = (form->axis == 0u) ? cell->x : ((2 * cell->y) + cell->x);
        line = (form->axis == 0u) ? ((2 * cell->y) + cell->x) : cell->x;
        break;
    case 4u:
        half = (form->axis == 0u) ? (cell->x + cell->y) : (cell->y - cell->x);
        line = (form->axis == 0u) ? (cell->y - cell->x) : (cell->x + cell->y);
        break;
    default:
        half = (form->axis == 0u) ? (cell->x - cell->y) : (cell->x + cell->y);
        line = (form->axis == 0u) ? (cell->x + cell->y) : (cell->x - cell->y);
        break;
    }
    // each cell of the map moves by the same half where the lines begin the other way
    half += (half ^ line) & 1;
    if (form->form == GRID_ISOMETRIC)
    {
        const int right = (form->axis == 0u) ? half : line;
        const int down = (form->axis == 0u) ? line : half;
        // both are even or both are odd, and thus each half is whole
        at[0] = (right + down) / 2;
        at[1] = (down - right) / 2;
        return;
    }
    const int column = (half - (line & 1)) / 2;
    at[0] = (form->axis == 0u) ? column : line;
    at[1] = (form->axis == 0u) ? line : column;
}

// The layers that share the grid of the first one, and the bounds of their cells. A layer with another grid stays out
// with a note, and so does one whose tile set is not there. 1, or 0 for a map past the bounds of map.h
static int tiles_grid(TilesMap *tiles)
{
    GridMap *const map = &tiles->map;
    int most[2] = {0, 0};
    unsigned int kept = 0u;
    int any = 0;
    for (unsigned int layer = 0u; layer < map->layers_count; layer += 1u)
    {
        const GridLayer own = map->layers[layer];
        const GridForm form = tiles_form(map, &own);
        const int read = map->sets[own.set].read != 0u;
        const int fits = read && tiles_form_fits(&form);
        tiles->grid = ((kept == 0u) && fits) ? form : tiles->grid;
        const int same = (form.form == tiles->grid.form) && (form.axis == tiles->grid.axis) &&
                         (form.layout == tiles->grid.layout) && (form.cell[0] == tiles->grid.cell[0]) &&
                         (form.cell[1] == tiles->grid.cell[1]);
        if (!fits || !same)
        {
            grid_noted(map, own.name,
                       !read   ? " has a tile set that is not in the project, and it is not in the map"
                       : !fits ? " has a cell with no whole size, and it is not in the map"
                               : " has another grid than the first one, and it is not in the map");
            continue;
        }
        map->layers[kept] = own;
        kept += 1u;
        for (unsigned int at = own.first; at < (own.first + own.count); at += 1u)
        {
            int place[2];
            if (map->tiles[map->cells[at].tile].found == 0u)
            {
                continue;
            }
            tiles_place(&tiles->grid, &map->cells[at], place);
            for (unsigned int axis = 0u; axis < 2u; axis += 1u)
            {
                tiles->least[axis] = (!any || (place[axis] < tiles->least[axis])) ? place[axis] : tiles->least[axis];
                most[axis] = (!any || (place[axis] > most[axis])) ? place[axis] : most[axis];
            }
            any = 1;
        }
    }
    map->layers_count = kept;
    if (!any)
    {
        return 1;
    }
    // a place is a sum of some numbers of 16 bits, and thus each difference is far inside an int
    tiles->wide = (unsigned int)(most[0] - tiles->least[0]) + 1u;
    tiles->tall = (unsigned int)(most[1] - tiles->least[1]) + 1u;
    return ((unsigned long long)tiles->wide * tiles->tall) <= REDDO2D_MAP_PLACES;
}

// ---- the image ----

// the scale of the layers with the tile `tile`
static const double *tiles_scale(const GridMap *map, const GridTile *tile)
{
    return map->sets[tile->key.set].scale;
}

// the size of the tile on `axis` of its cell in pixels of the map
static double tiles_size(const GridMap *map, const GridTile *tile, unsigned int axis)
{
    const int turned = (tile->turns & GRID_TRANSPOSE) != 0u;
    return tile->span[turned ? (1u - axis) : axis] * tiles_scale(map, tile)[axis];
}

// Whether each tile has a size. A tile of Godot 3 with no part of its image takes the size of the image, and it has
// none where that is not there
static int tiles_whole(const GridMap *map)
{
    int whole = 1;
    for (unsigned int at = 0u; at < map->tiles_count; at += 1u)
    {
        const GridTile *const tile = &map->tiles[at];
        whole = whole && ((tile->found == 0u) || ((tile->span[0] > 0.0) && (tile->span[1] > 0.0)));
    }
    return whole;
}

// The box that holds each tile of the map, and the place of each tile in the image. 1, or 0 for an image past its bound
static int tiles_boxed(TilesMap *tiles)
{
    GridMap *const map = &tiles->map;
    double least[2] = {0.0, 0.0};
    double most[2] = {0.0, 0.0};
    for (unsigned int at = 0u; at < map->tiles_count; at += 1u)
    {
        GridTile *const tile = &map->tiles[at];
        if (tile->found == 0u)
        {
            continue;
        }
        for (unsigned int axis = 0u; axis < 2u; axis += 1u)
        {
            const double from = tile->origin[axis] * tiles_scale(map, tile)[axis];
            const double to = from + tiles_size(map, tile, axis);
            least[axis] = ((tiles->boxes == 0u) || (from < least[axis])) ? from : least[axis];
            most[axis] = ((tiles->boxes == 0u) || (to > most[axis])) ? to : most[axis];
        }
        tile->slot = tiles->boxes;
        tiles->boxes += tile->frames;
    }
    tiles->left = tiles_floor(least[0]);
    tiles->top = tiles_floor(least[1]);
    const int wide = -tiles_floor(-most[0]) - tiles->left;
    const int tall = -tiles_floor(-most[1]) - tiles->top;
    if ((wide < 1) || (tall < 1) || (wide > (int)TILES_SIDE) || (tall > (int)TILES_SIDE))
    {
        return 0;
    }
    // both are from 1 to TILES_SIDE
    tiles->width = (unsigned int)wide;
    tiles->height = (unsigned int)tall;
    const unsigned int across = TILES_WIDE / tiles->width;
    tiles->columns = (tiles->boxes < across) ? tiles->boxes : across;
    const unsigned int rows = (tiles->boxes + tiles->columns - 1u) / tiles->columns;
    return ((unsigned long long)rows * tiles->height) <= REDDO2D_PNG_SIDE;
}

// the pixel `color` times the color of the tile
static Color tiles_tinted(const GridTile *tile, Color color)
{
    const unsigned int channels[4] = {RED_OF(color), GREEN_OF(color), BLUE_OF(color), ALPHA_OF(color)};
    unsigned int made[4];
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        const double share = (double)channels[at] * tile->color[at];
        const double kept = (share > 0.0) ? ((share < 255.0) ? share : 255.0) : 0.0;
        // the number is from 0 to 255, and the half rounds it
        made[at] = (unsigned int)(kept + 0.5);
    }
    return RGBA(made[0], made[1], made[2], made[3]);
}

// The place of the middle of the pixel `pixel` of a box in the tile, as a share of its size on `axis`. It is below 0 or
// from 1 up outside the tile
static double tiles_share(const TilesMap *tiles, const GridTile *tile, unsigned int axis, unsigned int pixel)
{
    const double from = tile->origin[axis] * tiles_scale(&tiles->map, tile)[axis];
    const double start = (axis == 0u) ? (double)tiles->left : (double)tiles->top;
    return ((start + (double)pixel + 0.5) - from) / tiles_size(&tiles->map, tile, axis);
}

// the pixel of `image` at the share `shares` of the picture whose corner is `corner`, clear outside the image
static Color tiles_sampled(const GridTile *tile, const double *corner, const double *shares, const Raster *image)
{
    const int turned = (tile->turns & GRID_TRANSPOSE) != 0u;
    int from[2];
    for (unsigned int axis = 0u; axis < 2u; axis += 1u)
    {
        const unsigned int own = turned ? (1u - axis) : axis;
        const int flipped = (tile->turns & ((own == 0u) ? GRID_FLIP_ACROSS : GRID_FLIP_DOWN)) != 0u;
        const double share = flipped ? (1.0 - shares[own]) : shares[own];
        const double most = tile->span[axis] - 1.0;
        const double way = (double)tiles_floor(share * tile->span[axis]);
        from[axis] = tiles_floor(corner[axis]) + tiles_floor((way < most) ? way : most);
    }
    // the comparisons come first, and thus each cast holds its number
    const int inside = (from[0] >= 0) && (from[1] >= 0) && ((unsigned int)from[0] < image->width) &&
                       ((unsigned int)from[1] < image->height);
    return inside ? image->pixels[((embed_word)(unsigned int)from[1] * image->width) + (unsigned int)from[0]] : 0u;
}

// the picture `frame` of the tile `tile` of `image` into its box of `page`
static void tiles_picture_put(const TilesMap *tiles, const GridTile *tile, unsigned int frame, const Raster *image,
                              Raster *page)
{
    const unsigned int slot = tile->slot + frame;
    const unsigned int left = (slot % tiles->columns) * tiles->width;
    const unsigned int top = (slot / tiles->columns) * tiles->height;
    const unsigned int column = (tile->across != 0u) ? (frame % tile->across) : frame;
    const unsigned int row = (tile->across != 0u) ? (frame / tile->across) : 0u;
    const double corner[2] = {tile->corner[0] + ((double)column * tile->apart[0]),
                              tile->corner[1] + ((double)row * tile->apart[1])};
    for (unsigned int y = 0u; y < tiles->height; y += 1u)
    {
        double shares[2] = {0.0, tiles_share(tiles, tile, 1u, y)};
        const int inside = (shares[1] >= 0.0) && (shares[1] < 1.0);
        for (unsigned int x = 0u; inside && (x < tiles->width); x += 1u)
        {
            shares[0] = tiles_share(tiles, tile, 0u, x);
            if ((shares[0] >= 0.0) && (shares[0] < 1.0))
            {
                page->pixels[(((embed_word)top + y) * page->width) + left + x] =
                    tiles_tinted(tile, tiles_sampled(tile, corner, shares, image));
            }
        }
    }
}

// The image of the map, which goes to the caller. The answer is REDDO2D_READ, REDDO2D_NO_IMAGE, REDDO2D_NO_CELL, or a
// refusal of the caller
static unsigned int tiles_page_put(const TilesMap *tiles)
{
    const GridMap *const map = &tiles->map;
    Raster page = {.width = tiles->columns * tiles->width,
                   .height = ((tiles->boxes + tiles->columns - 1u) / tiles->columns) * tiles->height};
    // each side is REDDO2D_PNG_SIDE at most, and thus the bytes fit a size
    const embed_word bytes = (embed_word)page.width * page.height * EMBED_SIZEOF(Color);
    page.pixels = (Color *)g_platform_guard->temporary_buf_alloc(bytes, map->args->owner);
    if (page.pixels == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    EMBED_CALL(memor.set, MemoriaCfg, .dst = page.pixels, .val = 0, .bytes = bytes);
    unsigned int answer = REDDO2D_READ;
    for (unsigned int image = 0u; (answer == REDDO2D_READ) && (image < map->images_count); image += 1u)
    {
        Raster raster = {.pixels = EMBED_NULL};
        for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < map->tiles_count); at += 1u)
        {
            const GridTile *const tile = &map->tiles[at];
            if ((tile->found == 0u) || (tile->image != image))
            {
                continue;
            }
            if (raster.pixels == EMBED_NULL)
            {
                answer = map->args->pixels(map->args->context, map->images[image], &raster) ? REDDO2D_READ
                                                                                            : REDDO2D_NO_IMAGE;
            }
            for (unsigned int frame = 0u; (answer == REDDO2D_READ) && (frame < tile->frames); frame += 1u)
            {
                tiles_picture_put(tiles, tile, frame, &raster, &page);
            }
        }
        if ((answer == REDDO2D_READ) && (raster.pixels != EMBED_NULL))
        {
            g_platform_guard->buf_release(raster.pixels, map->args->owner);
        }
    }
    answer = (answer == REDDO2D_READ) ? map->args->page_put(map->args->context, &page) : answer;
    g_platform_guard->buf_release(page.pixels, map->args->owner);
    return answer;
}

// ---- the text ----

// ` <key> <number>` onto the text
static void tiles_number_put(VerbaLinea *out, const char *key, double number)
{
    mmgr_line_ch(out, ' ');
    mmgr_line_put(out, key);
    mmgr_line_ch(out, ' ');
    // 0 has no sign in a text
    mmgr_line_general(out, (number == 0.0) ? 0.0 : number, 9u, 0u, EMBED_FALSE);
}

static void tiles_flag_put(VerbaLinea *out, const char *name)
{
    mmgr_line_put(out, "        property name \"");
    mmgr_line_put(out, name);
    mmgr_line_put(out, "\" type bool value true\n");
}

// the flags of the tile `tile` with their body, where it has one
static void tiles_flags_put(const TilesMap *tiles, const GridTile *tile, VerbaLinea *out)
{
    const GridSet *const set = &tiles->map.sets[tile->key.set];
    mmgr_line_put(out, "      properties :\n");
    for (unsigned int at = 0u; tiles->named && (at < GRID_NAMES); at += 1u)
    {
        if ((((tile->flags >> at) & 1u) != 0u) && (set->names[at][0] != '\0'))
        {
            tiles_flag_put(out, set->names[at]);
        }
    }
    const int one_way = (tile->flags & GRID_FLAG_ONE_WAY) != 0u;
    // a map can hold a solid tile only where its cells are boxes
    const int solid = ((tile->flags & GRID_FLAG_WHOLE) != 0u) && !one_way && (tiles->grid.form == GRID_SQUARE);
    if ((tile->flags & GRID_FLAG_SHAPE) != 0u)
    {
        tiles_flag_put(out, "collision");
    }
    if (one_way)
    {
        tiles_flag_put(out, "one_way");
    }
    if (solid)
    {
        tiles_flag_put(out, "solid");
    }
    mmgr_line_put(out, "      end\n");
}

// The pictures of the tile with their times. The end of each picture rounds once from the start of all of them
static void tiles_frames_put(const GridTile *tile, VerbaLinea *out)
{
    const double speed = (tile->speed > 0.0) ? tile->speed : 1.0;
    double time = 0.0;
    int before = 0;
    mmgr_line_put(out, "      animation :\n");
    for (unsigned int frame = 0u; frame < tile->frames; frame += 1u)
    {
        time += tile->durations[frame];
        const int past = tiles_floor(((time * 1000.0) / speed) + 0.5);
        mmgr_line_put(out, "        frame");
        tiles_number_put(out, "tileid", (double)(tile->slot + frame));
        tiles_number_put(out, "duration", (double)(past - before));
        mmgr_line_ch(out, '\n');
        before = past;
    }
    mmgr_line_put(out, "      end\n");
}

// the head of the map and its tileset
static void tiles_head_put(const TilesMap *tiles, VerbaLinea *out)
{
    static const char *const s_forms[] = {"orthogonal", "isometric", "hexagonal", "hexagonal"};
    const GridMap *const map = &tiles->map;
    const GridForm *const grid = &tiles->grid;
    const unsigned int rows = (tiles->boxes + tiles->columns - 1u) / tiles->columns;
    mmgr_line_put(out, "map version 1.10 orientation ");
    mmgr_line_put(out, s_forms[grid->form]);
    mmgr_line_put(out, " renderorder right-down");
    tiles_number_put(out, "width", (double)tiles->wide);
    tiles_number_put(out, "height", (double)tiles->tall);
    tiles_number_put(out, "tilewidth", grid->cell[0]);
    tiles_number_put(out, "tileheight", grid->cell[1]);
    if (grid->form >= GRID_HALF_OFFSET)
    {
        const unsigned int across = (grid->axis == 0u) ? 1u : 0u;
        // The lines of a hexagon are three quarters of a cell apart, and those of a square a whole cell. The straight
        // side of Tiled gives that way
        tiles_number_put(out, "hexsidelength",
                         (double)tiles_floor(grid->cell[across] * ((grid->form == GRID_HEXAGON) ? 0.5 : 1.0)));
        mmgr_line_put(out, (across != 0u) ? " staggeraxis y" : " staggeraxis x");
        mmgr_line_put(out, ((tiles->least[across] & 1) == 0) ? " staggerindex odd" : " staggerindex even");
    }
    mmgr_line_put(out, " infinite 0 :\n  tileset firstgid 1 name tiles");
    tiles_number_put(out, "tilewidth", (double)tiles->width);
    tiles_number_put(out, "tileheight", (double)tiles->height);
    tiles_number_put(out, "tilecount", (double)rows * tiles->columns);
    tiles_number_put(out, "columns", (double)tiles->columns);
    mmgr_line_put(out, " :\n");
    // Tiled puts the foot of a tile at the foot of its cell
    const double down = ((double)tiles->top + (double)tiles->height) - grid->cell[1];
    if ((tiles->left != 0) || (down != 0.0))
    {
        mmgr_line_put(out, "    tileoffset");
        tiles_number_put(out, "x", (double)tiles->left);
        tiles_number_put(out, "y", down);
        mmgr_line_ch(out, '\n');
    }
    mmgr_line_put(out, "    image source \"");
    mmgr_line_put(out, map->args->image);
    mmgr_line_ch(out, '"');
    tiles_number_put(out, "width", (double)tiles->columns * tiles->width);
    tiles_number_put(out, "height", (double)rows * tiles->height);
    mmgr_line_ch(out, '\n');
    for (unsigned int at = 0u; at < map->tiles_count; at += 1u)
    {
        const GridTile *const tile = &map->tiles[at];
        if ((tile->found != 0u) && ((tile->flags != 0u) || (tile->frames > 1u)))
        {
            mmgr_line_put(out, "    tile");
            tiles_number_put(out, "id", (double)tile->slot);
            mmgr_line_put(out, " :\n");
            if (tile->flags != 0u)
            {
                tiles_flags_put(tiles, tile, out);
            }
            if (tile->frames > 1u)
            {
                tiles_frames_put(tile, out);
            }
            mmgr_line_put(out, "    end\n");
        }
    }
    mmgr_line_put(out, "  end\n");
}

// the color of a layer as Tiled has it, where it is not white
static void tiles_color_put(const double *color, VerbaLinea *out)
{
    static const unsigned int s_order[4] = {3u, 0u, 1u, 2u};
    embed_u32 whole = 0u;
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        const double share = color[s_order[at]] * 255.0;
        const double kept = (share > 0.0) ? ((share < 255.0) ? share : 255.0) : 0.0;
        // the number is from 0 to 255, and the half rounds it
        whole = (whole << 8u) | (embed_u32)(kept + 0.5);
    }
    if (whole != 0xffffffffu)
    {
        mmgr_line_put(out, " tintcolor \"#");
        mmgr_line_hex(out, whole, 8u);
        mmgr_line_ch(out, '"');
    }
}

// The layer `at` of the map, through the numbers at `grid`, one for each place of the map
static void tiles_layer_put(const TilesMap *tiles, unsigned int at, embed_u32 *grid, VerbaLinea *out)
{
    const GridMap *const map = &tiles->map;
    const GridLayer *const layer = &map->layers[at];
    const embed_word places = (embed_word)tiles->wide * tiles->tall;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = grid, .val = 0, .bytes = places * EMBED_SIZEOF(embed_u32));
    for (unsigned int cell = layer->first; cell < (layer->first + layer->count); cell += 1u)
    {
        const GridTile *const tile = &map->tiles[map->cells[cell].tile];
        if (tile->found != 0u)
        {
            int place[2];
            tiles_place(&tiles->grid, &map->cells[cell], place);
            // the bounds of the map hold each of its cells
            const unsigned int column = (unsigned int)(place[0] - tiles->least[0]);
            const unsigned int row = (unsigned int)(place[1] - tiles->least[1]);
            grid[((embed_word)row * tiles->wide) + column] = tile->slot + 1u;
        }
    }
    mmgr_line_put(out, "  layer");
    tiles_number_put(out, "id", (double)(at + 1u));
    mmgr_line_put(out, " name \"");
    // a name of a map is below REDDO2D_CHAIN_BYTES
    const unsigned int length =
        (layer->name.length < REDDO2D_CHAIN_BYTES) ? layer->name.length : (REDDO2D_CHAIN_BYTES - 1u);
    (void)mmgr_line_put_n(out, layer->name.text, length);
    mmgr_line_ch(out, '"');
    tiles_number_put(out, "width", (double)tiles->wide);
    tiles_number_put(out, "height", (double)tiles->tall);
    mmgr_line_put(out, (layer->place.shows != 0u) ? "" : " visible 0");
    tiles_color_put(layer->place.color, out);
    static const char *const s_offsets[2] = {"offsetx", "offsety"};
    for (unsigned int axis = 0u; axis < 2u; axis += 1u)
    {
        const double way = layer->place.at[axis] - map->layers[0].place.at[axis];
        if (way != 0.0)
        {
            tiles_number_put(out, s_offsets[axis], way);
        }
    }
    mmgr_line_put(out, " :\n    data encoding csv :\n");
    for (unsigned int row = 0u; row < tiles->tall; row += 1u)
    {
        mmgr_line_put(out, "     ");
        for (unsigned int column = 0u; column < tiles->wide; column += 1u)
        {
            mmgr_line_ch(out, ' ');
            mmgr_line_decimal(out, grid[((embed_word)row * tiles->wide) + column], 1u);
        }
        mmgr_line_ch(out, '\n');
    }
    mmgr_line_put(out, "    end\n  end\n");
}

// The map text of the layers. The answer is REDDO2D_READ, REDDO2D_NO_CELL or REDDO2D_TOO_LARGE
static unsigned int tiles_text_put(const TilesMap *tiles)
{
    const Reddo2dAtlasConvertCfg *const args = tiles->map.args;
    embed_u32 *const grid = (embed_u32 *)g_platform_guard->temporary_buf_alloc(
        (embed_word)tiles->wide * tiles->tall * EMBED_SIZEOF(embed_u32), args->owner);
    if (grid == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    VerbaLinea *const out = &args->text_out->line;
    tiles_head_put(tiles, out);
    for (unsigned int at = 0u; at < tiles->map.layers_count; at += 1u)
    {
        tiles_layer_put(tiles, at, grid, out);
    }
    mmgr_line_put(out, "end\n");
    g_platform_guard->buf_release(grid, args->owner);
    return mmgr_line_ok(out) ? REDDO2D_READ : REDDO2D_TOO_LARGE;
}

// ---- the conversion ----

// a note with no layer in it
static void tiles_noted(const Reddo2dAtlasConvertCfg *args, const char *text)
{
    if (args->notes_out != EMBED_NULL)
    {
        mmgr_line_put(&args->notes_out->line, text);
    }
}

// whether a map can hold each name of the custom data of its sets as a flag
static int tiles_names_fit(const GridMap *map)
{
    unsigned int count = 0u;
    for (unsigned int set = 0u; set < map->sets_count; set += 1u)
    {
        for (unsigned int at = 0u; at < GRID_NAMES; at += 1u)
        {
            count += (map->sets[set].names[at][0] != '\0') ? 1u : 0u;
        }
    }
    return count <= (REDDO2D_MAP_FLAGS - TILES_FLAGS);
}

// the map from its cells, whose tiles are in the table
static unsigned int tiles_converted(TilesMap *tiles)
{
    GridMap *const map = &tiles->map;
    unsigned int answer = grid_sets_read(map);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    if (statement_sorted(map->layers, map->layers_count, EMBED_SIZEOF(GridLayer), tiles_layer_order,
                         map->args->owner) == REDDO2D_NONE)
    {
        return REDDO2D_NO_CELL;
    }
    if (!tiles_grid(tiles))
    {
        return REDDO2D_TOO_LARGE;
    }
    if (tiles->wide == 0u)
    {
        // no layer shows a tile, and there is no map
        return REDDO2D_READ;
    }
    if (!tiles_whole(map))
    {
        return REDDO2D_NO_IMAGE;
    }
    if (!tiles_boxed(tiles))
    {
        return REDDO2D_TOO_LARGE;
    }
    tiles->named = tiles_names_fit(map);
    if (!tiles->named)
    {
        tiles_noted(map->args, "0: the tile sets have more custom data than a map can hold flags, and the map has none "
                               "of them\n");
    }
    const double line = tiles->grid.cell[(tiles->grid.axis == 0u) ? 1u : 0u];
    if ((tiles->grid.form == GRID_HEXAGON) && ((double)tiles_floor(line * 0.25) != (line * 0.25)))
    {
        tiles_noted(map->args,
                    "0: the lines of the hexagons are not a whole number of pixels apart, and the map rounds "
                    "that way down\n");
    }
    answer = tiles_page_put(tiles);
    return (answer == REDDO2D_READ) ? tiles_text_put(tiles) : answer;
}

unsigned int reddo2d_map_godot_converted(const Reddo2dAtlasConvertCfg *args)
{
    *args->line_out = 0u;
    TilesMap tiles;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &tiles, .val = 0, .bytes = EMBED_SIZEOF(tiles));
    GridMap *const map = &tiles.map;
    map->args = args;
    const embed_word layers = (embed_word)GRID_LAYERS * EMBED_SIZEOF(GridLayer);
    const embed_word sets = (embed_word)GRID_SETS * EMBED_SIZEOF(GridSet);
    unsigned char *const tables = (unsigned char *)g_platform_guard->temporary_buf_alloc(
        layers + sets + ((embed_word)GRID_IMAGES * GRID_PATH), args->owner);
    if (tables == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    // the records of both tables begin with a pointer, and the paths are bytes
    map->layers = (GridLayer *)(void *)tables;
    map->sets = (GridSet *)(void *)(tables + layers);
    map->images = (char (*)[GRID_PATH])(void *)(tables + layers + sets);
    PlatformText bytes;
    platform_text_begun(&bytes, REDDO2D_FILE_BYTES, platform_owner_place(args->owner), PLATFORM_TIER_MOVABLE);
    map->bytes = &bytes;
    unsigned int answer = grid_scene_read(map);
    // a cell takes 8 bytes of the data at least, and both records are below 32 bytes
    const embed_word cells = ((embed_word)platform_text_size(&bytes) / 8u) + 1u;
    void *rows = EMBED_NULL;
    if ((answer == REDDO2D_READ) && (map->layers_count != 0u))
    {
        rows = g_platform_guard->temporary_buf_alloc(cells * (EMBED_SIZEOF(GridCell) + EMBED_SIZEOF(GridKey)),
                                                     args->owner);
        map->cells = (GridCell *)rows;
        map->keys = (rows != EMBED_NULL) ? (GridKey *)(void *)(map->cells + cells) : EMBED_NULL;
        answer = ((rows != EMBED_NULL) && grid_cells_read(map)) ? REDDO2D_READ : REDDO2D_NO_CELL;
    }
    GridTile *table = EMBED_NULL;
    if ((answer == REDDO2D_READ) && (map->cells_count != 0u))
    {
        answer = tiles_made(map, &table) ? tiles_converted(&tiles) : REDDO2D_NO_CELL;
    }
    if (table != EMBED_NULL)
    {
        g_platform_guard->buf_release(table, args->owner);
    }
    if (rows != EMBED_NULL)
    {
        g_platform_guard->buf_release(rows, args->owner);
    }
    platform_text_ended(&bytes);
    g_platform_guard->buf_release(tables, args->owner);
    return answer;
}

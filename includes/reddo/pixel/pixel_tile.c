// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_tile.c: the tilemaps and their tilesets. A tool draws on the pixels of a tilemap as on those of an image. The
// put then takes the pixels apart into tiles again
#include "pixel.h"

// the columns and the rows of a tilemap over the whole sprite
static unsigned int map_side(unsigned int side, unsigned int tile)
{
    return (side + tile - 1u) / tile;
}

// the image `*place` as one that no other state of the history holds
static int image_own(PixelImage **place)
{
    if ((*place)->refs == 1u)
    {
        return 1;
    }
    PixelImage *const made = pixel_image_copied(*place);
    if (made == EMBED_NULL)
    {
        return 0;
    }
    pixel_image_free(*place);
    *place = made;
    return 1;
}

PixelImage *pixel_tilemap(const PixelSprite *sprite, unsigned int layer, unsigned int frame)
{
    const PixelTileset tileset = pixel_tileset(sprite, pixel_layer(sprite, layer).tileset);
    const PixelCel cel = pixel_cel(sprite, layer, frame);
    PixelImage *const map =
        pixel_image_made(map_side(sprite->width, tileset.width), map_side(sprite->height, tileset.height), 0u);
    if ((map == EMBED_NULL) || (cel.image == EMBED_NULL))
    {
        return map;
    }
    // a tilemap of the studio always lies on the grid of its tiles
    const int from_x = cel.x / (int)tileset.width;
    const int from_y = cel.y / (int)tileset.height;
    pixel_image_laid(map, from_x, from_y, cel.image);
    return pixel_image_whole(map);
}

int pixel_tilemap_put(PixelSprite *sprite, unsigned int layer, unsigned int frame, const PixelImage *map)
{
    const PixelTileset tileset = pixel_tileset(sprite, pixel_layer(sprite, layer).tileset);
    const Rect box = pixel_image_bounds(map, 0u);
    if (box.width == 0)
    {
        pixel_cel_put(sprite, layer, frame, EMBED_NULL, 0, 0);
        return 1;
    }
    PixelImage *const part = pixel_image_part(map, box, 0u);
    if (part == EMBED_NULL)
    {
        return 0;
    }
    pixel_cel_put(sprite, layer, frame, part, box.x * (int)tileset.width, box.y * (int)tileset.height);
    return 1;
}

unsigned int pixel_tile_added(PixelTileset *tileset, const embed_u32 *words)
{
    const unsigned int count = tileset->count;
    // the image of the tiles is as wide as a tile, and thus its sides fit an int
    PixelImage *made =
        pixel_image_part(tileset->image, (Rect){0, 0, (int)tileset->width, (int)((count + 1u) * tileset->height)},
                         tileset->image->empty);
    for (unsigned int y = 0u; (made != EMBED_NULL) && (y < tileset->height); y += 1u)
    {
        pixel_image_row_put(made, 0u, (count * tileset->height) + y, tileset->width,
                            words + ((embed_word)y * tileset->width));
    }
    made = pixel_image_whole(made);
    if (made == EMBED_NULL)
    {
        return 0u;
    }
    pixel_image_free(tileset->image);
    tileset->image = made;
    tileset->count = count + 1u;
    return count;
}

// How many places of the tilemaps of the sprite show each tile of `tileset`, into `uses`. An empty place shows no tile,
// and the tile 0 thus has no use
static void tiles_counted(const PixelSprite *sprite, unsigned int tileset, unsigned int *uses)
{
    const unsigned int tiles = pixel_tileset(sprite, tileset).count;
    for (unsigned int layer = 0u; layer < sprite->layers; layer += 1u)
    {
        const PixelLayer read = pixel_layer(sprite, layer);
        if ((read.type != PIXEL_LAYER_TILEMAP) || (read.tileset != tileset))
        {
            continue;
        }
        for (unsigned int frame = 0u; frame < sprite->frames; frame += 1u)
        {
            const PixelImage *const image = pixel_cel(sprite, layer, frame).image;
            const embed_word places = (image != EMBED_NULL) ? ((embed_word)image->width * image->height) : 0u;
            for (embed_word at = 0u; at < places; at += 1u)
            {
                // a side of an image fits an int
                const unsigned int id =
                    pixel_image_at(image, (int)(at % image->width), (int)(at / image->width), 0u) & PIXEL_TILE_ID;
                if ((id != 0u) && (id < tiles))
                {
                    uses[id] += 1u;
                }
            }
        }
    }
}

// the word of the pixel `at` of the tile `id`, counted row after row
static embed_u32 tile_word(const PixelTileset *tileset, unsigned int id, embed_word at)
{
    return pixel_image_at(tileset->image, (int)(at % tileset->width),
                          (int)((id * tileset->height) + (unsigned int)(at / tileset->width)), 0u);
}

// the tile that has the pixels `words`, PIXEL_NONE where none does
static unsigned int tile_found(const PixelTileset *tileset, const embed_u32 *words)
{
    const embed_word tile = (embed_word)tileset->width * tileset->height;
    for (unsigned int id = 1u; id < tileset->count; id += 1u)
    {
        embed_word at = 0u;
        while ((at < tile) && (tile_word(tileset, id, at) == words[at]))
        {
            at += 1u;
        }
        if (at == tile)
        {
            return id;
        }
    }
    return PIXEL_NONE;
}

// The pixels `words` of a place with the tile word `word` written into the tile, each at its place before the flips.
// `before` has the tiles from before the stroke. A pixel that is as it was there stays, since another place of the same
// tile can change it
static int tile_written(PixelTileset *tileset, const PixelTileset *before, embed_u32 word, const embed_u32 *words)
{
    if (!image_own(&tileset->image))
    {
        return 0;
    }
    const unsigned int width = tileset->width;
    const unsigned int height = tileset->height;
    const unsigned int top = (word & PIXEL_TILE_ID) * height;
    for (unsigned int y = 0u; y < height; y += 1u)
    {
        for (unsigned int x = 0u; x < width; x += 1u)
        {
            unsigned int across = ((word & PIXEL_TILE_X) != 0u) ? (width - 1u - x) : x;
            unsigned int down = ((word & PIXEL_TILE_Y) != 0u) ? (height - 1u - y) : y;
            if ((word & PIXEL_TILE_D) != 0u)
            {
                const unsigned int held = across;
                across = down;
                down = held;
            }
            const embed_u32 put = words[(y * width) + x];
            if ((across < width) && (down < height) &&
                (pixel_image_at(before->image, (int)across, (int)(top + down), put) != put))
            {
                pixel_image_put(tileset->image, (int)across, (int)(top + down), put);
            }
        }
    }
    return tileset->image->failed == 0u;
}

int pixel_tiles_put(PixelSprite *sprite, unsigned int layer, unsigned int frame, const PixelImage *canvas,
                    unsigned int how)
{
    const unsigned int place = pixel_layer(sprite, layer).tileset;
    PixelTileset tileset = pixel_tileset(sprite, place);
    // the canvas shows the tiles from before the stroke, at each place of the map
    const PixelTileset before = tileset;
    (void)pixel_image_held(before.image);
    const embed_u32 clear = pixel_clear_word(sprite);
    const embed_word tile = (embed_word)tileset.width * tileset.height;
    PixelImage *const map = pixel_tilemap(sprite, layer, frame);
    embed_u32 *const words = (embed_u32 *)pixel_work(tile * EMBED_SIZEOF(embed_u32));
    // each place of the map can add one tile
    const unsigned long long room =
        (map != EMBED_NULL) ? (tileset.count + ((unsigned long long)map->width * map->height) + 1ULL) : 0ULL;
    unsigned int *const uses = (unsigned int *)pixel_work(room * EMBED_SIZEOF(unsigned int));
    int whole = (map != EMBED_NULL) && (words != EMBED_NULL) && (uses != EMBED_NULL);
    if (whole)
    {
        tiles_counted(sprite, place, uses);
    }
    for (unsigned int row = 0u; whole && (row < map->height); row += 1u)
    {
        for (unsigned int column = 0u; whole && (column < map->width); column += 1u)
        {
            const embed_u32 word = pixel_image_at(map, (int)column, (int)row, 0u);
            const Rect box = {(int)(column * tileset.width), (int)(row * tileset.height), (int)tileset.width,
                              (int)tileset.height};
            // an empty place stays so under empty pixels
            if (((word & PIXEL_TILE_ID) == 0u) && (canvas->empty == clear) && !pixel_image_occupied(canvas, box))
            {
                continue;
            }
            int same = 1;
            int empty = 1;
            for (unsigned int at = 0u; at < tile; at += 1u)
            {
                const int x = (int)(at % tileset.width);
                const int y = (int)(at / tileset.width);
                const embed_u32 held = pixel_tile_word(&before, word, x, y, clear);
                // the part of a tile past the sprite keeps its pixels
                words[at] = pixel_image_at(canvas, box.x + x, box.y + y, held);
                same = same && (words[at] == held);
                empty = empty && (words[at] == clear);
            }
            if (same)
            {
                continue;
            }
            const unsigned int id = word & PIXEL_TILE_ID;
            if (how == PIXEL_TILE_MANUAL)
            {
                whole = (id == 0u) || tile_written(&tileset, &before, word, words);
                continue;
            }
            const unsigned int found = empty ? 0u : tile_found(&tileset, words);
            if ((found == PIXEL_NONE) && (how == PIXEL_TILE_AUTO) && (id != 0u) && (uses[id] == 1u))
            {
                whole = tile_written(&tileset, &before, word, words);
                continue;
            }
            const unsigned int next = (found != PIXEL_NONE) ? found : pixel_tile_added(&tileset, words);
            whole = (next != 0u) || empty;
            uses[id] -= (uses[id] != 0u) ? 1u : 0u;
            uses[next] += 1u;
            pixel_image_put(map, (int)column, (int)row, next);
        }
    }
    // the tileset can have a new image even where a tile found no cell
    pixel_tileset_put(sprite, place, &tileset);
    whole = whole && (map->failed == 0u) && pixel_tilemap_put(sprite, layer, frame, map);
    if (whole && (how == PIXEL_TILE_AUTO))
    {
        pixel_tileset_cleaned(sprite, place);
    }
    pixel_image_free(before.image);
    pixel_cell_free(uses);
    pixel_cell_free(words);
    pixel_image_free(map);
    return whole;
}

// the new place of each tile of a tileset, 0 for a tile that goes away
typedef struct
{
    const unsigned int *place;
    unsigned int count;
} TilePlaces;

static void tiles_moved(void *context, embed_u32 *words, unsigned int count)
{
    // Explicit cast reads the context as the places that the call gave
    const TilePlaces *const places = (const TilePlaces *)context;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        const unsigned int id = words[at] & PIXEL_TILE_ID;
        words[at] = (words[at] & ~PIXEL_TILE_ID) | ((id < places->count) ? places->place[id] : 0u);
    }
}

void pixel_tileset_cleaned(PixelSprite *sprite, unsigned int tileset)
{
    PixelTileset set = pixel_tileset(sprite, tileset);
    unsigned int *const uses = (unsigned int *)pixel_work(set.count * EMBED_SIZEOF(unsigned int));
    if (uses == EMBED_NULL)
    {
        return;
    }
    tiles_counted(sprite, tileset, uses);
    unsigned int kept = 1u;
    for (unsigned int id = 1u; id < set.count; id += 1u)
    {
        kept += (uses[id] != 0u) ? 1u : 0u;
    }
    PixelImage *made =
        (kept != set.count) ? pixel_image_made(set.width, kept * set.height, pixel_clear_word(sprite)) : EMBED_NULL;
    if (made == EMBED_NULL)
    {
        pixel_cell_free(uses);
        return;
    }
    embed_u32 *const row = (embed_u32 *)pixel_work((unsigned long long)set.width * EMBED_SIZEOF(embed_u32));
    unsigned int next = 1u;
    for (unsigned int id = 1u; (row != EMBED_NULL) && (id < set.count); id += 1u)
    {
        if (uses[id] != 0u)
        {
            for (unsigned int y = 0u; y < set.height; y += 1u)
            {
                pixel_image_row_read(set.image, 0u, (id * set.height) + y, set.width, row);
                pixel_image_row_put(made, 0u, (next * set.height) + y, set.width, row);
            }
            // from here on the table holds the new place of the tile
            uses[id] = next;
            next += 1u;
        }
    }
    made = (row != EMBED_NULL) ? pixel_image_whole(made) : made;
    if ((row == EMBED_NULL) || (made == EMBED_NULL))
    {
        // the tiles stay as they are, and those with no use cost their pixels
        pixel_image_free((row == EMBED_NULL) ? made : EMBED_NULL);
        pixel_cell_free(row);
        pixel_cell_free(uses);
        return;
    }
    pixel_cell_free(row);
    TilePlaces places = {uses, set.count};
    const unsigned long long cels = (unsigned long long)sprite->layers * sprite->frames;
    for (unsigned long long at = 0ULL; at < cels; at += 1ULL)
    {
        const PixelLayer layer = pixel_layer(sprite, at % sprite->layers);
        const PixelCel cel = pixel_cel_at(sprite, at);
        PixelImage *const old = cel.image;
        if ((old == EMBED_NULL) || (layer.type != PIXEL_LAYER_TILEMAP) || (layer.tileset != tileset))
        {
            continue;
        }
        // The first cel of a run of linked cels makes the image, and the others of the run take it. Such an
        // image has new places, and thus no cel may come here with it again
        int first = 1;
        for (unsigned long long before = at % sprite->layers; before < at; before += sprite->layers)
        {
            const PixelCel other = pixel_cel_at(sprite, before);
            first = first && ((cel.link == 0u) || (other.link != cel.link) || (other.image == EMBED_NULL));
        }
        if (!first)
        {
            continue;
        }
        PixelImage *const map = pixel_image_copied(old);
        if (map != EMBED_NULL)
        {
            pixel_image_mapped(map, tiles_moved, &places);
        }
        for (unsigned long long other = at; (map != EMBED_NULL) && (other < cels); other += sprite->layers)
        {
            PixelCel put = pixel_cel_at(sprite, other);
            if ((other == at) || ((cel.link != 0u) && (put.link == cel.link)))
            {
                pixel_image_free(put.image);
                put.image = pixel_image_held(map);
                pixel_cel_at_put(sprite, other, &put);
            }
        }
        pixel_image_free(map);
    }
    pixel_image_free(set.image);
    set.image = made;
    set.count = kept;
    pixel_tileset_put(sprite, tileset, &set);
    pixel_cell_free(uses);
}

int pixel_layer_tiled(PixelSprite *sprite, unsigned int layer, unsigned int width, unsigned int height)
{
    const PixelTileset tileset = {.width = width,
                                  .height = height,
                                  .count = 1u,
                                  .base = 1,
                                  .image = pixel_image_made(width, height, pixel_clear_word(sprite))};
    if ((tileset.image == EMBED_NULL) || !pixel_tileset_added(sprite, &tileset))
    {
        pixel_image_free(tileset.image);
        return 0;
    }
    int whole = 1;
    // the pictures of the layer wait out of it while its type changes
    PixelCel *const held = (PixelCel *)pixel_work(sprite->frames * EMBED_SIZEOF(PixelCel));
    whole = whole && (held != EMBED_NULL);
    for (unsigned int frame = 0u; whole && (frame < sprite->frames); frame += 1u)
    {
        held[frame] = pixel_cel(sprite, layer, frame);
        (void)pixel_image_held(held[frame].image);
        pixel_cel_put(sprite, layer, frame, EMBED_NULL, 0, 0);
    }
    PixelLayer tiled = pixel_layer(sprite, layer);
    tiled.type = PIXEL_LAYER_TILEMAP;
    tiled.flags &= ~PIXEL_BACKGROUND;
    tiled.tileset = sprite->tilesets - 1u;
    pixel_layer_put(sprite, layer, &tiled);
    for (unsigned int frame = 0u; (held != EMBED_NULL) && (frame < sprite->frames); frame += 1u)
    {
        if (held[frame].image != EMBED_NULL)
        {
            const Rect all = {-held[frame].x, -held[frame].y, (int)sprite->width, (int)sprite->height};
            PixelImage *const canvas = pixel_image_work_part(held[frame].image, all, pixel_clear_word(sprite));
            whole = whole && (canvas != EMBED_NULL) && pixel_tiles_put(sprite, layer, frame, canvas, PIXEL_TILE_STACK);
            pixel_image_free(canvas);
            pixel_image_free(held[frame].image);
        }
    }
    pixel_cell_free(held);
    return whole;
}

int pixel_layer_untiled(PixelSprite *sprite, unsigned int layer)
{
    PixelCel *const held = (PixelCel *)pixel_work(sprite->frames * EMBED_SIZEOF(PixelCel));
    if (held == EMBED_NULL)
    {
        return 0;
    }
    int whole = 1;
    for (unsigned int frame = 0u; whole && (frame < sprite->frames); frame += 1u)
    {
        if (pixel_cel(sprite, layer, frame).image == EMBED_NULL)
        {
            continue;
        }
        PixelImage *const canvas = pixel_cel_canvas(sprite, layer, frame);
        whole = canvas != EMBED_NULL;
        const Rect box = whole ? pixel_image_bounds(canvas, pixel_clear_word(sprite)) : (Rect){0};
        held[frame].image = whole ? pixel_image_part(canvas, box, 0u) : EMBED_NULL;
        held[frame].x = box.x;
        held[frame].y = box.y;
        // a part with no size has no image, and that is an empty cel
        whole = whole && ((held[frame].image != EMBED_NULL) || (box.width == 0));
        pixel_image_free(canvas);
    }
    for (unsigned int frame = 0u; whole && (frame < sprite->frames); frame += 1u)
    {
        pixel_cel_put(sprite, layer, frame, EMBED_NULL, 0, 0);
    }
    for (unsigned int frame = 0u; frame < sprite->frames; frame += 1u)
    {
        if (whole)
        {
            pixel_cel_put(sprite, layer, frame, held[frame].image, held[frame].x, held[frame].y);
        }
        else
        {
            pixel_image_free(held[frame].image);
        }
    }
    PixelLayer untiled = pixel_layer(sprite, layer);
    untiled.type = whole ? PIXEL_LAYER_IMAGE : untiled.type;
    pixel_layer_put(sprite, layer, &untiled);
    pixel_cell_free(held);
    return whole;
}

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
    const PixelTileset *const tileset = &sprite->tileset[sprite->layer[layer].tileset];
    const PixelCel *const cel = pixel_cel(sprite, layer, frame);
    PixelImage *const map =
        pixel_image_made(map_side(sprite->width, tileset->width), map_side(sprite->height, tileset->height), 0u);
    if ((map == EMBED_NULL) || (cel->image == EMBED_NULL))
    {
        return map;
    }
    // a tilemap of the studio always lies on the grid of its tiles
    const int from_x = cel->x / (int)tileset->width;
    const int from_y = cel->y / (int)tileset->height;
    for (int y = 0; y < (int)map->height; y += 1)
    {
        for (int x = 0; x < (int)map->width; x += 1)
        {
            map->pixels[((embed_word)y * map->width) + (embed_word)x] =
                pixel_image_at(cel->image, x - from_x, y - from_y, 0u);
        }
    }
    return map;
}

int pixel_tilemap_put(PixelSprite *sprite, unsigned int layer, unsigned int frame, const PixelImage *map)
{
    const PixelTileset *const tileset = &sprite->tileset[sprite->layer[layer].tileset];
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
    pixel_cel_put(sprite, layer, frame, part, box.x * (int)tileset->width, box.y * (int)tileset->height);
    return 1;
}

unsigned int pixel_tile_added(PixelTileset *tileset, const embed_u32 *words)
{
    const unsigned int count = tileset->count;
    PixelImage *const made = pixel_image_made(tileset->width, (count + 1u) * tileset->height, 0u);
    if (made == EMBED_NULL)
    {
        return 0u;
    }
    const embed_word tile = (embed_word)tileset->width * tileset->height;
    pixel_copy(made->pixels, tileset->image->pixels, count * tile * EMBED_SIZEOF(embed_u32));
    pixel_copy(made->pixels + (count * tile), words, tile * EMBED_SIZEOF(embed_u32));
    pixel_image_free(tileset->image);
    tileset->image = made;
    tileset->count = count + 1u;
    return count;
}

// how many places of the tilemaps of the sprite show each tile of `tileset`, into `uses`
static void tiles_counted(const PixelSprite *sprite, unsigned int tileset, unsigned int *uses)
{
    for (unsigned int layer = 0u; layer < sprite->layers; layer += 1u)
    {
        if ((sprite->layer[layer].type != PIXEL_LAYER_TILEMAP) || (sprite->layer[layer].tileset != tileset))
        {
            continue;
        }
        for (unsigned int frame = 0u; frame < sprite->frames; frame += 1u)
        {
            const PixelImage *const image = pixel_cel(sprite, layer, frame)->image;
            const embed_word count = (image != EMBED_NULL) ? ((embed_word)image->width * image->height) : 0u;
            for (embed_word at = 0u; at < count; at += 1u)
            {
                const unsigned int id = image->pixels[at] & PIXEL_TILE_ID;
                if (id < sprite->tileset[tileset].count)
                {
                    uses[id] += 1u;
                }
            }
        }
    }
}

// the tile that has the pixels `words`, PIXEL_NONE where none does
static unsigned int tile_found(const PixelTileset *tileset, const embed_u32 *words)
{
    const embed_word tile = (embed_word)tileset->width * tileset->height;
    for (unsigned int id = 1u; id < tileset->count; id += 1u)
    {
        const embed_u32 *const other = tileset->image->pixels + (id * tile);
        embed_word at = 0u;
        while ((at < tile) && (other[at] == words[at]))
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

// the pixels `words` of a place with the tile word `word` written into the tile, each at its place before the flips
static int tile_written(PixelTileset *tileset, embed_u32 word, const embed_u32 *words)
{
    if (!image_own(&tileset->image))
    {
        return 0;
    }
    const unsigned int width = tileset->width;
    const unsigned int height = tileset->height;
    embed_u32 *const to = tileset->image->pixels + ((embed_word)(word & PIXEL_TILE_ID) * width * height);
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
            if ((across < width) && (down < height))
            {
                to[(down * width) + across] = words[(y * width) + x];
            }
        }
    }
    return 1;
}

int pixel_tiles_put(PixelSprite *sprite, unsigned int layer, unsigned int frame, const PixelImage *canvas,
                    unsigned int how)
{
    const unsigned int place = sprite->layer[layer].tileset;
    PixelTileset *const tileset = &sprite->tileset[place];
    const embed_u32 clear = pixel_clear_word(sprite);
    const embed_word tile = (embed_word)tileset->width * tileset->height;
    PixelImage *const map = pixel_tilemap(sprite, layer, frame);
    embed_u32 *const words = (embed_u32 *)pixel_work(tile * EMBED_SIZEOF(embed_u32));
    // each place of the map can add one tile
    const unsigned long long room =
        (map != EMBED_NULL) ? (tileset->count + ((unsigned long long)map->width * map->height) + 1ULL) : 0ULL;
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
            embed_u32 *const word = &map->pixels[(row * map->width) + column];
            int same = 1;
            int empty = 1;
            for (unsigned int at = 0u; at < tile; at += 1u)
            {
                const int x = (int)(at % tileset->width);
                const int y = (int)(at / tileset->width);
                const embed_u32 held = pixel_tile_word(tileset, *word, x, y, clear);
                // the part of a tile past the sprite keeps its pixels
                words[at] =
                    pixel_image_at(canvas, (int)(column * tileset->width) + x, (int)(row * tileset->height) + y, held);
                same = same && (words[at] == held);
                empty = empty && (words[at] == clear);
            }
            if (same)
            {
                continue;
            }
            const unsigned int id = *word & PIXEL_TILE_ID;
            if (how == PIXEL_TILE_MANUAL)
            {
                whole = (id == 0u) || tile_written(tileset, *word, words);
                continue;
            }
            const unsigned int found = empty ? 0u : tile_found(tileset, words);
            if ((found == PIXEL_NONE) && (how == PIXEL_TILE_AUTO) && (id != 0u) && (uses[id] == 1u))
            {
                whole = tile_written(tileset, *word, words);
                continue;
            }
            const unsigned int next = (found != PIXEL_NONE) ? found : pixel_tile_added(tileset, words);
            whole = (next != 0u) || empty;
            uses[id] -= (uses[id] != 0u) ? 1u : 0u;
            uses[next] += 1u;
            *word = next;
        }
    }
    whole = whole && pixel_tilemap_put(sprite, layer, frame, map);
    if (whole && (how == PIXEL_TILE_AUTO))
    {
        pixel_tileset_cleaned(sprite, place);
    }
    pixel_cell_free(uses);
    pixel_cell_free(words);
    pixel_image_free(map);
    return whole;
}

void pixel_tileset_cleaned(PixelSprite *sprite, unsigned int tileset)
{
    PixelTileset *const set = &sprite->tileset[tileset];
    unsigned int *const uses = (unsigned int *)pixel_work(set->count * EMBED_SIZEOF(unsigned int));
    if (uses == EMBED_NULL)
    {
        return;
    }
    tiles_counted(sprite, tileset, uses);
    unsigned int kept = 1u;
    for (unsigned int id = 1u; id < set->count; id += 1u)
    {
        kept += (uses[id] != 0u) ? 1u : 0u;
    }
    PixelImage *const made =
        (kept != set->count) ? pixel_image_made(set->width, kept * set->height, pixel_clear_word(sprite)) : EMBED_NULL;
    if (made == EMBED_NULL)
    {
        pixel_cell_free(uses);
        return;
    }
    const embed_word tile = (embed_word)set->width * set->height;
    unsigned int next = 1u;
    for (unsigned int id = 1u; id < set->count; id += 1u)
    {
        if (uses[id] != 0u)
        {
            pixel_copy(made->pixels + (next * tile), set->image->pixels + (id * tile), tile * EMBED_SIZEOF(embed_u32));
            // from here on the table holds the new place of the tile
            uses[id] = next;
            next += 1u;
        }
    }
    const unsigned long long cels = (unsigned long long)sprite->layers * sprite->frames;
    for (unsigned long long at = 0ULL; at < cels; at += 1ULL)
    {
        const PixelLayer *const layer = &sprite->layer[at % sprite->layers];
        PixelImage *const old = sprite->cel[at].image;
        if ((old == EMBED_NULL) || (layer->type != PIXEL_LAYER_TILEMAP) || (layer->tileset != tileset))
        {
            continue;
        }
        // The first cel of a run of linked cels makes the image, and the others of the run take it. Such an
        // image has new places, and thus no cel may come here with it again
        int first = 1;
        for (unsigned long long before = at % sprite->layers; before < at; before += sprite->layers)
        {
            first = first && ((sprite->cel[at].link == 0u) || (sprite->cel[before].link != sprite->cel[at].link) ||
                              (sprite->cel[before].image == EMBED_NULL));
        }
        if (!first)
        {
            continue;
        }
        PixelImage *const map = pixel_image_copied(old);
        const embed_word count = (map != EMBED_NULL) ? ((embed_word)map->width * map->height) : 0u;
        for (embed_word pixel = 0u; pixel < count; pixel += 1u)
        {
            const unsigned int id = map->pixels[pixel] & PIXEL_TILE_ID;
            map->pixels[pixel] = (map->pixels[pixel] & ~PIXEL_TILE_ID) | ((id < set->count) ? uses[id] : 0u);
        }
        for (unsigned long long other = at; (map != EMBED_NULL) && (other < cels); other += sprite->layers)
        {
            if ((other == at) || ((sprite->cel[at].link != 0u) && (sprite->cel[other].link == sprite->cel[at].link)))
            {
                pixel_image_free(sprite->cel[other].image);
                sprite->cel[other].image = pixel_image_held(map);
            }
        }
        pixel_image_free(map);
    }
    pixel_image_free(set->image);
    set->image = made;
    set->count = kept;
    pixel_cell_free(uses);
}

int pixel_layer_tiled(PixelSprite *sprite, unsigned int layer, unsigned int width, unsigned int height)
{
    PixelTileset *const tileset = pixel_tileset_added(sprite);
    if (tileset == EMBED_NULL)
    {
        return 0;
    }
    tileset->width = width;
    tileset->height = height;
    tileset->count = 1u;
    tileset->base = 1;
    tileset->image = pixel_image_made(width, height, pixel_clear_word(sprite));
    int whole = tileset->image != EMBED_NULL;
    // the pictures of the layer wait out of it while its type changes
    PixelCel *const held = (PixelCel *)pixel_work(sprite->frames * EMBED_SIZEOF(PixelCel));
    whole = whole && (held != EMBED_NULL);
    for (unsigned int frame = 0u; whole && (frame < sprite->frames); frame += 1u)
    {
        held[frame] = *pixel_cel(sprite, layer, frame);
        (void)pixel_image_held(held[frame].image);
        pixel_cel_put(sprite, layer, frame, EMBED_NULL, 0, 0);
    }
    sprite->layer[layer].type = PIXEL_LAYER_TILEMAP;
    sprite->layer[layer].flags &= ~PIXEL_BACKGROUND;
    sprite->layer[layer].tileset = sprite->tilesets - 1u;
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
        if (pixel_cel(sprite, layer, frame)->image == EMBED_NULL)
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
    sprite->layer[layer].type = whole ? PIXEL_LAYER_IMAGE : sprite->layer[layer].type;
    pixel_cell_free(held);
    return whole;
}

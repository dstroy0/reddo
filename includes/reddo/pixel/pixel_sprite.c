// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_sprite.c: the tables of a sprite: its layers, frames, cels, tags, slices, tilesets and palette. A copy of a
// sprite copies the tables and holds each image one more time
#include "pixel.h"

#include "memoria_operor/memoria_operor.h"

// A table made new with `count` records opened at `at`, or closed where `count` is below 0. The old cell goes back. The
// answer is the new cell, or EMBED_NULL with the old one kept
static void *table_changed(void *table, unsigned int held, unsigned int at, int count, unsigned long long size)
{
    const unsigned int opened = (count > 0) ? (unsigned int)count : 0u;
    const unsigned int closed = (count < 0) ? (unsigned int)-count : 0u;
    unsigned char *const made = (unsigned char *)pixel_cell(((unsigned long long)held + opened) * size);
    if (made == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    const unsigned char *const from = (const unsigned char *)table;
    pixel_copy(made, from, at * size);
    pixel_copy(made + ((at + opened) * size), from + ((at + closed) * size), (held - at - closed) * size);
    pixel_cell_free(table);
    return made;
}

PixelSprite *pixel_sprite_made(unsigned int width, unsigned int height, unsigned int mode)
{
    if ((width == 0u) || (height == 0u) || (width > PIXEL_SIDE) || (height > PIXEL_SIDE))
    {
        return EMBED_NULL;
    }
    PixelSprite *const sprite = (PixelSprite *)pixel_cell(EMBED_SIZEOF(PixelSprite));
    if (sprite == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    sprite->width = width;
    sprite->height = height;
    sprite->mode = mode;
    sprite->ratio_x = 1u;
    sprite->ratio_y = 1u;
    sprite->grid = (Rect){0, 0, 16, 16};
    sprite->palette = (Color *)pixel_cell(PIXEL_COLORS * EMBED_SIZEOF(Color));
    sprite->layer = (PixelLayer *)pixel_cell(0ULL);
    sprite->duration = (unsigned int *)pixel_cell(0ULL);
    sprite->cel = (PixelCel *)pixel_cell(0ULL);
    sprite->tag = (PixelTag *)pixel_cell(0ULL);
    sprite->slice = (PixelSlice *)pixel_cell(0ULL);
    sprite->tileset = (PixelTileset *)pixel_cell(0ULL);
    const int whole = (sprite->palette != EMBED_NULL) && (sprite->layer != EMBED_NULL) &&
                      (sprite->duration != EMBED_NULL) && (sprite->cel != EMBED_NULL) && (sprite->tag != EMBED_NULL) &&
                      (sprite->slice != EMBED_NULL) && (sprite->tileset != EMBED_NULL);
    if (!whole)
    {
        pixel_sprite_free(sprite);
        return EMBED_NULL;
    }
    return sprite;
}

PixelSprite *pixel_sprite_copied(const PixelSprite *sprite)
{
    PixelSprite *const made = (PixelSprite *)pixel_cell(EMBED_SIZEOF(PixelSprite));
    if (made == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    *made = *sprite;
    const unsigned long long cels = (unsigned long long)sprite->layers * sprite->frames;
    made->mask = EMBED_NULL;
    made->palette = (Color *)pixel_cell(PIXEL_COLORS * EMBED_SIZEOF(Color));
    made->layer = (PixelLayer *)pixel_cell(sprite->layers * EMBED_SIZEOF(PixelLayer));
    made->duration = (unsigned int *)pixel_cell(sprite->frames * EMBED_SIZEOF(unsigned int));
    made->cel = (PixelCel *)pixel_cell(cels * EMBED_SIZEOF(PixelCel));
    made->tag = (PixelTag *)pixel_cell(sprite->tags * EMBED_SIZEOF(PixelTag));
    made->slice = (PixelSlice *)pixel_cell(sprite->slices * EMBED_SIZEOF(PixelSlice));
    made->tileset = (PixelTileset *)pixel_cell(sprite->tilesets * EMBED_SIZEOF(PixelTileset));
    const int whole = (made->palette != EMBED_NULL) && (made->layer != EMBED_NULL) && (made->duration != EMBED_NULL) &&
                      (made->cel != EMBED_NULL) && (made->tag != EMBED_NULL) && (made->slice != EMBED_NULL) &&
                      (made->tileset != EMBED_NULL);
    if (!whole)
    {
        // the counts go to 0 first, as the cells hold no image yet
        made->layers = 0u;
        made->tilesets = 0u;
        pixel_sprite_free(made);
        return EMBED_NULL;
    }
    pixel_copy(made->palette, sprite->palette, PIXEL_COLORS * EMBED_SIZEOF(Color));
    pixel_copy(made->layer, sprite->layer, sprite->layers * EMBED_SIZEOF(PixelLayer));
    pixel_copy(made->duration, sprite->duration, sprite->frames * EMBED_SIZEOF(unsigned int));
    pixel_copy(made->cel, sprite->cel, cels * EMBED_SIZEOF(PixelCel));
    pixel_copy(made->tag, sprite->tag, sprite->tags * EMBED_SIZEOF(PixelTag));
    pixel_copy(made->slice, sprite->slice, sprite->slices * EMBED_SIZEOF(PixelSlice));
    pixel_copy(made->tileset, sprite->tileset, sprite->tilesets * EMBED_SIZEOF(PixelTileset));
    for (unsigned long long at = 0ULL; at < cels; at += 1ULL)
    {
        (void)pixel_image_held(made->cel[at].image);
    }
    for (unsigned int at = 0u; at < made->tilesets; at += 1u)
    {
        (void)pixel_image_held(made->tileset[at].image);
    }
    made->mask = pixel_image_held(sprite->mask);
    return made;
}

void pixel_sprite_free(PixelSprite *sprite)
{
    if (sprite == EMBED_NULL)
    {
        return;
    }
    const unsigned long long cels = (unsigned long long)sprite->layers * sprite->frames;
    for (unsigned long long at = 0ULL; (sprite->cel != EMBED_NULL) && (at < cels); at += 1ULL)
    {
        pixel_image_free(sprite->cel[at].image);
    }
    for (unsigned int at = 0u; (sprite->tileset != EMBED_NULL) && (at < sprite->tilesets); at += 1u)
    {
        pixel_image_free(sprite->tileset[at].image);
    }
    pixel_image_free(sprite->mask);
    pixel_cell_free(sprite->palette);
    pixel_cell_free(sprite->layer);
    pixel_cell_free(sprite->duration);
    pixel_cell_free(sprite->cel);
    pixel_cell_free(sprite->tag);
    pixel_cell_free(sprite->slice);
    pixel_cell_free(sprite->tileset);
    pixel_cell_free(sprite);
}

// the bytes of `image` where one reference holds it, else 0
static unsigned long long image_bytes(const PixelImage *image)
{
    return ((image != EMBED_NULL) && (image->refs == 1u))
               ? ((unsigned long long)image->width * image->height * EMBED_SIZEOF(embed_u32))
               : 0ULL;
}

unsigned long long pixel_sprite_bytes(const PixelSprite *sprite)
{
    const unsigned long long cels = (unsigned long long)sprite->layers * sprite->frames;
    unsigned long long bytes = EMBED_SIZEOF(PixelSprite) + (PIXEL_COLORS * EMBED_SIZEOF(Color)) +
                               (sprite->layers * EMBED_SIZEOF(PixelLayer)) + (cels * EMBED_SIZEOF(PixelCel)) +
                               image_bytes(sprite->mask);
    for (unsigned long long at = 0ULL; at < cels; at += 1ULL)
    {
        bytes += image_bytes(sprite->cel[at].image);
    }
    for (unsigned int at = 0u; at < sprite->tilesets; at += 1u)
    {
        bytes += image_bytes(sprite->tileset[at].image);
    }
    return bytes;
}

PixelCel *pixel_cel(const PixelSprite *sprite, unsigned int layer, unsigned int frame)
{
    return &sprite->cel[((embed_word)frame * sprite->layers) + layer];
}

void pixel_cel_put(PixelSprite *sprite, unsigned int layer, unsigned int frame, PixelImage *image, int x, int y)
{
    PixelCel *const cel = pixel_cel(sprite, layer, frame);
    const unsigned int link = cel->link;
    const unsigned int opacity = (cel->image == EMBED_NULL) ? 255u : cel->opacity;
    if (image == EMBED_NULL)
    {
        // an empty cel leaves its links, and the others keep their picture
        pixel_image_free(cel->image);
        *cel = (PixelCel){.opacity = 255u};
        return;
    }
    for (unsigned int at = 0u; at < sprite->frames; at += 1u)
    {
        PixelCel *const other = pixel_cel(sprite, layer, at);
        if ((at == frame) || ((link != 0u) && (other->link == link)))
        {
            (void)pixel_image_held(image);
            pixel_image_free(other->image);
            other->image = image;
            other->x = x;
            other->y = y;
        }
    }
    cel->opacity = opacity;
    pixel_image_free(image);
}

embed_u32 pixel_clear_word(const PixelSprite *sprite)
{
    return (sprite->mode == PIXEL_INDEXED) ? sprite->clear : 0u;
}

Color pixel_word_color(const PixelSprite *sprite, embed_u32 word)
{
    if (sprite->mode != PIXEL_INDEXED)
    {
        return word;
    }
    return ((word == sprite->clear) || (word >= sprite->colors)) ? 0u : sprite->palette[word];
}

unsigned int pixel_palette_nearest(const PixelSprite *sprite, Color color)
{
    if (ALPHA_OF(color) == 0u)
    {
        return sprite->clear;
    }
    unsigned int best = (sprite->clear == 0u) ? 1u : 0u;
    unsigned int least = ~0u;
    for (unsigned int at = 0u; at < sprite->colors; at += 1u)
    {
        const Color other = sprite->palette[at];
        if (at == sprite->clear)
        {
            continue;
        }
        // a difference of two bytes, whose squares sum far below 32 bits. The weights follow the eye
        const int red = (int)RED_OF(color) - (int)RED_OF(other);
        const int green = (int)GREEN_OF(color) - (int)GREEN_OF(other);
        const int blue = (int)BLUE_OF(color) - (int)BLUE_OF(other);
        const int alpha = (int)ALPHA_OF(color) - (int)ALPHA_OF(other);
        const unsigned int far =
            (unsigned int)((red * red * 30) + (green * green * 59) + (blue * blue * 11) + (alpha * alpha * 100));
        if (far < least)
        {
            least = far;
            best = at;
            if (far == 0u)
            {
                break;
            }
        }
    }
    return (best < sprite->colors) ? best : 0u;
}

embed_u32 pixel_color_word(const PixelSprite *sprite, Color color)
{
    if (sprite->mode == PIXEL_INDEXED)
    {
        return pixel_palette_nearest(sprite, color);
    }
    if (ALPHA_OF(color) == 0u)
    {
        return 0u;
    }
    if (sprite->mode == PIXEL_GRAY)
    {
        const unsigned int light = pixel_light(color);
        return RGBA(light, light, light, ALPHA_OF(color));
    }
    return color;
}

int pixel_layers_opened(PixelSprite *sprite, unsigned int at, unsigned int count)
{
    const unsigned int layers = sprite->layers + count;
    PixelCel *const cels = (PixelCel *)pixel_cell((unsigned long long)layers * sprite->frames * EMBED_SIZEOF(PixelCel));
    if (cels == EMBED_NULL)
    {
        return 0;
    }
    // a count of layers is far below the range of an int
    PixelLayer *const table =
        (PixelLayer *)table_changed(sprite->layer, sprite->layers, at, (int)count, EMBED_SIZEOF(PixelLayer));
    if (table == EMBED_NULL)
    {
        pixel_cell_free(cels);
        return 0;
    }
    for (unsigned int frame = 0u; frame < sprite->frames; frame += 1u)
    {
        PixelCel *const to = cels + ((embed_word)frame * layers);
        const PixelCel *const from = sprite->cel + ((embed_word)frame * sprite->layers);
        pixel_copy(to, from, at * EMBED_SIZEOF(PixelCel));
        pixel_copy(to + at + count, from + at, (sprite->layers - at) * EMBED_SIZEOF(PixelCel));
        for (unsigned int put = at; put < (at + count); put += 1u)
        {
            to[put].opacity = 255u;
        }
    }
    pixel_cell_free(sprite->cel);
    sprite->cel = cels;
    sprite->layer = table;
    sprite->layers = layers;
    for (unsigned int put = at; put < (at + count); put += 1u)
    {
        table[put].flags = PIXEL_VISIBLE | PIXEL_EDITABLE;
        table[put].opacity = 255u;
    }
    return 1;
}

void pixel_layers_closed(PixelSprite *sprite, unsigned int at, unsigned int count)
{
    const unsigned int layers = sprite->layers - count;
    // The cels and the layers move down inside their own cells. Thus a removal never needs a cell
    PixelCel *to = sprite->cel;
    for (unsigned int frame = 0u; frame < sprite->frames; frame += 1u)
    {
        for (unsigned int layer = 0u; layer < sprite->layers; layer += 1u)
        {
            const PixelCel cel = sprite->cel[((embed_word)frame * sprite->layers) + layer];
            if ((layer >= at) && (layer < (at + count)))
            {
                pixel_image_free(cel.image);
                continue;
            }
            *to = cel;
            to += 1;
        }
    }
    for (unsigned int layer = at; layer < layers; layer += 1u)
    {
        sprite->layer[layer] = sprite->layer[layer + count];
    }
    sprite->layers = layers;
}

int pixel_frames_opened(PixelSprite *sprite, unsigned int at, unsigned int count)
{
    unsigned int *const times = (unsigned int *)pixel_cell((unsigned long long)(sprite->frames + count) * 4ULL);
    if (times == EMBED_NULL)
    {
        return 0;
    }
    PixelCel *const cels = (PixelCel *)table_changed(sprite->cel, sprite->frames * sprite->layers, at * sprite->layers,
                                                     (int)(count * sprite->layers), EMBED_SIZEOF(PixelCel));
    if (cels == EMBED_NULL)
    {
        pixel_cell_free(times);
        return 0;
    }
    pixel_copy(times, sprite->duration, at * 4ULL);
    pixel_copy(times + at + count, sprite->duration + at, (sprite->frames - at) * 4ULL);
    for (unsigned int put = at; put < (at + count); put += 1u)
    {
        times[put] = 100u;
    }
    for (unsigned int put = at * sprite->layers; put < ((at + count) * sprite->layers); put += 1u)
    {
        cels[put].opacity = 255u;
    }
    pixel_cell_free(sprite->duration);
    sprite->duration = times;
    sprite->cel = cels;
    sprite->frames += count;
    for (unsigned int tag = 0u; tag < sprite->tags; tag += 1u)
    {
        PixelTag *const moved = &sprite->tag[tag];
        moved->from += (moved->from >= at) ? count : 0u;
        moved->to += (moved->to >= at) ? count : 0u;
    }
    for (unsigned int slice = 0u; slice < sprite->slices; slice += 1u)
    {
        PixelSlice *const moved = &sprite->slice[slice];
        moved->frame += ((moved->frame >= at) && (moved->frame != 0u)) ? count : 0u;
    }
    return 1;
}

void pixel_frames_closed(PixelSprite *sprite, unsigned int at, unsigned int count)
{
    const unsigned int frames = sprite->frames - count;
    for (unsigned int cel = at * sprite->layers; cel < ((at + count) * sprite->layers); cel += 1u)
    {
        pixel_image_free(sprite->cel[cel].image);
    }
    for (unsigned int cel = at * sprite->layers; cel < (frames * sprite->layers); cel += 1u)
    {
        sprite->cel[cel] = sprite->cel[cel + (count * sprite->layers)];
    }
    for (unsigned int frame = at; frame < frames; frame += 1u)
    {
        sprite->duration[frame] = sprite->duration[frame + count];
    }
    sprite->frames = frames;
    for (unsigned int tag = sprite->tags; tag > 0u; tag -= 1u)
    {
        PixelTag *const moved = &sprite->tag[tag - 1u];
        const unsigned int end = at + count;
        if ((moved->from >= at) && (moved->to < end))
        {
            pixel_tag_removed(sprite, tag - 1u);
            continue;
        }
        moved->from = (moved->from >= end) ? (moved->from - count) : ((moved->from > at) ? at : moved->from);
        moved->to = (moved->to >= end) ? (moved->to - count) : ((moved->to >= at) ? (at - 1u) : moved->to);
    }
    for (unsigned int slice = 0u; slice < sprite->slices; slice += 1u)
    {
        PixelSlice *const moved = &sprite->slice[slice];
        const unsigned int end = at + count;
        moved->frame = (moved->frame >= end) ? (moved->frame - count) : ((moved->frame > at) ? at : moved->frame);
    }
}

PixelTag *pixel_tag_added(PixelSprite *sprite, unsigned int at)
{
    PixelTag *const table = (PixelTag *)table_changed(sprite->tag, sprite->tags, at, 1, EMBED_SIZEOF(PixelTag));
    if (table == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    sprite->tag = table;
    sprite->tags += 1u;
    return &table[at];
}

void pixel_tag_removed(PixelSprite *sprite, unsigned int at)
{
    sprite->tags -= 1u;
    for (unsigned int tag = at; tag < sprite->tags; tag += 1u)
    {
        sprite->tag[tag] = sprite->tag[tag + 1u];
    }
}

PixelSlice *pixel_slice_added(PixelSprite *sprite, unsigned int at)
{
    PixelSlice *const table =
        (PixelSlice *)table_changed(sprite->slice, sprite->slices, at, 1, EMBED_SIZEOF(PixelSlice));
    if (table == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    sprite->slice = table;
    sprite->slices += 1u;
    sprite->groups += 1u;
    table[at].group = sprite->groups;
    return &table[at];
}

void pixel_slice_removed(PixelSprite *sprite, unsigned int at)
{
    sprite->slices -= 1u;
    for (unsigned int slice = at; slice < sprite->slices; slice += 1u)
    {
        sprite->slice[slice] = sprite->slice[slice + 1u];
    }
}

PixelTileset *pixel_tileset_added(PixelSprite *sprite)
{
    PixelTileset *const table = (PixelTileset *)table_changed(sprite->tileset, sprite->tilesets, sprite->tilesets, 1,
                                                              EMBED_SIZEOF(PixelTileset));
    if (table == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    sprite->tileset = table;
    sprite->tilesets += 1u;
    return &table[sprite->tilesets - 1u];
}

unsigned int pixel_layer_end(const PixelSprite *sprite, unsigned int layer)
{
    unsigned int end = layer + 1u;
    while ((end < sprite->layers) && (sprite->layer[end].level > sprite->layer[layer].level))
    {
        end += 1u;
    }
    return end;
}

unsigned int pixel_layer_parent(const PixelSprite *sprite, unsigned int layer)
{
    const unsigned int level = sprite->layer[layer].level;
    for (unsigned int at = layer; (level != 0u) && (at > 0u); at -= 1u)
    {
        if (sprite->layer[at - 1u].level < level)
        {
            return at - 1u;
        }
    }
    return PIXEL_NONE;
}

int pixel_layer_has(const PixelSprite *sprite, unsigned int layer, unsigned int flag)
{
    for (unsigned int at = layer; at != PIXEL_NONE; at = pixel_layer_parent(sprite, at))
    {
        if ((sprite->layer[at].flags & flag) == 0u)
        {
            return 0;
        }
    }
    return 1;
}

// `count` records of `size` bytes at `from` moved before the record `to`, outside the run. The answer is 1, or 0 where
// the pool has no cell
static int table_moved(void *table, unsigned int from, unsigned int count, unsigned int to, unsigned long long size)
{
    unsigned char *const bytes = (unsigned char *)table;
    unsigned char *const held = (unsigned char *)pixel_cell(count * size);
    if (held == EMBED_NULL)
    {
        return 0;
    }
    pixel_copy(held, bytes + (from * size), count * size);
    if (to < from)
    {
        EMBED_CALL(memor.move_up, MemoriaCfg, .dst = bytes + ((to + count) * size), .src = bytes + (to * size),
                   .bytes = (from - to) * size);
        pixel_copy(bytes + (to * size), held, count * size);
    }
    else
    {
        EMBED_CALL(memor.move_down, MemoriaCfg, .dst = bytes + (from * size), .src = bytes + ((from + count) * size),
                   .bytes = (to - from - count) * size);
        pixel_copy(bytes + ((to - count) * size), held, count * size);
    }
    pixel_cell_free(held);
    return 1;
}

int pixel_layers_moved(PixelSprite *sprite, unsigned int from, unsigned int to, unsigned int level)
{
    const unsigned int end = pixel_layer_end(sprite, from);
    if ((to > from) && (to < end))
    {
        return 0;
    }
    const unsigned int was = sprite->layer[from].level;
    for (unsigned int at = from; at < end; at += 1u)
    {
        sprite->layer[at].level = (sprite->layer[at].level - was) + level;
    }
    if ((to == from) || (to == end))
    {
        return 1;
    }
    int moved = table_moved(sprite->layer, from, end - from, to, EMBED_SIZEOF(PixelLayer));
    for (unsigned int frame = 0u; moved && (frame < sprite->frames); frame += 1u)
    {
        moved = table_moved(pixel_cel(sprite, 0u, frame), from, end - from, to, EMBED_SIZEOF(PixelCel));
    }
    return moved;
}

int pixel_frames_moved(PixelSprite *sprite, unsigned int from, unsigned int count, unsigned int to)
{
    if ((to >= from) && (to <= (from + count)))
    {
        return 1;
    }
    return table_moved(sprite->duration, from, count, to, EMBED_SIZEOF(unsigned int)) &&
           table_moved(sprite->cel, from * sprite->layers, count * sprite->layers, to * sprite->layers,
                       EMBED_SIZEOF(PixelCel));
}

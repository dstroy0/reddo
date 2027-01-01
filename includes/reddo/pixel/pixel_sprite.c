// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_sprite.c: the tables of a sprite: its layers, frames, cels, tags, slices, tilesets and palette. A copy of a
// sprite copies the tables and holds each image one more time
#include "pixel.h"

#include "memoria_operor/memoria_operor.h"

// the place of the owner of the tables among those of the pool
#define SPRITE_PLACE platform_owner_place(PIXEL_OWNER)

// a record of any table
typedef union {
    PixelLayer layer;
    PixelCel cel;
    PixelTag tag;
    PixelSlice slice;
    PixelTileset tileset;
    unsigned int duration;
} TableRecord;

static void tables_begun(PixelSprite *sprite)
{
    platform_array_begun(&sprite->layer, EMBED_SIZEOF(PixelLayer), SPRITE_PLACE, PLATFORM_TIER_MOVABLE);
    platform_array_begun(&sprite->duration, EMBED_SIZEOF(unsigned int), SPRITE_PLACE, PLATFORM_TIER_MOVABLE);
    platform_array_begun(&sprite->cel, EMBED_SIZEOF(PixelCel), SPRITE_PLACE, PLATFORM_TIER_MOVABLE);
    platform_array_begun(&sprite->tag, EMBED_SIZEOF(PixelTag), SPRITE_PLACE, PLATFORM_TIER_MOVABLE);
    platform_array_begun(&sprite->slice, EMBED_SIZEOF(PixelSlice), SPRITE_PLACE, PLATFORM_TIER_MOVABLE);
    platform_array_begun(&sprite->tileset, EMBED_SIZEOF(PixelTileset), SPRITE_PLACE, PLATFORM_TIER_MOVABLE);
}

// The sprites that went back, with their tables and their palette. The pool takes a hole again only after its gap is
// full. Each edit makes a state of the history and gives an old one back, and thus the next state takes the tables of
// that one. One thread at a time makes and frees sprites, that of the studio
#define SPRITE_SPARES 8u

typedef struct
{
    PixelSprite *spare[SPRITE_SPARES];
    unsigned int count;
} SpriteCtx;

static SpriteCtx s_sprites;

static void tables_ended(PixelSprite *sprite)
{
    pixel_cell_free(sprite->palette);
    platform_array_ended(&sprite->layer);
    platform_array_ended(&sprite->duration);
    platform_array_ended(&sprite->cel);
    platform_array_ended(&sprite->tag);
    platform_array_ended(&sprite->slice);
    platform_array_ended(&sprite->tileset);
    pixel_cell_free(sprite);
}

void pixel_sprites_released(void)
{
    while (s_sprites.count != 0u)
    {
        s_sprites.count -= 1u;
        tables_ended(s_sprites.spare[s_sprites.count]);
    }
}

// a sprite with the numbers of `sprite`, and with empty tables and a palette of its own: a spare one, or a new one
static PixelSprite *sprite_begun(const PixelSprite *sprite)
{
    PixelSprite *made = EMBED_NULL;
    if (s_sprites.count != 0u)
    {
        s_sprites.count -= 1u;
        made = s_sprites.spare[s_sprites.count];
        const PixelSprite spare = *made;
        *made = *sprite;
        made->palette = spare.palette;
        made->layer = spare.layer;
        made->duration = spare.duration;
        made->cel = spare.cel;
        made->tag = spare.tag;
        made->slice = spare.slice;
        made->tileset = spare.tileset;
    }
    else
    {
        made = (PixelSprite *)pixel_cell(EMBED_SIZEOF(PixelSprite));
        if (made == EMBED_NULL)
        {
            return EMBED_NULL;
        }
        *made = *sprite;
        tables_begun(made);
        made->palette = (Color *)pixel_cell(PIXEL_COLORS * EMBED_SIZEOF(Color));
    }
    made->mask = EMBED_NULL;
    return made;
}

// The records of a table that one read of its movable cell takes. A read costs the same for one record as for a page,
// and an edit copies each table of the sprite
#define SPRITE_PAGE 64u

// up to SPRITE_PAGE records of the table from `at` on read into `page`, or written from it. The answer is their count
static unsigned int page_read(const PlatformArray *table, unsigned long long at, void *page)
{
    const unsigned long long rest = (at < table->count) ? (table->count - at) : 0ULL;
    const unsigned long long count = (rest < SPRITE_PAGE) ? rest : SPRITE_PAGE;
    const int read =
        (count != 0ULL) && platform_movable_read(table->movable, at * table->element, page, count * table->element);
    // a page has SPRITE_PAGE records at the most
    return read ? (unsigned int)count : 0u;
}

static int page_written(const PlatformArray *table, unsigned long long at, const void *page, unsigned int count)
{
    return platform_movable_written(table->movable, at * table->element, page, count * table->element);
}

// the records of `from` put into `to`, which is empty: 1, or 0 where the pool has no cell
static int table_copied(PlatformArray *to, const PlatformArray *from)
{
    if (!platform_array_counted(to, from->count))
    {
        return 0;
    }
    TableRecord page[SPRITE_PAGE];
    for (unsigned long long at = 0ULL; at < from->count; at += SPRITE_PAGE)
    {
        const unsigned int count = page_read(from, at, page);
        if ((count == 0u) || !page_written(to, at, page, count))
        {
            return 0;
        }
    }
    return 1;
}

// `count` records from `from` on put at `to`, in the order that keeps each one that they go over
static void records_slid(PlatformArray *table, unsigned long long from, unsigned long long to, unsigned long long count)
{
    TableRecord record;
    for (unsigned long long step = 0ULL; step < count; step += 1ULL)
    {
        const unsigned long long at = (to > from) ? (count - 1ULL - step) : step;
        (void)platform_array_read(table, from + at, &record);
        (void)platform_array_written(table, to + at, &record);
    }
}

// `count` records opened at `at`, each as `record`: 1, or 0 where the pool has no cell
static int table_opened(PlatformArray *table, unsigned long long at, unsigned long long count, const void *record)
{
    const unsigned long long after = table->count - at;
    if (!platform_array_counted(table, table->count + count))
    {
        return 0;
    }
    records_slid(table, at, at + count, after);
    for (unsigned long long put = at; put < (at + count); put += 1ULL)
    {
        (void)platform_array_written(table, put, record);
    }
    return 1;
}

static void table_closed(PlatformArray *table, unsigned long long at, unsigned long long count)
{
    records_slid(table, at + count, at, table->count - at - count);
    // a table with fewer records keeps its cell
    (void)platform_array_counted(table, table->count - count);
}

int pixel_sides_good(unsigned int width, unsigned int height)
{
    return (width != 0u) && (height != 0u) && (width <= PIXEL_SIDE) && (height <= PIXEL_SIDE) &&
           (((unsigned long long)width * height) <= PIXEL_PIXELS);
}

PixelSprite *pixel_sprite_made(unsigned int width, unsigned int height, unsigned int mode)
{
    if (!pixel_sides_good(width, height))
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
    tables_begun(sprite);
    sprite->palette = (Color *)pixel_cell(PIXEL_COLORS * EMBED_SIZEOF(Color));
    if (sprite->palette == EMBED_NULL)
    {
        pixel_sprite_free(sprite);
        return EMBED_NULL;
    }
    return sprite;
}

// The cels of `sprite` put into `made`, which has none, with a reference of its own for each image. 1, or 0 where the
// pool has no cell, and `made` then has none
static int cels_copied(PixelSprite *made, const PixelSprite *sprite)
{
    const PlatformArray *const from = &sprite->cel;
    if (!platform_array_counted(&made->cel, from->count))
    {
        return 0;
    }
    PixelCel page[SPRITE_PAGE];
    for (unsigned long long at = 0ULL; at < from->count; at += SPRITE_PAGE)
    {
        const unsigned int count = page_read(from, at, page);
        (void)page_written(&made->cel, at, page, count);
        for (unsigned int cel = 0u; cel < count; cel += 1u)
        {
            (void)pixel_image_held(page[cel].image);
        }
    }
    return 1;
}

PixelSprite *pixel_sprite_copied(const PixelSprite *sprite)
{
    PixelSprite *const made = sprite_begun(sprite);
    if (made == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    made->mask = pixel_image_held(sprite->mask);
    // the tables with images go last, since each of their images then has one reference more
    const int plain = (made->palette != EMBED_NULL) && table_copied(&made->layer, &sprite->layer) &&
                      table_copied(&made->duration, &sprite->duration) && table_copied(&made->tag, &sprite->tag) &&
                      table_copied(&made->slice, &sprite->slice);
    if (!plain || !table_copied(&made->tileset, &sprite->tileset) || !cels_copied(made, sprite))
    {
        // the tilesets that went over have no reference of their own
        platform_array_ended(&made->tileset);
        pixel_sprite_free(made);
        return EMBED_NULL;
    }
    pixel_copy(made->palette, sprite->palette, PIXEL_COLORS * EMBED_SIZEOF(Color));
    for (unsigned int at = 0u; at < made->tilesets; at += 1u)
    {
        (void)pixel_image_held(pixel_tileset(made, at).image);
    }
    return made;
}

void pixel_sprite_free(PixelSprite *sprite)
{
    if (sprite == EMBED_NULL)
    {
        return;
    }
    PixelCel page[SPRITE_PAGE];
    for (unsigned long long at = 0ULL; at < sprite->cel.count; at += SPRITE_PAGE)
    {
        const unsigned int read = page_read(&sprite->cel, at, page);
        for (unsigned int cel = 0u; cel < read; cel += 1u)
        {
            pixel_image_free(page[cel].image);
        }
    }
    for (unsigned long long at = 0ULL; at < sprite->tileset.count; at += 1ULL)
    {
        // a count of tilesets is far below the range of its place
        pixel_image_free(pixel_tileset(sprite, (unsigned int)at).image);
    }
    pixel_image_free(sprite->mask);
    if ((s_sprites.count == SPRITE_SPARES) || (sprite->palette == EMBED_NULL))
    {
        tables_ended(sprite);
        return;
    }
    // a table with no record keeps its room
    sprite->mask = EMBED_NULL;
    sprite->layer.count = 0ULL;
    sprite->duration.count = 0ULL;
    sprite->cel.count = 0ULL;
    sprite->tag.count = 0ULL;
    sprite->slice.count = 0ULL;
    sprite->tileset.count = 0ULL;
    s_sprites.spare[s_sprites.count] = sprite;
    s_sprites.count += 1u;
}

// the bytes of `image` where one reference holds it, else 0
static unsigned long long image_bytes(const PixelImage *image)
{
    return ((image != EMBED_NULL) && (image->refs == 1u)) ? pixel_image_bytes(image) : 0ULL;
}

unsigned long long pixel_sprite_bytes(const PixelSprite *sprite)
{
    const unsigned long long cels = (unsigned long long)sprite->layers * sprite->frames;
    unsigned long long bytes = EMBED_SIZEOF(PixelSprite) + (PIXEL_COLORS * EMBED_SIZEOF(Color)) +
                               (sprite->layers * EMBED_SIZEOF(PixelLayer)) + (cels * EMBED_SIZEOF(PixelCel)) +
                               image_bytes(sprite->mask);
    PixelCel page[SPRITE_PAGE];
    for (unsigned long long at = 0ULL; at < cels; at += SPRITE_PAGE)
    {
        const unsigned int read = page_read(&sprite->cel, at, page);
        for (unsigned int cel = 0u; cel < read; cel += 1u)
        {
            bytes += image_bytes(page[cel].image);
        }
    }
    for (unsigned int at = 0u; at < sprite->tilesets; at += 1u)
    {
        bytes += image_bytes(pixel_tileset(sprite, at).image);
    }
    return bytes;
}

// ---- the records ----

PixelLayer pixel_layer(const PixelSprite *sprite, unsigned int at)
{
    PixelLayer layer = {0};
    (void)platform_array_read(&sprite->layer, at, &layer);
    return layer;
}

void pixel_layer_put(PixelSprite *sprite, unsigned int at, const PixelLayer *layer)
{
    (void)platform_array_written(&sprite->layer, at, layer);
}

void pixel_layer_flagged(PixelSprite *sprite, unsigned int at, unsigned int flags, unsigned int off)
{
    PixelLayer layer = pixel_layer(sprite, at);
    layer.flags = (layer.flags & ~off) | flags;
    pixel_layer_put(sprite, at, &layer);
}

PixelTag pixel_tag(const PixelSprite *sprite, unsigned int at)
{
    PixelTag tag = {0};
    (void)platform_array_read(&sprite->tag, at, &tag);
    return tag;
}

void pixel_tag_put(PixelSprite *sprite, unsigned int at, const PixelTag *tag)
{
    (void)platform_array_written(&sprite->tag, at, tag);
}

PixelSlice pixel_slice(const PixelSprite *sprite, unsigned int at)
{
    PixelSlice slice = {0};
    (void)platform_array_read(&sprite->slice, at, &slice);
    return slice;
}

void pixel_slice_put(PixelSprite *sprite, unsigned int at, const PixelSlice *slice)
{
    (void)platform_array_written(&sprite->slice, at, slice);
}

PixelTileset pixel_tileset(const PixelSprite *sprite, unsigned int at)
{
    PixelTileset tileset = {0};
    (void)platform_array_read(&sprite->tileset, at, &tileset);
    return tileset;
}

void pixel_tileset_put(PixelSprite *sprite, unsigned int at, const PixelTileset *tileset)
{
    (void)platform_array_written(&sprite->tileset, at, tileset);
}

unsigned int pixel_duration(const PixelSprite *sprite, unsigned int frame)
{
    unsigned int duration = 0u;
    (void)platform_array_read(&sprite->duration, frame, &duration);
    return duration;
}

void pixel_duration_put(PixelSprite *sprite, unsigned int frame, unsigned int duration)
{
    (void)platform_array_written(&sprite->duration, frame, &duration);
}

PixelCel pixel_cel_at(const PixelSprite *sprite, unsigned long long at)
{
    PixelCel cel = {0};
    (void)platform_array_read(&sprite->cel, at, &cel);
    return cel;
}

void pixel_cel_at_put(PixelSprite *sprite, unsigned long long at, const PixelCel *cel)
{
    (void)platform_array_written(&sprite->cel, at, cel);
}

PixelCel pixel_cel(const PixelSprite *sprite, unsigned int layer, unsigned int frame)
{
    return pixel_cel_at(sprite, ((unsigned long long)frame * sprite->layers) + layer);
}

void pixel_cel_changed(PixelSprite *sprite, unsigned int layer, unsigned int frame, const PixelCel *cel)
{
    pixel_cel_at_put(sprite, ((unsigned long long)frame * sprite->layers) + layer, cel);
}

void pixel_cel_put(PixelSprite *sprite, unsigned int layer, unsigned int frame, PixelImage *image, int x, int y)
{
    const PixelCel cel = pixel_cel(sprite, layer, frame);
    if (image == EMBED_NULL)
    {
        // an empty cel leaves its links, and the others keep their picture
        pixel_image_free(cel.image);
        pixel_cel_changed(sprite, layer, frame, &(PixelCel){.opacity = 255u});
        return;
    }
    const unsigned int opacity = (cel.image == EMBED_NULL) ? 255u : cel.opacity;
    for (unsigned int at = 0u; at < sprite->frames; at += 1u)
    {
        if ((at != frame) && (cel.link == 0u))
        {
            continue;
        }
        PixelCel other = pixel_cel(sprite, layer, at);
        if ((at == frame) || (other.link == cel.link))
        {
            (void)pixel_image_held(image);
            pixel_image_free(other.image);
            other.image = image;
            other.x = x;
            other.y = y;
            other.opacity = (at == frame) ? opacity : other.opacity;
            pixel_cel_changed(sprite, layer, at, &other);
        }
    }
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

// ---- the records put in and taken out ----

int pixel_layers_opened(PixelSprite *sprite, unsigned int at, unsigned int count)
{
    const unsigned int layers = sprite->layers + count;
    const unsigned long long cels = sprite->cel.count;
    if (!platform_array_counted(&sprite->cel, (unsigned long long)layers * sprite->frames))
    {
        return 0;
    }
    if (!table_opened(&sprite->layer, at, count,
                      &(PixelLayer){.flags = PIXEL_VISIBLE | PIXEL_EDITABLE, .opacity = 255u}))
    {
        (void)platform_array_counted(&sprite->cel, cels);
        return 0;
    }
    // the last frame moves first, since each frame moves up
    for (unsigned int frame = sprite->frames; frame > 0u; frame -= 1u)
    {
        const unsigned long long from = (unsigned long long)(frame - 1u) * sprite->layers;
        const unsigned long long to = (unsigned long long)(frame - 1u) * layers;
        records_slid(&sprite->cel, from + at, to + at + count, sprite->layers - at);
        records_slid(&sprite->cel, from, to, at);
        for (unsigned int put = at; put < (at + count); put += 1u)
        {
            pixel_cel_at_put(sprite, to + put, &(PixelCel){.opacity = 255u});
        }
    }
    sprite->layers = layers;
    return 1;
}

void pixel_layers_closed(PixelSprite *sprite, unsigned int at, unsigned int count)
{
    // The cels and the layers move down inside their own cells. Thus a removal never needs a cell
    unsigned long long to = 0ULL;
    for (unsigned int frame = 0u; frame < sprite->frames; frame += 1u)
    {
        for (unsigned int layer = 0u; layer < sprite->layers; layer += 1u)
        {
            const PixelCel cel = pixel_cel(sprite, layer, frame);
            if ((layer >= at) && (layer < (at + count)))
            {
                pixel_image_free(cel.image);
                continue;
            }
            pixel_cel_at_put(sprite, to, &cel);
            to += 1ULL;
        }
    }
    (void)platform_array_counted(&sprite->cel, to);
    table_closed(&sprite->layer, at, count);
    sprite->layers -= count;
}

int pixel_frames_opened(PixelSprite *sprite, unsigned int at, unsigned int count)
{
    if (!table_opened(&sprite->duration, at, count, &(unsigned int){100u}))
    {
        return 0;
    }
    if (!table_opened(&sprite->cel, (unsigned long long)at * sprite->layers, (unsigned long long)count * sprite->layers,
                      &(PixelCel){.opacity = 255u}))
    {
        table_closed(&sprite->duration, at, count);
        return 0;
    }
    sprite->frames += count;
    for (unsigned int tag = 0u; tag < sprite->tags; tag += 1u)
    {
        PixelTag moved = pixel_tag(sprite, tag);
        moved.from += (moved.from >= at) ? count : 0u;
        moved.to += (moved.to >= at) ? count : 0u;
        pixel_tag_put(sprite, tag, &moved);
    }
    for (unsigned int slice = 0u; slice < sprite->slices; slice += 1u)
    {
        PixelSlice moved = pixel_slice(sprite, slice);
        moved.frame += ((moved.frame >= at) && (moved.frame != 0u)) ? count : 0u;
        pixel_slice_put(sprite, slice, &moved);
    }
    return 1;
}

void pixel_frames_closed(PixelSprite *sprite, unsigned int at, unsigned int count)
{
    const unsigned long long first = (unsigned long long)at * sprite->layers;
    const unsigned long long cels = (unsigned long long)count * sprite->layers;
    for (unsigned long long cel = first; cel < (first + cels); cel += 1ULL)
    {
        pixel_image_free(pixel_cel_at(sprite, cel).image);
    }
    table_closed(&sprite->cel, first, cels);
    table_closed(&sprite->duration, at, count);
    sprite->frames -= count;
    const unsigned int end = at + count;
    for (unsigned int tag = sprite->tags; tag > 0u; tag -= 1u)
    {
        PixelTag moved = pixel_tag(sprite, tag - 1u);
        if ((moved.from >= at) && (moved.to < end))
        {
            pixel_tag_removed(sprite, tag - 1u);
            continue;
        }
        moved.from = (moved.from >= end) ? (moved.from - count) : ((moved.from > at) ? at : moved.from);
        moved.to = (moved.to >= end) ? (moved.to - count) : ((moved.to >= at) ? (at - 1u) : moved.to);
        pixel_tag_put(sprite, tag - 1u, &moved);
    }
    for (unsigned int slice = 0u; slice < sprite->slices; slice += 1u)
    {
        PixelSlice moved = pixel_slice(sprite, slice);
        moved.frame = (moved.frame >= end) ? (moved.frame - count) : ((moved.frame > at) ? at : moved.frame);
        pixel_slice_put(sprite, slice, &moved);
    }
}

int pixel_tag_added(PixelSprite *sprite, unsigned int at, const PixelTag *tag)
{
    const int added = table_opened(&sprite->tag, at, 1ULL, tag);
    sprite->tags += added ? 1u : 0u;
    return added;
}

void pixel_tag_removed(PixelSprite *sprite, unsigned int at)
{
    table_closed(&sprite->tag, at, 1ULL);
    sprite->tags -= 1u;
}

int pixel_slice_added(PixelSprite *sprite, unsigned int at, const PixelSlice *slice)
{
    PixelSlice made = *slice;
    made.group = sprite->groups + 1u;
    if (!table_opened(&sprite->slice, at, 1ULL, &made))
    {
        return 0;
    }
    sprite->slices += 1u;
    sprite->groups += 1u;
    return 1;
}

void pixel_slice_removed(PixelSprite *sprite, unsigned int at)
{
    table_closed(&sprite->slice, at, 1ULL);
    sprite->slices -= 1u;
}

int pixel_tileset_added(PixelSprite *sprite, const PixelTileset *tileset)
{
    const int added = platform_array_appended(&sprite->tileset, tileset);
    sprite->tilesets += added ? 1u : 0u;
    return added;
}

unsigned int pixel_layer_end(const PixelSprite *sprite, unsigned int layer)
{
    const unsigned int level = pixel_layer(sprite, layer).level;
    unsigned int end = layer + 1u;
    while ((end < sprite->layers) && (pixel_layer(sprite, end).level > level))
    {
        end += 1u;
    }
    return end;
}

unsigned int pixel_layer_parent(const PixelSprite *sprite, unsigned int layer)
{
    const unsigned int level = pixel_layer(sprite, layer).level;
    for (unsigned int at = layer; (level != 0u) && (at > 0u); at -= 1u)
    {
        if (pixel_layer(sprite, at - 1u).level < level)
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
        if ((pixel_layer(sprite, at).flags & flag) == 0u)
        {
            return 0;
        }
    }
    return 1;
}

// the records from `from` to the one before `to` in the other order
static void records_reversed(PlatformArray *table, unsigned long long from, unsigned long long to)
{
    TableRecord one;
    TableRecord other;
    for (unsigned long long step = 0ULL; step < ((to - from) / 2ULL); step += 1ULL)
    {
        (void)platform_array_read(table, from + step, &one);
        (void)platform_array_read(table, to - 1ULL - step, &other);
        (void)platform_array_written(table, from + step, &other);
        (void)platform_array_written(table, to - 1ULL - step, &one);
    }
}

// `count` records at `from` moved before the record `to`, outside the run. Two runs that change places are each in the
// other order and then the whole is, and thus the move needs no cell
static void records_moved(PlatformArray *table, unsigned long long from, unsigned long long count,
                          unsigned long long to)
{
    const unsigned long long first = (to < from) ? to : from;
    const unsigned long long middle = (to < from) ? from : (from + count);
    const unsigned long long end = (to < from) ? (from + count) : to;
    records_reversed(table, first, middle);
    records_reversed(table, middle, end);
    records_reversed(table, first, end);
}

int pixel_layers_moved(PixelSprite *sprite, unsigned int from, unsigned int to, unsigned int level)
{
    const unsigned int end = pixel_layer_end(sprite, from);
    if ((to > from) && (to < end))
    {
        return 0;
    }
    const unsigned int was = pixel_layer(sprite, from).level;
    for (unsigned int at = from; at < end; at += 1u)
    {
        PixelLayer layer = pixel_layer(sprite, at);
        layer.level = (layer.level - was) + level;
        pixel_layer_put(sprite, at, &layer);
    }
    if ((to == from) || (to == end))
    {
        return 1;
    }
    records_moved(&sprite->layer, from, end - from, to);
    for (unsigned int frame = 0u; frame < sprite->frames; frame += 1u)
    {
        const unsigned long long first = (unsigned long long)frame * sprite->layers;
        records_moved(&sprite->cel, first + from, end - from, first + to);
    }
    return 1;
}

void pixel_frames_moved(PixelSprite *sprite, unsigned int from, unsigned int count, unsigned int to)
{
    if ((to >= from) && (to <= (from + count)))
    {
        return;
    }
    const unsigned long long layers = sprite->layers;
    records_moved(&sprite->duration, from, count, to);
    records_moved(&sprite->cel, from * layers, count * layers, to * layers);
}

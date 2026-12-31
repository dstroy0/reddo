// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_render.c: a frame of a sprite drawn as colors. The cels go one over the other from the lowest up, each with the
// blend mode and the opacity of its layer. A group whose own mode or opacity counts draws on a raster of its own first
#include "pixel.h"

#include "../reddo2d/blend_mode.h"
#include "base/arith/arith.h"
#include "memoria_operor/memoria_operor.h"

// the groups that can draw on a raster of their own at one time
#define RENDER_DEPTH 8u

// the product of two bytes over 255, rounded
static unsigned int byte_product(unsigned int one, unsigned int other)
{
    const unsigned int whole = (one * other) + 128u;
    return (whole + (whole >> 8u)) >> 8u;
}

// one channel of the source `over` on `under`, where `share` of `alpha` is the part of the source
static unsigned int channel_over(unsigned int under, unsigned int over, unsigned int share, unsigned int alpha)
{
    // The two parts are whole numbers below 2^16. Their sum over the alpha is a byte
    const unsigned int whole = (over * share) + (under * (alpha - share));
    return (whole + (alpha / 2u)) / alpha;
}

Color pixel_over(Color under, Color over, unsigned int mode, unsigned int opacity)
{
    const unsigned int share = byte_product(ALPHA_OF(over), opacity);
    if (share == 0u)
    {
        return under;
    }
    const unsigned int below = ALPHA_OF(under);
    Color source = over;
    if ((mode != REDDO2D_BLEND_NORMAL) && (below != 0u))
    {
        const float under_part[3] = {(float)RED_OF(under) / 255.0f, (float)GREEN_OF(under) / 255.0f,
                                     (float)BLUE_OF(under) / 255.0f};
        const float over_part[3] = {(float)RED_OF(over) / 255.0f, (float)GREEN_OF(over) / 255.0f,
                                    (float)BLUE_OF(over) / 255.0f};
        float mixed[3];
        EMBED_CALL(reddo2d_blend.mixed, Reddo2dBlendCfg, .mode = mode, .under = under_part, .over = over_part,
                   .made = mixed);
        unsigned int byte[3];
        for (unsigned int channel = 0u; channel < 3u; channel += 1u)
        {
            // the mode counts as far as there is a backdrop
            const float part = (float)below / 255.0f;
            const float whole = (mixed[channel] * part) + (over_part[channel] * (1.0f - part));
            byte[channel] = (unsigned int)arith_round_whole_f32(arith_clamp_f32(whole, 0.0f, 1.0f) * 255.0f);
        }
        source = RGBA(byte[0], byte[1], byte[2], 255u);
    }
    if ((share == 255u) || (below == 0u))
    {
        return (source & 0x00ffffffu) | (share << 24u);
    }
    const unsigned int alpha = below + share - byte_product(below, share);
    return RGBA(channel_over(RED_OF(under), RED_OF(source), share, alpha),
                channel_over(GREEN_OF(under), GREEN_OF(source), share, alpha),
                channel_over(BLUE_OF(under), BLUE_OF(source), share, alpha), alpha);
}

embed_u32 pixel_tile_word(const PixelTileset *tileset, embed_u32 tile, int x, int y, embed_u32 clear)
{
    const unsigned int id = tile & PIXEL_TILE_ID;
    if ((id == 0u) || (id >= tileset->count) || (tileset->image == EMBED_NULL))
    {
        return clear;
    }
    const int width = (int)tileset->width;
    const int height = (int)tileset->height;
    int across = ((tile & PIXEL_TILE_X) != 0u) ? (width - 1 - x) : x;
    int down = ((tile & PIXEL_TILE_Y) != 0u) ? (height - 1 - y) : y;
    if ((tile & PIXEL_TILE_D) != 0u)
    {
        const int held = across;
        across = down;
        down = held;
    }
    // a tile with unlike sides and a diagonal flip has places past the tile
    return ((across < width) && (down < height))
               ? pixel_image_at(tileset->image, across, (int)(id * tileset->height) + down, clear)
               : clear;
}

// what a cel draws: its words and its place, with its tileset where it is a tilemap
typedef struct
{
    const PixelImage *image;
    const PixelTileset *tileset;
    int x;
    int y;
    int width;
    int height;
} CelDraw;

// the word of the cel at x, y of the sprite, which is inside the cel
static embed_u32 cel_word(const CelDraw *draw, int x, int y, embed_u32 clear)
{
    const int across = x - draw->x;
    const int down = y - draw->y;
    if (draw->tileset == EMBED_NULL)
    {
        return draw->image->pixels[((embed_word)down * draw->image->width) + (embed_word)across];
    }
    const int width = (int)draw->tileset->width;
    const int height = (int)draw->tileset->height;
    const embed_u32 tile = pixel_image_at(draw->image, across / width, down / height, 0u);
    return pixel_tile_word(draw->tileset, tile, across % width, down % height, clear);
}

// The cel of `layer` in `frame` ready to draw. The answer is 0 where it has nothing to draw
static int cel_read(const PixelSprite *sprite, unsigned int layer, unsigned int frame, const PixelLive *live,
                    CelDraw *draw)
{
    if ((live != EMBED_NULL) && (live->layer == layer) && (live->frame == frame))
    {
        *draw = (CelDraw){live->words, EMBED_NULL, 0, 0, (int)sprite->width, (int)sprite->height};
        return 1;
    }
    const PixelCel *const cel = pixel_cel(sprite, layer, frame);
    if (cel->image == EMBED_NULL)
    {
        return 0;
    }
    *draw = (CelDraw){cel->image, EMBED_NULL, cel->x, cel->y, (int)cel->image->width, (int)cel->image->height};
    if (sprite->layer[layer].type == PIXEL_LAYER_TILEMAP)
    {
        if (sprite->layer[layer].tileset >= sprite->tilesets)
        {
            return 0;
        }
        draw->tileset = &sprite->tileset[sprite->layer[layer].tileset];
        draw->width *= (int)draw->tileset->width;
        draw->height *= (int)draw->tileset->height;
    }
    return 1;
}

static void cel_drawn(const PixelSprite *sprite, unsigned int layer, unsigned int opacity, const CelDraw *draw,
                      const Raster *out, Rect part)
{
    const Rect met = pixel_rect_met(part, (Rect){draw->x, draw->y, draw->width, draw->height});
    const PixelLayer *const over = &sprite->layer[layer];
    const embed_u32 clear = pixel_clear_word(sprite);
    const int indexed = sprite->mode == PIXEL_INDEXED;
    const int background = (over->flags & PIXEL_BACKGROUND) != 0u;
    for (int y = met.y; y < (met.y + met.height); y += 1)
    {
        Color *const row = out->pixels + ((embed_word)y * out->width);
        for (int x = met.x; x < (met.x + met.width); x += 1)
        {
            const embed_u32 word = cel_word(draw, x, y, clear);
            Color color = word;
            if (indexed)
            {
                const int shows = (word < sprite->colors) && (background || (word != clear));
                color = shows ? sprite->palette[word] : 0u;
            }
            if (ALPHA_OF(color) != 0u)
            {
                row[x] = ((color >= 0xff000000u) && (opacity == 255u) && (over->blend == REDDO2D_BLEND_NORMAL))
                             ? color
                             : pixel_over(row[x], color, over->blend, opacity);
            }
        }
    }
}

// a group that draws on a raster of its own, and the raster under it
typedef struct
{
    unsigned int layer;
    unsigned int end;
    Raster under;
    PixelImage *held;
} GroupOpen;

// the group `open` put on the raster under it, and its raster given back
static void group_closed(const PixelSprite *sprite, GroupOpen *open, Rect part)
{
    const PixelLayer *const group = &sprite->layer[open->layer];
    for (int y = part.y; y < (part.y + part.height); y += 1)
    {
        const embed_word at = (embed_word)y * open->under.width;
        for (int x = part.x; x < (part.x + part.width); x += 1)
        {
            Color *const under = &open->under.pixels[at + (embed_word)x];
            *under = pixel_over(*under, open->held->pixels[at + (embed_word)x], group->blend, group->opacity);
        }
    }
    pixel_image_free(open->held);
}

// 1 where a cel of the frame has a z-index, which moves it past other layers
static int frame_ordered(const PixelSprite *sprite, unsigned int frame)
{
    for (unsigned int layer = 0u; layer < sprite->layers; layer += 1u)
    {
        if (pixel_cel(sprite, layer, frame)->z != 0)
        {
            return 1;
        }
    }
    return 0;
}

// the layers of the frame into `order`, from the lowest up with the z-index of each cel added
static void frame_order_made(const PixelSprite *sprite, unsigned int frame, unsigned int *order)
{
    for (unsigned int layer = 0u; layer < sprite->layers; layer += 1u)
    {
        const int z = pixel_cel(sprite, layer, frame)->z;
        const int place = (int)layer + z;
        unsigned int at = layer;
        while (at > 0u)
        {
            const int other_z = pixel_cel(sprite, order[at - 1u], frame)->z;
            const int other = (int)order[at - 1u] + other_z;
            if ((other < place) || ((other == place) && (other_z <= z)))
            {
                break;
            }
            order[at] = order[at - 1u];
            at -= 1u;
        }
        order[at] = layer;
    }
}

// the frame drawn, with its reference layers where `references` is 1
static void frame_drawn(const PixelSprite *sprite, unsigned int frame, const PixelLive *live, unsigned int only,
                        Raster *out, Rect part, int references)
{
    const Rect met = pixel_rect_met(part, (Rect){0, 0, (int)sprite->width, (int)sprite->height});
    for (int y = met.y; y < (met.y + met.height); y += 1)
    {
        EMBED_CALL(memor.set, MemoriaCfg, .dst = out->pixels + ((embed_word)y * out->width) + (embed_word)met.x,
                   .val = 0u, .bytes = (embed_word)met.width * EMBED_SIZEOF(Color));
    }
    GroupOpen open[RENDER_DEPTH];
    unsigned int depth = 0u;
    Raster target = *out;
    unsigned int *order = EMBED_NULL;
    if (frame_ordered(sprite, frame))
    {
        order = (unsigned int *)pixel_work(sprite->layers * EMBED_SIZEOF(unsigned int));
        if (order != EMBED_NULL)
        {
            frame_order_made(sprite, frame, order);
        }
    }
    for (unsigned int at = 0u; at < sprite->layers; at += 1u)
    {
        const unsigned int layer = (order != EMBED_NULL) ? order[at] : at;
        while ((depth > 0u) && (layer >= open[depth - 1u].end))
        {
            depth -= 1u;
            target = open[depth].under;
            group_closed(sprite, &open[depth], met);
        }
        const PixelLayer *const read = &sprite->layer[layer];
        const int shown = (only == PIXEL_NONE) ? pixel_layer_has(sprite, layer, PIXEL_VISIBLE)
                                               : ((layer >= only) && (layer < pixel_layer_end(sprite, only)));
        if (!shown || (!references && ((read->flags & PIXEL_REFERENCE) != 0u)))
        {
            continue;
        }
        if (read->type == PIXEL_LAYER_GROUP)
        {
            const int own = (read->blend != REDDO2D_BLEND_NORMAL) || (read->opacity != 255u);
            // a z-index can move a cel out of its group, and the groups then have no raster of their own
            if (own && (order == EMBED_NULL) && (depth < RENDER_DEPTH))
            {
                PixelImage *const held = pixel_image_work(out->width, out->height, 0u);
                if (held != EMBED_NULL)
                {
                    open[depth] = (GroupOpen){layer, pixel_layer_end(sprite, layer), target, held};
                    depth += 1u;
                    target.pixels = held->pixels;
                }
            }
            continue;
        }
        CelDraw draw;
        if (cel_read(sprite, layer, frame, live, &draw))
        {
            const unsigned int cel_opacity = pixel_cel(sprite, layer, frame)->opacity;
            cel_drawn(sprite, layer, byte_product(read->opacity, cel_opacity), &draw, &target, met);
        }
    }
    while (depth > 0u)
    {
        depth -= 1u;
        group_closed(sprite, &open[depth], met);
    }
    pixel_cell_free(order);
}

void pixel_render(const PixelSprite *sprite, unsigned int frame, const PixelLive *live, unsigned int only, Raster *out,
                  Rect part)
{
    frame_drawn(sprite, frame, live, only, out, part, 1);
}

PixelImage *pixel_flat(const PixelSprite *sprite, unsigned int frame)
{
    PixelImage *const made = pixel_image_work(sprite->width, sprite->height, 0u);
    if (made != EMBED_NULL)
    {
        Raster out = {.width = made->width, .height = made->height, .pixels = made->pixels};
        frame_drawn(sprite, frame, EMBED_NULL, PIXEL_NONE, &out, (Rect){0, 0, (int)sprite->width, (int)sprite->height},
                    0);
    }
    return made;
}

PixelImage *pixel_cel_canvas(const PixelSprite *sprite, unsigned int layer, unsigned int frame)
{
    PixelImage *const made = pixel_image_work(sprite->width, sprite->height, 0u);
    if (made != EMBED_NULL)
    {
        pixel_cel_canvas_put(sprite, layer, frame, made);
    }
    return made;
}

void pixel_cel_canvas_put(const PixelSprite *sprite, unsigned int layer, unsigned int frame, PixelImage *made)
{
    const embed_u32 clear = pixel_clear_word(sprite);
    const embed_word count = (embed_word)made->width * made->height;
    CelDraw draw;
    for (embed_word at = 0u; at < count; at += 1u)
    {
        made->pixels[at] = clear;
    }
    if (!cel_read(sprite, layer, frame, EMBED_NULL, &draw))
    {
        return;
    }
    const Rect met = pixel_rect_met((Rect){draw.x, draw.y, draw.width, draw.height},
                                    (Rect){0, 0, (int)made->width, (int)made->height});
    for (int y = met.y; y < (met.y + met.height); y += 1)
    {
        for (int x = met.x; x < (met.x + met.width); x += 1)
        {
            made->pixels[((embed_word)y * made->width) + (embed_word)x] = cel_word(&draw, x, y, clear);
        }
    }
}

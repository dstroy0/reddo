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
        return pixel_image_at(draw->image, across, down, clear);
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

// The words of the cel at x, y in a run of `count` pixels, for a cel that is no tilemap. The answer is EMBED_NULL where
// they are empty, and `empty` has their word
static const embed_u32 *cel_run(const CelDraw *draw, int x, int y, int *count, embed_u32 *empty)
{
    unsigned int run = 0u;
    // the place is inside the cel, and thus no side is below 0
    const embed_u32 *const words =
        pixel_image_words(draw->image, (unsigned int)(x - draw->x), (unsigned int)(y - draw->y), &run);
    *empty = draw->image->empty;
    *count = (int)run;
    return words;
}

// The cel drawn on `out`, whose left top is that of `part`
static void cel_drawn(const PixelSprite *sprite, unsigned int layer, unsigned int opacity, const CelDraw *draw,
                      const Raster *out, Rect part)
{
    const Rect met = pixel_rect_met(part, (Rect){draw->x, draw->y, draw->width, draw->height});
    const PixelLayer *const over = &sprite->layer[layer];
    const embed_u32 clear = pixel_clear_word(sprite);
    const int indexed = sprite->mode == PIXEL_INDEXED;
    const int background = (over->flags & PIXEL_BACKGROUND) != 0u;
    const int right = met.x + met.width;
    for (int y = met.y; y < (met.y + met.height); y += 1)
    {
        Color *const row = out->pixels + ((embed_word)(y - part.y) * out->width);
        for (int x = met.x; x < right;)
        {
            int run = 1;
            embed_u32 empty = 0u;
            const embed_u32 *words = EMBED_NULL;
            if (draw->tileset != EMBED_NULL)
            {
                empty = cel_word(draw, x, y, clear);
            }
            else
            {
                words = cel_run(draw, x, y, &run, &empty);
            }
            const int end = (run < (right - x)) ? (x + run) : right;
            const int nothing =
                (words == EMBED_NULL) && (indexed ? (!background && (empty == clear)) : (empty < 0x01000000u));
            for (int at = x; !nothing && (at < end); at += 1)
            {
                const embed_u32 word = (words != EMBED_NULL) ? words[at - x] : empty;
                Color color = word;
                if (indexed)
                {
                    const int shows = (word < sprite->colors) && (background || (word != clear));
                    color = shows ? sprite->palette[word] : 0u;
                }
                if (ALPHA_OF(color) != 0u)
                {
                    Color *const under = &row[at - part.x];
                    *under = ((color >= 0xff000000u) && (opacity == 255u) && (over->blend == REDDO2D_BLEND_NORMAL))
                                 ? color
                                 : pixel_over(*under, color, over->blend, opacity);
                }
            }
            x = end;
        }
    }
}

// a group that draws on a raster of its own, and the raster under it
typedef struct
{
    unsigned int layer;
    unsigned int end;
    Raster under;
    PixelPlain *held;
} GroupOpen;

// the group `open` put on the raster under it, and its raster given back
static void group_closed(const PixelSprite *sprite, GroupOpen *open)
{
    const PixelLayer *const group = &sprite->layer[open->layer];
    const embed_word count = (embed_word)open->under.width * open->under.height;
    for (embed_word at = 0u; at < count; at += 1u)
    {
        Color *const under = &open->under.pixels[at];
        *under = pixel_over(*under, open->held->pixels[at], group->blend, group->opacity);
    }
    pixel_cell_free(open->held);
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
    EMBED_CALL(memor.set, MemoriaCfg, .dst = out->pixels, .val = 0u,
               .bytes = (embed_word)out->width * out->height * EMBED_SIZEOF(Color));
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
            group_closed(sprite, &open[depth]);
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
                PixelPlain *const held = pixel_plain_work(out->width, out->height);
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
            cel_drawn(sprite, layer, byte_product(read->opacity, cel_opacity), &draw, &target, part);
        }
    }
    while (depth > 0u)
    {
        depth -= 1u;
        group_closed(sprite, &open[depth]);
    }
    pixel_cell_free(order);
}

void pixel_render(const PixelSprite *sprite, unsigned int frame, const PixelLive *live, unsigned int only, Raster *out,
                  Rect part)
{
    frame_drawn(sprite, frame, live, only, out, part, 1);
}

int pixel_frame_occupied(const PixelSprite *sprite, unsigned int frame, const PixelLive *live, Rect part)
{
    const embed_u32 clear = pixel_clear_word(sprite);
    for (unsigned int layer = 0u; layer < sprite->layers; layer += 1u)
    {
        CelDraw draw;
        if ((sprite->layer[layer].type == PIXEL_LAYER_GROUP) || !cel_read(sprite, layer, frame, live, &draw))
        {
            continue;
        }
        const Rect met = pixel_rect_met(part, (Rect){draw.x, draw.y, draw.width, draw.height});
        // a tilemap has few words, and each part that it meets counts
        const int whole = (draw.tileset != EMBED_NULL) || (draw.image->empty != clear);
        if ((met.width != 0) &&
            (whole || pixel_image_occupied(draw.image, (Rect){met.x - draw.x, met.y - draw.y, met.width, met.height})))
        {
            return 1;
        }
    }
    return 0;
}

PixelImage *pixel_flat(const PixelSprite *sprite, unsigned int frame)
{
    return pixel_flat_layer(sprite, frame, PIXEL_NONE);
}

PixelImage *pixel_flat_layer(const PixelSprite *sprite, unsigned int frame, unsigned int layer)
{
    PixelImage *const made = pixel_image_work(sprite->width, sprite->height, 0u);
    PixelPlain *const drawn = pixel_plain_work(PIXEL_BLOCK, PIXEL_BLOCK);
    const unsigned int blocks = ((made != EMBED_NULL) && (drawn != EMBED_NULL)) ? pixel_image_blocks(made) : 0u;
    for (unsigned int at = 0u; at < blocks; at += 1u)
    {
        Rect place;
        (void)pixel_image_block(made, at, &place);
        if (!pixel_frame_occupied(sprite, frame, EMBED_NULL, place))
        {
            continue;
        }
        // the sides of a block are not below 0
        Raster out = {
            .width = (unsigned int)place.width, .height = (unsigned int)place.height, .pixels = drawn->pixels};
        // a picture of the whole sprite leaves its reference layers out
        frame_drawn(sprite, frame, EMBED_NULL, layer, &out, place, layer != PIXEL_NONE);
        for (int y = 0; y < place.height; y += 1)
        {
            pixel_image_row_put(made, (unsigned int)place.x, (unsigned int)(place.y + y), out.width,
                                out.pixels + ((embed_word)y * out.width));
        }
    }
    const int whole = drawn != EMBED_NULL;
    pixel_cell_free(drawn);
    if (!whole)
    {
        pixel_image_free(made);
        return EMBED_NULL;
    }
    return pixel_image_whole(made);
}

static PixelImage *canvas_made(const PixelSprite *sprite, unsigned int layer, unsigned int frame, PixelImage *made)
{
    const embed_u32 clear = pixel_clear_word(sprite);
    CelDraw draw;
    if ((made == EMBED_NULL) || !cel_read(sprite, layer, frame, EMBED_NULL, &draw))
    {
        return made;
    }
    if (draw.tileset == EMBED_NULL)
    {
        pixel_image_laid(made, draw.x, draw.y, draw.image);
        return pixel_image_whole(made);
    }
    const Rect met = pixel_rect_met((Rect){draw.x, draw.y, draw.width, draw.height},
                                    (Rect){0, 0, (int)made->width, (int)made->height});
    for (int y = met.y; y < (met.y + met.height); y += 1)
    {
        for (int x = met.x; x < (met.x + met.width); x += 1)
        {
            pixel_image_put(made, x, y, cel_word(&draw, x, y, clear));
        }
    }
    return pixel_image_whole(made);
}

PixelImage *pixel_cel_canvas(const PixelSprite *sprite, unsigned int layer, unsigned int frame)
{
    return canvas_made(sprite, layer, frame, pixel_image_work(sprite->width, sprite->height, pixel_clear_word(sprite)));
}

PixelImage *pixel_cel_canvas_kept(const PixelSprite *sprite, unsigned int layer, unsigned int frame)
{
    return canvas_made(sprite, layer, frame, pixel_image_made(sprite->width, sprite->height, pixel_clear_word(sprite)));
}

static void words_read(void *context, embed_u32 *words, unsigned int count)
{
    // Explicit cast reads the context as the sprite that the call gave
    const PixelSprite *const sprite = (const PixelSprite *)context;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        words[at] = pixel_color_word(sprite, words[at]);
    }
}

void pixel_colors_worded(const PixelSprite *sprite, PixelImage *image)
{
    // Explicit cast gives the sprite to the run, which only reads it
    pixel_image_mapped(image, words_read, (void *)sprite);
}

static void colors_read(void *context, embed_u32 *words, unsigned int count)
{
    const PixelSprite *const sprite = (const PixelSprite *)context;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        words[at] = pixel_word_color(sprite, words[at]);
    }
}

void pixel_words_colored(const PixelSprite *sprite, PixelImage *image)
{
    // Explicit cast gives the sprite to the run, which only reads it
    pixel_image_mapped(image, colors_read, (void *)sprite);
}

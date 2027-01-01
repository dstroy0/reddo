// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// scene_image.c: a rectangle of an image of a scene put straight on a raster. It can have a scale, a turn, an opacity,
// a blend and a tint. The pictures over the room and the windows of a dialog draw with it.
//
// A rectangle at its own size, with no turn and no tint, blends its rows straight from its image. Another one draws
// first into a clear layer of the size of its box, as two triangles. The layer then blends by its rows. Such a
// rectangle goes into a raster of its own first. Thus a filter reads no pixel beside it
#include "scene_image.h"
#include "base/arith/arith.h"
#include "memoria_operor/memoria_operor.h"

// the lower of two places, and the higher
static embed_i32 image_low(embed_i32 one, embed_i32 other)
{
    return (one < other) ? one : other;
}

static embed_i32 image_high(embed_i32 one, embed_i32 other)
{
    return (one > other) ? one : other;
}

// the part of the box from `left`, `top` to `right`, `bottom` inside `clip`, with no width or no height where none
static CompositorRect image_cut(embed_i32 left, embed_i32 top, embed_i32 right, embed_i32 bottom, CompositorRect clip)
{
    const embed_i32 x = image_high(left, clip.x);
    const embed_i32 y = image_high(top, clip.y);
    const embed_i32 past = image_low(right, clip.x + clip.width);
    const embed_i32 under = image_low(bottom, clip.y + clip.height);
    return (CompositorRect){x, y, past - x, under - y};
}

// whether the tint of `image` changes a pixel
static int image_tinted(const SceneImage *image)
{
    return (image->tone[0] != 0) || (image->tone[1] != 0) || (image->tone[2] != 0) || (image->tone[3] != 0);
}

// The tint `tone` on the `count` pixels at `pixels`, each with its colors multiplied by its alpha. The gray and the
// parts go as those of the screen do (runner_screen.c), and no channel passes the alpha
static void image_toned(Color *pixels, embed_word count, const embed_i32 *tone)
{
    const embed_i32 keep = (embed_i32)(((embed_i64)REDDO2D_FIXED(255) - tone[3]) * 256 / REDDO2D_FIXED(255));
    for (embed_word at = 0u; at < count; at += 1u)
    {
        const Color pixel = pixels[at];
        const embed_i32 alpha = (embed_i32)(pixel >> 24u);
        embed_i32 channel[3];
        for (unsigned int part = 0u; part < 3u; part += 1u)
        {
            // a channel is below 256
            channel[part] = (embed_i32)((pixel >> (16u - (8u * part))) & 0xffu);
        }
        const embed_i32 high = image_high(image_high(channel[0], channel[1]), channel[2]);
        const embed_i32 low = image_low(image_low(channel[0], channel[1]), channel[2]);
        Color made = pixel & 0xff000000u;
        for (unsigned int part = 0u; part < 3u; part += 1u)
        {
            const embed_i32 gray = ((2 * channel[part] * keep) + ((high + low) * (256 - keep)) + 256) >> 9;
            const embed_i32 sum = gray + (((tone[part] / 65536) * alpha) / 255);
            // a channel from 0 to the alpha is below 256
            made |= (Color)image_low(image_high(sum, 0), alpha) << (16u - (8u * part));
        }
        pixels[at] = made;
    }
}

// the rectangle of `image` at its own size put on `raster` inside `clip`, row by row
static void image_plain(const SceneImage *image, Raster *raster, CompositorRect clip)
{
    // the places of a rectangle that reaches the clip are far inside 32 bits
    const embed_i32 left = (embed_i32)arith_floor(image->corner[0] + 0.5);
    const embed_i32 top = (embed_i32)arith_floor(image->corner[1] + 0.5);
    const CompositorRect box =
        image_cut(left, top, left + (embed_i32)image->width, top + (embed_i32)image->height, clip);
    for (embed_i32 row = 0; (box.width > 0) && (row < box.height); row += 1)
    {
        // the box lies inside the raster and inside the rectangle, and thus each place is at 0 or above
        const embed_word from = ((embed_word)(image->source_y + (embed_u32)(box.y + row - top)) * image->page->width) +
                                image->source_x + (embed_u32)(box.x - left);
        const embed_word to = ((embed_word)(embed_u32)(box.y + row) * raster->width) + (embed_u32)box.x;
        EMBED_CALL(compositor_blend.row, CompositorBlendCfg, .target = raster->pixels + to,
                   .source = image->page->pixels + from, .count = (embed_u32)box.width, .light = image->light,
                   .mode = image->mode);
    }
}

// The rectangle of `image` put on `raster` inside `box` through the layer `layer`, which is clear. `own` has the room
// for its pixels
static void image_layered(const SceneImage *image, Color *own, Color *layer, Raster *raster, CompositorRect box)
{
    static const float s_uvs[8] = {0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f};
    static const embed_u32 s_triangles[6] = {0u, 1u, 2u, 0u, 2u, 3u};
    for (unsigned int row = 0u; row < image->height; row += 1u)
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = own + ((embed_word)row * image->width),
                   .src = image->page->pixels + ((embed_word)(image->source_y + row) * image->page->width) +
                          image->source_x,
                   .bytes = (embed_word)image->width * EMBED_SIZEOF(Color));
    }
    if (image_tinted(image))
    {
        image_toned(own, (embed_word)image->width * image->height, image->tone);
    }
    float positions[8];
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        // a place inside the reach of the triangles keeps its parts of a pixel in a float
        positions[at * 2u] = (float)(image->corner[at * 2u] - box.x);
        positions[(at * 2u) + 1u] = (float)(image->corner[(at * 2u) + 1u] - box.y);
    }
    const Raster source = {.width = image->width, .height = image->height, .pixels = own};
    // the sides of the box are above 0
    Raster target = {.width = (unsigned int)box.width, .height = (unsigned int)box.height, .pixels = layer};
    (void)EMBED_CALL(compositor_mesh.triangles, CompositorTrianglesCfg, .target = &target, .source = &source,
                     .positions = positions, .uvs = s_uvs, .triangles = s_triangles, .vertices = 4u, .count = 6u,
                     .linear = image->linear, .premultiplied = 1);
    for (embed_i32 row = 0; row < box.height; row += 1)
    {
        const embed_word to = ((embed_word)(embed_u32)(box.y + row) * raster->width) + (embed_u32)box.x;
        EMBED_CALL(compositor_blend.row, CompositorBlendCfg, .target = raster->pixels + to,
                   .source = layer + ((embed_word)(embed_u32)row * target.width), .count = target.width,
                   .light = image->light, .mode = image->mode);
    }
}

void scene_image_put(const SceneImage *image, Raster *raster, CompositorRect clip, const CellOwner *owner)
{
    const double *const corner = image->corner;
    if ((image->page->pixels == EMBED_NULL) || (image->width == 0u) || (image->height == 0u) || (image->light == 0u) ||
        (clip.width <= 0) || (clip.height <= 0))
    {
        return;
    }
    double low[2] = {corner[0], corner[1]};
    double high[2] = {corner[0], corner[1]};
    for (unsigned int at = 2u; at < 8u; at += 1u)
    {
        low[at & 1u] = (corner[at] < low[at & 1u]) ? corner[at] : low[at & 1u];
        high[at & 1u] = (corner[at] > high[at & 1u]) ? corner[at] : high[at & 1u];
    }
    // a place past the clip by more than a pixel shows nothing, and thus each number holds in 32 bits
    const double right = (double)(clip.x + clip.width) + 1.0;
    const double bottom = (double)(clip.y + clip.height) + 1.0;
    const CompositorRect box = image_cut((embed_i32)arith_floor(arith_clamp(low[0], -1.0, right)),
                                         (embed_i32)arith_floor(arith_clamp(low[1], -1.0, bottom)),
                                         (embed_i32)arith_ceil(arith_clamp(high[0], -1.0, right)),
                                         (embed_i32)arith_ceil(arith_clamp(high[1], -1.0, bottom)), clip);
    if ((box.width <= 0) || (box.height <= 0))
    {
        return;
    }
    const int level = (corner[1] == corner[3]) && (corner[0] == corner[6]);
    if (level && ((corner[2] - corner[0]) == (double)image->width) &&
        ((corner[7] - corner[1]) == (double)image->height) && !image_tinted(image))
    {
        image_plain(image, raster, clip);
        return;
    }
    const embed_word pixels = (embed_word)image->width * image->height;
    // the sides of the box are above 0
    const embed_word layer = (embed_word)(embed_u32)box.width * (embed_u32)box.height;
    Color *const own = (Color *)g_platform_guard->temporary_buf_alloc((pixels + layer) * EMBED_SIZEOF(Color), owner);
    if (own == EMBED_NULL)
    {
        return;
    }
    EMBED_CALL(memor.set, MemoriaCfg, .dst = own + pixels, .val = 0, .bytes = layer * EMBED_SIZEOF(Color));
    image_layered(image, own, own + pixels, raster, box);
    g_platform_guard->buf_release(own, owner);
}

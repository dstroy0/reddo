// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// runner_picture.c: the pictures of a world drawn over the picture of a runner, in the order of their numbers. They go
// over the tint and the weather of the screen, and under its flash and its fade.
//
// A picture at its own size, with no turn and no tint, blends its rows straight from its page. Another one draws first
// into a clear layer of the size of its box, as two triangles. The layer then blends by its rows. The frame of such a
// picture goes into a raster of its own. Thus a filter reads no pixel of another frame of the page
#include "base/arith/arith.h"
#include "memoria_operor/memoria_operor.h"
#include "runner_internal.h"

#define PICTURE_RADIANS (3.14159265358979323846 / 180.0)

// A picture on its way into a raster: its frame on its page, and its values. `scale_x`, `scale_y` are the pixels of the
// raster that one pixel of the frame takes. `origin_x`, `origin_y` is the origin in the pixels of the frame, and `x`,
// `y` its place in the raster
typedef struct
{
    const Reddo2dPicture *picture;
    const Reddo2dSceneFrame *frame;
    const CompositorImage *page;
    double scale_x;
    double scale_y;
    double origin_x;
    double origin_y;
    double x;
    double y;
    embed_u32 light;
} PictureDraw;

// the lower of two places, and the higher
static embed_i32 picture_low(embed_i32 one, embed_i32 other)
{
    return (one < other) ? one : other;
}

static embed_i32 picture_high(embed_i32 one, embed_i32 other)
{
    return (one > other) ? one : other;
}

// the part of the box from `left`, `top` to `right`, `bottom` inside `clip`, with no width or no height where none
static CompositorRect picture_cut(embed_i32 left, embed_i32 top, embed_i32 right, embed_i32 bottom, CompositorRect clip)
{
    const embed_i32 x = picture_high(left, clip.x);
    const embed_i32 y = picture_high(top, clip.y);
    const embed_i32 past = picture_low(right, clip.x + clip.width);
    const embed_i32 under = picture_low(bottom, clip.y + clip.height);
    return (CompositorRect){x, y, past - x, under - y};
}

// The tint `tone` of a picture on the `count` pixels at `pixels`, each with its colors multiplied by its alpha. The
// gray and the parts go as those of the screen do (runner_screen.c), and no channel passes the alpha
static void picture_toned(Color *pixels, embed_word count, const embed_i32 *tone)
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
        const embed_i32 high = picture_high(picture_high(channel[0], channel[1]), channel[2]);
        const embed_i32 low = picture_low(picture_low(channel[0], channel[1]), channel[2]);
        Color made = pixel & 0xff000000u;
        for (unsigned int part = 0u; part < 3u; part += 1u)
        {
            const embed_i32 gray = ((2 * channel[part] * keep) + ((high + low) * (256 - keep)) + 256) >> 9;
            const embed_i32 sum = gray + (((tone[part] / 65536) * alpha) / 255);
            // a channel from 0 to the alpha is below 256
            made |= (Color)picture_low(picture_high(sum, 0), alpha) << (16u - (8u * part));
        }
        pixels[at] = made;
    }
}

// The picture of `draw` at its own size put on `raster` inside `clip`, row by row from its page
static void picture_plain(const PictureDraw *draw, Raster *raster, CompositorRect clip)
{
    const Reddo2dSceneFrame *const frame = draw->frame;
    // a place of a picture is far inside 32 bits, as its values are
    const embed_i32 left = (embed_i32)arith_floor(draw->x - draw->origin_x + 0.5);
    const embed_i32 top = (embed_i32)arith_floor(draw->y - draw->origin_y + 0.5);
    const CompositorRect box =
        picture_cut(left, top, left + (embed_i32)frame->width, top + (embed_i32)frame->height, clip);
    for (embed_i32 row = 0; (box.width > 0) && (row < box.height); row += 1)
    {
        // the box lies inside the raster and inside the frame, and thus each place is at 0 or above
        const embed_word from = ((embed_word)(frame->source_y + (embed_u32)(box.y + row - top)) * draw->page->width) +
                                frame->source_x + (embed_u32)(box.x - left);
        const embed_word to = ((embed_word)(embed_u32)(box.y + row) * raster->width) + (embed_u32)box.x;
        EMBED_CALL(compositor_blend.row, CompositorBlendCfg, .target = raster->pixels + to,
                   .source = draw->page->pixels + from, .count = (embed_u32)box.width, .light = draw->light,
                   .mode = draw->picture->blend);
    }
}

// The corners of the frame of `draw` in the raster into `corner`, x then y of each, from its top left round to its
// bottom left. An angle turns against the clock, as an image_angle does
static void picture_corners(const PictureDraw *draw, double corner[8])
{
    const double angle = ((double)draw->picture->angle / 65536.0) * PICTURE_RADIANS;
    const double cosine = arith_cos(angle);
    const double sine = arith_sin(angle);
    const double across[4] = {0.0, (double)draw->frame->width, (double)draw->frame->width, 0.0};
    const double down[4] = {0.0, 0.0, (double)draw->frame->height, (double)draw->frame->height};
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        const double u = (across[at] - draw->origin_x) * draw->scale_x;
        const double v = (down[at] - draw->origin_y) * draw->scale_y;
        corner[at * 2u] = draw->x + (cosine * u) + (sine * v);
        corner[(at * 2u) + 1u] = draw->y - (sine * u) + (cosine * v);
    }
}

// The picture of `draw` put on `raster` inside `box` through the layer `layer`, which is clear. `own` has the room for
// its frame
static void picture_layered(const PictureDraw *draw, const double corner[8], Color *own, Color *layer, Raster *raster,
                            CompositorRect box, int linear)
{
    static const float s_uvs[8] = {0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f};
    static const embed_u32 s_triangles[6] = {0u, 1u, 2u, 0u, 2u, 3u};
    const Reddo2dSceneFrame *const frame = draw->frame;
    for (unsigned int row = 0u; row < frame->height; row += 1u)
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = own + ((embed_word)row * frame->width),
                   .src =
                       draw->page->pixels + ((embed_word)(frame->source_y + row) * draw->page->width) + frame->source_x,
                   .bytes = (embed_word)frame->width * EMBED_SIZEOF(Color));
    }
    const embed_i32 *const tone = &draw->picture->value[REDDO2D_PICTURE_TONE];
    if ((tone[0] != 0) || (tone[1] != 0) || (tone[2] != 0) || (tone[3] != 0))
    {
        picture_toned(own, (embed_word)frame->width * frame->height, tone);
    }
    float positions[8];
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        // a place inside the reach of the triangles keeps its parts of a pixel in a float
        positions[at * 2u] = (float)(corner[at * 2u] - box.x);
        positions[(at * 2u) + 1u] = (float)(corner[(at * 2u) + 1u] - box.y);
    }
    const Raster source = {.width = frame->width, .height = frame->height, .pixels = own};
    // the sides of the box are above 0
    Raster target = {.width = (unsigned int)box.width, .height = (unsigned int)box.height, .pixels = layer};
    (void)EMBED_CALL(compositor_mesh.triangles, CompositorTrianglesCfg, .target = &target, .source = &source,
                     .positions = positions, .uvs = s_uvs, .triangles = s_triangles, .vertices = 4u, .count = 6u,
                     .linear = linear, .premultiplied = 1);
    for (embed_i32 row = 0; row < box.height; row += 1)
    {
        const embed_word to = ((embed_word)(embed_u32)(box.y + row) * raster->width) + (embed_u32)box.x;
        EMBED_CALL(compositor_blend.row, CompositorBlendCfg, .target = raster->pixels + to,
                   .source = layer + ((embed_word)(embed_u32)row * target.width), .count = target.width,
                   .light = draw->light, .mode = draw->picture->blend);
    }
}

// The picture of `draw` put on the picture of `runner` inside `clip` with a scale, a turn or a tint. A pool with no
// cell for its layer leaves it out of this frame
static void picture_turned(const Reddo2dRunner *runner, const PictureDraw *draw, Raster *raster, CompositorRect clip)
{
    double corner[8];
    picture_corners(draw, corner);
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
    const CompositorRect box = picture_cut((embed_i32)arith_floor(arith_clamp(low[0], -1.0, right)),
                                           (embed_i32)arith_floor(arith_clamp(low[1], -1.0, bottom)),
                                           (embed_i32)arith_ceil(arith_clamp(high[0], -1.0, right)),
                                           (embed_i32)arith_ceil(arith_clamp(high[1], -1.0, bottom)), clip);
    if ((box.width <= 0) || (box.height <= 0))
    {
        return;
    }
    const embed_word frame = (embed_word)draw->frame->width * draw->frame->height;
    // the sides of the box are above 0
    const embed_word layer = (embed_word)(embed_u32)box.width * (embed_u32)box.height;
    Color *const own =
        (Color *)g_platform_guard->temporary_buf_alloc((frame + layer) * EMBED_SIZEOF(Color), runner->owner);
    if (own == EMBED_NULL)
    {
        return;
    }
    EMBED_CALL(memor.set, MemoriaCfg, .dst = own + frame, .val = 0, .bytes = layer * EMBED_SIZEOF(Color));
    const int linear = runner->play.scene.image_filter[draw->frame->image] == COMPOSITOR_FILTER_LINEAR;
    picture_layered(draw, corner, own, own + frame, raster, box, linear);
    g_platform_guard->buf_release(own, runner->owner);
}

// The picture `picture` put on the picture of `runner` inside `clip`. A sprite with no pixels draws nothing
static void picture_put(Reddo2dRunner *runner, const Reddo2dPicture *picture, CompositorRect clip)
{
    const Reddo2dScene *const scene = &runner->play.scene;
    Raster *const raster = &runner->picture;
    const embed_i32 *const value = picture->value;
    // an opacity is from 0 to 1 in 16.16
    const embed_u32 alpha = (embed_u32)(((embed_i64)value[REDDO2D_PICTURE_ALPHA] * 255 + 32768) >> 16);
    if ((scene->live[picture->sprite] != EMBED_NULL) || (alpha == 0u))
    {
        return;
    }
    const Reddo2dSceneFrame *const frame = &scene->drawn_frames[scene->first[picture->sprite]];
    const CompositorImage *const page = &runner->compositor.image[frame->image];
    if ((page->pixels == EMBED_NULL) || (frame->width == 0u) || (frame->height == 0u))
    {
        return;
    }
    const double scale = (double)runner->scale;
    const double step = (double)scene->image_step[frame->image];
    const double texel = (scale * step) / (double)scene->drawn_scale;
    const Reddo2dGame *const game = &runner->play.game;
    // the view of the game stands in the middle of the picture
    const double left = (double)((raster->width - (game->view_width * runner->scale)) / 2u);
    const double top = (double)((raster->height - (game->view_height * runner->scale)) / 2u);
    const int middle = picture->origin == REDDO2D_ORIGIN_CENTER;
    const int own = picture->origin == REDDO2D_ORIGIN_SPRITE;
    const PictureDraw draw = {
        .picture = picture,
        .frame = frame,
        .page = page,
        .scale_x = texel * ((double)value[REDDO2D_PICTURE_XSCALE] / 65536.0),
        .scale_y = texel * ((double)value[REDDO2D_PICTURE_YSCALE] / 65536.0),
        .origin_x = middle ? ((double)frame->width * 0.5) : (own ? (-(double)frame->left / step) : 0.0),
        .origin_y = middle ? ((double)frame->height * 0.5) : (own ? (-(double)frame->top / step) : 0.0),
        .x = left + (scale * ((double)value[REDDO2D_PICTURE_X] / 65536.0)),
        .y = top + (scale * ((double)value[REDDO2D_PICTURE_Y] / 65536.0)),
        .light = alpha * 0x01010101u};
    const embed_i32 *const tone = &value[REDDO2D_PICTURE_TONE];
    const int plain = (draw.scale_x == 1.0) && (draw.scale_y == 1.0) && (picture->angle == 0) && (tone[0] == 0) &&
                      (tone[1] == 0) && (tone[2] == 0) && (tone[3] == 0);
    if (plain)
    {
        picture_plain(&draw, raster, clip);
        return;
    }
    picture_turned(runner, &draw, raster, clip);
}

void runner_pictures_put(Reddo2dRunner *runner, CompositorRect clip)
{
    const Reddo2dWorld *const world = &runner->world;
    for (unsigned int at = 0u; (clip.width > 0) && (clip.height > 0) && (at < world->pictures); at += 1u)
    {
        if (world->picture[at].sprite != REDDO2D_NONE)
        {
            picture_put(runner, &world->picture[at], clip);
        }
    }
}

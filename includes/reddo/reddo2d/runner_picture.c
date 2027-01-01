// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// runner_picture.c: the pictures of a world drawn over the picture of a runner, in the order of their numbers. They go
// over the tint and the weather of the screen, and under its flash and its fade. scene_image.c puts their pixels
#include "base/arith/arith.h"
#include "runner_internal.h"
#include "scene_image.h"

#define PICTURE_RADIANS (3.14159265358979323846 / 180.0)

// A way from the pixels of a frame into a raster. `scale` has the pixels of the raster that one pixel of the frame
// takes, across and down. `origin` is the origin in the pixels of the frame, and `place` its place in the raster
typedef struct
{
    double scale[2];
    double origin[2];
    double place[2];
} PictureWay;

// The corners of `image` in the raster, as the way `way` and the angle `angle` in 16.16 degrees put them. An angle
// turns against the clock, as an image_angle does
static void picture_corners(SceneImage *image, const PictureWay *way, embed_i32 angle)
{
    const double radians = ((double)angle / 65536.0) * PICTURE_RADIANS;
    // an angle of 0 gives these two with no rounding
    const double cosine = (angle == 0) ? 1.0 : arith_cos(radians);
    const double sine = (angle == 0) ? 0.0 : arith_sin(radians);
    const double across[4] = {0.0, (double)image->width, (double)image->width, 0.0};
    const double down[4] = {0.0, 0.0, (double)image->height, (double)image->height};
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        const double u = (across[at] - way->origin[0]) * way->scale[0];
        const double v = (down[at] - way->origin[1]) * way->scale[1];
        image->corner[at * 2u] = way->place[0] + (cosine * u) + (sine * v);
        image->corner[(at * 2u) + 1u] = way->place[1] - (sine * u) + (cosine * v);
    }
}

// The picture `picture` put on the picture of `runner` inside `clip`. A sprite of live limbs has no pixels here
static void picture_put(Reddo2dRunner *runner, const Reddo2dPicture *picture, CompositorRect clip)
{
    const Reddo2dScene *const scene = &runner->play.scene;
    Raster *const raster = &runner->picture;
    const embed_i32 *const value = picture->value;
    if (scene->live[picture->sprite] != EMBED_NULL)
    {
        return;
    }
    const Reddo2dSceneFrame *const frame = &scene->drawn_frames[scene->first[picture->sprite]];
    const double scale = (double)runner->scale;
    const double step = (double)scene->image_step[frame->image];
    const double texel = (scale * step) / (double)scene->drawn_scale;
    const Reddo2dGame *const game = &runner->play.game;
    // the view of the game stands in the middle of the picture
    const double left = (double)((raster->width - (game->view_width * runner->scale)) / 2u);
    const double top = (double)((raster->height - (game->view_height * runner->scale)) / 2u);
    PictureWay way = {.scale = {texel * ((double)value[REDDO2D_PICTURE_XSCALE] / 65536.0),
                                texel * ((double)value[REDDO2D_PICTURE_YSCALE] / 65536.0)},
                      .place = {left + (scale * ((double)value[REDDO2D_PICTURE_X] / 65536.0)),
                                top + (scale * ((double)value[REDDO2D_PICTURE_Y] / 65536.0))}};
    if (picture->origin == REDDO2D_ORIGIN_CENTER)
    {
        way.origin[0] = (double)frame->width * 0.5;
        way.origin[1] = (double)frame->height * 0.5;
    }
    if (picture->origin == REDDO2D_ORIGIN_SPRITE)
    {
        way.origin[0] = -(double)frame->left / step;
        way.origin[1] = -(double)frame->top / step;
    }
    // an opacity is from 0 to 1 in 16.16
    const embed_u32 alpha = (embed_u32)((((embed_i64)value[REDDO2D_PICTURE_ALPHA] * 255) + 32768) >> 16);
    const embed_i32 *const tone = &value[REDDO2D_PICTURE_TONE];
    SceneImage image = {.page = &runner->compositor.image[frame->image],
                        .source_x = frame->source_x,
                        .source_y = frame->source_y,
                        .width = frame->width,
                        .height = frame->height,
                        .light = alpha * 0x01010101u,
                        .mode = picture->blend,
                        .linear = scene->image_filter[frame->image] == COMPOSITOR_FILTER_LINEAR,
                        .tone = {tone[0], tone[1], tone[2], tone[3]}};
    picture_corners(&image, &way, picture->angle);
    scene_image_put(&image, raster, clip, runner->owner);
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

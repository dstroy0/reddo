// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// scene_image.h: a rectangle of an image of a scene, put straight on a raster (scene_image.c)
#ifndef REDDO2D_SCENE_IMAGE_H
#define REDDO2D_SCENE_IMAGE_H
#include "scene.h"

// A rectangle of the image `page`, whose top left is at `source_x`, `source_y`. `corner` has its four corners in the
// raster, x then y of each, from its top left round to its bottom left. `light` is its opacity as a white multiplied by
// it, and `mode` is its blend, a code of the compositor. `linear` is 1 for a soft filter. `tone` is its tint: the red,
// the green, the blue and the gray, in 16.16
typedef struct
{
    const CompositorImage *page;
    embed_u32 source_x;
    embed_u32 source_y;
    embed_u32 width;
    embed_u32 height;
    double corner[8];
    embed_u32 light;
    embed_u32 mode;
    int linear;
    embed_i32 tone[4];
} SceneImage;

// The rectangle `image` put on `raster` inside `clip`, which lies inside the raster. A cell of `owner` holds its layer.
// A pool with no such cell leaves the rectangle out
void scene_image_put(const SceneImage *image, Raster *raster, CompositorRect clip, const CellOwner *owner);

#endif

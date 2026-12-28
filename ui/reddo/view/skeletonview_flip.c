// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeletonview_flip.c: Flip Viewport of Spine 4.3, which shows a pose from its other side. Its text and its keys stay
// as they are. The view draws the pose with no flip, and the pixels of the viewport then turn over in the raster. The
// pointer goes through the same flip on its way to the pose (skeletonview_flip_x)
#include "skeletonview_internal.h"

// 1 while the viewport shows the pose from its other side
static int s_flipped;

int skeletonview_flip_on(void)
{
    return s_flipped;
}

void reddo_skeletonview_flipped(void)
{
    s_flipped = !s_flipped;
}

void skeletonview_flip_draw(const SkeletonviewCtx *args)
{
    const Raster *const raster = args->work->raster;
    // the sides of a raster are a few thousand pixels, far inside an int
    const Rect whole = {0, 0, (int)raster->width, (int)raster->height};
    const Rect view = EMBED_CALL(raster_one.rect_intersect, RasterOneCfg, .one = args->laid->viewport, .other = whole);
    // a viewport with no pose has the words of a refusal, or nothing. A part of a viewport has no middle to turn round
    if (!s_flipped || EMBED_CALL(glass_raster_rect.rect_empty, RasterRectCfg, .rect = args->laid->box) ||
        (view.width != args->laid->viewport.width))
    {
        return;
    }
    // the view is inside the raster, and its places are not negative
    const embed_word wide = (embed_word)view.width;
    for (int row = 0; row < view.height; row += 1)
    {
        Color *const pixels = &raster->pixels[((embed_word)(view.y + row) * raster->width) + (embed_word)view.x];
        for (embed_word at = 0u; at < (wide / 2u); at += 1u)
        {
            const Color left = pixels[at];
            pixels[at] = pixels[wide - 1u - at];
            pixels[wide - 1u - at] = left;
        }
    }
}

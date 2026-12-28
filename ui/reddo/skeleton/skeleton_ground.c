// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_ground.c: the colors of the background of the viewport (skeleton_ground.h)
#include "skeleton_ground.h"

#include "skeleton_color.h"

// each color as 0xRRGGBBAA, and 1 in `given` for a color from Preferences
typedef struct
{
    unsigned int color[REDDO_SKELETON_GROUNDS];
    unsigned int given[REDDO_SKELETON_GROUNDS];
} SkeletonGrounds;

static SkeletonGrounds s_grounds;

int reddo_skeleton_ground_put(const ReddoSkeletonGroundCfg *args)
{
    if (args->at >= REDDO_SKELETON_GROUNDS)
    {
        return 0;
    }
    unsigned int color = 0u;
    const unsigned int digits = EMBED_CALL(reddo_skeleton_color.typed, ReddoSkeletonColorCfg, .text = args->text,
                                           .length = args->length, .pick = {.alpha = 0xffu}, .color_out = &color);
    s_grounds.color[args->at] = color;
    s_grounds.given[args->at] = (digits != 0u) ? 1u : 0u;
    return digits != 0u;
}

unsigned int reddo_skeleton_ground_color(const ReddoSkeletonGroundCfg *args)
{
    const int given = (args->at < REDDO_SKELETON_GROUNDS) && (s_grounds.given[args->at] != 0u);
    return given ? s_grounds.color[args->at] : args->first;
}

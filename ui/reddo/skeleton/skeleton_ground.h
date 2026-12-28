// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_ground.h: the colors of the background of the viewport, as Spine names them. Preferences sets them, and the
// viewport draws with them (skeleton_ground.c)
#ifndef REDDO_SKELETON_GROUND_H
#define REDDO_SKELETON_GROUND_H
#include "base/callback_cfg/callback_cfg.h"

// The colors: that of the whole background, that of the checkers over it, and that of the gradient over both. Then
// their count
#define REDDO_SKELETON_GROUND_BACKGROUND 0u
#define REDDO_SKELETON_GROUND_CHECKERS 1u
#define REDDO_SKELETON_GROUND_GRADIENT 2u
#define REDDO_SKELETON_GROUNDS 3u

typedef struct
{
    unsigned int at;
    const char *text;
    unsigned long long length;
    unsigned int first;
} ReddoSkeletonGroundCfg;

// The color `at` taken from the `length` hex digits at `text`, six or eight. Another text gives the color back to the
// theme. 1 where the text is a color
int reddo_skeleton_ground_put(const ReddoSkeletonGroundCfg *args);
// the color 0xRRGGBBAA of `at`, or `first` where Preferences has none
unsigned int reddo_skeleton_ground_color(const ReddoSkeletonGroundCfg *args);

typedef struct
{
    int (*put)(const ReddoSkeletonGroundCfg *args);
    unsigned int (*color)(const ReddoSkeletonGroundCfg *args);
} ReddoSkeletonGroundNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonGroundNs, put, color);
EMBED_TABLE_STORAGE ReddoSkeletonGroundNs reddo_skeleton_ground EMBED_UNUSED = {
    .put = reddo_skeleton_ground_put,
    .color = reddo_skeleton_ground_color,
};

#endif

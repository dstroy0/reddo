// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_filter.h: the filters of the Graph and of the Dopesheet, and whether a curve passes them. Each call reads
// what its caller gives and holds no state (skeleton_filter.c)
#ifndef REDDO_SKELETON_FILTER_H
#define REDDO_SKELETON_FILTER_H
#include "../../../includes/reddo/reddo2d/dopesheet.h"

typedef struct ReddoSkeletonFilterRowCfg ReddoSkeletonFilterRowCfg;

// The filters of the Graph and of the Dopesheet, in the order of their words in the menu of Spine. Translate, Scale and
// Shear each hold their X and their Y. Current tool holds the bone transform of the tool of the main toolbar. ALL holds
// each filter
#define REDDO_SKELETON_FILTER_ROTATE 0u
#define REDDO_SKELETON_FILTER_TRANSLATE 1u
#define REDDO_SKELETON_FILTER_TRANSLATE_X 2u
#define REDDO_SKELETON_FILTER_TRANSLATE_Y 3u
#define REDDO_SKELETON_FILTER_SCALE 4u
#define REDDO_SKELETON_FILTER_SCALE_X 5u
#define REDDO_SKELETON_FILTER_SCALE_Y 6u
#define REDDO_SKELETON_FILTER_SHEAR 7u
#define REDDO_SKELETON_FILTER_SHEAR_X 8u
#define REDDO_SKELETON_FILTER_SHEAR_Y 9u
#define REDDO_SKELETON_FILTER_TOOL 10u
#define REDDO_SKELETON_FILTER_RGBA 11u
#define REDDO_SKELETON_FILTER_RGB 12u
#define REDDO_SKELETON_FILTER_ALPHA 13u
#define REDDO_SKELETON_FILTER_ATTACH 14u
#define REDDO_SKELETON_FILTER_DEFORM 15u
#define REDDO_SKELETON_FILTER_EVENT 16u
#define REDDO_SKELETON_FILTER_DRAWORDER 17u
#define REDDO_SKELETON_FILTER_IK 18u
#define REDDO_SKELETON_FILTER_TRANSFORM 19u
#define REDDO_SKELETON_FILTER_PATH 20u
#define REDDO_SKELETON_FILTER_PHYSICS 21u
#define REDDO_SKELETON_FILTER_SLIDER 22u
#define REDDO_SKELETON_FILTERS 23u
#define REDDO_SKELETON_FILTER_ALL ((1u << REDDO_SKELETON_FILTERS) - 1u)

// The filters of one view: 1 while they are on, and the bits of the filters in the mask. Then comes the tool of the
// main toolbar, REDDO2D_TOOL_*, or a place past them for the Pose tool
typedef struct
{
    int on;
    unsigned int mask;
    unsigned int tool;
} ReddoSkeletonFilter;

// the bits of the filter `at` of the menu, 0 for a place past the menu
unsigned int reddo_skeleton_filter_row_bits(const ReddoSkeletonFilterRowCfg *args);
// 1 where `filter` shows the curve `value` of the row of a timeline `sheet` of `skeleton_read`
int reddo_skeleton_filter_row_passed(const ReddoSkeletonFilterRowCfg *args);

struct ReddoSkeletonFilterRowCfg
{
    const Reddo2dSkeleton *skeleton_read;
    const Reddo2dDopesheetRow *sheet;
    unsigned int value;
    ReddoSkeletonFilter filter;
    unsigned int at;
};

typedef struct
{
    unsigned int (*bits)(const ReddoSkeletonFilterRowCfg *args);
    int (*passed)(const ReddoSkeletonFilterRowCfg *args);
} ReddoSkeletonFilterRowNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonFilterRowNs, bits, passed);
EMBED_TABLE_STORAGE ReddoSkeletonFilterRowNs reddo_skeleton_filter_row EMBED_UNUSED = {
    .bits = reddo_skeleton_filter_row_bits,
    .passed = reddo_skeleton_filter_row_passed,
};

#endif

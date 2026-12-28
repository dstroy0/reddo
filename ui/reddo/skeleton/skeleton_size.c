// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_size.c: the values of the settings that are numbers, and their ranges (skeleton_size.h)
#include "skeleton_size.h"

// An icon of a row is 16 pixels high, and a lower row cuts it. A depth of the tree steps in as the explorer of tabvla
// does at the start
static const ReddoSkeletonSizeRange s_ranges[REDDO_SKELETON_SIZES] = {
    {16u, 32u, 22u},   {4u, 24u, 12u},
    {25u, 400u, 100u}, {10u, 120u, 50u},
    {0u, 11u, 8u},     {0u, 30u, 15u},
    {1u, 60u, 30u},    {0u, 240u, 0u},
    {0u, 2u, 0u},      {0u, 2u, 0u},
    {0u, 3u, 0u},      {0u, 1u, 0u},
    {0u, 1u, 0u},      {0u, REDDO_SKELETON_CRUMBS, 10u},
    {0u, 1u, 0u},      {0u, 3u, 0u}};

// The value of each setting, and 1 in `given` after a put
typedef struct
{
    unsigned int value[REDDO_SKELETON_SIZES];
    unsigned int given[REDDO_SKELETON_SIZES];
} SkeletonSizes;

static SkeletonSizes s_sizes;

unsigned int reddo_skeleton_size_value(const ReddoSkeletonSizeCfg *args)
{
    if (args->at >= REDDO_SKELETON_SIZES)
    {
        return 0u;
    }
    return (s_sizes.given[args->at] != 0u) ? s_sizes.value[args->at] : s_ranges[args->at].first;
}

void reddo_skeleton_size_put(const ReddoSkeletonSizeCfg *args)
{
    if (args->at >= REDDO_SKELETON_SIZES)
    {
        return;
    }
    const ReddoSkeletonSizeRange *const range = &s_ranges[args->at];
    const unsigned int low = (args->value < range->least) ? range->least : args->value;
    s_sizes.value[args->at] = (low > range->most) ? range->most : low;
    s_sizes.given[args->at] = 1u;
}

ReddoSkeletonSizeRange reddo_skeleton_size_range(const ReddoSkeletonSizeCfg *args)
{
    return (args->at < REDDO_SKELETON_SIZES) ? s_ranges[args->at] : (ReddoSkeletonSizeRange){0u, 0u, 0u};
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_transform_grid.c: the maps of a transform constraint as a grid of ranges and wires. A map of the statement
// has the least of the target, the two ends of the bones, and a scale. The most of the target comes from those. The
// range of the bones divided by the scale is the width of the range of the target
#include "skeleton_transform_grid.h"

#include "../../../includes/reddo/reddo2d/statement.h"

#include "verba_scribo/verba_linea.h"

_Static_assert((REDDO2D_PROPERTY_ROTATE == 0u) && (REDDO2D_PROPERTY_SCALE_X == 3u) &&
                   (REDDO2D_PROPERTY_SHEAR_Y == 5u) && (REDDO2D_PROPERTIES == 6u),
               "skeleton_transform_grid.c: the tables go in the order of the properties");
// the words of the properties in a statement
static const char *const s_words[REDDO2D_PROPERTIES] = {"rotate", "x", "y", "scaleX", "scaleY", "shearY"};
// the range of a property that a new wire gets
static const float s_ranges[REDDO2D_PROPERTIES][2] = {{0.0f, 360.0f}, {0.0f, 100.0f}, {0.0f, 100.0f},
                                                      {0.0f, 1.0f},   {0.0f, 1.0f},   {0.0f, 360.0f}};

#define GRID_BIT(property_) (1u << (property_))

// the map `map` put into the grid. The first map of each end gives its range
static void grid_map_put(ReddoSkeletonTransformGrid *grid, const Reddo2dTransformMap *map)
{
    float *const from = grid->numbers[map->from];
    float *const to = grid->numbers[map->to];
    unsigned int reached = 0u;
    for (unsigned int each = 0u; each < REDDO2D_PROPERTIES; each += 1u)
    {
        reached |= grid->wires[each];
    }
    if (grid->wires[map->from] == 0u)
    {
        const float wide = s_ranges[map->from][1] - s_ranges[map->from][0];
        const int scaled = (map->scale != 0.0f) && (map->max != map->offset);
        from[REDDO_SKELETON_GRID_FROM_MIN] = map->from_offset;
        from[REDDO_SKELETON_GRID_FROM_MAX] =
            map->from_offset + (scaled ? ((map->max - map->offset) / map->scale) : wide);
    }
    if ((reached & GRID_BIT(map->to)) == 0u)
    {
        to[REDDO_SKELETON_GRID_TO_MIN] = map->offset;
        to[REDDO_SKELETON_GRID_TO_MAX] = map->max;
    }
    grid->wires[map->from] |= GRID_BIT(map->to);
}

ReddoSkeletonTransformGrid reddo_skeleton_transform_grid_read(const ReddoSkeletonTransformGridCfg *args)
{
    const Reddo2dConstraint *const constraint = args->constraint_read;
    ReddoSkeletonTransformGrid grid = {.plain = constraint->maps == 0u};
    for (unsigned int line = 0u; line < REDDO2D_PROPERTIES; line += 1u)
    {
        grid.numbers[line][REDDO_SKELETON_GRID_FROM_MIN] = s_ranges[line][0];
        grid.numbers[line][REDDO_SKELETON_GRID_FROM_MAX] = s_ranges[line][1];
        grid.numbers[line][REDDO_SKELETON_GRID_TO_MIN] = s_ranges[line][0];
        grid.numbers[line][REDDO_SKELETON_GRID_TO_MAX] = s_ranges[line][1];
        const int acts = constraint->value[REDDO2D_TRANSFORM_MIX_ROTATE + line] != 0.0;
        grid.wires[line] = (grid.plain && acts) ? GRID_BIT(line) : 0u;
    }
    for (unsigned int map = 0u; map < constraint->maps; map += 1u)
    {
        grid_map_put(&grid, &constraint->map[map]);
    }
    return grid;
}

int reddo_skeleton_transform_grid_wired(const ReddoSkeletonTransformGridCfg *args)
{
    const ReddoSkeletonTransformGrid *const grid = args->grid_read;
    if (args->number < REDDO_SKELETON_GRID_TO_MIN)
    {
        return grid->wires[args->from] != 0u;
    }
    unsigned int reached = 0u;
    for (unsigned int each = 0u; each < REDDO2D_PROPERTIES; each += 1u)
    {
        reached |= grid->wires[each];
    }
    return (reached & GRID_BIT(args->from)) != 0u;
}

void reddo_skeleton_transform_grid_turned(const ReddoSkeletonTransformGridCfg *args)
{
    args->grid_out->wires[args->from] ^= GRID_BIT(args->to);
}

float reddo_skeleton_transform_grid_scale(const ReddoSkeletonTransformGridCfg *args)
{
    const float *const from = args->grid_read->numbers[args->from];
    const float *const to = args->grid_read->numbers[args->to];
    const float wide = from[REDDO_SKELETON_GRID_FROM_MAX] - from[REDDO_SKELETON_GRID_FROM_MIN];
    const float reach = to[REDDO_SKELETON_GRID_TO_MAX] - to[REDDO_SKELETON_GRID_TO_MIN];
    return (wide != 0.0f) ? (reach / wide) : 0.0f;
}

int reddo_skeleton_transform_grid_scaled(const ReddoSkeletonTransformGridCfg *args)
{
    float *const from = args->grid_out->numbers[args->from];
    float *const to = args->grid_out->numbers[args->to];
    const float wide = from[REDDO_SKELETON_GRID_FROM_MAX] - from[REDDO_SKELETON_GRID_FROM_MIN];
    const float reach = to[REDDO_SKELETON_GRID_TO_MAX] - to[REDDO_SKELETON_GRID_TO_MIN];
    const unsigned int wires = args->grid_out->wires[args->from];
    if ((wires & (wires - 1u)) != 0u)
    {
        to[REDDO_SKELETON_GRID_TO_MAX] = to[REDDO_SKELETON_GRID_TO_MIN] + (wide * args->scale);
        return wide != 0.0f;
    }
    if ((args->scale == 0.0f) || (reach == 0.0f))
    {
        return 0;
    }
    from[REDDO_SKELETON_GRID_FROM_MAX] = from[REDDO_SKELETON_GRID_FROM_MIN] + (reach / args->scale);
    return 1;
}

int reddo_skeleton_transform_grid_worded(const ReddoSkeletonTransformGridCfg *args)
{
    const ReddoSkeletonTransformGrid *const grid = args->grid_read;
    const float *const from = grid->numbers[args->from];
    const float *const to = grid->numbers[args->to];
    // a float widens to a double with no loss
    const double numbers[4] = {(double)from[REDDO_SKELETON_GRID_FROM_MIN], (double)to[REDDO_SKELETON_GRID_TO_MIN],
                               (double)to[REDDO_SKELETON_GRID_TO_MAX],
                               (double)reddo_skeleton_transform_grid_scale(args)};
    VerbaLinea key = mmgr_line_over(args->key_out, REDDO_SKELETON_GRID_WORD);
    mmgr_line_put(&key, s_words[args->from]);
    mmgr_line_ch(&key, '.');
    mmgr_line_put(&key, s_words[args->to]);
    (void)mmgr_line_finish(&key);
    VerbaLinea word = mmgr_line_over(args->word_out, REDDO_SKELETON_GRID_WORD);
    for (unsigned int number = 0u; number < 4u; number += 1u)
    {
        mmgr_line_ch(&word, (number == 0u) ? '"' : ' ');
        statement_float_put(&word, numbers[number]);
    }
    mmgr_line_ch(&word, '"');
    (void)mmgr_line_finish(&word);
    return (grid->wires[args->from] & GRID_BIT(args->to)) != 0u;
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_transform_grid.h: the maps of a transform constraint as the grid of Spine 4.3. A line of the grid is a
// property. Its range on the target is at the left, and its range on the bones is at the right. A wire goes from a
// property of the target to a property of the bones. The calls hold no state (skeleton_transform_grid.c)
#ifndef REDDO_SKELETON_TRANSFORM_GRID_H
#define REDDO_SKELETON_TRANSFORM_GRID_H
#include "../../../includes/reddo/reddo2d/skeleton.h"

typedef struct ReddoSkeletonTransformGridCfg ReddoSkeletonTransformGridCfg;

// the numbers of a line: the least and the most of the target, and then those of the bones
#define REDDO_SKELETON_GRID_FROM_MIN 0u
#define REDDO_SKELETON_GRID_FROM_MAX 1u
#define REDDO_SKELETON_GRID_TO_MIN 2u
#define REDDO_SKELETON_GRID_TO_MAX 3u
#define REDDO_SKELETON_GRID_NUMBERS 4u
// the fields of the grid: the numbers of each line, and then the scale of each wire in percent. The scale of the wire
// from a property to another has the place REDDO_SKELETON_GRID_SCALES + from * REDDO2D_PROPERTIES + to
#define REDDO_SKELETON_GRID_SCALES (REDDO2D_PROPERTIES * REDDO_SKELETON_GRID_NUMBERS)
#define REDDO_SKELETON_GRID_FIELDS (REDDO_SKELETON_GRID_SCALES + (REDDO2D_PROPERTIES * REDDO2D_PROPERTIES))
// the bytes of a map in a statement: its key, or its four numbers in quotes
#define REDDO_SKELETON_GRID_WORD 96u

// The grid. `wires` has a bit for each property of the bones that a property of the target goes to. `numbers` are the
// numbers of each line. `plain` is 1 where the statement has no map, and each property then goes to itself
typedef struct
{
    unsigned int wires[REDDO2D_PROPERTIES];
    float numbers[REDDO2D_PROPERTIES][REDDO_SKELETON_GRID_NUMBERS];
    int plain;
} ReddoSkeletonTransformGrid;

// The grid of the transform constraint `constraint_read`. With no map, a property whose mix is 0 has no wire, as that
// property does not act. A range that no wire has takes the range that a new wire gets
ReddoSkeletonTransformGrid reddo_skeleton_transform_grid_read(const ReddoSkeletonTransformGridCfg *args);
// 1 where the number `number` of the line `from` has a wire, and thus shows
int reddo_skeleton_transform_grid_wired(const ReddoSkeletonTransformGridCfg *args);
// `grid_out` with the wire from `from` to `to` turned on or off
void reddo_skeleton_transform_grid_turned(const ReddoSkeletonTransformGridCfg *args);
// The key of the map from `from` to `to` into `key_out` and its four numbers in quotes into `word_out`, each of
// REDDO_SKELETON_GRID_WORD bytes. A range of the target with no width gives a scale of 0. 1 where `grid_read` has the
// wire
int reddo_skeleton_transform_grid_worded(const ReddoSkeletonTransformGridCfg *args);
// The scale of the wire from `from` to `to`: the range on the bones over the range on the target. It is 1 where both
// are as wide, and 0 for a range of the target with no width
float reddo_skeleton_transform_grid_scale(const ReddoSkeletonTransformGridCfg *args);
// `grid_out` with the scale `scale` on that wire, as Spine 4.3 changes it. The most of the target moves. Where the
// property of the target has more wires, the most of the bones moves in its place. 1, or 0 where no range gives that
// scale
int reddo_skeleton_transform_grid_scaled(const ReddoSkeletonTransformGridCfg *args);

struct ReddoSkeletonTransformGridCfg
{
    const Reddo2dConstraint *constraint_read;
    const ReddoSkeletonTransformGrid *grid_read;
    ReddoSkeletonTransformGrid *grid_out;
    unsigned int from;
    unsigned int to;
    unsigned int number;
    float scale;
    char *key_out;
    char *word_out;
};

typedef struct
{
    ReddoSkeletonTransformGrid (*read)(const ReddoSkeletonTransformGridCfg *args);
    int (*wired)(const ReddoSkeletonTransformGridCfg *args);
    void (*turned)(const ReddoSkeletonTransformGridCfg *args);
    int (*worded)(const ReddoSkeletonTransformGridCfg *args);
    float (*scale)(const ReddoSkeletonTransformGridCfg *args);
    int (*scaled)(const ReddoSkeletonTransformGridCfg *args);
} ReddoSkeletonTransformGridNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonTransformGridNs, read, wired, turned, worded, scale, scaled);
EMBED_TABLE_STORAGE ReddoSkeletonTransformGridNs reddo_skeleton_transform_grid EMBED_UNUSED = {
    .read = reddo_skeleton_transform_grid_read,
    .wired = reddo_skeleton_transform_grid_wired,
    .turned = reddo_skeleton_transform_grid_turned,
    .worded = reddo_skeleton_transform_grid_worded,
    .scale = reddo_skeleton_transform_grid_scale,
    .scaled = reddo_skeleton_transform_grid_scaled,
};

#endif

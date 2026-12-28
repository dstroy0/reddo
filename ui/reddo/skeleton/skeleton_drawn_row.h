// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_drawn_row.h: the rows under Draw Order in the tree. The `slot` in front stands first, and a folder has the
// slots under it. Each call reads the rows that its caller gives and holds no state (skeleton_drawn_row.c)
#ifndef REDDO_SKELETON_DRAWN_ROW_H
#define REDDO_SKELETON_DRAWN_ROW_H
#include "base/callback_cfg/callback_cfg.h"
#include "skeleton_tree_row.h"

typedef struct ReddoSkeletonDrawnRowCfg ReddoSkeletonDrawnRowCfg;

// The slots of a row under Draw Order: the place of the first one from the front, and their count
typedef struct
{
    unsigned int from;
    unsigned int count;
} ReddoSkeletonDrawnRun;

// Each call reads the `count` rows `rows_read` of the tree, with the row of Draw Order at `first`
//
// the row after the last row of Draw Order
unsigned int reddo_skeleton_drawn_row_end(const ReddoSkeletonDrawnRowCfg *args);
// the count of the slots under Draw Order before the row `row`
unsigned int reddo_skeleton_drawn_row_before(const ReddoSkeletonDrawnRowCfg *args);
// the row of the `slot` at the place `place` from the front, or the count of the rows for none
unsigned int reddo_skeleton_drawn_row_at(const ReddoSkeletonDrawnRowCfg *args);
// the slots of the row `row`: itself for a `slot`, and each one of a folder
ReddoSkeletonDrawnRun reddo_skeleton_drawn_row_run(const ReddoSkeletonDrawnRowCfg *args);
// The rows `rows` of `slots` slots with no folder put into the order `order_read`, the `slot` at each place from the
// back. `places` has the `slot` of each row, and it goes with the rows
void reddo_skeleton_drawn_row_ordered(const ReddoSkeletonDrawnRowCfg *args);

struct ReddoSkeletonDrawnRowCfg
{
    const ReddoSkeletonTreeRow *rows_read;
    unsigned int count;
    unsigned int first;
    unsigned int row;
    unsigned int place;
    ReddoSkeletonTreeRow *rows;
    unsigned int *places;
    unsigned int slots;
    const unsigned int *order_read;
};

typedef struct
{
    unsigned int (*end)(const ReddoSkeletonDrawnRowCfg *args);
    unsigned int (*before)(const ReddoSkeletonDrawnRowCfg *args);
    unsigned int (*at)(const ReddoSkeletonDrawnRowCfg *args);
    ReddoSkeletonDrawnRun (*run)(const ReddoSkeletonDrawnRowCfg *args);
    void (*ordered)(const ReddoSkeletonDrawnRowCfg *args);
} ReddoSkeletonDrawnRowNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonDrawnRowNs, end, before, at, run, ordered);
EMBED_TABLE_STORAGE ReddoSkeletonDrawnRowNs reddo_skeleton_drawn_row EMBED_UNUSED = {
    .end = reddo_skeleton_drawn_row_end,
    .before = reddo_skeleton_drawn_row_before,
    .at = reddo_skeleton_drawn_row_at,
    .run = reddo_skeleton_drawn_row_run,
    .ordered = reddo_skeleton_drawn_row_ordered,
};

#endif

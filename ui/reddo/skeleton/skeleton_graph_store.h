// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_graph_store.h: the curves that Store of the Graph keeps, and the search of a kept curve. The calls hold no
// state (skeleton_graph_store.c)
#ifndef REDDO_SKELETON_GRAPH_STORE_H
#define REDDO_SKELETON_GRAPH_STORE_H
#include "base/callback_cfg/callback_cfg.h"
#include "platform/platform_pool.h"
#include "skeleton_curves.h"

// The curves of a store: the row of each curve, sorted by the name of its record, its timeline and its curve, with
// their count. Then the keys and the points of a trace of each curve
typedef struct
{
    ReddoSkeletonGraphRow rows[REDDO_SKELETON_GRAPH_ROWS];
    unsigned int count;
    ReddoSkeletonGraphKey keys[REDDO_SKELETON_GRAPH_KEYS];
    ReddoSkeletonGraphPoint points[REDDO_SKELETON_GRAPH_POINTS];
} ReddoSkeletonGraphCurves;

typedef struct ReddoSkeletonGraphStoreCfg ReddoSkeletonGraphStoreCfg;

// The first `rows_count` rows of `curves` made its sorted curves. A row that is no curve goes. The sort takes its room
// from `owner`, and with no room the curves are none
void reddo_skeleton_graph_store_sorted(const ReddoSkeletonGraphStoreCfg *args);
// Each of the `rows_count` rows at `rows` given the points of the same curve of `curves_read`, EMBED_NULL for no store.
// A row with no kept curve has 0 points
void reddo_skeleton_graph_store_matched(const ReddoSkeletonGraphStoreCfg *args);
// The value of the kept curve of `row` at the frame `frame`, on the line between the two points of `curves_read` around
// it. It is `value` where the store has no point of the curve, or where `curves_read` is EMBED_NULL
float reddo_skeleton_graph_store_value(const ReddoSkeletonGraphStoreCfg *args);

struct ReddoSkeletonGraphStoreCfg
{
    ReddoSkeletonGraphCurves *curves;
    const ReddoSkeletonGraphCurves *curves_read;
    ReddoSkeletonGraphRow *rows;
    unsigned int rows_count;
    const ReddoSkeletonGraphRow *row;
    float frame;
    float value;
    const CellOwner *owner;
};

typedef struct
{
    void (*sorted)(const ReddoSkeletonGraphStoreCfg *args);
    void (*matched)(const ReddoSkeletonGraphStoreCfg *args);
    float (*value)(const ReddoSkeletonGraphStoreCfg *args);
} ReddoSkeletonGraphStoreNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonGraphStoreNs, sorted, matched, value);
EMBED_TABLE_STORAGE ReddoSkeletonGraphStoreNs reddo_skeleton_graph_store EMBED_UNUSED = {
    .sorted = reddo_skeleton_graph_store_sorted,
    .matched = reddo_skeleton_graph_store_matched,
    .value = reddo_skeleton_graph_store_value,
};

#endif

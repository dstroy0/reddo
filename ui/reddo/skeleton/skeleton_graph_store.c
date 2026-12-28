// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_graph_store.c: the sort and the search of the curves that Store of the Graph keeps
#include "skeleton_graph_store.h"

#include "skeleton_sorted.h"

#include "cellularum_laboro/cellularum_laboro.h"

// the order of two curves: by the name of their record, then by their timeline, then by their curve
static int store_order(const void *left, const void *right)
{
    const ReddoSkeletonGraphRow *const one = (const ReddoSkeletonGraphRow *)left;
    const ReddoSkeletonGraphRow *const other = (const ReddoSkeletonGraphRow *)right;
    const int same =
        EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = one->record, .other = other->record, .cap = REDDO2D_CHAIN_BYTES);
    const embed_word differs = same ? 0u
                                    : EMBED_CALL(cellul.diff, CatenaFinitaCfg, .src = one->record,
                                                 .other = other->record, .cap = REDDO2D_CHAIN_BYTES - 1u);
    // the first byte that differs gives the order, and the order takes a byte of a name without its sign
    const int names =
        same ? 0 : (((unsigned char)one->record[differs] < (unsigned char)other->record[differs]) ? -1 : 1);
    const int timelines = (int)(one->timeline > other->timeline) - (int)(one->timeline < other->timeline);
    const int values = (int)(one->value > other->value) - (int)(one->value < other->value);
    return (names != 0) ? names : ((timelines != 0) ? timelines : values);
}

void reddo_skeleton_graph_store_sorted(const ReddoSkeletonGraphStoreCfg *args)
{
    ReddoSkeletonGraphCurves *const curves = args->curves;
    unsigned int count = 0u;
    for (unsigned int at = 0u; at < args->rows_count; at += 1u)
    {
        curves->rows[count] = curves->rows[at];
        // a row of a curve adds 1, and each other row 0
        count += (unsigned int)(curves->rows[at].kind == REDDO2D_DOPESHEET_TIMELINE);
    }
    curves->count =
        EMBED_CALL(reddo_skeleton_sorted.made, ReddoSkeletonSortedCfg, .dst = curves->rows, .count = count,
                   .bytes = EMBED_SIZEOF(ReddoSkeletonGraphRow), .order = store_order, .owner = args->owner);
}

void reddo_skeleton_graph_store_matched(const ReddoSkeletonGraphStoreCfg *args)
{
    const ReddoSkeletonGraphCurves *const curves = args->curves_read;
    for (unsigned int at = 0u; at < args->rows_count; at += 1u)
    {
        ReddoSkeletonGraphRow *const row = &args->rows[at];
        row->stored_first = 0u;
        row->stored_points = 0u;
        unsigned int low = 0u;
        unsigned int high = ((curves != EMBED_NULL) && (row->kind == REDDO2D_DOPESHEET_TIMELINE)) ? curves->count : 0u;
        while (low < high)
        {
            const unsigned int middle = low + ((high - low) >> 1u);
            const ReddoSkeletonGraphRow *const kept = &curves->rows[middle];
            const int order = store_order(kept, row);
            row->stored_first = (order == 0) ? kept->first_point : row->stored_first;
            row->stored_points = (order == 0) ? kept->points : row->stored_points;
            low = (order < 0) ? (middle + 1u) : ((order == 0) ? high : low);
            high = (order > 0) ? middle : high;
        }
    }
}

float reddo_skeleton_graph_store_value(const ReddoSkeletonGraphStoreCfg *args)
{
    const unsigned int count = (args->curves_read != EMBED_NULL) ? args->row->stored_points : 0u;
    if (count == 0u)
    {
        return args->value;
    }
    const ReddoSkeletonGraphPoint *const points = args->curves_read->points + args->row->stored_first;
    // the first point past the frame, from 1, as the points go in the order of their frames
    unsigned int low = 1u;
    unsigned int high = count;
    while (low < high)
    {
        const unsigned int middle = low + ((high - low) >> 1u);
        const int below = points[middle].frame <= args->frame;
        low = below ? (middle + 1u) : low;
        high = below ? high : middle;
    }
    const ReddoSkeletonGraphPoint *const left = &points[(low < count) ? (low - 1u) : (count - 1u)];
    const ReddoSkeletonGraphPoint *const right = &points[(low < count) ? low : (count - 1u)];
    const float across = right->frame - left->frame;
    const float part = (across > 0.0f) ? ((args->frame - left->frame) / across) : 0.0f;
    const float inside = (part < 0.0f) ? 0.0f : ((part > 1.0f) ? 1.0f : part);
    return left->value + (inside * (right->value - left->value));
}

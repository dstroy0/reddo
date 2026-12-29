// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_sheet_view.h: the columns of the Dopesheet on show, as Spine navigates them, and the place of the timeline
// under the pointer. The calls hold no state (skeleton_sheet_view.c)
#ifndef REDDO_SKELETON_SHEET_VIEW_H
#define REDDO_SKELETON_SHEET_VIEW_H
#include "base/callback_cfg/callback_cfg.h"
#include "skeleton_sheet_key.h"

// The column at the left edge of the view, and the count of columns across it. A count of 0 fits each frame and the end
// of the last one, and 31 columns at least
typedef struct
{
    float from;
    float across;
} ReddoSkeletonSheetView;

typedef struct ReddoSkeletonSheetViewCfg ReddoSkeletonSheetViewCfg;

// Each call reads the view `view` of an animation of `frames` frames, and `most` is the last frame of the timeline. The
// view that it gives shows no column before 0 or past that frame, and its count is inside the bounds of the zoom
//
// the view with its count of columns, also where that is 0
ReddoSkeletonSheetView reddo_skeleton_sheet_view_shown(const ReddoSkeletonSheetViewCfg *args);
// the view with the count `across` of columns from `from` on
ReddoSkeletonSheetView reddo_skeleton_sheet_view_put(const ReddoSkeletonSheetViewCfg *args);
// The view after `turns` turns of the wheel, with the column `column` under the pointer at its place. A turn above 0
// zooms out, and a drag gives a part of a turn
ReddoSkeletonSheetView reddo_skeleton_sheet_view_zoomed(const ReddoSkeletonSheetViewCfg *args);
// the view with its middle at its place, zoomed to the share `share` of the slider of the Timeline pane
ReddoSkeletonSheetView reddo_skeleton_sheet_view_slid(const ReddoSkeletonSheetViewCfg *args);
// The place of the view on that slider, from 0 for the most columns to 1 for the fewest. The steps of the zoom are even
float reddo_skeleton_sheet_view_share(const ReddoSkeletonSheetViewCfg *args);
// The view that begins at the column `column` where that column is not whole on show, and else the view as it is
ReddoSkeletonSheetView reddo_skeleton_sheet_view_followed(const ReddoSkeletonSheetViewCfg *args);
// the view of each of the `key_count` keys at `keys`, one at least
ReddoSkeletonSheetView reddo_skeleton_sheet_view_fitted(const ReddoSkeletonSheetViewCfg *args);
// The place of the column `column`, in parts of a frame. It is that of a whole frame, or with `fine` that of the
// pointer. Where `loops` is 1, a place past the animation is one of its next turn
unsigned int reddo_skeleton_sheet_view_place(const ReddoSkeletonSheetViewCfg *args);

// The kept box of a drag of a box into `box_out`: its left, its top, its right and its foot. The drag goes from the row
// `rows[0]` to the row `rows[1]`, and its keys from the frame `ends[0]` to `ends[1]`. The box covers whole rows of the
// `row_count` rows
void reddo_skeleton_sheet_view_boxed(const ReddoSkeletonSheetViewCfg *args);
// the kept box `box_out` scaled in time by `factor` from the frame `pivot`
void reddo_skeleton_sheet_view_scaled(const ReddoSkeletonSheetViewCfg *args);

struct ReddoSkeletonSheetViewCfg
{
    ReddoSkeletonSheetView view;
    unsigned int frames;
    unsigned int most;
    float from;
    float across;
    float column;
    float share;
    float turns;
    int fine;
    int loops;
    const ReddoSkeletonSheetKey *keys;
    unsigned int key_count;
    float rows[2];
    float ends[2];
    unsigned int row_count;
    double pivot;
    double factor;
    float *box_out;
};

typedef struct
{
    ReddoSkeletonSheetView (*shown)(const ReddoSkeletonSheetViewCfg *args);
    ReddoSkeletonSheetView (*put)(const ReddoSkeletonSheetViewCfg *args);
    ReddoSkeletonSheetView (*zoomed)(const ReddoSkeletonSheetViewCfg *args);
    ReddoSkeletonSheetView (*slid)(const ReddoSkeletonSheetViewCfg *args);
    float (*share)(const ReddoSkeletonSheetViewCfg *args);
    ReddoSkeletonSheetView (*followed)(const ReddoSkeletonSheetViewCfg *args);
    ReddoSkeletonSheetView (*fitted)(const ReddoSkeletonSheetViewCfg *args);
    unsigned int (*place)(const ReddoSkeletonSheetViewCfg *args);
    void (*boxed)(const ReddoSkeletonSheetViewCfg *args);
    void (*scaled)(const ReddoSkeletonSheetViewCfg *args);
} ReddoSkeletonSheetViewNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonSheetViewNs, shown, put, zoomed, slid, share, followed, fitted, place, boxed, scaled);
EMBED_TABLE_STORAGE ReddoSkeletonSheetViewNs reddo_skeleton_sheet_view EMBED_UNUSED = {
    .shown = reddo_skeleton_sheet_view_shown,
    .put = reddo_skeleton_sheet_view_put,
    .zoomed = reddo_skeleton_sheet_view_zoomed,
    .slid = reddo_skeleton_sheet_view_slid,
    .share = reddo_skeleton_sheet_view_share,
    .followed = reddo_skeleton_sheet_view_followed,
    .fitted = reddo_skeleton_sheet_view_fitted,
    .place = reddo_skeleton_sheet_view_place,
    .boxed = reddo_skeleton_sheet_view_boxed,
    .scaled = reddo_skeleton_sheet_view_scaled,
};

#endif

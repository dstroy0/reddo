// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_plot.h: the searches and the measures of the keys in the plot of the Graph. Each call reads the table of
// curves that its caller gives and holds no state (skeleton_plot.c)
#ifndef REDDO_SKELETON_PLOT_H
#define REDDO_SKELETON_PLOT_H
#include "../../../includes/reddo/reddo2d/box_select.h"
#include "base/callback_cfg/callback_cfg.h"
#include "skeleton_curves.h"

// the most room of the plot along an axis
#define REDDO_SKELETON_PLOT_MOST 1000000.0f
// the turns of the wheel that Alt with a right drag across a whole view zooms by
#define REDDO_SKELETON_PLOT_STRETCH 16.0f

typedef struct ReddoSkeletonPlotCfg ReddoSkeletonPlotCfg;

// Each call reads the `rows_count` rows at `rows` and their keys at `keys`. A curve is on show where its dot is on
//
// the row whose curve has the key `at`, REDDO2D_NONE for none
unsigned int reddo_skeleton_plot_row(const ReddoSkeletonPlotCfg *args);
// The first and the last frame of the selected keys of the curves on show, into the 2 frames at `box_out`. 1, or 0
// where the keys have no two frames
int reddo_skeleton_plot_ends(const ReddoSkeletonPlotCfg *args);
// The lines of the keys of the curves on show inside `box`, put into `lines_out` after its first `count` lines. The
// values go up, and `top` of the box is thus its least value. The answer is the new count, at most `room`
unsigned int reddo_skeleton_plot_inside(const ReddoSkeletonPlotCfg *args);
// the lines of the keys of the curves on show at the frame `frame` into `lines_out`, with their count as the answer
unsigned int reddo_skeleton_plot_lines(const ReddoSkeletonPlotCfg *args);
// The curve that the curve buttons change, REDDO2D_CURVE_*: that of each selected key. Where one key is the selection
// and it is the last of its curves, it is that of the key before it (skeleton_take.h). REDDO2D_NONE with no selected
// key, and REDDO2D_CURVE_BEZIER + 1 for keys of more than one curve
unsigned int reddo_skeleton_plot_curve(const ReddoSkeletonPlotCfg *args);
// The lines of each key of the curve `at` into `lines_out`, with their count as the answer. Where `at` is
// no curve on show, each curve on show gives its keys. They do so too where the selection has each key of `at`
unsigned int reddo_skeleton_plot_all(const ReddoSkeletonPlotCfg *args);
// The value nearest to `value` of a key of a curve on show outside the selection, within `reach`, into `value_out`. A
// key of the row `at` comes first, as Spine prefers a key of the same curve. 1, or 0 where no key is within reach
int reddo_skeleton_plot_near(const ReddoSkeletonPlotCfg *args);
// The box of the plot that shows each key of the curves on show with its handles, into the 4 numbers at `box_out`. They
// are its first frame, its least value, its frames and its values. With `selected` at 1, it shows each selected key
// alone where the selection has one. With no key, it shows `frames` frames and the values from -1 to 1
void reddo_skeleton_plot_fitted(const ReddoSkeletonPlotCfg *args);
// The box `box_read` zoomed by `turns` turns of the wheel round the frame `frame` and the value `value`, into
// `box_out`. The two boxes can be the same one
void reddo_skeleton_plot_zoomed(const ReddoSkeletonPlotCfg *args);
// The box `box_read` of the press of a drag moved with the pointer, into `box_out`. `pressed_read` has the place of
// the press as a share of the box along each axis, and `place_read` has that of the pointer
void reddo_skeleton_plot_panned(const ReddoSkeletonPlotCfg *args);
// The box `box_read` of the press with each axis zoomed apart by the drag, into `box_out`. The frame and the value at
// the press stay at their place. A move to the right or up zooms in
void reddo_skeleton_plot_stretched(const ReddoSkeletonPlotCfg *args);

struct ReddoSkeletonPlotCfg
{
    const ReddoSkeletonGraphRow *rows;
    unsigned int rows_count;
    const ReddoSkeletonGraphKey *keys;
    unsigned int at;
    Reddo2dSelectBox box;
    float frame;
    float value;
    float reach;
    int selected;
    unsigned int frames;
    unsigned int count;
    unsigned int room;
    unsigned int *lines_out;
    float *box_out;
    float *value_out;
    const float *box_read;
    int turns;
    const float *pressed_read;
    const float *place_read;
};

typedef struct
{
    unsigned int (*row)(const ReddoSkeletonPlotCfg *args);
    int (*ends)(const ReddoSkeletonPlotCfg *args);
    unsigned int (*inside)(const ReddoSkeletonPlotCfg *args);
    unsigned int (*lines)(const ReddoSkeletonPlotCfg *args);
    unsigned int (*all)(const ReddoSkeletonPlotCfg *args);
    int (*near)(const ReddoSkeletonPlotCfg *args);
    void (*fitted)(const ReddoSkeletonPlotCfg *args);
    void (*zoomed)(const ReddoSkeletonPlotCfg *args);
    void (*panned)(const ReddoSkeletonPlotCfg *args);
    void (*stretched)(const ReddoSkeletonPlotCfg *args);
    unsigned int (*curve)(const ReddoSkeletonPlotCfg *args);
} ReddoSkeletonPlotNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonPlotNs, row, ends, inside, lines, all, near, fitted, zoomed, panned, stretched, curve);
EMBED_TABLE_STORAGE ReddoSkeletonPlotNs reddo_skeleton_plot EMBED_UNUSED = {
    .row = reddo_skeleton_plot_row,
    .ends = reddo_skeleton_plot_ends,
    .inside = reddo_skeleton_plot_inside,
    .lines = reddo_skeleton_plot_lines,
    .all = reddo_skeleton_plot_all,
    .near = reddo_skeleton_plot_near,
    .fitted = reddo_skeleton_plot_fitted,
    .zoomed = reddo_skeleton_plot_zoomed,
    .panned = reddo_skeleton_plot_panned,
    .stretched = reddo_skeleton_plot_stretched,
    .curve = reddo_skeleton_plot_curve,
};

#endif

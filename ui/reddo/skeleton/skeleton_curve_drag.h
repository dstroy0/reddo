// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_curve_drag.h: the drag of the keys and of the handles in the plot of the Graph. Each call changes the take
// that its caller gives and holds no state (skeleton_curve_drag.c)
#ifndef REDDO_SKELETON_CURVE_DRAG_H
#define REDDO_SKELETON_CURVE_DRAG_H
#include "base/callback_cfg/callback_cfg.h"
#include "skeleton_curves.h"
#include "skeleton_take.h"

// The drag of the keys of the Graph: its curves and their count, and the bytes of the take at the press. Then the frame
// and the value of the press, and the shift and the rise of the last write. Then whether it holds and whether it wrote.
//
// A drag of a handle holds one curve. `handle` is 0 for the handle out of its key and 1 for the handle into the next
// key, and REDDO2D_NONE for a drag of keys. `kept` is the key of the handle as the take holds it at the press, and
// `origin` is the frame and the value of the handle there. `partner` is the place in the take of the key with the
// other handle of the same key, REDDO2D_NONE for none. `partner_kept` is that key at the press.
//
// `key` is the frame and the value of the key of the handle. Then come whether the key is separate, and whether Alt
// was down at the last move.
//
// A drag of an edge of the box of the selected keys holds `edge`, 0 for the left and 1 for the right, and
// REDDO2D_NONE for another drag. `ends` are the first and the last frame of the box at the press.
//
// A drag of keys holds the key of its press as `anchor`, its place among the curves of the drag, and REDDO2D_NONE for
// none. `anchor_row` is the row of the Graph of its curve. `anchor_value` and `anchor_frame` are its value and its frame
// in the plot at the press. The snaps of the drag move that key.
//
// `copies` is 1 for a drag that copies the selected keys, and Shift and Offset then do nothing.
typedef struct
{
    ReddoSkeletonTakeValue curves[REDDO_SKELETON_GRAPH_KEYS];
    unsigned int count;
    unsigned int length;
    float pressed[2];
    double shift;
    float rise;
    int held;
    int copies;
    int written;
    unsigned int handle;
    Reddo2dDopesheetEntry kept;
    float origin[2];
    unsigned int partner;
    Reddo2dDopesheetEntry partner_kept;
    float key[2];
    int separated;
    int separating;
    unsigned int edge;
    float ends[2];
    unsigned int anchor;
    unsigned int anchor_row;
    float anchor_value;
    float anchor_frame;
    int carries;
    int offsets;
} ReddoSkeletonCurveDrag;
typedef struct ReddoSkeletonCurveDragCfg ReddoSkeletonCurveDragCfg;

// The curves on show of the selected keys kept into `curves_out`, each with its key as the take `take_read` has it. A
// deform has no value to set, and stays out. The answer is their count, at most REDDO_SKELETON_GRAPH_KEYS
unsigned int reddo_skeleton_curve_drag_kept(const ReddoSkeletonCurveDragCfg *args);
// The take `take` with each curve of the drag at its value of the press plus `rise`. Each key goes back to its bytes of
// the press first, and the take to its length of the press. 1, or 0 where a new value has no room
int reddo_skeleton_curve_drag_risen(const ReddoSkeletonCurveDragCfg *args);
// The take with the handle of the drag at its place of the press, `shift` seconds and `rise` on. The key of the handle
// and the key of its other handle go back to their records of the press first. Then the key takes the separate state
// of the drag. A `factor` not 0 scales the other handle too. 1, or 0 where the key refuses the handle
int reddo_skeleton_curve_drag_handled(const ReddoSkeletonCurveDragCfg *args);
// The factor of the length of the handle of the drag with the pointer at `pointer`, against its length at the press.
// The pointer then goes onto the line of the handle. `plot` is the box of the plot, and one frame and one value weigh
// as on the screen. A handle with no length gives 1, and its pointer stays
double reddo_skeleton_curve_drag_length(const ReddoSkeletonCurveDragCfg *args);

// The drag `drag_out` begun at the frame `x` and the value `y` over the take `take_read`.
void reddo_skeleton_curve_drag_begun(const ReddoSkeletonCurveDragCfg *args);
// The key of the press found among the curves of the drag `drag_out`, for its snaps. It is the key `at` of the
// `key_count` keys, and a place past them is no key. In a copy, `twins_read` has the place of the twin of each key of
// the take, and each curve of the drag goes to its twin. It is EMBED_NULL for a move
void reddo_skeleton_curve_drag_anchored(const ReddoSkeletonCurveDragCfg *args);
// The handle `side` of the key `at` taken into the drag `drag_out`, 0 for the handle out of its key. `row` is the row
// of its curve, and `entry` the place of its key in the take. With `separates` at 1, Alt is down at the press
void reddo_skeleton_curve_drag_gripped(const ReddoSkeletonCurveDragCfg *args);
struct ReddoSkeletonCurveDragCfg
{
    const ReddoSkeletonGraphRow *rows;
    unsigned int rows_count;
    const ReddoSkeletonGraphKey *keys;
    const ReddoSkeletonTake *take_read;
    ReddoSkeletonTakeValue *curves_out;
    ReddoSkeletonTake *take;
    const ReddoSkeletonCurveDrag *drag;
    double shift;
    float rise;
    double factor;
    const float *plot;
    float *pointer;
    ReddoSkeletonCurveDrag *drag_out;
    float x;
    float y;
    unsigned int key_count;
    unsigned int at;
    const unsigned int *twins_read;
    unsigned int row;
    unsigned int entry;
    unsigned int side;
    int separates;
};

typedef struct
{
    unsigned int (*kept)(const ReddoSkeletonCurveDragCfg *args);
    int (*risen)(const ReddoSkeletonCurveDragCfg *args);
    int (*handled)(const ReddoSkeletonCurveDragCfg *args);
    double (*length)(const ReddoSkeletonCurveDragCfg *args);
    void (*begun)(const ReddoSkeletonCurveDragCfg *args);
    void (*anchored)(const ReddoSkeletonCurveDragCfg *args);
    void (*gripped)(const ReddoSkeletonCurveDragCfg *args);
} ReddoSkeletonCurveDragNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonCurveDragNs, kept, risen, handled, length, begun, anchored, gripped);
EMBED_TABLE_STORAGE ReddoSkeletonCurveDragNs reddo_skeleton_curve_drag EMBED_UNUSED = {
    .kept = reddo_skeleton_curve_drag_kept,
    .risen = reddo_skeleton_curve_drag_risen,
    .handled = reddo_skeleton_curve_drag_handled,
    .length = reddo_skeleton_curve_drag_length,
    .begun = reddo_skeleton_curve_drag_begun,
    .anchored = reddo_skeleton_curve_drag_anchored,
    .gripped = reddo_skeleton_curve_drag_gripped,
};

#endif

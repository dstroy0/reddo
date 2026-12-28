// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_run.h: a change of the text of a skeleton as one run, and the read of the skeleton that the change comes
// from. Each call reads what its caller gives and holds no state (skeleton_run.c)
#ifndef REDDO_SKELETON_RUN_H
#define REDDO_SKELETON_RUN_H
#include "../../../includes/reddo/reddo2d/edit.h"
#include "../../../includes/reddo/reddo2d/skeleton.h"
#include "../reddo_text.h"
#include "base/callback_cfg/callback_cfg.h"
#include "platform/platform_pool.h"

typedef struct ReddoSkeletonRunCfg ReddoSkeletonRunCfg;

// A run of the text of a view that takes the place of some lines. First come the text of the view and its length. Then
// come the temporary cell of the run with the bytes in it, and the two ends of the lines. Then comes the line from 1
// that the cursor takes, 0 where the text does not change. The step of undo of the run follows, one of VIEW_DRAG_*.
//
// Then comes the owner of the cell. The view `key` and the call `lines` serve a run with no text. An edit asks that
// call for the lines that it needs.
//
// `total` is the count of the lines of the text. The last of them is empty where the text ends with a line end.
//
// Last are the pieces of the run in the order of the text, a Reddo2dSkeletonPiece each. A run with pieces writes those
// alone, and a run with none writes the whole cell. `way` is what the pieces do, one of REDDO2D_PIECES_*
typedef struct
{
    const char *text;
    unsigned long long length;
    char *cell;
    embed_word bytes;
    Position ends[2];
    unsigned int line;
    unsigned int drag;
    const CellOwner *owner;
    const char *key;
    int (*lines)(const Reddo2dSkeletonLinesCfg *args);
    unsigned long long total;
    PlatformArray pieces;
    unsigned int way;
    unsigned int past;
} ReddoSkeletonRun;

// A use of the skeleton of a text, with its context. The run `run` takes the text and the owner first, EMBED_NULL for a
// use with no run. The cell of the skeleton comes from `owner`. `read` then is 1 where the text reads as a skeleton
typedef struct
{
    void (*use)(const Reddo2dSkeleton *skeleton, void *context);
    void *context;
    ReddoSkeletonRun *run;
    const CellOwner *owner;
    int read;
} ReddoSkeletonRunUse;

// The skeleton of the `length` bytes at `text` given to `use` with `context`, from a cell of `owner`. 1, or 0 where the
// text does not read or the pool has no room
int reddo_skeleton_run_read(const ReddoSkeletonRunCfg *args);
// the same for a walk of the texts of the document, whose context is a ReddoSkeletonRunUse
void reddo_skeleton_run_used(const EachTextLengthCfg *args);
// The run `run` made, with `bytes` bytes in its cell. It goes between the two lines `places_read` from 1, each 0 for
// the end of the text. The cursor takes the line `line`, 0 for no change
void reddo_skeleton_run_made(const ReddoSkeletonRunCfg *args);
// `made` is 1 where an edit made the text `text_out`. The call copies that text into a cell of the run `run` at its
// size, and it gives the text back. 1, or 0 for no change or no cell
int reddo_skeleton_run_filled(const ReddoSkeletonRunCfg *args);
// Rename of the `nodes` nodes at `nodes_read` to the names at `names_read`, with the options `options`, onto the run
// `run`. The run gives the lines that can have an old name. 1, or 0 for no change
int reddo_skeleton_run_renamed(const ReddoSkeletonRunCfg *args);
// The edit `edit` with the values `values_read`, onto the run `run`. The run gives the lines that the edit asks for,
// and `way` is what its pieces do. The cursor takes the line that the edit gives. 1, or 0 for no change
int reddo_skeleton_run_edited(const ReddoSkeletonRunCfg *args);
// The lines from `line` to `last` of the run `run` in a temporary cell of its owner, which the caller gives back. A 0
// ends the text, and its bytes go into `length_out`. EMBED_NULL where a line does not read or the pool has no room
char *reddo_skeleton_run_taken(const ReddoSkeletonRunCfg *args);
// The pieces of the run `run` begun with none, for the edit that makes the run. `way` is what they do, one of
// REDDO2D_PIECES_*. Then the pieces given back
PlatformArray *reddo_skeleton_run_pieced(const ReddoSkeletonRunCfg *args);
void reddo_skeleton_run_ended(const ReddoSkeletonRunCfg *args);
// The end of the `length` bytes at `text`: the answer is its line from 0, and its column goes into `units_out`
unsigned long long reddo_skeleton_run_end(const ReddoSkeletonRunCfg *args);
// The text of the run `run` with the run in the place of its lines, in a temporary cell of `owner`. The length goes
// into `length_out`. EMBED_NULL where the pool has no room
char *reddo_skeleton_run_spliced(const ReddoSkeletonRunCfg *args);

struct ReddoSkeletonRunCfg
{
    const char *text;
    unsigned long long length;
    void (*use)(const Reddo2dSkeleton *skeleton, void *context);
    void *context;
    const CellOwner *owner;
    ReddoSkeletonRun *run;
    const unsigned int *places_read;
    embed_word bytes;
    unsigned int line;
    unsigned int last;
    unsigned int way;
    int (*edit)(const Reddo2dEditCfg *args);
    const Reddo2dEditCfg *values_read;
    PlatformText *text_out;
    int made;
    const Reddo2dSkeleton *skeleton_read;
    const unsigned int *nodes_read;
    const char *const *names_read;
    unsigned int nodes;
    unsigned int options;
    unsigned long long *units_out;
    unsigned long long *length_out;
};

typedef struct
{
    int (*read)(const ReddoSkeletonRunCfg *args);
    void (*made)(const ReddoSkeletonRunCfg *args);
    int (*filled)(const ReddoSkeletonRunCfg *args);
    int (*renamed)(const ReddoSkeletonRunCfg *args);
    int (*edited)(const ReddoSkeletonRunCfg *args);
    char *(*taken)(const ReddoSkeletonRunCfg *args);
    PlatformArray *(*pieced)(const ReddoSkeletonRunCfg *args);
    void (*ended)(const ReddoSkeletonRunCfg *args);
    unsigned long long (*end)(const ReddoSkeletonRunCfg *args);
    char *(*spliced)(const ReddoSkeletonRunCfg *args);
} ReddoSkeletonRunNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonRunNs, read, made, filled, renamed, edited, taken, pieced, ended, end, spliced);
EMBED_TABLE_STORAGE ReddoSkeletonRunNs reddo_skeleton_run EMBED_UNUSED = {
    .read = reddo_skeleton_run_read,
    .made = reddo_skeleton_run_made,
    .filled = reddo_skeleton_run_filled,
    .renamed = reddo_skeleton_run_renamed,
    .edited = reddo_skeleton_run_edited,
    .taken = reddo_skeleton_run_taken,
    .pieced = reddo_skeleton_run_pieced,
    .ended = reddo_skeleton_run_ended,
    .end = reddo_skeleton_run_end,
    .spliced = reddo_skeleton_run_spliced,
};

#endif

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_tree_fold.h: the arrows of the tree. A row with rows under it opens and closes, as a parent in the Hierarchy
// of Unity does. The calls hold no state (skeleton_tree_fold.c).
//
// A row keeps its state over a read of the text by its identity. That is a digest of its kind, its name and the
// identity of its parent. The identities of the closed rows go into one temporary cell at their count. A sort of the
// cell goes once, and a binary search then finds each new row in it
#ifndef REDDO_SKELETON_TREE_FOLD_H
#define REDDO_SKELETON_TREE_FOLD_H
#include "base/callback_cfg/callback_cfg.h"
#include "platform/platform_pool.h"
#include "skeleton_tree_row.h"

typedef struct ReddoSkeletonTreeFoldCfg ReddoSkeletonTreeFoldCfg;

// The states of a row that the identities keep, and their count. They are a closed arrow, a dot in the state off, and a
// place in the selection
#define REDDO_SKELETON_FOLD_CLOSED 0u
#define REDDO_SKELETON_FOLD_HIDDEN 1u
#define REDDO_SKELETON_FOLD_TAKEN 2u
#define REDDO_SKELETON_FOLD_STATES 3u

// for each state, the sorted identities of the rows that have it, in a temporary cell, EMBED_NULL for none
typedef struct
{
    unsigned long long *ids[REDDO_SKELETON_FOLD_STATES];
    unsigned int count[REDDO_SKELETON_FOLD_STATES];
} ReddoSkeletonFolds;

// the states of the `count` rows at `rows_read`, in cells of `owner`
ReddoSkeletonFolds reddo_skeleton_tree_fold_taken(const ReddoSkeletonTreeFoldCfg *args);
// the cells of `folds` given back to `owner`
void reddo_skeleton_tree_fold_ended(const ReddoSkeletonTreeFoldCfg *args);
// The `count` new rows at `rows_out` with their identities, their arrows and the states of `folds`. With `stays` at 1,
// each row keeps the states that it has at its place. The bones and the slots of the hierarchy, the slots of Draw Order
// and the events get a dot
void reddo_skeleton_tree_fold_put(const ReddoSkeletonTreeFoldCfg *args);
// The rows at `rows_out` that the filters `bits` take out, a bit for each REDDO_SKELETON_TREE_FILTER_*. With `matching`
// at 1, a row that does not match the search goes too. Each row gets its indent, and whether a row under it can show.
// `places_read` has the place of each row in its table
void reddo_skeleton_tree_fold_filtered(const ReddoSkeletonTreeFoldCfg *args);
// The rows on show into `seen_out`, with their count as the answer. Where `bits` takes the bones out, each `slot`
// stands with the rows under it in the draw order, the one in front first. The groups follow
unsigned int reddo_skeleton_tree_fold_listed(const ReddoSkeletonTreeFoldCfg *args);

// The place of the row `at` among the `seen` rows on show at `seen_read`. A row that is not on show has the place of
// the next row after it
unsigned int reddo_skeleton_tree_fold_place(const ReddoSkeletonTreeFoldCfg *args);
// The nodes of the rows on show from the row `from` to the row `at` into `nodes_out`, with their count as the answer.
// The node of `from` comes first, also where a closed arrow hides its row. `nodes_out` has room for 2 nodes more than
// the rows on show
unsigned int reddo_skeleton_tree_fold_ranged(const ReddoSkeletonTreeFoldCfg *args);
// each closed row of `rows_out` over a match of the search opened
void reddo_skeleton_tree_fold_matched(const ReddoSkeletonTreeFoldCfg *args);
// The arrow of the row `at` turned. With `every` at 1, each row under it takes the same state
void reddo_skeleton_tree_fold_turned(const ReddoSkeletonTreeFoldCfg *args);
// The rows of the selection closed where `closing` is 1, and else opened, each with the rows under it. They are the row
// `at`, and with `among` at 1 each selected one. With `every` at 1, or with none of them, each row is one of them. An
// opening of each row leaves the skins as they are
void reddo_skeleton_tree_fold_chosen(const ReddoSkeletonTreeFoldCfg *args);
// each row over the row `at` opened, but for one that a filter takes out
void reddo_skeleton_tree_fold_revealed(const ReddoSkeletonTreeFoldCfg *args);
// The visibility dot of the row `at` turned. With `every` at 1, each row under it with a dot takes the same state. The
// row has a dot
void reddo_skeleton_tree_fold_dotted(const ReddoSkeletonTreeFoldCfg *args);
// each visibility dot turned on
void reddo_skeleton_tree_fold_undotted(const ReddoSkeletonTreeFoldCfg *args);
// the dot of each `slot` under Draw Order from the bits `hidden_read` of the hidden slots
void reddo_skeleton_tree_fold_drawn(const ReddoSkeletonTreeFoldCfg *args);

struct ReddoSkeletonTreeFoldCfg
{
    const ReddoSkeletonTreeRow *rows_read;
    ReddoSkeletonTreeRow *rows_out;
    unsigned int count;
    const unsigned int *places_read;
    const ReddoSkeletonFolds *folds;
    int stays;
    unsigned int bits;
    int matching;
    unsigned int *seen_out;
    const CellOwner *owner;
    const unsigned int *seen_read;
    unsigned int seen;
    unsigned int at;
    int every;
    int among;
    unsigned int closing;
    const unsigned long long *hidden_read;
    unsigned int from;
    unsigned int *nodes_out;
};

typedef struct
{
    ReddoSkeletonFolds (*taken)(const ReddoSkeletonTreeFoldCfg *args);
    void (*ended)(const ReddoSkeletonTreeFoldCfg *args);
    void (*put)(const ReddoSkeletonTreeFoldCfg *args);
    void (*filtered)(const ReddoSkeletonTreeFoldCfg *args);
    unsigned int (*listed)(const ReddoSkeletonTreeFoldCfg *args);
    unsigned int (*place)(const ReddoSkeletonTreeFoldCfg *args);
    unsigned int (*ranged)(const ReddoSkeletonTreeFoldCfg *args);
    void (*matched)(const ReddoSkeletonTreeFoldCfg *args);
    void (*turned)(const ReddoSkeletonTreeFoldCfg *args);
    void (*chosen)(const ReddoSkeletonTreeFoldCfg *args);
    void (*revealed)(const ReddoSkeletonTreeFoldCfg *args);
    void (*dotted)(const ReddoSkeletonTreeFoldCfg *args);
    void (*undotted)(const ReddoSkeletonTreeFoldCfg *args);
    void (*drawn)(const ReddoSkeletonTreeFoldCfg *args);
} ReddoSkeletonTreeFoldNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonTreeFoldNs, taken, ended, put, filtered, listed, place, ranged, matched, turned, chosen,
                   revealed, dotted, undotted, drawn);
EMBED_TABLE_STORAGE ReddoSkeletonTreeFoldNs reddo_skeleton_tree_fold EMBED_UNUSED = {
    .taken = reddo_skeleton_tree_fold_taken,
    .ended = reddo_skeleton_tree_fold_ended,
    .put = reddo_skeleton_tree_fold_put,
    .filtered = reddo_skeleton_tree_fold_filtered,
    .listed = reddo_skeleton_tree_fold_listed,
    .place = reddo_skeleton_tree_fold_place,
    .ranged = reddo_skeleton_tree_fold_ranged,
    .matched = reddo_skeleton_tree_fold_matched,
    .turned = reddo_skeleton_tree_fold_turned,
    .chosen = reddo_skeleton_tree_fold_chosen,
    .revealed = reddo_skeleton_tree_fold_revealed,
    .dotted = reddo_skeleton_tree_fold_dotted,
    .undotted = reddo_skeleton_tree_fold_undotted,
    .drawn = reddo_skeleton_tree_fold_drawn,
};

#endif

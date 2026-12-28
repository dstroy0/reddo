// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_row_set.h: the bones and the events whose rows the Dopesheet or the Graph shows, as Spine takes them from
// the selection. The calls hold no state (skeleton_row_set.c)
#ifndef REDDO_SKELETON_ROW_SET_H
#define REDDO_SKELETON_ROW_SET_H
#include "../../../includes/reddo/reddo2d/dopesheet_row.h"
#include "skeleton_tree_row.h"

typedef struct ReddoSkeletonRowSetCfg ReddoSkeletonRowSetCfg;

// the most records of a set. A selection of more of them shows each record
#define REDDO_SKELETON_ROW_SET (2u * REDDO2D_BONES)

// The records of a set in the order of their selection, each as the identity of its row in the tree. Thus an edit of
// the text that moves a record keeps it in the set. `drawn` is 1 where the draw order shows too. A set with no record
// and with `drawn` at 0 shows each record. `sprung` is 1 where a physics constraint of the selection shows the keys of
// the global values too.
//
// `ordered` is 1 where a drag of the rows put bones in order while the set has no record. The identities then give the
// order of the rows alone, and the set still counts as one with no record
typedef struct
{
    unsigned int count;
    unsigned int drawn;
    unsigned int sprung;
    unsigned int ordered;
    unsigned long long ids[REDDO_SKELETON_ROW_SET];
} ReddoSkeletonRowSet;

// The records of a set in one read of the text. `each` is 1 where each record shows. `places` has the place of each
// record in the table of names, sorted, and `ranks` the place of each bone in the order of the set
typedef struct
{
    unsigned int each;
    unsigned int drawn;
    unsigned int sprung;
    unsigned int count;
    unsigned int places[REDDO_SKELETON_ROW_SET];
    unsigned int ranks[REDDO2D_BONES];
} ReddoSkeletonRowPlaces;

// The set `set` made of the `nodes_count` nodes at `nodes_read` of the selection. A `slot`, an attachment and a
// constraint give their bone, and a `slot` and an attachment the draw order too. A node of another kind gives nothing.
// A record that the set has keeps its place, and a new one goes after the others. `drawn` puts the draw order in. A
// selection with no record leaves the order of an `ordered` set
void reddo_skeleton_row_set_chosen(const ReddoSkeletonRowSetCfg *args);
// the records of the set `set_read` in the read `skeleton_read` into `places_out`, without those that the text lost
void reddo_skeleton_row_set_placed(const ReddoSkeletonRowSetCfg *args);
// 1 where the records at `placed_read` have the row of the key `key_read`
int reddo_skeleton_row_set_shows(const ReddoSkeletonRowSetCfg *args);
// 1 where the sets `set_read` and `other_read` have the same records in the same order
int reddo_skeleton_row_set_same(const ReddoSkeletonRowSetCfg *args);
// The place where a drag puts the bone `from` of `nodes_count` bones, with the pointer on the row `row`. `starts_read`
// has the first row of each bone, and then the row after the last one. The pointer is then on the rows of the
// bone, and the next move of the pointer does not put the bone back
unsigned int reddo_skeleton_row_set_landed(const ReddoSkeletonRowSetCfg *args);
// The bone `from` of the `nodes_count` bones at `nodes_read`, the bones on show in their order, moved to the place `to`
// in the set `set`. A set with no record takes the order of the bones first
void reddo_skeleton_row_set_moved(const ReddoSkeletonRowSetCfg *args);

struct ReddoSkeletonRowSetCfg
{
    const Reddo2dSkeleton *skeleton_read;
    // the rows of the tree with the place of each in its table, and their count
    const ReddoSkeletonTreeRow *rows_read;
    const unsigned int *tree_places_read;
    unsigned int rows;
    const unsigned int *nodes_read;
    unsigned int nodes_count;
    unsigned int drawn;
    ReddoSkeletonRowSet *set;
    const ReddoSkeletonRowSet *set_read;
    const ReddoSkeletonRowSet *other_read;
    ReddoSkeletonRowPlaces *places_out;
    const ReddoSkeletonRowPlaces *placed_read;
    const Reddo2dKey *key_read;
    const unsigned int *starts_read;
    unsigned int row;
    unsigned int from;
    unsigned int to;
    const CellOwner *owner;
};

typedef struct
{
    void (*chosen)(const ReddoSkeletonRowSetCfg *args);
    void (*placed)(const ReddoSkeletonRowSetCfg *args);
    int (*shows)(const ReddoSkeletonRowSetCfg *args);
    int (*same)(const ReddoSkeletonRowSetCfg *args);
    unsigned int (*landed)(const ReddoSkeletonRowSetCfg *args);
    void (*moved)(const ReddoSkeletonRowSetCfg *args);
} ReddoSkeletonRowSetNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonRowSetNs, chosen, placed, shows, same, landed, moved);
EMBED_TABLE_STORAGE ReddoSkeletonRowSetNs reddo_skeleton_row_set EMBED_UNUSED = {
    .chosen = reddo_skeleton_row_set_chosen,
    .placed = reddo_skeleton_row_set_placed,
    .shows = reddo_skeleton_row_set_shows,
    .same = reddo_skeleton_row_set_same,
    .landed = reddo_skeleton_row_set_landed,
    .moved = reddo_skeleton_row_set_moved,
};

#endif

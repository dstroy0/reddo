// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_constraint_picks.h: the selected constraints by their places and their names. An edit of the text can move
// the places, and the names find the constraints again. The calls hold no state (skeleton_constraint_picks.c)
#ifndef REDDO_SKELETON_CONSTRAINT_PICKS_H
#define REDDO_SKELETON_CONSTRAINT_PICKS_H
#include "../../../includes/reddo/reddo2d/skeleton.h"
#include "skeleton_tree_row.h"

typedef struct ReddoSkeletonConstraintPicksCfg ReddoSkeletonConstraintPicksCfg;

// a bit for each selected constraint by its place, and the name of each one
typedef struct
{
    unsigned long long picks;
    char names[REDDO2D_CONSTRAINTS][REDDO2D_CHAIN_BYTES];
} ReddoSkeletonConstraintPicks;

// the constraint at the place `place` with the name `name` alone into `picks_out`, and none for a place past the table
void reddo_skeleton_constraint_picks_alone(const ReddoSkeletonConstraintPicksCfg *args);
// The constraints of `picks_read` at their places in `skeleton_read`, into `picks_out`, which is another record. A name
// that the skeleton does not have goes
void reddo_skeleton_constraint_picks_followed(const ReddoSkeletonConstraintPicksCfg *args);
// The rows `rows_out` of the constraints `picks_read` lit as a selection. `places_read` has the place of each row in
// its table
void reddo_skeleton_constraint_picks_lit(const ReddoSkeletonConstraintPicksCfg *args);

struct ReddoSkeletonConstraintPicksCfg
{
    const Reddo2dSkeleton *skeleton_read;
    const ReddoSkeletonConstraintPicks *picks_read;
    ReddoSkeletonConstraintPicks *picks_out;
    unsigned int place;
    const char *name;
    ReddoSkeletonTreeRow *rows_out;
    unsigned int count;
    const unsigned int *places_read;
};

typedef struct
{
    void (*alone)(const ReddoSkeletonConstraintPicksCfg *args);
    void (*followed)(const ReddoSkeletonConstraintPicksCfg *args);
    void (*lit)(const ReddoSkeletonConstraintPicksCfg *args);
} ReddoSkeletonConstraintPicksNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonConstraintPicksNs, alone, followed, lit);
EMBED_TABLE_STORAGE ReddoSkeletonConstraintPicksNs reddo_skeleton_constraint_picks EMBED_UNUSED = {
    .alone = reddo_skeleton_constraint_picks_alone,
    .followed = reddo_skeleton_constraint_picks_followed,
    .lit = reddo_skeleton_constraint_picks_lit,
};

#endif

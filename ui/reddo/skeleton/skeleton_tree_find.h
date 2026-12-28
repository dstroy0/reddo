// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_tree_find.h: the finds in the rows of the tree of the skeleton editor. Each call reads the rows that its
// caller gives and holds no state (skeleton_tree_find.c)
#ifndef REDDO_SKELETON_TREE_FIND_H
#define REDDO_SKELETON_TREE_FIND_H
#include "../../../includes/reddo/reddo2d/skeleton.h"
#include "skeleton_tree_row.h"

typedef struct ReddoSkeletonTreeFindCfg ReddoSkeletonTreeFindCfg;

// The bit of a kind of row REDDO2D_TREE_*, the bits of all of them, and those of the rows with a record
#define REDDO_SKELETON_TREE_KIND(kind_) (1u << (kind_))
#define REDDO_SKELETON_TREE_KINDS_ALL ((1u << REDDO2D_TREE_KINDS) - 1u)
#define REDDO_SKELETON_TREE_KINDS_RECORDS                                                                              \
    (REDDO_SKELETON_TREE_KINDS_ALL &                                                                                   \
     ~(REDDO_SKELETON_TREE_KIND(REDDO2D_TREE_GROUP) | REDDO_SKELETON_TREE_KIND(REDDO2D_TREE_FOLDER)))

// Each call reads the `count` rows at `rows_read`, with the place of each in its table at `places_read`. A find of a
// row gives `count` where no row fits
//
// the first row of the kinds `kinds` whose statement is at the line `line` from 1
unsigned int reddo_skeleton_tree_find_lined(const ReddoSkeletonTreeFindCfg *args);
// The row of the kind `kind` at the place `place`. A constraint has rows under the skins too, and the one under
// Constraints comes first and is the answer
unsigned int reddo_skeleton_tree_find_placed(const ReddoSkeletonTreeFindCfg *args);
// the first row of the kind `kind`, an event, a constraint or a skin, whose record in `skeleton_read` has the name
// `name`
unsigned int reddo_skeleton_tree_find_named(const ReddoSkeletonTreeFindCfg *args);
// the first row with the identity `id`, which is not 0
unsigned int reddo_skeleton_tree_find_identified(const ReddoSkeletonTreeFindCfg *args);
// The first animation whose row shows the name `name`, with its place among the animations of the file into
// `ordinal_out`
unsigned int reddo_skeleton_tree_find_animation(const ReddoSkeletonTreeFindCfg *args);
// the first row of the folder `name`, a path with no last slash, of the records of the kind `kind`
unsigned int reddo_skeleton_tree_find_foldered(const ReddoSkeletonTreeFindCfg *args);
// the node of the row `at`, REDDO2D_NONE for a row that is no node
unsigned int reddo_skeleton_tree_find_node(const ReddoSkeletonTreeFindCfg *args);
// the first row of the node `node`
unsigned int reddo_skeleton_tree_find_noded(const ReddoSkeletonTreeFindCfg *args);
// the place of the skin that the row `at` stands under, REDDO2D_NONE for none
unsigned int reddo_skeleton_tree_find_skin(const ReddoSkeletonTreeFindCfg *args);
// the place of the `slot` that the attachment of the row `at` stands under, REDDO2D_NONE for none
unsigned int reddo_skeleton_tree_find_slot(const ReddoSkeletonTreeFindCfg *args);
// a bit into the `words` words at `bits_out` for the place of each row of the kind `kind` with its visibility dot off
void reddo_skeleton_tree_find_undotted(const ReddoSkeletonTreeFindCfg *args);

// The bits of the slots of the `count` nodes at `nodes_read` into `bits_out`, `words` words. An attachment gives its
// `slot`, from `places_read` for each attachment. The answer is the `slot` of the first of them under `slots`,
// REDDO2D_NONE for none
unsigned int reddo_skeleton_tree_find_slotted(const ReddoSkeletonTreeFindCfg *args);

// The nodes of the records in the folder of the row `at` into `nodes_out`, with their count as the answer. A bone gives
// the bones under it. Without `every`, the folders inside it give none, and nor do the child bones of a child bone. The
// row of the first of them goes into `first_out`, `count` for none. `nodes_out` has room for a node more than the rows
unsigned int reddo_skeleton_tree_find_gathered(const ReddoSkeletonTreeFindCfg *args);
// The rows under the parent of the row `at`. The answer is the first of them, and the row after the last goes into
// `first_out`. The rows at the depth of the row `at` are its siblings
unsigned int reddo_skeleton_tree_find_beside(const ReddoSkeletonTreeFindCfg *args);

struct ReddoSkeletonTreeFindCfg
{
    const ReddoSkeletonTreeRow *rows_read;
    const unsigned int *places_read;
    unsigned int count;
    unsigned int kinds;
    unsigned long long line;
    unsigned int kind;
    unsigned int place;
    const Reddo2dSkeleton *skeleton_read;
    const char *name;
    unsigned long long id;
    unsigned int at;
    unsigned int node;
    unsigned int *ordinal_out;
    unsigned long long *bits_out;
    unsigned int words;
    const unsigned int *nodes_read;
    unsigned int slots;
    int every;
    unsigned int *nodes_out;
    unsigned int *first_out;
};

typedef struct
{
    unsigned int (*lined)(const ReddoSkeletonTreeFindCfg *args);
    unsigned int (*placed)(const ReddoSkeletonTreeFindCfg *args);
    unsigned int (*named)(const ReddoSkeletonTreeFindCfg *args);
    unsigned int (*identified)(const ReddoSkeletonTreeFindCfg *args);
    unsigned int (*animation)(const ReddoSkeletonTreeFindCfg *args);
    unsigned int (*foldered)(const ReddoSkeletonTreeFindCfg *args);
    unsigned int (*node)(const ReddoSkeletonTreeFindCfg *args);
    unsigned int (*noded)(const ReddoSkeletonTreeFindCfg *args);
    unsigned int (*skin)(const ReddoSkeletonTreeFindCfg *args);
    unsigned int (*slot)(const ReddoSkeletonTreeFindCfg *args);
    void (*undotted)(const ReddoSkeletonTreeFindCfg *args);
    unsigned int (*slotted)(const ReddoSkeletonTreeFindCfg *args);
    unsigned int (*gathered)(const ReddoSkeletonTreeFindCfg *args);
    unsigned int (*beside)(const ReddoSkeletonTreeFindCfg *args);
} ReddoSkeletonTreeFindNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonTreeFindNs, lined, placed, named, identified, animation, foldered, node, noded, skin,
                   slot, undotted, slotted, gathered, beside);
EMBED_TABLE_STORAGE ReddoSkeletonTreeFindNs reddo_skeleton_tree_find EMBED_UNUSED = {
    .lined = reddo_skeleton_tree_find_lined,
    .placed = reddo_skeleton_tree_find_placed,
    .named = reddo_skeleton_tree_find_named,
    .identified = reddo_skeleton_tree_find_identified,
    .animation = reddo_skeleton_tree_find_animation,
    .foldered = reddo_skeleton_tree_find_foldered,
    .node = reddo_skeleton_tree_find_node,
    .noded = reddo_skeleton_tree_find_noded,
    .skin = reddo_skeleton_tree_find_skin,
    .slot = reddo_skeleton_tree_find_slot,
    .undotted = reddo_skeleton_tree_find_undotted,
    .slotted = reddo_skeleton_tree_find_slotted,
    .gathered = reddo_skeleton_tree_find_gathered,
    .beside = reddo_skeleton_tree_find_beside,
};

#endif

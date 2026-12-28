// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_key_type.h: the type of a key, which gives the key its color in the Dopesheet and the Graph, as in Spine.
// The calls hold no state (skeleton_key_type.c)
#ifndef REDDO_SKELETON_KEY_TYPE_H
#define REDDO_SKELETON_KEY_TYPE_H
#include "skeleton_sheet_row.h"

typedef struct ReddoSkeletonKeyTypeCfg ReddoSkeletonKeyTypeCfg;

// The types of the keys. The X and the Y of a bone transform have the type of both. REDDO_SKELETON_KEY_MIXED is the
// type of keys of several types at one place of a row
#define REDDO_SKELETON_KEY_ROTATE 0u
#define REDDO_SKELETON_KEY_TRANSLATE 1u
#define REDDO_SKELETON_KEY_SCALE 2u
#define REDDO_SKELETON_KEY_SHEAR 3u
#define REDDO_SKELETON_KEY_INHERIT 4u
#define REDDO_SKELETON_KEY_ATTACH 5u
#define REDDO_SKELETON_KEY_SEQUENCE 6u
#define REDDO_SKELETON_KEY_DEFORM 7u
#define REDDO_SKELETON_KEY_RGBA 8u
#define REDDO_SKELETON_KEY_RGB 9u
#define REDDO_SKELETON_KEY_ALPHA 10u
#define REDDO_SKELETON_KEY_EVENT 11u
#define REDDO_SKELETON_KEY_DRAWORDER 12u
#define REDDO_SKELETON_KEY_IK 13u
#define REDDO_SKELETON_KEY_TRANSFORM 14u
#define REDDO_SKELETON_KEY_PATH 15u
#define REDDO_SKELETON_KEY_PHYSICS 16u
#define REDDO_SKELETON_KEY_SLIDER 17u
#define REDDO_SKELETON_KEY_MIXED 18u
#define REDDO_SKELETON_KEY_TYPES 19u

// The type of a key of the timeline `timeline` of `target`, a place of the table of names of `skeleton_read`. A mix key
// has the type of its constraint. REDDO_SKELETON_KEY_MIXED for a timeline past the last one
unsigned int reddo_skeleton_key_type_of(const ReddoSkeletonKeyTypeCfg *args);
// The type of the keys of a row of the kind `kind`, one of REDDO2D_DOPESHEET_*. A row of a timeline has the type of its
// keys, and so do the rows of an event and of the draw order. REDDO_SKELETON_KEY_MIXED for the overview and for a bone
unsigned int reddo_skeleton_key_type_row(const ReddoSkeletonKeyTypeCfg *args);
// The type of each of the `keys` keys at `keys_out` that shares its place with a key of another type put as
// REDDO_SKELETON_KEY_MIXED. This is for the overview and the records among the `rows` rows at `rows_read`. A row of a
// timeline keeps its type. With no cell from `owner`, each key keeps its type
void reddo_skeleton_key_type_mixed(const ReddoSkeletonKeyTypeCfg *args);

struct ReddoSkeletonKeyTypeCfg
{
    const Reddo2dSkeleton *skeleton_read;
    unsigned int kind;
    unsigned int timeline;
    unsigned int target;
    const ReddoSkeletonSheetRow *rows_read;
    unsigned int rows;
    ReddoSkeletonSheetKey *keys_out;
    unsigned int keys;
    const CellOwner *owner;
};

typedef struct
{
    unsigned int (*of)(const ReddoSkeletonKeyTypeCfg *args);
    unsigned int (*row)(const ReddoSkeletonKeyTypeCfg *args);
    void (*mixed)(const ReddoSkeletonKeyTypeCfg *args);
} ReddoSkeletonKeyTypeNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonKeyTypeNs, of, row, mixed);
EMBED_TABLE_STORAGE ReddoSkeletonKeyTypeNs reddo_skeleton_key_type EMBED_UNUSED = {
    .of = reddo_skeleton_key_type_of,
    .row = reddo_skeleton_key_type_row,
    .mixed = reddo_skeleton_key_type_mixed,
};

#endif

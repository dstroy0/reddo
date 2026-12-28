// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_field.h: the fields of the skeleton editor that take a typed text. The calls say what a field belongs to,
// which characters it takes, and what a key does to its text. They hold no state (skeleton_field.c)
#ifndef REDDO_SKELETON_FIELD_H
#define REDDO_SKELETON_FIELD_H
#include "base/callback_cfg/callback_cfg.h"

// What a field belongs to: the bar of the Dopesheet, a transform tool, and Length of a bone. Then come the digits of a
// color, the count of Split, the name of Rename, the search of the tree, and Find and replace. Slot Color, an event, a
// constraint, the Export pane and a slider of a floating pane follow. Last is the grid of a transform constraint
#define REDDO_SKELETON_FIELD_OF_BAR 0u
#define REDDO_SKELETON_FIELD_OF_VALUE 1u
#define REDDO_SKELETON_FIELD_OF_LENGTH 2u
#define REDDO_SKELETON_FIELD_OF_COLOR 3u
#define REDDO_SKELETON_FIELD_OF_SPLIT 4u
#define REDDO_SKELETON_FIELD_OF_RENAME 5u
#define REDDO_SKELETON_FIELD_OF_SEARCH 6u
#define REDDO_SKELETON_FIELD_OF_REPLACE 7u
#define REDDO_SKELETON_FIELD_OF_TINT 8u
#define REDDO_SKELETON_FIELD_OF_EVENT 9u
#define REDDO_SKELETON_FIELD_OF_CONSTRAINT 10u
#define REDDO_SKELETON_FIELD_OF_EXPORT 11u
#define REDDO_SKELETON_FIELD_OF_SLIDER 12u
#define REDDO_SKELETON_FIELD_OF_GRID 13u

typedef struct ReddoSkeletonFieldCfg ReddoSkeletonFieldCfg;

// what a field belongs to, one of REDDO_SKELETON_FIELD_OF_*, and its place among the fields of that owner
typedef struct
{
    unsigned int owner;
    unsigned int at;
} ReddoSkeletonFieldOwner;

// A step of a field by a key: 1 up, -1 down, and 0 for a key that is no step. `fine` is 1 while Shift is down
typedef struct
{
    float steps;
    int fine;
} ReddoSkeletonFieldStep;

// what the field `field` belongs to
ReddoSkeletonFieldOwner reddo_skeleton_field_owner(const ReddoSkeletonFieldCfg *args);
// 1 where the field takes words, as a name or a path. `paths` is 1 while the row of the field is the path of a folder
// or of an image
int reddo_skeleton_field_worded(const ReddoSkeletonFieldCfg *args);
// 1 where the field takes a step by a key. The digits of a color and a text have none, and nor has the bar
int reddo_skeleton_field_steps(const ReddoSkeletonFieldCfg *args);
// The `length` bytes at `text` put after the `kept` bytes of the text `text_out` of the field. A color has `digits`
// digits. The answer is the new length. A text with a byte that the field does not take, or with no room, changes
// nothing and gives REDDO2D_NONE
unsigned int reddo_skeleton_field_put(const ReddoSkeletonFieldCfg *args);
// the length of the `kept` bytes at `text` with no last character, or with no last word where `words` is 1
unsigned int reddo_skeleton_field_erased(const ReddoSkeletonFieldCfg *args);
// the step of the key `text`
ReddoSkeletonFieldStep reddo_skeleton_field_stepped(const ReddoSkeletonFieldCfg *args);

struct ReddoSkeletonFieldCfg
{
    unsigned int field;
    int paths;
    const char *text;
    unsigned long long length;
    unsigned int kept;
    unsigned int digits;
    int words;
    char *text_out;
};

typedef struct
{
    ReddoSkeletonFieldOwner (*owner)(const ReddoSkeletonFieldCfg *args);
    int (*worded)(const ReddoSkeletonFieldCfg *args);
    int (*steps)(const ReddoSkeletonFieldCfg *args);
    unsigned int (*put)(const ReddoSkeletonFieldCfg *args);
    unsigned int (*erased)(const ReddoSkeletonFieldCfg *args);
    ReddoSkeletonFieldStep (*stepped)(const ReddoSkeletonFieldCfg *args);
} ReddoSkeletonFieldRuleNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonFieldRuleNs, owner, worded, steps, put, erased, stepped);
EMBED_TABLE_STORAGE ReddoSkeletonFieldRuleNs reddo_skeleton_field_rule EMBED_UNUSED = {
    .owner = reddo_skeleton_field_owner,
    .worded = reddo_skeleton_field_worded,
    .steps = reddo_skeleton_field_steps,
    .put = reddo_skeleton_field_put,
    .erased = reddo_skeleton_field_erased,
    .stepped = reddo_skeleton_field_stepped,
};

#endif

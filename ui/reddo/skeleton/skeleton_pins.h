// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_pins.h: the pinned skins of the Skins view of Spine, the top pin first. Each call changes the pins that its
// caller gives and holds no state (skeleton_pins.c)
#ifndef REDDO_SKELETON_PINS_H
#define REDDO_SKELETON_PINS_H
#include "../../../includes/reddo/reddo2d/skeleton.h"
#include "base/callback_cfg/callback_cfg.h"
#include "skeleton_tree_row.h"

typedef struct ReddoSkeletonPinsCfg ReddoSkeletonPinsCfg;

// The pins, the top one first: their count, the place of each skin in its table, and its name. A read of the text can
// move a skin in its table, and the name finds it again
typedef struct
{
    unsigned int count;
    unsigned int places[REDDO2D_SKINS];
    char names[REDDO2D_SKINS][REDDO2D_CHAIN_BYTES];
} ReddoSkeletonPins;

// 1 where the row `row` is a skin with a dot, which each skin but `default` has
int reddo_skeleton_pins_dotted(const ReddoSkeletonTreeRow *row);
// The place in `skeleton_read` of the skin with the name `name`, whose place was `place` at the last read. A skin with
// a new name keeps its place where the count of the skins is still `known`, and `name` takes the new name. The answer
// is REDDO2D_NONE, with an empty name, where the skin is not there
unsigned int reddo_skeleton_pins_skin(const ReddoSkeletonPinsCfg *args);
// Each pin of `pins` found again in `skeleton_read`, where `known` is the count of the skins at the last read. A pin
// whose skin is not there goes. 1 where each pin stays as it was
int reddo_skeleton_pins_followed(const ReddoSkeletonPinsCfg *args);
// the pin of the skin at the place `place`, or the count of the pins for none
unsigned int reddo_skeleton_pins_at(const ReddoSkeletonPinsCfg *args);
// the pin `from` moved to the place `to`, and each pin between them one place the other way
void reddo_skeleton_pins_moved(const ReddoSkeletonPinsCfg *args);
// The pin of the skin at the row `row` of the tree turned. A new pin goes on top. A folder of skins puts a pin on each
// skin in it, in the order of the tree. Where each of them has one, it takes them off
void reddo_skeleton_pins_turned(const ReddoSkeletonPinsCfg *args);

struct ReddoSkeletonPinsCfg
{
    ReddoSkeletonPins *pins;
    const ReddoSkeletonPins *pins_read;
    const Reddo2dSkeleton *skeleton_read;
    unsigned int known;
    char *name;
    unsigned int place;
    unsigned int from;
    unsigned int to;
    // the rows of the tree with the place of each in its table, and their count
    const ReddoSkeletonTreeRow *rows_read;
    const unsigned int *places_read;
    unsigned int rows;
    unsigned int row;
};

typedef struct
{
    int (*dotted)(const ReddoSkeletonTreeRow *row);
    unsigned int (*skin)(const ReddoSkeletonPinsCfg *args);
    int (*followed)(const ReddoSkeletonPinsCfg *args);
    unsigned int (*at)(const ReddoSkeletonPinsCfg *args);
    void (*moved)(const ReddoSkeletonPinsCfg *args);
    void (*turned)(const ReddoSkeletonPinsCfg *args);
} ReddoSkeletonPinsNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonPinsNs, dotted, skin, followed, at, moved, turned);
EMBED_TABLE_STORAGE ReddoSkeletonPinsNs reddo_skeleton_pins EMBED_UNUSED = {
    .dotted = reddo_skeleton_pins_dotted,
    .skin = reddo_skeleton_pins_skin,
    .followed = reddo_skeleton_pins_followed,
    .at = reddo_skeleton_pins_at,
    .moved = reddo_skeleton_pins_moved,
    .turned = reddo_skeleton_pins_turned,
};

#endif

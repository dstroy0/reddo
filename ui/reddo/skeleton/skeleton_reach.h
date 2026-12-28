// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_reach.h: the bone and the tip of a bone that a place in the viewport reaches. The calls hold no state
// (skeleton_reach.c)
#ifndef REDDO_SKELETON_REACH_H
#define REDDO_SKELETON_REACH_H
#include "../../../includes/reddo/reddo2d/bake.h"
#include "base/callback_cfg/callback_cfg.h"
#include "skeleton_bone_fact.h"

typedef struct ReddoSkeletonReachCfg ReddoSkeletonReachCfg;

// The bone of `bones_read` nearest the place `x`, `y` and no farther than `grip`, REDDO2D_NONE for none. A bone counts
// where it has a bit in `viewed_read`, and where its fact of `facts_read` lets a press select it
unsigned int reddo_skeleton_reach_bone(const ReddoSkeletonReachCfg *args);
// The bone whose tip is nearest the place and no farther than `grip`, REDDO2D_NONE for none. A bone counts where it has
// a bit in `viewed_read`, and a bit in `picks_read` or its statement at the line `line`. `picks_read` is EMBED_NULL for
// no picks. A bone shorter than the grip gives way to the tool
unsigned int reddo_skeleton_reach_tip(const ReddoSkeletonReachCfg *args);

struct ReddoSkeletonReachCfg
{
    const Reddo2dBakeBone *bones_read;
    unsigned int count;
    const unsigned long long *viewed_read;
    const ReddoSkeletonBoneFact *facts_read;
    unsigned int facts;
    const unsigned long long *picks_read;
    const unsigned int *lines_read;
    unsigned long long line;
    float x;
    float y;
    float grip;
};

typedef struct
{
    unsigned int (*bone)(const ReddoSkeletonReachCfg *args);
    unsigned int (*tip)(const ReddoSkeletonReachCfg *args);
} ReddoSkeletonReachNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonReachNs, bone, tip);
EMBED_TABLE_STORAGE ReddoSkeletonReachNs reddo_skeleton_reach EMBED_UNUSED = {
    .bone = reddo_skeleton_reach_bone,
    .tip = reddo_skeleton_reach_tip,
};

#endif

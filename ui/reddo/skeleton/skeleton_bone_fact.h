// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_bone_fact.h: what the text says of each bone, for the properties of a bone and for its draw. The read holds
// no state (skeleton_bone_fact.c)
#ifndef REDDO_SKELETON_BONE_FACT_H
#define REDDO_SKELETON_BONE_FACT_H
#include "../../../includes/reddo/reddo2d/skeleton.h"
#include "base/callback_cfg/callback_cfg.h"

typedef struct ReddoSkeletonBoneFactCfg ReddoSkeletonBoneFactCfg;

// The properties of a bone as the text gives them. `bound` is 1 for a bone of an IK constraint
typedef struct
{
    unsigned int inherit;
    int bound;
    int named;
    int selects;
    int rooted;
    float length;
} ReddoSkeletonBoneFact;

// The color 0xRRGGBBAA of a bone, and 1 where a constraint moves it. Then come the scale of its icon, the turn of the
// icon in degrees, and the icon, empty for the shape of a bone
typedef struct
{
    unsigned int color;
    unsigned int constrained;
    float size;
    float turn;
    char icon[REDDO2D_CHAIN_BYTES];
} ReddoSkeletonBoneLook;

// the properties of each bone of `skeleton_read` into `facts_out`, and what its draw takes into `looks_out`
void reddo_skeleton_bone_fact_read(const ReddoSkeletonBoneFactCfg *args);

struct ReddoSkeletonBoneFactCfg
{
    const Reddo2dSkeleton *skeleton_read;
    ReddoSkeletonBoneFact *facts_out;
    ReddoSkeletonBoneLook *looks_out;
};

typedef struct
{
    void (*read)(const ReddoSkeletonBoneFactCfg *args);
} ReddoSkeletonBoneFactNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonBoneFactNs, read);
EMBED_TABLE_STORAGE ReddoSkeletonBoneFactNs reddo_skeleton_bone_fact EMBED_UNUSED = {
    .read = reddo_skeleton_bone_fact_read,
};

#endif

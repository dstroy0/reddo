// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_split.h: the number of bones that the pane of Split shows and takes. The pane is the record that the caller
// gives, and the calls hold no state (skeleton_split.c)
#ifndef REDDO_SKELETON_SPLIT_H
#define REDDO_SKELETON_SPLIT_H
#include "../../../includes/reddo/reddo2d/pose.h"
#include "base/callback_cfg/callback_cfg.h"
#include "skeleton_bone_fact.h"

// the number of bones of the first split, and the least number of a split
#define REDDO_SKELETON_SPLIT_FIRST 4u
#define REDDO_SKELETON_SPLIT_LEAST 2u

typedef struct ReddoSkeletonSplitCfg ReddoSkeletonSplitCfg;

// The pane of Split: whether it is open, the number of bones, the options, and the most bones that fit. Then come the
// bones that it opened for, and whether a press holds its slider
typedef struct
{
    int open;
    unsigned int count;
    unsigned int options;
    unsigned int most;
    unsigned long long picks[REDDO2D_POSE_BONE_WORDS];
    int held;
} ReddoSkeletonSplitPane;

// A bit for the bone `lead` and for each bone with a bit in `picks_read`, into `picks_out`. `picks_read` is EMBED_NULL
// for no picks, and `lead` is REDDO2D_NONE for no bone. 1 where one of them has a length that a split can use
int reddo_skeleton_split_picked(const ReddoSkeletonSplitCfg *args);
// the number of bones on show: that of the pane, or the most that fit
unsigned int reddo_skeleton_split_count(const ReddoSkeletonSplitCfg *args);
// the place of the number on show along the slider, from 0 to 1
float reddo_skeleton_split_share(const ReddoSkeletonSplitCfg *args);
// the number at the place `share` of the slider
unsigned int reddo_skeleton_split_at(const ReddoSkeletonSplitCfg *args);
// the number `asked` inside the least and the most of a split
unsigned int reddo_skeleton_split_kept(const ReddoSkeletonSplitCfg *args);
// the number one step on, or one step back where `up` is 0
unsigned int reddo_skeleton_split_stepped(const ReddoSkeletonSplitCfg *args);

struct ReddoSkeletonSplitCfg
{
    const ReddoSkeletonSplitPane *pane;
    const ReddoSkeletonBoneFact *facts_read;
    unsigned int facts;
    unsigned int lead;
    const unsigned long long *picks_read;
    unsigned long long *picks_out;
    float share;
    unsigned long long asked;
    int up;
};

typedef struct
{
    int (*picked)(const ReddoSkeletonSplitCfg *args);
    unsigned int (*count)(const ReddoSkeletonSplitCfg *args);
    float (*share)(const ReddoSkeletonSplitCfg *args);
    unsigned int (*at)(const ReddoSkeletonSplitCfg *args);
    unsigned int (*kept)(const ReddoSkeletonSplitCfg *args);
    unsigned int (*stepped)(const ReddoSkeletonSplitCfg *args);
} ReddoSkeletonSplitNumberNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonSplitNumberNs, picked, count, share, at, kept, stepped);
EMBED_TABLE_STORAGE ReddoSkeletonSplitNumberNs reddo_skeleton_split_number EMBED_UNUSED = {
    .picked = reddo_skeleton_split_picked,
    .count = reddo_skeleton_split_count,
    .share = reddo_skeleton_split_share,
    .at = reddo_skeleton_split_at,
    .kept = reddo_skeleton_split_kept,
    .stepped = reddo_skeleton_split_stepped,
};

#endif

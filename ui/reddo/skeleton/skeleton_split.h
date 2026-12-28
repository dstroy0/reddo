// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_split.h: the number of bones and the percentage that the pane of Split shows and takes. The pane is the
// record that the caller gives, and the calls hold no state (skeleton_split.c)
#ifndef REDDO_SKELETON_SPLIT_H
#define REDDO_SKELETON_SPLIT_H
#include "../../../includes/reddo/reddo2d/edit.h"
#include "../../../includes/reddo/reddo2d/pose.h"
#include "base/callback_cfg/callback_cfg.h"
#include "skeleton_bone_fact.h"

// the number of bones of the first split, and the least number of a split
#define REDDO_SKELETON_SPLIT_FIRST 4u
#define REDDO_SKELETON_SPLIT_LEAST 2u
// the numbers of the pane, each with a field and a slider: the number of bones and the percentage
#define REDDO_SKELETON_SPLIT_COUNT 0u
#define REDDO_SKELETON_SPLIT_PERCENT 1u
#define REDDO_SKELETON_SPLIT_NUMBERS 2u

typedef struct ReddoSkeletonSplitCfg ReddoSkeletonSplitCfg;

// The pane of Split: whether it is open, its numbers, the options, and the most bones that fit. Then come the bones
// that it opened for, and a bit for the number whose slider a press holds
typedef struct
{
    int open;
    unsigned int number[REDDO_SKELETON_SPLIT_NUMBERS];
    unsigned int options;
    unsigned int most;
    unsigned long long picks[REDDO2D_POSE_BONE_WORDS];
    unsigned int held;
} ReddoSkeletonSplitPane;

// A bit for the bone `lead` and for each bone with a bit in `picks_read`, into `picks_out`. `picks_read` is EMBED_NULL
// for no picks, and `lead` is REDDO2D_NONE for no bone. 1 where one of them has a length that a split can use
int reddo_skeleton_split_picked(const ReddoSkeletonSplitCfg *args);
// the number `field` on show: that of the pane, or the most that it can be
unsigned int reddo_skeleton_split_shown(const ReddoSkeletonSplitCfg *args);
// the place of the number on show along the slider, from 0 to 1
float reddo_skeleton_split_share(const ReddoSkeletonSplitCfg *args);
// the number at the place `share` of the slider
unsigned int reddo_skeleton_split_at(const ReddoSkeletonSplitCfg *args);
// the number `asked` inside the least and the most of the number `field`
unsigned int reddo_skeleton_split_kept(const ReddoSkeletonSplitCfg *args);
// the number one step on, or one step back where `up` is 0
unsigned int reddo_skeleton_split_stepped(const ReddoSkeletonSplitCfg *args);

struct ReddoSkeletonSplitCfg
{
    const ReddoSkeletonSplitPane *pane;
    unsigned int field;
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
    unsigned int (*shown)(const ReddoSkeletonSplitCfg *args);
    float (*share)(const ReddoSkeletonSplitCfg *args);
    unsigned int (*at)(const ReddoSkeletonSplitCfg *args);
    unsigned int (*kept)(const ReddoSkeletonSplitCfg *args);
    unsigned int (*stepped)(const ReddoSkeletonSplitCfg *args);
} ReddoSkeletonSplitNumberNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonSplitNumberNs, picked, shown, share, at, kept, stepped);
EMBED_TABLE_STORAGE ReddoSkeletonSplitNumberNs reddo_skeleton_split_number EMBED_UNUSED = {
    .picked = reddo_skeleton_split_picked,
    .shown = reddo_skeleton_split_shown,
    .share = reddo_skeleton_split_share,
    .at = reddo_skeleton_split_at,
    .kept = reddo_skeleton_split_kept,
    .stepped = reddo_skeleton_split_stepped,
};

#endif

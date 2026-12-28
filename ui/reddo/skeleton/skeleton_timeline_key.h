// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_timeline_key.h: the keys of one timeline of an animation, sorted by their record and their frame. A search
// gives the key that a record has at a frame. The calls hold no state (skeleton_timeline_key.c)
#ifndef REDDO_SKELETON_TIMELINE_KEY_H
#define REDDO_SKELETON_TIMELINE_KEY_H
#include "../../../includes/reddo/reddo2d/skeleton.h"
#include "base/callback_cfg/callback_cfg.h"
#include "platform/platform_pool.h"

// a key: the place of its record in the table, its frame, its place in the order of the text, and its value
typedef struct
{
    unsigned int target;
    unsigned int frame;
    unsigned int place;
    unsigned int value;
} ReddoSkeletonTimelineKey;

typedef struct ReddoSkeletonTimelineKeyCfg ReddoSkeletonTimelineKeyCfg;

// The `count` keys at `keys` sorted by their record, then their frame, then their place, with the room of the sort from
// `owner`. The answer is their count, 0 where the pool has no room
unsigned int reddo_skeleton_timeline_key_sorted(const ReddoSkeletonTimelineKeyCfg *args);
// The keys of the timeline `timeline` in the animation `animation` of `skeleton_read` into the `count` keys at `keys`,
// sorted. The value of a key of `inherit` is its code, and that of another key is 0. The answer is their count
unsigned int reddo_skeleton_timeline_key_read(const ReddoSkeletonTimelineKeyCfg *args);
// the last one of the `count` sorted keys at `keys_read` of the record `target` up to `frame`, or EMBED_NULL
const ReddoSkeletonTimelineKey *reddo_skeleton_timeline_key_last(const ReddoSkeletonTimelineKeyCfg *args);
// 1 where the record `target` has a key at `frame`, or in the `parts` parts from it
int reddo_skeleton_timeline_key_held(const ReddoSkeletonTimelineKeyCfg *args);

struct ReddoSkeletonTimelineKeyCfg
{
    ReddoSkeletonTimelineKey *keys;
    const ReddoSkeletonTimelineKey *keys_read;
    unsigned int count;
    const CellOwner *owner;
    unsigned int target;
    unsigned int frame;
    unsigned int parts;
    const Reddo2dSkeleton *skeleton_read;
    unsigned int animation;
    unsigned int timeline;
};

typedef struct
{
    unsigned int (*sorted)(const ReddoSkeletonTimelineKeyCfg *args);
    unsigned int (*read)(const ReddoSkeletonTimelineKeyCfg *args);
    const ReddoSkeletonTimelineKey *(*last)(const ReddoSkeletonTimelineKeyCfg *args);
    int (*held)(const ReddoSkeletonTimelineKeyCfg *args);
} ReddoSkeletonTimelineKeyNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonTimelineKeyNs, sorted, read, last, held);
EMBED_TABLE_STORAGE ReddoSkeletonTimelineKeyNs reddo_skeleton_timeline_key EMBED_UNUSED = {
    .sorted = reddo_skeleton_timeline_key_sorted,
    .read = reddo_skeleton_timeline_key_read,
    .last = reddo_skeleton_timeline_key_last,
    .held = reddo_skeleton_timeline_key_held,
};

#endif

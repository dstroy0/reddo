// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_favor_keys.h: the keys of the Favor slider of the Graph, and the values that the slider gives them. The
// calls hold no state (skeleton_favor_keys.c)
#ifndef REDDO_SKELETON_FAVOR_KEYS_H
#define REDDO_SKELETON_FAVOR_KEYS_H
#include "base/callback_cfg/callback_cfg.h"
#include "platform/platform_pool.h"
#include "skeleton_curves.h"
#include "skeleton_graph_store.h"
#include "skeleton_take.h"

// The modes of the Favor slider of the Graph, as Spine names them. They are Favor, Blend, Shift, Linear, Average
// (curve), Average (frame), Average (all), Default, Setup and Store. Last, their count
#define REDDO_SKELETON_FAVOR_FAVOR 0u
#define REDDO_SKELETON_FAVOR_BLEND 1u
#define REDDO_SKELETON_FAVOR_SHIFT 2u
#define REDDO_SKELETON_FAVOR_LINEAR 3u
#define REDDO_SKELETON_FAVOR_AVERAGE_CURVE 4u
#define REDDO_SKELETON_FAVOR_AVERAGE_FRAME 5u
#define REDDO_SKELETON_FAVOR_AVERAGE_ALL 6u
#define REDDO_SKELETON_FAVOR_DEFAULT 7u
#define REDDO_SKELETON_FAVOR_SETUP 8u
#define REDDO_SKELETON_FAVOR_STORE 9u
#define REDDO_SKELETON_FAVOR_MODES 10u
// A key of the slider: the line of its statement from 1, and its curve. Then its value in the take at the press. Last
// come its frame, its value at the middle of the slider, and its values at the left end and at the right end
typedef struct
{
    unsigned int line;
    unsigned int value;
    ReddoSkeletonTakeValue held;
    float frame;
    float middle;
    float ends[2];
} ReddoSkeletonFavorKey;

typedef struct ReddoSkeletonFavorKeysCfg ReddoSkeletonFavorKeysCfg;

// The selected keys of each curve on show put into `keys_out` at their values now, with their ends for the mode `mode`,
// one of REDDO_SKELETON_FAVOR_*. `store` has the curves of the mode Store, EMBED_NULL for none. A deform has no value
// to set, and stays out. The answer is their count, at most REDDO_SKELETON_GRAPH_KEYS
unsigned int reddo_skeleton_favor_keys_keyed(const ReddoSkeletonFavorKeysCfg *args);
// 1 where the selected keys of the curves on show are the `count` keys at `favor_read`, each at its value of the place
// `place`. The text keeps a value to its places, and a value within half of the last place matches
int reddo_skeleton_favor_keys_matched(const ReddoSkeletonFavorKeysCfg *args);
// The value of each of the `count` keys at `favor` kept from the take `take_read`. 1, or 0 where the take has no such
// key
int reddo_skeleton_favor_keys_taken(const ReddoSkeletonFavorKeysCfg *args);
// The take `take` with each of the `count` keys at `favor_read` at its value of the place `place`, from -1 at the left
// end to 1 at the right end. 1, or 0 where a new value has no room
int reddo_skeleton_favor_keys_put(const ReddoSkeletonFavorKeysCfg *args);

struct ReddoSkeletonFavorKeysCfg
{
    const ReddoSkeletonGraphRow *rows;
    unsigned int rows_count;
    const ReddoSkeletonGraphKey *keys;
    const ReddoSkeletonGraphCurves *store;
    unsigned int mode;
    ReddoSkeletonFavorKey *keys_out;
    ReddoSkeletonFavorKey *favor;
    const ReddoSkeletonFavorKey *favor_read;
    unsigned int count;
    float place;
    const ReddoSkeletonTake *take_read;
    ReddoSkeletonTake *take;
    const CellOwner *owner;
};

typedef struct
{
    unsigned int (*keyed)(const ReddoSkeletonFavorKeysCfg *args);
    int (*matched)(const ReddoSkeletonFavorKeysCfg *args);
    int (*taken)(const ReddoSkeletonFavorKeysCfg *args);
    int (*put)(const ReddoSkeletonFavorKeysCfg *args);
} ReddoSkeletonFavorKeysNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonFavorKeysNs, keyed, matched, taken, put);
EMBED_TABLE_STORAGE ReddoSkeletonFavorKeysNs reddo_skeleton_favor_keys EMBED_UNUSED = {
    .keyed = reddo_skeleton_favor_keys_keyed,
    .matched = reddo_skeleton_favor_keys_matched,
    .taken = reddo_skeleton_favor_keys_taken,
    .put = reddo_skeleton_favor_keys_put,
};

#endif

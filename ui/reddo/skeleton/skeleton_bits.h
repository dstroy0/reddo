// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_bits.h: a set of records of a skeleton as one bit for each, in words of 64 bits. The calls hold no state
// (skeleton_bits.c)
#ifndef REDDO_SKELETON_BITS_H
#define REDDO_SKELETON_BITS_H
#include "base/callback_cfg/callback_cfg.h"

// the words of a set at most
#define REDDO_SKELETON_BITS_WORDS 64u

typedef struct ReddoSkeletonBitsCfg ReddoSkeletonBitsCfg;

// 1 where the set `bits_read` of `words` words has the record `at`, 0 for a record past the words
int reddo_skeleton_bits_held(const ReddoSkeletonBitsCfg *args);
// 1 where the set has a record
int reddo_skeleton_bits_any(const ReddoSkeletonBitsCfg *args);
// 1 where the set has one record alone
int reddo_skeleton_bits_single(const ReddoSkeletonBitsCfg *args);
// the first record of the set, 0xffffffff for an empty set
unsigned int reddo_skeleton_bits_lowest(const ReddoSkeletonBitsCfg *args);
// Each of the first `count` records of the set `bits` put at its new number of `places_read`. A record whose number is
// past the words goes
void reddo_skeleton_bits_moved(const ReddoSkeletonBitsCfg *args);
// The end of a put of keys. The set `keying` empties, and with `written` at 1 its records go from the set `bits` of the
// changes
void reddo_skeleton_bits_keyed(const ReddoSkeletonBitsCfg *args);

// Into `bits`, the records under `count` that are as the record `at` is in the set `bits_read`: those that the set has,
// or those that it does not have
void reddo_skeleton_bits_alike(const ReddoSkeletonBitsCfg *args);

struct ReddoSkeletonBitsCfg
{
    const unsigned long long *bits_read;
    unsigned long long *bits;
    unsigned long long *keying;
    unsigned int words;
    unsigned int at;
    const unsigned int *places_read;
    unsigned int count;
    int written;
};

typedef struct
{
    int (*held)(const ReddoSkeletonBitsCfg *args);
    int (*any)(const ReddoSkeletonBitsCfg *args);
    int (*single)(const ReddoSkeletonBitsCfg *args);
    unsigned int (*lowest)(const ReddoSkeletonBitsCfg *args);
    void (*moved)(const ReddoSkeletonBitsCfg *args);
    void (*keyed)(const ReddoSkeletonBitsCfg *args);
    void (*alike)(const ReddoSkeletonBitsCfg *args);
} ReddoSkeletonBitsNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonBitsNs, held, any, single, lowest, moved, keyed, alike);
EMBED_TABLE_STORAGE ReddoSkeletonBitsNs reddo_skeleton_bits EMBED_UNUSED = {
    .held = reddo_skeleton_bits_held,
    .any = reddo_skeleton_bits_any,
    .single = reddo_skeleton_bits_single,
    .lowest = reddo_skeleton_bits_lowest,
    .moved = reddo_skeleton_bits_moved,
    .keyed = reddo_skeleton_bits_keyed,
    .alike = reddo_skeleton_bits_alike,
};

#endif

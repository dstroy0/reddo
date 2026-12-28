// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_take.h: the take of the keys of an animation, which each edit of keys starts from. Each call changes the
// take that its caller gives and holds no state (skeleton_take.c)
#ifndef REDDO_SKELETON_TAKE_H
#define REDDO_SKELETON_TAKE_H
#include "../../../includes/reddo/reddo2d/dopesheet.h"
#include "../../../includes/reddo/reddo2d/skeleton.h"
#include "base/callback_cfg/callback_cfg.h"
#include "platform/platform_pool.h"
#include "skeleton_change.h"

// the keys of a take at most, and the bytes of its body with its new keys at most
#define REDDO_SKELETON_TAKE_KEYS 8192u
#define REDDO_SKELETON_TAKE_BYTES (1u << 16u)

typedef struct ReddoSkeletonTakeCfg ReddoSkeletonTakeCfg;

// A curve of a key as a take has it at a press. It holds the place of the key in the take, and the place of the curve
// in the key. Then come the first byte, the bytes and the values of the key there
typedef struct
{
    unsigned int entry;
    unsigned int value;
    unsigned int from;
    unsigned int bytes;
    float values[REDDO2D_CURVES];
} ReddoSkeletonTakeValue;

// A take: keys of an animation as a hold gives them (skeleton_held.h), in the order of their lines, and their count.
// Then come the lines of the keys and those of each new key after them, and the length of both. Then come the fps of
// the skeleton and the least time of a selected key. An fps of 0 says that nothing filled the take.
//
// `carried` is 1 for each key that Shift carries with the selected keys. Then comes 1 where Offset changed the keys.
// Last is the time of the last key of the animation
typedef struct
{
    Reddo2dDopesheetEntry entries[REDDO_SKELETON_TAKE_KEYS];
    unsigned int count;
    char text[REDDO_SKELETON_TAKE_BYTES];
    unsigned int length;
    double fps;
    double least;
    unsigned char carried[REDDO_SKELETON_TAKE_KEYS];
    int wrapped;
    double duration;
} ReddoSkeletonTake;

// the keys of a take at the press of a drag, their count, and the length of the bytes of the take
typedef struct
{
    Reddo2dDopesheetEntry entries[REDDO_SKELETON_TAKE_KEYS];
    unsigned int count;
    unsigned int length;
} ReddoSkeletonTakeKept;

// the place in the take `take_read` of the key whose statement is at `line`, REDDO2D_NONE for none
unsigned int reddo_skeleton_take_found(const ReddoSkeletonTakeCfg *args);
// Shift of Spine: each key of the take outside the selection, after the first selected key of its timeline, gets its
// mark in `carried`. Other keys lose the mark
void reddo_skeleton_take_marked(const ReddoSkeletonTakeCfg *args);
// The keys with the mark in `carried` move with the selected keys where `carries` is 1, and stay where it is 0
void reddo_skeleton_take_carried(const ReddoSkeletonTakeCfg *args);
// A twin of each selected key at the end of the take, selected in its place. A move of the twins then copies the keys,
// and each key stays as it is. A twin has no line, and `found` does not find it. The place of the twin of each key goes
// into `lines_out`, and a key with no twin gives its own place. 1, or 0 with no room for each twin
int reddo_skeleton_take_twinned(const ReddoSkeletonTakeCfg *args);
// the keys of the take `take_read` copied into `kept`
void reddo_skeleton_take_kept(const ReddoSkeletonTakeCfg *args);
// the take `take` given back the keys of `kept_read`
void reddo_skeleton_take_restored(const ReddoSkeletonTakeCfg *args);
// The seconds that a drag of `frames` frames moves the selected keys. The drag goes by whole frames unless `free`, and
// the first selected key stays at 0 or later unless `wraps`
double reddo_skeleton_take_shift(const ReddoSkeletonTakeCfg *args);
// The factor of a drag of `frames` frames on an edge of a box of keys. The edge is at the frame `moving`, and the other
// edge stays at `pivot`. The drag goes by whole frames unless `free`. With `mirrors` at 1, the keys keep their
// distances. The factor is then -1 for an edge past the pivot, and 1 for each other one
double reddo_skeleton_take_factor(const ReddoSkeletonTakeCfg *args);
// Offset of Spine: the selected keys moved `shift` seconds inside the loop from `loop_from` to `loop_to`, both 0 for
// the loop of the animation. 1, or 0 where the keys or the text have no room
int reddo_skeleton_take_offset(const ReddoSkeletonTakeCfg *args);
// Adjust of Spine: the selected keys of the timeline of the tool `tool` on each bone of `set` take the change of the
// bone. 1 where a key took one
int reddo_skeleton_take_adjusted(const ReddoSkeletonTakeCfg *args);
// Each selected key with a curve given the curve `curve`, 1 where one took it. The last key of a timeline has no curve
// to a next key. Where the selection holds that key alone, the key before it takes the curve, as in Spine 4.3
int reddo_skeleton_take_curved(const ReddoSkeletonTakeCfg *args);
// the handles of each selected key with a curve given the shape `preset`, 1 where one took it
int reddo_skeleton_take_shaped(const ReddoSkeletonTakeCfg *args);
// Separate of Spine for the tool `tool` on each bone of the set `bones_read`. The keys hold X and Y apart where
// `separate` is 1, and together where it is 0. The keys of each `slot` of the set `slots_read` hold its color and its
// alpha the same way, EMBED_NULL for no `slot`. 1 where a key changed
int reddo_skeleton_take_separated(const ReddoSkeletonTakeCfg *args);
// The line in the text of each selected key of `take_read` after a write, into `lines_out` in the order of the take. A
// key that the write deletes gives none, and so does a key that Shift carries. The answer is their count
unsigned int reddo_skeleton_take_lines(const ReddoSkeletonTakeCfg *args);

// The curve `value` of the key whose statement is at `line` kept from `take_read` into `value_out`. 1, or 0 where the
// take has no such key
int reddo_skeleton_take_value_kept(const ReddoSkeletonTakeCfg *args);
// the key of `value_read` in the take `take` given back its bytes and its values of the press
void reddo_skeleton_take_value_back(const ReddoSkeletonTakeCfg *args);
// The curve of `value_read` in the take `take` given the value `number`. 1, or 0 where the new statement has no room
int reddo_skeleton_take_value_put(const ReddoSkeletonTakeCfg *args);

struct ReddoSkeletonTakeCfg
{
    ReddoSkeletonTake *take;
    const ReddoSkeletonTake *take_read;
    const Reddo2dSkeleton *skeleton;
    unsigned int animation;
    const char *text;
    unsigned int length;
    const unsigned int *lines_read;
    unsigned int lines_count;
    unsigned int *lines_out;
    const CellOwner *owner;
    unsigned int line;
    int carries;
    ReddoSkeletonTakeKept *kept;
    const ReddoSkeletonTakeKept *kept_read;
    double frames;
    int free;
    int wraps;
    double moving;
    double pivot;
    int mirrors;
    double shift;
    double loop_from;
    double loop_to;
    const ReddoSkeletonBonesSet *set;
    unsigned int tool;
    unsigned int curve;
    unsigned int preset;
    const unsigned long long *bones_read;
    const unsigned long long *slots_read;
    unsigned int separate;
    unsigned int value;
    ReddoSkeletonTakeValue *value_out;
    const ReddoSkeletonTakeValue *value_read;
    double number;
};

typedef struct
{
    unsigned int (*found)(const ReddoSkeletonTakeCfg *args);
    void (*marked)(const ReddoSkeletonTakeCfg *args);
    void (*carried)(const ReddoSkeletonTakeCfg *args);
    int (*twinned)(const ReddoSkeletonTakeCfg *args);
    void (*kept)(const ReddoSkeletonTakeCfg *args);
    void (*restored)(const ReddoSkeletonTakeCfg *args);
    double (*shift)(const ReddoSkeletonTakeCfg *args);
    double (*factor)(const ReddoSkeletonTakeCfg *args);
    int (*offset)(const ReddoSkeletonTakeCfg *args);
    int (*adjusted)(const ReddoSkeletonTakeCfg *args);
    int (*curved)(const ReddoSkeletonTakeCfg *args);
    int (*shaped)(const ReddoSkeletonTakeCfg *args);
    int (*separated)(const ReddoSkeletonTakeCfg *args);
    unsigned int (*lines)(const ReddoSkeletonTakeCfg *args);
    int (*value_kept)(const ReddoSkeletonTakeCfg *args);
    void (*value_back)(const ReddoSkeletonTakeCfg *args);
    int (*value_put)(const ReddoSkeletonTakeCfg *args);
} ReddoSkeletonTakeNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonTakeNs, found, marked, carried, twinned, kept, restored, shift, factor, offset,
                   adjusted, curved, shaped, separated, lines, value_kept, value_back, value_put);
EMBED_TABLE_STORAGE ReddoSkeletonTakeNs reddo_skeleton_take EMBED_UNUSED = {
    .found = reddo_skeleton_take_found,
    .marked = reddo_skeleton_take_marked,
    .carried = reddo_skeleton_take_carried,
    .twinned = reddo_skeleton_take_twinned,
    .kept = reddo_skeleton_take_kept,
    .restored = reddo_skeleton_take_restored,
    .shift = reddo_skeleton_take_shift,
    .factor = reddo_skeleton_take_factor,
    .offset = reddo_skeleton_take_offset,
    .adjusted = reddo_skeleton_take_adjusted,
    .curved = reddo_skeleton_take_curved,
    .shaped = reddo_skeleton_take_shaped,
    .separated = reddo_skeleton_take_separated,
    .lines = reddo_skeleton_take_lines,
    .value_kept = reddo_skeleton_take_value_kept,
    .value_back = reddo_skeleton_take_value_back,
    .value_put = reddo_skeleton_take_value_put,
};

#endif

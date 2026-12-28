// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_play.h: the rules of the play of an animation. Each call works on its arguments alone and holds no state
// (skeleton_play.c)
#ifndef REDDO_SKELETON_PLAY_H
#define REDDO_SKELETON_PLAY_H
#include "base/callback_cfg/callback_cfg.h"

typedef struct ReddoSkeletonPlayCfg ReddoSkeletonPlayCfg;

// the frame that a step of the play goes to, and whether the play stops there
typedef struct
{
    unsigned int at;
    int stops;
} ReddoSkeletonPlayPlace;

// the milliseconds of a frame of `duration_ms` at the speed `speed` in percent, 1 at least. `speed` is not 0
unsigned long long reddo_skeleton_play_duration(const ReddoSkeletonPlayCfg *args);
// The step from the frame `at` the way `way`, 1 forward and -1 backward, in an animation of `frames` frames, 1 at
// least. With `loop` at 1, an end goes round to the other end. Else the step goes on up to the frame `most`, and
// backward it stops at the frame 0. With `ranged` at 1, the step stays inside the frames `low` to `high`, and a frame
// outside them goes round into them. With `between` at 1, the place is after the frame `at`, and a step back goes to
// that frame
ReddoSkeletonPlayPlace reddo_skeleton_play_stepped(const ReddoSkeletonPlayCfg *args);
// The part of a frame between the frame `at` and the next one the way `way` at the time `now_ms`. The next frame is due
// at `due_ms`, `whole_ms` after the frame `at`. It is 0 at an end that no frame follows: the last frame of a loop, and
// the frame 0 backward
float reddo_skeleton_play_part(const ReddoSkeletonPlayCfg *args);
// The time of the frame after the one that was due at `due_ms`. A play that is late by more than `whole_ms` starts its
// count again from `now_ms`
unsigned long long reddo_skeleton_play_due(const ReddoSkeletonPlayCfg *args);
// the soonest of the `count` times at `times_read` that are not 0, or 0 for none
unsigned long long reddo_skeleton_play_soonest(const ReddoSkeletonPlayCfg *args);

struct ReddoSkeletonPlayCfg
{
    unsigned long long duration_ms;
    unsigned int speed;
    unsigned int at;
    int way;
    unsigned int frames;
    int loop;
    int ranged;
    unsigned int low;
    unsigned int high;
    unsigned int most;
    int between;
    unsigned long long due_ms;
    unsigned long long now_ms;
    unsigned long long whole_ms;
    const unsigned long long *times_read;
    unsigned int count;
};

typedef struct
{
    unsigned long long (*duration)(const ReddoSkeletonPlayCfg *args);
    ReddoSkeletonPlayPlace (*stepped)(const ReddoSkeletonPlayCfg *args);
    float (*part)(const ReddoSkeletonPlayCfg *args);
    unsigned long long (*due)(const ReddoSkeletonPlayCfg *args);
    unsigned long long (*soonest)(const ReddoSkeletonPlayCfg *args);
} ReddoSkeletonPlayNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonPlayNs, duration, stepped, part, due, soonest);
EMBED_TABLE_STORAGE ReddoSkeletonPlayNs reddo_skeleton_play EMBED_UNUSED = {
    .duration = reddo_skeleton_play_duration,
    .stepped = reddo_skeleton_play_stepped,
    .part = reddo_skeleton_play_part,
    .due = reddo_skeleton_play_due,
    .soonest = reddo_skeleton_play_soonest,
};

#endif

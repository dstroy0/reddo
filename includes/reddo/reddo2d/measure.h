// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// measure.h: the numbers of an animation that tell how well it moves. They are the gap where it repeats, and how far a
// foot slides over the ground while it stands (measure.c)
#ifndef REDDO2D_MEASURE_H
#define REDDO2D_MEASURE_H
#include "embed_dispatch_layout.h"
#include "platform/platform_pool.h"
#include "skeleton.h"

// the most feet of a measure
#define REDDO2D_MEASURE_FEET 8u
// The poses of a second that a measure takes, and how far over its lowest place a foot still stands, in units of the
// skeleton
#define REDDO2D_MEASURE_RATE 120.0
#define REDDO2D_MEASURE_STANDS 1.0f

// The numbers of an animation, each place in units of the skeleton. `gap` is how far the end of a bone is at most from
// its place at the start, at the end of the animation. `slide` is how far a foot goes across in one stand at most.
// `air` is the part of the time with no foot on the ground, from 0 to 1
typedef struct
{
    float gap;
    float slide;
    float air;
} Reddo2dMeasure;

typedef struct Reddo2dMeasureCfg Reddo2dMeasureCfg;

// The numbers of the animation `animation` of `skeleton_read` into `measure_out`. The animation `way` goes over it,
// REDDO2D_NONE for none, and moves the character through the room. The ends of the `feet` bones at `feet_read` are its
// feet, and with none `slide` and `air` are 0.
//
// A foot stands while its end is within REDDO2D_MEASURE_STANDS of the lowest place of each foot. The animation repeats,
// and the second turn starts where the way ends. Thus a stand can go over the end of a turn.
//
// The poses take a cell from `owner` and give it back. The answer is REDDO2D_READ, REDDO2D_NO_CELL, or REDDO2D_RANGE
// for an animation, a bone or a count past its table
unsigned int reddo2d_measure_measured(const Reddo2dMeasureCfg *args);

struct Reddo2dMeasureCfg
{
    const Reddo2dSkeleton *skeleton_read;
    unsigned int animation;
    unsigned int way;
    const unsigned int *feet_read;
    unsigned int feet;
    Reddo2dMeasure *measure_out;
    const CellOwner *owner;
};

typedef struct
{
    unsigned int (*measured)(const Reddo2dMeasureCfg *args);
} Reddo2dMeasureNs;
EMBED_TABLE_LAYOUT(Reddo2dMeasureNs, measured);
EMBED_TABLE_STORAGE Reddo2dMeasureNs reddo2d_measure EMBED_UNUSED = {
    .measured = reddo2d_measure_measured,
};

#endif

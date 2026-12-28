// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pose_range.h: the ranges of a constraint as lines in the world, which the editor draws as Spine 4.3 does
// (pose_range.c)
#ifndef REDDO2D_POSE_RANGE_H
#define REDDO2D_POSE_RANGE_H
#include "embed_dispatch_layout.h"
#include "pose.h"

// the lines of a turn, its two sides among them, and the numbers of a line: x and y of its two ends
#define REDDO2D_RANGE_TURN 26u
#define REDDO2D_RANGE_NUMBERS 4u

typedef struct Reddo2dRangeCfg Reddo2dRangeCfg;

// The lines of the constraint `constraint` of `pose_read`, a pose in the world, into `lines_out`, at most `room`. The
// answer is their count.
//
// A transform constraint with Clamp has lines for each of its bones. The range of x or of y alone is one line through
// the bone, and the two together are a box. The range of a turn is an arc round the origin of the bone, with a line to
// each end. A map to a scale or to a shear gives no line, and neither does one with no mix.
//
// A slider with a bone and with no loop has the lines of the range of that bone that its animation takes. Each other
// constraint has none
unsigned int reddo2d_range_lines(const Reddo2dRangeCfg *args);

struct Reddo2dRangeCfg
{
    const Reddo2dPose *pose_read;
    unsigned int constraint;
    float (*lines_out)[REDDO2D_RANGE_NUMBERS];
    unsigned int room;
};

typedef struct
{
    unsigned int (*lines)(const Reddo2dRangeCfg *args);
} Reddo2dRangeNs;
EMBED_TABLE_LAYOUT(Reddo2dRangeNs, lines);
EMBED_TABLE_STORAGE Reddo2dRangeNs reddo2d_range EMBED_UNUSED = {
    .lines = reddo2d_range_lines,
};

#endif

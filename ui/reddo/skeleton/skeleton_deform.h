// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_deform.h: the numbers of the attachments with a deform that no key holds, one attachment after the other in
// one table. Each call reads the table that its caller gives and holds no state (skeleton_deform.c)
#ifndef REDDO_SKELETON_DEFORM_H
#define REDDO_SKELETON_DEFORM_H
#include "../../../includes/reddo/reddo2d/pose.h"
#include "../../../includes/reddo/reddo2d/skeleton.h"
#include "base/callback_cfg/callback_cfg.h"

// the words of a set of attachments, one bit for each
#define REDDO_SKELETON_DEFORM_WORDS ((REDDO2D_ATTACHMENTS + 63u) / 64u)

typedef struct ReddoSkeletonDeformCfg ReddoSkeletonDeformCfg;

// The attachment that a key of the attachment `at` of `skeleton` names. It is the parent of a linked mesh that takes
// the timelines of its parent, else the attachment itself
unsigned int reddo_skeleton_deform_keyer(const ReddoSkeletonDeformCfg *args);
// The count of the numbers of the attachment `at`. A linked mesh has those of its parent
unsigned int reddo_skeleton_deform_numbers(const ReddoSkeletonDeformCfg *args);
// The place in the table of the first number of the attachment `at`. The count of the attachments as `at` gives the
// count of all the numbers. A key in the text does not move it
unsigned int reddo_skeleton_deform_first(const ReddoSkeletonDeformCfg *args);
// The numbers of the table `numbers` of `room` numbers given to `pose`. Each `slot` whose attachment is in the set
// `bits_read` takes its own. With `alone` at 1, each other `slot` takes the numbers of its text. An attachment whose
// bones changed in the text since takes none
void reddo_skeleton_deform_given(const ReddoSkeletonDeformCfg *args);

struct ReddoSkeletonDeformCfg
{
    const Reddo2dSkeleton *skeleton;
    unsigned int at;
    Reddo2dPose *pose;
    const unsigned long long *bits_read;
    const float *numbers;
    unsigned int room;
    int alone;
};

typedef struct
{
    unsigned int (*keyer)(const ReddoSkeletonDeformCfg *args);
    unsigned int (*numbers)(const ReddoSkeletonDeformCfg *args);
    unsigned int (*first)(const ReddoSkeletonDeformCfg *args);
    void (*given)(const ReddoSkeletonDeformCfg *args);
} ReddoSkeletonDeformNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonDeformNs, keyer, numbers, first, given);
EMBED_TABLE_STORAGE ReddoSkeletonDeformNs reddo_skeleton_deform EMBED_UNUSED = {
    .keyer = reddo_skeleton_deform_keyer,
    .numbers = reddo_skeleton_deform_numbers,
    .first = reddo_skeleton_deform_first,
    .given = reddo_skeleton_deform_given,
};

#endif

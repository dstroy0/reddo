// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_ticks.h: the frames between two numbers of a ruler of the timeline, as Spine has them (skeleton_ticks.c)
#ifndef REDDO_SKELETON_TICKS_H
#define REDDO_SKELETON_TICKS_H

// The frames a second of the skeleton, and whether Fewer ticks of Preferences is on. Then come the pixels of one frame,
// and the least pixels between two numbers
typedef struct
{
    unsigned int fps;
    int fewer;
    float pixels;
    float apart;
} ReddoSkeletonTicksCfg;

// The least step whose numbers stand `apart` pixels from each other, or the greatest step where none does. A step
// divides the frames of a second, or is 1, 2 or 5 times a power of 10 of whole seconds. With `fewer`, a step is 1, 2 or
// 5 times a power of 10 of frames
unsigned int reddo_skeleton_ticks_step(const ReddoSkeletonTicksCfg *args);

#endif

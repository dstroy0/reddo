// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_slide.h: Smooth scrolling. A list takes its new first row at once, and its rows then slide to their places
// for a moment. The caller has the record of each list (skeleton_slide.c)
#ifndef REDDO_SKELETON_SLIDE_H
#define REDDO_SKELETON_SLIDE_H
#include "base/callback_cfg/callback_cfg.h"

typedef struct ReddoSkeletonSlideCfg ReddoSkeletonSlideCfg;

// A slide: the pixels that it still has to go, down for a positive count. Then come the time of its last step, and 1
// while it moves
typedef struct
{
    double way;
    unsigned long long stepped_ms;
    int moving;
} ReddoSkeletonSlide;

// Where the rows of a list stand in a slide. First comes the count of rows from the first row to the row at the top.
// Then come the pixels of that row above the top
typedef struct
{
    int steps;
    int up;
} ReddoSkeletonSlidePlace;

// the list scrolled by `rows` rows of `row` pixels at the time `now_ms`. What a slide before still had to go comes with
// them
void reddo_skeleton_slide_moved(const ReddoSkeletonSlideCfg *args);
// where the rows of `row` pixels stand now
ReddoSkeletonSlidePlace reddo_skeleton_slide_place(const ReddoSkeletonSlideCfg *args);
// the slide stepped to the time `now_ms` by the ease of scroll_ease.h. 1 where it needs a new frame, or 0
int reddo_skeleton_slide_stepped(const ReddoSkeletonSlideCfg *args);

struct ReddoSkeletonSlideCfg
{
    ReddoSkeletonSlide *slide;
    const ReddoSkeletonSlide *slide_read;
    long long rows;
    int row;
    unsigned long long now_ms;
};

typedef struct
{
    void (*moved)(const ReddoSkeletonSlideCfg *args);
    ReddoSkeletonSlidePlace (*place)(const ReddoSkeletonSlideCfg *args);
    int (*stepped)(const ReddoSkeletonSlideCfg *args);
} ReddoSkeletonSlideNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonSlideNs, moved, place, stepped);
EMBED_TABLE_STORAGE ReddoSkeletonSlideNs reddo_skeleton_slide EMBED_UNUSED = {
    .moved = reddo_skeleton_slide_moved,
    .place = reddo_skeleton_slide_place,
    .stepped = reddo_skeleton_slide_stepped,
};

#endif

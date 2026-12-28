// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeletonview_slides.c: the slide of each list of the skeleton view (skeletonview_slides.h). A press takes the row at
// its place after the slide
#include "skeletonview_slides.h"

#include "skeletonview_internal.h"

static ReddoSkeletonSlide s_slides[SKELETONVIEW_SLIDES];

void skeletonview_slides_moved(const SkeletonviewSlidesCfg *args)
{
    if (EMBED_CALL(reddo_skeleton_sheet.setting, ReddoSkeletonEditorCfg, .at = REDDO_SKELETON_SETTING_SMOOTH_SCROLL))
    {
        EMBED_CALL(reddo_skeleton_slide.moved, ReddoSkeletonSlideCfg, .slide = &s_slides[args->at], .rows = args->rows,
                   .row = args->row, .now_ms = clock_milliseconds());
    }
}

ReddoSkeletonSlidePlace skeletonview_slides_place(const SkeletonviewSlidesCfg *args)
{
    return EMBED_CALL(reddo_skeleton_slide.place, ReddoSkeletonSlideCfg, .slide_read = &s_slides[args->at],
                      .row = args->row);
}

int reddo_skeletonview_slides_move(void)
{
    int moving = 0;
    for (unsigned int at = 0u; at < SKELETONVIEW_SLIDES; at += 1u)
    {
        moving |= (s_slides[at].moving != 0);
    }
    return moving;
}

int reddo_skeletonview_slides_stepped(unsigned long long now_ms)
{
    int stepped = 0;
    for (unsigned int at = 0u; at < SKELETONVIEW_SLIDES; at += 1u)
    {
        stepped |=
            EMBED_CALL(reddo_skeleton_slide.stepped, ReddoSkeletonSlideCfg, .slide = &s_slides[at], .now_ms = now_ms);
    }
    return stepped;
}

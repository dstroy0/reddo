// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_ticks_test.c: the check of the steps between two numbers of a ruler of the timeline
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/skeleton/skeleton_ticks.h"
#include "../../check/check.h"

void reddo_said(const ReddoCfg *args)
{
    check_that(0, args->text);
}

int reddo_refused(const ReddoCfg *args)
{
    check_that(0, args->text);
    return 1;
}

// the step at 30 frames a second with 40 pixels between two numbers, where a frame has `pixels`
static unsigned int stepped(int fewer, float pixels)
{
    const ReddoSkeletonTicksCfg read = {.fps = 30u, .fewer = fewer, .pixels = pixels, .apart = 40.0f};
    return reddo_skeleton_ticks_step(&read);
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    check_that((stepped(0, 40.0f) == 1u) && (stepped(0, 14.0f) == 3u) && (stepped(0, 7.0f) == 6u) &&
                   (stepped(0, 3.0f) == 15u),
               "a step divides the frames of a second");
    check_that((stepped(0, 2.0f) == 30u) && (stepped(0, 1.0f) == 60u) && (stepped(0, 0.3f) == 150u),
               "a longer step is 1, 2 or 5 whole seconds");
    check_that((stepped(1, 40.0f) == 1u) && (stepped(1, 14.0f) == 5u) && (stepped(1, 7.0f) == 10u) &&
                   (stepped(1, 1.0f) == 50u),
               "with Fewer ticks a step is 1, 2 or 5 times a power of 10");
    check_that((stepped(0, 0.0f) == 15000u) && (stepped(1, 0.0f) == 500u),
               "a ruler with no room has the greatest step");
    const ReddoSkeletonTicksCfg none = {.fps = 0u, .pixels = 9.0f, .apart = 40.0f};
    check_that(reddo_skeleton_ticks_step(&none) == 5u, "with no frames a second a step counts frames");
    return check_ended();
}

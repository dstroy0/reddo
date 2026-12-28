// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_ticks.c: the step between two numbers of a ruler of the timeline (skeleton_ticks.h)
#include "skeleton_ticks.h"

// the steps past a whole second, in seconds. With Fewer ticks they count frames
#define TICKS_STEPS 9u
static const unsigned int s_steps[TICKS_STEPS] = {1u, 2u, 5u, 10u, 20u, 50u, 100u, 200u, 500u};

unsigned int reddo_skeleton_ticks_step(const ReddoSkeletonTicksCfg *args)
{
    const unsigned int whole = (args->fewer || (args->fps == 0u)) ? 1u : args->fps;
    for (unsigned int part = 1u; part < whole; part += 1u)
    {
        // a step of frames is a few thousand, far inside a float
        if (((whole % part) == 0u) && (((float)part * args->pixels) >= args->apart))
        {
            return part;
        }
    }
    unsigned int step = s_steps[TICKS_STEPS - 1u] * whole;
    for (unsigned int at = TICKS_STEPS; at > 0u; at -= 1u)
    {
        const unsigned int wide = s_steps[at - 1u] * whole;
        step = (((float)wide * args->pixels) >= args->apart) ? wide : step;
    }
    return step;
}

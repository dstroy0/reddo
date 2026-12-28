// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_split.c: the number of bones and the percentage that the pane of Split shows and takes
#include "skeleton_split.h"

#include "base/arith/arith.h"

// the least length that has a hundredth after the round
#define SPLIT_LENGTH 0.005f

int reddo_skeleton_split_picked(const ReddoSkeletonSplitCfg *args)
{
    int long_enough = 0;
    for (unsigned int at = 0u; (args->lead != REDDO2D_NONE) && (at < args->facts); at += 1u)
    {
        const int picked =
            (args->picks_read != EMBED_NULL) && (((args->picks_read[at / 64u] >> (at % 64u)) & 1ULL) != 0ULL);
        const int takes = (at == args->lead) || picked;
        // a truth is 1 or 0
        args->picks_out[at / 64u] |= (unsigned long long)takes << (at % 64u);
        long_enough = long_enough || (takes && (args->facts_read[at].length >= SPLIT_LENGTH));
    }
    return long_enough;
}

// the least of the number of `args`
static unsigned int split_least(const ReddoSkeletonSplitCfg *args)
{
    return (args->field == REDDO_SKELETON_SPLIT_PERCENT) ? REDDO2D_SPLIT_PERCENT_LEAST : REDDO_SKELETON_SPLIT_LEAST;
}

// The most of the number of `args`: the most bones that fit, or the largest percentage. A pane that fits no split has a
// most under the least
static unsigned int split_most(const ReddoSkeletonSplitCfg *args)
{
    return (args->field == REDDO_SKELETON_SPLIT_PERCENT) ? REDDO2D_SPLIT_PERCENT_MOST : args->pane->most;
}

unsigned int reddo_skeleton_split_shown(const ReddoSkeletonSplitCfg *args)
{
    const unsigned int number = args->pane->number[args->field];
    const unsigned int most = split_most(args);
    return (number < most) ? number : most;
}

float reddo_skeleton_split_share(const ReddoSkeletonSplitCfg *args)
{
    const unsigned int least = split_least(args);
    const unsigned int most = split_most(args);
    const unsigned int number = reddo_skeleton_split_shown(args);
    const int slides = (most > least) && (number >= least);
    // the numbers are a few hundred at most
    return slides ? ((float)(number - least) / (float)(most - least)) : 0.0f;
}

unsigned int reddo_skeleton_split_at(const ReddoSkeletonSplitCfg *args)
{
    const unsigned int least = split_least(args);
    const unsigned int most = split_most(args);
    const unsigned int span = (most > least) ? (most - least) : 0u;
    // the share goes from 0 to 1, and the number is a few hundred at most
    return least + (unsigned int)arith_round_f32(arith_clamp_f32(args->share, 0.0f, 1.0f) * (float)span);
}

unsigned int reddo_skeleton_split_kept(const ReddoSkeletonSplitCfg *args)
{
    const unsigned int least = split_least(args);
    const unsigned int most = (split_most(args) > least) ? split_most(args) : least;
    // the number is `most` at most, inside an unsigned int
    const unsigned int number = (args->asked < (unsigned long long)most) ? (unsigned int)args->asked : most;
    return (number > least) ? number : least;
}

unsigned int reddo_skeleton_split_stepped(const ReddoSkeletonSplitCfg *args)
{
    const unsigned int least = split_least(args);
    const unsigned int number = reddo_skeleton_split_shown(args);
    const unsigned int less = (number > least) ? (number - 1u) : least;
    const unsigned int more = (number < split_most(args)) ? (number + 1u) : number;
    return args->up ? more : less;
}

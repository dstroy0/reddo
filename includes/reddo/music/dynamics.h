// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// dynamics.h: the compressor of the music studio. It takes a loud sound down and leaves a quiet one as it is. The sound
// that it listens to can be another one. A bass then makes room for each beat of a drum.
//
// The work is in whole numbers, and each frame has a gain of its own. Thus calls of each length give the same samples
// (dynamics.c)
#ifndef REDDO_DYNAMICS_H
#define REDDO_DYNAMICS_H
#include "embed_types.h"

// A compressor. `threshold` is a level in the cents of synth_ratio (synth.h), where 0 is the full level of the mixer. A
// level above it comes down to 1 / `ratio` of the way, and `ratio` is in 1/100. `attack` and `release` are the frames
// in which the gain goes 63 percent of its way down and up again.
//
// `down` is how far the gain is down now, in those cents with DYNAMICS_FINER_BITS more
typedef struct
{
    embed_i32 threshold;
    embed_u32 ratio;
    embed_u32 attack;
    embed_u32 release;
    embed_i64 down;
} Compressor;

#define DYNAMICS_FINER_BITS 16u
// a ratio of 1, which changes nothing
#define DYNAMICS_RATIO_ONE 100u

// The next `count` frames of the two sides at `side`, as samples of the mixer (mix.h). `compressor` listens to the two
// sides at `key`, which can be the same ones
void compressor_played(Compressor *compressor, embed_i64 *const side[2], embed_i64 *const key[2], embed_u32 count);

#endif

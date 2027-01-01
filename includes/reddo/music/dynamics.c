// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// dynamics.c: the work of the compressor (dynamics.h). The louder side of a frame gives the level, and the gain is the
// same for both sides. Thus the sound keeps its place between them.
//
// The level goes into cents, and the gain smooths there, as in the design of Giannoulis, Massberg and Reiss of 2012. A
// release then falls by the same dB in each moment, and a person hears no jump at its end
#include "dynamics.h"

#include "mix.h"
#include "synth.h"

// the cents of a sample of the mixer at its full level, which is 2^31
#define FULL_CENTS (31 * 1200 * SYNTH_CENT)
// the top of a sample, 42 dB above the full level. Its product with a gain stays inside 63 bits
#define SIDE_TOP (1LL << 38u)

// The share of the way that the gain goes in one frame, with 32 bits after the point, for `frames` frames to 63
// percent. It is 1 - e^(-1/n), of which the first two terms are enough from a frame on
static embed_i64 share_of(embed_u32 frames)
{
    const embed_i64 count = (frames != 0u) ? frames : 1;
    return ((1LL << 32u) - ((1LL << 31u) / count)) / count;
}

static embed_u64 size_of(embed_i64 value)
{
    // the mixer holds each sample far inside 63 bits
    return (embed_u64)((value < 0) ? -value : value);
}

// `value` by the gain `gain` of synth_ratio, to the nearest sample
static embed_i64 taken_down(embed_i64 value, embed_i64 gain)
{
    const embed_i64 held = (value > SIDE_TOP) ? SIDE_TOP : ((value < -SIDE_TOP) ? -SIDE_TOP : value);
    return ((held * gain) + (1LL << (SYNTH_ONE_BITS - 1u))) >> SYNTH_ONE_BITS;
}

void compressor_played(Compressor *compressor, embed_i64 *const side[2], embed_i64 *const key[2], embed_u32 count)
{
    const embed_i64 attack = share_of(compressor->attack);
    const embed_i64 release = share_of(compressor->release);
    const embed_i64 above = (embed_i64)compressor->ratio - DYNAMICS_RATIO_ONE;
    for (embed_u32 at = 0u; at < count; at += 1u)
    {
        const embed_u64 left = size_of(key[0][at]);
        const embed_u64 right = size_of(key[1][at]);
        const embed_i64 over =
            (embed_i64)synth_level((left > right) ? left : right) - FULL_CENTS - compressor->threshold;
        // the part of the way above the threshold that goes away
        const embed_i64 wanted =
            (over > 0) ? (((over * above) / (embed_i64)compressor->ratio) * (1LL << DYNAMICS_FINER_BITS)) : 0;
        const embed_i64 way = wanted - compressor->down;
        // The way is below 2^41 and the share is 2^31 at most. With 10 bits off, the product stays inside 63 bits
        compressor->down += ((way >> 10u) * ((way > 0) ? attack : release)) >> 22u;
        const embed_i64 gain = synth_ratio(-(compressor->down >> DYNAMICS_FINER_BITS));
        side[0][at] = taken_down(side[0][at], gain);
        side[1][at] = taken_down(side[1][at], gain);
    }
}

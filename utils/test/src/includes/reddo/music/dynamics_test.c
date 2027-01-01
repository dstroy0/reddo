// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// dynamics_test.c: the check of the compressor and of its level. A steady sound comes down by the law of its ratio. The
// gain goes 63 percent of its way in the time of the attack, and so in the release. A sound below the threshold stays
// bit for bit
#include "../../../../../../includes/reddo/music/dynamics.h"
#include "../../../../../../includes/reddo/music/mix.h"
#include "../../../../../../includes/reddo/music/synth.h"
#include "../../../check/check.h"

#define FRAMES 48000u
// the full level of the mixer, and 1 dB in the cents of a level
#define FULL (1LL << 31u)
#define DECIBEL (100 * SYNTH_CENTIBEL_CENTS / 1000)

static embed_i64 s_sound[MIX_SIDES][FRAMES];
static embed_i64 s_again[MIX_SIDES][FRAMES];
static embed_i64 s_key[MIX_SIDES][FRAMES];

static void filled(embed_i64 (*out)[FRAMES], embed_i64 value, embed_u32 from, embed_u32 end)
{
    for (embed_u32 at = from; at < end; at += 1u)
    {
        out[0][at] = ((at & 1u) != 0u) ? value : -value;
        out[1][at] = value / 2;
    }
}

// the frames of `out` from `from` up to `end` through `compressor`, which listens to those of `key`
static void played(Compressor *compressor, embed_i64 (*out)[FRAMES], embed_i64 (*key)[FRAMES], embed_u32 from,
                   embed_u32 end)
{
    embed_i64 *const side[2] = {out[0] + from, out[1] + from};
    embed_i64 *const other[2] = {key[0] + from, key[1] + from};
    compressor_played(compressor, side, other, end - from);
}

static embed_i64 apart(embed_i64 one, embed_i64 other)
{
    return (one > other) ? (one - other) : (other - one);
}

static void levels_checked(void)
{
    int right = (synth_level(0ULL) == 0) && (synth_level(1ULL) == 0) &&
                (synth_level(1ULL << 31u) == (31 * 1200 * SYNTH_CENT)) &&
                (synth_level(1ULL << 63u) == (63 * 1200 * SYNTH_CENT));
    for (embed_i32 cents = -6000 * SYNTH_CENT; cents < (6000 * SYNTH_CENT); cents += 1777)
    {
        // a ratio has SYNTH_ONE_BITS bits after its point, and both ways are within a tenth of a cent
        const embed_i32 back =
            synth_level((embed_u64)synth_ratio(cents)) - ((embed_i32)SYNTH_ONE_BITS * 1200 * SYNTH_CENT);
        right = right && (apart(back, cents) < (SYNTH_CENT / 10));
    }
    check_that(right, "the level of a ratio gives its cents back");
}

static void law_checked(void)
{
    int right = 1;
    // a full sound above a threshold of -20 dB comes down by 20 dB less its part of the ratio
    static const embed_u32 s_ratios[] = {100u, 200u, 400u, 10000u};
    for (embed_u32 at = 0u; at < 4u; at += 1u)
    {
        Compressor compressor = {.threshold = -20 * DECIBEL, .ratio = s_ratios[at], .attack = 48u, .release = 4800u};
        filled(s_sound, FULL, 0u, FRAMES);
        played(&compressor, s_sound, s_sound, 0u, FRAMES);
        const embed_i64 wanted = (-20 * DECIBEL) + ((20 * DECIBEL) * 100 / (embed_i64)s_ratios[at]);
        const embed_i64 got = (embed_i64)synth_level((embed_u64)s_sound[0][FRAMES - 1u]) - (31 * 1200 * SYNTH_CENT);
        // a hundredth of a dB, and both sides have the same gain
        right = right && (apart(got, wanted) < (DECIBEL / 100)) &&
                (apart(s_sound[0][FRAMES - 1u], s_sound[1][FRAMES - 1u] * 2) <= 2);
    }
    check_that(right, "a steady sound comes down by the law of the ratio, the same on both sides");
    Compressor compressor = {.threshold = -20 * DECIBEL, .ratio = 400u, .attack = 48u, .release = 4800u};
    filled(s_sound, FULL / 11, 0u, FRAMES);
    filled(s_again, FULL / 11, 0u, FRAMES);
    played(&compressor, s_sound, s_sound, 0u, FRAMES);
    right = 1;
    for (embed_u32 at = 0u; at < FRAMES; at += 1u)
    {
        right = right && (s_sound[0][at] == s_again[0][at]) && (s_sound[1][at] == s_again[1][at]);
    }
    check_that(right && (compressor.down == 0), "a sound below the threshold stays bit for bit");
}

// how far the gain is down at the frame `at`, in cents, where the sound was at FULL / 16
static embed_i64 down_at(embed_u32 at)
{
    return ((embed_i64)27 * 1200 * SYNTH_CENT) - synth_level((embed_u64)((s_sound[1][at] * 2)));
}

static void times_checked(void)
{
    // the key is loud in the first half. The sound is steady, and it is below the threshold
    Compressor compressor = {.threshold = -20 * DECIBEL, .ratio = 200u, .attack = 480u, .release = 4800u};
    filled(s_sound, FULL / 16, 0u, FRAMES);
    filled(s_key, FULL, 0u, FRAMES / 2u);
    filled(s_key, 0, FRAMES / 2u, FRAMES);
    played(&compressor, s_sound, s_key, 0u, FRAMES);
    const embed_i64 whole = 10 * DECIBEL;
    const embed_i64 most = whole * 632 / 1000;
    const embed_i64 least = whole * 368 / 1000;
    check_that((apart(down_at((FRAMES / 2u) - 1u), whole) < (DECIBEL / 100)) &&
                   (apart(down_at(479u), most) < (whole / 200)) &&
                   (apart(down_at((FRAMES / 2u) + 4799u), least) < (whole / 200)),
               "the gain follows the key, 63 percent of its way in the attack and in the release");
    // the same again in calls of many lengths
    compressor = (Compressor){.threshold = -20 * DECIBEL, .ratio = 200u, .attack = 480u, .release = 4800u};
    filled(s_again, FULL / 16, 0u, FRAMES);
    int same = 1;
    for (embed_u32 from = 0u, run = 1u; from < FRAMES; run = ((run * 5u) % 1021u) + 1u)
    {
        const embed_u32 end = ((from + run) < FRAMES) ? (from + run) : FRAMES;
        played(&compressor, s_again, s_key, from, end);
        from = end;
    }
    for (embed_u32 at = 0u; at < FRAMES; at += 1u)
    {
        same = same && (s_sound[0][at] == s_again[0][at]) && (s_sound[1][at] == s_again[1][at]);
    }
    check_that(same, "calls of each length give the same samples");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    levels_checked();
    law_checked();
    times_checked();
    return check_ended();
}

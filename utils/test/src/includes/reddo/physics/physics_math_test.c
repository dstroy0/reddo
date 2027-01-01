// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// physics_math_test.c: the check of the wide product and of the unit of a line, against numbers worked out by hand. The
// product keeps each bit past 64 bits and goes toward 0. The unit of a line has the same bits for a short line and for
// a long line. The sine is farthest off near a quarter turn. A turn holds the ways inside it and not its own two ways
#include "../../../../../../includes/reddo/physics/physics_internal.h"
#include "../../../check/check.h"
#include "platform/platform.h"

// the products of the check of the digest, and their digest from a product of 128 bits of the compiler
#define CHECK_PRODUCTS 100000u
#define CHECK_PRODUCTS_DIGEST 17668492919448406754ULL
// 0.6 and 0.8 in 2.30, toward 0: 644245094.4 and 858993459.2
#define CHECK_SIX_TENTHS 644245094LL
#define CHECK_EIGHT_TENTHS 858993459LL
// 60 parts below 1 in 2.30
#define CHECK_QUARTER_SINE 1073741764LL
// the most of a value of 64 bits with a sign
#define CHECK_WIDE_MOST 9223372036854775807LL

static void scaled_checked(void)
{
    check_that(physics_scaled(3LL << 40u, 5LL << 40u, 60u) == 15728640LL,
               "3 * 2^40 times 5 * 2^40 over 2^60 is 15 * 2^20");
    check_that((physics_scaled(-7LL, 1LL, 1u) == -3LL) && (physics_scaled(7LL, -1LL, 1u) == -3LL) &&
                   (physics_scaled(-7LL, -1LL, 1u) == 3LL),
               "a product below 0 goes toward 0");
    check_that((physics_scaled(0LL, -5LL, 1u) == 0LL) && (physics_scaled(-1LL, 1LL, 63u) == 0LL),
               "a product of 0, and a product below the shift, give 0");
    // each of the four parts has its most: (2^63 - 1)^2 over 2^63 is 2^63 - 2 and a rest
    check_that(physics_scaled(CHECK_WIDE_MOST, CHECK_WIDE_MOST, 63u) == (CHECK_WIDE_MOST - 1LL),
               "the most of 64 bits times itself keeps each carry");
}

static void unit_checked(void)
{
    embed_i64 unit[2];
    check_that(physics_unit(3LL * PHYSICS_ONE, 4LL * PHYSICS_ONE, unit) == (5LL * PHYSICS_ONE), "3 and 4 give 5");
    check_that((unit[0] == CHECK_SIX_TENTHS) && (unit[1] == CHECK_EIGHT_TENTHS),
               "the unit is 0.6 and 0.8 in 2.30, toward 0");
    check_that((physics_unit(-3LL * PHYSICS_ONE, 4LL * PHYSICS_ONE, unit) == (5LL * PHYSICS_ONE)) &&
                   (unit[0] == -CHECK_SIX_TENTHS) && (unit[1] == CHECK_EIGHT_TENTHS),
               "a line to the left has a unit to the left");
    check_that((physics_unit(0, 0, unit) == 0) && (unit[0] == 0) && (unit[1] == 0), "no line gives no unit");
    // the shortest line of 3 and 4: the growth of the line keeps the bits of its unit
    check_that((physics_unit(3LL, 4LL, unit) == 5LL) && (unit[0] == CHECK_SIX_TENTHS) &&
                   (unit[1] == CHECK_EIGHT_TENTHS),
               "a line of 5 parts of a pixel keeps its unit");
    // 20000 across and 15000 down: a side past 2^30
    check_that((physics_unit(20000LL * PHYSICS_ONE, 15000LL * PHYSICS_ONE, unit) == (25000LL * PHYSICS_ONE)) &&
                   (unit[0] == CHECK_EIGHT_TENTHS) && (unit[1] == CHECK_SIX_TENTHS),
               "a long line keeps its length and its unit");
}

static void sine_checked(void)
{
    check_that((physics_sine_fine(0) == 0) && (physics_sine_fine(PHYSICS_HALF_PI_FINE) == CHECK_QUARTER_SINE) &&
                   (physics_sine_fine(-PHYSICS_HALF_PI_FINE) == -CHECK_QUARTER_SINE),
               "the sine of a quarter turn is 60 parts below 1");
}

static void between_checked(void)
{
    // clockwise on the screen: right, down, left, up
    check_that((physics_between(1, 0, 0, 1, 1, 1) == 1u) && (physics_between(1, 0, 0, 1, -1, -1) == 0u) &&
                   (physics_between(1, 0, 0, 1, 1, 0) == 0u) && (physics_between(1, 0, 0, 1, 0, 1) == 0u),
               "a turn from right to down holds right and down, and neither of its two ways");
    check_that((physics_between(0, 1, 1, 0, -1, -1) == 1u) && (physics_between(0, 1, 1, 0, 1, 1) == 0u) &&
                   (physics_between(0, 1, 1, 0, 1, 0) == 0u) && (physics_between(0, 1, 1, 0, 0, 1) == 0u),
               "a turn from down round to right holds the other three quarters");
    check_that((physics_between(1, 0, -1, 0, 0, 1) == 1u) && (physics_between(1, 0, -1, 0, 0, -1) == 0u) &&
                   (physics_between(1, 0, -1, 0, -2, 0) == 0u),
               "a half turn holds one side");
    check_that((physics_between(1, 0, 2, 0, -1, 0) == 1u) && (physics_between(1, 0, 2, 0, 0, -1) == 1u) &&
                   (physics_between(1, 0, 2, 0, 3, 0) == 0u),
               "a whole turn holds each way but its own");
}

// the wide product over a fixed sequence of values of each size, with each shift
static void products_checked(void)
{
    embed_u64 state = 88172645463325252ULL;
    embed_u64 digest = 14695981039346656037ULL;
    for (unsigned int round = 0u; round < CHECK_PRODUCTS; round += 1u)
    {
        embed_i64 values[2];
        const unsigned int shift = 1u + (round % 63u);
        for (unsigned int at = 0u; at < 2u; at += 1u)
        {
            state ^= state << 13u;
            state ^= state >> 7u;
            state ^= state << 17u;
            // the product of the two fits 62 bits and the shift, and thus the answer fits 63 bits
            const unsigned int bits = 1u + (unsigned int)((state >> 8u) % ((62u + shift) / 2u));
            const embed_u64 size = state >> (64u - ((bits < 63u) ? bits : 63u));
            values[at] = ((state & 1ULL) != 0ULL) ? -(embed_i64)size : (embed_i64)size;
        }
        digest = (digest ^ (embed_u64)physics_scaled(values[0], values[1], shift)) * 1099511628211ULL;
    }
    check_that(digest == CHECK_PRODUCTS_DIGEST, "each of the products has the value of a product of 128 bits");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    scaled_checked();
    unit_checked();
    sine_checked();
    between_checked();
    products_checked();
    return check_ended();
}

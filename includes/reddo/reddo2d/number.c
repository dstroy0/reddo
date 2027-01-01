// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// number.c: the numbers of a game (number.h). Each sum, product and quotient is one operation of IEEE 754, and each
// helper comes from includes/base/arith. Thus each host gives the same bits. Two whole numbers stay whole where their
// result is below 2^62 in size
#include "number.h"

#include "base/arith/arith.h"
#include "embed_dispatch_layout.h"

// the size that each whole number is below, 2^62. A double holds it with no loss
#define NUMBER_WHOLE_MOST 4611686018427387904.0
// the size that a number with 16 bits of fraction goes up to, 2^37. A speed of a game times it fits 64 bits
#define NUMBER_FIXED_MOST 137438953472.0
#define NUMBER_FIXED_PARTS 65536
// the digits after the point that give a double back from its exponent form
#define NUMBER_DIGITS 16u

_Static_assert(EMBED_SIZEOF(Reddo2dNumber) == 16u, "a number has its 64 bits and its kind, with no bytes between");

Reddo2dNumber reddo2d_number_whole(embed_i64 value)
{
    return (Reddo2dNumber){.whole = value, .kind = REDDO2D_NUMBER_WHOLE};
}

Reddo2dNumber reddo2d_number_of(double value)
{
    const double kept = arith_clamp(value, -ARITH_F64_MAX, ARITH_F64_MAX);
    if ((arith_abs(kept) < NUMBER_WHOLE_MOST) && (arith_floor(kept) == kept))
    {
        // a whole double below 2^62 in size fits 64 bits with no loss
        return reddo2d_number_whole((embed_i64)kept);
    }
    return (Reddo2dNumber){.real = kept, .kind = REDDO2D_NUMBER_REAL};
}

Reddo2dNumber reddo2d_number_of_fixed(embed_i64 fixed)
{
    // the values of the callers are below 2^53, which a double holds
    return ((fixed % NUMBER_FIXED_PARTS) == 0) ? reddo2d_number_whole(fixed / NUMBER_FIXED_PARTS)
                                               : reddo2d_number_of((double)fixed / NUMBER_FIXED_PARTS);
}

double reddo2d_number_real(Reddo2dNumber number)
{
    // a whole number past 2^53 takes the nearest double
    return (number.kind == REDDO2D_NUMBER_WHOLE)  ? (double)number.whole
           : (number.kind == REDDO2D_NUMBER_REAL) ? number.real
                                                  : 0.0;
}

embed_i64 reddo2d_number_fixed(Reddo2dNumber number)
{
    const double kept = arith_clamp(reddo2d_number_real(number), -NUMBER_FIXED_MOST, NUMBER_FIXED_MOST);
    return (embed_i64)arith_round_whole(kept * NUMBER_FIXED_PARTS);
}

// whether both numbers are whole
static int number_wholes(Reddo2dNumber one, Reddo2dNumber other)
{
    return (one.kind | other.kind) == REDDO2D_NUMBER_WHOLE;
}

int reddo2d_number_compared(Reddo2dNumber one, Reddo2dNumber other)
{
    if (number_wholes(one, other))
    {
        return (one.whole > other.whole) - (one.whole < other.whole);
    }
    if ((one.kind > REDDO2D_NUMBER_REAL) || (other.kind > REDDO2D_NUMBER_REAL))
    {
        // a text or a pointer is the same as another one of its place alone
        return ((one.kind == other.kind) && (one.whole == other.whole)) ? 0 : ((one.kind < other.kind) ? -1 : 1);
    }
    // a number with a fraction is below 2^53 in size, and the nearest double of a whole number keeps its side of it
    const double left = reddo2d_number_real(one);
    const double right = reddo2d_number_real(other);
    return (left > right) - (left < right);
}

Reddo2dNumber reddo2d_number_sum(Reddo2dNumber one, Reddo2dNumber other)
{
    const double sum = reddo2d_number_real(one) + reddo2d_number_real(other);
    return (number_wholes(one, other) && (arith_abs(sum) < NUMBER_WHOLE_MOST))
               ? reddo2d_number_whole(one.whole + other.whole)
               : reddo2d_number_of(sum);
}

Reddo2dNumber reddo2d_number_product(Reddo2dNumber one, Reddo2dNumber other)
{
    const double product = reddo2d_number_real(one) * reddo2d_number_real(other);
    return (number_wholes(one, other) && (arith_abs(product) < NUMBER_WHOLE_MOST))
               ? reddo2d_number_whole(one.whole * other.whole)
               : reddo2d_number_of(product);
}

Reddo2dNumber reddo2d_number_quotient(Reddo2dNumber one, Reddo2dNumber other)
{
    if (reddo2d_number_compared(other, reddo2d_number_whole(0)) == 0)
    {
        return one;
    }
    if (number_wholes(one, other) && ((one.whole % other.whole) == 0))
    {
        return reddo2d_number_whole(one.whole / other.whole);
    }
    return reddo2d_number_of(reddo2d_number_real(one) / reddo2d_number_real(other));
}

// The rest of `size` divided by `by`, both above 0. Each step takes off the greatest product of `by` and a power of two
// that fits. That difference has no more bits than `size`, and thus no step rounds
static double number_rest(double size, double by)
{
    double rest = size;
    while (rest >= by)
    {
        int high = 0;
        int low = 0;
        (void)arith_frexp(rest, &high);
        (void)arith_frexp(by, &low);
        const int power = high - low;
        const double most = arith_ldexp(by, power);
        rest -= (most > rest) ? arith_ldexp(by, power - 1) : most;
    }
    return rest;
}

Reddo2dNumber reddo2d_number_rest(Reddo2dNumber one, Reddo2dNumber other)
{
    if (reddo2d_number_compared(other, reddo2d_number_whole(0)) == 0)
    {
        return one;
    }
    if (number_wholes(one, other))
    {
        return reddo2d_number_whole(one.whole % other.whole);
    }
    const double held = reddo2d_number_real(one);
    const double rest = number_rest(arith_abs(held), arith_abs(reddo2d_number_real(other)));
    return reddo2d_number_of((held < 0.0) ? -rest : rest);
}

Reddo2dNumber reddo2d_number_floor(Reddo2dNumber number)
{
    return (number.kind == REDDO2D_NUMBER_WHOLE) ? number : reddo2d_number_of(arith_floor(reddo2d_number_real(number)));
}

void reddo2d_number_put(VerbaLinea *out, Reddo2dNumber number)
{
    if (number.kind == REDDO2D_NUMBER_WHOLE)
    {
        mmgr_line_decimal_signed(out, number.whole);
        return;
    }
    const double value = reddo2d_number_real(number);
    const double size = arith_abs(value);
    const embed_bool below = (value < 0.0) ? EMBED_TRUE : EMBED_FALSE;
    if (size < NUMBER_WHOLE_MOST)
    {
        // a number with a fraction is below 2^53, and a hundred times of it fits 64 bits
        mmgr_line_ratio(out, below, (embed_u64)arith_round_whole(size * 100.0), 100u, 2u, 0u, EMBED_FALSE);
        return;
    }
    // The form is a digit, a point, NUMBER_DIGITS digits, an e, a plus and the power, which is 18 or more. The digits
    // go out with no point, and a 0 for each power past them
    char form[32];
    VerbaLinea line = mmgr_line_over(form, EMBED_SIZEOF(form));
    mmgr_line_exponent(&line, size, NUMBER_DIGITS, 0u, EMBED_FALSE);
    (void)mmgr_line_finish(&line);
    unsigned int power = 0u;
    for (const char *digit = form + 2u + NUMBER_DIGITS + 2u; *digit != '\0'; digit += 1u)
    {
        // a digit of the power is from 0 to 9
        power = (power * 10u) + (unsigned int)(*digit - '0');
    }
    mmgr_line_put(out, below ? "-" : "");
    mmgr_line_ch(out, form[0]);
    (void)mmgr_line_put_n(out, form + 2u, NUMBER_DIGITS);
    for (unsigned int at = NUMBER_DIGITS; at < power; at += 1u)
    {
        mmgr_line_ch(out, '0');
    }
}

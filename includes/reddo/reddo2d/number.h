// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// number.h: the number of a global variable of a game. It is a union of 64 bits. It holds a whole number or a
// double of IEEE 754, as the numbers of a script of RPG Maker do. A whole number has each of its digits, and a fraction
// has the 53 bits of a double. No number of a game has a bound of its own (number.c)
#ifndef REDDO2D_NUMBER_H
#define REDDO2D_NUMBER_H
#include "embed_types.h"
#include "verba_scribo/verba_linea.h"

// What a number holds. A whole number below 2^62 in size is always REDDO2D_NUMBER_WHOLE, and thus two numbers with the
// same value have the same bytes
#define REDDO2D_NUMBER_WHOLE 0u
#define REDDO2D_NUMBER_REAL 1u
// An element of an array can be the pointer to a struct. `whole` is then the place of the first number of the struct.
// No sum and no compare takes one, as the read of a game refuses it
#define REDDO2D_NUMBER_STRUCT 2u
// A variable can be a text. `whole` is then its place among the texts of the game. A sum takes it as 0, and it is the
// same as no number. The world compares two texts by their bytes
#define REDDO2D_NUMBER_TEXT 3u

// the bytes of a number as a text at most, with its terminator: a sign, the 309 digits of a double, and a fraction
#define REDDO2D_NUMBER_BYTES 320u

// The 64 bits of a number, and then which member of the union holds it. `kind` has 64 bits, and thus the record has no
// bytes between its members for a digest of the world to read
typedef struct
{
    union {
        embed_i64 whole;
        double real;
    };
    embed_u64 kind;
} Reddo2dNumber;

// The number of the double `value`. An infinity gives the greatest double of its sign
Reddo2dNumber reddo2d_number_of(double value);
// the number of the whole number `value`, which is below 2^62 in size
Reddo2dNumber reddo2d_number_whole(embed_i64 value);
// the number of the value `fixed` with 16 bits of fraction
Reddo2dNumber reddo2d_number_of_fixed(embed_i64 fixed);
// the double nearest to the number `number`
double reddo2d_number_real(Reddo2dNumber number);
// The number `number` with 16 bits of fraction, to its nearest. A number past 2^37 in size gives 2^37 with its sign
embed_i64 reddo2d_number_fixed(Reddo2dNumber number);

// -1 where `one` is below `other`, 0 where they are the same, and 1 where it is above
int reddo2d_number_compared(Reddo2dNumber one, Reddo2dNumber other);
Reddo2dNumber reddo2d_number_sum(Reddo2dNumber one, Reddo2dNumber other);
Reddo2dNumber reddo2d_number_product(Reddo2dNumber one, Reddo2dNumber other);
// `one` divided by `other`, and the rest of that division with the sign of `one`. A 0 as `other` gives `one` back
Reddo2dNumber reddo2d_number_quotient(Reddo2dNumber one, Reddo2dNumber other);
Reddo2dNumber reddo2d_number_rest(Reddo2dNumber one, Reddo2dNumber other);
// the greatest whole number at or below `number`
Reddo2dNumber reddo2d_number_floor(Reddo2dNumber number);

// The number `number` onto `out`. A whole number has no point, and any other has two digits after its point, rounded
void reddo2d_number_put(VerbaLinea *out, Reddo2dNumber number);

#endif

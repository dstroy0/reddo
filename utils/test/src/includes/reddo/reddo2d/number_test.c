// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// number_test.c: the check of the numbers that a rule works out and compares. A variable divides, takes the rest of a
// division, loses its fraction, and takes a number of chance. A condition asks for a number from a bound on, up to a
// bound, and for each other number. A variable of an instance and a global one give the same answers
#include "../../../../../../includes/reddo/reddo2d/world.h"
#include "../../../check/check.h"
#include "platform/platform.h"

static double s_cell[1u << 15u];
static Reddo2dGame s_game;
static Reddo2dWorld s_world;

#define CHECK_HEAD "game g\nglobal n 0\nglobal total 0\nobject it\nvariable it n 0\ninstance it 0 0\n"

// the length of a terminated text of the check, a few thousand bytes at most
static unsigned int length_of(const char *text)
{
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = 1u << 16u);
}

// the lines `lines` after the front of the check, read into s_game: the answer
static unsigned int read_of(const char *lines)
{
    static char text[4096];
    Reddo2dGameCounts counts;
    unsigned int refused = 0u;
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, CHECK_HEAD);
    mmgr_line_put(&line, lines);
    if ((mmgr_line_finish(&line) == 0u) ||
        (EMBED_CALL(reddo2d_game.counted, Reddo2dGameCfg, .text = text, .length = length_of(text),
                    .counts_out = &counts) != REDDO2D_READ) ||
        (EMBED_CALL(reddo2d_game.bytes, Reddo2dGameCfg, .counts = &counts) > EMBED_SIZEOF(s_cell)))
    {
        return REDDO2D_NO_CELL;
    }
    EMBED_CALL(reddo2d_game.laid, Reddo2dGameCfg, .counts = &counts, .cell = s_cell, .game = &s_game);
    return EMBED_CALL(reddo2d_game.read, Reddo2dGameCfg, .text = text, .length = length_of(text), .game = &s_game,
                      .owner = g_view_owner, .line_out = &refused);
}

// the game with the lines `lines` begun and taken on by `steps` steps: 1, or 0 for a refusal
static int ran(const char *lines, unsigned int steps)
{
    const int begins =
        (read_of(lines) == REDDO2D_READ) &&
        (EMBED_CALL(reddo2d_world.begun, Reddo2dWorldCfg, .world = &s_world, .game = &s_game) == REDDO2D_READ);
    for (unsigned int at = 0u; begins && (at < steps); at += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    }
    return begins;
}

// whether the global variable `n` and the variable `n` of the instance are both `number`
static int both_are(double number)
{
    return (reddo2d_number_fixed(s_world.global[0]) == (embed_i64)(number * 65536.0)) &&
           (EMBED_CALL(reddo2d_world.value, Reddo2dWorldCfg, .world_read = &s_world, .row = 0u,
                       .variable = REDDO2D_VARIABLE_OWN) == (embed_i32)(number * 65536.0));
}

// The number `from` changed by the verb `verb` in both variables, whether the answer is `number`
static int works(const char *from, const char *verb, double number)
{
    char lines[512];
    VerbaLinea line = mmgr_line_over(lines, EMBED_SIZEOF(lines));
    static const char *const owners[] = {"create.it global.n", "create.it self.n"};
    for (unsigned int at = 0u; at < 2u; at += 1u)
    {
        mmgr_line_put(&line, owners[at]);
        mmgr_line_put(&line, ".set(");
        mmgr_line_put(&line, from);
        mmgr_line_put(&line, ")\n");
        mmgr_line_put(&line, owners[at]);
        mmgr_line_put(&line, verb);
        mmgr_line_ch(&line, '\n');
    }
    return (mmgr_line_finish(&line) != 0u) && ran(lines, 1u) && both_are(number);
}

// whether `number` has the value `value`
static int number_is(Reddo2dNumber number, double value)
{
    return reddo2d_number_compared(number, reddo2d_number_of(value)) == 0;
}

// whether `number` goes out as `text`
static int number_said(Reddo2dNumber number, const char *text)
{
    char said[REDDO2D_NUMBER_BYTES];
    VerbaLinea line = mmgr_line_over(said, EMBED_SIZEOF(said));
    reddo2d_number_put(&line, number);
    return (mmgr_line_finish(&line) != 0u) &&
           EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = said, .other = text, .cap = EMBED_SIZEOF(said));
}

// The union of 64 bits. A whole number keeps each digit, and a fraction is a double. A number has no end of its range
static void unions_checked(void)
{
    const Reddo2dNumber most = reddo2d_number_whole(4611686018427387903LL);
    const Reddo2dNumber one = reddo2d_number_whole(1);
    const Reddo2dNumber half = reddo2d_number_of(0.5);
    const Reddo2dNumber great = reddo2d_number_of(1e300);
    const Reddo2dNumber past = reddo2d_number_whole(9007199254740993LL);
    check_that(
        (past.kind == REDDO2D_NUMBER_WHOLE) && number_said(past, "9007199254740993") &&
            number_said(reddo2d_number_sum(past, one), "9007199254740994") &&
            number_said(reddo2d_number_product(reddo2d_number_whole(3037000499LL), reddo2d_number_whole(-1000000007LL)),
                        "-3037000520259003493"),
        "a whole number has each of its digits past the 53 bits of a double");
    check_that((reddo2d_number_of(7.0).kind == REDDO2D_NUMBER_WHOLE) && (half.kind == REDDO2D_NUMBER_REAL) &&
                   (reddo2d_number_sum(half, half).kind == REDDO2D_NUMBER_WHOLE) &&
                   (reddo2d_number_sum(most, one).kind == REDDO2D_NUMBER_REAL),
               "a number is whole where it can be, and a double where it cannot");
    check_that((reddo2d_number_compared(past, reddo2d_number_whole(9007199254740992LL)) == 1) &&
                   (reddo2d_number_compared(half, one) == -1) && (reddo2d_number_compared(great, most) == 1) &&
                   (reddo2d_number_compared(reddo2d_number_product(great, reddo2d_number_whole(-1)), past) == -1),
               "numbers of both kinds compare");
    check_that(number_is(reddo2d_number_quotient(one, reddo2d_number_whole(3)), 1.0 / 3.0) &&
                   number_is(reddo2d_number_sum(reddo2d_number_of(0.1), reddo2d_number_of(0.2)), 0.30000000000000004) &&
                   number_is(reddo2d_number_rest(reddo2d_number_of(5.5), reddo2d_number_of(-2.0)), 1.5) &&
                   number_is(reddo2d_number_rest(reddo2d_number_of(-5.5), reddo2d_number_of(2.0)), -1.5) &&
                   number_is(reddo2d_number_rest(great, reddo2d_number_whole(7)), 1.0),
               "the fractions are those of IEEE 754, and the rest of a division has no error");
    check_that(number_is(reddo2d_number_rest(great, reddo2d_number_of(5e-324)), 0.0),
               "the rest by the least number of a double comes back");
    check_that(number_is(reddo2d_number_product(great, great), 1.7976931348623157e308) &&
                   number_is(reddo2d_number_floor(reddo2d_number_of(-2.5)), -3.0),
               "a product past a double stays at the greatest one");
    check_that(number_said(reddo2d_number_whole(-42), "-42") && number_said(reddo2d_number_of(3.14159), "3.14") &&
                   number_said(reddo2d_number_of(-0.5), "-0.50") &&
                   number_said(reddo2d_number_of(-1.5e19), "-15000000000000000000"),
               "a number goes out with no point, or with two digits after it");
}

static void works_checked(void)
{
    check_that(works("7", ".divide(2)", 3.5) && works("-7", ".divide(2)", -3.5) && works("6", ".divide(-3)", -2.0) &&
                   works("1", ".divide(0.25)", 4.0),
               "a variable divides, with a fraction and below 0");
    check_that(works("7", ".modulo(3)", 1.0) && works("-7", ".modulo(3)", -1.0) && works("7.5", ".modulo(2)", 1.5),
               "the rest of a division has the sign of the variable");
    check_that(works("7", ".divide(0)", 7.0) && works("7", ".modulo(0)", 7.0), "a division by 0 changes nothing");
    check_that(works("3.75", ".floor", 3.0) && works("-3.25", ".floor", -4.0) && works("-4", ".floor", -4.0) &&
                   works("5", ".floor", 5.0),
               "`floor` goes down to a whole number");
    check_that(works("5", ".random(9 9)", 9.0), "a number of chance from 9 to 9 is 9");
    check_that(ran("create global.n.set(2000000000)\ncreate global.n.divide(0.001)\n", 1u) &&
                   number_is(s_world.global[0], 2000000000000.0),
               "a global variable has no greatest number");
}

static void chances_checked(void)
{
    unsigned int seen[7] = {0u};
    int inside = ran("step global.n.random(-3 3)\nstep.it self.n.random(-3 3)\n", 0u);
    for (unsigned int at = 0u; inside && (at < 700u); at += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
        const embed_i64 whole = reddo2d_number_fixed(s_world.global[0]) / 65536;
        inside = (whole >= -3) && (whole <= 3) && ((whole * 65536) == reddo2d_number_fixed(s_world.global[0]));
        seen[inside ? (unsigned int)(whole + 3) : 0u] += 1u;
    }
    unsigned int least = 700u;
    for (unsigned int at = 0u; at < 7u; at += 1u)
    {
        least = (seen[at] < least) ? seen[at] : least;
    }
    check_that(inside && (least > 60u),
               "a number of chance is a whole one of its range, and each comes about as often");
    embed_i64 high = 0;
    embed_i64 low = 0;
    int fits = ran("step global.n.random(-99999999 99999999)\n", 0u);
    for (unsigned int at = 0u; fits && (at < 200u); at += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
        const embed_i64 whole = reddo2d_number_fixed(s_world.global[0]) / 65536;
        fits = (whole >= -99999999) && (whole <= 99999999);
        high = (whole > high) ? whole : high;
        low = (whole < low) ? whole : low;
    }
    check_that(fits && (high > 80000000) && (low < -80000000), "a wide range reaches near both of its ends");
}

// the first number of chance of a game whose numbers begin with `chance`
static embed_i64 first_of(unsigned int chance)
{
    const int begins = (read_of("create global.n.random(1 1000000)\n") == REDDO2D_READ) &&
                       (EMBED_CALL(reddo2d_world.begun, Reddo2dWorldCfg, .world = &s_world, .game = &s_game,
                                   .chance = chance) == REDDO2D_READ);
    return begins ? reddo2d_number_fixed(s_world.global[0]) : 0;
}

static void starts_checked(void)
{
    const embed_i64 one = first_of(77u);
    const embed_i64 next = first_of(79u);
    const embed_i64 again = first_of(77u);
    const embed_i64 none = first_of(0u);
    check_that((one != 0) && (one == again) && (one != next), "a game with the same start has the same numbers");
    check_that((none != 0) && (none == first_of(0u)), "and a game with no start has one of its own");
}

// whether the answer of the condition `condition` is `wanted` for the number `number` in both variables
static int asks(const char *number, const char *condition, int wanted)
{
    char lines[512];
    VerbaLinea line = mmgr_line_over(lines, EMBED_SIZEOF(lines));
    mmgr_line_put(&line, "create.it global.n.set(");
    mmgr_line_put(&line, number);
    mmgr_line_put(&line, ")\ncreate.it self.n.set(");
    mmgr_line_put(&line, number);
    mmgr_line_put(&line, ")\nstep.it global.n");
    mmgr_line_put(&line, condition);
    mmgr_line_put(&line, " global.total.add(1)\nstep.it self.n");
    mmgr_line_put(&line, condition);
    mmgr_line_put(&line, " global.total.add(1)\n");
    return (mmgr_line_finish(&line) != 0u) && ran(lines, 1u) &&
           (reddo2d_number_fixed(s_world.global[1]) == (wanted ? (embed_i64)2 * 65536 : 0));
}

static void conditions_checked(void)
{
    check_that(asks("4", ".at_least(5)", 0) && asks("5", ".at_least(5)", 1) && asks("6", ".at_least(5)", 1),
               "`at_least` holds from its number up");
    check_that(asks("4", ".at_most(5)", 1) && asks("5", ".at_most(5)", 1) && asks("6", ".at_most(5)", 0),
               "`at_most` holds up to its number");
    check_that(asks("4", ".not_equal(5)", 1) && asks("5", ".not_equal(5)", 0), "`not_equal` holds for each other one");
    check_that(
        ran("step it.number.at_least(1) global.total.add(1)\nstep it.number.at_least(2) global.total.add(10)\n", 1u) &&
            (reddo2d_number_fixed(s_world.global[1]) == 65536),
        "the count of the instances takes the conditions too");
}

static void refusals_checked(void)
{
    check_that((read_of("step global.n.random(5)\n") == REDDO2D_WORD_COUNT) &&
                   (read_of("step global.n.random(5 1)\n") == REDDO2D_RANGE) &&
                   (read_of("step.it self.n.random(1 2.5)\n") == REDDO2D_NUMBER) &&
                   (read_of("step.it self.n.random(1 40000)\n") != REDDO2D_READ) &&
                   (read_of("step.it self.n.floor(1)\n") == REDDO2D_WORD_COUNT) &&
                   (read_of("step.it self.sprite_index.floor\n") != REDDO2D_READ),
               "a chance needs two whole numbers in their order, and `floor` takes none");
    check_that((read_of("step global.n.at_least(5)\n") != REDDO2D_READ) &&
                   (read_of("step global.n.divide(5) global.total.add(1)\n") != REDDO2D_READ),
               "a condition is no action, and a division is no condition");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    unions_checked();
    works_checked();
    chances_checked();
    starts_checked();
    conditions_checked();
    refusals_checked();
    return check_ended();
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pose_points_test.c: the check of the turns of a pose from known points. Each turn and each angle comes near to that
// of arith in the double. A quarter of a turn is exact. An angle goes to its direction and back. Last are the values
// with no direction, and those that are no number
#include "../../../../../../includes/reddo/reddo2d/pose_points.h"
#include "../../../check/check.h"

// the most that a cosine or a sine of a turn inside two turns can be off, and the most of an angle in radians
#define CHECK_TURN_APART 1.0e-6
#define CHECK_ANGLE_APART 3.0e-7
#define CHECK_RADIANS (ARITH_PI / 180.0)

// the turns from -720 to 720 degrees against arith
static void turns_checked(void)
{
    double apart = 0.0;
    for (int at = -7200; at <= 7200; at += 1)
    {
        // a step of a tenth and a part of it, so that no turn is a point of the circle for long
        const float degrees = (float)at * 0.0999F;
        const PoseTurn turn = pose_turn_of(degrees);
        const double radians = (double)degrees * CHECK_RADIANS;
        apart = arith_max(apart, arith_abs((double)turn.cos - arith_cos(radians)));
        apart = arith_max(apart, arith_abs((double)turn.sin - arith_sin(radians)));
    }
    check_that(apart < CHECK_TURN_APART, "a cosine and a sine are near to those of arith");
    int exact = 1;
    for (int quarter = -8; quarter <= 8; quarter += 1)
    {
        static const float s_cosine[4] = {1.0F, 0.0F, -1.0F, 0.0F};
        const PoseTurn turn = pose_turn_of((float)quarter * 90.0F);
        const unsigned int at = (unsigned int)quarter & 3u;
        exact = exact && (turn.cos == s_cosine[at]) && (turn.sin == s_cosine[(at + 3u) & 3u]);
    }
    check_that(exact, "a quarter of a turn has a cosine and a sine of 0, 1 or -1");
}

// the angle of each direction of a circle against arith, and the way back
static void angles_checked(void)
{
    double apart = 0.0;
    double back = 0.0;
    double cosine_apart = 0.0;
    for (int at = -1799; at <= 1799; at += 1)
    {
        const double radians = (double)at * 0.1 * CHECK_RADIANS;
        const float across = (float)(arith_cos(radians) * 37.0);
        const float down = (float)(arith_sin(radians) * 37.0);
        const float angle = pose_angle_of(down, across);
        apart = arith_max(apart, arith_abs((double)angle - arith_atan2((double)down, (double)across)));
        const PoseTurn turn = pose_turn_of((float)((double)angle / CHECK_RADIANS));
        back = arith_max(back, arith_abs(((double)turn.cos * 37.0) - (double)across));
        back = arith_max(back, arith_abs(((double)turn.sin * 37.0) - (double)down));
    }
    for (int at = -1000; at <= 1000; at += 1)
    {
        const float cosine = (float)at * 0.001F;
        cosine_apart =
            arith_max(cosine_apart, arith_abs((double)pose_angle_of_cosine(cosine) - arith_acos((double)cosine)));
    }
    check_that(apart < CHECK_ANGLE_APART, "the angle of a direction is near to that of arith");
    check_that(back < 5.0e-5, "a direction of 37 pixels goes to its angle and back inside a part of a pixel");
    check_that(cosine_apart < 2.0 * CHECK_ANGLE_APART, "the angle of a cosine is near to that of arith");
    check_that((pose_angle_of_cosine(2.0F) == 0.0F) &&
                   (arith_abs((double)pose_angle_of_cosine(-2.0F) - ARITH_PI) < CHECK_ANGLE_APART),
               "a cosine past 1 or -1 is that bound");
}

// the axes, no direction, and values that are no number or are too large
static void bounds_checked(void)
{
    check_that((pose_angle_of(0.0F, 0.0F) == 0.0F) && (pose_angle_of(0.0F, 5.0F) == 0.0F) &&
                   (pose_angle_of(5.0F, 0.0F) == (float)(ARITH_PI / 2.0)) &&
                   (pose_angle_of(-5.0F, 0.0F) == -(float)(ARITH_PI / 2.0)) &&
                   (pose_angle_of(0.0F, -5.0F) == (float)ARITH_PI) && (pose_angle_of(-0.0F, -5.0F) == (float)ARITH_PI),
               "each axis has its angle, and no direction has 0");
    const float none = (float)arith_nan();
    const float most = (float)arith_infinity();
    const PoseTurn unknown = pose_turn_of(none);
    const PoseTurn past = pose_turn_of(most);
    check_that((unknown.cos >= -1.1F) && (unknown.cos <= 1.1F) && (past.sin >= -1.1F) && (past.sin <= 1.1F),
               "a turn that is no number, and one with no end, each give a turn");
    const float lost = pose_angle_of(none, 1.0F);
    check_that((lost != lost) || (arith_abs((double)lost) < 4.0),
               "a direction that is no number reads no place past the arc");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    turns_checked();
    angles_checked();
    bounds_checked();
    return check_ended();
}

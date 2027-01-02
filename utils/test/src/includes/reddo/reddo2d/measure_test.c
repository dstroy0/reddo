// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// measure_test.c: the check of the numbers of an animation (measure.h). A foot goes back 30 units while it stands. With
// a way of 30 units in the same time it does not slide, and with a way of 20 it slides 10. The gap of an animation is
// how far its end is from its start
#include "../../../../../../includes/reddo/reddo2d/measure.h"
#include "../../../check/check.h"
#include "base/arith/arith.h"
#include "cellularum_laboro/cellularum_laboro.h"

#define CHECK_CELL_DOUBLES (1u << 16u)

static double s_cell[CHECK_CELL_DOUBLES];
static Reddo2dSkeleton s_skeleton;
static Reddo2dMeasure s_measure;

// The foot stands for the first half second and goes back from 15 to -15. It is 10 over the ground for the second half
// second, on its way ahead. `right` takes a way of 30 units in each half second, and `slow` takes 20. `turned` ends 5
// units from its start, and `still` has one key
static const char s_text[] = "skeleton walker\nbone root\nbone root.foot length 4\n"
                             "animation step\ntime 0\nroot.foot.translate(px 15 0)\ntime 0.5\n"
                             "root.foot.translate(px -15 0)\ntime 0.51\nroot.foot.translate(px -15 -10)\ntime 0.99\n"
                             "root.foot.translate(px 15 -10)\ntime 1\nroot.foot.translate(px 15 0)\nend\n"
                             "animation right\ntime 0\nroot.translatex(0)\ntime 1\nroot.translatex(60)\nend\n"
                             "animation slow\ntime 0\nroot.translatex(0)\ntime 1\nroot.translatex(40)\nend\n"
                             "animation away\ntime 0\nroot.translate(px 0 0)\ntime 1\nroot.translate(px 3 4)\nend\n"
                             "animation still\ntime 0\nroot.translatex(7)\nend\n";

#define CHECK_STEP 0u
#define CHECK_RIGHT 1u
#define CHECK_SLOW 2u
#define CHECK_AWAY 3u
#define CHECK_STILL 4u
#define CHECK_FOOT 1u

static int reads(void)
{
    Reddo2dSkeletonCounts counts;
    unsigned int line = 0u;
    // the text is under a kilobyte
    const unsigned int length = (unsigned int)(EMBED_SIZEOF(s_text) - 1u);
    if ((EMBED_CALL(reddo2d_skeleton.counted, Reddo2dSkeletonCfg, .text = s_text, .length = length,
                    .counts_out = &counts) != REDDO2D_READ) ||
        (EMBED_CALL(reddo2d_skeleton.bytes, Reddo2dSkeletonCfg, .counts = &counts) > EMBED_SIZEOF(s_cell)))
    {
        return 0;
    }
    EMBED_CALL(reddo2d_skeleton.laid, Reddo2dSkeletonCfg, .counts = &counts, .cell = s_cell, .skeleton = &s_skeleton);
    return EMBED_CALL(reddo2d_skeleton.read, Reddo2dSkeletonCfg, .text = s_text, .length = length,
                      .skeleton = &s_skeleton, .owner = g_view_owner, .line_out = &line) == REDDO2D_READ;
}

// the measure of the animation `animation` with the way `way` and the foot `foot`
static unsigned int measured(unsigned int animation, unsigned int way, unsigned int foot, unsigned int feet)
{
    return EMBED_CALL(reddo2d_measure.measured, Reddo2dMeasureCfg, .skeleton_read = &s_skeleton, .animation = animation,
                      .way = way, .feet_read = &foot, .feet = feet, .measure_out = &s_measure, .owner = g_view_owner);
}

static int near(float value, float other, float within)
{
    return arith_abs_f32(value - other) <= within;
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_that(reads(), "the skeleton of the check reads");
    check_that((measured(CHECK_STEP, CHECK_RIGHT, CHECK_FOOT, 1u) == REDDO2D_READ) && (s_measure.slide < 0.5f) &&
                   near(s_measure.gap, 0.0f, 0.001f),
               "a foot that goes back at the speed of the way does not slide");
    check_that(near(s_measure.air, 0.5f, 0.02f), "the part of the time with no foot on the ground is a half");
    check_that((measured(CHECK_STEP, CHECK_SLOW, CHECK_FOOT, 1u) == REDDO2D_READ) && near(s_measure.slide, 10.0f, 0.5f),
               "a foot that goes back faster than the way slides by the rest");
    check_that((measured(CHECK_STEP, REDDO2D_NONE, CHECK_FOOT, 1u) == REDDO2D_READ) &&
                   near(s_measure.slide, 30.0f, 0.5f),
               "with no way, a foot slides the whole way of its stand");
    check_that((measured(CHECK_AWAY, REDDO2D_NONE, CHECK_FOOT, 0u) == REDDO2D_READ) &&
                   near(s_measure.gap, 5.0f, 0.001f) && near(s_measure.slide, 0.0f, 0.0f),
               "the gap is how far the end of an animation is from its start");
    check_that((measured(CHECK_STILL, REDDO2D_NONE, CHECK_FOOT, 1u) == REDDO2D_READ) &&
                   near(s_measure.gap, 0.0f, 0.0f) && near(s_measure.slide, 0.0f, 0.0f),
               "an animation of one pose has no gap and no slide");
    check_that((measured(CHECK_STILL + 1u, REDDO2D_NONE, CHECK_FOOT, 1u) == REDDO2D_RANGE) &&
                   (measured(CHECK_STEP, REDDO2D_NONE, 9u, 1u) == REDDO2D_RANGE) &&
                   (measured(CHECK_STEP, REDDO2D_NONE, CHECK_FOOT, REDDO2D_MEASURE_FEET + 1u) == REDDO2D_RANGE),
               "an animation, a bone and a count past the table refuse");
    return check_ended();
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// joint_test.c: the check of the range of the joints of a person (joint.h). An arm goes out, up and ahead, and it does
// not go across the face or far back. A knee bends to the back alone. The shoulders turn 30 degrees against the hips
#include "../../../../../../includes/reddo/reddo2d/joint.h"
#include "../../../check/check.h"
#include "base/arith/arith.h"
#include "cellularum_laboro/cellularum_laboro.h"

#define CHECK_CELL_DOUBLES (1u << 16u)

static double s_cell[CHECK_CELL_DOUBLES];
static Reddo2dSkeleton s_skeleton;
static Reddo2dJointOver s_overs[REDDO2D_JOINT_OVERS];
static unsigned int s_count;

// A body with its limbs on two bars, which all go straight down. The left side of the page is the right side of the
// body. Each animation has one pose
static const char s_text[] =
    "skeleton body\nbone r\nbone r.hips y -50\nbone r.hips.trunk rotation -90 length 40\nbone r.hips.trunk.head x 40\n"
    "bone r.hips.trunk.head.turn bar true\n"
    "bone r.hips.trunk.bar x 40 rotation 90 length 10 bar true\nbone r.hips.trunk.bar.twist bar true\n"
    "bone r.hips.trunk.bar.arm x -10 rotation 90 length 20\nbone r.hips.trunk.bar.arm.out bar true\n"
    "bone r.hips.trunk.bar.arm.low x 20 length 20\n"
    "bone r.hips.trunk.bar.other x 10 rotation 90 length 20\nbone r.hips.trunk.bar.other.low x 20 length 20\n"
    "bone r.hips.line length 5 bar true\nbone r.hips.line.twist bar true\n"
    "bone r.hips.line.leg x -5 rotation 90 length 25\nbone r.hips.line.leg.low x 25 length 25\n"
    "bone r.hips.line.last x 5 rotation 90 length 25\nbone r.hips.line.last.low x 25 length 25\nbone r.aim\n"
    "ik a bones r.hips.trunk.bar.arm r.hips.trunk.bar.arm.low target r.aim mix 0\n"
    "ik b bones r.hips.trunk.bar.other r.hips.trunk.bar.other.low target r.aim mix 0\n"
    "ik c bones r.hips.line.leg r.hips.line.leg.low target r.aim mix 0\n"
    "ik d bones r.hips.line.last r.hips.line.last.low target r.aim mix 0\n"
    "animation still\ntime 0\nr.hips.trunk.bar.arm.rotate(deg 0)\nend\n"
    "animation out\ntime 0\nr.hips.trunk.bar.arm.rotate(deg 90)\nend\n"
    "animation up\ntime 0\nr.hips.trunk.bar.arm.rotate(deg 190)\nend\n"
    "animation across\ntime 0\nr.hips.trunk.bar.arm.rotate(deg -90)\nend\n"
    "animation face\ntime 0\nr.hips.trunk.bar.arm.rotate(deg 0)\ntime 1\nr.hips.trunk.bar.arm.rotate(deg 250)\nend\n"
    "animation ahead yaw 90\ntime 0\nr.hips.trunk.bar.arm.rotate(deg -170)\nend\n"
    "animation back yaw 90\ntime 0\nr.hips.trunk.bar.arm.rotate(deg 90)\nend\n"
    "animation sits yaw 90\ntime 0\nr.hips.line.leg.rotate(deg -90)\nr.hips.line.leg.low.rotate(deg 90)\nend\n"
    "animation breaks yaw 90\ntime 0\nr.hips.line.leg.low.rotate(deg -60)\nend\n"
    "animation winds\ntime 0\nr.hips.trunk.bar.twist.rotate(deg 20)\nr.hips.line.twist.rotate(deg -5)\nend\n"
    "animation wrings\ntime 0\nr.hips.trunk.bar.twist.rotate(deg 50)\nr.hips.line.twist.rotate(deg -10)\nend\n"
    "animation looks\ntime 0\nr.hips.trunk.head.turn.rotate(deg 95)\nend\n"
    "animation owl\ntime 0\nr.hips.trunk.head.turn.rotate(deg 130)\nend\n"
    "animation reaches\ntime 0\nr.hips.trunk.bar.arm.out.rotate(deg 80)\nend\n"
    "animation reaches_back\ntime 0\nr.hips.trunk.bar.arm.out.rotate(deg -80)\nend\n"
    // the chest turns with the arm, and the arm is then not across it
    "animation turned yaw 90\ntime 0\nr.hips.trunk.bar.arm.rotate(deg 75)\nr.hips.trunk.bar.twist.rotate(deg "
    "28)\nend\n";

static int reads(void)
{
    Reddo2dSkeletonCounts counts;
    unsigned int line = 0u;
    // the text is a few kilobytes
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

// How far the joint of the kind `kind` goes past its range in the animation `name`, 0 for one in its range, and -1 for
// a refusal
static float past(const char *name, unsigned int kind)
{
    const unsigned int place =
        EMBED_CALL(reddo2d_skeleton.found, Reddo2dSkeletonCfg, .skeleton_read = &s_skeleton, .name = name);
    if (EMBED_CALL(reddo2d_joint.measured, Reddo2dJointCfg, .skeleton_read = &s_skeleton,
                   .animation = REDDO2D_SKELETON_INDEX(place), .overs_out = s_overs, .count_out = &s_count,
                   .owner = g_view_owner) != REDDO2D_READ)
    {
        return -1.0f;
    }
    float most = 0.0f;
    for (unsigned int at = 0u; at < s_count; at += 1u)
    {
        most = (s_overs[at].kind == kind) ? arith_max_f32(most, s_overs[at].degrees) : most;
    }
    return most;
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
    check_that(reads(), "the body of the check reads");
    check_that((past("still", REDDO2D_JOINT_SHOULDER) == 0.0f) && (s_count == 0u),
               "a body that stands is in its range");
    check_that((past("out", REDDO2D_JOINT_SHOULDER) == 0.0f) && (past("up", REDDO2D_JOINT_SHOULDER) == 0.0f) &&
                   (past("ahead", REDDO2D_JOINT_SHOULDER) == 0.0f),
               "an arm goes out, up and ahead");
    check_that(near(past("across", REDDO2D_JOINT_SHOULDER), 45.0f, 1.0f),
               "an arm straight across the body goes 45 degrees past its range");
    check_that((past("face", REDDO2D_JOINT_SHOULDER) > 40.0f) && (s_overs[0].time > 0.8),
               "an arm that goes over the head and across the face goes past its range after the top");
    check_that(near(past("back", REDDO2D_JOINT_SHOULDER), 30.0f, 1.0f),
               "an arm goes 60 degrees to the back and no more");
    check_that((past("sits", REDDO2D_JOINT_KNEE) == 0.0f) && (past("sits", REDDO2D_JOINT_HIP) == 0.0f),
               "a person sits");
    check_that(near(past("breaks", REDDO2D_JOINT_KNEE), 50.0f, 1.0f), "a knee does not bend to the front");
    check_that((past("winds", REDDO2D_JOINT_TWIST) == 0.0f) && near(past("wrings", REDDO2D_JOINT_TWIST), 30.0f, 1.0f),
               "the shoulders turn 30 degrees against the hips, and no more");
    check_that(past("turned", REDDO2D_JOINT_SHOULDER) < past("back", REDDO2D_JOINT_SHOULDER),
               "the chest takes an arm further to the back");
    check_that((past("looks", REDDO2D_JOINT_NECK) == 0.0f) && near(past("owl", REDDO2D_JOINT_NECK), 30.0f, 1.0f),
               "a neck turns past 90 degrees, and it does not turn as that of an owl");
    check_that((past("reaches", REDDO2D_JOINT_SHOULDER) == 0.0f) &&
                   near(past("reaches_back", REDDO2D_JOINT_SHOULDER), 20.0f, 1.0f),
               "an arm that goes out of the plane reaches ahead, and it does not go as far to the back");
    return check_ended();
}

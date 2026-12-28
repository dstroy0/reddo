// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pose_transform_test.c: the check of the maps of a transform constraint, as Spine 4.3 gives them. A map takes a
// property of the target to a property of the bone, with an offset of each, a scale and a bound. The target and the
// bone each go by their parent or by the world. The formulas of its runtimes give each number of
// the check
#include "../../../../../../includes/reddo/reddo2d/pose.h"
#include "../../../../../../includes/reddo/reddo2d/pose_range.h"
#include "../../../check/check.h"
#include "base/arith/arith.h"
#include "platform/platform.h"

// the cell of the tables of the check, at the alignment of a double
#define CHECK_CELL_DOUBLES (1u << 16u)
static double s_cell[CHECK_CELL_DOUBLES];
static Reddo2dSkeleton s_skeleton;
static Reddo2dPose s_pose;

// The places of the bones of the check: the bone that follows the lead, and one under a bone with a quarter turn
#define CHECK_FOLLOW 2u
#define CHECK_TURNED 4u

// the text of a check with the keys `keys_` of its transform constraint on the bone `bone_`
#define CHECK_TEXT(bone_, keys_)                                                                                       \
    "skeleton mapped\n"                                                                                                \
    "bone root\n"                                                                                                      \
    "bone root.lead x 10 y 5 rotation 30 scaleX 2\n"                                                                   \
    "bone root.follow x 1 y 1\n"                                                                                       \
    "bone root.turn rotation 90\n"                                                                                     \
    "bone root.turn.under x 4\n"                                                                                       \
    "transform map bones " bone_ " target root.lead " keys_ "\n"

// The text `text` read into the skeleton. The answer is the answer of the read
static unsigned int read_of(const char *text)
{
    const unsigned int length = (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = 4096u);
    Reddo2dSkeletonCounts counts;
    unsigned int line = 0u;
    const unsigned int counted =
        EMBED_CALL(reddo2d_skeleton.counted, Reddo2dSkeletonCfg, .text = text, .length = length, .counts_out = &counts);
    if (counted != REDDO2D_READ)
    {
        return counted;
    }
    if (EMBED_CALL(reddo2d_skeleton.bytes, Reddo2dSkeletonCfg, .counts = &counts) > EMBED_SIZEOF(s_cell))
    {
        return REDDO2D_NO_CELL;
    }
    EMBED_CALL(reddo2d_skeleton.laid, Reddo2dSkeletonCfg, .counts = &counts, .cell = s_cell, .skeleton = &s_skeleton);
    return EMBED_CALL(reddo2d_skeleton.read, Reddo2dSkeletonCfg, .text = text, .length = length,
                      .skeleton = &s_skeleton, .owner = g_view_owner, .line_out = &line);
}

static int near(float value, float other)
{
    return arith_abs_f32(value - other) < 0.001f;
}

// the setup pose of the text `text` in the world. 1 where the text reads
static int posed(const char *text)
{
    const int read = read_of(text) == REDDO2D_READ;
    if (read)
    {
        EMBED_CALL(reddo2d_pose.setup, Reddo2dPoseCfg, .skeleton_read = &s_skeleton, .pose = &s_pose,
                   .skin = REDDO2D_NONE);
        EMBED_CALL(reddo2d_pose.world, Reddo2dPoseCfg, .pose = &s_pose);
    }
    return read;
}

// the maps that read the target in its parent and move the bone in its parent
static void local_checked(void)
{
    const Reddo2dPoseValues *const follow = &s_pose.bones[CHECK_FOLLOW].applied;
    check_that(posed(CHECK_TEXT("root.follow", "local true rotate.x \"0 0 100 1\"")) && near(follow->x, 30.0f) &&
                   near(follow->y, 1.0f) && near(follow->rotation, 0.0f) && near(follow->scale_x, 1.0f),
               "a map of the turn to x moves x alone");
    check_that(posed(CHECK_TEXT("root.follow", "local true rotate.x \"10 5 100 2\"")) && near(follow->x, 45.0f),
               "a map has an offset of each property, and a scale");
    check_that(
        posed(CHECK_TEXT("root.follow", "local true clamp true rotate.x \"0 0 20 1\"")) && near(follow->x, 20.0f) &&
            posed(CHECK_TEXT("root.follow", "local true clamp true rotate.x \"0 0 -20 1\"")) && near(follow->x, 0.0f) &&
            posed(CHECK_TEXT("root.follow", "local true rotate.x \"0 0 20 1\"")) && near(follow->x, 30.0f),
        "clamp keeps the value between the offset and the bound");
    check_that(posed(CHECK_TEXT("root.follow", "local true relative true mixY 0.5 rotate.y \"0 0 1 1\"")) &&
                   near(follow->y, 16.0f),
               "with relative the value goes onto that of the bone, by its mix");
    check_that(posed(CHECK_TEXT("root.follow", "local true scaleX.scaleY \"1 1 5 1\" scaleX.rotate \"0 0 1 10\"")) &&
                   near(follow->scale_y, 2.0f) && near(follow->scale_x, 1.0f) && near(follow->rotation, 20.0f),
               "one property goes to two others");
    check_that(posed(CHECK_TEXT("root.follow", "local true x 3 x.x \"0 0 1 1\"")) && near(follow->x, 13.0f),
               "the offset of the constraint goes onto the property of the target");
}

// the maps that read the target in the world or move the bone in the world
static void world_checked(void)
{
    const Reddo2dPoseBone *const follow = &s_pose.bones[CHECK_FOLLOW];
    const Reddo2dPoseBone *const under = &s_pose.bones[CHECK_TURNED];
    check_that(posed(CHECK_TEXT("root.follow", "rotate.x \"-360 0 100 0.1\"")) && near(follow->world_x, 3.0f) &&
                   near(follow->world_y, 1.0f),
               "a turn in the world goes from 0 down to -360");
    check_that(posed(CHECK_TEXT("root.turn.under", "local true localTarget false x.x \"0 0 1 1\"")) &&
                   near(under->world_x, 10.0f) && near(under->world_y, 4.0f),
               "a target in its parent moves a bone in the world");
    check_that(posed(CHECK_TEXT("root.turn.under", "local true x.x \"0 0 1 1\"")) && near(under->world_x, 0.0f) &&
                   near(under->world_y, 10.0f),
               "the bone goes by its parent as its target does, where the text does not say");
    // the pose of an editor and of a bake stands at the place that the text gives
    const int placed = read_of(CHECK_TEXT("root.follow", "x.x \"0 20 80 1\" y.y \"0 0 80 2\"")) == REDDO2D_READ;
    EMBED_CALL(reddo2d_pose.setup, Reddo2dPoseCfg, .skeleton_read = &s_skeleton, .pose = &s_pose, .skin = REDDO2D_NONE,
               .x = 100.0f, .y = 200.0f);
    EMBED_CALL(reddo2d_pose.world, Reddo2dPoseCfg, .pose = &s_pose);
    check_that(placed && near(follow->world_x, 130.0f) && near(follow->world_y, 210.0f),
               "a map of a place in the world goes from the place of the pose");
    check_that(posed(CHECK_TEXT("root.follow", "mixX 0 mixY 0")) && near(follow->applied.rotation, 30.0f) &&
                   near(follow->applied.scale_x, 2.0f) && near(follow->applied.x, 1.0f),
               "with no map each property goes to itself");
}

static float s_lines[64][REDDO2D_RANGE_NUMBERS];

// the count of the lines of the range of the constraint of the text `text`
static unsigned int ranged(const char *text)
{
    return posed(text) ? EMBED_CALL(reddo2d_range.lines, Reddo2dRangeCfg, .pose_read = &s_pose, .constraint = 0u,
                                    .lines_out = s_lines, .room = 64u)
                       : 0u;
}

static int line_is(unsigned int at, float x0, float y0, float x1, float y1)
{
    return near(s_lines[at][0], x0) && near(s_lines[at][1], y0) && near(s_lines[at][2], x1) && near(s_lines[at][3], y1);
}

// the lines that the editor draws for a constraint with Clamp
static void ranges_checked(void)
{
    check_that(ranged(CHECK_TEXT("root.follow", "local true rotate.x \"0 0 20 1\"")) == 0u,
               "a transform with no clamp has no range");
    check_that((ranged(CHECK_TEXT("root.follow", "local true clamp true rotate.x \"0 0 20 1\"")) == 1u) &&
                   line_is(0u, 0.0f, 1.0f, 20.0f, 1.0f),
               "the range of x is a line through the bone");
    check_that((ranged(CHECK_TEXT("root.turn.under", "local true clamp true x.x \"0 0 20 1\"")) == 1u) &&
                   line_is(0u, 0.0f, 0.0f, 0.0f, 20.0f),
               "a range in the parent turns with the parent");
    check_that((ranged(CHECK_TEXT("root.follow", "clamp true x.x \"0 2 20 1\" y.y \"0 3 9 1\"")) == 4u) &&
                   line_is(0u, 2.0f, 3.0f, 20.0f, 3.0f) && line_is(1u, 20.0f, 3.0f, 20.0f, 9.0f) &&
                   line_is(3u, 2.0f, 9.0f, 2.0f, 3.0f),
               "the ranges of x and y are a box");
    check_that((ranged(CHECK_TEXT("root.follow", "local true clamp true relative true x.x \"0 0 4 1\"")) == 1u) &&
                   line_is(0u, 1.0f, 1.0f, 5.0f, 1.0f),
               "an additive range begins at the place of the bone before the constraint");
    const unsigned int turned = ranged(CHECK_TEXT("root.follow", "local true clamp true rotate.rotate \"0 0 90 1\""));
    check_that((turned == REDDO2D_RANGE_TURN) && line_is(0u, 1.0f, 1.0f, 21.0f, 1.0f) &&
                   line_is(turned - 1u, 1.0f, 21.0f, 1.0f, 1.0f),
               "the range of a turn is an arc with a line to each end");
    check_that(ranged(CHECK_TEXT("root.follow", "local true clamp true rotate.rotate \"0 0 360 1\"")) ==
                   (REDDO2D_RANGE_TURN - 2u),
               "a whole turn is a circle");
    check_that(ranged(CHECK_TEXT("root.follow", "local true clamp true rotate.scaleX \"0 0 2 1\"")) == 0u,
               "a scale has no lines");
}

static void refusals_checked(void)
{
    check_that(read_of(CHECK_TEXT("root.follow", "rotate.x \"0 0 1\"")) == REDDO2D_WORD_COUNT,
               "a map has four numbers");
    check_that(read_of(CHECK_TEXT("root.follow", "rotate.x \"0 0 1 one\"")) == REDDO2D_NUMBER,
               "each of them is a number");
    check_that(read_of(CHECK_TEXT("root.follow", "rotate.x \"0 0 1 1\" rotate.x \"0 0 1 1\"")) == REDDO2D_TWICE,
               "a pair of properties has one map");
    check_that(read_of(CHECK_TEXT("root.follow", "mixX 0 rotate.z \"0 0 1 1\"")) == REDDO2D_UNKNOWN,
               "a map names two properties");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(1u << 26u);
    local_checked();
    world_checked();
    ranges_checked();
    refusals_checked();
    return check_ended();
}

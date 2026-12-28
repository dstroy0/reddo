// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// edit_constrained_test.c: the constrained local axes of the tools. The numbers are those that the constraints leave a
// bone, and a change of them goes back through the constraints into the statement
#include "../../../../../../includes/reddo/reddo2d/edit.h"
#include "../../../check/check.h"
#include "base/arith/arith.h"

// the cell of the tables of the check, at the alignment of a double
#define CHECK_CELL_DOUBLES (1u << 16u)
static double s_cell[CHECK_CELL_DOUBLES];
static Reddo2dSkeleton s_skeleton;
static Reddo2dPose s_pose;

// The bones of the check. The first one goes halfway to the goal in its place across and in its turn. The next takes
// both whole. The last stands under a bone that turns by 45 degrees, and its place across in the world is that of the
// goal. The free bone has no constraint
static const char s_arm[] = "skeleton tied\n"
                            "bone root x 10 y 20\n"
                            "bone root.goal x 40 rotation 80\n"
                            "bone root.half x 10 rotation 20 length 10\n"
                            "bone root.whole x 20 y 4 rotation 20 length 10\n"
                            "bone root.slant rotation 45\n"
                            "bone root.slant.tied x 10 length 5\n"
                            "bone root.free x 5 rotation 30 length 5\n"
                            "transform part bones root.half target root.goal mixRotate 0.5 mixX 0.5 mixY 0 mixScaleX 0 "
                            "mixScaleY 0 mixShearY 0\n"
                            "transform all bones root.whole target root.goal mixRotate 1 mixX 1 mixY 0 mixScaleX 0 "
                            "mixScaleY 0 mixShearY 0\n"
                            "transform across bones root.slant.tied target root.goal mixRotate 0 mixX 1 mixY 0 "
                            "mixScaleX 0 mixScaleY 0 mixShearY 0\n";

// the length of a terminated text of the check, a few hundred bytes at most
static unsigned int length_of(const char *text)
{
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = 4096u);
}

// the bones of the check read, and their setup pose put in the world. 1 where the text reads
static int posed(void)
{
    Reddo2dSkeletonCounts counts;
    unsigned int line = 0u;
    if ((EMBED_CALL(reddo2d_skeleton.counted, Reddo2dSkeletonCfg, .text = s_arm, .length = length_of(s_arm),
                    .counts_out = &counts) != REDDO2D_READ) ||
        (EMBED_CALL(reddo2d_skeleton.bytes, Reddo2dSkeletonCfg, .counts = &counts) > EMBED_SIZEOF(s_cell)))
    {
        return 0;
    }
    EMBED_CALL(reddo2d_skeleton.laid, Reddo2dSkeletonCfg, .counts = &counts, .cell = s_cell, .skeleton = &s_skeleton);
    if (EMBED_CALL(reddo2d_skeleton.read, Reddo2dSkeletonCfg, .text = s_arm, .length = length_of(s_arm),
                   .skeleton = &s_skeleton, .owner = g_view_owner, .line_out = &line) != REDDO2D_READ)
    {
        return 0;
    }
    EMBED_CALL(reddo2d_pose.setup, Reddo2dPoseCfg, .skeleton_read = &s_skeleton, .pose = &s_pose, .skin = REDDO2D_NONE);
    EMBED_CALL(reddo2d_pose.world, Reddo2dPoseCfg, .pose = &s_pose);
    return 1;
}

// the place of the bone `name` in the table of the skeleton
static unsigned int bone_of(const char *name)
{
    return REDDO2D_SKELETON_INDEX(
        EMBED_CALL(reddo2d_skeleton.found, Reddo2dSkeletonCfg, .skeleton_read = &s_skeleton, .name = name));
}

// whether two numbers are within a hundredth of each other
static int near(float one, float other)
{
    return arith_abs_f32(one - other) < 0.01f;
}

// a drag of the bone `name` with `tool` in the axes Constrained, begun at the origin of the bone
static Reddo2dEditDrag begun(const char *name, unsigned int tool)
{
    Reddo2dEditDrag drag;
    const unsigned int bone = bone_of(name);
    EMBED_CALL(reddo2d_edit.begun, Reddo2dEditCfg, .pose_read = &s_pose, .bone = bone, .tool = tool,
               .axes = REDDO2D_AXES_CONSTRAINED, .x = s_pose.bones[bone].world_x, .y = s_pose.bones[bone].world_y,
               .drag = &drag, .owner = g_view_owner);
    return drag;
}

// the numbers of `tool` on the bone `name` in `axes` into `value`
static void numbers_read(const char *name, unsigned int tool, unsigned int axes, float *value)
{
    Reddo2dEditDrag drag = begun(name, tool);
    (void)EMBED_CALL(reddo2d_edit_values.read, Reddo2dEditCfg, .pose_read = &s_pose, .drag = &drag, .tool = tool,
                     .axes = axes, .transform_out = value);
}

// the number `number` put on the bone `name` as the number `at` of `tool`, with the new values into `values`
static unsigned int number_put(const char *name, unsigned int tool, unsigned int at, float number,
                               Reddo2dPoseValues *values)
{
    Reddo2dEditDrag drag = begun(name, tool);
    return EMBED_CALL(reddo2d_edit_values.put, Reddo2dEditCfg, .pose_read = &s_pose, .drag = &drag, .tool = tool,
                      .axes = REDDO2D_AXES_CONSTRAINED, .options = at, .x = number, .values_out = values);
}

// a move of the bone `name` by `across` and `down` with Translate, with the new values into `values`
static unsigned int bone_moved(const char *name, float across, float down, Reddo2dPoseValues *values)
{
    Reddo2dEditDrag drag = begun(name, REDDO2D_TOOL_TRANSLATE);
    return EMBED_CALL(reddo2d_edit.moved, Reddo2dEditCfg, .drag = &drag, .x = drag.from_x + across,
                      .y = drag.from_y + down, .grip = 1.0f, .values_out = values);
}

// the values `values` put on the bone `name`, and the pose in the world again
static void bone_put(const char *name, Reddo2dPoseValues values)
{
    s_pose.bones[bone_of(name)].local = values;
    EMBED_CALL(reddo2d_pose.world, Reddo2dPoseCfg, .pose = &s_pose);
}

static void part_checked(void)
{
    float value[2];
    numbers_read("root.half", REDDO2D_TOOL_ROTATE, REDDO2D_AXES_CONSTRAINED, value);
    float local[2];
    numbers_read("root.half", REDDO2D_TOOL_ROTATE, REDDO2D_AXES_LOCAL, local);
    check_that(near(value[0], 50.0f) && near(local[0], 20.0f),
               "Constrained shows the turn that the constraints leave, and Local that of the statement");
    Reddo2dPoseValues values;
    check_that(
        (number_put("root.half", REDDO2D_TOOL_ROTATE, 0u, 60.0f, &values) == REDDO2D_EDIT_BIT(REDDO2D_BONE_ROTATION)) &&
            near(values.rotation, 40.0f),
        "with a mix of a half, 10 degrees more take 20 degrees in the statement");
    bone_put("root.half", values);
    numbers_read("root.half", REDDO2D_TOOL_ROTATE, REDDO2D_AXES_CONSTRAINED, value);
    check_that(near(value[0], 60.0f), "the bone then has the typed turn");
    (void)posed();
    const unsigned int half = bone_of("root.half");
    const float from[2] = {s_pose.bones[half].world_x, s_pose.bones[half].world_y};
    check_that((bone_moved("root.half", 4.0f, 6.0f, &values) ==
                (REDDO2D_EDIT_BIT(REDDO2D_BONE_X) | REDDO2D_EDIT_BIT(REDDO2D_BONE_Y))) &&
                   near(values.x, 18.0f) && near(values.y, 6.0f),
               "a drag across takes twice its way in the statement, and the way down is free");
    bone_put("root.half", values);
    check_that(near(s_pose.bones[half].world_x, from[0] + 4.0f) && near(s_pose.bones[half].world_y, from[1] + 6.0f),
               "the bone stays under the pointer");
    (void)posed();
    (void)number_put("root.half", REDDO2D_TOOL_TRANSLATE, 1u, 3.0f, &values);
    bone_put("root.half", values);
    numbers_read("root.half", REDDO2D_TOOL_TRANSLATE, REDDO2D_AXES_CONSTRAINED, value);
    check_that(near(value[1], 3.0f), "a number of Translate reads back the same");
    (void)posed();
}

static void whole_checked(void)
{
    Reddo2dPoseValues values;
    check_that((number_put("root.whole", REDDO2D_TOOL_ROTATE, 0u, 10.0f, &values) == 0u) &&
                   near(values.rotation, 20.0f),
               "a constraint with its whole mix holds the turn");
    check_that((bone_moved("root.whole", 4.0f, 6.0f, &values) == REDDO2D_EDIT_BIT(REDDO2D_BONE_Y)) &&
                   near(values.x, 20.0f) && near(values.y, 10.0f),
               "a drag moves the bone along the direction that is free, and leaves the one that is not");
    const unsigned int tied = bone_of("root.slant.tied");
    const float from[2] = {s_pose.bones[tied].world_x, s_pose.bones[tied].world_y};
    (void)bone_moved("root.slant.tied", 0.0f, 4.0f, &values);
    bone_put("root.slant.tied", values);
    check_that(near(s_pose.bones[tied].world_x, from[0]) && near(s_pose.bones[tied].world_y, from[1] + 4.0f),
               "under a parent that turns, the free direction of the world stays free");
    (void)posed();
}

static void free_checked(void)
{
    float constrained[2];
    float local[2];
    numbers_read("root.free", REDDO2D_TOOL_TRANSLATE, REDDO2D_AXES_CONSTRAINED, constrained);
    numbers_read("root.free", REDDO2D_TOOL_TRANSLATE, REDDO2D_AXES_LOCAL, local);
    Reddo2dPoseValues values;
    (void)number_put("root.free", REDDO2D_TOOL_SCALE, 1u, 2.0f, &values);
    check_that(near(constrained[0], local[0]) && near(constrained[1], local[1]) && near(values.scale_y, 2.0f) &&
                   near(values.scale_x, 1.0f),
               "on a bone with no constraint, Constrained is Local");
    // Local works on the statement alone
    Reddo2dEditDrag drag = begun("root.half", REDDO2D_TOOL_TRANSLATE);
    drag.axes = REDDO2D_AXES_LOCAL;
    (void)EMBED_CALL(reddo2d_edit.moved, Reddo2dEditCfg, .drag = &drag, .x = drag.from_x + 1.0f, .y = drag.from_y,
                     .values_out = &values);
    check_that(near(values.x, 11.0f) && near(values.y, 0.0f),
               "a drag in Local moves the place of the statement by the way of the pointer");
}

// a copy of the bone that goes halfway, onto the free one
static void paste_checked(void)
{
    const Reddo2dEditDrag from = begun("root.half", REDDO2D_TOOL_TRANSLATE);
    const Reddo2dEditDrag to = begun("root.free", REDDO2D_TOOL_TRANSLATE);
    const Reddo2dEditTransform copy = {.local = from.local, .constrained = from.constrained, .world = from.world};
    Reddo2dPoseValues values;
    (void)EMBED_CALL(reddo2d_edit_transform.pasted, Reddo2dEditCfg, .drag_read = &to, .copy_read = &copy,
                     .axes = REDDO2D_AXES_CONSTRAINED, .values_out = &values);
    check_that(near(values.rotation, 50.0f) && near(values.x, 25.0f) && near(values.length, 5.0f),
               "a paste in Constrained gives the values that the constraints left the copied bone");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_that(posed(), "the bones of the check read");
    part_checked();
    whole_checked();
    free_checked();
    paste_checked();
    return check_ended();
}

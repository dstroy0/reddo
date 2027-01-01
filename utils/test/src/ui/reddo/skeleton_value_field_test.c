// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_value_field_test.c: the check of the number fields of the transform tools, with no editor
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/skeleton/skeleton_run.h"
#include "../../../../../ui/reddo/skeleton/skeleton_value_field.h"
#include "../../check/check.h"
#include "platform/platform.h"

#include "cellularum_laboro/cellularum_laboro.h"
#include "program/command_line/commands.h"

// the fields of the toolbar in their order
#define FIELD_ROTATE 0u
#define FIELD_X 1u
#define FIELD_Y 2u
#define FIELD_SCALE_X 3u

void reddo_said(const ReddoCfg *args)
{
    check_that(0, args->text);
}

int reddo_refused(const ReddoCfg *args)
{
    check_that(0, args->text);
    return 1;
}

static Reddo2dPose s_pose;

// the fields of the bone `root.arm`, whose parent stands at 10, 0
static void fields_used(const Reddo2dSkeleton *skeleton, void *context)
{
    *(int *)context = 1;
    EMBED_CALL(reddo2d_pose.setup, Reddo2dPoseCfg, .pose = &s_pose, .skeleton_read = skeleton);
    EMBED_CALL(reddo2d_pose.world, Reddo2dPoseCfg, .pose = &s_pose);
    Reddo2dEditDrag drag;
    EMBED_CALL(reddo2d_edit.begun, Reddo2dEditCfg, .pose_read = &s_pose, .bone = 1u, .tool = REDDO2D_TOOL_TRANSLATE,
               .axes = REDDO2D_AXES_PARENT, .drag = &drag);
    ReddoSkeletonValueNumbers numbers;
    EMBED_CALL(reddo_skeleton_value_field.read, ReddoSkeletonValueFieldCfg, .pose = &s_pose, .drag = &drag, .setup = 1,
               .numbers_out = &numbers);
    check_that((numbers.number[REDDO2D_AXES_PARENT][FIELD_X] == 4.0f) &&
                   (numbers.number[REDDO2D_AXES_WORLD][FIELD_X] == 14.0f) &&
                   (numbers.number[REDDO2D_AXES_LOCAL][FIELD_ROTATE] == 270.0f) &&
                   EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = numbers.text[REDDO2D_AXES_LOCAL][FIELD_SCALE_X],
                              .other = "1.125", .cap = REDDO_SKELETON_FIELD_BYTES),
               "the fields have the numbers of the bone in each of the axes, and setup mode turns a rotation up");
    Reddo2dPoseValues values;
    const unsigned int changed =
        EMBED_CALL(reddo_skeleton_value_field.put, ReddoSkeletonValueFieldCfg, .pose = &s_pose, .drag = &drag,
                   .at = FIELD_X, .axes = REDDO2D_AXES_PARENT, .act = '+', .operand = 3.0f, .values_out = &values);
    check_that((changed != 0u) && (values.x == 7.0f), "an act goes onto the number of the bone");
    (void)EMBED_CALL(reddo_skeleton_value_field.put, ReddoSkeletonValueFieldCfg, .pose = &s_pose, .drag = &drag,
                     .at = FIELD_SCALE_X, .axes = REDDO2D_AXES_WORLD, .act = '*', .operand = 2.0f,
                     .values_out = &values);
    check_that(values.scale_x == 2.25f, "in the world axes, a scale works on the scale of the bone");
}

static float shown(unsigned int at, float number, int setup)
{
    return EMBED_CALL(reddo_skeleton_value_field.shown, ReddoSkeletonValueFieldCfg, .at = at, .number = number,
                      .setup = setup);
}

static void arrows_checked(void)
{
    ReddoSkeletonValueFieldCfg key = {.name = "Up", .tool = REDDO2D_TOOL_TRANSLATE};
    ReddoSkeletonValueArrow arrow = reddo_skeleton_value_field.arrow(&key);
    check_that(arrow.found && (arrow.at == FIELD_Y) && (arrow.steps == -1.0f) && !arrow.fine,
               "Up moves a bone up the screen");
    key = (ReddoSkeletonValueFieldCfg){.name = "Shift+Left", .tool = REDDO2D_TOOL_SCALE};
    arrow = reddo_skeleton_value_field.arrow(&key);
    check_that(arrow.found && (arrow.at == FIELD_SCALE_X) && (arrow.steps == -1.0f) && arrow.fine,
               "Shift makes the steps smaller");
    key = (ReddoSkeletonValueFieldCfg){.name = "Up", .tool = REDDO2D_TOOL_ROTATE};
    arrow = reddo_skeleton_value_field.arrow(&key);
    check_that((arrow.at == FIELD_ROTATE) && (arrow.steps == 1.0f), "Rotate has one number for each arrow");
    key.name = "Home";
    check_that(!reddo_skeleton_value_field.arrow(&key).found, "another key is no arrow");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(1u << 26u);
    char error_text[1024];
    VerbaLinea why = mmgr_line_over(error_text, EMBED_SIZEOF(error_text));
    // the keys of the fields come from the catalog, as main.c reads it
    check_that(EMBED_CALL(command_line_commands.read, CommandsCfg, .err_msg = &why),
               "the catalog of the commands reads");
    static const char s_text[] =
        "skeleton o\nfps 10\nbone root x 10\nbone root.arm x 4 y 2 rotation -90 scaleX 1.125\n";
    const ReddoSkeletonValueFieldCfg scale = {.at = FIELD_SCALE_X, .axes = REDDO2D_AXES_WORLD};
    const ReddoSkeletonValueFieldCfg down = {.at = FIELD_Y, .axes = REDDO2D_AXES_WORLD};
    check_that(
        (reddo_skeleton_value_field.tool(&scale) == REDDO2D_TOOL_SCALE) &&
            (reddo_skeleton_value_field.second(&scale) == 0u) && (reddo_skeleton_value_field.second(&down) == 1u) &&
            (reddo_skeleton_value_field.step(&scale) == 0.1f) && (reddo_skeleton_value_field.step(&down) == 1.0f),
        "a field has its tool, its place and its step");
    check_that((reddo_skeleton_value_field.axes(&scale) == REDDO2D_AXES_LOCAL) &&
                   (reddo_skeleton_value_field.axes(&down) == REDDO2D_AXES_WORLD),
               "a scale has no change in the world axes");
    check_that((shown(FIELD_ROTATE, -30.0f, 1) == 330.0f) && (shown(FIELD_ROTATE, 360.0f, 1) == 0.0f) &&
                   (shown(FIELD_ROTATE, -30.0f, 0) == -30.0f) && (shown(FIELD_X, -30.0f, 1) == -30.0f),
               "setup mode shows a rotation from 0 to 360, and animate mode as it is");
    arrows_checked();
    int read = 0;
    (void)EMBED_CALL(reddo_skeleton_run.read, ReddoSkeletonRunCfg, .text = s_text, .length = EMBED_SIZEOF(s_text) - 1u,
                     .use = fields_used, .context = &read, .owner = g_view_owner);
    check_that(read, "the text of the check reads as a skeleton");
    return check_ended();
}

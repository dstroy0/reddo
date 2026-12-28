// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// edit_constrained.c: the constrained local axes of Spine. The tools show the values that the constraints leave a bone,
// and a change works on those. The statement of the bone holds the values before its constraints, and thus the change
// goes back through them.
//
// The read takes the bone one step on in a copy of the pose, with each number of the tool. Then it looks how far the
// constrained number goes. A constraint that mixes by a half lets it go by a half, and thus the statement takes twice
// the change. A constraint with its whole mix lets it go nowhere, and the tool leaves that number as it is
#include "edit_internal.h"

#include "memoria_operor/memoria_operor.h"

// the step of a scale, and that of a place and of a turn
#define CONSTRAINED_SCALE 0.1f
#define CONSTRAINED_STEP 1.0f
// The least part of a step that a constrained number goes, under which a constraint holds it. Two numbers whose ways
// lie on one line have a determinant under that part of the sum of their squares
#define CONSTRAINED_SMALL 0.01f
// the least change that a number takes from the other one of its tool, and the most that a whole turn differs from 1
#define CONSTRAINED_NONE 0.001f

// the numbers of the tool `tool`: one for Rotate, else two
static unsigned int constrained_count(unsigned int tool)
{
    return (tool == REDDO2D_TOOL_ROTATE) ? 1u : 2u;
}

// The first number of the tool `tool` among the values of a bone. A tool past those of the transform moves the bone
static unsigned int constrained_first(unsigned int tool)
{
    static const unsigned int s_first[REDDO2D_TOOLS] = {[REDDO2D_TOOL_ROTATE] = REDDO2D_BONE_ROTATION,
                                                        [REDDO2D_TOOL_TRANSLATE] = REDDO2D_BONE_X,
                                                        [REDDO2D_TOOL_SCALE] = REDDO2D_BONE_SCALE_X,
                                                        [REDDO2D_TOOL_SHEAR] = REDDO2D_BONE_SHEAR_X};
    return s_first[(tool < REDDO2D_TOOLS) ? tool : REDDO2D_TOOL_TRANSLATE];
}

// the number `second` of the tool `tool` in `values`
static float *constrained_number(Reddo2dPoseValues *values, unsigned int tool, unsigned int second)
{
    float *const numbers[REDDO2D_BONE_LENGTH] = {[REDDO2D_BONE_X] = &values->x,
                                                 [REDDO2D_BONE_Y] = &values->y,
                                                 [REDDO2D_BONE_ROTATION] = &values->rotation,
                                                 [REDDO2D_BONE_SCALE_X] = &values->scale_x,
                                                 [REDDO2D_BONE_SCALE_Y] = &values->scale_y,
                                                 [REDDO2D_BONE_SHEAR_X] = &values->shear_x,
                                                 [REDDO2D_BONE_SHEAR_Y] = &values->shear_y};
    return numbers[constrained_first(tool) + second];
}

// the values that the constraints leave the bone `bone` of `pose` in the world that it has
static Reddo2dPoseValues constrained_values(Reddo2dPose *pose, unsigned int bone)
{
    Reddo2dPoseValues values;
    EMBED_CALL(reddo2d_pose_constrained, Reddo2dPoseCfg, .pose = pose, .bone = bone, .values_out = &values);
    return values;
}

// How far each number of the tool of `args` goes for a step of the number `second` in the statement, into the ways of
// the drag. `before` has the numbers with no step
static void constrained_stepped(const Reddo2dEditCfg *args, Reddo2dPose *pose, unsigned int second,
                                Reddo2dPoseValues before)
{
    Reddo2dEditDrag *const drag = args->drag;
    const unsigned int tool = args->tool;
    const float step = (tool == REDDO2D_TOOL_SCALE) ? CONSTRAINED_SCALE : CONSTRAINED_STEP;
    const int turns = (tool == REDDO2D_TOOL_ROTATE) || (tool == REDDO2D_TOOL_SHEAR);
    Reddo2dPoseValues local = drag->local;
    *constrained_number(&local, tool, second) += step;
    pose->bones[args->bone].local = local;
    EMBED_CALL(reddo2d_pose_world, Reddo2dPoseCfg, .pose = pose);
    Reddo2dPoseValues after = constrained_values(pose, args->bone);
    for (unsigned int at = 0u; at < constrained_count(tool); at += 1u)
    {
        const float way = *constrained_number(&after, tool, at) - *constrained_number(&before, tool, at);
        const float part = (turns ? pose_wrapped(way) : way) / step;
        drag->follows[(2u * at) + second] = (arith_abs_f32(part) > CONSTRAINED_SMALL) ? part : 0.0f;
    }
}

void edit_constrained_read(const Reddo2dEditCfg *args)
{
    Reddo2dEditDrag *const drag = args->drag;
    // the constraints of a skeleton with none leave each bone as it is
    Reddo2dPose *const pose = (args->pose_read->skeleton->count.constraints != 0u)
                                  ? g_platform_guard->temporary_buf_alloc(EMBED_SIZEOF(Reddo2dPose), args->owner)
                                  : EMBED_NULL;
    if (pose == EMBED_NULL)
    {
        return;
    }
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = pose, .src = args->pose_read, .bytes = EMBED_SIZEOF(Reddo2dPose));
    drag->constrains = 1u;
    drag->constrained = constrained_values(pose, args->bone);
    drag->follows[0] = 1.0f;
    drag->follows[3] = 1.0f;
    // a step of a spring is no answer to a change of the bone
    pose->physics = EMBED_NULL;
    EMBED_CALL(reddo2d_pose_world, Reddo2dPoseCfg, .pose = pose);
    const Reddo2dPoseValues before = constrained_values(pose, args->bone);
    for (unsigned int second = 0u; second < constrained_count(args->tool); second += 1u)
    {
        constrained_stepped(args, pose, second, before);
    }
    g_platform_guard->buf_release(pose, args->owner);
}

unsigned int edit_constrained_put(const Reddo2dEditCfg *args)
{
    const Reddo2dEditDrag *const drag = args->drag;
    Reddo2dPoseValues *const values = args->values_out;
    if ((args->axes != REDDO2D_AXES_CONSTRAINED) || (drag->constrains == 0u))
    {
        return args->changed;
    }
    const unsigned int count = constrained_count(args->tool);
    const float *const follows = drag->follows;
    Reddo2dPoseValues from = drag->constrained;
    float way[2] = {0.0f, 0.0f};
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        way[at] = *constrained_number(values, args->tool, at) - *constrained_number(&from, args->tool, at);
    }
    // a constraint that turns the bone in part has no place for one more whole turn
    const int parts = arith_abs_f32(follows[0] - 1.0f) > CONSTRAINED_NONE;
    way[0] = ((count == 1u) && parts) ? pose_wrapped(way[0]) : way[0];
    // The way back is the inverse. Where a constraint holds one direction, it is the nearest one: the transpose over
    // the sum of the squares. The turn of Rotate has a second number that goes nowhere, and thus the sum is never 0
    // there
    const float whole = (follows[0] * follows[3]) - (follows[1] * follows[2]);
    const float squares =
        (follows[0] * follows[0]) + (follows[1] * follows[1]) + (follows[2] * follows[2]) + (follows[3] * follows[3]);
    const int inverse = arith_abs_f32(whole) > (CONSTRAINED_SMALL * squares);
    const float part = inverse ? (1.0f / whole) : ((squares > 0.0f) ? (1.0f / squares) : 0.0f);
    const float back[4] = {(inverse ? follows[3] : follows[0]) * part, (inverse ? -follows[1] : follows[2]) * part,
                           (inverse ? -follows[2] : follows[1]) * part, (inverse ? follows[0] : follows[3]) * part};
    *values = drag->local;
    unsigned int changed = 0u;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        const unsigned int bit = REDDO2D_EDIT_BIT(constrained_first(args->tool) + at);
        const float change = (back[2u * at] * way[0]) + (back[(2u * at) + 1u] * way[1]);
        const int free = (back[2u * at] != 0.0f) || (back[(2u * at) + 1u] != 0.0f);
        const int named = ((args->changed & bit) != 0u) || (arith_abs_f32(change) > CONSTRAINED_NONE);
        *constrained_number(values, args->tool, at) += change;
        changed |= (free && named) ? bit : 0u;
    }
    return changed;
}

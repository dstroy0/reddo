// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_value_field.c: the numbers of the transform tools in the toolbar
#include "skeleton_value_field.h"

#include "../../../includes/reddo/window/key.h"

#include "cellularum_laboro/cellularum_laboro.h"

#include "base/arith/arith.h"

unsigned int reddo_skeleton_value_field_tool(const ReddoSkeletonValueFieldCfg *args)
{
    return (args->at + 1u) / 2u;
}

unsigned int reddo_skeleton_value_field_second(const ReddoSkeletonValueFieldCfg *args)
{
    return (args->at == 0u) ? 0u : ((args->at + 1u) % 2u);
}

float reddo_skeleton_value_field_step(const ReddoSkeletonValueFieldCfg *args)
{
    return (reddo_skeleton_value_field_tool(args) == REDDO2D_TOOL_SCALE) ? 0.1f : 1.0f;
}

unsigned int reddo_skeleton_value_field_axes(const ReddoSkeletonValueFieldCfg *args)
{
    const int world =
        (args->axes == REDDO2D_AXES_WORLD) && (reddo_skeleton_value_field_tool(args) == REDDO2D_TOOL_SCALE);
    return world ? REDDO2D_AXES_LOCAL : args->axes;
}

// the number `number` of the field `at` as the field shows it, in setup mode where `setup` is 1
static float value_shown(unsigned int at, float number, int setup)
{
    if ((at != 0u) || !setup)
    {
        return number;
    }
    // the round of a small number below 0 can give 360 itself, which shows as 0
    const float circled = number - (arith_floor_f32(number / 360.0f) * 360.0f);
    return (circled < 360.0f) ? circled : 0.0f;
}

float reddo_skeleton_value_field_shown(const ReddoSkeletonValueFieldCfg *args)
{
    return value_shown(args->at, args->number, args->setup);
}

void reddo_skeleton_value_field_read(const ReddoSkeletonValueFieldCfg *args)
{
    ReddoSkeletonValueNumbers *const numbers = args->numbers_out;
    for (unsigned int axes = 0u; axes < REDDO_SKELETON_VALUE_AXES; axes += 1u)
    {
        for (unsigned int at = 0u; at < REDDO_SKELETON_VALUES; at += 1u)
        {
            const ReddoSkeletonValueFieldCfg field = {.at = at};
            const unsigned int tool = reddo_skeleton_value_field_tool(&field);
            float value[2];
            (void)EMBED_CALL(reddo2d_edit_values.read, Reddo2dEditCfg, .pose_read = args->pose, .drag = args->drag,
                             .tool = tool, .axes = axes, .transform_out = value);
            const float number = value_shown(at, value[reddo_skeleton_value_field_second(&field)], args->setup);
            numbers->number[axes][at] = number;
            // a scale has three places after the point at most, and a place and a turn have two
            EMBED_CALL(reddo_skeleton_number.put, ReddoSkeletonNumberCfg, .number = number,
                       .places = (tool == REDDO2D_TOOL_SCALE) ? 1000.0 : 100.0, .text_out = numbers->text[axes][at]);
        }
    }
}

unsigned int reddo_skeleton_value_field_put(const ReddoSkeletonValueFieldCfg *args)
{
    const unsigned int tool = reddo_skeleton_value_field_tool(args);
    const unsigned int second = reddo_skeleton_value_field_second(args);
    float value[2];
    (void)EMBED_CALL(reddo2d_edit_values.read, Reddo2dEditCfg, .pose_read = args->pose, .drag = args->drag,
                     .tool = tool, .axes = reddo_skeleton_value_field_axes(args), .transform_out = value);
    const float number =
        EMBED_CALL(reddo_skeleton_number.acted, ReddoSkeletonNumberCfg, .act = args->act,
                   .number = value_shown(args->at, value[second], args->setup), .operand = args->operand,
                   .math = args->math, .length_f32 = args->drag->local.length, .rotation = args->drag->local.rotation);
    return EMBED_CALL(reddo2d_edit_values.put, Reddo2dEditCfg, .pose_read = args->pose, .drag = args->drag,
                      .tool = tool, .axes = args->axes, .options = second,
                      .x = value_shown(args->at, number, args->setup), .values_out = args->values_out);
}

ReddoSkeletonValueArrow reddo_skeleton_value_field_arrow(const ReddoSkeletonValueFieldCfg *args)
{
    // each arrow key, with 1 for the second number of the tool, its steps, and 1 for the smaller steps of Shift
    static const struct
    {
        unsigned int key;
        unsigned int second;
        float steps;
        int fine;
    } s_arrows[8] = {{REDDO_KEY_UP, 1u, 1.0f, 0},          {REDDO_KEY_DOWN, 1u, -1.0f, 0},
                     {REDDO_KEY_RIGHT, 0u, 1.0f, 0},       {REDDO_KEY_LEFT, 0u, -1.0f, 0},
                     {REDDO_KEY_SHIFT_UP, 1u, 1.0f, 1},    {REDDO_KEY_SHIFT_DOWN, 1u, -1.0f, 1},
                     {REDDO_KEY_SHIFT_RIGHT, 0u, 1.0f, 1}, {REDDO_KEY_SHIFT_LEFT, 0u, -1.0f, 1}};
    ReddoSkeletonValueArrow found = {0};
    for (unsigned int each = 0u; each < 8u; each += 1u)
    {
        if (reddo_key_is(args->name, s_arrows[each].key))
        {
            const int down = (args->tool == REDDO2D_TOOL_TRANSLATE) && (s_arrows[each].second != 0u);
            found = (ReddoSkeletonValueArrow){
                .found = 1,
                .at = (args->tool == REDDO2D_TOOL_ROTATE) ? 0u : ((2u * args->tool) - 1u + s_arrows[each].second),
                .steps = down ? -s_arrows[each].steps : s_arrows[each].steps,
                .fine = s_arrows[each].fine};
        }
    }
    return found;
}

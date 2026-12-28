// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_value_field.h: the numbers of the transform tools in the toolbar, as their fields show and change them. The
// calls hold no state (skeleton_value_field.c)
#ifndef REDDO_SKELETON_VALUE_FIELD_H
#define REDDO_SKELETON_VALUE_FIELD_H
#include "../../../includes/reddo/reddo2d/edit.h"
#include "base/callback_cfg/callback_cfg.h"
#include "skeleton_number.h"

// the fields: one for Rotate, then two for each of Translate, Scale and Shear
#define REDDO_SKELETON_VALUES 7u
// the axes that the numbers have a row for
#define REDDO_SKELETON_VALUE_AXES 3u
_Static_assert((REDDO2D_AXES_LOCAL == 0u) && (REDDO2D_AXES_WORLD + 1u == REDDO_SKELETON_VALUE_AXES),
               "skeleton_value_field.h: the numbers have a row for each of the axes");
_Static_assert((REDDO2D_TOOL_ROTATE == 0u) && ((2u * REDDO2D_TOOLS) - 1u == REDDO_SKELETON_VALUES),
               "skeleton_value_field.h: Rotate has one field, and each tool after it has two");

// the numbers of the fields in each of the axes, with their texts
typedef struct
{
    float number[REDDO_SKELETON_VALUE_AXES][REDDO_SKELETON_VALUES];
    char text[REDDO_SKELETON_VALUE_AXES][REDDO_SKELETON_VALUES][REDDO_SKELETON_FIELD_BYTES];
} ReddoSkeletonValueNumbers;

// The field that an arrow key changes and its steps, below 0 for a smaller number. `fine` is 1 for the smaller steps of
// Shift, and `found` is 0 for a key that is no arrow
typedef struct
{
    int found;
    unsigned int at;
    float steps;
    int fine;
} ReddoSkeletonValueArrow;

typedef struct ReddoSkeletonValueFieldCfg ReddoSkeletonValueFieldCfg;

// the tool of the field `at`
unsigned int reddo_skeleton_value_field_tool(const ReddoSkeletonValueFieldCfg *args);
// which of the two numbers of its tool the field `at` holds, 0 or 1
unsigned int reddo_skeleton_value_field_second(const ReddoSkeletonValueFieldCfg *args);
// the step of the field `at`: a tenth for a scale, and 1 for a place and a turn
float reddo_skeleton_value_field_step(const ReddoSkeletonValueFieldCfg *args);
// The axes of the number of the field `at` that a change works on, where the toolbar has the axes `axes`. No one edits
// the scale in the world, and thus the change of a scale works on the scale of the bone, as in Spine
unsigned int reddo_skeleton_value_field_axes(const ReddoSkeletonValueFieldCfg *args);
// The number `number` of the field `at` as the field shows it. Setup mode turns a rotation into 0 to 360
float reddo_skeleton_value_field_shown(const ReddoSkeletonValueFieldCfg *args);
// the numbers of the bone or the attachment of `drag` in `pose` into `numbers_out`, in each of the axes
void reddo_skeleton_value_field_read(const ReddoSkeletonValueFieldCfg *args);
// The new values of the thing of `drag` in `pose`, after the act `act` with `operand` or `math` on its number of the
// field `at`, into `values_out`. The answer has the bits of those that change
unsigned int reddo_skeleton_value_field_put(const ReddoSkeletonValueFieldCfg *args);

// The field of the tool `tool` that the arrow key `name` changes. Left and Right change the first number of the tool,
// and Up and Down the second. A place grows down the screen, and there Up makes the number smaller
ReddoSkeletonValueArrow reddo_skeleton_value_field_arrow(const ReddoSkeletonValueFieldCfg *args);

struct ReddoSkeletonValueFieldCfg
{
    unsigned int at;
    unsigned int axes;
    int setup;
    float number;
    const Reddo2dPose *pose;
    Reddo2dEditDrag *drag;
    char act;
    float operand;
    const ReddoSkeletonMath *math;
    ReddoSkeletonValueNumbers *numbers_out;
    Reddo2dPoseValues *values_out;
    const char *name;
    unsigned int tool;
};

typedef struct
{
    unsigned int (*tool)(const ReddoSkeletonValueFieldCfg *args);
    unsigned int (*second)(const ReddoSkeletonValueFieldCfg *args);
    float (*step)(const ReddoSkeletonValueFieldCfg *args);
    unsigned int (*axes)(const ReddoSkeletonValueFieldCfg *args);
    float (*shown)(const ReddoSkeletonValueFieldCfg *args);
    void (*read)(const ReddoSkeletonValueFieldCfg *args);
    unsigned int (*put)(const ReddoSkeletonValueFieldCfg *args);
    ReddoSkeletonValueArrow (*arrow)(const ReddoSkeletonValueFieldCfg *args);
} ReddoSkeletonValueFieldNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonValueFieldNs, tool, second, step, axes, shown, read, put, arrow);
EMBED_TABLE_STORAGE ReddoSkeletonValueFieldNs reddo_skeleton_value_field EMBED_UNUSED = {
    .tool = reddo_skeleton_value_field_tool,
    .second = reddo_skeleton_value_field_second,
    .step = reddo_skeleton_value_field_step,
    .axes = reddo_skeleton_value_field_axes,
    .shown = reddo_skeleton_value_field_shown,
    .read = reddo_skeleton_value_field_read,
    .put = reddo_skeleton_value_field_put,
    .arrow = reddo_skeleton_value_field_arrow,
};

#endif

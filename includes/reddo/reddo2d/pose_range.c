// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pose_range.c: the ranges of a constraint as lines in the world (pose_range.h). A range in the parent of a bone goes
// through the matrix of the parent, and a range in the world stays as it is. The range of an additive constraint
// begins at the bone with the value of the map taken off
#include "pose_range.h"

#include "pose_internal.h"

// the radius of a turn round a bone with no length, in units of the world
#define RANGE_RADIUS 20.0f
// the least length of a bone that gives the radius
#define RANGE_LEAST 1.0f
// the lines of the arc of a turn, without its two sides, and a whole turn
#define RANGE_ARC (REDDO2D_RANGE_TURN - 2u)
#define RANGE_WHOLE 360.0f

// the ranges that stand on the axes of a box
#define RANGE_X 1u
#define RANGE_Y 2u
#define RANGE_TURN 4u

// The ranges of one bone. First come the bits of those that it has, then the least and the most of each. Then come 1
// for ranges in the parent of the bone, and the lines with their room and their count
typedef struct
{
    unsigned int has;
    float ends[REDDO2D_PROPERTY_SCALE_X][2];
    int local;
    float (*lines)[REDDO2D_RANGE_NUMBERS];
    unsigned int room;
    unsigned int count;
} BoneRange;

// the bit of the property `property`, 0 for one with no lines
static unsigned int range_bit(unsigned int property)
{
    static const unsigned int s_bits[REDDO2D_PROPERTIES] = {
        [REDDO2D_PROPERTY_ROTATE] = RANGE_TURN, [REDDO2D_PROPERTY_X] = RANGE_X, [REDDO2D_PROPERTY_Y] = RANGE_Y};
    return s_bits[property % REDDO2D_PROPERTIES];
}

// the line from the place `x0`, `y0` to the place `x1`, `y1` after the lines of `range`, where the room holds it
static void range_line_put(BoneRange *range, float x0, float y0, float x1, float y1)
{
    if (range->count < range->room)
    {
        float *const line = range->lines[range->count];
        line[0] = x0;
        line[1] = y0;
        line[2] = x1;
        line[3] = y1;
        range->count += 1u;
    }
}

// the line or the box of the ranges of x and y, in the axes of `axes`. The bone is at the place `own` in them
static void range_box_put(BoneRange *range, PoseMatrix axes, const float *own)
{
    const float *const across = range->ends[REDDO2D_PROPERTY_X];
    const float *const down = range->ends[REDDO2D_PROPERTY_Y];
    const int has_x = (range->has & RANGE_X) != 0u;
    const int has_y = (range->has & RANGE_Y) != 0u;
    const float x[2] = {has_x ? across[0] : own[0], has_x ? across[1] : own[0]};
    const float y[2] = {has_y ? down[0] : own[1], has_y ? down[1] : own[1]};
    // the corners in their order round the box
    static const unsigned int s_corners[4][2] = {{0u, 0u}, {1u, 0u}, {1u, 1u}, {0u, 1u}};
    float places[4][2];
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        const float corner_x = x[s_corners[at][0]];
        const float corner_y = y[s_corners[at][1]];
        places[at][0] = (axes.a * corner_x) + (axes.b * corner_y) + axes.x;
        places[at][1] = (axes.c * corner_x) + (axes.d * corner_y) + axes.y;
    }
    if (!has_x || !has_y)
    {
        // the first corner and the third one are the two ends of the line
        range_line_put(range, places[0][0], places[0][1], places[2][0], places[2][1]);
        return;
    }
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        const float *const next = places[(at + 1u) % 4u];
        range_line_put(range, places[at][0], places[at][1], next[0], next[1]);
    }
}

// the place at the turn `degrees` in the axes of `axes`, `radius` from the origin of the bone, into `place_out`
static void range_turn_placed(const Reddo2dPoseBone *bone, PoseMatrix axes, float degrees, float radius,
                              float *place_out)
{
    const float cos = pose_cos(degrees);
    const float sin = pose_sin(degrees);
    const float x = (axes.a * cos) + (axes.b * sin);
    const float y = (axes.c * cos) + (axes.d * sin);
    const float length = arith_hypot_f32(x, y);
    const float scale = (length > 0.0f) ? (radius / length) : 0.0f;
    place_out[0] = bone->world_x + (x * scale);
    place_out[1] = bone->world_y + (y * scale);
}

// the arc of the range of the turn of `bone`, in the axes of `axes`. A range of a whole turn or more is a circle
static void range_arc_put(BoneRange *range, const Reddo2dPoseBone *bone, PoseMatrix axes)
{
    const float own = bone->local.length * arith_hypot_f32(bone->a, bone->c);
    const float radius = (own >= RANGE_LEAST) ? own : RANGE_RADIUS;
    const float first = range->ends[REDDO2D_PROPERTY_ROTATE][0];
    const float wide = range->ends[REDDO2D_PROPERTY_ROTATE][1] - first;
    const int whole = wide >= RANGE_WHOLE;
    const float span = whole ? RANGE_WHOLE : wide;
    float places[2][2];
    range_turn_placed(bone, axes, first, radius, places[0]);
    if (!whole)
    {
        range_line_put(range, bone->world_x, bone->world_y, places[0][0], places[0][1]);
    }
    for (unsigned int at = 1u; at <= RANGE_ARC; at += 1u)
    {
        // the count of the lines is far inside a float
        const float turn = first + (span * ((float)at / (float)RANGE_ARC));
        const float *const before = places[(at + 1u) % 2u];
        range_turn_placed(bone, axes, turn, radius, places[at % 2u]);
        range_line_put(range, before[0], before[1], places[at % 2u][0], places[at % 2u][1]);
    }
    if (!whole)
    {
        const float *const last = places[RANGE_ARC % 2u];
        range_line_put(range, last[0], last[1], bone->world_x, bone->world_y);
    }
}

// the lines of the ranges of the bone `bone_at`
static void range_bone_put(BoneRange *range, const Reddo2dPose *pose, unsigned int bone_at)
{
    const Reddo2dPoseBone *const bone = &pose->bones[bone_at];
    // a place in the world is a value from the place of the pose
    const PoseMatrix world = {.a = 1.0f, .d = 1.0f, .x = pose->x, .y = pose->y};
    const PoseMatrix axes = range->local ? pose_parent(pose, bone_at) : world;
    const float own[2] = {range->local ? bone->applied.x : (bone->world_x - pose->x),
                          range->local ? bone->applied.y : (bone->world_y - pose->y)};
    if ((range->has & (RANGE_X | RANGE_Y)) != 0u)
    {
        range_box_put(range, axes, own);
    }
    if ((range->has & RANGE_TURN) != 0u)
    {
        range_arc_put(range, bone, axes);
    }
}

// the range from `one` to `other` of the property `property` put on `range`, whichever is less
static void range_ends_put(BoneRange *range, unsigned int property, float one, float other)
{
    const unsigned int bit = range_bit(property);
    if (bit != 0u)
    {
        range->has |= bit;
        range->ends[property][0] = arith_min_f32(one, other);
        range->ends[property][1] = arith_max_f32(one, other);
    }
}

// the lines of each bone of the transform constraint `constraint_at`
static void range_transform_put(BoneRange *range, const Reddo2dPose *pose, unsigned int constraint_at)
{
    const Reddo2dSkeleton *const skeleton = pose->skeleton;
    const Reddo2dConstraint *const constraint = &skeleton->constraints[constraint_at];
    const float *const values = pose->constraint[constraint_at];
    if (values[REDDO2D_TRANSFORM_CLAMP] == 0.0f)
    {
        return;
    }
    const unsigned int target = REDDO2D_SKELETON_INDEX(constraint->target);
    const int adds = values[REDDO2D_TRANSFORM_RELATIVE] != 0.0f;
    range->local = values[REDDO2D_TRANSFORM_LOCAL_TARGET] != 0.0f;
    for (unsigned int link = 0u; link < constraint->links; link += 1u)
    {
        const unsigned int bone_at = REDDO2D_SKELETON_INDEX(skeleton->links[constraint->first_link + link]);
        range->has = 0u;
        for (unsigned int at = 0u; at < constraint->maps; at += 1u)
        {
            const Reddo2dTransformMap *const map = &constraint->map[at];
            const float mix = values[REDDO2D_TRANSFORM_MIX_ROTATE + map->to];
            if (mix == 0.0f)
            {
                continue;
            }
            const float value =
                pose_transform_mapped(map,
                                      pose_property(pose, target, map->from, values[REDDO2D_TRANSFORM_LOCAL] != 0.0f,
                                                    &values[REDDO2D_TRANSFORM_ROTATION]),
                                      1);
            const float base =
                adds ? (pose_property(pose, bone_at, map->to, range->local, EMBED_NULL) - (value * mix)) : 0.0f;
            const float share = adds ? mix : 1.0f;
            range_ends_put(range, map->to, base + (map->offset * share), base + (map->max * share));
        }
        range_bone_put(range, pose, bone_at);
    }
}

// the lines of the range of the bone of the slider `constraint_at`
static void range_slider_put(BoneRange *range, const Reddo2dPose *pose, unsigned int constraint_at)
{
    const Reddo2dSkeleton *const skeleton = pose->skeleton;
    const Reddo2dConstraint *const slider = &skeleton->constraints[constraint_at];
    const double scale = slider->value[REDDO2D_SLIDER_SCALE];
    const unsigned int animation = REDDO2D_SKELETON_INDEX(slider->target);
    if ((slider->links == 0u) || (slider->value[REDDO2D_SLIDER_LOOP] != 0.0) || (scale == 0.0) ||
        (animation >= skeleton->count.animations))
    {
        return;
    }
    const double from = slider->value[REDDO2D_SLIDER_FROM];
    const double first = slider->value[REDDO2D_SLIDER_TO];
    const double last = skeleton->animations[animation].duration - first;
    range->local = slider->value[REDDO2D_SLIDER_LOCAL] != 0.0;
    // the read gives a code of the words of `property`, and a value of a bone fits a float
    range_ends_put(range, (unsigned int)slider->value[REDDO2D_SLIDER_PROPERTY], (float)(from - (first / scale)),
                   (float)(from + (last / scale)));
    range_bone_put(range, pose, REDDO2D_SKELETON_INDEX(skeleton->links[slider->first_link]));
}

unsigned int reddo2d_range_lines(const Reddo2dRangeCfg *args)
{
    const Reddo2dPose *const pose = args->pose_read;
    if ((args->constraint >= pose->skeleton->count.constraints) ||
        !pose_bit(pose->constraints_active, args->constraint))
    {
        return 0u;
    }
    BoneRange range = {.lines = args->lines_out, .room = args->room};
    const unsigned int kind = pose->skeleton->constraints[args->constraint].kind;
    if (kind == REDDO2D_CONSTRAINT_TRANSFORM)
    {
        range_transform_put(&range, pose, args->constraint);
    }
    if (kind == REDDO2D_CONSTRAINT_SLIDER)
    {
        range_slider_put(&range, pose, args->constraint);
    }
    return range.count;
}

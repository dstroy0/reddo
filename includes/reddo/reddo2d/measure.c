// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// measure.c: the gap and the slide of an animation (measure.h). Each number comes from the poses of the animation in
// the world, as a game shows them, and not from its keys
#include "measure.h"

#include "base/arith/arith.h"
#include "memoria_operor/memoria_operor.h"
#include "pose.h"

// the turns of the animation that a measure goes over, as a stand can go over the end of the first one
#define MEASURE_TURNS 2u

// The room of a measure: the setup pose, the pose at work, and the ends of the bones at the start of the animation
typedef struct
{
    Reddo2dPose setup;
    Reddo2dPose pose;
    float first[REDDO2D_BONES][2];
} MeasureRoom;

// A stand of a foot: whether the foot stands, and the least and the greatest place across of the stand
typedef struct
{
    int stands;
    float least;
    float most;
} MeasureStand;

// the end of the bone `bone` of `pose` in the world into `end`, one length along the bone
static void measure_end(const Reddo2dSkeleton *skeleton, const Reddo2dPose *pose, unsigned int bone, float *end)
{
    const Reddo2dPoseBone *const own = &pose->bones[bone];
    // the length of a bone is far inside a float
    const float length = (float)skeleton->bones[bone].value[REDDO2D_BONE_LENGTH];
    end[0] = own->world_x + (own->a * length);
    end[1] = own->world_y + (own->c * length);
}

// the animation `animation` at the time `time` put on the pose of the room, where there is one
static void measure_put(const Reddo2dMeasureCfg *args, MeasureRoom *room, unsigned int animation, double time)
{
    if (animation != REDDO2D_NONE)
    {
        EMBED_CALL(reddo2d_pose.animated, Reddo2dPoseCfg, .skeleton_read = args->skeleton_read, .pose = &room->pose,
                   .animation = animation, .time = time);
    }
}

// the pose of the room at the time `time` of the animation `animation` with the animation `way` over it, in the world
static void measure_posed(const Reddo2dMeasureCfg *args, MeasureRoom *room, unsigned int animation, unsigned int way,
                          double time)
{
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &room->pose, .src = &room->setup, .bytes = EMBED_SIZEOF(Reddo2dPose));
    measure_put(args, room, animation, time);
    measure_put(args, room, way, time);
    EMBED_CALL(reddo2d_pose.world, Reddo2dPoseCfg, .pose = &room->pose);
}

// how far the end of a bone is at most from its place at the start, at the end of the animation
static float measure_gap(const Reddo2dMeasureCfg *args, MeasureRoom *room, double duration)
{
    const Reddo2dSkeleton *const skeleton = args->skeleton_read;
    measure_posed(args, room, args->animation, REDDO2D_NONE, 0.0);
    for (unsigned int bone = 0u; bone < skeleton->count.bones; bone += 1u)
    {
        measure_end(skeleton, &room->pose, bone, room->first[bone]);
    }
    measure_posed(args, room, args->animation, REDDO2D_NONE, duration);
    float square = 0.0f;
    for (unsigned int bone = 0u; bone < skeleton->count.bones; bone += 1u)
    {
        float end[2];
        measure_end(skeleton, &room->pose, bone, end);
        const float across = end[0] - room->first[bone][0];
        const float down = end[1] - room->first[bone][1];
        square = arith_max_f32(square, (across * across) + (down * down));
    }
    return arith_root_f32(square);
}

// how far the way takes the end of the bone `bone` across in one turn
static float measure_way(const Reddo2dMeasureCfg *args, MeasureRoom *room, unsigned int bone, double duration)
{
    float start[2];
    float end[2];
    measure_posed(args, room, REDDO2D_NONE, args->way, 0.0);
    measure_end(args->skeleton_read, &room->pose, bone, start);
    measure_posed(args, room, REDDO2D_NONE, args->way, duration);
    measure_end(args->skeleton_read, &room->pose, bone, end);
    return end[0] - start[0];
}

// the stand `stand` of a foot at the place `across`, which stands or not. The answer is how far its stand went
static float measure_stood(MeasureStand *stand, int stands, float across)
{
    const int goes_on = stands && stand->stands;
    stand->least = goes_on ? arith_min_f32(stand->least, across) : across;
    stand->most = goes_on ? arith_max_f32(stand->most, across) : across;
    stand->stands = stands;
    return stand->most - stand->least;
}

// the slide and the time in the air of the feet of `args` into `measure`, over `poses` poses of one turn
static void measure_feet(const Reddo2dMeasureCfg *args, MeasureRoom *room, double duration, unsigned int poses,
                         Reddo2dMeasure *measure)
{
    const Reddo2dSkeleton *const skeleton = args->skeleton_read;
    float turn[REDDO2D_MEASURE_FEET] = {0.0f};
    MeasureStand stand[REDDO2D_MEASURE_FEET] = {{0, 0.0f, 0.0f}};
    float ground = 0.0f;
    for (unsigned int foot = 0u; foot < args->feet; foot += 1u)
    {
        turn[foot] = measure_way(args, room, args->feet_read[foot], duration);
    }
    for (unsigned int at = 0u; at < poses; at += 1u)
    {
        measure_posed(args, room, args->animation, args->way, (double)at / REDDO2D_MEASURE_RATE);
        for (unsigned int foot = 0u; foot < args->feet; foot += 1u)
        {
            float end[2];
            measure_end(skeleton, &room->pose, args->feet_read[foot], end);
            // the world goes down from its top, and thus the lowest place is the greatest one
            ground = ((at == 0u) && (foot == 0u)) ? end[1] : arith_max_f32(ground, end[1]);
        }
    }
    unsigned int flies = 0u;
    for (unsigned int at = 0u; at < (poses * MEASURE_TURNS); at += 1u)
    {
        measure_posed(args, room, args->animation, args->way, (double)(at % poses) / REDDO2D_MEASURE_RATE);
        int down = 0;
        for (unsigned int foot = 0u; foot < args->feet; foot += 1u)
        {
            float end[2];
            measure_end(skeleton, &room->pose, args->feet_read[foot], end);
            const int stands = (ground - end[1]) <= REDDO2D_MEASURE_STANDS;
            // a count of turns is a small whole number
            const float across = end[0] + ((float)(at / poses) * turn[foot]);
            measure->slide = arith_max_f32(measure->slide, measure_stood(&stand[foot], stands, across));
            down = down || stands;
        }
        flies += down ? 0u : 1u;
    }
    // the counts of the poses are far inside a float
    measure->air = (float)flies / (float)(poses * MEASURE_TURNS);
}

unsigned int reddo2d_measure_measured(const Reddo2dMeasureCfg *args)
{
    const Reddo2dSkeleton *const skeleton = args->skeleton_read;
    int fits = (args->animation < skeleton->count.animations) && (args->feet <= REDDO2D_MEASURE_FEET) &&
               ((args->way == REDDO2D_NONE) || (args->way < skeleton->count.animations));
    for (unsigned int foot = 0u; fits && (foot < args->feet); foot += 1u)
    {
        fits = args->feet_read[foot] < skeleton->count.bones;
    }
    *args->measure_out = (Reddo2dMeasure){0.0f, 0.0f, 0.0f};
    if (!fits)
    {
        return REDDO2D_RANGE;
    }
    MeasureRoom *const room = g_platform_guard->temporary_buf_alloc(EMBED_SIZEOF(MeasureRoom), args->owner);
    if (room == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    EMBED_CALL(reddo2d_pose.setup, Reddo2dPoseCfg, .skeleton_read = skeleton, .pose = &room->setup,
               .skin = REDDO2D_NONE);
    const double duration = skeleton->animations[args->animation].duration;
    args->measure_out->gap = measure_gap(args, room, duration);
    // an animation of a minute has a few thousand poses, which an unsigned int holds
    const unsigned int poses = (unsigned int)arith_max((duration * REDDO2D_MEASURE_RATE) + 0.5, 1.0);
    if (args->feet != 0u)
    {
        measure_feet(args, room, duration, poses, args->measure_out);
    }
    g_platform_guard->buf_release(room, args->owner);
    return REDDO2D_READ;
}

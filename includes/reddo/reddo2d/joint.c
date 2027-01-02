// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// joint.c: the range of the joints of a person (joint.h). The way of a limb has three parts: out from the body on its
// own side, to the front, and down. The plane of an animation gives the down part, and the yaw splits the other one.
// The turn of the shoulders or of the hips then gives the way against the chest or against the hips.
//
// The mask of a ball in a socket has a limit for each eighth of a round. A way between two of them has a limit between
// theirs. An arm that is nearly straight up has no side, and it is free
#include "joint.h"

#include "base/arith/arith.h"
#include "bone_id.h"
#include "memoria_operor/memoria_operor.h"
#include "pose.h"

// the poses of a second
#define JOINT_RATE 60.0
#define JOINT_EIGHTHS 8u
#define JOINT_DEGREES ((float)(180.0 / ARITH_PI))
// How near to straight up an arm is free, in degrees. Then comes how far a joint can be past its range with no word
// about it
#define JOINT_UP 35.0f
#define JOINT_LOOSE 5.0f
// the most bend of an elbow and of a knee, and how far each goes to its wrong side
#define JOINT_BEND 150.0f
#define JOINT_BACK 10.0f
// the turn of the shoulders against the hips
#define JOINT_TWIST 30.0f
// the turn of the head against the shoulders, which goes past 90 degrees
#define JOINT_NECK 100.0f
// the lean of the trunk to the front, to the back and to a side
#define JOINT_LEAN_FRONT 90.0f
#define JOINT_LEAN_BACK 30.0f
#define JOINT_LEAN_SIDE 35.0f
// the part of the plane of an animation from which it shows the side of the character
#define JOINT_ASIDE 0.7f

// The masks of a shoulder and of a hip: the most angle from straight down. The eighths go from straight out to the
// front, across the body, and round the back
static const float s_mask[2][JOINT_EIGHTHS] = {{180.0f, 180.0f, 180.0f, 120.0f, 45.0f, 25.0f, 60.0f, 100.0f},
                                               {50.0f, 90.0f, 130.0f, 60.0f, 30.0f, 20.0f, 35.0f, 45.0f}};

// The measure at work: its values, the identities and the setup pose of the skeleton, and the pose. `yaw` has the
// cosine and the sine of the yaw of the animation
typedef struct
{
    const Reddo2dJointCfg *args;
    Reddo2dBoneIds ids;
    Reddo2dPose setup;
    Reddo2dPose rest;
    Reddo2dPose pose;
    float yaw[2];
    double time;
} JointRoom;

// the joint `bone` of the kind `kind` past its range by `degrees` at the time of the room, kept where that is the most
static void joint_over_put(const JointRoom *room, unsigned int bone, unsigned int kind, float degrees)
{
    const Reddo2dJointCfg *const args = room->args;
    if (degrees <= JOINT_LOOSE)
    {
        return;
    }
    unsigned int at = 0u;
    while ((at < *args->count_out) && ((args->overs_out[at].bone != bone) || (args->overs_out[at].kind != kind)))
    {
        at += 1u;
    }
    if (at == REDDO2D_JOINT_OVERS)
    {
        return;
    }
    if ((at == *args->count_out) || (degrees > args->overs_out[at].degrees))
    {
        args->overs_out[at] = (Reddo2dJointOver){bone, kind, degrees, room->time};
        *args->count_out += (at == *args->count_out) ? 1u : 0u;
    }
}

// the turn of the bone `bone` against its setup pose, in degrees, 0 for no bone
static float joint_turn(const JointRoom *room, unsigned int bone)
{
    return (bone != REDDO2D_NONE) ? (room->pose.bones[bone].local.rotation - room->setup.bones[bone].local.rotation)
                                  : 0.0f;
}

// the turn of the bone `bone` in the world against its setup pose, in radians
static float joint_world(const JointRoom *room, unsigned int bone)
{
    const Reddo2dPoseBone *const now = &room->pose.bones[bone];
    const Reddo2dPoseBone *const rest = &room->rest.bones[bone];
    return arith_atan2_f32(now->c, now->a) - arith_atan2_f32(rest->c, rest->a);
}

// the limit of the mask `mask` at the turn `turn` round the body, in degrees
static float joint_limit(const float *mask, float turn)
{
    const float place = (turn < 0.0f) ? ((turn + 360.0f) / 45.0f) : (turn / 45.0f);
    const float low = arith_floor_f32(place);
    // the place is from 0 to 8
    const unsigned int first = (unsigned int)low % JOINT_EIGHTHS;
    const float part = place - low;
    return (mask[first] * (1.0f - part)) + (mask[(first + 1u) % JOINT_EIGHTHS] * part);
}

// The ball in a socket at the start of the chain `chain`. `over` is the bone that the limb hangs on
static void joint_ball_read(const JointRoom *room, const Reddo2dReachChain *chain, unsigned int over)
{
    const unsigned int first = chain->bone[0];
    const unsigned int level = (chain->level == 0u) ? 0u : 1u;
    const Reddo2dPoseBone *const start = &room->pose.bones[first];
    const Reddo2dPoseBone *const end = &room->pose.bones[chain->bone[1]];
    // the lean of the body goes out of the way, as the range is against the body
    const float lean = -joint_world(room, over);
    const float way[2] = {end->world_x - start->world_x, end->world_y - start->world_y};
    // a bar on the bone takes it out of the plane of the animation
    const float out_turn = joint_turn(room, chain->out[0]) / JOINT_DEGREES;
    const float flat = arith_cos_f32(out_turn);
    const float deep = arith_hypot_f32(way[0], way[1]) * arith_sin_f32(out_turn);
    const float across = ((way[0] * arith_cos_f32(lean)) - (way[1] * arith_sin_f32(lean))) * flat;
    const float down = ((way[0] * arith_sin_f32(lean)) + (way[1] * arith_cos_f32(lean))) * flat;
    const float twist = joint_turn(room, room->ids.twist[level]) / JOINT_DEGREES;
    const float side = (across * room->yaw[0]) - (deep * room->yaw[1]);
    const float front = (across * room->yaw[1]) + (deep * room->yaw[0]);
    const float own[2] = {(side * arith_cos_f32(twist)) + (front * arith_sin_f32(twist)),
                          (front * arith_cos_f32(twist)) - (side * arith_sin_f32(twist))};
    // the left limbs of the character are to the right of the page
    const Reddo2dSkeleton *const skeleton = room->args->skeleton_read;
    const float place = (float)skeleton->bones[first].value[REDDO2D_BONE_SIDE] +
                        (room->rest.bones[first].world_x - room->rest.bones[over].world_x);
    const float out = (place < 0.0f) ? -own[0] : own[0];
    const float whole = arith_hypot_f32(way[0], way[1]);
    if (whole <= 0.0f)
    {
        return;
    }
    const float angle = arith_acos_f32(arith_clamp_f32(down / whole, -1.0f, 1.0f)) * JOINT_DEGREES;
    const float limit = joint_limit(s_mask[1u - level], arith_atan2_f32(own[1], out) * JOINT_DEGREES);
    const int up = (level == 1u) && (angle > (180.0f - JOINT_UP));
    joint_over_put(room, first, (level == 1u) ? REDDO2D_JOINT_SHOULDER : REDDO2D_JOINT_HIP,
                   up ? 0.0f : (angle - limit));
}

// The hinge in the middle of the chain `chain`. An elbow bends to the front, and a knee to the back
static void joint_hinge_read(const JointRoom *room, const Reddo2dReachChain *chain)
{
    const Reddo2dPoseBone *const upper = &room->pose.bones[chain->bone[0]];
    const Reddo2dPoseBone *const lower = &room->pose.bones[chain->bone[1]];
    const unsigned int kind = (chain->level == 0u) ? REDDO2D_JOINT_KNEE : REDDO2D_JOINT_ELBOW;
    // the turn from the first bone to the second one, over 0 for a turn to the right
    const float turn =
        arith_atan2_f32((upper->a * lower->c) - (upper->c * lower->a), (upper->a * lower->a) + (upper->c * lower->c)) *
        JOINT_DEGREES;
    const float outs[2] = {joint_turn(room, chain->out[0]) / JOINT_DEGREES,
                           joint_turn(room, chain->out[1]) / JOINT_DEGREES};
    // the angle between the two bones in the room
    const float near = (arith_cos_f32(turn / JOINT_DEGREES) * arith_cos_f32(outs[0]) * arith_cos_f32(outs[1])) +
                       (arith_sin_f32(outs[0]) * arith_sin_f32(outs[1]));
    const float bend = arith_acos_f32(arith_clamp_f32(near, -1.0f, 1.0f)) * JOINT_DEGREES;
    joint_over_put(room, chain->bone[1], kind, bend - JOINT_BEND);
    if ((arith_abs_f32(room->yaw[1]) < JOINT_ASIDE) || (outs[0] != 0.0f) || (outs[1] != 0.0f))
    {
        return;
    }
    // the front is to the right of the page for a yaw of 90
    const float front = (room->yaw[1] > 0.0f) ? -turn : turn;
    const float right = (kind == REDDO2D_JOINT_KNEE) ? -front : front;
    joint_over_put(room, chain->bone[1], kind, (right < 0.0f) ? (bend - JOINT_BACK) : 0.0f);
}

// the turn of the shoulders against the hips, the turn of the head, and the lean of the trunk
static void joint_trunk_read(const JointRoom *room)
{
    const unsigned int trunk = room->ids.turn[REDDO2D_TURN_BODY];
    if (trunk == REDDO2D_NONE)
    {
        return;
    }
    const float twist = joint_turn(room, room->ids.twist[1]) - joint_turn(room, room->ids.twist[0]);
    joint_over_put(room, trunk, REDDO2D_JOINT_TWIST, arith_abs_f32(twist) - JOINT_TWIST);
    const float looks = joint_turn(room, room->ids.neck) - joint_turn(room, room->ids.twist[1]);
    joint_over_put(room, room->ids.turn[REDDO2D_TURN_HEAD], REDDO2D_JOINT_NECK,
                   (room->ids.neck != REDDO2D_NONE) ? (arith_abs_f32(looks) - JOINT_NECK) : 0.0f);
    const float lean = joint_turn(room, trunk);
    const int aside = arith_abs_f32(room->yaw[1]) >= JOINT_ASIDE;
    const int front = (lean * room->yaw[1]) > 0.0f;
    const float limit = aside ? (front ? JOINT_LEAN_FRONT : JOINT_LEAN_BACK) : JOINT_LEAN_SIDE;
    joint_over_put(room, trunk, REDDO2D_JOINT_LEAN, arith_abs_f32(lean) - limit);
}

unsigned int reddo2d_joint_measured(const Reddo2dJointCfg *args)
{
    const Reddo2dSkeleton *const skeleton = args->skeleton_read;
    *args->count_out = 0u;
    if (args->animation >= skeleton->count.animations)
    {
        return REDDO2D_RANGE;
    }
    JointRoom *const room = g_platform_guard->temporary_buf_alloc(EMBED_SIZEOF(JointRoom), args->owner);
    if (room == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    const Reddo2dAnimation *const animation = &skeleton->animations[args->animation];
    room->args = args;
    const unsigned int chains =
        EMBED_CALL(reddo2d_bone_id.found, Reddo2dBoneIdCfg, .skeleton_read = skeleton, .ids_out = &room->ids);
    EMBED_CALL(reddo2d_pose.setup, Reddo2dPoseCfg, .skeleton_read = skeleton, .pose = &room->setup,
               .skin = REDDO2D_NONE);
    room->rest = room->setup;
    EMBED_CALL(reddo2d_pose.world, Reddo2dPoseCfg, .pose = &room->rest);
    // a cosine and a sine are far inside a float
    room->yaw[0] = (float)arith_cos(animation->yaw * (ARITH_PI / 180.0));
    room->yaw[1] = (float)arith_sin(animation->yaw * (ARITH_PI / 180.0));
    // an additive animation is a change of another one, and it has no pose of its own
    const int poses = (chains != 0u) && (animation->additive == 0u);
    // an animation of a minute has a few thousand poses, which an unsigned int holds
    const unsigned int count = poses ? ((unsigned int)arith_ceil(animation->duration * JOINT_RATE) + 1u) : 0u;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        room->time = arith_min((double)at / JOINT_RATE, animation->duration);
        room->pose = room->setup;
        EMBED_CALL(reddo2d_pose.animated, Reddo2dPoseCfg, .skeleton_read = skeleton, .pose = &room->pose,
                   .animation = args->animation, .time = room->time);
        EMBED_CALL(reddo2d_pose.world, Reddo2dPoseCfg, .pose = &room->pose);
        for (unsigned int chain = 0u; chain < chains; chain += 1u)
        {
            joint_ball_read(room, &room->ids.reach[chain], room->ids.reach[chain].base);
            joint_hinge_read(room, &room->ids.reach[chain]);
        }
        joint_trunk_read(room);
    }
    g_platform_guard->buf_release(room, args->owner);
    return (chains != 0u) ? REDDO2D_READ : REDDO2D_RANGE;
}

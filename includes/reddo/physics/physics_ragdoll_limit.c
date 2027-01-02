// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// physics_ragdoll_limit.c: the limits of the joints of a ragdoll from a set of its poses. The angle of a joint in a
// pose is the angle of its bone less the angle of its reference bone. The first pose that counts is the center, and
// each angle goes inside half a turn of it. The least and the most of them are the range of the joint, and the range
// with the margin on each side is its limits. Then the ends of each bone at its limits give the range of each joint to
// an editor.
//
// The angle of a vector comes from CORDIC in 2.30, in whole numbers alone. Thus each target gives the same limits
#include "physics_ragdoll_internal.h"

// the count of the turns of CORDIC, one for each bit of an angle in 2.30
#define LIMIT_TURNS 30u

// the angle of the turn of each step of CORDIC, the arc tangent of 2 to the power -step, in 2.30
static const embed_i64 s_limit_arcs[LIMIT_TURNS] = {
    843314857LL, 497837829LL, 263043837LL, 133525159LL, 67021687LL, 33543516LL, 16775851LL, 8388437LL,
    4194283LL,   2097149LL,   1048576LL,   524288LL,    262144LL,   131072LL,   65536LL,    32768LL,
    16384LL,     8192LL,      4096LL,      2048LL,      1024LL,     512LL,      256LL,      128LL,
    64LL,        32LL,        16LL,        8LL,         4LL,        2LL};

// `value` divided by 2 to the power `shift`, toward 0 as a division goes. The shift of a value below 0 rounds down, and
// the add before it brings that back
static embed_i64 limit_part(embed_i64 value, unsigned int shift)
{
    return (value + ((value >> 63u) & ((1LL << shift) - 1LL))) >> shift;
}

// The angle of the vector `across`, `down` in radians in 16.16, from -pi up to pi. A vector to the left of x first
// turns a quarter turn onto its right side. Then each step of CORDIC turns it toward x by a smaller arc. The parts must
// stay inside 2 to the power 40
static embed_i64 limit_angle(embed_i64 across, embed_i64 down)
{
    const int left = across < 0;
    const int below = down < 0;
    embed_i64 x = left ? (below ? -down : down) : across;
    embed_i64 y = left ? (below ? across : -across) : down;
    embed_i64 angle = left ? (below ? -PHYSICS_HALF_PI_FINE : PHYSICS_HALF_PI_FINE) : 0;
    for (unsigned int turn = 0u; turn < LIMIT_TURNS; turn += 1u)
    {
        const embed_i64 step_x = limit_part(x, turn);
        const embed_i64 step_y = limit_part(y, turn);
        const int up = y > 0;
        x += up ? step_y : -step_y;
        y -= up ? step_x : -step_x;
        angle += up ? s_limit_arcs[turn] : -s_limit_arcs[turn];
    }
    return angle / (1LL << (PHYSICS_FINE_SHIFT - 16));
}

// `angle` in 16.16 taken inside half a turn of 0, from -pi up to pi. The angle must stay inside one and a half turns
static embed_i64 limit_wrapped(embed_i64 angle)
{
    const embed_i64 turn = 2LL * PHYSICS_PI;
    const embed_i64 above = (angle > PHYSICS_PI) ? (angle - turn) : angle;
    return (above <= -PHYSICS_PI) ? (above + turn) : above;
}

// The angle of the joint of `at` in the pose `pose`, into `angle_out`. The answer is 0 where its bone or its reference
// bone has no length, else 1
static int limit_posed(const PhysicsRagdoll *ragdoll, const embed_i32 *pose, unsigned int at, embed_i64 *angle_out)
{
    const unsigned int parent = ragdoll->parent[at];
    const unsigned int base = ragdoll->base[at];
    const embed_i64 bone_x = (embed_i64)pose[2u * at] - (embed_i64)pose[2u * parent];
    const embed_i64 bone_y = (embed_i64)pose[(2u * at) + 1u] - (embed_i64)pose[(2u * parent) + 1u];
    const embed_i64 reference_x = (embed_i64)pose[2u * parent] - (embed_i64)pose[2u * base];
    const embed_i64 reference_y = (embed_i64)pose[(2u * parent) + 1u] - (embed_i64)pose[(2u * base) + 1u];
    const int some = ((bone_x != 0) || (bone_y != 0)) && ((reference_x != 0) || (reference_y != 0));
    *angle_out = some ? limit_wrapped(limit_angle(bone_x, bone_y) - limit_angle(reference_x, reference_y)) : 0;
    return some;
}

// whether the point `at` of `ragdoll` swings with no drive of the body
static int limit_swings(const PhysicsRagdoll *ragdoll, unsigned int at)
{
    return ragdoll_marked(ragdoll, at, PHYSICS_MARK_LOOSE);
}

// The range of the joint of `at` over the `count` poses at `poses`. A loose point has its first angle alone. The
// joint of a loose point on the body has a range with the mark PHYSICS_MARK_HELD, and else none
static PhysicsRange limit_ranged(const PhysicsRagdoll *ragdoll, unsigned int at, const embed_i32 *poses,
                                 unsigned int count)
{
    const unsigned int parent = ragdoll->parent[at];
    const int jointed = parent < at;
    const int swings = limit_swings(ragdoll, at);
    const int chained = swings && jointed && limit_swings(ragdoll, parent);
    const int held = ragdoll_marked(ragdoll, at, PHYSICS_MARK_HELD);
    const int based = jointed && (ragdoll->base[at] < PHYSICS_POINTS) && (!swings || chained || held);
    embed_i64 center = 0;
    embed_i64 least = 0;
    embed_i64 most = 0;
    int counted = 0;
    for (unsigned int pose = 0u; based && (pose < count); pose += 1u)
    {
        embed_i64 angle = 0;
        const int some = limit_posed(ragdoll, &poses[(embed_word)pose * ragdoll->count * 2u], at, &angle);
        center = (some && !counted) ? angle : center;
        const embed_i64 apart = limit_wrapped(angle - center);
        const int ranges = some && !swings;
        least = (ranges && (apart < least)) ? apart : least;
        most = (ranges && (apart > most)) ? apart : most;
        counted = counted || some;
    }
    // a center inside pi and a range inside a whole turn fit 32 bits
    return (PhysicsRange){(embed_i32)(center + least), (embed_i32)(center + most), counted ? 1 : 0};
}

void physics_ragdoll_ranged(const PhysicsCfg *args)
{
    const PhysicsRagdoll *const ragdoll = args->ragdoll;
    const unsigned int count = (ragdoll->count < PHYSICS_POINTS) ? ragdoll->count : PHYSICS_POINTS;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        args->ranges_out[at] = limit_ranged(ragdoll, at, args->poses, args->count);
    }
}

void physics_ragdoll_limited(const PhysicsCfg *args)
{
    PhysicsRagdoll *const ragdoll = args->ragdoll;
    const unsigned int count = (ragdoll->count < PHYSICS_POINTS) ? ragdoll->count : PHYSICS_POINTS;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        const embed_i64 margin = limit_swings(ragdoll, at) ? PHYSICS_LOOSE_BEND : args->margin;
        const PhysicsRange range =
            (args->ranges != EMBED_NULL) ? args->ranges[at] : limit_ranged(ragdoll, at, args->poses, args->count);
        const embed_i64 low = (embed_i64)range.least - margin;
        const embed_i64 high = (embed_i64)range.most + margin;
        const int limits = (range.counted != 0) && ((high - low) < (2LL * PHYSICS_PI));
        // limits less than a whole turn apart fit 32 bits
        ragdoll->low[at] = limits ? (embed_i32)low : 0;
        ragdoll->high[at] = limits ? (embed_i32)high : 0;
        const unsigned int others = ragdoll->marks[at] & (unsigned int)~PHYSICS_MARK_LIMITED;
        // the marks of a point fit a byte
        ragdoll->marks[at] = (unsigned char)(others | (limits ? PHYSICS_MARK_LIMITED : 0u));
    }
}

void physics_ragdoll_spanned(const PhysicsCfg *args)
{
    const PhysicsRagdoll *const ragdoll = args->ragdoll;
    const unsigned int count = (ragdoll->count < PHYSICS_POINTS) ? ragdoll->count : PHYSICS_POINTS;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        const unsigned int parent = ragdoll->parent[at];
        const unsigned int base = ragdoll->base[at];
        const int limits =
            (parent < at) && (base < PHYSICS_POINTS) && ragdoll_marked(ragdoll, at, PHYSICS_MARK_LIMITED);
        embed_i32 *const span = &args->spans_out[4u * at];
        span[0] = ragdoll->x[at];
        span[1] = ragdoll->y[at];
        span[2] = ragdoll->x[at];
        span[3] = ragdoll->y[at];
        if (!limits)
        {
            continue;
        }
        // a mirror turns each angle of a joint the other way, and the low limit comes from the high
        const embed_i64 low = args->mirrored ? -(embed_i64)ragdoll->high[at] : (embed_i64)ragdoll->low[at];
        const embed_i64 high = args->mirrored ? -(embed_i64)ragdoll->low[at] : (embed_i64)ragdoll->high[at];
        const embed_i64 reference = limit_angle((embed_i64)ragdoll->x[parent] - (embed_i64)ragdoll->x[base],
                                                (embed_i64)ragdoll->y[parent] - (embed_i64)ragdoll->y[base]);
        const embed_i64 length = ragdoll->rest[at];
        // A length inside 2 to the power 31 times a sine inside 2 to the power 30 fits 61 bits. The end lies
        // inside the length of the bone from its parent, which 32 bits hold
        span[0] = (embed_i32)(ragdoll->x[parent] + ((length * physics_cosine(reference + low)) >> PHYSICS_FINE_SHIFT));
        span[1] = (embed_i32)(ragdoll->y[parent] + ((length * physics_sine(reference + low)) >> PHYSICS_FINE_SHIFT));
        span[2] = (embed_i32)(ragdoll->x[parent] + ((length * physics_cosine(reference + high)) >> PHYSICS_FINE_SHIFT));
        span[3] = (embed_i32)(ragdoll->y[parent] + ((length * physics_sine(reference + high)) >> PHYSICS_FINE_SHIFT));
    }
}

embed_i32 physics_ragdoll_leaned(const PhysicsCfg *args)
{
    const PhysicsRagdoll *const ragdoll = args->ragdoll;
    const unsigned int count = (ragdoll->count < PHYSICS_POINTS) ? ragdoll->count : PHYSICS_POINTS;
    unsigned int top = 0u;
    for (unsigned int at = 1u; at < count; at += 1u)
    {
        top = (ragdoll->upright[at] != 0u) ? at : top;
    }
    // up is the first axis of the angle, and x the second. An angle inside half a turn fits 32 bits
    return (embed_i32)limit_angle((embed_i64)ragdoll->y[0] - (embed_i64)ragdoll->y[top],
                                  (embed_i64)ragdoll->x[top] - (embed_i64)ragdoll->x[0]);
}

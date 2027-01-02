// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// physics_ragdoll_test.c: the check of the ragdoll against numbers worked out by hand. A point at its target stays. A
// drive with the critical damping comes to its target with no overshoot, and a drive with little damping overshoots.
// A drive with the whole stiffness is rigid.
// A drive follows a target that moves with no lag. A link keeps its length, and the two ends share a throw.
//
// Gravity pulls a point onto the floor and onto a tile. A point that hits the floor comes back by its restitution.
// Static friction holds a slow point on the floor, and dynamic friction slows a fast point by its share of gravity.
//
// A joint limit holds the bone of a joint inside its angles, and a mirrored ragdoll mirrors its limits. The limits of a
// set of poses are the range of each joint and a margin. A stiff ragdoll stands as its pose stands, and a slack ragdoll
// falls flat.
//
// A limp body in the air with no gravity keeps its momentum, and its spin does not turn round. A limp body that falls
// on a floor gets no energy from it, comes to rest and stays there. A tile with a surface changes a slide and a bounce.
//
// A strong body comes to a new pose and stands still in it, and friction does not hold its foot away from the pose. A
// limp body lies on a tile by its radius, and a point that starts nearer does not jump. A limp
// body that gets the whole stiffness in one step keeps the length of its bones
#include "../../../../../../includes/reddo/physics/physics.h"
#include "../../../check/check.h"
#include "base/arith/arith.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform.h"

#define CHECK_PIXELS(pixels_) ((embed_i32)(pixels_) * PHYSICS_ONE)

// the ragdoll of each check, made again by each check
static PhysicsRagdoll s_ragdoll;

// the room of each ragdoll of the check, and the cells of the one above and of the copies of it
#define CHECK_ROOM 128u
#define CHECK_CELL_WORDS 2048u
static embed_u64 s_cell[CHECK_CELL_WORDS];
static embed_u64 s_copies[2][CHECK_CELL_WORDS];

// the ragdoll of the check with `count` points, each value of them 0
static void ragdoll_cleared(unsigned int count)
{
    EMBED_CALL(memor.set, MemoriaCfg, .dst = s_cell, .val = 0u, .bytes = EMBED_SIZEOF(s_cell));
    EMBED_CALL(physics_ragdoll.laid, PhysicsCfg, .ragdoll = &s_ragdoll, .cell = s_cell, .count = CHECK_ROOM);
    s_ragdoll.count = count;
}

// a copy of the ragdoll of the check in the cell `place` of the copies
static PhysicsRagdoll ragdoll_copied(unsigned int place)
{
    PhysicsRagdoll copy = {0};
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_copies[place], .src = s_cell, .bytes = EMBED_SIZEOF(s_cell));
    EMBED_CALL(physics_ragdoll.laid, PhysicsCfg, .ragdoll = &copy, .cell = s_copies[place], .count = CHECK_ROOM);
    copy.count = s_ragdoll.count;
    copy.batches = s_ragdoll.batches;
    return copy;
}

// whether the ragdoll of the check and its copy in the cell `place` have the same bytes in each table
static int ragdoll_kept(unsigned int place)
{
    return EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_cell, .other = s_copies[place], .bytes = EMBED_SIZEOF(s_cell)) ==
           0;
}

// the mark `mark` on each of the first 32 points of `ragdoll` whose bit is in `points`, and off each other one
static void marks_put(PhysicsRagdoll *ragdoll, unsigned int mark, embed_u32 points)
{
    for (unsigned int at = 0u; at < 32u; at += 1u)
    {
        const unsigned int others = ragdoll->marks[at] & ~mark;
        // the marks of a point fit a byte
        ragdoll->marks[at] = (unsigned char)(others | ((((points >> at) & 1u) != 0u) ? mark : 0u));
    }
}

// the first 32 points of `ragdoll` that have the mark `mark`, as bits
static embed_u32 marks_of(const PhysicsRagdoll *ragdoll, unsigned int mark)
{
    embed_u32 points = 0u;
    for (unsigned int at = 0u; at < 32u; at += 1u)
    {
        points |= ((ragdoll->marks[at] & mark) != 0u) ? (1u << at) : 0u;
    }
    return points;
}

// a grid of 8 by 8 tiles of 16 pixels, with a floor along row 7
static unsigned char s_grid[64];
static unsigned char s_grid_down[64];

// a grid of one solid tile with the first surface
static const unsigned char s_grid_rubber[1] = {2u};

// The point `at` at rest at `x`, `y` in pixels, with its target there, linked to `parent`
static void point_put(unsigned int at, embed_i32 x, embed_i32 y, unsigned int parent)
{
    s_ragdoll.x[at] = CHECK_PIXELS(x);
    s_ragdoll.y[at] = CHECK_PIXELS(y);
    s_ragdoll.x_previous[at] = CHECK_PIXELS(x);
    s_ragdoll.y_previous[at] = CHECK_PIXELS(y);
    s_ragdoll.target_x[at] = CHECK_PIXELS(x);
    s_ragdoll.target_y[at] = CHECK_PIXELS(y);
    s_ragdoll.target_x_previous[at] = CHECK_PIXELS(x);
    s_ragdoll.target_y_previous[at] = CHECK_PIXELS(y);
    // the parent of a point is below PHYSICS_POINTS, or PHYSICS_NO_PARENT, which 16 bits hold
    s_ragdoll.parent[at] = (embed_u16)parent;
}

// whether `value` lies within `reach` of `expected`
static int near_to(embed_i32 value, embed_i32 expected, embed_i32 reach)
{
    const embed_i32 apart = value - expected;
    return (apart <= reach) && (apart >= -reach);
}

// The angle in radians of the bone from `parent` to `at` from the bone from `base` to `parent`
static double bend_of(unsigned int base, unsigned int parent, unsigned int at)
{
    const double reference_x = (double)(s_ragdoll.x[parent] - s_ragdoll.x[base]);
    const double reference_y = (double)(s_ragdoll.y[parent] - s_ragdoll.y[base]);
    const double bone_x = (double)(s_ragdoll.x[at] - s_ragdoll.x[parent]);
    const double bone_y = (double)(s_ragdoll.y[at] - s_ragdoll.y[parent]);
    return arith_atan2((reference_x * bone_y) - (reference_y * bone_x),
                       (reference_x * bone_x) + (reference_y * bone_y));
}

// One point pulled toward a target 10 pixels away by the stiffness `stiffness` and the damping ratio `ratio`. The
// answer is the most place across that the point reaches in 60 steps, and `last_out` takes its place after them
static embed_i32 drive_most(embed_i32 stiffness, embed_i32 ratio, embed_i32 *last_out)
{
    ragdoll_cleared(1u);
    point_put(0u, 0, 0, PHYSICS_NO_PARENT);
    s_ragdoll.target_x[0] = CHECK_PIXELS(10);
    s_ragdoll.target_x_previous[0] = CHECK_PIXELS(10);
    EMBED_CALL(physics_ragdoll.batched, PhysicsCfg, .ragdoll = &s_ragdoll);
    embed_i32 most = 0;
    for (unsigned int step = 0u; step < 60u; step += 1u)
    {
        EMBED_CALL(physics_ragdoll.stepped, PhysicsCfg, .ragdoll = &s_ragdoll, .stiffness = stiffness,
                   .damping_ratio = ratio);
        most = (s_ragdoll.x[0] > most) ? s_ragdoll.x[0] : most;
    }
    *last_out = s_ragdoll.x[0];
    return most;
}

static void point_checked(void)
{
    ragdoll_cleared(1u);
    point_put(0u, 7, 9, PHYSICS_NO_PARENT);
    EMBED_CALL(physics_ragdoll.batched, PhysicsCfg, .ragdoll = &s_ragdoll);
    EMBED_CALL(physics_ragdoll.stepped, PhysicsCfg, .ragdoll = &s_ragdoll, .stiffness = PHYSICS_ONE / 4,
               .damping_ratio = PHYSICS_ONE);
    check_that((s_ragdoll.x[0] == CHECK_PIXELS(7)) && (s_ragdoll.y[0] == CHECK_PIXELS(9)),
               "a point at rest at its target stays");
    embed_i32 last = 0;
    const embed_i32 critical = drive_most(PHYSICS_ONE / 2, PHYSICS_ONE, &last);
    // the shares cut toward 0, and the drive can stop a few parts of 65536 past its target
    check_that((critical <= (CHECK_PIXELS(10) + (PHYSICS_ONE / 256))) &&
                   near_to(last, CHECK_PIXELS(10), PHYSICS_ONE / 16),
               "a drive with the critical damping comes to its target with no overshoot");
    const embed_i32 loose = drive_most(PHYSICS_ONE / 2, PHYSICS_ONE / 10, &last);
    check_that(loose > (CHECK_PIXELS(10) + PHYSICS_ONE), "a drive with a tenth of the critical damping overshoots");
    const embed_i32 rigid = drive_most(PHYSICS_ONE, PHYSICS_ONE / 10, &last);
    ragdoll_cleared(1u);
    point_put(0u, 0, 0, PHYSICS_NO_PARENT);
    s_ragdoll.target_x[0] = CHECK_PIXELS(10);
    s_ragdoll.target_x_previous[0] = CHECK_PIXELS(10);
    EMBED_CALL(physics_ragdoll.batched, PhysicsCfg, .ragdoll = &s_ragdoll);
    EMBED_CALL(physics_ragdoll.stepped, PhysicsCfg, .ragdoll = &s_ragdoll, .stiffness = PHYSICS_ONE,
               .damping_ratio = PHYSICS_ONE / 10);
    check_that((s_ragdoll.x[0] == CHECK_PIXELS(10)) && (rigid == CHECK_PIXELS(10)) && (last == CHECK_PIXELS(10)),
               "a drive with the whole stiffness is rigid: it comes to its target in one step and stays");
    ragdoll_cleared(1u);
    point_put(0u, 0, 0, PHYSICS_NO_PARENT);
    EMBED_CALL(physics_ragdoll.batched, PhysicsCfg, .ragdoll = &s_ragdoll);
    for (unsigned int step = 0u; step < 60u; step += 1u)
    {
        s_ragdoll.target_x_previous[0] = s_ragdoll.target_x[0];
        s_ragdoll.target_x[0] += CHECK_PIXELS(2);
        EMBED_CALL(physics_ragdoll.stepped, PhysicsCfg, .ragdoll = &s_ragdoll, .stiffness = PHYSICS_ONE / 2,
                   .damping_ratio = PHYSICS_ONE);
    }
    check_that(near_to(s_ragdoll.x[0], s_ragdoll.target_x[0], PHYSICS_ONE / 16),
               "a drive follows a target that moves 2 pixels for each step with no lag");
}

static void link_checked(void)
{
    ragdoll_cleared(2u);
    point_put(0u, 0, 0, PHYSICS_NO_PARENT);
    point_put(1u, 10, 0, 0u);
    s_ragdoll.rest[1] = CHECK_PIXELS(10);
    s_ragdoll.x_previous[1] = CHECK_PIXELS(5);
    EMBED_CALL(physics_ragdoll.batched, PhysicsCfg, .ragdoll = &s_ragdoll);
    EMBED_CALL(physics_ragdoll.stepped, PhysicsCfg, .ragdoll = &s_ragdoll);
    check_that((s_ragdoll.x[0] == (CHECK_PIXELS(5) / 2)) && (s_ragdoll.x[1] == (CHECK_PIXELS(25) / 2)),
               "a throw of one end of a link of 10 pixels at 5 pixels moves both ends 2.5 pixels");
}

static void floor_checked(void)
{
    ragdoll_cleared(1u);
    point_put(0u, 0, 0, PHYSICS_NO_PARENT);
    EMBED_CALL(physics_ragdoll.batched, PhysicsCfg, .ragdoll = &s_ragdoll);
    for (unsigned int step = 0u; step < 3u; step += 1u)
    {
        EMBED_CALL(physics_ragdoll.stepped, PhysicsCfg, .ragdoll = &s_ragdoll, .pull_y = PHYSICS_ONE,
                   .floor = CHECK_PIXELS(5) / 2);
    }
    check_that(s_ragdoll.y[0] == (CHECK_PIXELS(5) / 2), "gravity pulls a point onto the floor, and the floor stops it");
    for (unsigned int at = 0u; at < 8u; at += 1u)
    {
        s_grid[56u + at] = 1u;
        s_grid_down[(at * 8u) + 7u] = 1u;
    }
    const PhysicsTiles tiles = {.solid = s_grid,
                                .solid_down = s_grid_down,
                                .columns = 8u,
                                .rows = 8u,
                                .width = CHECK_PIXELS(16),
                                .height = CHECK_PIXELS(16)};
    point_put(0u, 40, 100, PHYSICS_NO_PARENT);
    s_ragdoll.y_previous[0] = CHECK_PIXELS(80);
    EMBED_CALL(physics_ragdoll.stepped, PhysicsCfg, .ragdoll = &s_ragdoll, .tiles = &tiles);
    check_that(s_ragdoll.y[0] == (CHECK_PIXELS(112) - 1), "a point that falls 20 pixels stops on the top of a tile");
    point_put(0u, 0, 96, PHYSICS_NO_PARENT);
    s_ragdoll.y_previous[0] = CHECK_PIXELS(88);
    EMBED_CALL(physics_ragdoll.stepped, PhysicsCfg, .ragdoll = &s_ragdoll, .restitution = PHYSICS_ONE / 2,
               .floor = CHECK_PIXELS(100));
    check_that((s_ragdoll.y[0] - s_ragdoll.y_previous[0]) == -CHECK_PIXELS(4),
               "a point that hits the floor at 8 pixels for each step comes back at 4");
}

static void friction_checked(void)
{
    ragdoll_cleared(1u);
    point_put(0u, 20, 50, PHYSICS_NO_PARENT);
    s_ragdoll.x_previous[0] = CHECK_PIXELS(20) - (PHYSICS_ONE / 10);
    EMBED_CALL(physics_ragdoll.batched, PhysicsCfg, .ragdoll = &s_ragdoll);
    EMBED_CALL(physics_ragdoll.stepped, PhysicsCfg, .ragdoll = &s_ragdoll, .pull_y = PHYSICS_ONE,
               .static_friction = PHYSICS_ONE, .floor = CHECK_PIXELS(50));
    check_that((s_ragdoll.x[0] == CHECK_PIXELS(20)) && (s_ragdoll.x_previous[0] == CHECK_PIXELS(20)),
               "static friction holds a point that slides a tenth of a pixel for each step on the floor");
    point_put(0u, 20, 50, PHYSICS_NO_PARENT);
    s_ragdoll.x_previous[0] = CHECK_PIXELS(16);
    EMBED_CALL(physics_ragdoll.stepped, PhysicsCfg, .ragdoll = &s_ragdoll, .pull_y = PHYSICS_ONE,
               .static_friction = PHYSICS_ONE, .dynamic_friction = PHYSICS_ONE / 2, .floor = CHECK_PIXELS(50));
    check_that((s_ragdoll.x[0] - s_ragdoll.x_previous[0]) == ((CHECK_PIXELS(7)) / 2),
               "dynamic friction takes half of the gravity off a slide of 4 pixels for each step");
}

// A chain of three points from 0, 0 along x, with its tip bent a quarter turn down. The joint of the tip has the
// limits `low` and `high` where `limited` is 1. The answer is the bend of the tip after one step
static double limit_bend(embed_i32 low, embed_i32 high, int limited, int mirrored)
{
    ragdoll_cleared(3u);
    point_put(0u, 0, 0, PHYSICS_NO_PARENT);
    point_put(1u, 10, 0, 0u);
    point_put(2u, 10, 10, 1u);
    s_ragdoll.target_x[2] = CHECK_PIXELS(20);
    s_ragdoll.target_y[2] = 0;
    s_ragdoll.target_x_previous[2] = CHECK_PIXELS(20);
    s_ragdoll.target_y_previous[2] = 0;
    s_ragdoll.rest[1] = CHECK_PIXELS(10);
    s_ragdoll.rest[2] = CHECK_PIXELS(10);
    EMBED_CALL(physics_ragdoll.batched, PhysicsCfg, .ragdoll = &s_ragdoll);
    s_ragdoll.low[2] = low;
    s_ragdoll.high[2] = high;
    marks_put(&s_ragdoll, PHYSICS_MARK_LIMITED, limited ? (1u << 2u) : 0u);
    EMBED_CALL(physics_ragdoll.stepped, PhysicsCfg, .ragdoll = &s_ragdoll, .mirrored = mirrored);
    return bend_of(0u, 1u, 2u);
}

static void limit_checked(void)
{
    const double held = limit_bend(-PHYSICS_ONE / 10, PHYSICS_ONE / 10, 1, 0);
    check_that((held <= 0.11) && (held >= -0.11),
               "a limit of a tenth of a radian either way holds a tip bent a quarter turn");
    const double free = limit_bend(-PHYSICS_ONE / 10, PHYSICS_ONE / 10, 0, 0);
    check_that(free > 1.2, "a joint with no limit stays bent near a quarter turn");
    const double mirrored = limit_bend(-(PHYSICS_ONE * 3) / 10, -(PHYSICS_ONE * 2) / 10, 1, 1);
    // the turn onto a limit gives the tip a speed, and the tip comes to rest inside the limits
    check_that(
        (mirrored <= 0.31) && (mirrored >= 0.19),
        "a mirrored ragdoll mirrors the limits of -0.3 to -0.2 radians to 0.2 to 0.3, and holds the tip inside them");
}

// The limits of three poses of a chain from 0, 0 along x, whose tip bends 0, 0.2 and -0.1 radians, with a margin of
// 0.05 radians. Then a margin of 4 radians passes a whole turn, and the joint takes no limit
static void limited_checked(void)
{
    static embed_i32 poses[3u * 3u * 2u];
    const double bends[3] = {0.0, 0.2, -0.1};
    for (unsigned int pose = 0u; pose < 3u; pose += 1u)
    {
        embed_i32 *const place = &poses[pose * 3u * 2u];
        place[2] = CHECK_PIXELS(10);
        place[4] = CHECK_PIXELS(10) + (embed_i32)arith_round_whole(arith_cos(bends[pose]) * 655360.0);
        place[5] = (embed_i32)arith_round_whole(arith_sin(bends[pose]) * 655360.0);
    }
    ragdoll_cleared(3u);
    point_put(0u, 0, 0, PHYSICS_NO_PARENT);
    point_put(1u, 10, 0, 0u);
    point_put(2u, 20, 0, 1u);
    EMBED_CALL(physics_ragdoll.batched, PhysicsCfg, .ragdoll = &s_ragdoll);
    EMBED_CALL(physics_ragdoll.limited, PhysicsCfg, .ragdoll = &s_ragdoll, .poses = poses, .count = 3u,
               .margin = PHYSICS_ONE / 20);
    const embed_i32 low = (embed_i32)arith_round_whole(-0.15 * 65536.0);
    const embed_i32 high = (embed_i32)arith_round_whole(0.25 * 65536.0);
    check_that((marks_of(&s_ragdoll, PHYSICS_MARK_LIMITED) == (1u << 2u)) && near_to(s_ragdoll.low[2], low, 32) &&
                   near_to(s_ragdoll.high[2], high, 32),
               "the limits of a tip that bends from -0.1 to 0.2 radians, with a margin of 0.05, are -0.15 and 0.25");
    EMBED_CALL(physics_ragdoll.limited, PhysicsCfg, .ragdoll = &s_ragdoll, .poses = poses, .count = 3u,
               .margin = PHYSICS_ONE * 4);
    check_that(marks_of(&s_ragdoll, PHYSICS_MARK_LIMITED) == 0u,
               "a range and a margin past a whole turn give no limit");
    PhysicsRange ranges[PHYSICS_POINTS];
    EMBED_CALL(physics_ragdoll.ranged, PhysicsCfg, .ragdoll = &s_ragdoll, .poses = poses, .count = 3u,
               .ranges_out = ranges);
    EMBED_CALL(physics_ragdoll.limited, PhysicsCfg, .ragdoll = &s_ragdoll, .ranges = ranges,
               .margin = PHYSICS_ONE / 20);
    const embed_i32 shared[2] = {s_ragdoll.low[2], s_ragdoll.high[2]};
    EMBED_CALL(physics_ragdoll.limited, PhysicsCfg, .ragdoll = &s_ragdoll, .poses = poses, .count = 3u,
               .margin = PHYSICS_ONE / 20);
    check_that((marks_of(&s_ragdoll, PHYSICS_MARK_LIMITED) == (1u << 2u)) && (shared[0] == s_ragdoll.low[2]) &&
                   (shared[1] == s_ragdoll.high[2]) && (ranges[1].counted == 0) && (ranges[3].counted == 0),
               "the limits from the ranges of the joints are those from the poses");
}

static void ragdoll_checked(void)
{
    ragdoll_cleared(2u);
    point_put(0u, 50, 20, PHYSICS_NO_PARENT);
    point_put(1u, 50, 30, 0u);
    s_ragdoll.rest[1] = CHECK_PIXELS(10);
    EMBED_CALL(physics_ragdoll.batched, PhysicsCfg, .ragdoll = &s_ragdoll);
    for (unsigned int step = 0u; step < 120u; step += 1u)
    {
        EMBED_CALL(physics_ragdoll.stepped, PhysicsCfg, .ragdoll = &s_ragdoll, .stiffness = PHYSICS_ONE / 2,
                   .damping_ratio = PHYSICS_ONE, .pull_y = PHYSICS_ONE / 5, .floor = CHECK_PIXELS(60));
    }
    check_that(near_to(s_ragdoll.y[0], CHECK_PIXELS(20), PHYSICS_ONE / 32) &&
                   near_to(s_ragdoll.y[1], CHECK_PIXELS(30), PHYSICS_ONE / 32) &&
                   (s_ragdoll.x[0] == CHECK_PIXELS(50)) && (s_ragdoll.x[1] == CHECK_PIXELS(50)),
               "a stiff ragdoll stands at its pose, and its springs hold the gravity of the body");
    s_ragdoll.x[1] += PHYSICS_ONE;
    for (unsigned int step = 0u; step < 240u; step += 1u)
    {
        EMBED_CALL(physics_ragdoll.stepped, PhysicsCfg, .ragdoll = &s_ragdoll, .pull_y = PHYSICS_ONE / 5,
                   .floor = CHECK_PIXELS(60));
    }
    const embed_i32 across = s_ragdoll.x[1] - s_ragdoll.x[0];
    check_that((s_ragdoll.y[0] == CHECK_PIXELS(60)) && (s_ragdoll.y[1] == CHECK_PIXELS(60)) &&
                   near_to((across < 0) ? -across : across, CHECK_PIXELS(10), PHYSICS_ONE / 8),
               "a slack ragdoll falls flat on the floor, and its link keeps 10 pixels");
}

static void bent_checked(void)
{
    ragdoll_cleared(3u);
    point_put(0u, 0, 0, PHYSICS_NO_PARENT);
    point_put(1u, 10, 0, 0u);
    point_put(2u, 20, 0, 1u);
    s_ragdoll.rest[1] = CHECK_PIXELS(10);
    s_ragdoll.rest[2] = CHECK_PIXELS(10);
    for (unsigned int at = 1u; at < 3u; at += 1u)
    {
        s_ragdoll.y[at] = s_ragdoll.x[at];
        s_ragdoll.x[at] = 0;
        s_ragdoll.y_previous[at] = s_ragdoll.y[at];
        s_ragdoll.x_previous[at] = 0;
    }
    EMBED_CALL(physics_ragdoll.batched, PhysicsCfg, .ragdoll = &s_ragdoll);
    for (unsigned int step = 0u; step < 60u; step += 1u)
    {
        EMBED_CALL(physics_ragdoll.stepped, PhysicsCfg, .ragdoll = &s_ragdoll, .stiffness = PHYSICS_ONE / 4,
                   .falloff = PHYSICS_ONE, .damping_ratio = PHYSICS_ONE);
    }
    const double bend = bend_of(0u, 1u, 2u);
    check_that((s_ragdoll.x[1] > CHECK_PIXELS(9)) && (bend < 0.05) && (bend > -0.05),
               "a joint on the root swings to the pose in 60 steps, and the tip keeps the straight bend of its pose");
}

// The batches of a body of 20 points. It has a spine of 4 from the root, and four limbs of 4 from the root and the top
// of the spine. No two joints of a batch meet, and the batches hold each joint once
static void batch_checked(void)
{
    ragdoll_cleared(20u);
    for (unsigned int at = 0u; at < 20u; at += 1u)
    {
        const unsigned int limb = (at < 4u) ? 0u : ((at - 4u) / 4u);
        const unsigned int first = (at < 4u) ? 0u : (4u + (limb * 4u));
        const unsigned int start = (limb < 2u) ? 0u : 3u;
        const unsigned int parent = (at == 0u) ? PHYSICS_NO_PARENT : ((at == first) ? start : (at - 1u));
        point_put(at, 100 + (embed_i32)(at * 3u), 80 - (embed_i32)(at * 2u), parent);
        s_ragdoll.upright[at] = (unsigned char)(at < 4u);
    }
    EMBED_CALL(physics_ragdoll.batched, PhysicsCfg, .ragdoll = &s_ragdoll);
    embed_u32 seen = 0u;
    int apart = 1;
    unsigned int first = 0u;
    for (unsigned int batch = 0u; batch < s_ragdoll.batches; batch += 1u)
    {
        embed_u32 touched = 0u;
        for (unsigned int joint = first; joint < s_ragdoll.batch_end[batch]; joint += 1u)
        {
            const unsigned int at = s_ragdoll.order[joint];
            const embed_u32 points = (1u << at) | (1u << s_ragdoll.parent[at]);
            apart = apart && ((touched & points) == 0u) && ((seen & (1u << at)) == 0u);
            touched |= points;
            seen |= 1u << at;
        }
        apart = apart && ((s_ragdoll.batch_end[batch] - first) <= PHYSICS_LANES);
        first = s_ragdoll.batch_end[batch];
    }
    check_that(apart && (seen == 0x000ffffeu),
               "each joint is in one batch, and no two joints of a batch share a point");
    check_that(
        (s_ragdoll.base[4] == 1u) && (s_ragdoll.base[5] == 0u) && (s_ragdoll.base[1] == PHYSICS_NO_PARENT),
        "a joint on the root takes the upright child of the root as its base, and a deeper joint its grandparent");
}

// The body of the batch check stepped 60 times by the vector form and by the scalar form. It starts off its pose,
// with a floor, tiles, limits, friction, restitution and wind. Its mirror changes at the half. The two give the same
// places to the bit
static void lanes_checked(void)
{
    batch_checked();
    for (unsigned int at = 0u; at < 20u; at += 1u)
    {
        s_ragdoll.x[at] += CHECK_PIXELS((int)(at % 5u)) - (PHYSICS_ONE / 3);
        s_ragdoll.y[at] -= CHECK_PIXELS((int)(at % 3u)) + (PHYSICS_ONE / 7);
        s_ragdoll.rest[at] = (at == 0u) ? 0 : CHECK_PIXELS(4);
        s_ragdoll.mass[at] = CHECK_PIXELS(1 + (int)(at % 4u));
        s_ragdoll.low[at] = -(PHYSICS_ONE * (embed_i32)(1u + (at % 3u))) / 4;
        s_ragdoll.high[at] = (PHYSICS_ONE * (embed_i32)(1u + (at % 2u))) / 3;
    }
    EMBED_CALL(physics_ragdoll.batched, PhysicsCfg, .ragdoll = &s_ragdoll);
    marks_put(&s_ragdoll, PHYSICS_MARK_LIMITED, 0x000aa5a0u);
    PhysicsRagdoll scalar = ragdoll_copied(0u);
    // each second tile of the floor has a surface, and the two forms read it alike
    const PhysicsTileSurface wax = {PHYSICS_ONE / 5, PHYSICS_ONE / 9, PHYSICS_ONE / 3};
    static unsigned char waxed[64];
    static unsigned char waxed_down[64];
    for (unsigned int at = 0u; at < 64u; at += 1u)
    {
        waxed[at] = (s_grid[at] != 0u) ? (unsigned char)(1u + (at % 2u)) : 0u;
        waxed_down[((at % 8u) * 8u) + (at / 8u)] = waxed[at];
    }
    const PhysicsTiles tiles = {.solid = waxed,
                                .solid_down = waxed_down,
                                .columns = 8u,
                                .rows = 8u,
                                .width = CHECK_PIXELS(16),
                                .height = CHECK_PIXELS(16),
                                .surfaces = &wax,
                                .surfaces_count = 1u};
    for (unsigned int step = 0u; step < 60u; step += 1u)
    {
        const embed_i32 stiffness = (step < 30u) ? (PHYSICS_ONE * 9) / 10 : 0;
        const int mirrored = step >= 30u;
        EMBED_CALL(physics_ragdoll.stepped, PhysicsCfg, .ragdoll = &s_ragdoll, .stiffness = stiffness,
                   .falloff = (PHYSICS_ONE * 17) / 20, .damping_ratio = (PHYSICS_ONE * 3) / 5,
                   .pull_x = PHYSICS_ONE / 50, .pull_y = PHYSICS_ONE / 4, .static_friction = (PHYSICS_ONE * 4) / 5,
                   .dynamic_friction = PHYSICS_ONE / 2, .restitution = PHYSICS_ONE / 5, .tiles = &tiles,
                   .floor = CHECK_PIXELS(90), .mirrored = mirrored);
        EMBED_CALL(physics_ragdoll.stepped_scalar, PhysicsCfg, .ragdoll = &scalar, .stiffness = stiffness,
                   .falloff = (PHYSICS_ONE * 17) / 20, .damping_ratio = (PHYSICS_ONE * 3) / 5,
                   .pull_x = PHYSICS_ONE / 50, .pull_y = PHYSICS_ONE / 4, .static_friction = (PHYSICS_ONE * 4) / 5,
                   .dynamic_friction = PHYSICS_ONE / 2, .restitution = PHYSICS_ONE / 5, .tiles = &tiles,
                   .floor = CHECK_PIXELS(90), .mirrored = mirrored);
    }
    const int same = ragdoll_kept(0u);
    check_that(same, "the lanes and the scalar form give the same places over 60 steps, stiff and then limp");
}

// The motion of the ragdoll in pixels for each step. It has its mass, and the place and the speed of its center. Then
// come its moment of momentum about the center, its energy under a gravity, and the square of the most speed of a point
typedef struct
{
    double mass;
    double x;
    double y;
    double speed_x;
    double speed_y;
    double moment;
    double energy;
    double fastest;
} BodyMotion;

// the motion of the ragdoll under the gravity `gravity`, where each end of a bone has half of its mass
static BodyMotion motion_of(double gravity)
{
    double mass[PHYSICS_POINTS] = {0.0};
    BodyMotion motion = {0};
    for (unsigned int at = 0u; at < s_ragdoll.count; at += 1u)
    {
        const double bone = (double)s_ragdoll.mass[at] / PHYSICS_ONE;
        const int jointed = s_ragdoll.parent[at] < at;
        mass[at] += jointed ? (bone / 2.0) : bone;
        mass[jointed ? s_ragdoll.parent[at] : at] += jointed ? (bone / 2.0) : 0.0;
    }
    for (unsigned int at = 0u; at < s_ragdoll.count; at += 1u)
    {
        motion.mass += mass[at];
        motion.x += (mass[at] * (double)s_ragdoll.x[at]) / PHYSICS_ONE;
        motion.y += (mass[at] * (double)s_ragdoll.y[at]) / PHYSICS_ONE;
    }
    motion.x /= motion.mass;
    motion.y /= motion.mass;
    for (unsigned int at = 0u; at < s_ragdoll.count; at += 1u)
    {
        const double x = ((double)s_ragdoll.x[at] / PHYSICS_ONE) - motion.x;
        const double y = ((double)s_ragdoll.y[at] / PHYSICS_ONE) - motion.y;
        const double across = (double)(s_ragdoll.x[at] - s_ragdoll.x_previous[at]) / PHYSICS_ONE;
        const double down = (double)(s_ragdoll.y[at] - s_ragdoll.y_previous[at]) / PHYSICS_ONE;
        const double square = (across * across) + (down * down);
        motion.speed_x += (mass[at] * across) / motion.mass;
        motion.speed_y += (mass[at] * down) / motion.mass;
        motion.moment += mass[at] * ((x * down) - (y * across));
        motion.energy += mass[at] * ((square / 2.0) - (gravity * (y + motion.y)));
        motion.fastest = arith_max(motion.fastest, square);
    }
    return motion;
}

// The body of the batch check as a limp body, with heavy and light bones. Each limit of a joint is its pose with half a
// radian on each side. The body moves at `across`, and it turns by `spin` radians for each step
static void limp_put(double across, double spin)
{
    static embed_i32 pose[PHYSICS_POINTS * 2u];
    batch_checked();
    for (unsigned int at = 0u; at < s_ragdoll.count; at += 1u)
    {
        const embed_i64 bone_x = (at == 0u) ? 0 : ((embed_i64)s_ragdoll.x[at] - s_ragdoll.x[s_ragdoll.parent[at]]);
        const embed_i64 bone_y = (at == 0u) ? 0 : ((embed_i64)s_ragdoll.y[at] - s_ragdoll.y[s_ragdoll.parent[at]]);
        s_ragdoll.rest[at] = (embed_i32)arith_root_whole((embed_u64)((bone_x * bone_x) + (bone_y * bone_y)));
        s_ragdoll.mass[at] = (at == 0u) ? 0 : CHECK_PIXELS(1 + (int)(at % 4u));
        pose[2u * at] = s_ragdoll.x[at];
        pose[(2u * at) + 1u] = s_ragdoll.y[at];
    }
    EMBED_CALL(physics_ragdoll.batched, PhysicsCfg, .ragdoll = &s_ragdoll);
    EMBED_CALL(physics_ragdoll.limited, PhysicsCfg, .ragdoll = &s_ragdoll, .poses = pose, .count = 1u,
               .margin = PHYSICS_ONE / 2);
    const BodyMotion still = motion_of(0.0);
    for (unsigned int at = 0u; at < s_ragdoll.count; at += 1u)
    {
        const double x = ((double)s_ragdoll.x[at] / PHYSICS_ONE) - still.x;
        const double y = ((double)s_ragdoll.y[at] / PHYSICS_ONE) - still.y;
        s_ragdoll.x_previous[at] -= (embed_i32)((across - (spin * y)) * PHYSICS_ONE);
        s_ragdoll.y_previous[at] -= (embed_i32)((spin * x) * PHYSICS_ONE);
    }
}

// whether `value` lies within `reach` of `expected`
static int near_real(double value, double expected, double reach)
{
    return (value <= (expected + reach)) && (value >= (expected - reach));
}

static void flight_checked(void)
{
    limp_put(0.5, 0.1);
    const BodyMotion begun = motion_of(0.0);
    double moment = begun.moment;
    int keeps = 1;
    int fades = 1;
    for (unsigned int step = 0u; step < 120u; step += 1u)
    {
        EMBED_CALL(physics_ragdoll.stepped, PhysicsCfg, .ragdoll = &s_ragdoll, .falloff = (PHYSICS_ONE * 17) / 20,
                   .damping_ratio = PHYSICS_ONE);
        const BodyMotion motion = motion_of(0.0);
        keeps = keeps && near_real(motion.speed_x, begun.speed_x, 0.02) && near_real(motion.speed_y, 0.0, 0.02);
        fades = fades && (motion.moment <= begun.moment);
        moment = motion.moment;
    }
    check_that(keeps, "a limp body that no force acts on keeps the speed of its center for 120 steps");
    check_that(fades && (moment > (begun.moment / 2.0)),
               "a limp body that turns in the air keeps the way of its turn, and its joints do not turn it faster");
}

// The limp body falls from 60 pixels over a floor at `across` pixels for each step, with the restitution `restitution`
static void fallen_checked(double across, embed_i32 restitution)
{
    const double gravity = 0.4;
    limp_put(across, 0.05);
    const double begun = motion_of(gravity).energy;
    int less = 1;
    double rested = 0.0;
    for (unsigned int step = 0u; step < 360u; step += 1u)
    {
        rested = (step == 300u) ? motion_of(gravity).x : rested;
        EMBED_CALL(physics_ragdoll.stepped, PhysicsCfg, .ragdoll = &s_ragdoll, .falloff = (PHYSICS_ONE * 17) / 20,
                   .damping_ratio = PHYSICS_ONE, .pull_y = (embed_i32)(gravity * PHYSICS_ONE),
                   .static_friction = (PHYSICS_ONE * 4) / 5, .dynamic_friction = PHYSICS_ONE / 2,
                   .restitution = restitution, .floor = CHECK_PIXELS(140));
        const BodyMotion motion = motion_of(gravity);
        less = less && (motion.energy <= begun);
    }
    const BodyMotion ended = motion_of(gravity);
    check_that(less, "a limp body that hits the floor never has more energy than it falls with");
    check_that((ended.fastest < 0.0001) && near_real(ended.x, rested, 0.02),
               "a limp body on the floor comes to rest, and does not creep along it");
}

// A point that slides at 4 pixels for each step along the top of the tiles, whose bytes are `held`, under a gravity of
// half a pixel. The answer is its way across in 40 steps
static embed_i32 slide_of(unsigned char held, const PhysicsTileSurface *surfaces, unsigned int count)
{
    static unsigned char rows[64];
    static unsigned char columns[64];
    for (unsigned int at = 0u; at < 8u; at += 1u)
    {
        rows[56u + at] = held;
        columns[(at * 8u) + 7u] = held;
    }
    const PhysicsTiles tiles = {.solid = rows,
                                .solid_down = columns,
                                .columns = 8u,
                                .rows = 8u,
                                .width = CHECK_PIXELS(64),
                                .height = CHECK_PIXELS(16),
                                .surfaces = surfaces,
                                .surfaces_count = count};
    ragdoll_cleared(1u);
    point_put(0u, 10, 111, PHYSICS_NO_PARENT);
    s_ragdoll.y[0] = CHECK_PIXELS(112) - 1;
    s_ragdoll.y_previous[0] = s_ragdoll.y[0];
    s_ragdoll.x_previous[0] = CHECK_PIXELS(6);
    EMBED_CALL(physics_ragdoll.batched, PhysicsCfg, .ragdoll = &s_ragdoll);
    for (unsigned int step = 0u; step < 40u; step += 1u)
    {
        EMBED_CALL(physics_ragdoll.stepped, PhysicsCfg, .ragdoll = &s_ragdoll, .pull_y = PHYSICS_ONE / 2,
                   .static_friction = PHYSICS_ONE, .dynamic_friction = PHYSICS_ONE / 2, .tiles = &tiles);
    }
    return s_ragdoll.x[0] - CHECK_PIXELS(10);
}

// A slide of a speed v stops after v squared over twice the friction times the gravity. A friction of 0.5 under a
// gravity of 0.5 stops a slide of 4 pixels for each step in 32 pixels. A tile of a friction of 0.125 gives a mix of
// 0.25, and thus 64 pixels
static void surface_checked(void)
{
    const PhysicsTileSurface surfaces[2] = {{0, 0, PHYSICS_NO_SHARE},
                                            {PHYSICS_NO_SHARE, PHYSICS_ONE / 8, PHYSICS_NO_SHARE}};
    const embed_i32 plain = slide_of(1u, EMBED_NULL, 0u);
    check_that(near_to(plain, CHECK_PIXELS(32), CHECK_PIXELS(2)),
               "a slide on a tile with no surface stops in 32 pixels");
    check_that(slide_of(1u, surfaces, 2u) == plain, "a tile with no surface has the friction of the ragdoll alone");
    check_that(near_to(slide_of(3u, surfaces, 2u), CHECK_PIXELS(64), CHECK_PIXELS(2)),
               "a tile with a quarter of the friction of the ragdoll lets it slide 64 pixels");
    check_that(near_to(slide_of(2u, surfaces, 2u), CHECK_PIXELS(160), PHYSICS_ONE / 8),
               "a tile with no friction does not slow a slide");
    const PhysicsTileSurface rubber = {PHYSICS_NO_SHARE, PHYSICS_NO_SHARE, PHYSICS_ONE / 2};
    const PhysicsTiles tiles = {.solid = s_grid_rubber,
                                .solid_down = s_grid_rubber,
                                .columns = 1u,
                                .rows = 1u,
                                .width = CHECK_PIXELS(16),
                                .height = CHECK_PIXELS(16),
                                .edges = PHYSICS_EDGES_OPEN,
                                .surfaces = &rubber,
                                .surfaces_count = 1u};
    ragdoll_cleared(1u);
    point_put(0u, 8, -4, PHYSICS_NO_PARENT);
    s_ragdoll.y_previous[0] = CHECK_PIXELS(-12);
    EMBED_CALL(physics_ragdoll.batched, PhysicsCfg, .ragdoll = &s_ragdoll);
    EMBED_CALL(physics_ragdoll.stepped, PhysicsCfg, .ragdoll = &s_ragdoll, .restitution = PHYSICS_ONE / 10,
               .tiles = &tiles);
    check_that((s_ragdoll.y[0] - s_ragdoll.y_previous[0]) == -CHECK_PIXELS(4),
               "a tile with a restitution of a half sends a point back at half its speed");
}

// A leg of two bones of 20 pixels straight down from 100, 100, with a foot 5 pixels under its end. A reach to 124, 100
// puts the end there, and the knee goes 12 pixels along and 16 pixels up, on the side of the bend. A reach to 200, 100
// is past the leg, and the leg points at it. The foot moves as the end moves
// The most distance on an axis of a point of the ragdoll from its target
static embed_i32 apart_most(void)
{
    embed_i32 most = 0;
    for (unsigned int at = 0u; at < s_ragdoll.count; at += 1u)
    {
        const embed_i32 across = s_ragdoll.x[at] - s_ragdoll.target_x[at];
        const embed_i32 down = s_ragdoll.y[at] - s_ragdoll.target_y[at];
        const embed_i32 size_x = (across < 0) ? -across : across;
        const embed_i32 size_y = (down < 0) ? -down : down;
        most = (size_x > most) ? size_x : most;
        most = (size_y > most) ? size_y : most;
    }
    return most;
}

// A body of a spine, an arm and two legs on a floor at 100 takes a new pose at one step, with the stiffness
// `stiffness`. The answer is the most distance of a point from the pose in the steps from 40 to 60
static embed_i32 firm_apart(embed_i32 stiffness)
{
    static const signed char before[9][2] = {{0, -24}, {1, -32}, {3, -41}, {4, -48}, {9, -34},
                                             {6, -13}, {2, -12}, {8, 0},   {-8, 0}};
    static const signed char after[9][2] = {{0, -24}, {3, -31},  {9, -38}, {13, -44}, {17, -32},
                                            {9, -14}, {-1, -11}, {13, 0},  {-3, 0}};
    static const unsigned char parents[9] = {PHYSICS_NO_PARENT, 0u, 1u, 2u, 2u, 0u, 0u, 5u, 6u};
    ragdoll_cleared(9u);
    for (unsigned int at = 0u; at < 9u; at += 1u)
    {
        point_put(at, 60 + before[at][0], 100 + before[at][1], parents[at]);
        s_ragdoll.upright[at] = ((at >= 1u) && (at <= 3u)) ? 1u : 0u;
        s_ragdoll.mass[at] = (at == 0u) ? 0 : CHECK_PIXELS(5);
    }
    EMBED_CALL(physics_ragdoll.batched, PhysicsCfg, .ragdoll = &s_ragdoll);
    embed_i32 most = 0;
    for (unsigned int step = 0u; step < 60u; step += 1u)
    {
        for (unsigned int at = 0u; at < 9u; at += 1u)
        {
            const unsigned int parent = (at == 0u) ? 0u : parents[at];
            const double across = (double)(after[at][0] - after[parent][0]);
            const double down = (double)(after[at][1] - after[parent][1]);
            s_ragdoll.target_x[at] = CHECK_PIXELS(60 + after[at][0]);
            s_ragdoll.target_y[at] = CHECK_PIXELS(100 + after[at][1]);
            s_ragdoll.target_x_previous[at] = s_ragdoll.target_x[at];
            s_ragdoll.target_y_previous[at] = s_ragdoll.target_y[at];
            // a bone of a body is far inside 16 bits of pixels
            s_ragdoll.rest[at] = (embed_i32)(arith_root((across * across) + (down * down)) * 65536.0);
        }
        EMBED_CALL(physics_ragdoll.stepped, PhysicsCfg, .ragdoll = &s_ragdoll, .stiffness = stiffness,
                   .falloff = (PHYSICS_ONE * 85) / 100, .damping_ratio = PHYSICS_ONE, .pull_y = (PHYSICS_ONE * 2) / 5,
                   .static_friction = (PHYSICS_ONE * 3) / 5, .dynamic_friction = (PHYSICS_ONE * 3) / 10,
                   .floor = CHECK_PIXELS(100));
        const embed_i32 apart = apart_most();
        most = ((step >= 40u) && (apart > most)) ? apart : most;
    }
    return most;
}

static void firm_checked(void)
{
    check_that(firm_apart(PHYSICS_ONE) < (PHYSICS_ONE / 4), "a rigid body comes to a new pose and stands still in it");
    check_that(firm_apart((PHYSICS_ONE * 9) / 10) < (PHYSICS_ONE / 2),
               "a strong body comes to a new pose, and friction does not hold its foot away from it");
}

// The most length of a bone as a share of its rest, where a limp body that turns takes the stiffness `stiffness` in one
// step. Its pose is then the mirror of its first one, and most bones have to swing far
static double taut_most(embed_i32 stiffness)
{
    limp_put(1.0, 0.1);
    for (unsigned int step = 0u; step < 20u; step += 1u)
    {
        EMBED_CALL(physics_ragdoll.stepped, PhysicsCfg, .ragdoll = &s_ragdoll, .damping_ratio = PHYSICS_ONE);
    }
    const embed_i32 middle = s_ragdoll.target_x[0];
    const embed_i32 root = s_ragdoll.target_y[0];
    for (unsigned int at = 0u; at < s_ragdoll.count; at += 1u)
    {
        s_ragdoll.target_x[at] = (s_ragdoll.x[0] + middle) - s_ragdoll.target_x[at];
        s_ragdoll.target_y[at] += s_ragdoll.y[0] - root;
        s_ragdoll.target_x_previous[at] = s_ragdoll.target_x[at];
        s_ragdoll.target_y_previous[at] = s_ragdoll.target_y[at];
    }
    double most = 0.0;
    for (unsigned int step = 0u; step < 60u; step += 1u)
    {
        EMBED_CALL(physics_ragdoll.stepped, PhysicsCfg, .ragdoll = &s_ragdoll, .stiffness = stiffness,
                   .falloff = (PHYSICS_ONE * 17) / 20, .damping_ratio = PHYSICS_ONE);
        for (unsigned int at = 1u; at < s_ragdoll.count; at += 1u)
        {
            const double across = (double)(s_ragdoll.x[at] - s_ragdoll.x[s_ragdoll.parent[at]]);
            const double down = (double)(s_ragdoll.y[at] - s_ragdoll.y[s_ragdoll.parent[at]]);
            most = arith_max(most, arith_root((across * across) + (down * down)) / (double)s_ragdoll.rest[at]);
        }
    }
    return most;
}

static void taut_checked(void)
{
    check_that(taut_most(PHYSICS_ONE) < 1.1, "a limp body that turns rigid in one step keeps the length of its bones");
    check_that(taut_most(PHYSICS_ONE / 2) < 1.1, "a limp body that turns half as strong keeps the length of its bones");
}

// A limp bone of two points of a radius of 5 pixels falls on the floor along row 7, whose top is at 112. `start` is the
// place down of the second point. The answer is the lowest place of a point after the first step and at the end
static void round_fallen(embed_i32 start, embed_i32 *first_out, embed_i32 *last_out)
{
    const PhysicsTiles tiles = {.solid = s_grid,
                                .solid_down = s_grid_down,
                                .columns = 8u,
                                .rows = 8u,
                                .width = CHECK_PIXELS(16),
                                .height = CHECK_PIXELS(16)};
    ragdoll_cleared(2u);
    point_put(0u, 40, 90, PHYSICS_NO_PARENT);
    point_put(1u, 60, start, 0u);
    s_ragdoll.mass[1] = CHECK_PIXELS(10);
    // the bone starts at its own length, and thus no link pulls the point at the first step
    const double down = (double)(start - 90);
    s_ragdoll.rest[1] = (embed_i32)(arith_root(400.0 + (down * down)) * 65536.0);
    s_ragdoll.radius[0] = CHECK_PIXELS(5);
    s_ragdoll.radius[1] = CHECK_PIXELS(5);
    EMBED_CALL(physics_ragdoll.batched, PhysicsCfg, .ragdoll = &s_ragdoll);
    for (unsigned int step = 0u; step < 200u; step += 1u)
    {
        EMBED_CALL(physics_ragdoll.stepped, PhysicsCfg, .ragdoll = &s_ragdoll, .damping_ratio = PHYSICS_ONE,
                   .pull_y = (PHYSICS_ONE * 2) / 5, .static_friction = PHYSICS_ONE / 2,
                   .dynamic_friction = PHYSICS_ONE / 4, .tiles = &tiles);
        const embed_i32 low = (s_ragdoll.y[0] > s_ragdoll.y[1]) ? s_ragdoll.y[0] : s_ragdoll.y[1];
        *first_out = (step == 0u) ? s_ragdoll.y[1] : *first_out;
        *last_out = low;
    }
}

static void round_checked(void)
{
    embed_i32 first = 0;
    embed_i32 last = 0;
    round_fallen(90, &first, &last);
    check_that(near_to(last, CHECK_PIXELS(107), PHYSICS_ONE / 8), "a limp body lies on a tile by its radius");
    round_fallen(110, &first, &last);
    check_that(near_to(first, CHECK_PIXELS(110), PHYSICS_ONE),
               "a point that starts nearer than its radius does not jump");
}

static void leaned_checked(void)
{
    ragdoll_cleared(2u);
    point_put(0u, 50, 50, PHYSICS_NO_PARENT);
    point_put(1u, 50, 30, 0u);
    s_ragdoll.upright[1] = 1u;
    const embed_i32 up = EMBED_CALL(physics_ragdoll.leaned, PhysicsCfg, .ragdoll = &s_ragdoll);
    s_ragdoll.x[1] = CHECK_PIXELS(70);
    s_ragdoll.y[1] = CHECK_PIXELS(50);
    const embed_i32 right = EMBED_CALL(physics_ragdoll.leaned, PhysicsCfg, .ragdoll = &s_ragdoll);
    s_ragdoll.x[1] = CHECK_PIXELS(30);
    const embed_i32 left = EMBED_CALL(physics_ragdoll.leaned, PhysicsCfg, .ragdoll = &s_ragdoll);
    check_that(
        near_to(up, 0, 16) && near_to(right, PHYSICS_PI / 2, 16) && near_to(left, -PHYSICS_PI / 2, 16),
        "a body that lies toward x leans a quarter turn, and one that lies the other way leans less a quarter turn");
}

static void reach_checked(void)
{
    ragdoll_cleared(4u);
    point_put(0u, 100, 100, PHYSICS_NO_PARENT);
    point_put(1u, 100, 120, 0u);
    point_put(2u, 100, 140, 1u);
    point_put(3u, 100, 145, 2u);
    PhysicsReach reach = {.root = 0u,
                          .joint = 1u,
                          .end = 2u,
                          .target_x = CHECK_PIXELS(124),
                          .target_y = CHECK_PIXELS(100),
                          .mix = PHYSICS_ONE,
                          .bend = 1};
    EMBED_CALL(physics_ragdoll.reached, PhysicsCfg, .ragdoll = &s_ragdoll, .reaches = &reach, .count = 1u);
    check_that((s_ragdoll.target_x[2] == CHECK_PIXELS(124)) && (s_ragdoll.target_y[2] == CHECK_PIXELS(100)) &&
                   (s_ragdoll.target_x[1] == CHECK_PIXELS(112)) && (s_ragdoll.target_y[1] == CHECK_PIXELS(84)) &&
                   (s_ragdoll.target_x[3] == CHECK_PIXELS(124)) && (s_ragdoll.target_y[3] == CHECK_PIXELS(105)),
               "a reach of two bones puts the end on its place and the knee at 12 along and 16 up");
    reach.target_x = CHECK_PIXELS(200);
    EMBED_CALL(physics_ragdoll.reached, PhysicsCfg, .ragdoll = &s_ragdoll, .reaches = &reach, .count = 1u);
    check_that((s_ragdoll.target_x[2] == CHECK_PIXELS(140)) && (s_ragdoll.target_y[2] == CHECK_PIXELS(100)) &&
                   (s_ragdoll.target_x[1] == CHECK_PIXELS(120)) && (s_ragdoll.target_y[1] == CHECK_PIXELS(100)),
               "a reach past the length of the leg points the leg straight at its place");
    reach.target_x = CHECK_PIXELS(100);
    (void)ragdoll_copied(0u);
    EMBED_CALL(physics_ragdoll.reached, PhysicsCfg, .ragdoll = &s_ragdoll, .reaches = &reach, .count = 1u);
    const int still = ragdoll_kept(0u);
    check_that(still, "a reach whose place is on its root moves nothing");
}

// The body of the batch check with five reaches: one on each limb of two bones, and one of one bone on the spine.
// The reach on the spine carries the two upper limbs, and it meets their reaches. Each of 40 calls moves the places,
// and the vector form and the scalar form give the same targets to the bit
static void reach_lanes_checked(void)
{
    batch_checked();
    PhysicsRagdoll scalar = ragdoll_copied(0u);
    PhysicsReach reaches[5] = {
        {.root = 4u, .joint = 5u, .end = 6u, .mix = PHYSICS_ONE, .bend = 1},
        {.root = 2u, .joint = PHYSICS_NO_PARENT, .end = 3u, .mix = PHYSICS_ONE / 2, .bend = 1},
        {.root = 8u, .joint = 9u, .end = 10u, .mix = PHYSICS_ONE, .softness = CHECK_PIXELS(2), .bend = -1},
        {.root = 12u, .joint = 13u, .end = 14u, .mix = (PHYSICS_ONE * 3) / 4, .bend = 1},
        {.root = 16u, .joint = 17u, .end = 18u, .mix = PHYSICS_ONE, .softness = CHECK_PIXELS(1), .bend = 1},
    };
    for (unsigned int call = 0u; call < 40u; call += 1u)
    {
        for (unsigned int at = 0u; at < 5u; at += 1u)
        {
            const unsigned int root = reaches[at].root;
            const embed_i32 swing = (embed_i32)(((call * 7u) + (at * 13u)) % 29u) - 14;
            reaches[at].target_x = s_ragdoll.target_x[root] + CHECK_PIXELS(swing) + (PHYSICS_ONE / 5);
            reaches[at].target_y = s_ragdoll.target_y[root] + CHECK_PIXELS(swing / 2) - (PHYSICS_ONE / 9);
        }
        EMBED_CALL(physics_ragdoll.reached, PhysicsCfg, .ragdoll = &s_ragdoll, .reaches = reaches, .count = 5u);
        EMBED_CALL(physics_ragdoll.reached_scalar, PhysicsCfg, .ragdoll = &scalar, .reaches = reaches, .count = 5u);
    }
    const int same = ragdoll_kept(0u);
    const int moved = s_ragdoll.target_x[19] != (CHECK_PIXELS(100 + 57));
    check_that(same && moved, "the lanes and the scalar form give the same targets over 40 calls of five reaches");
}

// The first and the last point of the cloth of the check, the last limb of batch_checked
#define CLOTH_FIRST 16u
#define CLOTH_COUNT 20u

// One step of `ragdoll` over a floor, at the stiffness `stiffness`, in the scalar form where `scalar` is 1
static void cloth_stepped(PhysicsRagdoll *ragdoll, embed_i32 stiffness, int scalar)
{
    const PhysicsCfg step = {.ragdoll = ragdoll,
                             .stiffness = stiffness,
                             .falloff = (PHYSICS_ONE * 17) / 20,
                             .damping_ratio = (PHYSICS_ONE * 3) / 5,
                             .pull_y = PHYSICS_ONE / 4,
                             .static_friction = (PHYSICS_ONE * 4) / 5,
                             .dynamic_friction = PHYSICS_ONE / 2,
                             .floor = CHECK_PIXELS(90)};
    if (scalar)
    {
        physics_ragdoll_stepped_scalar(&step);
        return;
    }
    physics_ragdoll_stepped(&step);
}

// A body with a cloth on it, and the same body with no cloth, both strong and then limp on a floor. The body goes the
// same way to the last bit. The cloth swings off its pose while the body holds its own, and it does not stretch
static void cloth_checked(void)
{
    limp_put(3.0, 0.1);
    marks_put(&s_ragdoll, PHYSICS_MARK_LOOSE, 0x000f0000u);
    for (unsigned int at = CLOTH_FIRST; at < CLOTH_COUNT; at += 1u)
    {
        s_ragdoll.mass[at] = 0;
        s_ragdoll.swing[at] = PHYSICS_ONE / 40;
        s_ragdoll.drag[at] = PHYSICS_ONE / 8;
    }
    PhysicsRagdoll bare = ragdoll_copied(1u);
    bare.count = CLOTH_FIRST;
    marks_put(&bare, PHYSICS_MARK_LOOSE, 0u);
    marks_put(&bare, PHYSICS_MARK_LIMITED, marks_of(&bare, PHYSICS_MARK_LIMITED) & 0x0000ffffu);
    EMBED_CALL(physics_ragdoll.batched, PhysicsCfg, .ragdoll = &s_ragdoll);
    EMBED_CALL(physics_ragdoll.batched, PhysicsCfg, .ragdoll = &bare);
    PhysicsRagdoll scalar = ragdoll_copied(0u);
    int apart = 0;
    double swung = 0.0;
    double longest = 0.0;
    for (unsigned int step = 0u; step < 120u; step += 1u)
    {
        const embed_i32 stiffness = (step < 60u) ? PHYSICS_ONE : 0;
        cloth_stepped(&s_ragdoll, stiffness, 0);
        cloth_stepped(&scalar, stiffness, 1);
        cloth_stepped(&bare, stiffness, 0);
        for (unsigned int at = 0u; at < CLOTH_FIRST; at += 1u)
        {
            apart += (s_ragdoll.x[at] != bare.x[at]) || (s_ragdoll.y[at] != bare.y[at]);
        }
        for (unsigned int at = CLOTH_FIRST; at < CLOTH_COUNT; at += 1u)
        {
            const double across = (double)(s_ragdoll.x[at] - s_ragdoll.x[s_ragdoll.parent[at]]);
            const double down = (double)(s_ragdoll.y[at] - s_ragdoll.y[s_ragdoll.parent[at]]);
            longest = arith_max(longest, arith_root((across * across) + (down * down)) / (double)s_ragdoll.rest[at]);
        }
        const double off = (double)(s_ragdoll.y[CLOTH_COUNT - 1u] - s_ragdoll.target_y[CLOTH_COUNT - 1u]);
        swung = (step < 60u) ? arith_max(swung, off / PHYSICS_ONE) : swung;
    }
    check_that(apart == 0, "a cloth does not move the body that it hangs on, strong or limp");
    check_that(swung > 3.0, "a cloth falls off its pose while its body holds its own");
    check_that(longest < 1.1, "a cloth keeps its length");
    check_that(ragdoll_kept(0u), "the lanes and the scalar form swing a cloth alike");
}

// The cloth of the check before this one with its first point pinned to a bone of the body, as hair is to a head. The
// point keeps its place on that bone in each step, strong and limp, and the body goes as a body with no cloth goes. The
// joint of the next point is a loose one on the body. It has a range where the body holds it, and none else
static void pinned_checked(void)
{
    limp_put(3.0, 0.1);
    marks_put(&s_ragdoll, PHYSICS_MARK_LOOSE, 0x000e0000u);
    marks_put(&s_ragdoll, PHYSICS_MARK_PINNED, 0x00010000u);
    const unsigned int root = s_ragdoll.parent[CLOTH_FIRST];
    const unsigned int tip = s_ragdoll.parent[root];
    // a point is below PHYSICS_POINTS, which 16 bits hold
    s_ragdoll.pin_tip[CLOTH_FIRST] = (embed_u16)tip;
    for (unsigned int at = CLOTH_FIRST; at < CLOTH_COUNT; at += 1u)
    {
        s_ragdoll.mass[at] = 0;
        s_ragdoll.swing[at] = PHYSICS_ONE / 40;
        s_ragdoll.drag[at] = PHYSICS_ONE / 8;
    }
    PhysicsRagdoll bare = ragdoll_copied(1u);
    bare.count = CLOTH_FIRST;
    marks_put(&bare, PHYSICS_MARK_LOOSE, 0u);
    marks_put(&bare, PHYSICS_MARK_PINNED, 0u);
    marks_put(&bare, PHYSICS_MARK_LIMITED, marks_of(&bare, PHYSICS_MARK_LIMITED) & 0x0000ffffu);
    EMBED_CALL(physics_ragdoll.batched, PhysicsCfg, .ragdoll = &s_ragdoll);
    EMBED_CALL(physics_ragdoll.batched, PhysicsCfg, .ragdoll = &bare);
    PhysicsRagdoll scalar = ragdoll_copied(0u);
    int apart = 0;
    double farthest = 0.0;
    for (unsigned int step = 0u; step < 120u; step += 1u)
    {
        const embed_i32 stiffness = (step < 60u) ? PHYSICS_ONE : 0;
        cloth_stepped(&s_ragdoll, stiffness, 0);
        cloth_stepped(&scalar, stiffness, 1);
        cloth_stepped(&bare, stiffness, 0);
        for (unsigned int at = 0u; at < CLOTH_FIRST; at += 1u)
        {
            apart += (s_ragdoll.x[at] != bare.x[at]) || (s_ragdoll.y[at] != bare.y[at]);
        }
        // the place on the bone, as shares of its length along it and across it, in the targets and in the ragdoll
        double share[2][2];
        for (unsigned int kind = 0u; kind < 2u; kind += 1u)
        {
            const embed_i32 *const x = (kind == 0u) ? s_ragdoll.target_x : s_ragdoll.x;
            const embed_i32 *const y = (kind == 0u) ? s_ragdoll.target_y : s_ragdoll.y;
            const double way[2] = {(double)(x[tip] - x[root]), (double)(y[tip] - y[root])};
            const double off[2] = {(double)(x[CLOTH_FIRST] - x[root]), (double)(y[CLOTH_FIRST] - y[root])};
            const double square = (way[0] * way[0]) + (way[1] * way[1]);
            share[kind][0] = ((off[0] * way[0]) + (off[1] * way[1])) / square;
            share[kind][1] = ((off[1] * way[0]) - (off[0] * way[1])) / square;
        }
        farthest = arith_max(farthest, arith_abs(share[0][0] - share[1][0]) + arith_abs(share[0][1] - share[1][1]));
    }
    check_that(farthest < 0.01, "a pinned point keeps its place on its bone, strong or limp");
    check_that(apart == 0, "a pinned point does not move the body that it rides on");
    check_that(ragdoll_kept(0u), "the lanes and the scalar form move a pinned point alike");
    embed_i32 pose[PHYSICS_POINTS * 2u] = {0};
    for (unsigned int at = 0u; at < CLOTH_COUNT; at += 1u)
    {
        pose[2u * at] = s_ragdoll.target_x[at];
        pose[(2u * at) + 1u] = s_ragdoll.target_y[at];
    }
    EMBED_CALL(physics_ragdoll.limited, PhysicsCfg, .ragdoll = &s_ragdoll, .poses = pose, .count = 1u, .margin = 0);
    const embed_u32 free = marks_of(&s_ragdoll, PHYSICS_MARK_LIMITED);
    marks_put(&s_ragdoll, PHYSICS_MARK_HELD, 0x00020000u);
    EMBED_CALL(physics_ragdoll.limited, PhysicsCfg, .ragdoll = &s_ragdoll, .poses = pose, .count = 1u, .margin = 0);
    check_that(((free & 0x00020000u) == 0u) && ((marks_of(&s_ragdoll, PHYSICS_MARK_LIMITED) & 0x00020000u) != 0u),
               "a loose point on the body has a range where the body holds it");
}

// the points of the large body, its reaches, and the points of each of its limbs
#define LARGE_COUNT 100u
#define LARGE_REACHES 12u
#define LARGE_LIMB 8u

// A body past 32 points: a spine of 4 points and twelve limbs of 8 points, and its last limb is a cloth. Each joint is
// one time in the batches, and no batch has two joints that share a point. A reach on each limb and the steps give the
// same places in lanes and one at a time. The last limb of the body holds its pose, and the cloth falls off its own
static void large_checked(void)
{
    ragdoll_cleared(LARGE_COUNT);
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        point_put(at, 200, 200 - (6 * (int)at), (at == 0u) ? PHYSICS_NO_PARENT : (at - 1u));
        s_ragdoll.upright[at] = 1u;
    }
    for (unsigned int at = 4u; at < LARGE_COUNT; at += 1u)
    {
        const unsigned int limb = (at - 4u) / LARGE_LIMB;
        const unsigned int place = (at - 4u) % LARGE_LIMB;
        const int side = ((limb % 2u) == 0u) ? 1 : -1;
        const embed_i32 start_y = 200 - (6 * (int)(limb % 4u));
        point_put(at, 200 + (side * 5 * (int)(place + 1u)), start_y + (int)limb,
                  (place == 0u) ? (limb % 4u) : (at - 1u));
    }
    for (unsigned int at = 0u; at < LARGE_COUNT; at += 1u)
    {
        const unsigned int parent = (s_ragdoll.parent[at] < at) ? s_ragdoll.parent[at] : at;
        const double across = (double)(s_ragdoll.x[at] - s_ragdoll.x[parent]);
        const double down = (double)(s_ragdoll.y[at] - s_ragdoll.y[parent]);
        // a link of a few pixels in 16.16 fits 32 bits
        s_ragdoll.rest[at] = (embed_i32)arith_root((across * across) + (down * down));
        const int cloth = at >= (LARGE_COUNT - LARGE_LIMB);
        s_ragdoll.mass[at] = cloth ? 0 : s_ragdoll.rest[at];
        s_ragdoll.swing[at] = PHYSICS_ONE / 40;
        s_ragdoll.drag[at] = PHYSICS_ONE / 8;
        s_ragdoll.marks[at] = cloth ? PHYSICS_MARK_LOOSE : 0u;
    }
    EMBED_CALL(physics_ragdoll.batched, PhysicsCfg, .ragdoll = &s_ragdoll);
    unsigned char seen[LARGE_COUNT] = {0u};
    int apart = 1;
    unsigned int first = 0u;
    for (unsigned int batch = 0u; batch < s_ragdoll.batches; batch += 1u)
    {
        unsigned char taken[LARGE_COUNT] = {0u};
        for (unsigned int joint = first; joint < s_ragdoll.batch_end[batch]; joint += 1u)
        {
            const unsigned int at = s_ragdoll.order[joint];
            const unsigned int parent = s_ragdoll.parent[at];
            const unsigned int base = (s_ragdoll.base[at] < LARGE_COUNT) ? s_ragdoll.base[at] : parent;
            apart = apart && (taken[at] == 0u) && (taken[parent] == 0u) && (taken[base] == 0u);
            taken[at] = 1u;
            taken[parent] = 1u;
            taken[base] = 1u;
            seen[at] += 1u;
        }
        first = s_ragdoll.batch_end[batch];
    }
    unsigned int once = 0u;
    for (unsigned int at = 1u; at < LARGE_COUNT; at += 1u)
    {
        once += (seen[at] == 1u) ? 1u : 0u;
    }
    check_that(apart && (once == (LARGE_COUNT - 1u)) && (seen[0] == 0u),
               "each joint of a body of 100 points is in one batch, apart from each joint that it meets");
    PhysicsRagdoll scalar = ragdoll_copied(0u);
    PhysicsReach reaches[LARGE_REACHES];
    for (unsigned int at = 0u; at < LARGE_REACHES; at += 1u)
    {
        // a point is below PHYSICS_POINTS, which 16 bits hold
        const unsigned int root = 4u + (at * LARGE_LIMB);
        reaches[at] =
            (PhysicsReach){.root = (embed_u16)root,
                           .joint = (embed_u16)(root + 2u),
                           .end = (embed_u16)(root + 5u),
                           // a pixel toward the root, as a straight limb reaches no place past its end
                           .target_x = s_ragdoll.x[root + 5u] - (((at % 2u) == 0u) ? PHYSICS_ONE : -PHYSICS_ONE),
                           .target_y = s_ragdoll.y[root + 5u] + CHECK_PIXELS(3),
                           .mix = PHYSICS_ONE,
                           .bend = 1};
    }
    EMBED_CALL(physics_ragdoll.reached, PhysicsCfg, .ragdoll = &s_ragdoll, .reaches = reaches, .count = LARGE_REACHES);
    EMBED_CALL(physics_ragdoll.reached_scalar, PhysicsCfg, .ragdoll = &scalar, .reaches = reaches,
               .count = LARGE_REACHES);
    const unsigned int last = LARGE_COUNT - LARGE_LIMB - 1u;
    check_that(ragdoll_kept(0u) && near_to(s_ragdoll.target_y[last - 2u], reaches[10].target_y, PHYSICS_ONE / 64) &&
                   near_to(s_ragdoll.target_y[last] - s_ragdoll.y[last], CHECK_PIXELS(3), PHYSICS_ONE / 64),
               "twelve reaches move their limbs and the points under their ends, in lanes as one at a time");
    for (unsigned int step = 0u; step < 60u; step += 1u)
    {
        PhysicsCfg args = {.ragdoll = &s_ragdoll,
                           .stiffness = PHYSICS_ONE,
                           .falloff = PHYSICS_ONE,
                           .damping_ratio = PHYSICS_ONE,
                           .pull_y = PHYSICS_ONE / 4};
        physics_ragdoll_stepped(&args);
        args.ragdoll = &scalar;
        physics_ragdoll_stepped_scalar(&args);
    }
    check_that(ragdoll_kept(0u), "the lanes and the scalar form move a body of 100 points alike");
    check_that(near_to(s_ragdoll.y[last], s_ragdoll.target_y[last], PHYSICS_ONE) &&
                   near_to(s_ragdoll.x[last], s_ragdoll.target_x[last], PHYSICS_ONE),
               "a limb past 32 points holds its pose");
    check_that((s_ragdoll.y[LARGE_COUNT - 1u] - s_ragdoll.target_y[LARGE_COUNT - 1u]) > CHECK_PIXELS(3),
               "a loose limb past 32 points falls off its pose");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    point_checked();
    link_checked();
    floor_checked();
    friction_checked();
    limit_checked();
    limited_checked();
    ragdoll_checked();
    bent_checked();
    lanes_checked();
    flight_checked();
    fallen_checked(2.0, PHYSICS_ONE / 10);
    fallen_checked(0.0, PHYSICS_ONE / 2);
    surface_checked();
    firm_checked();
    taut_checked();
    round_checked();
    leaned_checked();
    reach_checked();
    reach_lanes_checked();
    cloth_checked();
    pinned_checked();
    large_checked();
    return check_ended();
}

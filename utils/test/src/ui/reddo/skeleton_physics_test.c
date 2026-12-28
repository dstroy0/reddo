// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_physics_test.c: the check of the physics of the viewport, with no editor. The checks Simulate and
// Deterministic give the mode. The clock steps the springs until they are still, and stops. A fast forward gives one
// physics for each way to a frame, and a reset key that a play passes brings its constraint to rest
#include "../../../../../ui/reddo/reddo.h"
#include "../../../../../ui/reddo/skeleton/skeleton_physics.h"
#include "../../check/check.h"
#include "platform/platform.h"

void reddo_said(const ReddoCfg *args)
{
    check_that(0, args->text);
}

int reddo_refused(const ReddoCfg *args)
{
    check_that(0, args->text);
    return 1;
}

// the cell of the tables of the check, at the alignment of a double
#define CHECK_CELL_DOUBLES (1u << 16u)
static double s_cell[CHECK_CELL_DOUBLES];
static Reddo2dSkeleton s_skeleton;
static Reddo2dPose s_setup;
static Reddo2dPose s_pose;
static ReddoSkeletonPhysics s_state;
static const char s_text[] = "skeleton swing\n"
                             "bone root\n"
                             "bone root.arm length 20\n"
                             "physics sway bone root.arm y 1 gravity 10 damping 0.8\n"
                             "animation walk\n"
                             "time 0\n"
                             "root.translate(px 0 0)\n"
                             "time 1\n"
                             "sway.reset()\n"
                             "time 2\n"
                             "root.translate(px 0 40)\n"
                             "end\n";

// 1 where the text of the check reads into the skeleton, with its setup pose
static int skeleton_made(void)
{
    Reddo2dSkeletonCounts counts;
    unsigned int line = 0u;
    // the text is a few hundred bytes
    const unsigned int length = (unsigned int)EMBED_SIZEOF(s_text) - 1u;
    if ((EMBED_CALL(reddo2d_skeleton.counted, Reddo2dSkeletonCfg, .text = s_text, .length = length,
                    .counts_out = &counts) != REDDO2D_READ) ||
        (EMBED_CALL(reddo2d_skeleton.bytes, Reddo2dSkeletonCfg, .counts = &counts) > EMBED_SIZEOF(s_cell)))
    {
        return 0;
    }
    EMBED_CALL(reddo2d_skeleton.laid, Reddo2dSkeletonCfg, .counts = &counts, .cell = s_cell, .skeleton = &s_skeleton);
    const unsigned int answer = EMBED_CALL(reddo2d_skeleton.read, Reddo2dSkeletonCfg, .text = s_text, .length = length,
                                           .skeleton = &s_skeleton, .owner = g_view_owner, .line_out = &line);
    EMBED_CALL(reddo2d_pose.setup, Reddo2dPoseCfg, .skeleton_read = &s_skeleton, .pose = &s_setup);
    return answer == REDDO2D_READ;
}

static unsigned int mode_of(unsigned int checks, int animates)
{
    s_state.checks = checks;
    return EMBED_CALL(reddo_skeleton_physics.mode, ReddoSkeletonPhysicsCfg, .state_read = &s_state,
                      .animates = animates);
}

// The place of the arm down in a pose on show in the mode `mode`. The play goes the way `way`, and is `passed` seconds
// past its start at the second `moment`
static float shown_at(unsigned int mode, int way, double passed, double moment)
{
    const ReddoSkeletonPhysicsKey key = {0};
    s_pose = s_setup;
    s_state.shows = 1;
    EMBED_CALL(reddo_skeleton_physics.posed, ReddoSkeletonPhysicsCfg, .state = &s_state, .pose = &s_pose, .key = &key,
               .mode = mode, .way = way, .passed = passed, .moment = moment);
    s_state.shows = 0;
    return s_pose.bones[1].world_y;
}

static int ticked(unsigned long long now_ms)
{
    return EMBED_CALL(reddo_skeleton_physics.ticked, ReddoSkeletonPhysicsCfg, .state = &s_state, .now_ms = now_ms);
}

static unsigned long long deadline(void)
{
    return EMBED_CALL(reddo_skeleton_physics.deadline, ReddoSkeletonPhysicsCfg, .state_read = &s_state);
}

// the offset of the arm at the second `moment` of a fast forward
static float forwarded_to(double moment)
{
    const ReddoSkeletonPhysicsKey key = {.puts = 1ULL};
    if (EMBED_CALL(reddo_skeleton_physics.wants, ReddoSkeletonPhysicsCfg, .state_read = &s_state, .key = &key,
                   .moment = moment))
    {
        EMBED_CALL(reddo_skeleton_physics.forwarded, ReddoSkeletonPhysicsCfg, .state = &s_state, .setup_read = &s_setup,
                   .pose = &s_pose, .key = &key, .moment = moment);
    }
    return s_state.physics.constraints[0].y.offset;
}

static int near(float one, float other, float within)
{
    return ((one - other) < within) && ((other - one) < within);
}

static void modes_checked(void)
{
    const unsigned int simulate = 1u << REDDO_SKELETON_PHYSICS_SIMULATE;
    const unsigned int both = simulate | (1u << REDDO_SKELETON_PHYSICS_DETERMINISTIC);
    check_that(mode_of(simulate, 1) == REDDO_SKELETON_PHYSICS_NONE, "a skeleton with no physics takes none");
    EMBED_CALL(reddo_skeleton_physics.followed, ReddoSkeletonPhysicsCfg, .state = &s_state,
               .skeleton_read = &s_skeleton);
    check_that((s_state.sprung == 1ULL) && (s_state.physics.constraints[0].reset == 1u),
               "the physics of a new skeleton is at rest");
    check_that((mode_of(simulate, 1) == REDDO_SKELETON_PHYSICS_CLOCK) &&
                   (mode_of(simulate, 0) == REDDO_SKELETON_PHYSICS_CLOCK),
               "Simulate steps on the clock in both modes");
    check_that((mode_of(both, 1) == REDDO_SKELETON_PHYSICS_FORWARD) &&
                   (mode_of(both, 0) == REDDO_SKELETON_PHYSICS_CLOCK),
               "Deterministic starts at the frame 0 in animate mode alone");
    check_that((mode_of(0u, 1) == REDDO_SKELETON_PHYSICS_FORWARD) && (mode_of(0u, 0) == REDDO_SKELETON_PHYSICS_NONE),
               "with no Simulate, animate mode starts at the frame 0, and setup mode has no physics");
}

static void clock_checked(void)
{
    unsigned long long now_ms = 1000ULL;
    float place = 0.0f;
    check_that(ticked(now_ms) && !ticked(now_ms + 1ULL), "a tick comes at each step of the display");
    check_that(shown_at(REDDO_SKELETON_PHYSICS_CLOCK, 0, 0.0, 0.0) == 0.0f, "the physics begins at rest");
    for (unsigned int at = 0u; (at < 4000u) && (deadline() != 0ULL); at += 1u)
    {
        now_ms = deadline();
        (void)ticked(now_ms);
        place = shown_at(REDDO_SKELETON_PHYSICS_CLOCK, 0, 0.0, 0.0);
    }
    check_that((deadline() == 0ULL) && near(place, 10.0f, 0.05f), "the bone falls to rest, and the clock stops");
    const float before = shown_at(REDDO_SKELETON_PHYSICS_CLOCK, 0, 0.0, 0.0);
    check_that(before == place, "a pose between two steps takes the offsets of the last one");
    EMBED_CALL(reddo_skeleton_physics.rested, ReddoSkeletonPhysicsCfg, .state = &s_state, .physics = &s_state.physics,
               .constraint = 0u);
    check_that((deadline() != 0ULL) && (shown_at(REDDO_SKELETON_PHYSICS_CLOCK, 0, 0.0, 0.0) == 0.0f),
               "Reset brings the constraint to rest, and the clock goes on");
}

static void limits_checked(void)
{
    // the first step takes the place of the bone, and then the root jumps far past the limit of a step
    s_state.time += 0.016;
    (void)shown_at(REDDO_SKELETON_PHYSICS_CLOCK, 0, 0.0, 0.0);
    s_setup.bones[0].local.x += 4000.0f;
    s_state.time += 0.016;
    (void)shown_at(REDDO_SKELETON_PHYSICS_CLOCK, 0, 0.0, 0.0);
    check_that(EMBED_CALL(reddo_skeleton_physics.limited, ReddoSkeletonPhysicsCfg, .state_read = &s_state,
                          .constraint = 0u) != 0,
               "Limit shines where it holds a move");
    s_state.time += 1.0;
    check_that(EMBED_CALL(reddo_skeleton_physics.limited, ReddoSkeletonPhysicsCfg, .state_read = &s_state,
                          .constraint = 0u) == 0,
               "it goes dark after a moment");
    s_state.physics.constraints[0].failed = 1u;
    check_that(EMBED_CALL(reddo_skeleton_physics.failed, ReddoSkeletonPhysicsCfg, .state_read = &s_state) == 1ULL,
               "a constraint whose spring failed has its bit");
    s_setup.bones[0].local.x -= 4000.0f;
    EMBED_CALL(reddo_skeleton_physics.rested, ReddoSkeletonPhysicsCfg, .state = &s_state, .physics = &s_state.physics,
               .constraint = REDDO2D_NONE);
    check_that(EMBED_CALL(reddo_skeleton_physics.failed, ReddoSkeletonPhysicsCfg, .state_read = &s_state) == 0ULL,
               "Reset takes the failure away");
}

static void play_checked(void)
{
    EMBED_CALL(reddo_skeleton_physics.begun, ReddoSkeletonPhysicsCfg, .state = &s_state, .moment = 0.0);
    float place = 0.0f;
    for (unsigned int at = 0u; at < 60u; at += 1u)
    {
        // the frames of the check are a few, and a double holds them whole
        const double second = (double)at / 60.0;
        place = shown_at(REDDO_SKELETON_PHYSICS_CLOCK, 1, second, second);
    }
    check_that(place > 5.0f, "a play steps the physics by its own time");
    check_that(shown_at(REDDO_SKELETON_PHYSICS_CLOCK, 1, 1.0, 1.0) == 0.0f,
               "a play that passes a reset key brings its constraint to rest");
}

static void forward_checked(void)
{
    const float half = forwarded_to(0.5);
    const float late = forwarded_to(1.7);
    const float reset = forwarded_to(1.0);
    check_that((half > 1.0f) && (late > 1.0f) && near(reset, 0.0f, 1e-4f),
               "a fast forward has the physics of its frame, and a reset key brings it to rest");
    (void)forwarded_to(1.2);
    check_that(near(forwarded_to(1.7), late, 1e-6f) && near(forwarded_to(0.5), half, 1e-6f),
               "a frame shows one physics for each way to it");
    const float place = shown_at(REDDO_SKELETON_PHYSICS_FORWARD, 0, 0.0, 0.5);
    check_that(near(place, half, 1e-6f), "the pose on show takes the physics of its frame");
    check_that(shown_at(REDDO_SKELETON_PHYSICS_NONE, 0, 0.0, 0.0) == 0.0f, "a pose with no physics has no offset");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_that(skeleton_made(), "the skeleton of the check reads");
    modes_checked();
    clock_checked();
    limits_checked();
    play_checked();
    forward_checked();
    return check_ended();
}

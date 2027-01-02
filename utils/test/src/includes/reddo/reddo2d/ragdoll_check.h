// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// ragdoll_check.h: one ragdoll that a check sets by hand in a world whose game has none. It has room for a few points
// and for no reach
#ifndef REDDO2D_RAGDOLL_CHECK_H
#define REDDO2D_RAGDOLL_CHECK_H
#include "../../../../../../includes/reddo/reddo2d/world.h"

// the room of the ragdoll of a check
#define CHECK_RAGDOLL_POINTS 8u

static PhysicsRagdoll s_hand_ragdoll;
static embed_u64 s_hand_cell[CHECK_RAGDOLL_POINTS * 16u];
static const Reddo2dLive *s_hand_live[1];
static embed_i64 s_hand_inertia[1];
static embed_i32 s_hand_place[2];
static unsigned char s_hand_used[1];
static unsigned char s_hand_marks[1];

// the ragdoll of the check as the one ragdoll of `world`, with no points
static PhysicsRagdoll *hand_ragdoll(Reddo2dWorld *world)
{
    EMBED_CALL(physics_ragdoll.laid, PhysicsCfg, .ragdoll = &s_hand_ragdoll, .cell = s_hand_cell,
               .count = CHECK_RAGDOLL_POINTS);
    s_hand_live[0] = EMBED_NULL;
    s_hand_used[0] = 1u;
    world->ragdolls_count = 1u;
    world->ragdoll_points = CHECK_RAGDOLL_POINTS;
    world->ragdoll_reaches = 0u;
    world->ragdolls = &s_hand_ragdoll;
    world->ragdoll_used = s_hand_used;
    world->ragdoll_marks = s_hand_marks;
    world->ragdoll_live = s_hand_live;
    world->ragdoll_inertia = s_hand_inertia;
    world->reach_place = s_hand_place;
    world->plant_place = s_hand_place;
    world->reach_marks = s_hand_marks;
    return &s_hand_ragdoll;
}

#endif

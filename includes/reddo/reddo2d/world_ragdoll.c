// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// world_ragdoll.c: the ragdolls of the instances of a world. An object with `ragdoll` takes one at its start, and a
// row that goes gives it back. Each step puts the pose of the row in the space of the room, as the targets of its
// points. The pose is the share of the way between two frames by the image index, mirrored by the scales of the row.
//
// Then the ragdoll moves toward it through includes/reddo/physics, by the strength and the damping of the row and the
// falloff of its object. Its joints stay inside the range of the frames of its skeleton, and its contacts have the
// friction and the restitution of its object. A ragdoll whose live limbs change, or whose pose jumps far in one step,
// starts again at its pose.
//
// Each bone has the mass of its length at the density of the object. The row keeps the inverse mass and the inverse
// inertia of its bones in its pose. Its pose turns by the angle of the row about the center of its mass.
//
// The ragdolls of a step go over the workers of a job ring. A ragdoll reads and writes its own row, and no worker reads
// the row of another. The marks of each ragdoll change after the last of them, on the thread of the caller
#include "base/job_ring/job_workers.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform.h"
#include "world_internal.h"

// the whole share of the way between two frames, in 16.16
#define RAGDOLL_WHOLE 65536

// a jump of the pose in one step past the speed of its row, past which the ragdoll starts again at its pose
#define RAGDOLL_JUMP REDDO2D_FIXED(32)

// the place the share `share` of the way from `before` to `after`, all in 16.16
static embed_i32 ragdoll_between(embed_i32 before, embed_i32 after, embed_i32 share)
{
    // two places of a pose lie inside 32767 pixels, and a share of their way stays inside 32 bits
    return before + (embed_i32)((((embed_i64)after - (embed_i64)before) * share) / RAGDOLL_WHOLE);
}

// The room of the ragdolls of a world: their count, and the most points and reaches of a sprite
typedef struct
{
    unsigned int ragdolls;
    unsigned int points;
    unsigned int reaches;
} RagdollRoom;

// The room of the ragdolls of `game` with its `count` sprites `sprites`. The count is that of the instances that a
// world can have, or 0 where no object has a ragdoll. Thus each instance can have its own, and no game comes to an end
// of them
static RagdollRoom ragdoll_room_counted(const Reddo2dGame *game, const Reddo2dSprite *sprites, unsigned int count)
{
    RagdollRoom room = {0u, 0u, 0u};
    for (unsigned int object = 0u; object < game->count.objects; object += 1u)
    {
        room.ragdolls = (game->objects[object].value[REDDO2D_OBJECT_RAGDOLL] != 0) ? REDDO2D_INSTANCES : room.ragdolls;
    }
    for (unsigned int sprite = 0u; sprite < count; sprite += 1u)
    {
        const Reddo2dLiveRig *const rig = (sprites[sprite].live != EMBED_NULL) ? sprites[sprite].live->rig : EMBED_NULL;
        const unsigned int points = (rig != EMBED_NULL) ? rig->points : 0u;
        const unsigned int reaches = (rig != EMBED_NULL) ? rig->reaches : 0u;
        room.points = (points > room.points) ? points : room.points;
        room.reaches = (reaches > room.reaches) ? reaches : room.reaches;
    }
    return room;
}

// the parts of the cell of the ragdolls
#define RAGDOLL_PARTS 10u

// The bytes of each part of the cell of the ragdolls into `parts`, in the order of the cell. First are the records, the
// live limbs, the inertias and the rows of a step. Then come the tables of the points, and the places of the reaches
// and of the plants. Last are the marks of the reaches, the ragdolls in use and their marks. Each part has a multiple
// of 8 bytes. The answer is the sum
static unsigned long long ragdoll_parts_counted(const RagdollRoom *room, unsigned long long *parts)
{
    const unsigned long long ragdolls = room->ragdolls;
    const unsigned long long reaches = ragdolls * room->reaches;
    parts[0] = ragdolls * EMBED_SIZEOF(PhysicsRagdoll);
    parts[1] = ragdolls * EMBED_SIZEOF(const Reddo2dLive *);
    parts[2] = ragdolls * EMBED_SIZEOF(embed_i64);
    parts[3] = ragdolls * EMBED_SIZEOF(Reddo2dRagdollRow);
    parts[4] = ragdolls * EMBED_CALL(physics_ragdoll.bytes, PhysicsCfg, .count = room->points);
    parts[5] = reaches * 2ULL * EMBED_SIZEOF(embed_i32);
    parts[6] = reaches * 2ULL * EMBED_SIZEOF(embed_i32);
    parts[7] = reaches;
    parts[8] = ragdolls;
    parts[9] = ragdolls;
    unsigned long long bytes = 0ULL;
    for (unsigned int at = 0u; at < RAGDOLL_PARTS; at += 1u)
    {
        parts[at] = ((parts[at] + 7ULL) / 8ULL) * 8ULL;
        bytes += parts[at];
    }
    return bytes;
}

unsigned long long reddo2d_world_ragdoll_bytes(const Reddo2dWorldCfg *args)
{
    const RagdollRoom room = ragdoll_room_counted(args->game, args->sprites, args->sprites_count);
    unsigned long long parts[RAGDOLL_PARTS];
    return ragdoll_parts_counted(&room, parts);
}

int world_ragdolls_laid(Reddo2dWorld *world, void *cell)
{
    const RagdollRoom room = ragdoll_room_counted(world->game, world->sprites, world->sprites_count);
    unsigned long long parts[RAGDOLL_PARTS];
    (void)ragdoll_parts_counted(&room, parts);
    world->ragdolls_count = 0u;
    if (room.ragdolls == 0u)
    {
        return 1;
    }
    if (cell == EMBED_NULL)
    {
        return 0;
    }
    unsigned char *place[RAGDOLL_PARTS];
    unsigned char *next = (unsigned char *)cell;
    for (unsigned int at = 0u; at < RAGDOLL_PARTS; at += 1u)
    {
        place[at] = next;
        next += parts[at];
    }
    world->ragdolls_count = room.ragdolls;
    world->ragdoll_points = room.points;
    world->ragdoll_reaches = room.reaches;
    // each part starts at a multiple of 8 bytes, which each of its records can start at
    world->ragdolls = (PhysicsRagdoll *)(void *)place[0];
    world->ragdoll_live = (const Reddo2dLive **)(void *)place[1];
    world->ragdoll_inertia = (embed_i64 *)(void *)place[2];
    world->ragdoll_rows = (Reddo2dRagdollRow *)(void *)place[3];
    world->reach_place = (embed_i32 *)(void *)place[5];
    world->plant_place = (embed_i32 *)(void *)place[6];
    world->reach_marks = place[7];
    world->ragdoll_used = place[8];
    world->ragdoll_marks = place[9];
    const unsigned long long width = parts[4] / room.ragdolls;
    for (unsigned int at = 0u; at < room.ragdolls; at += 1u)
    {
        EMBED_CALL(physics_ragdoll.laid, PhysicsCfg, .ragdoll = &world->ragdolls[at], .cell = &place[4][at * width],
                   .count = room.points);
    }
    EMBED_CALL(memor.set, MemoriaCfg, .dst = world->ragdoll_used, .val = 0u, .bytes = (embed_word)parts[8]);
    return 1;
}

void world_ragdolls_digest(const Reddo2dWorld *world, Blake3 *hash)
{
    const unsigned long long bytes = (world->ragdolls_count != 0u)
                                         ? EMBED_CALL(physics_ragdoll.bytes, PhysicsCfg, .count = world->ragdoll_points)
                                         : 0ULL;
    const unsigned long long reaches = world->ragdoll_reaches;
    for (unsigned int row = 0u; row < world->count; row += 1u)
    {
        const unsigned int at = world->ragdoll[row];
        if (at == REDDO2D_NONE)
        {
            continue;
        }
        const PhysicsRagdoll *const ragdoll = &world->ragdolls[at];
        blake3_taken(hash, &ragdoll->count, EMBED_SIZEOF(ragdoll->count));
        blake3_taken(hash, &ragdoll->batches, EMBED_SIZEOF(ragdoll->batches));
        // the tables of a ragdoll lie in one run, the places across first
        blake3_taken(hash, ragdoll->x, bytes);
        blake3_taken(hash, &world->ragdoll_marks[at], 1ULL);
        blake3_taken(hash, &world->plant_place[at * reaches * 2u], reaches * 2ULL * EMBED_SIZEOF(embed_i32));
        blake3_taken(hash, &world->reach_marks[at * reaches], reaches);
    }
}

unsigned int world_ragdoll_taken(Reddo2dWorld *world, unsigned int object)
{
    if ((world->game->objects[object].value[REDDO2D_OBJECT_RAGDOLL] == 0) || (world->ragdolls_count == 0u))
    {
        return REDDO2D_NONE;
    }
    // each instance has one ragdoll at most, and thus a new instance finds one that is free
    const unsigned char *const free = (const unsigned char *)EMBED_CALL(
        memor.chr, MemoriaCfg, .src = world->ragdoll_used, .val = 0u, .bytes = world->ragdolls_count);
    if (free == EMBED_NULL)
    {
        return REDDO2D_NONE;
    }
    // a place among the ragdolls is below REDDO2D_INSTANCES
    const unsigned int at = (unsigned int)(free - world->ragdoll_used);
    const embed_word reaches = world->ragdoll_reaches;
    PhysicsRagdoll *const ragdoll = &world->ragdolls[at];
    // the digest has each value of a ragdoll in use, and thus none of an instance before it stays
    const embed_word bytes = (embed_word)EMBED_CALL(physics_ragdoll.bytes, PhysicsCfg, .count = world->ragdoll_points);
    EMBED_CALL(memor.set, MemoriaCfg, .dst = ragdoll->x, .val = 0u, .bytes = bytes);
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &world->reach_place[at * reaches * 2u], .val = 0u,
               .bytes = reaches * 2u * EMBED_SIZEOF(embed_i32));
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &world->plant_place[at * reaches * 2u], .val = 0u,
               .bytes = reaches * 2u * EMBED_SIZEOF(embed_i32));
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &world->reach_marks[at * reaches], .val = 0u, .bytes = reaches);
    ragdoll->count = 0u;
    ragdoll->batches = 0u;
    world->ragdoll_used[at] = 1u;
    world->ragdoll_marks[at] = 0u;
    world->ragdoll_live[at] = EMBED_NULL;
    world->ragdoll_inertia[at] = 0;
    return at;
}

void world_ragdolls_given(Reddo2dWorld *world)
{
    for (unsigned int row = 0u; row < world->count; row += 1u)
    {
        const unsigned int ragdoll = world->ragdoll[row];
        if (((world->flags[row] & REDDO2D_ALIVE) == 0u) && (ragdoll != REDDO2D_NONE))
        {
            world->ragdoll_used[ragdoll] = 0u;
        }
    }
}

// whether the ragdoll `at` had the mark `mark`, a REDDO2D_RAGDOLL_* bit, at the last step
static int ragdoll_had(const Reddo2dWorld *world, unsigned int at, unsigned int mark)
{
    return (world->ragdoll_marks[at] & mark) != 0u;
}

// A pose of a sprite. It has its frame and the next frame, each in the frames of its live limbs. Then comes the share
// of the way between them
typedef struct
{
    embed_word from;
    embed_word to;
    embed_i32 share;
} RagdollPose;

// the pose of the sprite `sprite` at the image index `index`
static RagdollPose ragdoll_pose(const Reddo2dWorld *world, unsigned int sprite, embed_i32 index)
{
    const Reddo2dSprite *const held = &world->sprites[sprite];
    // a sprite has far fewer than 32768 frames
    const embed_i32 frames = (embed_i32)held->frames;
    const embed_i32 frame = ((index >> REDDO2D_FIXED_SHIFT) < frames) ? (index >> REDDO2D_FIXED_SHIFT) : (frames - 1);
    const embed_i32 next = ((frame + 1) == frames) ? 0 : (frame + 1);
    // a frame inside the frames of the sprite is at 0 or above
    return (RagdollPose){held->live_frame[(unsigned int)frame], held->live_frame[(unsigned int)next],
                         index & (RAGDOLL_WHOLE - 1)};
}

// The value `at` of `values` at the pose `pose`. The table `values` has `width` values for each frame
static embed_i32 ragdoll_value(const embed_i32 *values, embed_word width, const RagdollPose *pose, embed_word at)
{
    return ragdoll_between(values[(pose->from * width) + at], values[(pose->to * width) + at], pose->share);
}

// 1 where the jump `jump` of a pose on one axis is more than RAGDOLL_JUMP past the speed `speed` of its row
static int ragdoll_jumped(embed_i32 jump, embed_i32 speed)
{
    const embed_i64 most = (embed_i64)RAGDOLL_JUMP + ((speed < 0) ? -(embed_i64)speed : (embed_i64)speed);
    return ((embed_i64)jump > most) || ((embed_i64)jump < -most);
}

// The targets of the points of `ragdoll` at the pose of the row `row`, whose sprite plays `live`. The targets before
// the step keep the targets of the last step.
//
// A blend after a change of the sprite goes from the pose where it starts to the pose of the row. It takes
// REDDO2D_BLEND_TICKS steps, as the draw takes. Thus a change of the sprite does not pull the limbs across in one step.
// A blend from a sprite with other limbs does not run
static void ragdoll_posed(const Reddo2dWorld *world, unsigned int row, const Reddo2dLive *live, PhysicsRagdoll *ragdoll)
{
    const RagdollPose after = ragdoll_pose(world, world->sprite[row], world->image_index[row]);
    const unsigned int start = world->blend_sprite[row];
    const embed_i32 left = world->blend_ticks[row];
    const int blends = (left > 0) && (start < world->sprites_count) && (world->sprites[start].live == live);
    const RagdollPose before = blends ? ragdoll_pose(world, start, world->blend_index[row]) : after;
    // a blend has at most REDDO2D_BLEND_TICKS steps left
    const embed_i32 mixed =
        blends ? (((REDDO2D_BLEND_TICKS - left) * RAGDOLL_WHOLE) / REDDO2D_BLEND_TICKS) : RAGDOLL_WHOLE;
    const embed_word width = (embed_word)live->rig->points * 2u;
    const embed_i32 across = (world->image_xscale[row] < 0) ? -1 : 1;
    const embed_i32 down = (world->image_yscale[row] < 0) ? -1 : 1;
    for (unsigned int at = 0u; at < live->rig->points; at += 1u)
    {
        const embed_word place = 2u * (embed_word)at;
        const embed_i32 x = ragdoll_between(ragdoll_value(live->targets, width, &before, place),
                                            ragdoll_value(live->targets, width, &after, place), mixed);
        const embed_i32 y = ragdoll_between(ragdoll_value(live->targets, width, &before, place + 1u),
                                            ragdoll_value(live->targets, width, &after, place + 1u), mixed);
        ragdoll->target_x_previous[at] = ragdoll->target_x[at];
        ragdoll->target_y_previous[at] = ragdoll->target_y[at];
        ragdoll->target_x[at] = world->x[row] + (across * x);
        ragdoll->target_y[at] = world->y[row] + (down * y);
        ragdoll->rest[at] = ragdoll_between(ragdoll_value(live->rests, live->rig->points, &before, at),
                                            ragdoll_value(live->rests, live->rig->points, &after, at), mixed);
    }
}

// The ragdoll `ragdoll` started again at its targets, at rest, with the links of the rig of `live`. Each bone has the
// mass of its length at the density of `object`, and a root has no lump. The limits of the joints are the range of
// the frames of `live`, with the slack of `object` on each side
static void ragdoll_started(PhysicsRagdoll *ragdoll, const Reddo2dLive *live, const Reddo2dObject *object)
{
    const embed_i32 density = object->value[REDDO2D_OBJECT_DENSITY];
    const unsigned int points = live->rig->points;
    ragdoll->count = points;
    for (unsigned int at = 0u; at < points; at += 1u)
    {
        // a density inside REDDO2D_DENSITY_MOST times a length inside 32768 pixels fits 51 bits
        const embed_i64 whole = ((embed_i64)density * (embed_i64)ragdoll->rest[at]) / REDDO2D_FIXED(1);
        // a loose bone is a cloth with no mass, and thus the body swings it and takes nothing back
        const int swings = (live->rig->marks[at] & PHYSICS_MARK_LOOSE) != 0u;
        // a pinned point is the root of such a cloth on a bone that has its own mass
        const int pinned = (live->rig->marks[at] & PHYSICS_MARK_PINNED) != 0u;
        ragdoll->marks[at] = live->rig->marks[at];
        ragdoll->pin_tip[at] = live->rig->pin_tip[at];
        const embed_i64 mass = (swings || pinned) ? 0 : whole;
        // the mass stays inside PHYSICS_BONE_MASS_MOST, which fits 32 bits
        ragdoll->mass[at] = (embed_i32)((mass < PHYSICS_BONE_MASS_MOST) ? mass : PHYSICS_BONE_MASS_MOST);
        ragdoll->radius[at] = live->rig->radius[at];
        ragdoll->swing[at] = live->rig->swing[at];
        ragdoll->drag[at] = live->rig->drag[at];
        ragdoll->parent[at] = live->rig->parent[at];
        ragdoll->upright[at] = live->rig->upright[at];
        ragdoll->x[at] = ragdoll->target_x[at];
        ragdoll->y[at] = ragdoll->target_y[at];
        ragdoll->x_previous[at] = ragdoll->target_x[at];
        ragdoll->y_previous[at] = ragdoll->target_y[at];
        ragdoll->target_x_previous[at] = ragdoll->target_x[at];
        ragdoll->target_y_previous[at] = ragdoll->target_y[at];
    }
    EMBED_CALL(physics_ragdoll.batched, PhysicsCfg, .ragdoll = ragdoll);
    EMBED_CALL(physics_ragdoll.limited, PhysicsCfg, .ragdoll = ragdoll, .poses = live->targets, .count = live->frames,
               .ranges = live->ranges, .margin = object->value[REDDO2D_OBJECT_SLACK]);
}

// The body of includes/reddo/physics that holds the one row `row`
static PhysicsBodies ragdoll_body(Reddo2dWorld *world, unsigned int row)
{
    return (PhysicsBodies){.x = &world->x[row],
                           .y = &world->y[row],
                           .hspeed = &world->hspeed[row],
                           .vspeed = &world->vspeed[row],
                           .gravity_x = &world->gravity_x[row],
                           .gravity_y = &world->gravity_y[row],
                           .friction = &world->friction[row],
                           .angle = &world->phy_rotation[row],
                           .spin = &world->phy_angular_velocity[row],
                           .inverse_mass = &world->inverse_mass[row],
                           .inverse_inertia = &world->inverse_inertia[row],
                           .count = 1u};
}

// The mass of the ragdoll `at` of the row `row` at its pose, kept as the inverses of the row. The spin keeps its
// angular momentum as the inertia changes. A row on the floor has no spin, and a row that stands also springs its angle
// back by its strength. Then the targets turn by the angle about the center.
//
// A row that goes limp at this step, where `fell` is 1, keeps its spin on the floor too. The hit that threw it came
// after the row landed, and its body takes that spin with it
static void ragdoll_weighed(Reddo2dWorld *world, unsigned int row, unsigned int at, PhysicsRagdoll *ragdoll,
                            int standing, int fell)
{
    PhysicsMass mass = {0};
    EMBED_CALL(physics_body.massed, PhysicsCfg, .ragdoll = ragdoll, .posed = 1, .mass_out = &mass);
    world->inverse_mass[row] = mass.inverse_mass;
    world->inverse_inertia[row] = mass.inverse_inertia;
    // a ragdoll that starts has no inertia before, and it keeps its spin
    const embed_i64 before = (world->ragdoll_inertia[at] != 0) ? world->ragdoll_inertia[at] : mass.inertia;
    PhysicsBodies body = ragdoll_body(world, row);
    EMBED_CALL(physics_body.spun, PhysicsCfg, .bodies = &body, .inertia = &before);
    world->ragdoll_inertia[at] = mass.inertia;
    const embed_i32 kept = standing ? (REDDO2D_FIXED(1) - world->strength[row]) : REDDO2D_FIXED(1);
    // an angle of 31 bits times a share inside 1 fits 48 bits, and the angle after is below the angle before
    world->phy_rotation[row] = (embed_i32)(((embed_i64)world->phy_rotation[row] * kept) / REDDO2D_FIXED(1));
    world->phy_angular_velocity[row] =
        (((world->flags[row] & REDDO2D_LANDED) != 0u) && !fell) ? 0 : world->phy_angular_velocity[row];
    EMBED_CALL(physics_body.turned, PhysicsCfg, .ragdoll = ragdoll, .angle = world->phy_rotation[row],
               .center_x = mass.x, .center_y = mass.y);
}

// The body of `ragdoll` takes the speed and the spin of the row `row` where `fell` is 1, the step where the row goes
// limp. Thus the knock, the lift and the turn of a hit throw the whole body. The points already move as their pose
// moves. Thus each takes the speed of the row less the speed of the center. It also takes the turn of the row less the
// turn of the body. The center then has the speed of the row, and the limbs keep their own motion about it
static void ragdoll_thrown(const Reddo2dWorld *world, unsigned int row, PhysicsRagdoll *ragdoll, int fell)
{
    PhysicsMass center = {0};
    EMBED_CALL(physics_body.massed, PhysicsCfg, .ragdoll = ragdoll, .mass_out = &center);
    if (!fell || (center.mass == 0))
    {
        return;
    }
    // each end of a bone has half of its mass. A mass below 2^25 times a speed below 2^24 fits 49 bits
    embed_i64 mass[PHYSICS_POINTS] = {0};
    embed_i64 moved_x = 0;
    embed_i64 moved_y = 0;
    embed_i64 whole = 0;
    for (unsigned int point = 0u; point < ragdoll->count; point += 1u)
    {
        const unsigned int parent = ragdoll->parent[point];
        const int jointed = parent < point;
        const embed_i64 half = ragdoll->mass[point] / 2;
        mass[point] += jointed ? half : ragdoll->mass[point];
        mass[jointed ? parent : point] += jointed ? half : 0;
    }
    for (unsigned int point = 0u; point < ragdoll->count; point += 1u)
    {
        moved_x += mass[point] * ((embed_i64)ragdoll->x[point] - ragdoll->x_previous[point]);
        moved_y += mass[point] * ((embed_i64)ragdoll->y[point] - ragdoll->y_previous[point]);
        whole += mass[point];
    }
    const embed_i64 divisor = whole + (embed_i64)(whole == 0);
    const embed_i64 across = moved_x / divisor;
    const embed_i64 down = moved_y / divisor;
    // The moment of the momentum over the moment of inertia is the spin. A place is in 1/64 of a pixel, inside 2^15,
    // and a mass loses 8 bits. Thus each moment fits 57 bits, and the sum of 32 of them 62. A mass loses more bits with
    // each 32 points more, and the spin is the same share of two sums
    const embed_i64 part = 256 * (1 + ((embed_i64)ragdoll->count / 33));
    embed_i64 moment = 0;
    embed_i64 inertia = 0;
    for (unsigned int point = 0u; point < ragdoll->count; point += 1u)
    {
        const embed_i64 apart_x = ((embed_i64)ragdoll->x[point] - center.x) / 1024;
        const embed_i64 apart_y = ((embed_i64)ragdoll->y[point] - center.y) / 1024;
        const embed_i64 speed_x = ((embed_i64)ragdoll->x[point] - ragdoll->x_previous[point]) - across;
        const embed_i64 speed_y = ((embed_i64)ragdoll->y[point] - ragdoll->y_previous[point]) - down;
        moment += (mass[point] / part) * ((apart_x * speed_y) - (apart_y * speed_x));
        inertia += (mass[point] / part) * ((apart_x * apart_x) + (apart_y * apart_y));
    }
    const embed_i64 span = inertia / 64;
    const embed_i64 spin = world->phy_angular_velocity[row] - ((span != 0) ? (moment / span) : 0);
    for (unsigned int point = 0u; point < ragdoll->count; point += 1u)
    {
        const embed_i64 apart_x = (embed_i64)ragdoll->x[point] - (embed_i64)center.x;
        const embed_i64 apart_y = (embed_i64)ragdoll->y[point] - (embed_i64)center.y;
        // a spin below 2^31 times a place inside 512 pixels fits 56 bits, and the move of one step fits 32 bits
        ragdoll->x_previous[point] -=
            (embed_i32)((world->hspeed[row] - across) - ((spin * apart_y) / REDDO2D_FIXED(1)));
        ragdoll->y_previous[point] -= (embed_i32)((world->vspeed[row] - down) + ((spin * apart_x) / REDDO2D_FIXED(1)));
    }
}

// The row `row` and the targets of `ragdoll` move across by the gap from the root target to the root, where `rose`
// is 1. The row goes limp no more at that step. Thus the springs lift the body where it lies, and do not pull it
// across. Each target before the step is then the target. Thus the change of the pose at the rise gives no speed. The
// row also rises upright, with no spin
static void ragdoll_risen(Reddo2dWorld *world, unsigned int row, PhysicsRagdoll *ragdoll, int rose)
{
    const embed_i32 gap = rose ? (ragdoll->x[0] - ragdoll->target_x[0]) : 0;
    world->x[row] += gap;
    world->phy_rotation[row] = rose ? 0 : world->phy_rotation[row];
    world->phy_angular_velocity[row] = rose ? 0 : world->phy_angular_velocity[row];
    for (unsigned int point = 0u; point < ragdoll->count; point += 1u)
    {
        ragdoll->target_x[point] += gap;
        ragdoll->target_x_previous[point] = rose ? ragdoll->target_x[point] : ragdoll->target_x_previous[point];
        ragdoll->target_y_previous[point] = rose ? ragdoll->target_y[point] : ragdoll->target_y_previous[point];
    }
}

// The row `row` of a limp ragdoll moved across under the root of `ragdoll`, with the speed of the root across. The
// row keeps its place down, and its own motion and the solid tiles move it down. The angle of the row is the lean of
// its body, as its spin does not know the contacts of the points. The solid tiles stop the mask of a
// solid row on that move across. Thus the mask of a limp row does not go into a wall, and the row rises outside it
static void ragdoll_followed(Reddo2dWorld *world, unsigned int row, PhysicsRagdoll *ragdoll)
{
    const embed_i32 offset = ragdoll->target_x[0] - world->x[row];
    world->hspeed[row] = ragdoll->x[0] - ragdoll->x_previous[0];
    const embed_i32 move = (ragdoll->x[0] - offset) - world->x[row];
    PhysicsBox box = world_box(world, row, world->x[row], world->y[row]);
    embed_i32 went[2] = {move, 0};
    if (world_stopped(world, row, &box))
    {
        (void)EMBED_CALL(physics_tiles.moved, PhysicsCfg, .tiles = world->tiles, .box = &box, .dx = move,
                         .went_out = went);
    }
    world->x[row] += went[0];
    world->phy_rotation[row] = EMBED_CALL(physics_ragdoll.leaned, PhysicsCfg, .ragdoll = ragdoll);
}

// `place` mirrored about `axis`
static embed_i32 ragdoll_mirrored(embed_i32 place, embed_i32 axis)
{
    // a point of a ragdoll and a plant lie inside 512 pixels of the place of the row, and so does the mirror
    return (embed_i32)((2 * (embed_i64)axis) - (embed_i64)place);
}

// The ragdoll `ragdoll`, the ragdoll `at` of the row `row`, mirrored where the row turned since the last step. A turn
// across mirrors each point, each target and each plant about the place of the row before the step. A turn upside down
// mirrors them about its place down. Each point keeps its speed, and the angle and the spin of the row change sign.
//
// Thus the body turns at once, as its sprite turns, and its limbs do not swing across. A ragdoll turns only where
// `kept` is 1, the ragdoll keeps its live limbs, and it is not limp
static void ragdoll_turned(Reddo2dWorld *world, unsigned int row, unsigned int at, PhysicsRagdoll *ragdoll, int kept)
{
    const int across = world->image_xscale[row] < 0;
    const int down = world->image_yscale[row] < 0;
    const int turns = kept && (world->strength[row] != 0);
    const int turned_across = turns && (across != ragdoll_had(world, at, REDDO2D_RAGDOLL_ACROSS));
    const int turned_down = turns && (down != ragdoll_had(world, at, REDDO2D_RAGDOLL_DOWN));
    const embed_i32 axis_x = world->xprevious[row];
    const embed_i32 axis_y = world->yprevious[row];
    for (unsigned int point = 0u; (turned_across || turned_down) && (point < ragdoll->count); point += 1u)
    {
        const embed_i32 speed_x = ragdoll->x[point] - ragdoll->x_previous[point];
        const embed_i32 speed_y = ragdoll->y[point] - ragdoll->y_previous[point];
        ragdoll->x[point] = turned_across ? ragdoll_mirrored(ragdoll->x[point], axis_x) : ragdoll->x[point];
        ragdoll->y[point] = turned_down ? ragdoll_mirrored(ragdoll->y[point], axis_y) : ragdoll->y[point];
        ragdoll->x_previous[point] = ragdoll->x[point] - speed_x;
        ragdoll->y_previous[point] = ragdoll->y[point] - speed_y;
        ragdoll->target_x[point] =
            turned_across ? ragdoll_mirrored(ragdoll->target_x[point], axis_x) : ragdoll->target_x[point];
        ragdoll->target_y[point] =
            turned_down ? ragdoll_mirrored(ragdoll->target_y[point], axis_y) : ragdoll->target_y[point];
    }
    for (unsigned int reach = 0u; reach < world->ragdoll_reaches; reach += 1u)
    {
        const int planted = world_reach_marked(world, at, reach, REDDO2D_REACH_PLANTED);
        embed_i32 *const plant = world_plant(world, at, reach);
        plant[0] = (planted && turned_across) ? ragdoll_mirrored(plant[0], axis_x) : plant[0];
        plant[1] = (planted && turned_down) ? ragdoll_mirrored(plant[1], axis_y) : plant[1];
    }
    // the angle of a row springs back inside a turn, and its spin stays far inside 32 bits. Each sign changes safely
    const int flipped = turned_across != turned_down;
    world->phy_rotation[row] = flipped ? -world->phy_rotation[row] : world->phy_rotation[row];
    world->phy_angular_velocity[row] = flipped ? -world->phy_angular_velocity[row] : world->phy_angular_velocity[row];
}

// the ways that the row `row` faces kept in the marks of its ragdoll `at`, for the next step
static void ragdoll_way_kept(Reddo2dWorld *world, unsigned int row, unsigned int at)
{
    const unsigned int across = (world->image_xscale[row] < 0) ? REDDO2D_RAGDOLL_ACROSS : 0u;
    const unsigned int down = (world->image_yscale[row] < 0) ? REDDO2D_RAGDOLL_DOWN : 0u;
    // the marks of a ragdoll fit a byte
    world->ragdoll_marks[at] = (unsigned char)((world->ragdoll_marks[at] & REDDO2D_RAGDOLL_LIMP) | across | down);
}

// the plants of each foot of the ragdoll `at` given up, as the ragdoll starts again
static void ragdoll_unplanted(Reddo2dWorld *world, unsigned int at)
{
    for (unsigned int reach = 0u; reach < world->ragdoll_reaches; reach += 1u)
    {
        world_reach_mark_put(world, at, reach, REDDO2D_REACH_PLANTED, 0);
    }
}

// The step of the ragdoll `at` of the row `row`, whose sprite plays `live`. It writes the row and the ragdoll alone,
// and it reads the marks of the ragdolls as they were before the step
static void ragdoll_row_stepped(Reddo2dWorld *world, unsigned int row, unsigned int at, const Reddo2dLive *live)
{
    PhysicsRagdoll *const ragdoll = &world->ragdolls[at];
    ragdoll_turned(world, row, at, ragdoll, world->ragdoll_live[at] == live);
    ragdoll_posed(world, row, live, ragdoll);
    const embed_i32 jump_x = ragdoll->target_x[0] - ragdoll->target_x_previous[0];
    const embed_i32 jump_y = ragdoll->target_y[0] - ragdoll->target_y_previous[0];
    // a fast row moves its pose far in one step, and that is no jump. A speed is below 2^31, and the sum fits 64
    // bits
    const int jumped = ragdoll_jumped(jump_x, world->hspeed[row]) || ragdoll_jumped(jump_y, world->vspeed[row]);
    if ((world->ragdoll_live[at] != live) || jumped)
    {
        ragdoll_started(ragdoll, live, &world->game->objects[world->object[row]]);
        ragdoll_unplanted(world, at);
        world->ragdoll_live[at] = live;
    }
    const int limp = world->strength[row] == 0;
    const int lay = ragdoll_had(world, at, REDDO2D_RAGDOLL_LIMP);
    const int fell = limp && !lay;
    ragdoll_risen(world, row, ragdoll, !limp && lay);
    const int standing = !limp && ((world->flags[row] & REDDO2D_LANDED) != 0u);
    ragdoll_weighed(world, row, at, ragdoll, standing, fell);
    ragdoll_thrown(world, row, ragdoll, fell);
    world_ragdoll_reached(world, row, at, live, ragdoll, limp);
    const embed_i32 *const values = world->game->objects[world->object[row]].value;
    const int mirrored = (world->image_xscale[row] < 0) != (world->image_yscale[row] < 0);
    EMBED_CALL(physics_ragdoll.stepped, PhysicsCfg, .ragdoll = ragdoll, .stiffness = world->strength[row],
               .falloff = values[REDDO2D_OBJECT_FALLOFF], .damping_ratio = world->damping[row],
               .tone = world->tone[row], .pull_x = world->gravity_x[row], .pull_y = world->gravity_y[row],
               .static_friction = values[REDDO2D_OBJECT_STATIC_FRICTION],
               .dynamic_friction = values[REDDO2D_OBJECT_DYNAMIC_FRICTION],
               .restitution = values[REDDO2D_OBJECT_RESTITUTION], .mirrored = mirrored, .tiles = world->tiles,
               .floor = world->room_height);
    if (limp)
    {
        ragdoll_followed(world, row, ragdoll);
    }
}

// the ragdolls that are worth the wake of a worker
#define RAGDOLL_WORKER_ROWS 2u

// what the workers of one step share: the counter of the next ragdoll, and the ragdolls of the step with their count
typedef struct
{
    embed_atomic_u32 next;
    Reddo2dWorld *world;
    unsigned int count;
    const Reddo2dRagdollRow *rows;
} RagdollShare;

// One worker of a step: the next ragdoll from the counter, until the ragdolls run out. The answer is always 1, and the
// thread stays for the next job
static int ragdoll_worker_ran(void *supplied)
{
    // Explicit cast takes the pointer that the step gave as the share that it holds until the job ends
    RagdollShare *const share = (RagdollShare *)supplied;
    for (;;)
    {
        const embed_u32 at = EMBED_ATOMIC_ADD_32(&share->next, 1u);
        if (at >= share->count)
        {
            return 1;
        }
        const Reddo2dRagdollRow *const row = &share->rows[at];
        ragdoll_row_stepped(share->world, row->row, row->at, row->live);
    }
}

// the workers of the steps of each world of the program, and the places of their ring as a shift, 2^6
#define RAGDOLL_JOBS_SHIFT 6u
static EmbedTicketRingSlot s_ragdoll_jobs[1u << RAGDOLL_JOBS_SHIFT];
static JobWorkers s_ragdoll_workers = JOB_WORKERS_INIT(ragdoll_worker_ran, s_ragdoll_jobs, RAGDOLL_JOBS_SHIFT);

// The ragdolls of `share` stepped by the caller and its workers. Each job ends before the call returns. A system that
// starts no worker leaves each ragdoll to the caller
static void ragdoll_rows_stepped(RagdollShare *share)
{
    const unsigned int processors = platform_processors();
    const unsigned int shares = (share->count + RAGDOLL_WORKER_ROWS - 1u) / RAGDOLL_WORKER_ROWS;
    const unsigned int asked = (shares < processors) ? shares : processors;
    const embed_u32 helpers = (asked > 1u) ? job_workers_started(&s_ragdoll_workers, asked - 1u) : 0u;
    const embed_u32 pushed = ((helpers + 1u) < asked) ? helpers : ((asked > 1u) ? (asked - 1u) : 0u);
    embed_u32 ticket[JOB_WORKERS_MOST];
    for (embed_u32 at = 0u; at < pushed; at += 1u)
    {
        ticket[at] = job_workers_push(&s_ragdoll_workers, share);
    }
    (void)ragdoll_worker_ran(share);
    for (embed_u32 at = 0u; at < pushed; at += 1u)
    {
        job_workers_waited(&s_ragdoll_workers, ticket[at]);
    }
}

void world_ragdolls_stepped(Reddo2dWorld *world, unsigned int count)
{
    RagdollShare share = {.next = EMBED_ATOMIC_INIT(0u), .world = world, .rows = world->ragdoll_rows};
    for (unsigned int row = 0u; row < count; row += 1u)
    {
        const unsigned int at = world->ragdoll[row];
        const unsigned int sprite = world->sprite[row];
        const Reddo2dLive *const live =
            ((at != REDDO2D_NONE) && (sprite < world->sprites_count)) ? world->sprites[sprite].live : EMBED_NULL;
        if ((live == EMBED_NULL) || (live->rig->points == 0u) || !REDDO2D_ACTIVE(world->flags[row]))
        {
            // a ragdoll with no pose to follow starts again at the next pose that it has
            if (at != REDDO2D_NONE)
            {
                world->ragdoll_live[at] = EMBED_NULL;
            }
            continue;
        }
        // each ragdoll has one row, and thus the rows fit the ragdolls
        world->ragdoll_rows[share.count] = (Reddo2dRagdollRow){row, at, live};
        share.count += 1u;
    }
    ragdoll_rows_stepped(&share);
    for (unsigned int at = 0u; at < share.count; at += 1u)
    {
        const Reddo2dRagdollRow *const row = &share.rows[at];
        ragdoll_way_kept(world, row->row, row->at);
        const unsigned int others = world->ragdoll_marks[row->at] & (unsigned int)~REDDO2D_RAGDOLL_LIMP;
        // the marks of a ragdoll fit a byte
        world->ragdoll_marks[row->at] =
            (unsigned char)(others | ((world->strength[row->row] == 0) ? REDDO2D_RAGDOLL_LIMP : 0u));
    }
}

void world_ragdolls_posed(Reddo2dWorld *world)
{
    for (unsigned int row = 0u; row < world->count; row += 1u)
    {
        const unsigned int at = world->ragdoll[row];
        const unsigned int sprite = world->sprite[row];
        const Reddo2dLive *const live =
            ((at != REDDO2D_NONE) && (sprite < world->sprites_count)) ? world->sprites[sprite].live : EMBED_NULL;
        if ((live == EMBED_NULL) || (live->rig->points == 0u) || !REDDO2D_ACTIVE(world->flags[row]))
        {
            continue;
        }
        PhysicsRagdoll *const ragdoll = &world->ragdolls[at];
        ragdoll_turned(world, row, at, ragdoll, 0);
        ragdoll_way_kept(world, row, at);
        ragdoll_posed(world, row, live, ragdoll);
        ragdoll_started(ragdoll, live, &world->game->objects[world->object[row]]);
        ragdoll_unplanted(world, at);
        world->ragdoll_live[at] = live;
    }
}

// The mass of the row `row`, from the bones of its ragdoll where it has one. Else it is the mass of the box of its mask
// at the density of its object
static PhysicsMass ragdoll_mass(Reddo2dWorld *world, unsigned int row)
{
    const unsigned int at = world->ragdoll[row];
    PhysicsMass mass = {0};
    if ((at != REDDO2D_NONE) && (world->ragdoll_live[at] != EMBED_NULL))
    {
        EMBED_CALL(physics_body.massed, PhysicsCfg, .ragdoll = &world->ragdolls[at], .mass_out = &mass);
        return mass;
    }
    PhysicsBox box = world_box_still(world, row);
    EMBED_CALL(physics_body.boxed, PhysicsCfg, .box = &box,
               .density = world->game->objects[world->object[row]].value[REDDO2D_OBJECT_DENSITY], .mass_out = &mass);
    return mass;
}

embed_i32 world_ragdoll_room(const Reddo2dWorld *world, unsigned int row, embed_i32 x)
{
    const unsigned int at = world->ragdoll[row];
    if ((at == REDDO2D_NONE) || (world->ragdoll_live[at] == EMBED_NULL) || (world->strength[row] != 0) ||
        (world->tiles == EMBED_NULL))
    {
        return x;
    }
    const PhysicsRagdoll *const ragdoll = &world->ragdolls[at];
    embed_i32 room = x;
    for (unsigned int point = 0u; (room != 0) && (point < ragdoll->count); point += 1u)
    {
        PhysicsBox box = {.left = ragdoll->x[point],
                          .top = ragdoll->y[point],
                          .right = ragdoll->x[point] + 1,
                          .bottom = ragdoll->y[point] + 1,
                          .body = point};
        (void)EMBED_CALL(physics_tiles.moved, PhysicsCfg, .tiles = world->tiles, .box = &box, .dx = room);
        const embed_i32 went = box.left - ragdoll->x[point];
        // a point that goes the other way, or no way, leaves no room. A shorter move is the new room
        const int along = (room < 0) ? (went < 0) : (went > 0);
        const int shorter = (room < 0) ? (went > room) : (went < room);
        room = !along ? 0 : (shorter ? went : room);
    }
    return room;
}

void world_ragdoll_moved(Reddo2dWorld *world, unsigned int row, embed_i32 x, embed_i32 asked)
{
    const unsigned int at = world->ragdoll[row];
    if ((at == REDDO2D_NONE) || (world->ragdoll_live[at] == EMBED_NULL) || (world->strength[row] != 0))
    {
        return;
    }
    PhysicsRagdoll *const ragdoll = &world->ragdolls[at];
    for (unsigned int point = 0u; point < ragdoll->count; point += 1u)
    {
        const embed_i32 speed_x = ragdoll->x[point] - ragdoll->x_previous[point];
        // the push is a contact, and it stops the speed against it
        const int against = (asked > 0) ? (speed_x < 0) : ((asked < 0) && (speed_x > 0));
        ragdoll->x[point] += x;
        ragdoll->x_previous[point] = ragdoll->x[point] - (against ? 0 : speed_x);
    }
}

void world_ragdoll_carried(Reddo2dWorld *world, unsigned int row, embed_i64 x, embed_i64 y)
{
    const unsigned int at = world->ragdoll[row];
    if ((at == REDDO2D_NONE) || (world->ragdoll_live[at] == EMBED_NULL))
    {
        return;
    }
    PhysicsRagdoll *const ragdoll = &world->ragdolls[at];
    // each place stays near the place of the row, and thus each sum fits 32 bits
    for (unsigned int point = 0u; point < ragdoll->count; point += 1u)
    {
        ragdoll->x[point] = (embed_i32)(ragdoll->x[point] + x);
        ragdoll->y[point] = (embed_i32)(ragdoll->y[point] + y);
        ragdoll->x_previous[point] = (embed_i32)(ragdoll->x_previous[point] + x);
        ragdoll->y_previous[point] = (embed_i32)(ragdoll->y_previous[point] + y);
        ragdoll->target_x[point] = (embed_i32)(ragdoll->target_x[point] + x);
        ragdoll->target_y[point] = (embed_i32)(ragdoll->target_y[point] + y);
        ragdoll->target_x_previous[point] = (embed_i32)(ragdoll->target_x_previous[point] + x);
        ragdoll->target_y_previous[point] = (embed_i32)(ragdoll->target_y_previous[point] + y);
    }
    for (unsigned int reach = 0u; reach < world->ragdoll_reaches; reach += 1u)
    {
        const int planted = world_reach_marked(world, at, reach, REDDO2D_REACH_PLANTED);
        embed_i32 *const plant = world_plant(world, at, reach);
        plant[0] = planted ? (embed_i32)(plant[0] + x) : plant[0];
        plant[1] = planted ? (embed_i32)(plant[1] + y) : plant[1];
    }
}

void world_ragdoll_pushed(Reddo2dWorld *world, unsigned int row, unsigned int other, embed_i32 x, embed_i32 y)
{
    if (row == REDDO2D_NONE)
    {
        return;
    }
    const PhysicsMass mass = ragdoll_mass(world, row);
    world->inverse_mass[row] = mass.inverse_mass;
    world->inverse_inertia[row] = mass.inverse_inertia;
    const int placed = other != REDDO2D_NONE;
    const unsigned int facing = placed ? other : row;
    const embed_i32 across = (world->image_xscale[facing] < 0) ? -x : x;
    embed_i32 way[2] = {0, 0};
    world_turned(world, facing, across, y, way);
    const embed_i32 place_x = placed ? world->x[other] : mass.x;
    const embed_i32 place_y = placed ? world->y[other] : mass.y;
    const embed_i32 apart_x = place_x - mass.x;
    const embed_i32 apart_y = place_y - mass.y;
    const PhysicsImpulses impulse = {.rx = &apart_x, .ry = &apart_y, .jx = &way[0], .jy = &way[1]};
    const embed_i32 hspeed = world->hspeed[row];
    const embed_i32 vspeed = world->vspeed[row];
    PhysicsBodies body = ragdoll_body(world, row);
    EMBED_CALL(physics_body.impulsed, PhysicsCfg, .bodies = &body, .impulses = &impulse);
    const unsigned int at = world->ragdoll[row];
    PhysicsRagdoll *const ragdoll = (at != REDDO2D_NONE) ? &world->ragdolls[at] : EMBED_NULL;
    const unsigned int count = ((ragdoll != EMBED_NULL) && placed) ? ragdoll->count : 0u;
    const embed_i32 speed_x = world->hspeed[row] - hspeed;
    const embed_i32 speed_y = world->vspeed[row] - vspeed;
    // the points near the place of the impulse take its speed once more, and the body bends there
    for (unsigned int point = 0u; point < count; point += 1u)
    {
        const embed_i32 near_x = ragdoll->x[point] - place_x;
        const embed_i32 near_y = ragdoll->y[point] - place_y;
        const int near = (near_x <= REDDO2D_IMPULSE_REACH) && (near_x >= -REDDO2D_IMPULSE_REACH) &&
                         (near_y <= REDDO2D_IMPULSE_REACH) && (near_y >= -REDDO2D_IMPULSE_REACH);
        ragdoll->x_previous[point] -= near ? speed_x : 0;
        ragdoll->y_previous[point] -= near ? speed_y : 0;
    }
}

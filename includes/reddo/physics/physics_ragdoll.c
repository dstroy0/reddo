// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// physics_ragdoll.c: one step of an active ragdoll, in 16.16, so that each target gives the same places. The step has
// PHYSICS_SUBSTEPS substeps, as extended position based dynamics with small steps solves a body. Each substep moves
// each point by its speed and its gravity. Then it solves each constraint once, and the links again after the
// contacts. The move of the point is then its speed, and the restitution and the dynamic friction change that speed.
//
// A drive is a spring with a damper. Its stiffness is the share of the gap that the spring closes in one step, and its
// damping a ratio of the critical damping. The shares of one substep come from them. Thus a drive is the same for each
// mass and for each count of substeps. A stiffness of PHYSICS_ONE is a rigid drive.
//
// The drive of a root pulls it toward its target. The drive of a joint turns its bone toward its angle in the pose. A
// joint is a constraint on the angle of three points: the point, its parent and the base of its reference bone. Each
// moves along the slope of the angle by its inverse mass, as position based dynamics solves a constraint. Thus the
// moves of a joint keep the momentum of the body and its moment. A root is heavy by the stiffness, and a pose that a
// strength holds is then an outside force.
//
// The strength of a joint is a share of the strength of the joint above it. The upright line of the body keeps the
// whole strength. Thus the limbs hang looser than the body. The drives hold the body against the share of the gravity
// that their strength gives, and a slack ragdoll falls.
//
// A limit turns a joint back inside its angles in the same way. Each link then goes back to its length. Then the tiles
// and the floor stop each point, and static friction holds a point in a contact. A stop is a contact with friction and
// restitution, and it takes the whole speed into it. Last, the links go back to their lengths again, and the tiles stop
// each of those moves.
//
// A point that friction holds stays in that pass. Thus a foot does not creep over the ground, and
// a link does not pull a point into a wall.
//
// The joints, the limits and the links go in the order of their batches. The vector form solves a batch in
// lanes, and the scalar form solves it one joint at a time, with the same places
#include "memoria_operor/memoria_operor.h"
#include "physics_ragdoll_internal.h"

_Static_assert((PHYSICS_SUBSTEPS & (PHYSICS_SUBSTEPS - 1u)) == 0u, "a drive takes the root of a step for each half");

// the points of `count` in whole blocks of PHYSICS_LANES
static unsigned int ragdoll_blocks(unsigned int count)
{
    return ((count + PHYSICS_LANES - 1u) / PHYSICS_LANES) * PHYSICS_LANES;
}

// the tables of a ragdoll by the bytes of a value
#define RAGDOLL_WORD_TABLES 16u
#define RAGDOLL_INDEX_TABLES 5u
#define RAGDOLL_BYTE_TABLES 2u

unsigned long long physics_ragdoll_bytes(const PhysicsCfg *args)
{
    const unsigned long long room = ragdoll_blocks(args->count);
    return room * ((RAGDOLL_WORD_TABLES * EMBED_SIZEOF(embed_i32)) + (RAGDOLL_INDEX_TABLES * EMBED_SIZEOF(embed_u16)) +
                   RAGDOLL_BYTE_TABLES);
}

void physics_ragdoll_laid(const PhysicsCfg *args)
{
    PhysicsRagdoll *const ragdoll = args->ragdoll;
    const embed_word room = ragdoll_blocks(args->count);
    // the values of 32 bits come first, then those of 16, then the bytes. Thus each table starts at its own size
    embed_i32 *const word = (embed_i32 *)args->cell;
    embed_u16 *const index = (embed_u16 *)(void *)&word[RAGDOLL_WORD_TABLES * room];
    unsigned char *const byte = (unsigned char *)&index[RAGDOLL_INDEX_TABLES * room];
    *ragdoll = (PhysicsRagdoll){.x = word,
                                .y = &word[room],
                                .x_previous = &word[2u * room],
                                .y_previous = &word[3u * room],
                                .target_x = &word[4u * room],
                                .target_y = &word[5u * room],
                                .target_x_previous = &word[6u * room],
                                .target_y_previous = &word[7u * room],
                                .rest = &word[8u * room],
                                .mass = &word[9u * room],
                                .radius = &word[10u * room],
                                .swing = &word[11u * room],
                                .drag = &word[12u * room],
                                .parent_share = &word[13u * room],
                                .low = &word[14u * room],
                                .high = &word[15u * room],
                                .parent = index,
                                .pin_tip = &index[room],
                                .order = &index[2u * room],
                                .batch_end = &index[3u * room],
                                .base = &index[4u * room],
                                .upright = byte,
                                .marks = &byte[room],
                                // a room of whole blocks of points fits 32 bits
                                .room = (unsigned int)room};
}

// the tables of `step` laid one after the other in `room`, each at whole blocks of `count` points
static void ragdoll_step_laid(RagdollStep *step, embed_i32 *room, unsigned int count)
{
    embed_i32 **const table[RAGDOLL_STEP_TABLES] = {
        &step->weight,     &step->led,       &step->based,       &step->turns_parent, &step->turns_base,
        &step->leads,      &step->given,     &step->spring,      &step->damper,       &step->rooted,
        &step->gravity_x,  &step->gravity_y, &step->radius,      &step->speed_x,      &step->speed_y,
        &step->before_x,   &step->before_y,  &step->start_x,     &step->start_y,      &step->move_x,
        &step->move_y,     &step->block_x,   &step->block_y,     &step->side_x,       &step->side_y,
        &step->press_x,    &step->press_y,   &step->held,        &step->contact_x,    &step->contact_y,
        &step->low_cosine, &step->low_sine,  &step->high_cosine, &step->high_sine,    &step->wide,
        &step->limit,      &step->grip_x,    &step->grip_y,      &step->rub_x,        &step->rub_y,
        &step->back_x,     &step->back_y,
    };
    const embed_word width = ragdoll_blocks(count);
    for (unsigned int at = 0u; at < RAGDOLL_STEP_TABLES; at += 1u)
    {
        *table[at] = &room[at * width];
    }
}

// The weight of each of the `count` points of `ragdoll` into `weight`, its inverse mass as a share of the most
// in 16.16. A point with no mass has the most
static void ragdoll_weighted(const PhysicsRagdoll *ragdoll, unsigned int count, embed_i32 *weight)
{
    embed_i64 masses[PHYSICS_POINTS] = {0};
    ragdoll_masses(ragdoll, count, masses);
    embed_i64 least = 0;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        const int less = (masses[at] > 0) && ((least == 0) || (masses[at] < least));
        least = less ? masses[at] : least;
    }
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        // the least mass over a mass is at most 1, and a mass below 2^30 times 2^16 fits 46 bits
        weight[at] = (masses[at] > 0) ? (embed_i32)((least * PHYSICS_ONE) / masses[at]) : PHYSICS_ONE;
    }
}

// The tables of the step of `ragdoll` into `step`, the parents first. A root, a joint on a root and an upright point
// have the whole stiffness. Each other joint has the share `falloff` of the strength of the joint above it. A joint
// with a base keeps PHYSICS_TONE. A loose point has its own swing alone. The share that a strength holds against the
// stiffness takes off that share of the gravity
static void ragdoll_tabled(const PhysicsRagdoll *ragdoll, unsigned int count, RagdollStep *step, const PhysicsCfg *args)
{
    const embed_i64 squares = (embed_i64)PHYSICS_SUBSTEPS * (embed_i64)PHYSICS_SUBSTEPS;
    embed_i32 strength[PHYSICS_POINTS];
    // the stiffness of each point, which is 0 for a loose one
    embed_i32 stiff[PHYSICS_POINTS];
    embed_i32 weight[PHYSICS_POINTS];
    ragdoll_weighted(ragdoll, count, weight);
    // a drive moves a foot over the ground as a step does, and thus the friction has the share that the drives leave
    const embed_i32 loose = PHYSICS_ONE - args->stiffness;
    const embed_i32 grip = ragdoll_share(args->static_friction, loose);
    const embed_i32 rub = ragdoll_share(args->dynamic_friction, loose);
    const embed_i32 tone = (args->tone > PHYSICS_TONE) ? args->tone : PHYSICS_TONE;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        const unsigned int parent = ragdoll->parent[at];
        const int jointed = parent < at;
        const int above = jointed && (ragdoll->parent[parent] < parent);
        const int whole = !above || (ragdoll->upright[at] != 0u);
        const int based = jointed && (ragdoll->base[at] < PHYSICS_POINTS);
        const int swings = jointed && ragdoll_marked(ragdoll, at, PHYSICS_MARK_LOOSE);
        stiff[at] = swings ? 0 : args->stiffness;
        const embed_i32 driven =
            whole ? args->stiffness : ragdoll_share(strength[jointed ? parent : at], args->falloff);
        strength[at] = swings ? 0 : driven;
        const embed_i32 least = based ? (swings ? ragdoll->swing[at] : tone) : 0;
        const embed_i32 drive = (strength[at] > least) ? strength[at] : least;
        // a root keeps its place in a joint, and a parent is heavy by the stiffness in a link
        const embed_i32 share = ragdoll->parent_share[at];
        step->weight[at] = jointed ? weight[at] : ragdoll_share(weight[at], PHYSICS_ONE - args->stiffness);
        step->led[at] = ragdoll_share(weight[at], PHYSICS_ONE - stiff[at]);
        step->based[at] = based ? -1 : 0;
        const int base_swings = based && ragdoll_marked(ragdoll, ragdoll->base[at], PHYSICS_MARK_LOOSE);
        step->turns_base[at] = (based && (!swings || base_swings)) ? -1 : 0;
        const int parent_loose = jointed && ragdoll_marked(ragdoll, parent, PHYSICS_MARK_LOOSE);
        step->leads[at] = (!swings || parent_loose) ? -1 : 0;
        step->turns_parent[at] = based ? step->leads[at] : 0;
        step->given[at] = ragdoll_share(PHYSICS_ONE - stiff[jointed ? parent : at], share);
        // a strength is at most the stiffness, and the share that it holds is at most PHYSICS_ONE
        const embed_i32 held =
            (args->stiffness > 0) ? (embed_i32)(((embed_i64)strength[at] * PHYSICS_ONE) / args->stiffness) : 0;
        step->gravity_x[at] = (embed_i32)((args->pull_x - ragdoll_share(args->pull_x, held)) / squares);
        step->gravity_y[at] = (embed_i32)((args->pull_y - ragdoll_share(args->pull_y, held)) / squares);
        // the share of the gap that the spring leaves in one substep is the root of the share that it leaves in a step
        embed_i64 left = (embed_i64)PHYSICS_ONE - (embed_i64)drive;
        for (unsigned int part = PHYSICS_SUBSTEPS; part > 1u; part /= 2u)
        {
            // a share of 16.16 is at most 2 to the power 16, and its product with PHYSICS_ONE fits 33 bits
            left = (embed_i64)arith_root_whole((embed_u64)(left * PHYSICS_ONE));
        }
        const int rigid = left <= 0;
        const embed_i64 closed = (embed_i64)PHYSICS_ONE - left;
        // the spring a = closed / left of a share below PHYSICS_ONE is below 2 to the power 32, and its root below 2
        // to the power 24. Thus each sum and product fits 64 bits
        const embed_i64 spring = rigid ? 0 : ((closed * PHYSICS_ONE) / left);
        const embed_i64 frequency = (embed_i64)arith_root_whole((embed_u64)(spring * PHYSICS_ONE));
        const embed_i64 damper = (2 * frequency * (embed_i64)args->damping_ratio) / PHYSICS_ONE;
        const embed_i64 whole_share = PHYSICS_ONE + spring + damper;
        // each share is at most PHYSICS_ONE, which fits 32 bits. A rigid drive takes the whole gap
        step->spring[at] = rigid ? PHYSICS_ONE : (embed_i32)((spring * PHYSICS_ONE) / whole_share);
        step->damper[at] = rigid ? 0 : (embed_i32)((damper * PHYSICS_ONE) / whole_share);
        step->rooted[at] = jointed ? 0 : -1;
        step->radius[at] = (stiff[at] == 0) ? ragdoll->radius[at] : 0;
        step->grip_x[at] = grip;
        step->grip_y[at] = grip;
        step->rub_x[at] = rub;
        step->rub_y[at] = rub;
        step->back_x[at] = args->restitution;
        step->back_y[at] = args->restitution;
        const embed_i32 kept = PHYSICS_ONE - (swings ? ragdoll->drag[at] : 0);
        step->speed_x[at] =
            ragdoll_share((ragdoll->x[at] - ragdoll->x_previous[at]) / (embed_i32)PHYSICS_SUBSTEPS, kept);
        step->speed_y[at] =
            ragdoll_share((ragdoll->y[at] - ragdoll->y_previous[at]) / (embed_i32)PHYSICS_SUBSTEPS, kept);
        // a mirror turns each angle of a joint the other way, and the low limit comes from the high
        const embed_i32 low = args->mirrored ? -ragdoll->high[at] : ragdoll->low[at];
        const embed_i32 high = args->mirrored ? -ragdoll->low[at] : ragdoll->high[at];
        // a sine and a cosine in 2.30 are at most 2 to the power 30, and in 16.16 they fit 32 bits
        step->low_cosine[at] = (embed_i32)(physics_cosine(low) / (1LL << (PHYSICS_FINE_SHIFT - 16)));
        step->low_sine[at] = (embed_i32)(physics_sine(low) / (1LL << (PHYSICS_FINE_SHIFT - 16)));
        step->high_cosine[at] = (embed_i32)(physics_cosine(high) / (1LL << (PHYSICS_FINE_SHIFT - 16)));
        step->high_sine[at] = (embed_i32)(physics_sine(high) / (1LL << (PHYSICS_FINE_SHIFT - 16)));
        step->wide[at] = (((embed_i64)high - (embed_i64)low) > PHYSICS_PI) ? -1 : 0;
        step->limit[at] = (based && ragdoll_marked(ragdoll, at, PHYSICS_MARK_LIMITED)) ? -1 : 0;
    }
    step->static_friction = grip;
    step->dynamic_friction = rub;
    step->restitution = args->restitution;
    // twice the gravity of a substep, the least speed into a contact that comes back
    step->rebound_x = (embed_i32)((2 * (embed_i64)ragdoll_size(args->pull_x)) / squares);
    step->rebound_y = (embed_i32)((2 * (embed_i64)ragdoll_size(args->pull_y)) / squares);
}

// The point `at` moved in the substep `substep`, from 1. The move is its speed and its gravity. The drive of a root
// then pulls it toward its target at the end of the substep. It also damps its speed from the speed of the target
static void ragdoll_moved(PhysicsRagdoll *ragdoll, RagdollStep *step, unsigned int at, unsigned int substep)
{
    const embed_i32 reach_x = ragdoll_part(ragdoll->target_x_previous[at], ragdoll->target_x[at], substep);
    const embed_i32 reach_y = ragdoll_part(ragdoll->target_y_previous[at], ragdoll->target_y[at], substep);
    const embed_i32 shift_x =
        reach_x - ragdoll_part(ragdoll->target_x_previous[at], ragdoll->target_x[at], substep - 1u);
    const embed_i32 shift_y =
        reach_y - ragdoll_part(ragdoll->target_y_previous[at], ragdoll->target_y[at], substep - 1u);
    const embed_i32 place_x = ragdoll->target_x_previous[at] + reach_x;
    const embed_i32 place_y = ragdoll->target_y_previous[at] + reach_y;
    const embed_i32 before_x = step->speed_x[at] + step->gravity_x[at];
    const embed_i32 before_y = step->speed_y[at] + step->gravity_y[at];
    const embed_i32 spring = step->spring[at] & step->rooted[at];
    const embed_i32 damper = step->damper[at] & step->rooted[at];
    const embed_i32 moved_x = ragdoll->x[at] + before_x;
    const embed_i32 moved_y = ragdoll->y[at] + before_y;
    step->move_x[at] = shift_x;
    step->move_y[at] = shift_y;
    step->before_x[at] = before_x;
    step->before_y[at] = before_y;
    step->start_x[at] = ragdoll->x[at];
    step->start_y[at] = ragdoll->y[at];
    ragdoll->x[at] = moved_x - ragdoll_share(moved_x - place_x, spring) - ragdoll_share(before_x - shift_x, damper);
    ragdoll->y[at] = moved_y - ragdoll_share(moved_y - place_y, spring) - ragdoll_share(before_y - shift_y, damper);
}

// The move of a point for a turn of a joint by `angle` radians in 16.16. `part` is the weight of the point times its
// lever, and `divisor` the sum of the joint over RAGDOLL_LEVER_TURN. The three points of a joint share the divisor, and
// thus their moves keep the momentum
static embed_i32 ragdoll_swung(embed_i64 angle, embed_i64 part, embed_i64 divisor)
{
    // an angle inside 2 to the power 19 times a part inside 2 to the power 35 fits 54 bits, and the move fits 32
    return (embed_i32)((angle * part) / divisor);
}

// The angle in 16.16 from the angle whose cosine and sine are `from_cosine`, `from_sine` to that of `to_cosine`,
// `to_sine`. Each pair has a length of its own. The answer is the sine of the angle, and past a quarter turn it is 1 or
// -1. Thus each solve comes nearer, and a small angle is exact
static embed_i64 ragdoll_gap(embed_i64 from_cosine, embed_i64 from_sine, embed_i64 to_cosine, embed_i64 to_sine)
{
    const embed_i64 from =
        (embed_i64)arith_root_whole((embed_u64)((from_cosine * from_cosine) + (from_sine * from_sine)));
    const embed_i64 to = (embed_i64)arith_root_whole((embed_u64)((to_cosine * to_cosine) + (to_sine * to_sine)));
    const embed_i64 from_one = from + (embed_i64)(from == 0);
    const embed_i64 to_one = to + (embed_i64)(to == 0);
    // a part is at most its length, and the units in 16.16 have products inside 2 to the power 33
    const embed_i64 unit_from_x = (from_cosine * PHYSICS_ONE) / from_one;
    const embed_i64 unit_from_y = (from_sine * PHYSICS_ONE) / from_one;
    const embed_i64 unit_to_x = (to_cosine * PHYSICS_ONE) / to_one;
    const embed_i64 unit_to_y = (to_sine * PHYSICS_ONE) / to_one;
    const embed_i64 sine = ((unit_from_x * unit_to_y) - (unit_from_y * unit_to_x)) / PHYSICS_ONE;
    const embed_i64 cosine = (unit_from_x * unit_to_x) + (unit_from_y * unit_to_y);
    return (cosine >= 0) ? sine : ((sine < 0) ? -PHYSICS_ONE : PHYSICS_ONE);
}

// The turn in 16.16 of a bone with the lever `lever`, whose end moves by `end` and whose start moves by `start`
static embed_i64 ragdoll_went(RagdollLever lever, embed_i32 end_x, embed_i32 end_y, embed_i32 start_x,
                              embed_i32 start_y)
{
    const embed_i64 across = (embed_i64)end_x - (embed_i64)start_x;
    const embed_i64 down = (embed_i64)end_y - (embed_i64)start_y;
    // a lever inside 2 to the power 18 times a move inside 32 bits fits 51 bits
    return ((lever.x * across) + (lever.y * down)) / RAGDOLL_LEVER_TURN;
}

// The joint of the point `at` turned by `angle` radians in 16.16. `end` is the lever of its bone, and `start` the lever
// of its reference bone. The point, its parent and the base of the joint share the turn by their weights. In a
// limp body the sum of the moves times the masses is 0, and so is the sum of their moments. Thus a joint gives a limp
// body no speed and no spin.
//
// A strong body leads: the parent and the base take the part of their weight that the stiffness leaves. With the whole
// weight, each drive pushes back on the drive above it, and a body near the whole stiffness rings
static void ragdoll_jointed(PhysicsRagdoll *ragdoll, const RagdollStep *step, unsigned int at, embed_i64 angle,
                            RagdollLever end, RagdollLever start)
{
    const unsigned int parent = ragdoll->parent[at];
    const unsigned int base = ragdoll_base(ragdoll, at);
    const embed_i64 middle_x = -(end.x + start.x);
    const embed_i64 middle_y = -(end.y + start.y);
    const embed_i64 end_weight = step->weight[at];
    const embed_i64 middle_weight = step->led[parent] & step->turns_parent[at];
    const embed_i64 start_weight = step->led[base] & step->turns_base[at];
    // a lever is inside 2 to the power 18, the sum of two inside 19, and the sum of the squares by a weight inside 56
    const embed_i64 sum = (end_weight * ((end.x * end.x) + (end.y * end.y))) +
                          (middle_weight * ((middle_x * middle_x) + (middle_y * middle_y))) +
                          (start_weight * ((start.x * start.x) + (start.y * start.y)));
    const embed_i64 whole = sum / RAGDOLL_LEVER_TURN;
    const embed_i64 divisor = whole + (embed_i64)(whole == 0);
    ragdoll->x[at] += ragdoll_swung(angle, end_weight * end.x, divisor);
    ragdoll->y[at] += ragdoll_swung(angle, end_weight * end.y, divisor);
    ragdoll->x[parent] += ragdoll_swung(angle, middle_weight * middle_x, divisor);
    ragdoll->y[parent] += ragdoll_swung(angle, middle_weight * middle_y, divisor);
    ragdoll->x[base] += ragdoll_swung(angle, start_weight * start.x, divisor);
    ragdoll->y[base] += ragdoll_swung(angle, start_weight * start.y, divisor);
}

// The drive of the joint of the point `at`. The turn takes the reference bone in the pose onto the same bone in the
// ragdoll. A joint with no base has no reference bone, and its bone keeps the turn of the pose. The gap is the angle
// from the turned bone of the pose to the bone of the ragdoll. The drive takes its share of the gap. It also takes its
// share of the change of the angle in the substep, less the change of the pose
static void ragdoll_bent(PhysicsRagdoll *ragdoll, const RagdollStep *step, unsigned int at)
{
    const unsigned int parent = ragdoll->parent[at];
    const unsigned int base = ragdoll_base(ragdoll, at);
    const embed_i64 pose_x = ragdoll_coarse(ragdoll->target_x[parent] - ragdoll->target_x[base]);
    const embed_i64 pose_y = ragdoll_coarse(ragdoll->target_y[parent] - ragdoll->target_y[base]);
    const embed_i64 held_x = ragdoll_coarse(ragdoll->x[parent] - ragdoll->x[base]);
    const embed_i64 held_y = ragdoll_coarse(ragdoll->y[parent] - ragdoll->y[base]);
    const embed_i64 aim_x = ragdoll_coarse(ragdoll->target_x[at] - ragdoll->target_x[parent]);
    const embed_i64 aim_y = ragdoll_coarse(ragdoll->target_y[at] - ragdoll->target_y[parent]);
    const embed_i64 bone_x = ragdoll_coarse(ragdoll->x[at] - ragdoll->x[parent]);
    const embed_i64 bone_y = ragdoll_coarse(ragdoll->y[at] - ragdoll->y[parent]);
    // the angles of the two joints as a cosine and a sine by the lengths of their bones, each inside 2 to the power 31
    const int based = step->based[at] != 0;
    const embed_i64 pose_cosine = based ? ((pose_x * aim_x) + (pose_y * aim_y)) : aim_x;
    const embed_i64 pose_sine = based ? ((pose_x * aim_y) - (pose_y * aim_x)) : aim_y;
    const embed_i64 held_cosine = based ? ((held_x * bone_x) + (held_y * bone_y)) : bone_x;
    const embed_i64 held_sine = based ? ((held_x * bone_y) - (held_y * bone_x)) : bone_y;
    const embed_i64 gap = ragdoll_gap(pose_cosine, pose_sine, held_cosine, held_sine);
    const RagdollLever end = ragdoll_lever(bone_x, bone_y);
    const RagdollLever start = ragdoll_lever(held_x, held_y);
    const RagdollLever pose_end = ragdoll_lever(aim_x, aim_y);
    const RagdollLever pose_start = ragdoll_lever(pose_x, pose_y);
    const embed_i64 went =
        ragdoll_went(end, ragdoll->x[at] - step->start_x[at], ragdoll->y[at] - step->start_y[at],
                     ragdoll->x[parent] - step->start_x[parent], ragdoll->y[parent] - step->start_y[parent]) -
        ragdoll_went(start, ragdoll->x[parent] - step->start_x[parent], ragdoll->y[parent] - step->start_y[parent],
                     ragdoll->x[base] - step->start_x[base], ragdoll->y[base] - step->start_y[base]);
    const embed_i64 posed =
        ragdoll_went(pose_end, step->move_x[at], step->move_y[at], step->move_x[parent], step->move_y[parent]) -
        ragdoll_went(pose_start, step->move_x[parent], step->move_y[parent], step->move_x[base], step->move_y[base]);
    const embed_i64 change = went - posed;
    const embed_i64 most = PHYSICS_PI;
    const embed_i64 kept = (change > most) ? most : ((change < -most) ? -most : change);
    ragdoll_jointed(ragdoll, step, at, -(((gap * step->spring[at]) + (kept * step->damper[at])) / PHYSICS_ONE), end,
                    start);
}

// The limit of the joint of the point `at`. The bone is inside the limits where it lies after the low limit and
// before the high limit, as the cross products give it. A span past half a turn needs one of the two. A joint outside
// them turns back onto the nearer limit
static void ragdoll_limited(PhysicsRagdoll *ragdoll, const RagdollStep *step, unsigned int at)
{
    const unsigned int parent = ragdoll->parent[at];
    const unsigned int base = ragdoll_base(ragdoll, at);
    const embed_i64 reference_x = ragdoll_coarse(ragdoll->x[parent] - ragdoll->x[base]);
    const embed_i64 reference_y = ragdoll_coarse(ragdoll->y[parent] - ragdoll->y[base]);
    const embed_i64 bone_x = ragdoll_coarse(ragdoll->x[at] - ragdoll->x[parent]);
    const embed_i64 bone_y = ragdoll_coarse(ragdoll->y[at] - ragdoll->y[parent]);
    // each part is inside 2 to the power 15, and each product and sum fits 31 bits
    const embed_i64 along = (reference_x * bone_x) + (reference_y * bone_y);
    const embed_i64 across = (reference_x * bone_y) - (reference_y * bone_x);
    // a limit in 16.16 is at most 2 to the power 16, and each product with a part of 31 bits fits 48 bits
    const embed_i64 after_low = ((embed_i64)step->low_cosine[at] * across) - ((embed_i64)step->low_sine[at] * along);
    const embed_i64 before_high =
        (along * (embed_i64)step->high_sine[at]) - (across * (embed_i64)step->high_cosine[at]);
    const int narrow_inside = (after_low >= 0) && (before_high >= 0);
    const int wide_inside = (after_low >= 0) || (before_high >= 0);
    const int inside = (step->wide[at] != 0) ? wide_inside : narrow_inside;
    const embed_i64 near_low = ((embed_i64)step->low_cosine[at] * along) + ((embed_i64)step->low_sine[at] * across);
    const embed_i64 near_high = ((embed_i64)step->high_cosine[at] * along) + ((embed_i64)step->high_sine[at] * across);
    const int low = near_low >= near_high;
    const embed_i64 gap = ragdoll_gap(low ? step->low_cosine[at] : step->high_cosine[at],
                                      low ? step->low_sine[at] : step->high_sine[at], along, across);
    const int turns = (step->limit[at] != 0) && !inside;
    ragdoll_jointed(ragdoll, step, at, turns ? -gap : 0, ragdoll_lever(bone_x, bone_y),
                    ragdoll_lever(reference_x, reference_y));
}

// The link of the point `at` back to its length. The parent takes the share `given` of the change, and the point the
// rest. A strong body leads, and the parent takes the part of its share that the stiffness leaves. With the whole
// share, a link pulls the parent off the length of the link above it, and the limbs of a rigid body stretch. `after` is
// all ones after the contacts, else 0. Then an end that friction holds stays, and the other end takes the whole change
static void ragdoll_linked(PhysicsRagdoll *ragdoll, const RagdollStep *step, unsigned int at, embed_i32 after)
{
    const unsigned int parent = ragdoll->parent[at];
    const embed_i64 across = (embed_i64)ragdoll->x[at] - (embed_i64)ragdoll->x[parent];
    const embed_i64 down = (embed_i64)ragdoll->y[at] - (embed_i64)ragdoll->y[parent];
    // a link inside 16384 pixels has a square below 2 to the power 61
    const embed_i64 length = (embed_i64)arith_root_whole((embed_u64)((across * across) + (down * down)));
    const embed_i64 change = (length - (embed_i64)ragdoll->rest[at]) * (embed_i64)(length != 0);
    const embed_i64 divisor = length + (embed_i64)(length == 0);
    // a change of a link inside 16384 pixels fits 32 bits
    const embed_i32 whole_x = (embed_i32)((across * change) / divisor);
    const embed_i32 whole_y = (embed_i32)((down * change) / divisor);
    const embed_i32 point_held = step->held[at] & after;
    const embed_i32 parent_held = step->held[parent] & after;
    const embed_i32 one_given = (point_held != 0) ? PHYSICS_ONE : 0;
    const embed_i32 given = ((point_held != parent_held) ? one_given : step->given[at]) & step->leads[at];
    const embed_i32 parent_x = ragdoll_share(whole_x, given);
    const embed_i32 parent_y = ragdoll_share(whole_y, given);
    ragdoll->x[at] -= whole_x - parent_x;
    ragdoll->y[at] -= whole_y - parent_y;
    ragdoll->x[parent] += parent_x;
    ragdoll->y[parent] += parent_y;
}

// The mix of the friction `own` of a ragdoll with the friction `other` of a surface, the root of their product
static embed_i32 ragdoll_rubbed(embed_i32 own, embed_i32 other)
{
    // two shares of at most 2 to the power 16 have a product of 32 in 16.16 twice, whose root is a share again
    return (other < 0) ? own : (embed_i32)arith_root_whole((embed_u64)own * (embed_u64)other);
}

// The shares of the contacts of the point `at` in the substep. A contact with a tile that has a surface mixes them with
// those of the surface, and each other contact has those of the ragdoll. The move goes across first. Thus the tile of a
// contact across is beside the point in the row where its move starts. The tile of a contact down is over the point or
// under it where the move ends
static void ragdoll_surfaced(const PhysicsRagdoll *ragdoll, RagdollStep *step, unsigned int at,
                             const PhysicsTiles *tiles)
{
    const embed_i32 x = ragdoll->x[at];
    const embed_i32 y = ragdoll->y[at];
    const embed_i32 beside = x + step->side_x[at] + ((step->block_x[at] > 0) ? 1 : -1);
    const embed_i32 under = y + step->side_y[at] + ((step->block_y[at] > 0) ? 1 : -1);
    const PhysicsTileSurface *const across =
        (step->block_x[at] != 0) ? physics_tiles_surface(tiles, beside, step->start_y[at]) : EMBED_NULL;
    const PhysicsTileSurface *const down =
        (step->block_y[at] != 0) ? physics_tiles_surface(tiles, x, under) : EMBED_NULL;
    const PhysicsTileSurface none = {PHYSICS_NO_SHARE, PHYSICS_NO_SHARE, PHYSICS_NO_SHARE};
    const PhysicsTileSurface wall = (across != EMBED_NULL) ? *across : none;
    const PhysicsTileSurface ground = (down != EMBED_NULL) ? *down : none;
    step->grip_x[at] = ragdoll_rubbed(step->static_friction, wall.static_friction);
    step->grip_y[at] = ragdoll_rubbed(step->static_friction, ground.static_friction);
    step->rub_x[at] = ragdoll_rubbed(step->dynamic_friction, wall.dynamic_friction);
    step->rub_y[at] = ragdoll_rubbed(step->dynamic_friction, ground.dynamic_friction);
    step->back_x[at] = (wall.restitution > step->restitution) ? wall.restitution : step->restitution;
    step->back_y[at] = (ground.restitution > step->restitution) ? ground.restitution : step->restitution;
}

// The way that the box `box` goes along one axis against `tiles`, at most `reach`, as a size. A box that starts in a
// solid tile has no way
static embed_i32 ragdoll_room(const PhysicsTiles *tiles, PhysicsBox box, embed_i32 across, embed_i32 down)
{
    embed_i32 went[2] = {0, 0};
    (void)EMBED_CALL(physics_tiles.moved, PhysicsCfg, .tiles = tiles, .box = &box, .dx = across, .dy = down,
                     .went_out = went);
    const embed_i32 along = (across + down) > 0 ? (went[0] + went[1]) : -(went[0] + went[1]);
    const embed_i32 most = ragdoll_size(across + down);
    return (along < 0) ? 0 : ((along > most) ? most : along);
}

// The box of the point `at` at `x`, `y` against `tiles`, for a move of `across` and `down`. The box goes out from the
// point by the radius on each side, up to the first solid tile. Thus the body does not go into a tile, and a point that
// starts nearer than its radius does not jump. A box with no solid tile inside its reach is the point alone, as no
// contact can stop it
static PhysicsBox ragdoll_box(const RagdollStep *step, unsigned int at, const PhysicsTiles *tiles, embed_i32 x,
                              embed_i32 y, embed_i32 across, embed_i32 down)
{
    const embed_i32 radius = step->radius[at];
    PhysicsBox box = {.left = x, .top = y, .right = x + 1, .bottom = y + 1, .body = at};
    const embed_i32 reach_x = radius + ragdoll_size(across);
    const embed_i32 reach_y = radius + ragdoll_size(down);
    PhysicsBox whole = {
        .left = x - reach_x, .top = y - reach_y, .right = x + reach_x + 1, .bottom = y + reach_y + 1, .body = at};
    if ((radius == 0) ||
        (EMBED_CALL(physics_tiles.moved, PhysicsCfg, .tiles = tiles, .box = &whole, .dx = 0, .dy = 0) == 0u))
    {
        return box;
    }
    const embed_i32 up = ragdoll_room(tiles, box, 0, -radius);
    const embed_i32 under = ragdoll_room(tiles, box, 0, radius);
    box.top -= up;
    box.bottom += under;
    const embed_i32 left = ragdoll_room(tiles, box, -radius, 0);
    const embed_i32 right = ragdoll_room(tiles, box, radius, 0);
    box.left -= left;
    box.right += right;
    return box;
}

// The point `at` moved from its place at the start of the substep against the tiles. The part of each axis of the
// move that the tiles stop goes into `block`
static void ragdoll_tiled(PhysicsRagdoll *ragdoll, RagdollStep *step, unsigned int at, const PhysicsTiles *tiles)
{
    const embed_i32 across = ragdoll->x[at] - step->start_x[at];
    const embed_i32 down = ragdoll->y[at] - step->start_y[at];
    PhysicsBox box = ragdoll_box(step, at, tiles, step->start_x[at], step->start_y[at], across, down);
    const embed_i32 left = step->start_x[at] - box.left;
    const embed_i32 up = step->start_y[at] - box.top;
    const embed_i32 right = (box.right - 1) - step->start_x[at];
    const embed_i32 under = (box.bottom - 1) - step->start_y[at];
    (void)EMBED_CALL(physics_tiles.moved, PhysicsCfg, .tiles = tiles, .box = &box, .dx = across, .dy = down);
    step->block_x[at] = ragdoll->x[at] - (box.left + left);
    step->block_y[at] = ragdoll->y[at] - (box.top + up);
    step->side_x[at] = (step->block_x[at] > 0) ? right : -left;
    step->side_y[at] = (step->block_y[at] > 0) ? under : -up;
    ragdoll->x[at] = box.left + left;
    ragdoll->y[at] = box.top + up;
}

// The point `at` moved by the last links from its place after the contacts, against the tiles. Thus a link does not
// pull a point into a solid tile
static void ragdoll_relinked(PhysicsRagdoll *ragdoll, const RagdollStep *step, unsigned int at,
                             const PhysicsTiles *tiles)
{
    const embed_i32 across = ragdoll->x[at] - step->contact_x[at];
    const embed_i32 down = ragdoll->y[at] - step->contact_y[at];
    PhysicsBox box = ragdoll_box(step, at, tiles, step->contact_x[at], step->contact_y[at], across, down);
    const embed_i32 left = step->contact_x[at] - box.left;
    const embed_i32 up = step->contact_y[at] - box.top;
    (void)EMBED_CALL(physics_tiles.moved, PhysicsCfg, .tiles = tiles, .box = &box, .dx = across, .dy = down);
    ragdoll->x[at] = box.left + left;
    ragdoll->y[at] = box.top + up;
}

// The speed that a contact takes from a point: the depth `block` that it stops, and the part of the move `went` toward
// it
static embed_i32 ragdoll_pressed(embed_i32 block, embed_i32 went)
{
    const embed_i32 toward = (block > 0) ? went : -went;
    return (block != 0) ? (ragdoll_size(block) + ((toward > 0) ? toward : 0)) : 0;
}

// The point `at` kept above the floor `floor` by its radius, 0 for no floor, and its contacts. A point that starts
// nearer the floor than its radius goes no nearer. The depth below that place goes into `block`, and the whole speed
// that the contact takes goes into `press`. Static friction cancels a move along a contact up to its share of the press
static void ragdoll_floored(PhysicsRagdoll *ragdoll, RagdollStep *step, unsigned int at, embed_i32 floor)
{
    const embed_i32 room = (step->start_y[at] < floor) ? (floor - step->start_y[at]) : 0;
    const embed_i32 ground = floor - ((room < step->radius[at]) ? room : step->radius[at]);
    const int below = (floor != 0) && (ragdoll->y[at] > ground);
    const embed_i32 block_y = step->block_y[at] + (below ? (ragdoll->y[at] - ground) : 0);
    const embed_i32 block_x = step->block_x[at];
    step->block_y[at] = block_y;
    ragdoll->y[at] = below ? ground : ragdoll->y[at];
    step->press_x[at] = ragdoll_pressed(block_x, ragdoll->x[at] - step->start_x[at]);
    step->press_y[at] = ragdoll_pressed(block_y, ragdoll->y[at] - step->start_y[at]);
    const embed_i32 grip_y = ragdoll_share(step->press_y[at], step->grip_y[at]);
    const embed_i32 grip_x = ragdoll_share(step->press_x[at], step->grip_x[at]);
    const int held_x = (block_y != 0) && (ragdoll_size(ragdoll->x[at] - step->start_x[at]) <= grip_y);
    ragdoll->x[at] = held_x ? step->start_x[at] : ragdoll->x[at];
    const int held_y = (block_x != 0) && (ragdoll_size(ragdoll->y[at] - step->start_y[at]) <= grip_x);
    ragdoll->y[at] = held_y ? step->start_y[at] : ragdoll->y[at];
    step->held[at] = (held_x || held_y) ? -1 : 0;
}

// The speed `went` of a substep across a contact whose block is `block`, and `before` the speed before the solve. The
// contact lets the speed away from it stay, and takes the speed into it. A speed into it past `rebound` comes back by
// the share `restitution`
static embed_i32 ragdoll_rebounded(embed_i32 block, embed_i32 went, embed_i32 before, embed_i32 rebound,
                                   embed_i32 restitution)
{
    const embed_i32 way = (block > 0) ? 1 : -1;
    const embed_i32 into = before * way;
    const embed_i32 away = -(went * way);
    const embed_i32 back = (into > rebound) ? ragdoll_share(into, restitution) : 0;
    const embed_i32 left = (away > back) ? away : back;
    return (block != 0) ? -(left * way) : went;
}

// The speed of the point `at` after the solve of the substep. The move of the substep is the speed, and each contact
// changes it across itself. Dynamic friction takes its share of the press off the speed along a contact
static void ragdoll_sped(const PhysicsRagdoll *ragdoll, RagdollStep *step, unsigned int at)
{
    const embed_i32 speed_x = ragdoll_rebounded(step->block_x[at], ragdoll->x[at] - step->start_x[at],
                                                step->before_x[at], step->rebound_x, step->back_x[at]);
    const embed_i32 speed_y = ragdoll_rebounded(step->block_y[at], ragdoll->y[at] - step->start_y[at],
                                                step->before_y[at], step->rebound_y, step->back_y[at]);
    const embed_i32 rub_x = ragdoll_share(step->press_y[at], step->rub_y[at]);
    const embed_i32 rub_y = ragdoll_share(step->press_x[at], step->rub_x[at]);
    step->speed_x[at] = speed_x - ragdoll_clamped(speed_x, rub_x);
    step->speed_y[at] = speed_y - ragdoll_clamped(speed_y, rub_y);
}

// The kinds of a pass over the joints of the batches
#define RAGDOLL_BENT 0u
#define RAGDOLL_LIMITED 1u
#define RAGDOLL_LINKED 2u
#define RAGDOLL_RELINKED 3u

// One pass of the kind `kind` over the joints of `ragdoll` in the order of its batches, in lanes where `vector` is 1
static void ragdoll_pass(PhysicsRagdoll *ragdoll, const RagdollStep *step, unsigned int batches, int vector,
                         unsigned int kind)
{
    unsigned int first = 0u;
    for (unsigned int batch = 0u; batch < batches; batch += 1u)
    {
        const unsigned int end = ragdoll->batch_end[batch];
#if RAGDOLL_VECTOR
        if (vector && (kind == RAGDOLL_BENT))
        {
            physics_ragdoll_bent_lanes(ragdoll, step, first, end);
        }
        if (vector && (kind == RAGDOLL_LIMITED))
        {
            physics_ragdoll_limited_lanes(ragdoll, step, first, end);
        }
        if (vector && (kind == RAGDOLL_LINKED))
        {
            physics_ragdoll_linked_lanes(ragdoll, step, first, end, 0);
        }
        if (vector && (kind == RAGDOLL_RELINKED))
        {
            physics_ragdoll_linked_lanes(ragdoll, step, first, end, -1);
        }
#endif
        for (unsigned int joint = first; !vector && (joint < end); joint += 1u)
        {
            const unsigned int at = ragdoll->order[joint];
            if (kind == RAGDOLL_BENT)
            {
                ragdoll_bent(ragdoll, step, at);
            }
            if (kind == RAGDOLL_LIMITED)
            {
                ragdoll_limited(ragdoll, step, at);
            }
            if (kind == RAGDOLL_LINKED)
            {
                ragdoll_linked(ragdoll, step, at, 0);
            }
            if (kind == RAGDOLL_RELINKED)
            {
                ragdoll_linked(ragdoll, step, at, -1);
            }
        }
        first = end;
    }
}

// Each pinned point of `ragdoll` put at its place on its bone. The targets give the place along the bone and across it,
// as shares of the length of the bone. A bone with no length in the pose keeps the way of the pose
static void ragdoll_pinned(PhysicsRagdoll *ragdoll, unsigned int count)
{
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        const unsigned int root = ragdoll->parent[at];
        const unsigned int tip = ragdoll->pin_tip[at];
        if (!ragdoll_marked(ragdoll, at, PHYSICS_MARK_PINNED) || (root >= count) || (tip >= count))
        {
            continue;
        }
        // a part of a ragdoll stays inside 2 to the power 23, and a 256th of it inside 15 bits
        const embed_i64 way_x = ((embed_i64)ragdoll->target_x[tip] - ragdoll->target_x[root]) / 256;
        const embed_i64 way_y = ((embed_i64)ragdoll->target_y[tip] - ragdoll->target_y[root]) / 256;
        const embed_i64 off_x = ((embed_i64)ragdoll->target_x[at] - ragdoll->target_x[root]) / 256;
        const embed_i64 off_y = ((embed_i64)ragdoll->target_y[at] - ragdoll->target_y[root]) / 256;
        const embed_i64 square = (way_x * way_x) + (way_y * way_y);
        const embed_i64 along = (square != 0) ? ((((off_x * way_x) + (off_y * way_y)) * PHYSICS_ONE) / square) : 0;
        const embed_i64 across = (square != 0) ? ((((off_y * way_x) - (off_x * way_y)) * PHYSICS_ONE) / square) : 0;
        const embed_i64 bone_x = (embed_i64)ragdoll->x[tip] - ragdoll->x[root];
        const embed_i64 bone_y = (embed_i64)ragdoll->y[tip] - ragdoll->y[root];
        const embed_i64 placed_x = ((bone_x * along) - (bone_y * across)) / PHYSICS_ONE;
        const embed_i64 placed_y = ((bone_y * along) + (bone_x * across)) / PHYSICS_ONE;
        // the place lies on a bone of the ragdoll, whose places have 32 bits
        ragdoll->x[at] = (embed_i32)(ragdoll->x[root] + ((square != 0) ? placed_x : (off_x * 256)));
        ragdoll->y[at] = (embed_i32)(ragdoll->y[root] + ((square != 0) ? placed_y : (off_y * 256)));
    }
}

// One substep `substep`, from 1, of the ragdoll of `args` with `count` points and `batches` batches
static void ragdoll_substep(const PhysicsCfg *args, RagdollStep *step, unsigned int count, unsigned int batches,
                            int vector, unsigned int substep)
{
    PhysicsRagdoll *const ragdoll = args->ragdoll;
    unsigned int at = 0u;
#if RAGDOLL_VECTOR
    for (; vector && ((at + PHYSICS_LANES) <= count); at += PHYSICS_LANES)
    {
        physics_ragdoll_moved_lanes(ragdoll, step, at, substep);
    }
#endif
    for (; at < count; at += 1u)
    {
        ragdoll_moved(ragdoll, step, at, substep);
    }
    ragdoll_pinned(ragdoll, count);
    ragdoll_pass(ragdoll, step, batches, vector, RAGDOLL_BENT);
    ragdoll_pinned(ragdoll, count);
    ragdoll_pass(ragdoll, step, batches, vector, RAGDOLL_LIMITED);
    ragdoll_pass(ragdoll, step, batches, vector, RAGDOLL_LINKED);
    for (unsigned int point = 0u; point < count; point += 1u)
    {
        step->block_x[point] = 0;
        step->block_y[point] = 0;
        if (args->tiles != EMBED_NULL)
        {
            ragdoll_tiled(ragdoll, step, point, args->tiles);
        }
        if ((args->tiles != EMBED_NULL) && (args->tiles->surfaces_count != 0u))
        {
            ragdoll_surfaced(ragdoll, step, point, args->tiles);
        }
    }
    at = 0u;
#if RAGDOLL_VECTOR
    for (; vector && ((at + PHYSICS_LANES) <= count); at += PHYSICS_LANES)
    {
        physics_ragdoll_floored_lanes(ragdoll, step, at, args->floor);
    }
#endif
    for (; at < count; at += 1u)
    {
        ragdoll_floored(ragdoll, step, at, args->floor);
    }
    const embed_word bytes = (embed_word)count * EMBED_SIZEOF(embed_i32);
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = step->contact_x, .src = ragdoll->x, .bytes = bytes);
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = step->contact_y, .src = ragdoll->y, .bytes = bytes);
    ragdoll_pass(ragdoll, step, batches, vector, RAGDOLL_RELINKED);
    for (unsigned int point = 0u; (args->tiles != EMBED_NULL) && (point < count); point += 1u)
    {
        ragdoll_relinked(ragdoll, step, point, args->tiles);
    }
    ragdoll_pinned(ragdoll, count);
    at = 0u;
#if RAGDOLL_VECTOR
    for (; vector && ((at + PHYSICS_LANES) <= count); at += PHYSICS_LANES)
    {
        physics_ragdoll_sped_lanes(ragdoll, step, at);
    }
#endif
    for (; at < count; at += 1u)
    {
        ragdoll_sped(ragdoll, step, at);
    }
}

// One step of the ragdoll of `args`, in lanes where `lanes` is 1 and the target has vectors, else one joint and one
// point at a time. The place one step before is the place less the speed of the last substep for each substep
static void ragdoll_step(const PhysicsCfg *args, int lanes)
{
    PhysicsRagdoll *const ragdoll = args->ragdoll;
    const unsigned int count = (ragdoll->count < PHYSICS_POINTS) ? ragdoll->count : PHYSICS_POINTS;
    const unsigned int batches = (ragdoll->batches < PHYSICS_POINTS) ? ragdoll->batches : PHYSICS_POINTS;
    const int vector = RAGDOLL_VECTOR && lanes;
    // a step fills each table before it reads it
    embed_i32 room[RAGDOLL_STEP_TABLES * PHYSICS_POINTS];
    RagdollStep step = {0};
    ragdoll_step_laid(&step, room, count);
    ragdoll_tabled(ragdoll, count, &step, args);
    for (unsigned int substep = 1u; substep <= PHYSICS_SUBSTEPS; substep += 1u)
    {
        ragdoll_substep(args, &step, count, batches, vector, substep);
    }
    for (unsigned int point = 0u; point < count; point += 1u)
    {
        ragdoll->x_previous[point] = ragdoll->x[point] - (step.speed_x[point] * (embed_i32)PHYSICS_SUBSTEPS);
        ragdoll->y_previous[point] = ragdoll->y[point] - (step.speed_y[point] * (embed_i32)PHYSICS_SUBSTEPS);
    }
}

void physics_ragdoll_stepped(const PhysicsCfg *args)
{
    ragdoll_step(args, 1);
}

void physics_ragdoll_stepped_scalar(const PhysicsCfg *args)
{
    ragdoll_step(args, 0);
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// physics_ragdoll_lanes.c: the ragdoll step in vectors of PHYSICS_LANES lanes. A move and a floor take PHYSICS_LANES
// points that follow each other. A batch of joints reads the places of its points into lanes, solves each lane, and
// writes the places back. The joints of a batch do not meet. Thus no lane reads a place that another lane writes.
#include "physics_ragdoll_lanes.h"

#if RAGDOLL_VECTOR
// each lane of `value` as 1/64 of a pixel, kept inside 512 pixels, as ragdoll_coarse gives it
static RagdollWides lanes_coarse(RagdollWords value)
{
    const RagdollWides coarse = __builtin_convertvector(value / 1024, RagdollWides);
    return __builtin_elementwise_max(__builtin_elementwise_min(coarse, lanes_splat(RAGDOLL_COARSE_MOST)),
                                     lanes_splat(-RAGDOLL_COARSE_MOST));
}

// The points of the joints in `order` from `first` to `end` into `points`, their parents into `parents`, and their
// bases into `bases`. A lane past the end takes the first joint, and the batch does not write it back
static void lanes_points(const PhysicsRagdoll *ragdoll, unsigned int first, unsigned int end, unsigned char *points,
                         unsigned char *parents, unsigned char *bases)
{
    for (unsigned int lane = 0u; lane < PHYSICS_LANES; lane += 1u)
    {
        const unsigned int joint = ((first + lane) < end) ? (first + lane) : first;
        points[lane] = ragdoll->order[joint];
        parents[lane] = ragdoll->parent[points[lane]];
        // a base is below PHYSICS_POINTS, which fits a byte
        bases[lane] = (unsigned char)ragdoll_base(ragdoll, points[lane]);
    }
}

// The places `x` and `y` of the joints of the lanes before `count` put back in the table of `ragdoll` at `points`.
// Each lane writes its own point, and that write is the step of the scatter itself
static void lanes_scattered(PhysicsRagdoll *ragdoll, const unsigned char *points, unsigned int count, RagdollWords x,
                            RagdollWords y)
{
    for (unsigned int lane = 0u; lane < count; lane += 1u)
    {
        ragdoll->x[points[lane]] = x[lane];
        ragdoll->y[points[lane]] = y[lane];
    }
}

// The move of each lane of a target from `before` to `after` up to the end of the substep `substep`, as ragdoll_part
// gives it
static RagdollWords lanes_part(RagdollWords before, RagdollWords after, unsigned int substep)
{
    const RagdollWides gap = lanes_wide(after) - lanes_wide(before);
    return __builtin_convertvector((gap * (embed_i64)substep) / (embed_i64)PHYSICS_SUBSTEPS, RagdollWords);
}

// The levers of the bones of the lanes, as ragdoll_lever gives them
typedef struct
{
    RagdollWides x;
    RagdollWides y;
} LanesLever;

// the lever of the bone `x`, `y` of each lane, as ragdoll_lever gives it
static LanesLever lanes_lever(RagdollWides x, RagdollWides y)
{
    const RagdollWides divisor = __builtin_elementwise_max((x * x) + (y * y), lanes_splat(RAGDOLL_LEVER_LEAST));
    return (LanesLever){(-y * (embed_i64)RAGDOLL_LEVER_ONE) / divisor, (x * (embed_i64)RAGDOLL_LEVER_ONE) / divisor};
}

// `value` over its length `length` in 16.16 in each lane, where a length of 0 divides by 1
static RagdollWides lanes_unit(RagdollWides value, RagdollWides length)
{
    // a compare gives all ones in a lane where it holds, which is -1
    return (value * (embed_i64)PHYSICS_ONE) / (length - (RagdollWides)(length == 0));
}

// the angle in each lane from the cosine and the sine `from` to those of `to`, as ragdoll_gap gives it
static RagdollWides lanes_gap(RagdollWides from_cosine, RagdollWides from_sine, RagdollWides to_cosine,
                              RagdollWides to_sine)
{
    const RagdollWides from = lanes_length((from_cosine * from_cosine) + (from_sine * from_sine));
    const RagdollWides to = lanes_length((to_cosine * to_cosine) + (to_sine * to_sine));
    const RagdollWides unit_from_x = lanes_unit(from_cosine, from);
    const RagdollWides unit_from_y = lanes_unit(from_sine, from);
    const RagdollWides unit_to_x = lanes_unit(to_cosine, to);
    const RagdollWides unit_to_y = lanes_unit(to_sine, to);
    const RagdollWides sine = ((unit_from_x * unit_to_y) - (unit_from_y * unit_to_x)) / (embed_i64)PHYSICS_ONE;
    const RagdollWides cosine = (unit_from_x * unit_to_x) + (unit_from_y * unit_to_y);
    const RagdollWides past =
        lanes_select((RagdollWides)(sine < 0), lanes_splat(-PHYSICS_ONE), lanes_splat(PHYSICS_ONE));
    return lanes_select((RagdollWides)(cosine >= 0), sine, past);
}

// the turn of the bone of each lane with the lever `lever`, as ragdoll_went gives it
static RagdollWides lanes_went(LanesLever lever, RagdollWords end_x, RagdollWords end_y, RagdollWords start_x,
                               RagdollWords start_y)
{
    const RagdollWides across = lanes_wide(end_x) - lanes_wide(start_x);
    const RagdollWides down = lanes_wide(end_y) - lanes_wide(start_y);
    return ((lever.x * across) + (lever.y * down)) / (embed_i64)RAGDOLL_LEVER_TURN;
}

// the move of a point of each lane, as ragdoll_swung gives it
static RagdollWords lanes_swung(RagdollWides angle, RagdollWides part, RagdollWides divisor)
{
    return __builtin_convertvector((angle * part) / divisor, RagdollWords);
}

// The places of the joints of the lanes: each point, its parent and its base, with the numbers of the three
typedef struct
{
    unsigned char points[PHYSICS_LANES];
    unsigned char parents[PHYSICS_LANES];
    unsigned char bases[PHYSICS_LANES];
    RagdollWords x;
    RagdollWords y;
    RagdollWords parent_x;
    RagdollWords parent_y;
    RagdollWords base_x;
    RagdollWords base_y;
} LanesJoints;

// the joints of `ragdoll` in `order` from `first` to `end` into `joints`
static void lanes_joints(const PhysicsRagdoll *ragdoll, unsigned int first, unsigned int end, LanesJoints *joints)
{
    lanes_points(ragdoll, first, end, joints->points, joints->parents, joints->bases);
    joints->x = lanes_gathered(ragdoll->x, joints->points);
    joints->y = lanes_gathered(ragdoll->y, joints->points);
    joints->parent_x = lanes_gathered(ragdoll->x, joints->parents);
    joints->parent_y = lanes_gathered(ragdoll->y, joints->parents);
    joints->base_x = lanes_gathered(ragdoll->x, joints->bases);
    joints->base_y = lanes_gathered(ragdoll->y, joints->bases);
}

// The first `count` joints of `joints` turned by `angle`, as ragdoll_jointed turns one. A joint with no base has its
// parent as its base, and neither moves. Thus the write of the base before the parent keeps the place
static void lanes_jointed(PhysicsRagdoll *ragdoll, const RagdollStep *step, const LanesJoints *joints,
                          unsigned int count, RagdollWides angle, LanesLever end, LanesLever start)
{
    const RagdollWides middle_x = -(end.x + start.x);
    const RagdollWides middle_y = -(end.y + start.y);
    const RagdollWords turns_parent = lanes_gathered(step->turns_parent, joints->points);
    const RagdollWords turns_base = lanes_gathered(step->turns_base, joints->points);
    const RagdollWides end_weight = lanes_wide(lanes_gathered(step->weight, joints->points));
    const RagdollWides middle_weight = lanes_wide(lanes_gathered(step->led, joints->parents) & turns_parent);
    const RagdollWides start_weight = lanes_wide(lanes_gathered(step->led, joints->bases) & turns_base);
    // a lever is inside 2 to the power 18, the sum of two inside 19, and the sum of the squares by a weight inside 56
    const RagdollWides sum = (end_weight * ((end.x * end.x) + (end.y * end.y))) +
                             (middle_weight * ((middle_x * middle_x) + (middle_y * middle_y))) +
                             (start_weight * ((start.x * start.x) + (start.y * start.y)));
    // a compare gives all ones in a lane where it holds, which is -1
    const RagdollWides whole = sum / (embed_i64)RAGDOLL_LEVER_TURN;
    const RagdollWides divisor = whole - (RagdollWides)(whole == 0);
    lanes_scattered(ragdoll, joints->bases, count, joints->base_x + lanes_swung(angle, start_weight * start.x, divisor),
                    joints->base_y + lanes_swung(angle, start_weight * start.y, divisor));
    lanes_scattered(ragdoll, joints->parents, count,
                    joints->parent_x + lanes_swung(angle, middle_weight * middle_x, divisor),
                    joints->parent_y + lanes_swung(angle, middle_weight * middle_y, divisor));
    lanes_scattered(ragdoll, joints->points, count, joints->x + lanes_swung(angle, end_weight * end.x, divisor),
                    joints->y + lanes_swung(angle, end_weight * end.y, divisor));
}

void physics_ragdoll_bent_lanes(PhysicsRagdoll *ragdoll, const RagdollStep *step, unsigned int first, unsigned int end)
{
    LanesJoints joints;
    lanes_joints(ragdoll, first, end, &joints);
    const RagdollWords target_parent_x = lanes_gathered(ragdoll->target_x, joints.parents);
    const RagdollWords target_parent_y = lanes_gathered(ragdoll->target_y, joints.parents);
    const RagdollWides pose_x = lanes_coarse(target_parent_x - lanes_gathered(ragdoll->target_x, joints.bases));
    const RagdollWides pose_y = lanes_coarse(target_parent_y - lanes_gathered(ragdoll->target_y, joints.bases));
    const RagdollWides held_x = lanes_coarse(joints.parent_x - joints.base_x);
    const RagdollWides held_y = lanes_coarse(joints.parent_y - joints.base_y);
    const RagdollWides aim_x = lanes_coarse(lanes_gathered(ragdoll->target_x, joints.points) - target_parent_x);
    const RagdollWides aim_y = lanes_coarse(lanes_gathered(ragdoll->target_y, joints.points) - target_parent_y);
    const RagdollWides bone_x = lanes_coarse(joints.x - joints.parent_x);
    const RagdollWides bone_y = lanes_coarse(joints.y - joints.parent_y);
    // the angles of the two joints as a cosine and a sine by the lengths of their bones, each inside 2 to the power 31
    const RagdollWides based = lanes_wide(lanes_gathered(step->based, joints.points));
    const RagdollWides gap = lanes_gap(lanes_select(based, (pose_x * aim_x) + (pose_y * aim_y), aim_x),
                                       lanes_select(based, (pose_x * aim_y) - (pose_y * aim_x), aim_y),
                                       lanes_select(based, (held_x * bone_x) + (held_y * bone_y), bone_x),
                                       lanes_select(based, (held_x * bone_y) - (held_y * bone_x), bone_y));
    const LanesLever lever_end = lanes_lever(bone_x, bone_y);
    const LanesLever lever_start = lanes_lever(held_x, held_y);
    const RagdollWords went_x = joints.x - lanes_gathered(step->start_x, joints.points);
    const RagdollWords went_y = joints.y - lanes_gathered(step->start_y, joints.points);
    const RagdollWords parent_went_x = joints.parent_x - lanes_gathered(step->start_x, joints.parents);
    const RagdollWords parent_went_y = joints.parent_y - lanes_gathered(step->start_y, joints.parents);
    const RagdollWords base_went_x = joints.base_x - lanes_gathered(step->start_x, joints.bases);
    const RagdollWords base_went_y = joints.base_y - lanes_gathered(step->start_y, joints.bases);
    const RagdollWides went = lanes_went(lever_end, went_x, went_y, parent_went_x, parent_went_y) -
                              lanes_went(lever_start, parent_went_x, parent_went_y, base_went_x, base_went_y);
    const RagdollWords parent_move_x = lanes_gathered(step->move_x, joints.parents);
    const RagdollWords parent_move_y = lanes_gathered(step->move_y, joints.parents);
    const RagdollWides posed =
        lanes_went(lanes_lever(aim_x, aim_y), lanes_gathered(step->move_x, joints.points),
                   lanes_gathered(step->move_y, joints.points), parent_move_x, parent_move_y) -
        lanes_went(lanes_lever(pose_x, pose_y), parent_move_x, parent_move_y,
                   lanes_gathered(step->move_x, joints.bases), lanes_gathered(step->move_y, joints.bases));
    const RagdollWides change = __builtin_elementwise_max(
        __builtin_elementwise_min(went - posed, lanes_splat(PHYSICS_PI)), lanes_splat(-(embed_i64)PHYSICS_PI));
    const RagdollWides spring = lanes_wide(lanes_gathered(step->spring, joints.points));
    const RagdollWides damper = lanes_wide(lanes_gathered(step->damper, joints.points));
    const RagdollWides angle = -(((gap * spring) + (change * damper)) / (embed_i64)PHYSICS_ONE);
    lanes_jointed(ragdoll, step, &joints, end - first, angle, lever_end, lever_start);
}

void physics_ragdoll_limited_lanes(PhysicsRagdoll *ragdoll, const RagdollStep *step, unsigned int first,
                                   unsigned int end)
{
    LanesJoints joints;
    lanes_joints(ragdoll, first, end, &joints);
    const RagdollWides reference_x = lanes_coarse(joints.parent_x - joints.base_x);
    const RagdollWides reference_y = lanes_coarse(joints.parent_y - joints.base_y);
    const RagdollWides bone_x = lanes_coarse(joints.x - joints.parent_x);
    const RagdollWides bone_y = lanes_coarse(joints.y - joints.parent_y);
    // each part is inside 2 to the power 15, and each product and sum fits 31 bits
    const RagdollWides along = (reference_x * bone_x) + (reference_y * bone_y);
    const RagdollWides across = (reference_x * bone_y) - (reference_y * bone_x);
    const RagdollWides low_cosine = lanes_wide(lanes_gathered(step->low_cosine, joints.points));
    const RagdollWides low_sine = lanes_wide(lanes_gathered(step->low_sine, joints.points));
    const RagdollWides high_cosine = lanes_wide(lanes_gathered(step->high_cosine, joints.points));
    const RagdollWides high_sine = lanes_wide(lanes_gathered(step->high_sine, joints.points));
    // a limit in 16.16 is at most 2 to the power 16, and each product with a part of 31 bits fits 48 bits
    const RagdollWides after_low = (low_cosine * across) - (low_sine * along);
    const RagdollWides before_high = (along * high_sine) - (across * high_cosine);
    // a compare gives all ones in a lane where it holds
    const RagdollWides narrow_inside = (RagdollWides)(after_low >= 0) & (RagdollWides)(before_high >= 0);
    const RagdollWides wide_inside = (RagdollWides)(after_low >= 0) | (RagdollWides)(before_high >= 0);
    const RagdollWides wide = lanes_wide(lanes_gathered(step->wide, joints.points));
    const RagdollWides inside = lanes_select(wide, wide_inside, narrow_inside);
    const RagdollWides near_low = (low_cosine * along) + (low_sine * across);
    const RagdollWides near_high = (high_cosine * along) + (high_sine * across);
    const RagdollWides low = (RagdollWides)(near_low >= near_high);
    const RagdollWides gap =
        lanes_gap(lanes_select(low, low_cosine, high_cosine), lanes_select(low, low_sine, high_sine), along, across);
    const RagdollWides turns = lanes_wide(lanes_gathered(step->limit, joints.points)) & ~inside;
    lanes_jointed(ragdoll, step, &joints, end - first, -gap & turns, lanes_lever(bone_x, bone_y),
                  lanes_lever(reference_x, reference_y));
}

void physics_ragdoll_linked_lanes(PhysicsRagdoll *ragdoll, const RagdollStep *step, unsigned int first,
                                  unsigned int end, embed_i32 after)
{
    unsigned char points[PHYSICS_LANES];
    unsigned char parents[PHYSICS_LANES];
    unsigned char bases[PHYSICS_LANES];
    lanes_points(ragdoll, first, end, points, parents, bases);
    const RagdollWords x = lanes_gathered(ragdoll->x, points);
    const RagdollWords y = lanes_gathered(ragdoll->y, points);
    const RagdollWords parent_x = lanes_gathered(ragdoll->x, parents);
    const RagdollWords parent_y = lanes_gathered(ragdoll->y, parents);
    const RagdollWides across = lanes_wide(x) - lanes_wide(parent_x);
    const RagdollWides down = lanes_wide(y) - lanes_wide(parent_y);
    // a link inside 16384 pixels has a square below 2 to the power 61, which holds without a sign
    const RagdollWides length = lanes_length((across * across) + (down * down));
    // a compare gives all ones in a lane where it holds, and the mask with 1 is then 1
    const RagdollWides some = (RagdollWides)(length != 0) & (embed_i64)1;
    const RagdollWides change = (length - lanes_wide(lanes_gathered(ragdoll->rest, points))) * some;
    const RagdollWides divisor = length + ((embed_i64)1 - some);
    // a change of a link inside 16384 pixels fits 32 bits
    const RagdollWords whole_x = __builtin_convertvector((across * change) / divisor, RagdollWords);
    const RagdollWords whole_y = __builtin_convertvector((down * change) / divisor, RagdollWords);
    const RagdollWords point_held = lanes_gathered(step->held, points) & after;
    const RagdollWords parent_held = lanes_gathered(step->held, parents) & after;
    const RagdollWords given = lanes_pick(point_held != parent_held, point_held & (embed_i32)PHYSICS_ONE,
                                          lanes_gathered(step->given, points)) &
                               lanes_gathered(step->leads, points);
    const RagdollWords moved_x = lanes_share(whole_x, given);
    const RagdollWords moved_y = lanes_share(whole_y, given);
    const unsigned int count = end - first;
    lanes_scattered(ragdoll, points, count, x - (whole_x - moved_x), y - (whole_y - moved_y));
    lanes_scattered(ragdoll, parents, count, parent_x + moved_x, parent_y + moved_y);
}

void physics_ragdoll_moved_lanes(PhysicsRagdoll *ragdoll, RagdollStep *step, unsigned int at, unsigned int substep)
{
    const RagdollWords before_target_x = lanes_loaded(ragdoll->target_x_previous, at);
    const RagdollWords before_target_y = lanes_loaded(ragdoll->target_y_previous, at);
    const RagdollWords target_x = lanes_loaded(ragdoll->target_x, at);
    const RagdollWords target_y = lanes_loaded(ragdoll->target_y, at);
    const RagdollWords reach_x = lanes_part(before_target_x, target_x, substep);
    const RagdollWords reach_y = lanes_part(before_target_y, target_y, substep);
    const RagdollWords shift_x = reach_x - lanes_part(before_target_x, target_x, substep - 1u);
    const RagdollWords shift_y = reach_y - lanes_part(before_target_y, target_y, substep - 1u);
    const RagdollWords place_x = before_target_x + reach_x;
    const RagdollWords place_y = before_target_y + reach_y;
    const RagdollWords before_x = lanes_loaded(step->speed_x, at) + lanes_loaded(step->gravity_x, at);
    const RagdollWords before_y = lanes_loaded(step->speed_y, at) + lanes_loaded(step->gravity_y, at);
    const RagdollWords rooted = lanes_loaded(step->rooted, at);
    const RagdollWords spring = lanes_loaded(step->spring, at) & rooted;
    const RagdollWords damper = lanes_loaded(step->damper, at) & rooted;
    const RagdollWords x = lanes_loaded(ragdoll->x, at);
    const RagdollWords y = lanes_loaded(ragdoll->y, at);
    const RagdollWords moved_x = x + before_x;
    const RagdollWords moved_y = y + before_y;
    lanes_stored(step->move_x, at, shift_x);
    lanes_stored(step->move_y, at, shift_y);
    lanes_stored(step->before_x, at, before_x);
    lanes_stored(step->before_y, at, before_y);
    lanes_stored(step->start_x, at, x);
    lanes_stored(step->start_y, at, y);
    lanes_stored(ragdoll->x, at,
                 moved_x - lanes_share(moved_x - place_x, spring) - lanes_share(before_x - shift_x, damper));
    lanes_stored(ragdoll->y, at,
                 moved_y - lanes_share(moved_y - place_y, spring) - lanes_share(before_y - shift_y, damper));
}

// the speed that the contact of each lane takes, as ragdoll_pressed gives it
static RagdollWords lanes_pressed(RagdollWords block, RagdollWords went)
{
    const RagdollWords toward = lanes_pick(block > 0, went, -went);
    return (lanes_size(block) + (toward & (toward > 0))) & (block != 0);
}

void physics_ragdoll_floored_lanes(PhysicsRagdoll *ragdoll, RagdollStep *step, unsigned int at, embed_i32 floor)
{
    const RagdollWords start_x = lanes_loaded(step->start_x, at);
    const RagdollWords start_y = lanes_loaded(step->start_y, at);
    const RagdollWords block_x = lanes_loaded(step->block_x, at);
    const RagdollWords y_moved = lanes_loaded(ragdoll->y, at);
    const embed_i32 some = (floor != 0) ? -1 : 0;
    // a compare gives all ones in a lane where it holds
    const RagdollWords room = (floor - start_y) & (start_y < floor);
    const RagdollWords ground = floor - __builtin_elementwise_min(room, lanes_loaded(step->radius, at));
    const RagdollWords below = (y_moved > ground) & some;
    const RagdollWords block_y = lanes_loaded(step->block_y, at) + ((y_moved - ground) & below);
    const RagdollWords y_floored = lanes_pick(below, ground, y_moved);
    const RagdollWords x_moved = lanes_loaded(ragdoll->x, at);
    const RagdollWords press_x = lanes_pressed(block_x, x_moved - start_x);
    const RagdollWords press_y = lanes_pressed(block_y, y_floored - start_y);
    const RagdollWords grip_y = lanes_share(press_y, lanes_loaded(step->grip_y, at));
    const RagdollWords grip_x = lanes_share(press_x, lanes_loaded(step->grip_x, at));
    const RagdollWords held_x = (block_y != 0) & (lanes_size(x_moved - start_x) <= grip_y);
    const RagdollWords held_y = (block_x != 0) & (lanes_size(y_floored - start_y) <= grip_x);
    lanes_stored(step->block_y, at, block_y);
    lanes_stored(step->press_x, at, press_x);
    lanes_stored(step->press_y, at, press_y);
    lanes_stored(step->held, at, held_x | held_y);
    lanes_stored(ragdoll->x, at, lanes_pick(held_x, start_x, x_moved));
    lanes_stored(ragdoll->y, at, lanes_pick(held_y, start_y, y_floored));
}

// the speed of each lane across its contact, as ragdoll_rebounded gives it
static RagdollWords lanes_rebounded(RagdollWords block, RagdollWords went, RagdollWords before, embed_i32 rebound,
                                    RagdollWords restitution)
{
    const RagdollWords down = block > 0;
    const RagdollWords into = lanes_pick(down, before, -before);
    const RagdollWords away = lanes_pick(down, -went, went);
    const RagdollWords back = lanes_share(into, restitution) & (into > rebound);
    const RagdollWords left = __builtin_elementwise_max(away, back);
    return lanes_pick(block != 0, lanes_pick(down, -left, left), went);
}

void physics_ragdoll_sped_lanes(const PhysicsRagdoll *ragdoll, RagdollStep *step, unsigned int at)
{
    const RagdollWords speed_x =
        lanes_rebounded(lanes_loaded(step->block_x, at), lanes_loaded(ragdoll->x, at) - lanes_loaded(step->start_x, at),
                        lanes_loaded(step->before_x, at), step->rebound_x, lanes_loaded(step->back_x, at));
    const RagdollWords speed_y =
        lanes_rebounded(lanes_loaded(step->block_y, at), lanes_loaded(ragdoll->y, at) - lanes_loaded(step->start_y, at),
                        lanes_loaded(step->before_y, at), step->rebound_y, lanes_loaded(step->back_y, at));
    const RagdollWords rub_x = lanes_share(lanes_loaded(step->press_y, at), lanes_loaded(step->rub_y, at));
    const RagdollWords rub_y = lanes_share(lanes_loaded(step->press_x, at), lanes_loaded(step->rub_x, at));
    lanes_stored(step->speed_x, at, speed_x - lanes_clamped(speed_x, rub_x));
    lanes_stored(step->speed_y, at, speed_y - lanes_clamped(speed_y, rub_y));
}
#endif

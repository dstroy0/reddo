// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// armature_convert_motion.c: the bones of DragonBones whose local pose in Spine is another one.
//
// A bone that takes no scale from its parent turns with the turn of the parent alone in DragonBones. In Spine its x
// axis goes through the matrix of the parent, and a parent with two sizes of scale leans it. Thus such a bone gets the
// turn that gives the x axis of DragonBones. An IK of two bones of Spine moves only bones that take the scale of their
// parent. Thus the two bones of such an IK become bones of that kind, with the local pose that gives the same matrix.
//
// The conversion works out the pose of each bone at each frame, with the IK of the runtime. A turn keeps its own
// frames and their curves where they give the turn of each frame between them. Else the bone gets keys where its values
// bend. Thus the two bones of an IK are at their goal before the IK of Spine, and it moves them no further
#include "armature_convert_internal.h"
#include "base/arith/arith.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"

// the radians of one degree
#define MOTION_RADIANS (ARITH_PI / 180.0)
// how far the turn of a bone can be from that of DragonBones, in degrees, and how far a scale can be
#define MOTION_TURN_NEAR 0.002
#define MOTION_SCALE_NEAR 0.00005
// the samples of a frame: its 32 parts, and a time just before the next frame, as a frame with no tween jumps there
#define MOTION_PARTS 32u
#define MOTION_SAMPLES (MOTION_PARTS + 1u)
// the frames whose samples an unsigned int counts
#define MOTION_FRAMES ((REDDO2D_NONE - 1u) / MOTION_SAMPLES)
#define MOTION_LATE 0.999
// the steps that find the place of a time on a curve
#define MOTION_HALVES 40u
// the lanes of a bone, from ARMATURE_TRANSLATE to ARMATURE_SCALE
#define MOTION_LANES 4u

// a frame of a lane: where it begins, its values as DragonBones has them, and its node
typedef struct
{
    double start;
    double value[2];
    unsigned int node;
} MotionFrame;

// a bone in the space of the armature: its matrix, and its values there in degrees
typedef struct
{
    ArmatureMatrix matrix;
    ArmatureTransform value;
} MotionWorld;

// The motion of one animation. `first` and `count` tell where the frames of each lane of each bone are in `frames`.
// `worlds` has each bone at the time in work. `samples` is the count of the times, and `bent` the count of the bent
// bones. `poses` has the local pose of each bent bone at each time, and `rows` is the place of a bone there. `solved`
// is 1 for a bone that an IK of its parent put
struct ArmatureMotion
{
    unsigned int first[REDDO2D_BONES][MOTION_LANES];
    unsigned int count[REDDO2D_BONES][MOTION_LANES];
    MotionWorld worlds[REDDO2D_BONES];
    unsigned int solved[REDDO2D_BONES];
    unsigned int rows[REDDO2D_BONES];
    MotionFrame *frames;
    unsigned int samples;
    unsigned int bent;
    ArmatureTransform *poses;
};
typedef struct ArmatureMotion ArmatureMotion;

// the time of the sample `sample` in frames
static double motion_time(unsigned int sample)
{
    const unsigned int part = sample % MOTION_SAMPLES;
    const double inside = (part == MOTION_PARTS) ? MOTION_LATE : ((double)part / (double)MOTION_PARTS);
    return (double)(sample / MOTION_SAMPLES) + inside;
}

// The frames of the lane `which` of the bone at `at` of the file at the end of the table, with their count. With no
// table the call counts them alone
static void motion_lane_read(const Armature *armature, ArmatureMotion *motion, unsigned int animation, unsigned int at,
                             unsigned int which, unsigned int *place)
{
    const JsonTree *const tree = armature->tree;
    const ArmatureSource source =
        armature_bone_source(tree, animation, armature_text(tree, armature->bones[at], "name"), which);
    ArmatureLane lane = {.kind = source.kind};
    unsigned int end = 0u;
    double start = 0.0;
    unsigned int frame = (source.at != REDDO2D_NONE) ? armature_first(tree, source.at, source.list, &end) : 0u;
    motion->first[at][which] = *place;
    while ((frame < end) && (start <= armature->length))
    {
        if (motion->frames != EMBED_NULL)
        {
            double value[ARMATURE_VALUES] = {0.0};
            armature_values_read(armature, &lane, frame, value);
            // a turn and a skew change their sign between the two programs, and so does a place down
            const double turned = (which == ARMATURE_ROTATE) ? -value[0] : -value[1];
            const int single = (which == ARMATURE_ROTATE) || (which == ARMATURE_SHEAR);
            const double down = (which == ARMATURE_TRANSLATE) ? -value[1] : value[1];
            motion->frames[*place] = (MotionFrame){start, {single ? turned : value[0], single ? 0.0 : down}, frame};
        }
        *place += 1u;
        start = armature_frame_stop(tree, frame, start);
        frame = tree->nodes[frame].next;
    }
    motion->count[at][which] = *place - motion->first[at][which];
}

// the y of the bezier with the 8 numbers `point`, x and y of each point, where its x is `time`
static double motion_bezier(const double *point, double time)
{
    double low = 0.0;
    double high = 1.0;
    for (unsigned int half = 0u; half < MOTION_HALVES; half += 1u)
    {
        const double share = (low + high) * 0.5;
        const double left = 1.0 - share;
        const double x = (left * left * left * point[0]) + (3.0 * left * left * share * point[2]) +
                         (3.0 * left * share * share * point[4]) + (share * share * share * point[6]);
        low = (x < time) ? share : low;
        high = (x < time) ? high : share;
    }
    const double share = (low + high) * 0.5;
    const double left = 1.0 - share;
    return (left * left * left * point[1]) + (3.0 * left * left * share * point[3]) +
           (3.0 * left * share * share * point[5]) + (share * share * share * point[7]);
}

// the way of the frame at `frame` at the part `part` of its time, 0 for a frame with no tween
static double motion_way(const JsonTree *tree, unsigned int frame, double part)
{
    double ease = 0.0;
    double value = part;
    const unsigned int tween = armature_tween(tree, frame, &ease);
    if (tween == ARMATURE_TWEEN_CURVE)
    {
        const StatementWord text = tree->nodes[json_child(tree, frame, "curve")].text;
        unsigned int left = json_numbers_counted(text);
        unsigned int at = 0u;
        double point[8] = {0.0};
        if ((left % 3u) != 1u)
        {
            armature_point_next(text, &at, point);
            left -= 2u;
        }
        do
        {
            armature_point_next(text, &at, point + 2u);
            armature_point_next(text, &at, point + 4u);
            left -= 4u;
            point[6] = 1.0;
            point[7] = 1.0;
            if (left >= 2u)
            {
                armature_point_next(text, &at, point + 6u);
                left -= 2u;
            }
            value = motion_bezier(point, part);
            point[0] = point[6];
            point[1] = point[7];
        } while ((left >= 4u) && (point[6] < part));
        return value;
    }
    switch (tween)
    {
    case ARMATURE_TWEEN_NONE:
        return 0.0;
    case ARMATURE_TWEEN_IN:
        value = part * part;
        break;
    case ARMATURE_TWEEN_OUT:
        value = 1.0 - ((1.0 - part) * (1.0 - part));
        break;
    case ARMATURE_TWEEN_IN_OUT:
        value = 0.5 * (1.0 - arith_cos(part * ARITH_PI));
        break;
    default:
        break;
    }
    return ((value - part) * ease) + part;
}

// The two values of the lane `which` of the bone at `at` at the time `time` into `out`: 1, or 0 for a lane with no
// frame
static int motion_lane_at(const Armature *armature, const ArmatureMotion *motion, unsigned int at, unsigned int which,
                          double time, double *out)
{
    const MotionFrame *const frames = motion->frames + motion->first[at][which];
    const unsigned int count = motion->count[at][which];
    unsigned int place = 0u;
    if (count == 0u)
    {
        return 0;
    }
    while (((place + 1u) < count) && (frames[place + 1u].start <= time))
    {
        place += 1u;
    }
    const int last = (place + 1u) == count;
    const int holds = (count == 1u) || (last && (armature->loops == 0u));
    const MotionFrame *const now = &frames[place];
    const MotionFrame *const next = last ? frames : (now + 1);
    const double stop = last ? armature->length : next->start;
    const double way = (holds || (stop <= now->start))
                           ? 0.0
                           : motion_way(armature->tree, now->node, (time - now->start) / (stop - now->start));
    for (unsigned int each = 0u; each < 2u; each += 1u)
    {
        const double change = next->value[each] - now->value[each];
        // the way back to the first frame is the short one
        const double taken = (last && (which == ARMATURE_ROTATE)) ? armature_turn(change) : change;
        out[each] = now->value[each] + (taken * way);
    }
    return 1;
}

// the local pose of the bone at `at` at the time `time`, and its setup pose with no motion
static ArmatureTransform motion_local(const Armature *armature, const ArmatureMotion *motion, unsigned int at,
                                      double time, int moves)
{
    ArmatureTransform local = armature->bases[at];
    double value[2];
    if (moves && motion_lane_at(armature, motion, at, ARMATURE_TRANSLATE, time, value))
    {
        local.x += value[0];
        local.y += value[1];
    }
    if (moves && motion_lane_at(armature, motion, at, ARMATURE_ROTATE, time, value))
    {
        local.turn += value[0];
    }
    if (moves && motion_lane_at(armature, motion, at, ARMATURE_SHEAR, time, value))
    {
        local.skew += value[0];
    }
    if (moves && motion_lane_at(armature, motion, at, ARMATURE_SCALE, time, value))
    {
        local.scale_x *= value[0];
        local.scale_y *= value[1];
    }
    return local;
}

// the matrix `inner` inside the matrix `outer`
static ArmatureMatrix motion_product(const ArmatureMatrix *inner, const ArmatureMatrix *outer)
{
    return (ArmatureMatrix){.a = (inner->a * outer->a) + (inner->b * outer->c),
                            .b = (inner->a * outer->b) + (inner->b * outer->d),
                            .c = (inner->c * outer->a) + (inner->d * outer->c),
                            .d = (inner->c * outer->b) + (inner->d * outer->d),
                            .x = (inner->x * outer->a) + (inner->y * outer->c) + outer->x,
                            .y = (inner->x * outer->b) + (inner->y * outer->d) + outer->y};
}

// The turn in degrees and the length of the axis `across`, `down` into `turn` and `scale`. A scale stays below 0
// only where the bone has one with `below`, as in the runtime of DragonBones
static void motion_axis_read(double across, double down, int below, double *turn, double *scale)
{
    const double whole = arith_atan2(down, across) / MOTION_RADIANS;
    const int back = below && ((whole > 90.0) || (whole < -90.0));
    const double length = arith_root((across * across) + (down * down));
    *turn = armature_turn(whole + (back ? 180.0 : 0.0));
    *scale = back ? -length : length;
}

// The values of the matrix of `world` into it. `local` has the scales of the bone before
static void motion_world_read(MotionWorld *world, const ArmatureTransform *local)
{
    const ArmatureMatrix *const matrix = &world->matrix;
    double down = 0.0;
    world->value.x = matrix->x;
    world->value.y = matrix->y;
    motion_axis_read(matrix->a, matrix->b, local->scale_x < 0.0, &world->value.turn, &world->value.scale_x);
    motion_axis_read(matrix->d, -matrix->c, local->scale_y < 0.0, &down, &world->value.scale_y);
    world->value.skew = down - world->value.turn;
}

// The world of the bone at `at` from its local pose `local` and the world of its parent, as DragonBones puts it
static void motion_world_put(const Armature *armature, ArmatureMotion *motion, unsigned int at, ArmatureTransform local)
{
    const unsigned int parent = armature->parents[at];
    MotionWorld *const world = &motion->worlds[at];
    if (parent == REDDO2D_NONE)
    {
        *world = (MotionWorld){armature_matrix(local), local};
        return;
    }
    const MotionWorld *const above = &motion->worlds[parent];
    const int turns = armature->turns[at] != 0u;
    if (armature->scales[at] != 0u)
    {
        local.turn -= turns ? 0.0 : above->value.turn;
        const ArmatureMatrix own = armature_matrix(local);
        world->matrix = motion_product(&own, &above->matrix);
        motion_world_read(world, &local);
        return;
    }
    const ArmatureMatrix *const outer = &above->matrix;
    const ArmatureTransform place = local;
    local.x = (outer->a * place.x) + (outer->c * place.y) + outer->x;
    local.y = (outer->b * place.x) + (outer->d * place.y) + outer->y;
    if (turns)
    {
        const int mirrored = ((outer->a * outer->d) - (outer->b * outer->c)) < 0.0;
        local.turn =
            (mirrored ? -place.turn : place.turn) + above->value.turn + ((above->value.scale_x < 0.0) ? 180.0 : 0.0);
        local.skew += mirrored ? 180.0 : 0.0;
    }
    *world = (MotionWorld){armature_matrix(local), local};
}

// The pose of the helper bone under the parent `parent`, whose matrix is `outer` and whose area is `area`. Its turn
// gives the x axis that the parent gives a bone with no turn of its own. The scales and the skew are those of the
// parent, and they tell whether the bone needs its helper
static ArmatureTransform motion_held(const ArmatureMotion *motion, unsigned int parent, const ArmatureMatrix *outer,
                                     double area)
{
    ArmatureTransform held = {.scale_x = 1.0, .scale_y = 1.0};
    if ((parent == REDDO2D_NONE) || (area == 0.0))
    {
        return held;
    }
    const ArmatureTransform *const above = &motion->worlds[parent].value;
    const double turn = (above->turn + ((above->scale_x < 0.0) ? 180.0 : 0.0)) * MOTION_RADIANS;
    const double across = arith_cos(turn);
    const double down = arith_sin(turn);
    held.turn =
        arith_atan2((outer->a * down) - (outer->b * across), (outer->d * across) - (outer->c * down)) / MOTION_RADIANS;
    // the angle of a mirrored parent has the sign of its area
    held.turn = (area < 0.0) ? armature_turn(held.turn + 180.0) : held.turn;
    held.scale_x = above->scale_x;
    held.scale_y = above->scale_y;
    held.skew = above->skew;
    return held;
}

// The local pose that gives the bone at `at` its world in Spine. `local` is its local pose in DragonBones. The turn of
// the answer is within a half turn of its turn
static ArmatureTransform motion_bent(const Armature *armature, const ArmatureMotion *motion, unsigned int at,
                                     ArmatureTransform local)
{
    const unsigned int parent = armature->parents[at];
    const ArmatureMatrix none = {.a = 1.0, .d = 1.0};
    const ArmatureMatrix *const outer = (parent != REDDO2D_NONE) ? &motion->worlds[parent].matrix : &none;
    const ArmatureMatrix *const own = &motion->worlds[at].matrix;
    const double area = (outer->a * outer->d) - (outer->b * outer->c);
    ArmatureTransform bent = local;
    if (armature->bent[at] == ARMATURE_BENT_FIRST)
    {
        return motion_held(motion, parent, outer, area);
    }
    if ((area == 0.0) || ((own->a == 0.0) && (own->b == 0.0)))
    {
        // a parent with no area shows none of its bones
        return bent;
    }
    // the two axes of the bone in the space of its parent
    const double a = ((outer->d * own->a) - (outer->c * own->b)) / area;
    const double b = ((outer->a * own->b) - (outer->b * own->a)) / area;
    const double c = ((outer->d * own->c) - (outer->c * own->d)) / area;
    const double d = ((outer->a * own->d) - (outer->b * own->c)) / area;
    // the x axis of a bone with a scale below 0 goes the other way than its turn
    const double side = (local.scale_x < 0.0) ? -1.0 : 1.0;
    const double turn = arith_atan2(b * side, a * side) / MOTION_RADIANS;
    bent.turn = local.turn + armature_turn(turn - local.turn);
    if (armature->bent[at] != ARMATURE_BENT_WHOLE)
    {
        return bent;
    }
    const double down = arith_atan2(-c, d) / MOTION_RADIANS;
    const double skew = armature_turn(down - turn);
    const int flipped = (skew > 90.0) || (skew < -90.0);
    bent.skew = flipped ? armature_turn(skew + 180.0) : skew;
    bent.scale_x = side * arith_root((a * a) + (b * b));
    bent.scale_y = (flipped ? -1.0 : 1.0) * arith_root((c * c) + (d * d));
    return bent;
}

// The turn in degrees from the place of `from` to the place of `to`
static double motion_way_to(const ArmatureTransform *from, const ArmatureTransform *to)
{
    return arith_atan2(to->y - from->y, to->x - from->x) / MOTION_RADIANS;
}

// The turn of the first bone of an IK whose two bones reach the goal. The goal is `across` and `down` from that bone.
// `upper` and `lower` are the lengths of the two, and `side` is the side of the bend
static double motion_reach(double across, double down, double upper, double lower, double side)
{
    const double far = (across * across) + (down * down);
    const double part = ((upper * upper) - (lower * lower) + far) / (2.0 * far);
    const double left = (upper * upper) - (part * part * far);
    const double lift = side * arith_root(((left > 0.0) ? left : 0.0) / far);
    return arith_atan2((down * part) + (across * lift), (across * part) - (down * lift)) / MOTION_RADIANS;
}

// The IK at `ik` on the bone at `at`, and on the bone at `tip` under it, as the runtime of DragonBones does it. `tip`
// is REDDO2D_NONE for an IK of one bone, and `goal` is the world of its target
static void motion_solved(const Armature *armature, ArmatureMotion *motion, unsigned int ik, unsigned int at,
                          unsigned int tip, const MotionWorld *goal)
{
    const JsonTree *const tree = armature->tree;
    const double weight = armature_number(tree, ik, "weight", 1.0);
    ArmatureTransform *const upper = &motion->worlds[at].value;
    if (tip == REDDO2D_NONE)
    {
        const double turn = motion_way_to(upper, &goal->value) + ((upper->scale_x < 0.0) ? 180.0 : 0.0);
        upper->turn += armature_turn(turn - upper->turn) * weight;
        motion->worlds[at].matrix = armature_matrix(*upper);
        return;
    }
    ArmatureTransform *const lower = &motion->worlds[tip].value;
    const ArmatureMatrix *const own = &motion->worlds[tip].matrix;
    const double length =
        armature_number(tree, armature->bones[tip], "length", 0.0) * arith_root((own->a * own->a) + (own->b * own->b));
    const double apart =
        arith_root(((lower->x - upper->x) * (lower->x - upper->x)) + ((lower->y - upper->y) * (lower->y - upper->y)));
    const double across = goal->value.x - upper->x;
    const double down = goal->value.y - upper->y;
    const double far = arith_root((across * across) + (down * down));
    const double before = motion_way_to(upper, lower);
    const double turn = lower->turn;
    const double turn_upper = upper->turn;
    double angle = motion_way_to(upper, &goal->value);
    if (((length + apart) <= far) || ((far + length) <= apart) || ((far + apart) <= length))
    {
        angle += (((length + apart) > far) && (apart < length)) ? 180.0 : 0.0;
    }
    else
    {
        const unsigned int parent = armature->parents[at];
        const ArmatureMatrix *const above = (parent != REDDO2D_NONE) ? &motion->worlds[parent].matrix : EMBED_NULL;
        const int mirrored = (above != EMBED_NULL) && (((above->a * above->d) - (above->b * above->c)) < 0.0);
        const int bends = armature_truth(tree, ik, "bendPositive", 1);
        angle = motion_reach(across, down, apart, length, (mirrored != bends) ? -1.0 : 1.0);
    }
    const double change = armature_turn(angle - before);
    upper->turn = turn_upper + (change * weight);
    motion->worlds[at].matrix = armature_matrix(*upper);
    const double now = (before + (change * weight)) * MOTION_RADIANS;
    lower->x = upper->x + (arith_cos(now) * apart);
    lower->y = upper->y + (arith_sin(now) * apart);
    const double last = motion_way_to(lower, &goal->value) + ((lower->scale_x < 0.0) ? 180.0 : 0.0);
    lower->turn = upper->turn + turn - turn_upper + (armature_turn(last - change - turn) * weight);
    motion->worlds[tip].matrix = armature_matrix(*lower);
}

// the place of the bone `name` in the order of the file, REDDO2D_NONE for none
static unsigned int motion_bone_named(const Armature *armature, StatementWord name)
{
    unsigned int found = REDDO2D_NONE;
    for (unsigned int at = 0u; (found == REDDO2D_NONE) && (at < armature->bones_count); at += 1u)
    {
        found = armature_same(armature_text(armature->tree, armature->bones[at], "name"), name) ? at : REDDO2D_NONE;
    }
    return found;
}

// The bones of the IK at `ik` into `tip` and `goal`: its first bone. `tip` is REDDO2D_NONE for an IK of one bone. The
// answer is REDDO2D_NONE where a bone of it is not there
static unsigned int motion_ik_bones(const Armature *armature, unsigned int ik, unsigned int *tip, unsigned int *goal)
{
    const JsonTree *const tree = armature->tree;
    const unsigned int bone = motion_bone_named(armature, armature_text(tree, ik, "bone"));
    *goal = motion_bone_named(armature, armature_text(tree, ik, "target"));
    *tip = REDDO2D_NONE;
    if ((bone == REDDO2D_NONE) || (*goal == REDDO2D_NONE))
    {
        return REDDO2D_NONE;
    }
    const int two = (armature_number(tree, ik, "chain", 0.0) > 0.0) && (armature->parents[bone] != REDDO2D_NONE);
    *tip = two ? bone : REDDO2D_NONE;
    return two ? armature->parents[bone] : bone;
}

unsigned int armature_bone_waits(const Armature *armature, unsigned int at)
{
    const JsonTree *const tree = armature->tree;
    unsigned int end = 0u;
    unsigned int waits = 0u;
    for (unsigned int ik = armature_first(tree, armature->armature, "ik", &end); ik < end; ik = tree->nodes[ik].next)
    {
        unsigned int tip = 0u;
        unsigned int goal = 0u;
        const int own = motion_ik_bones(armature, ik, &tip, &goal) == at;
        waits = (own && (armature->places[goal] == REDDO2D_NONE)) ? 1u : waits;
    }
    return waits;
}

// The world of each bone at the time `time` of the motion, or in the setup pose. Each IK goes after its first bone
static void motion_worlds_put(const Armature *armature, ArmatureMotion *motion, double time, int moves)
{
    EMBED_CALL(memor.set, MemoriaCfg, .dst = motion->solved, .val = 0, .bytes = EMBED_SIZEOF(motion->solved));
    for (unsigned int each = 0u; each < armature->bones_count; each += 1u)
    {
        const unsigned int at = armature->placed[each];
        if (motion->solved[at] == 0u)
        {
            motion_world_put(armature, motion, at, motion_local(armature, motion, at, time, moves));
        }
        for (unsigned int ik = 0u; ik < armature->iks_count; ik += 1u)
        {
            const ArmatureIk *const own = &armature->iks[ik];
            if (own->first != at)
            {
                continue;
            }
            if (own->tip != REDDO2D_NONE)
            {
                motion_world_put(armature, motion, own->tip, motion_local(armature, motion, own->tip, time, moves));
                motion->solved[own->tip] = 1u;
            }
            motion_solved(armature, motion, own->node, at, own->tip, &motion->worlds[own->goal]);
        }
    }
}

void armature_motion_ended(Armature *armature)
{
    ArmatureMotion *const motion = armature->motion;
    if (motion == EMBED_NULL)
    {
        return;
    }
    if (motion->poses != EMBED_NULL)
    {
        g_platform_guard->buf_release(motion->poses, armature->args->owner);
    }
    if (motion->frames != EMBED_NULL)
    {
        g_platform_guard->buf_release(motion->frames, armature->args->owner);
    }
    g_platform_guard->buf_release(motion, armature->args->owner);
    armature->motion = EMBED_NULL;
}

// the frames of each lane of each bone, onto the table where it is there: their count
static unsigned int motion_lanes_read(const Armature *armature, ArmatureMotion *motion, unsigned int animation)
{
    unsigned int place = 0u;
    for (unsigned int at = 0u; at < armature->bones_count; at += 1u)
    {
        for (unsigned int which = 0u; which < MOTION_LANES; which += 1u)
        {
            motion_lane_read(armature, motion, animation, at, which, &place);
        }
    }
    return place;
}

unsigned int armature_motion_begun(Armature *armature, unsigned int animation)
{
    const CellOwner *const owner = armature->args->owner;
    unsigned int bent = 0u;
    for (unsigned int at = 0u; at < armature->bones_count; at += 1u)
    {
        bent += (armature->bent[at] >= ARMATURE_BENT_LEAN) ? 1u : 0u;
    }
    if (bent == 0u)
    {
        return REDDO2D_READ;
    }
    if ((armature->length < 0.0) || (armature->length > (double)MOTION_FRAMES))
    {
        return REDDO2D_RANGE;
    }
    ArmatureMotion *const motion =
        (ArmatureMotion *)g_platform_guard->temporary_buf_alloc(EMBED_SIZEOF(ArmatureMotion), owner);
    if (motion == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    EMBED_CALL(memor.set, MemoriaCfg, .dst = motion, .val = 0, .bytes = EMBED_SIZEOF(*motion));
    armature->motion = motion;
    motion->bent = bent;
    // the comparison above holds the count of the frames
    motion->samples = (MOTION_SAMPLES * (unsigned int)armature->length) + 1u;
    const unsigned int count = motion_lanes_read(armature, motion, animation);
    motion->frames = (MotionFrame *)g_platform_guard->temporary_buf_alloc(
        ((embed_word)count + 1u) * EMBED_SIZEOF(MotionFrame), owner);
    motion->poses = (motion->frames != EMBED_NULL)
                        ? (ArmatureTransform *)g_platform_guard->temporary_buf_alloc(
                              (embed_word)motion->samples * bent * EMBED_SIZEOF(ArmatureTransform), owner)
                        : EMBED_NULL;
    if (motion->poses == EMBED_NULL)
    {
        armature_motion_ended(armature);
        return REDDO2D_NO_CELL;
    }
    (void)motion_lanes_read(armature, motion, animation);
    unsigned int row = 0u;
    for (unsigned int at = 0u; at < armature->bones_count; at += 1u)
    {
        motion->rows[at] = row;
        row += (armature->bent[at] >= ARMATURE_BENT_LEAN) ? 1u : 0u;
    }
    for (unsigned int sample = 0u; sample < motion->samples; sample += 1u)
    {
        const double time = motion_time(sample);
        motion_worlds_put(armature, motion, time, 1);
        for (unsigned int at = 0u; at < armature->bones_count; at += 1u)
        {
            if (armature->bent[at] >= ARMATURE_BENT_LEAN)
            {
                motion->poses[(sample * bent) + motion->rows[at]] =
                    motion_bent(armature, motion, at, motion_local(armature, motion, at, time, 1));
            }
        }
    }
    return REDDO2D_READ;
}

// The setup pose and the inherit of each bone, and the IK of the armature, into their tables
static void motion_bases_read(Armature *armature)
{
    const JsonTree *const tree = armature->tree;
    unsigned int end = 0u;
    for (unsigned int at = 0u; at < armature->bones_count; at += 1u)
    {
        const unsigned int bone = armature->bones[at];
        armature->bases[at] = armature_transform(tree, bone, "transform");
        armature->turns[at] = armature_truth(tree, bone, "inheritRotation", 1) ? 1u : 0u;
        armature->scales[at] = armature_truth(tree, bone, "inheritScale", 1) ? 1u : 0u;
    }
    for (unsigned int ik = armature_first(tree, armature->armature, "ik", &end);
         (ik < end) && (armature->iks_count < REDDO2D_CONSTRAINTS); ik = tree->nodes[ik].next)
    {
        ArmatureIk *const own = &armature->iks[armature->iks_count];
        own->node = ik;
        own->first = motion_ik_bones(armature, ik, &own->tip, &own->goal);
        armature->iks_count += (own->first != REDDO2D_NONE) ? 1u : 0u;
    }
}

// The bones that can need another local pose into `bent`, and their count as the answer. A bone that takes no scale
// from its parent can lean. The two bones of an IK count where they take no scale or no turn
static unsigned int motion_bent_marked(Armature *armature)
{
    unsigned int count = 0u;
    for (unsigned int at = 0u; at < armature->bones_count; at += 1u)
    {
        const int leans =
            (armature->parents[at] != REDDO2D_NONE) && (armature->scales[at] == 0u) && (armature->turns[at] != 0u);
        armature->bent[at] = leans ? ARMATURE_BENT_LEAN : ARMATURE_BENT_NONE;
    }
    for (unsigned int ik = 0u; ik < armature->iks_count; ik += 1u)
    {
        const ArmatureIk *const own = &armature->iks[ik];
        const int alone = own->tip == REDDO2D_NONE;
        if (alone && (armature_number(armature->tree, own->node, "weight", 1.0) >= 1.0))
        {
            // an IK of one bone gives its bone the whole turn in Spine too
            armature->bent[own->first] = ARMATURE_BENT_NONE;
        }
        if (!alone)
        {
            const int first = (armature->scales[own->first] != 0u) && (armature->turns[own->first] != 0u);
            const int second = (armature->scales[own->tip] != 0u) && (armature->turns[own->tip] != 0u);
            armature->bent[own->first] = first ? ARMATURE_BENT_NONE : ARMATURE_BENT_FIRST;
            armature->bent[own->tip] = second ? ARMATURE_BENT_NONE : ARMATURE_BENT_WHOLE;
        }
    }
    for (unsigned int at = 0u; at < armature->bones_count; at += 1u)
    {
        count += (armature->bent[at] >= ARMATURE_BENT_LEAN) ? 1u : 0u;
    }
    return count;
}

// 1 where the pose `one` and the pose `other` give the same bone
static int motion_near(const ArmatureTransform *one, const ArmatureTransform *other)
{
    return (arith_abs(one->turn - other->turn) < MOTION_TURN_NEAR) &&
           (arith_abs(armature_turn(one->skew - other->skew)) < MOTION_TURN_NEAR) &&
           (arith_abs(one->scale_x - other->scale_x) < MOTION_SCALE_NEAR) &&
           (arith_abs(one->scale_y - other->scale_y) < MOTION_SCALE_NEAR);
}

// 1 where the bone at `at` goes in with the pose `bent` as it does with its own pose `local`
static int motion_same(const Armature *armature, unsigned int at, const ArmatureTransform *bent,
                       const ArmatureTransform *local)
{
    const ArmatureTransform none = {.scale_x = 1.0, .scale_y = 1.0};
    // a bone needs its helper where the parent has a scale, and the second bone of an IK always takes that scale
    return (armature->bent[at] != ARMATURE_BENT_WHOLE) &&
           motion_near(bent, (armature->bent[at] == ARMATURE_BENT_FIRST) ? &none : local);
}

unsigned int armature_bent_found(Armature *armature)
{
    const JsonTree *const tree = armature->tree;
    unsigned int needed[REDDO2D_BONES] = {0u};
    unsigned int answer = REDDO2D_READ;
    unsigned int end = 0u;
    motion_bases_read(armature);
    if (motion_bent_marked(armature) == 0u)
    {
        return REDDO2D_READ;
    }
    ArmatureMotion *const setup =
        (ArmatureMotion *)g_platform_guard->temporary_buf_alloc(EMBED_SIZEOF(ArmatureMotion), armature->args->owner);
    if (setup == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    motion_worlds_put(armature, setup, 0.0, 0);
    for (unsigned int at = 0u; at < armature->bones_count; at += 1u)
    {
        armature->setups[at] = motion_bent(armature, setup, at, armature->bases[at]);
        needed[at] = motion_same(armature, at, &armature->setups[at], &armature->bases[at]) ? 0u : 1u;
    }
    g_platform_guard->buf_release(setup, armature->args->owner);
    for (unsigned int animation = armature_first(tree, armature->armature, "animation", &end);
         (answer == REDDO2D_READ) && (animation < end); animation = tree->nodes[animation].next)
    {
        armature->length = armature_number(tree, animation, "duration", 0.0);
        armature->loops = (armature_number(tree, animation, "playTimes", 1.0) == 0.0) ? 1u : 0u;
        answer = armature_motion_begun(armature, animation);
        for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < armature->bones_count); at += 1u)
        {
            const ArmatureMotion *const motion = armature->motion;
            for (unsigned int sample = 0u;
                 (armature->bent[at] >= ARMATURE_BENT_LEAN) && (needed[at] == 0u) && (sample < motion->samples);
                 sample += 1u)
            {
                const ArmatureTransform local = motion_local(armature, motion, at, motion_time(sample), 1);
                const ArmatureTransform *const bent = &motion->poses[(sample * motion->bent) + motion->rows[at]];
                needed[at] = motion_same(armature, at, bent, &local) ? 0u : 1u;
            }
        }
        armature_motion_ended(armature);
    }
    for (unsigned int at = 0u; at < armature->bones_count; at += 1u)
    {
        const unsigned int own = (armature->bent[at] == ARMATURE_BENT_FIRST) ? ARMATURE_BENT_PLAIN : ARMATURE_BENT_NONE;
        armature->bent[at] = (needed[at] != 0u) ? armature->bent[at] : own;
    }
    return answer;
}

// The lane `which` of the bone at `at` at the sample `sample` into the two numbers at `out`. They have the axes of
// Spine, and they are a change of its setup pose
static void motion_sample(const Armature *armature, unsigned int at, unsigned int which, unsigned int sample,
                          double *out)
{
    const ArmatureMotion *const motion = armature->motion;
    const ArmatureTransform *const pose = &motion->poses[(sample * motion->bent) + motion->rows[at]];
    const ArmatureTransform *const setup = &armature->setups[at];
    out[0] = 0.0;
    out[1] = 0.0;
    switch (which)
    {
    case ARMATURE_ROTATE:
        out[0] = setup->turn - pose->turn;
        break;
    case ARMATURE_SHEAR:
        out[1] = armature_turn(setup->skew - pose->skew);
        break;
    default:
        out[0] = (setup->scale_x != 0.0) ? (pose->scale_x / setup->scale_x) : pose->scale_x;
        out[1] = (setup->scale_y != 0.0) ? (pose->scale_y / setup->scale_y) : pose->scale_y;
        break;
    }
}

// The last sample that a line from the sample `from` reaches, with each sample between them near that line. Each
// sample leaves a range of slopes for the line, and the ranges of all of them together hold the slope of the last one
static unsigned int motion_line_end(const Armature *armature, unsigned int at, unsigned int which, unsigned int from,
                                    unsigned int last)
{
    const double near = (which == ARMATURE_SCALE) ? MOTION_SCALE_NEAR : MOTION_TURN_NEAR;
    const double start = motion_time(from);
    double one[2];
    double low[2] = {0.0, 0.0};
    double high[2] = {0.0, 0.0};
    unsigned int end = from + 1u;
    int open = 1;
    motion_sample(armature, at, which, from, one);
    for (unsigned int sample = from + 1u; open && (sample <= last); sample += 1u)
    {
        const double span = motion_time(sample) - start;
        double value[2];
        int fits = 1;
        motion_sample(armature, at, which, sample, value);
        for (unsigned int each = 0u; each < 2u; each += 1u)
        {
            const double slope = (value[each] - one[each]) / span;
            const int first = sample == (from + 1u);
            fits = fits && (first || ((slope >= low[each]) && (slope <= high[each])));
            const double under = slope - (near / span);
            const double over = slope + (near / span);
            low[each] = (first || (under > low[each])) ? under : low[each];
            high[each] = (first || (over < high[each])) ? over : high[each];
            open = open && (low[each] <= high[each]);
        }
        end = fits ? sample : end;
    }
    return end;
}

// The lane `which` of the bone at `at` as the timeline `name`, with a key where its samples bend. A lane that changes
// nothing gives none
static void motion_samples_put(Armature *armature, const char *name, unsigned int at, unsigned int which)
{
    const unsigned int last = armature->motion->samples - 1u;
    const double none = (which == ARMATURE_SCALE) ? 1.0 : 0.0;
    const double near = (which == ARMATURE_SCALE) ? MOTION_SCALE_NEAR : MOTION_TURN_NEAR;
    const ArmatureLane lane = {.kind = which, .values = (which == ARMATURE_ROTATE) ? 1u : 2u};
    double from[ARMATURE_VALUES] = {0.0};
    double to[ARMATURE_VALUES] = {0.0};
    int moves = 0;
    for (unsigned int sample = 0u; !moves && (sample <= last); sample += 1u)
    {
        motion_sample(armature, at, which, sample, from);
        moves =
            (arith_abs(from[0] - none) >= near) || ((which != ARMATURE_ROTATE) && (arith_abs(from[1] - none) >= near));
    }
    if (!moves)
    {
        return;
    }
    armature_open(armature, name, '[');
    unsigned int sample = 0u;
    while (sample < last)
    {
        const unsigned int next = motion_line_end(armature, at, which, sample, last);
        motion_sample(armature, at, which, sample, from);
        motion_sample(armature, at, which, next, to);
        const ArmatureStep step = {motion_time(sample), motion_time(next), from, to};
        armature_key_put(armature, &lane, &step, EMBED_NULL, 0);
        sample = next;
    }
    motion_sample(armature, at, which, last, to);
    const ArmatureStep step = {motion_time(last), motion_time(last), to, to};
    armature_key_put(armature, &lane, &step, EMBED_NULL, 0);
    armature_close(armature, ']');
}

// 1 where the frames of the turn of the bone at `at` give each sample between them, with their own curves
static int motion_frames_hold(const Armature *armature, unsigned int at)
{
    const ArmatureMotion *const motion = armature->motion;
    const MotionFrame *const frames = motion->frames + motion->first[at][ARMATURE_ROTATE];
    const unsigned int count = motion->count[at][ARMATURE_ROTATE];
    int holds = 1;
    unsigned int place = 0u;
    for (unsigned int sample = 0u; holds && (sample < motion->samples); sample += 1u)
    {
        const double time = motion_time(sample);
        while (((place + 1u) < count) && (frames[place + 1u].start <= time))
        {
            place += 1u;
        }
        const int last = (place + 1u) >= count;
        const int still = (count <= 1u) || (last && (armature->loops == 0u));
        const double start = (count != 0u) ? frames[place].start : 0.0;
        const double stop = last ? armature->length : frames[place + 1u].start;
        const double way = (still || (stop <= start))
                               ? 0.0
                               : motion_way(armature->tree, frames[place].node, (time - start) / (stop - start));
        double from[2];
        double to[2];
        double value[2];
        // a frame begins at a whole frame, and thus at a sample
        motion_sample(armature, at, ARMATURE_ROTATE, MOTION_SAMPLES * (unsigned int)start, from);
        motion_sample(armature, at, ARMATURE_ROTATE, MOTION_SAMPLES * (unsigned int)stop, to);
        motion_sample(armature, at, ARMATURE_ROTATE, sample, value);
        holds = arith_abs(value[0] - (from[0] + ((to[0] - from[0]) * way))) < MOTION_TURN_NEAR;
    }
    return holds;
}

// the frames of the turn of the bone at `at` with their own curves, and the turn of Spine at each of them
static void motion_frames_put(Armature *armature, unsigned int at)
{
    const ArmatureMotion *const motion = armature->motion;
    const MotionFrame *const frames = motion->frames + motion->first[at][ARMATURE_ROTATE];
    const unsigned int count = motion->count[at][ARMATURE_ROTATE];
    const ArmatureLane lane = {.kind = ARMATURE_ROTATE, .values = 1u};
    double from[ARMATURE_VALUES] = {0.0};
    double to[ARMATURE_VALUES] = {0.0};
    double ease = 0.0;
    motion_sample(armature, at, ARMATURE_ROTATE, 0u, from);
    if ((count <= 1u) && (arith_abs(from[0]) < MOTION_TURN_NEAR))
    {
        return;
    }
    armature_open(armature, "rotate", '[');
    double stop = 0.0;
    for (unsigned int place = 0u; (place + 1u) < count; place += 1u)
    {
        stop = frames[place + 1u].start;
        // a frame begins at a whole frame, and thus at a sample
        motion_sample(armature, at, ARMATURE_ROTATE, MOTION_SAMPLES * (unsigned int)frames[place].start, from);
        motion_sample(armature, at, ARMATURE_ROTATE, MOTION_SAMPLES * (unsigned int)stop, to);
        const ArmatureStep step = {frames[place].start, stop, from, to};
        armature_step_put(armature, &lane, &step, frames[place].node);
    }
    motion_sample(armature, at, ARMATURE_ROTATE, MOTION_SAMPLES * (unsigned int)stop, from);
    const int wraps = (count > 1u) && (armature->loops != 0u) && (stop < armature->length) &&
                      (armature_tween(armature->tree, frames[count - 1u].node, &ease) != ARMATURE_TWEEN_NONE);
    if (wraps)
    {
        motion_sample(armature, at, ARMATURE_ROTATE, motion->samples - 1u, to);
        const ArmatureStep step = {stop, armature->length, from, to};
        armature_step_put(armature, &lane, &step, frames[count - 1u].node);
    }
    const double *const end = wraps ? to : from;
    const double place = wraps ? armature->length : stop;
    const ArmatureStep step = {place, place, end, end};
    armature_key_put(armature, &lane, &step, EMBED_NULL, 0);
    armature_close(armature, ']');
}

void armature_bent_put(Armature *armature, unsigned int at)
{
    // the frames of the first bone of an IK are its own, and not those of its helper bone
    if ((armature->bent[at] != ARMATURE_BENT_FIRST) && motion_frames_hold(armature, at))
    {
        motion_frames_put(armature, at);
    }
    else
    {
        motion_samples_put(armature, "rotate", at, ARMATURE_ROTATE);
    }
    if (armature->bent[at] == ARMATURE_BENT_WHOLE)
    {
        motion_samples_put(armature, "shear", at, ARMATURE_SHEAR);
        motion_samples_put(armature, "scale", at, ARMATURE_SCALE);
    }
}

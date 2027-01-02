// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// scene_live.c: the live limbs of an instance in their place in the view. The pose of each step is the share of the way
// between two frames by the image index. A draw takes the share of the way from the pose before the step to the pose
// after it. A blend after a change of the sprite goes from the pose where it starts to that pose.
//
// An instance with no ragdoll takes its scales and its turn at each end of a capsule. A circle has no ellipse, and so
// the radius takes the greater scale. An instance with a ragdoll takes the mirror alone.
//
// A slot with a body in the ragdoll of the instance turns its capsules onto the bone of the ragdoll. The draw records
// each capsule (scene_draw.c), and the casters take their shapes from the same places (scene_light.c).
//
// A mesh can move the ends of a capsule. Each end goes through each bone that its weights name, and the shares of the
// weights mix those places. Each bone goes as a slot on it goes, onto its body where it has one.
//
// A deform key moves the corners of a mesh, and each end takes its part of the move of the three corners of its
// triangle
#include "base/arith/arith.h"
#include "scene_internal.h"

// the greatest place in 16.16 that 32 bits hold
#define LIVE_MOST 2147483647LL

// `value` kept from `low` to `high`
static embed_i32 live_inside(embed_i32 value, embed_i32 low, embed_i32 high)
{
    const embed_i32 raised = (value < low) ? low : value;
    return (raised > high) ? high : raised;
}

// `value` kept inside 32 bits. A scale can take a place past them, far outside each window
static embed_i32 live_kept(embed_i64 value)
{
    const embed_i64 raised = (value < -LIVE_MOST) ? -LIVE_MOST : value;
    // the value lies inside 32 bits
    return (embed_i32)((raised > LIVE_MOST) ? LIVE_MOST : raised);
}

// The place `x`, `y` of the pose from the root of the frame, through the matrix of the instance, into `turned`
static void live_turned(const SceneLive *instance, embed_i64 x, embed_i64 y, embed_i64 turned[2])
{
    const embed_i64 *const way = instance->matrix;
    // a place of a pose is far inside 32767 pixels, and a way has 32 bits: each sum fits 64 bits
    turned[0] = ((way[0] * x) + (way[1] * y)) / SCENE_WHOLE;
    turned[1] = ((way[2] * x) + (way[3] * y)) / SCENE_WHOLE;
}

int scene_line_cut(embed_i64 end[4], embed_i64 bound)
{
    // A line whose ends lie inside the bound stays whole. The sign of the sum is that of an end past the bound, as each
    // place has 52 bits at most
    embed_i64 past = 0;
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        past |= (bound - end[at]) | (bound + end[at]);
    }
    if (past >= 0)
    {
        return 1;
    }
    // each place has 52 bits at most, and a double holds it whole
    const double most = (double)bound;
    const double from[2] = {(double)end[0], (double)end[1]};
    const double way[2] = {(double)end[2] - from[0], (double)end[3] - from[1]};
    // the shares of the way where the line comes inside and where it goes out
    double enters = 0.0;
    double leaves = 1.0;
    int meets = 1;
    for (unsigned int axis = 0u; axis < 2u; axis += 1u)
    {
        if (way[axis] == 0.0)
        {
            meets = meets && (arith_abs(from[axis]) <= most);
            continue;
        }
        const double low = (-most - from[axis]) / way[axis];
        const double high = (most - from[axis]) / way[axis];
        enters = arith_max(enters, arith_min(low, high));
        leaves = arith_min(leaves, arith_max(low, high));
    }
    if (!meets || (enters > leaves))
    {
        return 0;
    }
    for (unsigned int axis = 0u; axis < 2u; axis += 1u)
    {
        // a place inside the bound holds in the 64 bits of its end
        const double first = arith_clamp(from[axis] + (enters * way[axis]), -most, most);
        const double last = arith_clamp(from[axis] + (leaves * way[axis]), -most, most);
        end[axis] = (enters > 0.0) ? (embed_i64)first : end[axis];
        end[axis + 2u] = (leaves < 1.0) ? (embed_i64)last : end[axis + 2u];
    }
    return 1;
}

// The pose of the sprite `sprite` at the image index `index` in 16.16. The frame after the last frame is the first
static ScenePose live_pose(const Reddo2dScene *scene, unsigned int sprite, embed_i32 index)
{
    // a sprite has far fewer than 32768 frames
    const embed_i32 frames = (embed_i32)scene->sprites[sprite].frames;
    const embed_i32 frame = live_inside(index >> REDDO2D_FIXED_SHIFT, 0, frames - 1);
    const embed_i32 next = ((frame + 1) == frames) ? 0 : (frame + 1);
    // a frame inside the frames of a sprite is above 0
    const unsigned int first = scene->first[sprite];
    return (ScenePose){scene->live_frame[first + (unsigned int)frame], scene->live_frame[first + (unsigned int)next],
                       index & (SCENE_WHOLE - 1)};
}

// The value `at` of the joint `slot` of `live` in the pose `pose`, the share of the way between its two frames. The
// values 0 to 5 are the matrix, and the value 6 is the scale of the pen
static embed_i32 live_joint_value(const Reddo2dLive *live, const ScenePose *pose, unsigned int slot, unsigned int at)
{
    const Reddo2dLiveJoint *const from = &live->joints[((embed_word)pose->from * live->slots) + slot];
    const Reddo2dLiveJoint *const to = &live->joints[((embed_word)pose->to * live->slots) + slot];
    const embed_i32 one = (at < 6u) ? from->matrix[at] : from->pen;
    const embed_i32 other = (at < 6u) ? to->matrix[at] : to->pen;
    return scene_between(one, other, pose->share);
}

// The place of the point `point` of `ragdoll` the share of the way between the two steps. The answer is across where
// `down` is 0, else down
static embed_i32 live_ragdoll_point(const SceneView *view, const PhysicsRagdoll *ragdoll, unsigned int point, int down)
{
    const embed_i32 *const before = down ? ragdoll->y_previous : ragdoll->x_previous;
    const embed_i32 *const after = down ? ragdoll->y : ragdoll->x;
    return scene_seen(scene_between(before[point], after[point], view->alpha), down ? view->view_y : view->view_x);
}

// The place of the point `point` in the pose that the capsules draw, from the root of the frame and through the matrix
// of the instance. It takes the share of the way between the two steps. Then it takes the share of the blend from its
// start, as the matrices of the joints take them. The place goes across and down into `turned`
static void live_pose_point(const SceneView *view, const SceneLive *instance, unsigned int point, embed_i64 turned[2])
{
    const Reddo2dLive *const live = instance->live;
    const ScenePose *const poses[3] = {&instance->start, &instance->before, &instance->after};
    embed_i32 blended[2] = {0, 0};
    for (unsigned int axis = 0u; axis < 2u; axis += 1u)
    {
        embed_i32 place[3] = {0, 0, 0};
        for (unsigned int pose = 0u; pose < 3u; pose += 1u)
        {
            const embed_word at = ((embed_word)point * 2u) + axis;
            const embed_i32 from = live->targets[((embed_word)poses[pose]->from * live->rig->points * 2u) + at];
            const embed_i32 to = live->targets[((embed_word)poses[pose]->to * live->rig->points * 2u) + at];
            place[pose] = scene_between(from, to, poses[pose]->share);
        }
        blended[axis] = scene_between(place[0], scene_between(place[1], place[2], view->alpha), instance->blend);
    }
    live_turned(instance, blended[0], blended[1], turned);
}

// The body of a joint in a ragdoll. It holds the place of the origin of its bone and of its end in the view in 16.16.
// It also holds the turn from the bone of the pose to the bone of the ragdoll, times the share of their lengths. A pose
// between two others has shorter bones, and the bones of a ragdoll keep their length. `held` is 0 where the joint has
// no body
typedef struct
{
    embed_i32 x;
    embed_i32 y;
    embed_i32 tip_x;
    embed_i32 tip_y;
    float cosine;
    float sine;
    int held;
} LiveBody;

// The body `body` of a slot or of a bone of a live instance. The turn takes the bone from its origin to its end in the
// pose that its capsules draw onto the same bone in the ragdoll. A reach moves the targets of the ragdoll and not that
// pose, and so the turn holds the turn of the reach too. A body with no end does not turn, and its end is its origin
static LiveBody live_body(const SceneView *view, const SceneLive *instance, Reddo2dLiveBody body)
{
    const PhysicsRagdoll *const ragdoll = instance->ragdoll;
    if ((ragdoll == EMBED_NULL) || (body.origin >= ragdoll->count))
    {
        return (LiveBody){0, 0, 0, 0, 1.0f, 0.0f, 0};
    }
    const embed_i32 x = live_ragdoll_point(view, ragdoll, body.origin, 0);
    const embed_i32 y = live_ragdoll_point(view, ragdoll, body.origin, 1);
    const int ends = body.tip < ragdoll->count;
    const unsigned int tip = ends ? body.tip : body.origin;
    const embed_i32 tip_x = live_ragdoll_point(view, ragdoll, tip, 0);
    const embed_i32 tip_y = live_ragdoll_point(view, ragdoll, tip, 1);
    embed_i64 pose_tip[2];
    embed_i64 pose_origin[2];
    live_pose_point(view, instance, tip, pose_tip);
    live_pose_point(view, instance, body.origin, pose_origin);
    // a bone of a ragdoll lies inside 32767 pixels, which a float holds close enough for its turn
    const float aimed_x = (float)(pose_tip[0] - pose_origin[0]);
    const float aimed_y = (float)(pose_tip[1] - pose_origin[1]);
    const float held_x = (float)(tip_x - x);
    const float held_y = (float)(tip_y - y);
    // Each share goes over the square of the length in the pose. Thus the turn also takes the bone of the pose to the
    // length of the bone of the ragdoll. A pose with no length gives no turn
    const float square = (aimed_x * aimed_x) + (aimed_y * aimed_y);
    const int turns = ends && (square > 0.0f);
    return (LiveBody){x,
                      y,
                      tip_x,
                      tip_y,
                      turns ? (((aimed_x * held_x) + (aimed_y * held_y)) / square) : 1.0f,
                      turns ? (((aimed_x * held_y) - (aimed_y * held_x)) / square) : 0.0f,
                      1};
}

// The way of a bone of the meshes to the view. A place x, y on the bone goes to 0 x + 1 y + 4 across and 2 x + 3 y + 5
// down, in the pixels of the view
typedef struct
{
    double way[6];
} LiveBone;

// the value `at` of the matrix of the bone `bone` of the meshes in the pose `pose`
static embed_i32 live_matrix_value(const Reddo2dLive *live, const ScenePose *pose, unsigned int bone, unsigned int at)
{
    const embed_word width = (embed_word)live->counts.bones * 6u;
    const embed_word place = ((embed_word)bone * 6u) + at;
    return scene_between(live->matrices[(pose->from * width) + place], live->matrices[(pose->to * width) + place],
                         pose->share);
}

// The bone `bone` of the meshes of a live instance in its place. Its matrix is the share of the way between the two
// steps, and then the share of the blend, as that of a joint is. Then it goes through the matrix of the instance, or
// through the mirror and the turn of its body
static LiveBone live_bone_placed(const SceneView *view, const SceneLive *instance, unsigned int bone)
{
    const Reddo2dLive *const live = instance->live;
    double value[6];
    for (unsigned int at = 0u; at < 6u; at += 1u)
    {
        const embed_i32 target = scene_between(live_matrix_value(live, &instance->before, bone, at),
                                               live_matrix_value(live, &instance->after, bone, at), view->alpha);
        // a double holds each value whole
        value[at] =
            (double)scene_between(live_matrix_value(live, &instance->start, bone, at), target, instance->blend) /
            (double)SCENE_WHOLE;
    }
    const LiveBody body = live_body(view, instance, live->bones[bone].body);
    const double whole = (double)SCENE_WHOLE;
    // A bone that swings from a mesh turns and keeps its length. Its link is longer for a moment where the body moves
    // fast
    const unsigned int tip = live->bones[bone].body.tip;
    const int firm = (tip < REDDO2D_LIVE_POINTS) && ((live->rig->marks[tip] & PHYSICS_MARK_HELD) != 0u);
    const double length =
        arith_root(((double)body.cosine * (double)body.cosine) + ((double)body.sine * (double)body.sine));
    const double kept = (firm && (length > 1.0)) ? (1.0 / length) : 1.0;
    const double across = (double)instance->across;
    const double down = (double)instance->down;
    const double cosine = (double)body.cosine * kept;
    const double sine = (double)body.sine * kept;
    const double turned[4] = {cosine * across, -sine * down, sine * across, cosine * down};
    const double placed[4] = {(double)instance->matrix[0] / whole, (double)instance->matrix[1] / whole,
                              (double)instance->matrix[2] / whole, (double)instance->matrix[3] / whole};
    const double *const way = body.held ? turned : placed;
    const double origin[2] = {(double)(body.held ? body.x : instance->x) / whole,
                              (double)(body.held ? body.y : instance->y) / whole};
    // a body holds the place of the origin of its bone, and the matrix of an instance takes that of the pose
    const double move[2] = {body.held ? 0.0 : value[4], body.held ? 0.0 : value[5]};
    return (LiveBone){{(way[0] * value[0]) + (way[1] * value[2]), (way[0] * value[1]) + (way[1] * value[3]),
                       (way[2] * value[0]) + (way[3] * value[2]), (way[2] * value[1]) + (way[3] * value[3]),
                       (way[0] * move[0]) + (way[1] * move[1]) + origin[0],
                       (way[2] * move[0]) + (way[3] * move[1]) + origin[1]}};
}

// The offsets of the mesh that a joint draws, in the frames of the three poses of its instance. The poses are the start
// of the blend, the step before and the step after, and each has two frames. `held` is 0 where no deform key can move
// it
typedef struct
{
    const embed_i32 *frame[6];
    embed_i32 share[3];
    embed_i32 alpha;
    embed_i32 blend;
    int held;
} LiveOffsets;

// The offsets of the joint `slot` of a live instance. A frame that shows another mesh in the slot has no
// offsets for this one. The frame that the joint draws from then stands for it
static LiveOffsets live_offsets(const SceneView *view, const SceneLive *instance, unsigned int slot)
{
    const Reddo2dLive *const live = instance->live;
    LiveOffsets offsets = {.alpha = view->alpha,
                           .blend = instance->blend,
                           .held = (live->counts.offsets != 0u) && (live->offset_place[slot] != 0u)};
    if (!offsets.held)
    {
        return offsets;
    }
    const embed_word width = (embed_word)live->counts.offsets * 2u;
    const embed_i32 *const first = &live->offsets[2u * (live->offset_place[slot] - 1u)];
    const ScenePose *const poses[3] = {&instance->start, &instance->before, &instance->after};
    const embed_i32 *const drawn = &first[instance->after.from * width];
    for (unsigned int pose = 0u; pose < 3u; pose += 1u)
    {
        const embed_i32 *const from = &first[poses[pose]->from * width];
        const embed_i32 *const to = &first[poses[pose]->to * width];
        offsets.frame[2u * pose] = (from[0] == drawn[0]) ? from : drawn;
        offsets.frame[(2u * pose) + 1u] = (to[0] == drawn[0]) ? to : drawn;
        offsets.share[pose] = poses[pose]->share;
    }
    return offsets;
}

// the number `at` of the offsets of a mesh in units of the skeleton, between the frames as a matrix of a bone is
static double live_offset(const LiveOffsets *offsets, embed_word at)
{
    embed_i32 value[3];
    for (unsigned int pose = 0u; pose < 3u; pose += 1u)
    {
        value[pose] = scene_between(offsets->frame[2u * pose][2u + at], offsets->frame[(2u * pose) + 1u][2u + at],
                                    offsets->share[pose]);
    }
    const embed_i32 target = scene_between(value[1], value[2], offsets->alpha);
    // a double holds a value in 16.16 whole
    return (double)scene_between(value[0], target, offsets->blend) / (double)SCENE_WHOLE;
}

// the move of the bend `bend` of a vertex by the offsets `offsets`, through the placed bones `bones`, added to `place`
static void live_bend_added(const Reddo2dLive *live, const LiveBone *bones, const LiveOffsets *offsets,
                            const Reddo2dLiveBend *bend, double place[2])
{
    for (unsigned int at = 0u; at < 3u; at += 1u)
    {
        const Reddo2dLiveCorner *const corner = &live->corners[bend->corner[at]];
        const double part = (double)bend->part[at] / (double)SCENE_WHOLE;
        for (unsigned int each = 0u; each < corner->count; each += 1u)
        {
            const Reddo2dLivePull *const pull = &live->pulls[corner->first + each];
            const double *const way = bones[pull->bone].way;
            const double share = part * ((double)pull->share / (double)SCENE_WHOLE);
            const embed_word pair = 2u * ((embed_word)corner->offset + each);
            const double x = live_offset(offsets, pair);
            const double y = live_offset(offsets, pair + 1u);
            place[0] += share * ((way[0] * x) + (way[1] * y));
            place[1] += share * ((way[2] * x) + (way[3] * y));
        }
    }
}

// the vertex `vertex` of the meshes of `live` through the placed bones `bones` with the offsets `offsets`, across and
// down into `place`
static void live_vertex_placed(const Reddo2dLive *live, const LiveBone *bones, const LiveOffsets *offsets,
                               const Reddo2dLiveVertex *vertex, double place[2])
{
    place[0] = 0.0;
    place[1] = 0.0;
    for (unsigned int at = vertex->first; at < (vertex->first + vertex->count); at += 1u)
    {
        const Reddo2dLiveWeight *const weight = &live->weights[at];
        const double *const way = bones[weight->bone].way;
        // a double holds a value in 16.16 whole
        const double x = (double)weight->x / (double)SCENE_WHOLE;
        const double y = (double)weight->y / (double)SCENE_WHOLE;
        const double share = (double)weight->share / (double)SCENE_WHOLE;
        place[0] += share * ((way[0] * x) + (way[1] * y) + way[4]);
        place[1] += share * ((way[2] * x) + (way[3] * y) + way[5]);
    }
    if ((vertex->bend != 0u) && offsets->held)
    {
        live_bend_added(live, bones, offsets, &live->bends[vertex->bend - 1u], place);
    }
}

// The capsules of the joint `slot` of a live instance, each to `put`. Its matrix is the share of the way between the
// two steps, and then the share of the blend from the start of the blend. A joint with no body goes through the matrix
// of the instance. A scale can take an end of it past 32 bits. Then the capsule keeps the part of its line inside them,
// and a line with no such part gives none. A joint with a body takes the mirror, and then the turn of its body
static void live_joint(const SceneView *view, const SceneLive *instance, const LiveBone *bones, unsigned int slot,
                       const Reddo2dLiveJoint *joint, SceneCapsulePut put, void *context)
{
    embed_i32 value[7];
    for (unsigned int at = 0u; at < 7u; at += 1u)
    {
        const embed_i32 target =
            scene_between(live_joint_value(instance->live, &instance->before, slot, at),
                          live_joint_value(instance->live, &instance->after, slot, at), view->alpha);
        value[at] =
            scene_between(live_joint_value(instance->live, &instance->start, slot, at), target, instance->blend);
    }
    const LiveBody body = live_body(view, instance, instance->live->bodies[slot]);
    const LiveOffsets offsets = live_offsets(view, instance, slot);
    for (unsigned int at = joint->first; at < (joint->first + joint->count); at += 1u)
    {
        const Reddo2dLiveCapsule *const capsule = &instance->live->capsules[at];
        embed_i64 end[4];
        for (unsigned int point = 0u; point < 2u; point += 1u)
        {
            const embed_u32 vertex = (point == 0u) ? capsule->from : capsule->to;
            if (vertex != 0u)
            {
                double place[2];
                live_vertex_placed(instance->live, bones, &offsets, &instance->live->vertices[vertex - 1u], place);
                // a place of a mesh in the pixels of the view holds in the 64 bits of its end
                end[2u * point] = (embed_i64)arith_floor((place[0] * (double)SCENE_WHOLE) + 0.5);
                end[(2u * point) + 1u] = (embed_i64)arith_floor((place[1] * (double)SCENE_WHOLE) + 0.5);
                continue;
            }
            const embed_i64 x = (point == 0u) ? capsule->x0 : capsule->x1;
            const embed_i64 y = (point == 0u) ? capsule->y0 : capsule->y1;
            // a place of a limb lies inside 32767 units of the skeleton, and its matrix holds small scales
            const embed_i32 pose_x = (embed_i32)(((value[0] * x) + (value[1] * y)) / SCENE_WHOLE);
            const embed_i32 pose_y = (embed_i32)(((value[2] * x) + (value[3] * y)) / SCENE_WHOLE);
            if (!body.held)
            {
                embed_i64 turned[2];
                live_turned(instance, (embed_i64)pose_x + value[4], (embed_i64)pose_y + value[5], turned);
                end[2u * point] = instance->x + turned[0];
                end[(2u * point) + 1u] = instance->y + turned[1];
                continue;
            }
            const embed_i32 bone_x = instance->across * pose_x;
            const embed_i32 bone_y = instance->down * pose_y;
            // a turned place of a limb stays inside 32767 pixels, and its float holds it close enough to draw
            end[2u * point] = body.x + (embed_i32)((body.cosine * (float)bone_x) - (body.sine * (float)bone_y));
            end[(2u * point) + 1u] = body.y + (embed_i32)((body.sine * (float)bone_x) + (body.cosine * (float)bone_y));
        }
        if ((!body.held || (capsule->from != 0u)) && !scene_line_cut(end, LIVE_MOST))
        {
            continue;
        }
        // A radius of a limb times its pen stays inside 32767 pixels. A size has 32 bits, and the product fits 64 bits
        const embed_i64 radius = ((embed_i64)capsule->radius * value[6]) / SCENE_WHOLE;
        // each end lies inside 32 bits, after the cut or on a bone of a ragdoll
        const SceneCapsule placed = {(embed_i32)end[0],
                                     (embed_i32)end[1],
                                     (embed_i32)end[2],
                                     (embed_i32)end[3],
                                     live_kept((radius * instance->size) / SCENE_WHOLE),
                                     capsule->color,
                                     joint->light,
                                     joint->dark,
                                     slot,
                                     {body.x, body.y, body.tip_x, body.tip_y},
                                     body.held};
        put(context, &placed);
    }
}

// the clip of the joint `slot` of a live instance in its place in the view, into `clip`
static void live_clip(const SceneView *view, const SceneLive *instance, const LiveBone *bones, unsigned int slot,
                      const Reddo2dLiveClip *read, SceneClip *clip)
{
    const Reddo2dLive *const live = instance->live;
    const LiveOffsets offsets = live_offsets(view, instance, slot);
    float places[2u * REDDO2D_PATH_VERTICES];
    for (unsigned int at = 0u; at < read->vertices; at += 1u)
    {
        double place[2];
        live_vertex_placed(live, bones, &offsets, &live->vertices[read->vertex + at], place);
        // a place in the view holds in a float close enough for a cut
        places[2u * at] = (float)place[0];
        places[(2u * at) + 1u] = (float)place[1];
    }
    scene_clip_made(clip, places, read->vertices, read->flags);
}

// the triangles of the picture of the joint `slot` of a live instance, each to `put`. The clip `clip` cuts them where
// it is not EMBED_NULL
static void live_picture(const SceneView *view, const SceneLive *instance, const LiveBone *bones, unsigned int slot,
                         const Reddo2dLiveJoint *joint, const SceneClip *clip, SceneTrianglePut put, void *context)
{
    const Reddo2dLive *const live = instance->live;
    const Reddo2dLivePicture *const picture = &live->pictures[joint->first];
    const LiveBody body = live_body(view, instance, live->bodies[slot]);
    const LiveOffsets offsets = live_offsets(view, instance, slot);
    for (unsigned int first = 0u; (first + 2u) < picture->indexes; first += 3u)
    {
        SceneTriangle triangle = {.picture = picture,
                                  .light = joint->light,
                                  .dark = joint->dark,
                                  .slot = slot,
                                  .body = {body.x, body.y, body.tip_x, body.tip_y},
                                  .held = body.held,
                                  .clip = clip,
                                  .last = (first + 5u) >= picture->indexes};
        for (unsigned int at = 0u; at < 3u; at += 1u)
        {
            const embed_u32 vertex = live->indexes[picture->index + first + at];
            const Reddo2dLiveTexel *const texel = &live->texels[picture->texel + vertex];
            live_vertex_placed(live, bones, &offsets, &live->vertices[picture->vertex + vertex], triangle.corners[at]);
            // a double holds a value in 16.16 whole
            triangle.texels[at][0] = (double)texel->x / (double)SCENE_WHOLE;
            triangle.texels[at][1] = (double)texel->y / (double)SCENE_WHOLE;
        }
        put(context, &triangle);
    }
}

SceneLive scene_live_made(const SceneView *view, unsigned int row, unsigned int sprite, embed_i32 x, embed_i32 y)
{
    const Reddo2dWorld *const world = view->world;
    const Reddo2dScene *const scene = view->scene;
    const unsigned int before = world->sprite_previous[row];
    const unsigned int start = world->blend_sprite[row];
    const embed_i32 left = world->blend_ticks[row];
    const int same = (before < scene->sprites_count) && (scene->live[before] == scene->live[sprite]);
    const int blends = (left > 0) && (start < scene->sprites_count) && (scene->live[start] == scene->live[sprite]);
    const unsigned int held = world->ragdoll[row];
    const PhysicsRagdoll *const ragdoll = ((held != REDDO2D_NONE) && (world->ragdoll_live[held] == scene->live[sprite]))
                                              ? &world->ragdolls[held]
                                              : EMBED_NULL;
    const ScenePose after = live_pose(scene, sprite, world->image_index[row]);
    const embed_i32 across = (world->image_xscale[row] < 0) ? -1 : 1;
    const embed_i32 down = (world->image_yscale[row] < 0) ? -1 : 1;
    // the scales and the turn of an instance with no ragdoll, and the signs alone of one with a ragdoll
    const embed_i64 xscale = (ragdoll == EMBED_NULL) ? world->image_xscale[row] : (across * SCENE_WHOLE);
    const embed_i64 yscale = (ragdoll == EMBED_NULL) ? world->image_yscale[row] : (down * SCENE_WHOLE);
    const embed_i64 cosine = (ragdoll == EMBED_NULL) ? world->turn_cosine[row] : SCENE_WHOLE;
    const embed_i64 sine = (ragdoll == EMBED_NULL) ? world->turn_sine[row] : 0;
    const embed_i64 rise_cosine = (ragdoll == EMBED_NULL) ? world->rise_cosine[row] : SCENE_WHOLE;
    const embed_i64 rise_sine = (ragdoll == EMBED_NULL) ? world->rise_sine[row] : 0;
    const embed_i64 wide = across * xscale;
    const embed_i64 high = down * yscale;
    return (SceneLive){
        x,
        y,
        across,
        down,
        {(xscale * cosine) / SCENE_WHOLE, (yscale * rise_sine) / SCENE_WHOLE, -(xscale * sine) / SCENE_WHOLE,
         (yscale * rise_cosine) / SCENE_WHOLE},
        ((wide == 0) || (high == 0)) ? 0 : ((wide > high) ? wide : high),
        scene->live[sprite],
        same ? live_pose(scene, before, world->image_index_previous[row]) : after,
        after,
        blends ? live_pose(scene, start, world->blend_index[row]) : after,
        blends ? ((((REDDO2D_BLEND_TICKS - left) * SCENE_WHOLE) + view->alpha) / REDDO2D_BLEND_TICKS) : SCENE_WHOLE,
        ragdoll,
    };
}

void scene_live_walked(const SceneView *view, const SceneLive *instance, SceneCapsulePut put,
                       SceneTrianglePut triangle_put, void *context)
{
    const Reddo2dLive *const live = instance->live;
    LiveBone bones[REDDO2D_BONES];
    for (unsigned int bone = 0u; (instance->size != 0) && (bone < live->counts.bones); bone += 1u)
    {
        bones[bone] = live_bone_placed(view, instance, bone);
    }
    const unsigned char *const order = &live->order[(embed_word)instance->after.from * live->slots];
    // a clip goes from its slot to its end, and a clip inside it cuts nothing, as in Spine
    SceneClip clip;
    unsigned int clip_end = REDDO2D_NONE;
    for (unsigned int place = 0u; (instance->size != 0) && (place < live->slots); place += 1u)
    {
        const Reddo2dLiveJoint *const joint =
            &live->joints[((embed_word)instance->after.from * live->slots) + order[place]];
        // A clip ends at its end slot before the clip of that slot starts. A clip with its own slot as its end goes on
        const int clips = joint->count == REDDO2D_LIVE_CLIPPED;
        clip_end = (clips && (order[place] == clip_end)) ? REDDO2D_NONE : clip_end;
        if (clips)
        {
            const Reddo2dLiveClip *const read = &live->clips[joint->first];
            if (clip_end == REDDO2D_NONE)
            {
                live_clip(view, instance, bones, order[place], read, &clip);
                clip_end = read->end_slot;
            }
        }
        else if (joint->count == REDDO2D_LIVE_PICTURED)
        {
            live_picture(view, instance, bones, order[place], joint, (clip_end != REDDO2D_NONE) ? &clip : EMBED_NULL,
                         triangle_put, context);
        }
        else if (joint->count != 0u)
        {
            live_joint(view, instance, bones, order[place], joint, put, context);
        }
        clip_end = (!clips && (order[place] == clip_end)) ? REDDO2D_NONE : clip_end;
    }
}

void scene_live_point(const SceneView *view, const SceneLive *instance, unsigned int point, embed_i32 place[2])
{
    const PhysicsRagdoll *const ragdoll = instance->ragdoll;
    if ((ragdoll != EMBED_NULL) && (point < ragdoll->count))
    {
        place[0] = live_ragdoll_point(view, ragdoll, point, 0);
        place[1] = live_ragdoll_point(view, ragdoll, point, 1);
        return;
    }
    embed_i64 turned[2];
    live_pose_point(view, instance, point, turned);
    place[0] = live_kept(instance->x + turned[0]);
    place[1] = live_kept(instance->y + turned[1]);
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// bake_live.c: the tables of a live skeleton (live.h). The capsules of each attachment come once, through the place
// of its keys, into the units of its bone. A curve goes into REDDO2D_LIVE_STEPS lines at even steps of its time.
//
// Each frame then keeps the joint of each `slot` of its pose and its draw order. A joint keeps the matrix of its bone
// from the root of the frame, in the units of the skeleton. The scale of the bake does not touch it.
//
// An image gives a capsule for each run of pixels of one color in a row, and a mesh can move them (bake_live_warp.c).
// The ragdoll takes it as one circle instead, in the middle of the image. Thus the end of a head is its middle, and no
// pixel of its hair.
//
// The rig of the ragdoll comes once, from the bones that draw. Each frame then keeps the place of each point of the rig
// and the length of each link
#include "bake_internal.h"
#include "base/arith/arith.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"

// the distance in the units of the skeleton inside which the origin of a bone shares the point of its parent
#define LIVE_NEAR 4.0
// the square of the steps of a game in one second
#define LIVE_STEPS_SQUARE 3600.0
// The radius of the run of a row of pixels, in pixels. It goes past the half of a pixel, as the round ends of two runs
// leave a gap between them where they only touch
#define LIVE_PIXEL_RADIUS 0.75f

// a value of the units of the skeleton in 16.16, rounded
static embed_i32 live_fixed(float value)
{
    // a place or a scale of a skeleton is far inside the 16 bits of a whole part of 16.16
    return (embed_i32)arith_round_whole_f32(value * 65536.0f);
}

// The color 0xRRGGBBAA of a shape as BGRA multiplied by its alpha, each channel rounded as the compositor rounds it.
// The red and the blue go in the two 16-bit lanes of one word, and the green goes alone
embed_u32 bake_live_color(embed_u32 color)
{
    const embed_u32 alpha = color & 0xffu;
    const embed_u32 sides = (((color >> 8u) & 0x00ff00ffu) * alpha) + 0x00800080u;
    const embed_u32 green = (((color >> 16u) & 0xffu) * alpha) + 128u;
    return (alpha << 24u) | (((sides + ((sides >> 8u) & 0x00ff00ffu)) >> 8u) & 0x00ff00ffu) |
           (((green + (green >> 8u)) >> 8u) << 8u);
}

// The capsule from x0, y0 to x1, y1 of the radius `radius` and the color `color`, through the place `local` of the
// attachment, into `capsule`
static void live_capsule_put(Reddo2dLiveCapsule *capsule, const VectorTransform *local, const float *ends, float radius,
                             embed_u32 color)
{
    const float scale =
        arith_root_f32(arith_abs_f32((local->scale_x * local->scale_y) - (local->skew_x * local->skew_y)));
    capsule->x0 = live_fixed((local->scale_x * ends[0]) + (local->skew_x * ends[1]) + local->move_x);
    capsule->y0 = live_fixed((local->skew_y * ends[0]) + (local->scale_y * ends[1]) + local->move_y);
    capsule->x1 = live_fixed((local->scale_x * ends[2]) + (local->skew_x * ends[3]) + local->move_x);
    capsule->y1 = live_fixed((local->skew_y * ends[2]) + (local->scale_y * ends[3]) + local->move_y);
    capsule->radius = live_fixed(radius * scale);
    capsule->color = color;
}

// The point of the curve `number` at the time `time`: a quad of three points, or a cubic of four, into `point`
static void live_curve_point(const float *number, unsigned int cubic, float time, float *point)
{
    const float rest = 1.0f - time;
    const float quad[3] = {rest * rest, 2.0f * rest * time, time * time};
    const float cube[4] = {rest * rest * rest, 3.0f * rest * rest * time, 3.0f * rest * time * time,
                           time * time * time};
    const float *const weight = (cubic != 0u) ? cube : quad;
    const unsigned int points = (cubic != 0u) ? 4u : 3u;
    point[0] = 0.0f;
    point[1] = 0.0f;
    for (unsigned int at = 0u; at < points; at += 1u)
    {
        point[0] += weight[at] * number[2u * at];
        point[1] += weight[at] * number[(2u * at) + 1u];
    }
}

// The capsules of the stroke `shape` from `capsules`, through the place `local`. The answer is their count, as
// reddo2d_live_counted counts them
static unsigned int live_shape_made(Reddo2dLiveCapsule *capsules, const Reddo2dShape *shape,
                                    const VectorTransform *local)
{
    const float *const number = shape->number;
    const embed_u32 color = bake_live_color(shape->color);
    const float pen = shape->stroke * 0.5f;
    switch (shape->kind)
    {
    case REDDO2D_SHAPE_LINE: {
        live_capsule_put(capsules, local, number, pen, color);
        return (shape->stroke > 0.0f) ? 1u : 0u;
    }
    case REDDO2D_SHAPE_QUAD:
    case REDDO2D_SHAPE_CUBIC: {
        const unsigned int cubic = (shape->kind == REDDO2D_SHAPE_CUBIC) ? 1u : 0u;
        float ends[4] = {number[0], number[1], 0.0f, 0.0f};
        for (unsigned int step = 1u; step <= REDDO2D_LIVE_STEPS; step += 1u)
        {
            // a step of a curve is a small whole number
            live_curve_point(number, cubic, (float)step / (float)REDDO2D_LIVE_STEPS, &ends[2]);
            live_capsule_put(&capsules[step - 1u], local, ends, pen, color);
            ends[0] = ends[2];
            ends[1] = ends[3];
        }
        return REDDO2D_LIVE_STEPS;
    }
    default: {
        const float ends[4] = {number[0], number[1], number[0], number[1]};
        live_capsule_put(capsules, local, ends, (shape->kind == REDDO2D_SHAPE_DOT) ? pen : number[2], color);
        return 1u;
    }
    }
}

unsigned int bake_live_image(Reddo2dLiveCapsule *capsules, const Raster *image, const float *size,
                             const VectorTransform *local)
{
    // a side of an image that plays live is REDDO2D_LIVE_SIDE pixels at most
    const float pixel = size[0] / (float)image->width;
    unsigned int count = 0u;
    for (unsigned int y = 0u; y < image->height; y += 1u)
    {
        const Color *const row = &image->pixels[(embed_word)y * image->width];
        unsigned int from = 0u;
        while (from < image->width)
        {
            unsigned int to = from + 1u;
            while ((to < image->width) && (row[to] == row[from]))
            {
                to += 1u;
            }
            if ((row[from] >> 24u) == 0u)
            {
                from = to;
                continue;
            }
            if (capsules != EMBED_NULL)
            {
                const float down = (((float)y + 0.5f) * pixel) - (0.5f * size[1]);
                const float ends[4] = {(((float)from + 0.5f) * pixel) - (0.5f * size[0]), down,
                                       (((float)to - 0.5f) * pixel) - (0.5f * size[0]), down};
                // a pixel is 0xAARRGGBB, and the color of a shape is 0xRRGGBBAA
                live_capsule_put(&capsules[count], local, ends, LIVE_PIXEL_RADIUS * pixel,
                                 bake_live_color((row[from] << 8u) | (row[from] >> 24u)));
            }
            count += 1u;
            from = to;
        }
    }
    return count;
}

// The capsules that the attachment `at` gives to the ragdoll, from the place in `first_out`. The answer is their count.
// An image gives one, `image`: the circle in the middle of it
static unsigned int live_body_capsules(const Bake *bake, unsigned int at, Reddo2dLiveCapsule *image,
                                       const Reddo2dLiveCapsule **first_out)
{
    const BakeRegion *const region = &bake->regions[at];
    if ((region->kind != BAKE_PART) && (region->kind != BAKE_MESH_PART))
    {
        *first_out = &bake->args->live->capsules[region->first_capsule];
        return region->capsules;
    }
    static const float s_middle[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    live_capsule_put(image, &region->local, s_middle, arith_min_f32(region->reach[0], region->reach[1]), 0u);
    *first_out = image;
    return 1u;
}

// A rig as its make builds it. The first three parts are the rig, the drawn bones under each bone, and the
// point at the origin of each bone. Then comes the point at the end of each drawn bone. Last come the far end of the
// capsules of each bone and its reach. The reach is how far that capsule goes with its radius, 0 for a bone that draws
// nothing.
//
// `carried` is 1 for a bone that goes with the body of its parent. `hung` is 1 for a bone that swings and
// moves a part of a mesh, such as hair
typedef struct
{
    Reddo2dLiveRig *rig;
    unsigned int below[REDDO2D_BONES];
    embed_u16 origin[REDDO2D_BONES];
    embed_u16 tip[REDDO2D_BONES];
    embed_i32 far[REDDO2D_BONES][2];
    embed_i64 reach[REDDO2D_BONES];
    unsigned char carried[REDDO2D_BONES];
    unsigned char hung[REDDO2D_BONES];
} LiveRig;

// Each bone marked that goes with the body of its parent, such as a face that glides over a head. Its origin is the
// origin of its parent, and its parent draws. No key and no constraint turns it against its parent. With points of its
// own, it swings round that origin as a limb, apart from the body that it lies on. Thus it takes no point
static void live_carried_marked(LiveRig *made, const Reddo2dSkeleton *skeleton)
{
    unsigned char turned[REDDO2D_BONES] = {0u};
    for (unsigned int at = 0u; at < skeleton->count.keys; at += 1u)
    {
        const Reddo2dKey *const key = &skeleton->keys[at];
        const int shears = (key->timeline >= REDDO2D_TIMELINE_SHEAR) && (key->timeline <= REDDO2D_TIMELINE_INHERIT);
        if ((key->timeline == REDDO2D_TIMELINE_ROTATE) || shears)
        {
            turned[REDDO2D_SKELETON_INDEX(key->target)] = 1u;
        }
    }
    for (unsigned int at = 0u; at < skeleton->count.constraints; at += 1u)
    {
        const Reddo2dConstraint *const constraint = &skeleton->constraints[at];
        // the links of a slider are no bones, and its animation has keys of its own
        const unsigned int links = (constraint->kind == REDDO2D_CONSTRAINT_SLIDER) ? 0u : constraint->links;
        for (unsigned int link = 0u; link < links; link += 1u)
        {
            turned[REDDO2D_SKELETON_INDEX(skeleton->links[constraint->first_link + link])] = 1u;
        }
    }
    // a bone comes after its parent
    for (unsigned int bone = 0u; bone < skeleton->count.bones; bone += 1u)
    {
        const Reddo2dBone *const read = &skeleton->bones[bone];
        const unsigned int parent = read->parent;
        const double across = read->value[REDDO2D_BONE_X];
        const double down = read->value[REDDO2D_BONE_Y];
        const int near = ((across * across) + (down * down)) < (LIVE_NEAR * LIVE_NEAR);
        if ((parent == REDDO2D_NONE) || (parent > bone) || !near || (turned[bone] != 0u) ||
            ((made->reach[parent] == 0) && (made->carried[parent] == 0u)))
        {
            continue;
        }
        made->carried[bone] = 1u;
        made->reach[bone] = 0;
    }
}

// A point of the rig on `bone` at `x`, `y` of the bone, linked to `parent`. The answer is its place.
// A bone gives a point at its origin and one at its end at most, and thus the rig has room for each
static unsigned int live_point_put(LiveRig *made, unsigned int bone, embed_i32 x, embed_i32 y, unsigned int parent)
{
    Reddo2dLiveRig *const rig = made->rig;
    const unsigned int at = rig->points;
    // a bone is below 256, which a byte holds, and a point is below 65536
    rig->bone[at] = (unsigned char)bone;
    rig->parent[at] = (embed_u16)parent;
    rig->local[at][0] = x;
    rig->local[at][1] = y;
    rig->points = at + 1u;
    return at;
}

// Whether the attachment `at` is a part of the body. The body is what the setup pose draws. Another attachment of a
// `slot`, such as an open hand in place of a fist, changes the drawing and not the body. A `slot` with no attachment in
// the setup pose gives each of its own
static embed_bool live_bodied(const Reddo2dSkeleton *skeleton, unsigned int at)
{
    const char *const setup = skeleton->slots[skeleton->attachments[at].slot].attachment;
    const char *const own = skeleton->attachments[at].name;
    return (setup[0] == '\0') ||
           EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = own, .other = setup, .cap = REDDO2D_CHAIN_BYTES);
}

// The end at `x`, `y` of `bone` with the radius `radius` kept as the far end of the bone, where it goes further out. An
// end at the origin of the bone is no far end
static void live_end_far_kept(LiveRig *made, unsigned int bone, embed_i32 x, embed_i32 y, embed_i32 radius)
{
    const embed_i64 square = ((embed_i64)x * x) + ((embed_i64)y * y);
    // the root of a square of 63 bits has 32 bits, and a radius has 31
    const embed_i64 reach = (square == 0) ? 0 : ((embed_i64)arith_root_whole((embed_u64)square) + radius);
    const int further = reach > made->reach[bone];
    made->reach[bone] = further ? reach : made->reach[bone];
    made->far[bone][0] = further ? x : made->far[bone][0];
    made->far[bone][1] = further ? y : made->far[bone][1];
}

// An end of a capsule that a mesh moves, on the bone with its largest share. It has the bone, the place on it, and the
// radius of the capsule
typedef struct
{
    unsigned int bone;
    embed_i32 x;
    embed_i32 y;
    embed_i32 radius;
} LiveHeld;

// The vertex of the end `end` of `region`, or EMBED_NULL past the last one and for a region that no mesh moves. The
// ends are those of its capsules, or the vertices of its picture
static const Reddo2dLiveVertex *live_end_vertex(const Reddo2dLive *live, const BakeRegion *region, unsigned int end)
{
    const int meshed = region->kind == BAKE_MESH_PART;
    const Reddo2dLivePicture *const picture =
        (meshed && (region->picture != 0u)) ? &live->pictures[region->picture - 1u] : EMBED_NULL;
    if (picture != EMBED_NULL)
    {
        return (end < picture->vertices) ? &live->vertices[picture->vertex + end] : EMBED_NULL;
    }
    if (!meshed || (end >= (2u * region->capsules)))
    {
        return EMBED_NULL;
    }
    const Reddo2dLiveCapsule *const capsule = &live->capsules[region->first_capsule + (end / 2u)];
    return &live->vertices[(((end % 2u) == 0u) ? capsule->from : capsule->to) - 1u];
}

// The end `end` among those of the capsules of the attachment `at`, into `held`. The answer is 1, or 0 past the last
// one and for an attachment that no mesh moves
static int live_held_found(const Bake *bake, unsigned int at, unsigned int end, LiveHeld *held)
{
    const BakeRegion *const region = &bake->regions[at];
    const Reddo2dLive *const live = bake->args->live;
    const Reddo2dLiveVertex *const vertex = live_end_vertex(live, region, end);
    if (vertex == EMBED_NULL)
    {
        return 0;
    }
    const embed_i32 radius = (region->picture != 0u) ? 0 : live->capsules[region->first_capsule + (end / 2u)].radius;
    const Reddo2dLiveWeight *most = &live->weights[vertex->first];
    for (unsigned int each = 1u; each < vertex->count; each += 1u)
    {
        const Reddo2dLiveWeight *const weight = &live->weights[vertex->first + each];
        most = (weight->share > most->share) ? weight : most;
    }
    *held = (LiveHeld){live->bones[most->bone].bone, most->x, most->y, radius};
    return 1;
}

// Each end of the capsules of the attachment `at` kept as the far end of its bone, where its capsule goes further out.
// The radius counts, as the end of a head is the skull and no thin line on it. An end at the origin of the bone is no
// far end
static void live_far_kept(LiveRig *made, const Bake *bake, unsigned int at)
{
    const Reddo2dSkeleton *const skeleton = bake->skeleton;
    const unsigned int bone = skeleton->slots[skeleton->attachments[at].slot].bone;
    Reddo2dLiveCapsule image;
    const Reddo2dLiveCapsule *capsules = EMBED_NULL;
    const unsigned int count = live_body_capsules(bake, at, &image, &capsules);
    for (unsigned int capsule = 0u; capsule < count; capsule += 1u)
    {
        live_end_far_kept(made, bone, capsules[capsule].x0, capsules[capsule].y0, capsules[capsule].radius);
        live_end_far_kept(made, bone, capsules[capsule].x1, capsules[capsule].y1, capsules[capsule].radius);
    }
    LiveHeld held;
    for (unsigned int end = 0u; live_held_found(bake, at, end, &held); end += 1u)
    {
        if (held.bone != bone)
        {
            live_end_far_kept(made, held.bone, held.x, held.y, held.radius);
        }
    }
}

// The points at the origins of the bones under `top`, the root of the drawn bones. A bone near the origin of its parent
// shares the point of its parent. The spring of a joint turns its bone by the bone above it. A bone of a pixel or two
// has no direction that holds
static void live_origins_put(LiveRig *made, const Reddo2dSkeleton *skeleton, unsigned int top)
{
    made->origin[top] = (embed_u16)live_point_put(made, top, 0, 0, REDDO2D_LIVE_NO_POINT);
    for (unsigned int bone = top + 1u; bone < skeleton->count.bones; bone += 1u)
    {
        const Reddo2dBone *const read = &skeleton->bones[bone];
        const unsigned int parent = read->parent;
        if ((parent == REDDO2D_NONE) || (made->origin[parent] == REDDO2D_LIVE_NO_POINT) || (made->below[bone] == 0u))
        {
            continue;
        }
        const double across = read->value[REDDO2D_BONE_X];
        const double down = read->value[REDDO2D_BONE_Y];
        const int shared = ((across * across) + (down * down)) < (LIVE_NEAR * LIVE_NEAR);
        // a point is below 256, which a byte holds
        made->origin[bone] =
            shared ? made->origin[parent] : (embed_u16)live_point_put(made, bone, 0, 0, made->origin[parent]);
    }
}

// Each bone marked as hung that a weight of a mesh names and that a `physics` constraint turns
static void live_hung_marked(LiveRig *made, const Reddo2dSkeleton *skeleton, const Reddo2dLive *live)
{
    for (unsigned int at = 0u; at < live->counts.bones; at += 1u)
    {
        const unsigned int bone = live->bones[at].bone;
        for (unsigned int each = 0u; each < skeleton->count.constraints; each += 1u)
        {
            const Reddo2dConstraint *const constraint = &skeleton->constraints[each];
            // a physics constraint has one bone, the first of its links
            const int turns = (live->bones[at].meshed != 0u) && (constraint->kind == REDDO2D_CONSTRAINT_PHYSICS) &&
                              (constraint->value[REDDO2D_PHYSICS_ROTATE] > 0.0) &&
                              (REDDO2D_SKELETON_INDEX(skeleton->links[constraint->first_link]) == bone);
            made->hung[bone] |= turns ? 1u : 0u;
        }
    }
}

// The point at the end of each drawn bone. It is the first point of a child bone that has its own, else a point at the
// far end of its capsules. A bone whose capsules all lie at its origin has no end. The root of hair is not the end of
// the head that it hangs on, and a hung child ends a hung bone alone
static void live_tips_put(LiveRig *made, const Reddo2dSkeleton *skeleton)
{
    for (unsigned int bone = 0u; bone < skeleton->count.bones; bone += 1u)
    {
        const unsigned int origin = made->origin[bone];
        const int drawn = (made->reach[bone] != 0) && (origin != REDDO2D_LIVE_NO_POINT);
        unsigned int tip = REDDO2D_LIVE_NO_POINT;
        for (unsigned int child = bone + 1u; drawn && (child < skeleton->count.bones); child += 1u)
        {
            const int own = (skeleton->bones[child].parent == bone) && (made->origin[child] != origin) &&
                            (made->hung[child] <= made->hung[bone]);
            tip = (own && (tip == REDDO2D_LIVE_NO_POINT)) ? made->origin[child] : tip;
        }
        tip = (drawn && (tip == REDDO2D_LIVE_NO_POINT))
                  ? live_point_put(made, bone, made->far[bone][0], made->far[bone][1], origin)
                  : tip;
        // a point is below 256, which a byte holds
        made->tip[bone] = (embed_u16)tip;
    }
}

// The radius `radius` of an end at `x`, `y` of `bone` kept on the point that the end is at, where it is the greater one
static void live_end_radius_kept(LiveRig *made, unsigned int bone, embed_i64 x, embed_i64 y, embed_i32 radius)
{
    const embed_i64 near = live_fixed((float)LIVE_NEAR);
    const embed_i64 apart_x = x - made->far[bone][0];
    const embed_i64 apart_y = y - made->far[bone][1];
    const int first = ((x * x) + (y * y)) < (near * near);
    const int last = ((apart_x * apart_x) + (apart_y * apart_y)) < (near * near);
    const unsigned int other = last ? made->tip[bone] : REDDO2D_LIVE_NO_POINT;
    const unsigned int point = first ? made->origin[bone] : other;
    if ((point != REDDO2D_LIVE_NO_POINT) && (radius > made->rig->radius[point]))
    {
        made->rig->radius[point] = radius;
    }
}

// The radius of each point: the most radius of a capsule of the attachment `at` that ends at it. An end near the origin
// of the bone is at the point of that origin. An end near the far end of the bone is at the point of that end
static void live_radius_kept(LiveRig *made, const Bake *bake, unsigned int at)
{
    const Reddo2dSkeleton *const skeleton = bake->skeleton;
    const unsigned int bone = skeleton->slots[skeleton->attachments[at].slot].bone;
    Reddo2dLiveCapsule image;
    const Reddo2dLiveCapsule *capsules = EMBED_NULL;
    const unsigned int count = live_body_capsules(bake, at, &image, &capsules);
    for (unsigned int capsule = 0u; capsule < count; capsule += 1u)
    {
        const Reddo2dLiveCapsule *const drawn = &capsules[capsule];
        live_end_radius_kept(made, bone, drawn->x0, drawn->y0, drawn->radius);
        live_end_radius_kept(made, bone, drawn->x1, drawn->y1, drawn->radius);
    }
    LiveHeld held;
    for (unsigned int end = 0u; live_held_found(bake, at, end, &held); end += 1u)
    {
        if (held.bone != bone)
        {
            live_end_radius_kept(made, held.bone, held.x, held.y, held.radius);
        }
    }
}

// The reaches of the rig, one for each `ik` constraint of 1 or 2 bones in the order of the file. The first bone and the
// end of the last bone must have points. The second bone of 2 must have a point of its own at its origin
static void live_reaches_put(LiveRig *made, const Reddo2dSkeleton *skeleton)
{
    Reddo2dLiveRig *const rig = made->rig;
    for (unsigned int at = 0u; at < skeleton->count.constraints; at += 1u)
    {
        const Reddo2dConstraint *const constraint = &skeleton->constraints[at];
        const unsigned int bones = constraint->links;
        if ((constraint->kind != REDDO2D_CONSTRAINT_IK) || (bones == 0u) || (bones > 2u))
        {
            continue;
        }
        const unsigned int *const links = &skeleton->links[constraint->first_link];
        const unsigned int first = REDDO2D_SKELETON_INDEX(links[0]);
        const unsigned int last = REDDO2D_SKELETON_INDEX(links[bones - 1u]);
        const unsigned int root = made->origin[first];
        const unsigned int joint = (bones == 2u) ? made->origin[last] : REDDO2D_LIVE_NO_POINT;
        const unsigned int end = made->tip[last];
        const int joined = (bones == 1u) || ((joint != REDDO2D_LIVE_NO_POINT) && (joint != root) && (joint != end));
        if ((root == REDDO2D_LIVE_NO_POINT) || (end == REDDO2D_LIVE_NO_POINT) || (end == root) || !joined)
        {
            continue;
        }
        Reddo2dLiveReach *const reach = &rig->reach[rig->reaches];
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = reach->bone, .src = constraint->target_name,
                   .bytes = REDDO2D_CHAIN_BYTES);
        // a point is below REDDO2D_LIVE_POINTS or REDDO2D_LIVE_NO_POINT, which 16 bits hold
        reach->root = (embed_u16)root;
        reach->joint = (embed_u16)joint;
        reach->end = (embed_u16)end;
        // a softness of a skeleton is far inside the 16 bits of a whole part of 16.16
        reach->softness = live_fixed((float)constraint->value[REDDO2D_IK_SOFTNESS]);
        reach->bend = (constraint->value[REDDO2D_IK_BEND_POSITIVE] != 0.0) ? 1 : -1;
        rig->reaches += 1u;
    }
}

// The point at the end of each bone that a `physics` constraint turns, marked loose. A bone with no point of its own at
// its end marks none. The strength and the damping of the constraint go to its point
static void live_loose_put(LiveRig *made, const Reddo2dSkeleton *skeleton)
{
    for (unsigned int at = 0u; at < skeleton->count.constraints; at += 1u)
    {
        const Reddo2dConstraint *const constraint = &skeleton->constraints[at];
        if ((constraint->kind != REDDO2D_CONSTRAINT_PHYSICS) || !(constraint->value[REDDO2D_PHYSICS_ROTATE] > 0.0))
        {
            continue;
        }
        // a physics constraint has one bone, the first of its links
        const unsigned int bone = REDDO2D_SKELETON_INDEX(skeleton->links[constraint->first_link]);
        const unsigned int tip = (bone < skeleton->count.bones) ? made->tip[bone] : REDDO2D_LIVE_NO_POINT;
        if (tip >= REDDO2D_LIVE_POINTS)
        {
            continue;
        }
        // The strength over the mass is the share of the gap in the square of a second, and a game has 60 steps in
        // each. The damping is the share of the speed that a sixtieth of a second leaves, and thus one step
        const double mass = constraint->value[REDDO2D_PHYSICS_MASS];
        const double strength = constraint->value[REDDO2D_PHYSICS_STRENGTH];
        const double share = (mass > 0.0) ? (strength / (mass * LIVE_STEPS_SQUARE)) : 1.0;
        made->rig->marks[tip] |= PHYSICS_MARK_LOOSE;
        made->rig->swing[tip] = live_fixed((float)arith_clamp(share, 0.0, 1.0));
        made->rig->drag[tip] =
            live_fixed((float)(1.0 - arith_clamp(constraint->value[REDDO2D_PHYSICS_DAMPING], 0.0, 1.0)));
    }
}

// The point at the origin of `bone` pinned to the body. The end of the bone has the mark PHYSICS_MARK_HELD, and the
// point at its origin swings on no other. The bone of the body is the first one above it whose own end is a point and
// whose origin is the parent
static void live_pin_put(LiveRig *made, const Reddo2dSkeleton *skeleton, unsigned int bone)
{
    Reddo2dLiveRig *const rig = made->rig;
    const unsigned int tip = made->tip[bone];
    const unsigned int root = made->origin[bone];
    if ((tip >= REDDO2D_LIVE_POINTS) || (root >= REDDO2D_LIVE_POINTS) ||
        ((rig->marks[tip] & PHYSICS_MARK_HELD) == 0u) || ((rig->marks[root] & PHYSICS_MARK_LOOSE) != 0u) ||
        (rig->bone[root] != bone))
    {
        return;
    }
    unsigned int above = skeleton->bones[bone].parent;
    while ((above != REDDO2D_NONE) &&
           ((made->tip[above] >= REDDO2D_LIVE_POINTS) || (made->origin[above] != rig->parent[root])))
    {
        above = skeleton->bones[above].parent;
    }
    if (above != REDDO2D_NONE)
    {
        rig->marks[root] |= PHYSICS_MARK_PINNED;
        rig->pin_tip[root] = made->tip[above];
    }
}

// The body of `bone` in the rig `made`: that of the first bone above it that no parent carries. A rig that is not
// `whole` has no body
static Reddo2dLiveBody live_body_of(const LiveRig *made, const Reddo2dSkeleton *skeleton, unsigned int bone, int whole)
{
    while (made->carried[bone] != 0u)
    {
        bone = skeleton->bones[bone].parent;
    }
    return (Reddo2dLiveBody){whole ? made->origin[bone] : REDDO2D_LIVE_NO_POINT,
                             whole ? made->tip[bone] : REDDO2D_LIVE_NO_POINT};
}

// The rig of the ragdoll of the skeleton, and the body of each `slot`. The root of the drawn bones is the last bone in
// the order of the bones that holds each drawn bone below it. A parent after its child gives a rig of 0 points.
//
// The cell of the tables has room for the most points of the skeleton. The call then lays it again at the points of the
// rig, before a frame puts its places
static void live_rig_made(const Bake *bake)
{
    const Reddo2dSkeleton *const skeleton = bake->skeleton;
    Reddo2dLive *const live = bake->args->live;
    LiveRig made = {.rig = live->rig};
    *live->rig = (Reddo2dLiveRig){0};
    EMBED_CALL(memor.set, MemoriaCfg, .dst = made.origin, .val = 0xffu, .bytes = EMBED_SIZEOF(made.origin));
    EMBED_CALL(memor.set, MemoriaCfg, .dst = made.tip, .val = 0xffu, .bytes = EMBED_SIZEOF(made.tip));
    for (unsigned int at = 0u; at < skeleton->count.attachments; at += 1u)
    {
        if (live_bodied(skeleton, at))
        {
            live_far_kept(&made, bake, at);
        }
    }
    live_carried_marked(&made, skeleton);
    unsigned int drawn = 0u;
    int ordered = 1;
    for (unsigned int bone = skeleton->count.bones; bone > 0u; bone -= 1u)
    {
        const unsigned int at = bone - 1u;
        const unsigned int parent = skeleton->bones[at].parent;
        const unsigned int mark = (made.reach[at] != 0) ? 1u : 0u;
        made.below[at] += mark;
        drawn += mark;
        ordered &= (parent == REDDO2D_NONE) || (parent < at);
        if ((parent != REDDO2D_NONE) && (parent < at))
        {
            made.below[parent] += made.below[at];
        }
    }
    unsigned int top = REDDO2D_NONE;
    for (unsigned int bone = 0u; bone < skeleton->count.bones; bone += 1u)
    {
        top = (made.below[bone] == drawn) ? bone : top;
    }
    const int rigged = (drawn != 0u) && ordered && (top != REDDO2D_NONE);
    if (rigged)
    {
        live_hung_marked(&made, skeleton, live);
        live_origins_put(&made, skeleton, top);
        live_tips_put(&made, skeleton);
        for (unsigned int at = 0u; at < skeleton->count.attachments; at += 1u)
        {
            const unsigned int bone = skeleton->slots[skeleton->attachments[at].slot].bone;
            if (live_bodied(skeleton, at) && (made.carried[bone] == 0u))
            {
                live_radius_kept(&made, bake, at);
            }
        }
        live_reaches_put(&made, skeleton);
        live_loose_put(&made, skeleton);
        for (unsigned int at = 0u; at < live->counts.bones; at += 1u)
        {
            const unsigned int tip = made.tip[live->bones[at].bone];
            const int swings = (live->bones[at].meshed != 0u) && (tip < REDDO2D_LIVE_POINTS) &&
                               ((live->rig->marks[tip] & PHYSICS_MARK_LOOSE) != 0u);
            live->rig->marks[swings ? tip : 0u] |= swings ? PHYSICS_MARK_HELD : 0u;
        }
        for (unsigned int at = 0u; at < live->counts.bones; at += 1u)
        {
            if (live->bones[at].meshed != 0u)
            {
                live_pin_put(&made, skeleton, live->bones[at].bone);
            }
        }
    }
    for (unsigned int slot = 0u; slot < skeleton->count.slots; slot += 1u)
    {
        live->bodies[slot] = live_body_of(&made, skeleton, skeleton->slots[slot].bone, rigged);
    }
    for (unsigned int at = 0u; at < live->counts.bones; at += 1u)
    {
        live->bones[at].body = live_body_of(&made, skeleton, live->bones[at].bone, rigged);
    }
    Reddo2dLiveCounts counts = live->counts;
    counts.points = live->rig->points;
    EMBED_CALL(reddo2d_live.laid, Reddo2dLiveCfg, .counts_read = &counts, .live = live, .cell = live->capsules);
}

// The warp of the image of the record `at` of `bake`, a region or a mesh, with no tables and no counts. `deformed` has
// the marks of the slots with a deform key
static BakeWarp live_warp(const Bake *bake, const unsigned char *deformed, unsigned int at)
{
    const Reddo2dAttachment *const attachment = bake_attachment_of(bake, at);
    const int mesh = bake->regions[at].kind == BAKE_MESH_PART;
    const int clip = attachment->type == REDDO2D_ATTACHMENT_CLIPPING;
    return (BakeWarp){.skeleton = bake->skeleton,
                      .mesh = mesh ? bake_mesh_held(bake->skeleton, attachment) : attachment,
                      .bone = bake->skeleton->slots[attachment->slot].bone,
                      .image = &bake->regions[at].image,
                      .bends = (mesh || clip) && bake_live_bends(bake->skeleton, deformed, attachment),
                      .mark = mesh ? BAKE_WEIGHED_MESH : BAKE_WEIGHED_REGION,
                      .pictured = bake->regions[at].pictured != 0u,
                      .page = {bake->regions[at].page_x, bake->regions[at].page_y}};
}

// whether the record `at` of `bake` is a clip
static int live_clip_is(const Bake *bake, unsigned int at)
{
    return bake_attachment_of(bake, at)->type == REDDO2D_ATTACHMENT_CLIPPING;
}

// whether the record `at` of `bake` has vertices in the tables: a mesh, a picture or a clip
static int live_warped(const Bake *bake, unsigned int at)
{
    const BakeRegion *const region = &bake->regions[at];
    return (region->kind == BAKE_MESH_PART) || (region->pictured != 0u) || live_clip_is(bake, at);
}

// The image of the record `at` of `bake`, which a mesh moves or which is a picture, through the warp `warp`. A clip
// puts its polygon
static void live_image_put(const Bake *bake, unsigned int at, const BakeWarp *warp)
{
    const BakeRegion *const region = &bake->regions[at];
    if (region->kind == BAKE_MESH_PART)
    {
        bake_live_warped(warp);
        return;
    }
    if (live_clip_is(bake, at))
    {
        bake_live_clip_put(warp);
        return;
    }
    const float size[2] = {2.0f * region->reach[0], 2.0f * region->reach[1]};
    bake_live_region_put(warp, size, &region->local);
}

// The bones that the meshes and the pictures of a live skeleton name, in the order of the bones of the skeleton. The
// place of each goes into `places`
static void live_bones_put(const Bake *bake, const unsigned char *deformed, unsigned int *places)
{
    Reddo2dLiveCounts counts = {0};
    unsigned char weighed[REDDO2D_BONES] = {0u};
    for (unsigned int at = 0u; at < bake->records; at += 1u)
    {
        if (live_warped(bake, at))
        {
            BakeWarp warp = live_warp(bake, deformed, at);
            warp.counts = &counts;
            warp.weighed = weighed;
            live_image_put(bake, at, &warp);
        }
    }
    unsigned int count = 0u;
    for (unsigned int bone = 0u; bone < bake->skeleton->count.bones; bone += 1u)
    {
        places[bone] = count;
        if (weighed[bone] != 0u)
        {
            bake->args->live->bones[count] =
                (Reddo2dLiveBone){.bone = bone, .meshed = ((weighed[bone] & BAKE_WEIGHED_MESH) != 0u) ? 1u : 0u};
            count += 1u;
        }
    }
}

// The ends of the capsules of the mesh of `region` in the units of the bone of its `slot` in the setup pose, and their
// radius. A picture has no capsule, and its vertices give the box of the image alone. The radius is that of a pixel,
// whose side is the mean side over the mesh. The ragdoll takes the image as one circle in the middle of the box of its
// ends
static void live_warp_placed(const Bake *bake, BakeRegion *region, unsigned int bone)
{
    const Reddo2dLive *const live = bake->args->live;
    const Reddo2dPoseBone *const own = &bake->pose.bones[bone];
    const float turn = (own->a * own->d) - (own->b * own->c);
    float box[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    const Reddo2dLiveVertex *vertex = live_end_vertex(live, region, 0u);
    for (unsigned int end = 0u; vertex != EMBED_NULL; end += 1u)
    {
        float world[2] = {-own->world_x, -own->world_y};
        for (unsigned int each = vertex->first; each < (vertex->first + vertex->count); each += 1u)
        {
            const Reddo2dLiveWeight *const weight = &live->weights[each];
            const Reddo2dPoseBone *const held = &bake->pose.bones[live->bones[weight->bone].bone];
            // a value in 16.16 of a skeleton holds in a float close enough for its draw
            const float x = (float)weight->x / 65536.0f;
            const float y = (float)weight->y / 65536.0f;
            const float share = (float)weight->share / 65536.0f;
            world[0] += share * ((held->a * x) + (held->b * y) + held->world_x);
            world[1] += share * ((held->c * x) + (held->d * y) + held->world_y);
        }
        const float x = (turn != 0.0f) ? (((own->d * world[0]) - (own->b * world[1])) / turn) : 0.0f;
        const float y = (turn != 0.0f) ? (((own->a * world[1]) - (own->c * world[0])) / turn) : 0.0f;
        box[0] = ((end == 0u) || (x < box[0])) ? x : box[0];
        box[1] = ((end == 0u) || (y < box[1])) ? y : box[1];
        box[2] = ((end == 0u) || (x > box[2])) ? x : box[2];
        box[3] = ((end == 0u) || (y > box[3])) ? y : box[3];
        if (region->picture == 0u)
        {
            Reddo2dLiveCapsule *const capsule = &live->capsules[region->first_capsule + (end / 2u)];
            embed_i32 *const put = ((end % 2u) == 0u) ? &capsule->x0 : &capsule->x1;
            embed_i32 *const down = ((end % 2u) == 0u) ? &capsule->y0 : &capsule->y1;
            *put = live_fixed(x);
            *down = live_fixed(y);
        }
        vertex = live_end_vertex(live, region, end + 1u);
    }
    region->local = (VectorTransform){
        .scale_x = 1.0f, .scale_y = 1.0f, .move_x = 0.5f * (box[0] + box[2]), .move_y = 0.5f * (box[1] + box[3])};
    region->reach[0] = 0.5f * (box[2] - box[0]);
    region->reach[1] = 0.5f * (box[3] - box[1]);
    // the ends go from the middle of the first pixel to the middle of the last one
    const float across = (region->image.width > 1u) ? ((box[2] - box[0]) / (float)(region->image.width - 1u)) : 1.0f;
    for (unsigned int at = 0u; at < region->capsules; at += 1u)
    {
        live->capsules[region->first_capsule + at].radius = live_fixed(LIVE_PIXEL_RADIUS * across);
    }
}

// each record of `bake` marked whose image a live skeleton draws as a picture
static void live_pictures_marked(const Bake *bake)
{
    const Reddo2dBakeCfg *const args = bake->args;
    unsigned char uneven[REDDO2D_BONES] = {0u};
    bake_live_uneven_marked(bake->skeleton, uneven);
    for (unsigned int at = 0u; at < bake->records; at += 1u)
    {
        BakeRegion *const region = &bake->regions[at];
        const int imaged = (region->kind == BAKE_PART) || (region->kind == BAKE_MESH_PART);
        const int pictured = imaged && bake_live_pictured(bake->skeleton, uneven, bake_attachment_of(bake, at),
                                                          args->rasters[args->parts_read[region->source].file],
                                                          args->live->counts.alone);
        region->pictured = pictured ? 1u : 0u;
    }
}

unsigned int bake_live_made(Bake *bake)
{
    live_pictures_marked(bake);
    const unsigned int placed = bake_live_pictures_placed(bake);
    if (placed != REDDO2D_READ)
    {
        return placed;
    }
    unsigned int places[REDDO2D_BONES] = {0u};
    unsigned char weighed[REDDO2D_BONES] = {0u};
    Reddo2dLiveCounts warped = {0};
    unsigned char deformed[REDDO2D_SLOTS] = {0u};
    bake_live_deformed(bake->skeleton, deformed);
    (void)bake_live_offsets(bake->skeleton, deformed, bake->args->live->offset_place);
    live_bones_put(bake, deformed, places);
    // the setup pose in the world, which the meshes read. Each lane makes its own pose after this
    bake_pose_stepped(bake, REDDO2D_NONE, 0.0);
    const Reddo2dSkeleton *const skeleton = bake->skeleton;
    Reddo2dLive *const live = bake->args->live;
    unsigned int capsules = 0u;
    for (unsigned int at = 0u; at < bake->records; at += 1u)
    {
        const Reddo2dAttachment *const attachment = bake_attachment_of(bake, at);
        BakeRegion *const region = &bake->regions[at];
        region->first_capsule = capsules;
        if ((region->kind == BAKE_PART) && (region->pictured == 0u))
        {
            const float size[2] = {2.0f * region->reach[0], 2.0f * region->reach[1]};
            capsules +=
                bake_live_image(&live->capsules[capsules],
                                bake->args->rasters[bake->args->parts_read[region->source].file], size, &region->local);
        }
        const unsigned int shapes = (region->kind == BAKE_SHAPES) ? attachment->shapes : 0u;
        for (unsigned int shape = 0u; shape < shapes; shape += 1u)
        {
            capsules += live_shape_made(&live->capsules[capsules], &skeleton->shapes[attachment->first_shape + shape],
                                        &region->local);
        }
        if (live_warped(bake, at))
        {
            BakeWarp warp = live_warp(bake, deformed, at);
            warp.live = live;
            warp.places = places;
            warp.counts = &warped;
            warp.weighed = weighed;
            warped.capsules = capsules;
            live_image_put(bake, at, &warp);
            region->picture = (region->pictured != 0u) ? warped.pictures : 0u;
            region->clip = (live_clip_is(bake, at) && (attachment->vertices >= 3u)) ? warped.clips : 0u;
            capsules = warped.capsules;
        }
        region->capsules = capsules - region->first_capsule;
        if (region->kind == BAKE_MESH_PART)
        {
            live_warp_placed(bake, region, skeleton->slots[attachment->slot].bone);
        }
    }
    live_rig_made(bake);
    return REDDO2D_READ;
}

// The place of each point of the rig in the frame `frame`, from the root of the frame. Then the length of the link of
// each point to its parent, 0 for the root. The first frame also marks each upright point
static void live_points_posed(const Bake *bake, unsigned int frame)
{
    const Reddo2dLive *const live = bake->args->live;
    Reddo2dLiveRig *const rig = live->rig;
    embed_i32 *const targets = &live->targets[(embed_word)frame * rig->points * 2u];
    embed_i32 *const rests = &live->rests[(embed_word)frame * rig->points];
    float place[REDDO2D_LIVE_POINTS][2];
    for (unsigned int at = 0u; at < rig->points; at += 1u)
    {
        const Reddo2dPoseBone *const bone = &bake->pose.bones[rig->bone[at]];
        const float x = (float)rig->local[at][0] / 65536.0f;
        const float y = (float)rig->local[at][1] / 65536.0f;
        place[at][0] = (bone->a * x) + (bone->b * y) + bone->world_x - bake->pose.x;
        place[at][1] = (bone->c * x) + (bone->d * y) + bone->world_y - bake->pose.y;
        const unsigned int parent = (rig->parent[at] < at) ? rig->parent[at] : at;
        const float across = place[at][0] - place[parent][0];
        const float down = place[at][1] - place[parent][1];
        targets[2u * at] = live_fixed(place[at][0]);
        targets[(2u * at) + 1u] = live_fixed(place[at][1]);
        rests[at] = live_fixed(arith_root_f32((across * across) + (down * down)));
        if (frame == 0u)
        {
            // the lane of the first frame alone writes the upright points
            const int jointed = parent != at;
            const int above = jointed && ((rig->parent[parent] >= parent) || (rig->upright[parent] != 0u));
            const int swings = (rig->marks[at] & PHYSICS_MARK_LOOSE) != 0u;
            const int up = (down < 0.0f) && (-down > arith_abs_f32(across)) && !swings;
            rig->upright[at] = (unsigned char)(above && up);
        }
    }
}

void bake_live_posed(Bake *bake, unsigned int frame)
{
    const Reddo2dSkeleton *const skeleton = bake->skeleton;
    Reddo2dLive *const live = bake->args->live;
    Reddo2dLiveJoint *const joints = &live->joints[(embed_word)frame * live->slots];
    unsigned char *const order = &live->order[(embed_word)frame * live->slots];
    for (unsigned int place = 0u; place < skeleton->count.slots; place += 1u)
    {
        const unsigned int slot = bake->pose.order[place];
        const unsigned int at = bake->pose.slots[slot].attachment;
        const Reddo2dPoseBone *const bone = &bake->pose.bones[skeleton->slots[slot].bone];
        const BakeRegion *const region =
            (at == REDDO2D_NONE) ? EMBED_NULL : &bake->regions[bake_record_shown(bake, slot)];
        Reddo2dLiveJoint *const joint = &joints[slot];
        // the place of a `slot` is below REDDO2D_SLOTS, which a byte holds
        order[place] = (unsigned char)slot;
        joint->first = (region == EMBED_NULL) ? 0u : region->first_capsule;
        joint->count = (region == EMBED_NULL) ? 0u : region->capsules;
        if ((region != EMBED_NULL) && (region->picture != 0u))
        {
            joint->first = region->picture - 1u;
            joint->count = REDDO2D_LIVE_PICTURED;
        }
        if ((region != EMBED_NULL) && (region->clip != 0u))
        {
            joint->first = region->clip - 1u;
            joint->count = REDDO2D_LIVE_CLIPPED;
        }
        joint->matrix[0] = live_fixed(bone->a);
        joint->matrix[1] = live_fixed(bone->b);
        joint->matrix[2] = live_fixed(bone->c);
        joint->matrix[3] = live_fixed(bone->d);
        joint->matrix[4] = live_fixed(bone->world_x - bake->pose.x);
        joint->matrix[5] = live_fixed(bone->world_y - bake->pose.y);
        joint->pen = live_fixed(arith_root_f32(arith_abs_f32((bone->a * bone->d) - (bone->b * bone->c))));
        joint->light = (region == EMBED_NULL) ? 0u : bake_light(&bake->pose.slots[slot], &skeleton->attachments[at]);
        // the blend code of a `slot` is a whole number from 0 to 3
        joint->dark =
            bake_dark(&bake->pose.slots[slot]) | ((embed_u32)skeleton->slots[slot].value[REDDO2D_SLOT_BLEND] << 24u);
    }
    bake_live_matrices_put(bake, frame);
    bake_live_offsets_put(bake, frame);
    live_points_posed(bake, frame);
}

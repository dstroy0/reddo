// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// bake_live_warp.c: the capsules of a small image that a mesh moves. An image of a region gives a capsule for each run
// of pixels of one color in a row (bake_live.c). Under a mesh, a run also ends where it leaves its triangle.
//
// Inside a triangle, the mesh moves each point by one matrix. Thus the capsule stays straight, and its two ends carry
// the whole move. An end is a vertex with weights. Its weights are those of the three corners of its triangle, mixed
// by its place in the triangle. The same bone in two corners gives one weight.
//
// Each frame keeps the matrix of each bone that a weight names, as a joint keeps the matrix of its bone.
//
// A deform key adds an offset to the place of each weight of a mesh. Each frame keeps those offsets, and an end takes
// them through the three corners of its triangle. Each corner moves by the sum of its offsets through the matrices of
// its bones, each by its weight. The end moves by the sum of the three, each by its part. Thus a mesh of a few vertices
// needs a few numbers in a frame, whatever the count of its pixels is
#include "bake_internal.h"
#include "base/arith/arith.h"
#include "memoria_operor/memoria_operor.h"

// the most bones that a corner of a mesh names (skeleton.h), and those of the three corners
#define WARP_BONES 16u
#define WARP_MIXED (3u * WARP_BONES)
// a share of a weight below this one moves nothing
#define WARP_LEAST 0.0005f

// the sums of the weights of an end: the bone of each, its share, and its place times its share
typedef struct
{
    unsigned int count;
    unsigned int bone[WARP_MIXED];
    float share[WARP_MIXED];
    float x[WARP_MIXED];
    float y[WARP_MIXED];
} WarpEnd;

// a triangle of the mesh that holds a pixel: its three corners, and the part of each at the middle of the pixel
typedef struct
{
    unsigned int corner[3];
    float part[3];
    unsigned int triangle;
} WarpPlace;

// The triangle of the mesh that holds the middle of the pixel `x`, `y` of the image, into `place`. The answer is 1, or
// 0 where no triangle holds it
static int warp_found(const BakeWarp *warp, unsigned int x, unsigned int y, WarpPlace *place)
{
    const float *const numbers = warp->skeleton->numbers;
    const Reddo2dAttachment *const mesh = warp->mesh;
    // a side of an image that plays live is REDDO2D_LIVE_SIDE pixels at most
    const float u = ((float)x + 0.5f) / (float)warp->image->width;
    const float v = ((float)y + 0.5f) / (float)warp->image->height;
    for (unsigned int first = 0u; first < mesh->triangles; first += 3u)
    {
        float corner[3][2];
        for (unsigned int at = 0u; at < 3u; at += 1u)
        {
            // the read keeps each place of a triangle a whole number below the count of the vertices
            place->corner[at] = (unsigned int)numbers[mesh->first_triangle + first + at];
            corner[at][0] = numbers[mesh->first_uv + (2u * place->corner[at])];
            corner[at][1] = numbers[mesh->first_uv + (2u * place->corner[at]) + 1u];
        }
        const float area = ((corner[1][0] - corner[0][0]) * (corner[2][1] - corner[0][1])) -
                           ((corner[1][1] - corner[0][1]) * (corner[2][0] - corner[0][0]));
        if (area == 0.0f)
        {
            continue;
        }
        place->part[1] = (((u - corner[0][0]) * (corner[2][1] - corner[0][1])) -
                          ((v - corner[0][1]) * (corner[2][0] - corner[0][0]))) /
                         area;
        place->part[2] = (((corner[1][0] - corner[0][0]) * (v - corner[0][1])) -
                          ((corner[1][1] - corner[0][1]) * (u - corner[0][0]))) /
                         area;
        place->part[0] = 1.0f - place->part[1] - place->part[2];
        place->triangle = first;
        if ((place->part[0] >= 0.0f) && (place->part[1] >= 0.0f) && (place->part[2] >= 0.0f))
        {
            return 1;
        }
    }
    return 0;
}

// the weight of `bone` at `x`, `y` of the bone with the share `share` added to `end`
static void warp_added(WarpEnd *end, unsigned int bone, float x, float y, float share)
{
    unsigned int at = 0u;
    while ((at < end->count) && (end->bone[at] != bone))
    {
        at += 1u;
    }
    if (at == end->count)
    {
        end->count += 1u;
        end->bone[at] = bone;
        end->share[at] = 0.0f;
        end->x[at] = 0.0f;
        end->y[at] = 0.0f;
    }
    end->share[at] += share;
    end->x[at] += share * x;
    end->y[at] += share * y;
}

// the weights of the vertex `vertex` of the mesh added to `end`, each times `part`
static void warp_corner_added(const BakeWarp *warp, WarpEnd *end, unsigned int vertex, float part)
{
    const Reddo2dSkeleton *const skeleton = warp->skeleton;
    const Reddo2dAttachment *const mesh = warp->mesh;
    const float *const numbers = &skeleton->numbers[mesh->first_number];
    if (mesh->weighted == 0u)
    {
        warp_added(end, warp->bone, numbers[2u * vertex], numbers[(2u * vertex) + 1u], part);
        return;
    }
    unsigned int read = 0u;
    unsigned int weight = 0u;
    for (unsigned int before = 0u; before < vertex; before += 1u)
    {
        // the count of the bones of a vertex is a whole number that the read keeps from 1 to 16
        weight += (unsigned int)numbers[read];
        read += 1u + (3u * (unsigned int)numbers[read]);
    }
    const unsigned int bones = (unsigned int)numbers[read];
    for (unsigned int each = 0u; each < bones; each += 1u)
    {
        const float *const number = &numbers[read + 1u + (3u * each)];
        warp_added(end, REDDO2D_SKELETON_INDEX(skeleton->links[mesh->first_link + weight + each]), number[0], number[1],
                   part * number[2]);
    }
}

// a value of the units of the skeleton in 16.16, rounded
static embed_i32 warp_fixed(float value)
{
    // a place of a skeleton is far inside the 16 bits of a whole part of 16.16
    return (embed_i32)arith_round_whole_f32(value * 65536.0f);
}

// The corners of the mesh of `warp` counted with their pulls, and put into the tables where the warp has them. The
// answer is the place of the first one
static embed_u32 warp_corners_put(const BakeWarp *warp)
{
    const Reddo2dSkeleton *const skeleton = warp->skeleton;
    const Reddo2dAttachment *const mesh = warp->mesh;
    const float *const numbers = &skeleton->numbers[mesh->first_number];
    Reddo2dLiveCounts *const counts = warp->counts;
    const embed_u32 base = counts->corners;
    unsigned int read = 0u;
    unsigned int offset = 0u;
    for (unsigned int vertex = 0u; vertex < mesh->vertices; vertex += 1u)
    {
        // the count of the bones of a vertex is a whole number that the read keeps from 1 to 16
        const unsigned int bones = (mesh->weighted != 0u) ? (unsigned int)numbers[read] : 1u;
        if (warp->live != EMBED_NULL)
        {
            warp->live->corners[counts->corners] = (Reddo2dLiveCorner){counts->pulls, bones, offset};
        }
        for (unsigned int each = 0u; each < bones; each += 1u)
        {
            const unsigned int bone = (mesh->weighted != 0u)
                                          ? REDDO2D_SKELETON_INDEX(skeleton->links[mesh->first_link + offset + each])
                                          : warp->bone;
            const float share = (mesh->weighted != 0u) ? numbers[read + 3u + (3u * each)] : 1.0f;
            warp->weighed[bone] |= warp->mark;
            if (warp->live != EMBED_NULL)
            {
                warp->live->pulls[counts->pulls] = (Reddo2dLivePull){warp->places[bone], warp_fixed(share)};
            }
            counts->pulls += 1u;
        }
        counts->corners += 1u;
        read += 1u + (3u * bones);
        offset += bones;
    }
    return base;
}

// The end of a run at the place `place` of its triangle counted, and put into the tables where the warp has them.
// `corners` is the place of the first corner of its mesh, where a deform key can move it. The answer is the place of
// its vertex plus 1
static embed_u32 warp_end_put(const BakeWarp *warp, const WarpPlace *place, embed_u32 corners)
{
    WarpEnd end = {.count = 0u};
    for (unsigned int at = 0u; at < 3u; at += 1u)
    {
        warp_corner_added(warp, &end, place->corner[at], place->part[at]);
    }
    Reddo2dLiveCounts *const counts = warp->counts;
    const embed_u32 first = counts->weights;
    for (unsigned int at = 0u; at < end.count; at += 1u)
    {
        const float share = end.share[at];
        if (share < WARP_LEAST)
        {
            continue;
        }
        if (warp->live != EMBED_NULL)
        {
            warp->live->weights[counts->weights] =
                (Reddo2dLiveWeight){warp->places[end.bone[at]], warp_fixed(end.x[at] / share),
                                    warp_fixed(end.y[at] / share), warp_fixed(share)};
        }
        warp->weighed[end.bone[at]] |= warp->mark;
        counts->weights += 1u;
    }
    if (warp->live != EMBED_NULL)
    {
        warp->live->vertices[counts->vertices] =
            (Reddo2dLiveVertex){first, counts->weights - first, warp->bends ? (counts->bends + 1u) : 0u};
    }
    if (warp->bends && (warp->live != EMBED_NULL))
    {
        Reddo2dLiveBend *const bend = &warp->live->bends[counts->bends];
        for (unsigned int at = 0u; at < 3u; at += 1u)
        {
            bend->corner[at] = corners + place->corner[at];
            bend->part[at] = warp_fixed(place->part[at]);
        }
    }
    counts->bends += warp->bends ? 1u : 0u;
    counts->vertices += 1u;
    return counts->vertices;
}

// The picture of the image of `warp` counted, and put into the tables where the warp has them. `corners` is the
// place of the first corner of its mesh, as warp_end_put takes it. A vertex of a mesh is an end that lies whole on it
static void warp_picture_put(const BakeWarp *warp, embed_u32 corners)
{
    const float *const numbers = warp->skeleton->numbers;
    const Reddo2dAttachment *const mesh = warp->mesh;
    const Raster *const image = warp->image;
    Reddo2dLiveCounts *const counts = warp->counts;
    if (warp->live != EMBED_NULL)
    {
        warp->live->pictures[counts->pictures] =
            (Reddo2dLivePicture){counts->vertices, counts->texels, mesh->vertices, counts->indexes, mesh->triangles,
                                 warp->page[0],    warp->page[1],  image->width,   image->height};
    }
    for (unsigned int vertex = 0u; vertex < mesh->vertices; vertex += 1u)
    {
        (void)warp_end_put(warp, &(WarpPlace){.corner = {vertex, vertex, vertex}, .part = {1.0f, 0.0f, 0.0f}}, corners);
        if (warp->live != EMBED_NULL)
        {
            const float *const uv = &numbers[mesh->first_uv + (2u * vertex)];
            // a side of a picture is REDDO2D_LIVE_PICTURE_SIDE texels at most, and 16.16 holds its places
            warp->live->texels[counts->texels] =
                (Reddo2dLiveTexel){warp_fixed(uv[0] * (float)image->width), warp_fixed(uv[1] * (float)image->height)};
        }
        counts->texels += 1u;
    }
    for (unsigned int at = 0u; at < mesh->triangles; at += 1u)
    {
        if (warp->live != EMBED_NULL)
        {
            // the read keeps each place of a triangle a whole number below the count of the vertices
            warp->live->indexes[counts->indexes] = (embed_u32)numbers[mesh->first_triangle + at];
        }
        counts->indexes += 1u;
    }
    counts->pictures += 1u;
}

void bake_live_clip_put(const BakeWarp *warp)
{
    const Reddo2dAttachment *const clip = warp->mesh;
    Reddo2dLiveCounts *const counts = warp->counts;
    const embed_u32 corners = warp->bends ? warp_corners_put(warp) : 0u;
    if (warp->live != EMBED_NULL)
    {
        const int inverse = clip->value[REDDO2D_ATTACHMENT_INVERSE] != 0.0;
        const int convex = clip->value[REDDO2D_ATTACHMENT_CONVEX] != 0.0;
        warp->live->clips[counts->clips] = (Reddo2dLiveClip){
            counts->vertices, clip->vertices, (clip->end_slot == REDDO2D_NONE) ? REDDO2D_SLOTS : clip->end_slot,
            (convex ? REDDO2D_LIVE_CLIP_CONVEX : 0u) | (inverse ? REDDO2D_LIVE_CLIP_INVERSE : 0u)};
    }
    for (unsigned int vertex = 0u; vertex < clip->vertices; vertex += 1u)
    {
        (void)warp_end_put(warp, &(WarpPlace){.corner = {vertex, vertex, vertex}, .part = {1.0f, 0.0f, 0.0f}}, corners);
    }
    counts->clips += 1u;
}

void bake_live_region_put(const BakeWarp *warp, const float *size, const VectorTransform *local)
{
    // the corners of the image, across and down, and its two triangles
    static const embed_u32 s_corner[4][2] = {{0u, 0u}, {1u, 0u}, {1u, 1u}, {0u, 1u}};
    static const embed_u32 s_index[6] = {0u, 1u, 2u, 2u, 3u, 0u};
    const Raster *const image = warp->image;
    Reddo2dLiveCounts *const counts = warp->counts;
    warp->weighed[warp->bone] |= BAKE_WEIGHED_REGION;
    if (warp->live != EMBED_NULL)
    {
        const Reddo2dLive *const live = warp->live;
        live->pictures[counts->pictures] =
            (Reddo2dLivePicture){counts->vertices, counts->texels, 4u,           counts->indexes, 6u,
                                 warp->page[0],    warp->page[1],  image->width, image->height};
        for (unsigned int at = 0u; at < 4u; at += 1u)
        {
            const embed_u32 *const corner = s_corner[at];
            const float x = ((float)corner[0] - 0.5f) * size[0];
            const float y = ((float)corner[1] - 0.5f) * size[1];
            live->vertices[counts->vertices + at] = (Reddo2dLiveVertex){counts->weights + at, 1u, 0u};
            live->weights[counts->weights + at] = (Reddo2dLiveWeight){
                warp->places[warp->bone], warp_fixed((local->scale_x * x) + (local->skew_x * y) + local->move_x),
                warp_fixed((local->skew_y * x) + (local->scale_y * y) + local->move_y), warp_fixed(1.0f)};
            // a side of a picture is REDDO2D_LIVE_PICTURE_SIDE texels at most, and 16.16 holds its places
            live->texels[counts->texels + at] = (Reddo2dLiveTexel){warp_fixed((float)(corner[0] * image->width)),
                                                                   warp_fixed((float)(corner[1] * image->height))};
        }
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &live->indexes[counts->indexes], .src = s_index,
                   .bytes = EMBED_SIZEOF(s_index));
    }
    counts->pictures += 1u;
    counts->vertices += 4u;
    counts->weights += 4u;
    counts->texels += 4u;
    counts->indexes += 6u;
}

void bake_live_warped(const BakeWarp *warp)
{
    const Raster *const image = warp->image;
    const embed_u32 corners = warp->bends ? warp_corners_put(warp) : 0u;
    if (warp->pictured)
    {
        warp_picture_put(warp, corners);
        return;
    }
    for (unsigned int y = 0u; y < image->height; y += 1u)
    {
        const Color *const row = &image->pixels[(embed_word)y * image->width];
        unsigned int from = 0u;
        while (from < image->width)
        {
            WarpPlace first;
            unsigned int to = from + 1u;
            if (((row[from] >> 24u) == 0u) || !warp_found(warp, from, y, &first))
            {
                from = to;
                continue;
            }
            WarpPlace last = first;
            WarpPlace next;
            while ((to < image->width) && (row[to] == row[from]) && warp_found(warp, to, y, &next) &&
                   (next.triangle == first.triangle))
            {
                last = next;
                to += 1u;
            }
            const embed_u32 start = warp_end_put(warp, &first, corners);
            const embed_u32 end = warp_end_put(warp, &last, corners);
            if (warp->live != EMBED_NULL)
            {
                // a pixel is 0xAARRGGBB, and the color of a shape is 0xRRGGBBAA
                warp->live->capsules[warp->counts->capsules] = (Reddo2dLiveCapsule){
                    .color = bake_live_color((row[from] << 8u) | (row[from] >> 24u)), .from = start, .to = end};
            }
            warp->counts->capsules += 1u;
            from = to;
        }
    }
}

void bake_live_deformed(const Reddo2dSkeleton *skeleton, unsigned char *deformed)
{
    for (unsigned int at = 0u; at < skeleton->count.keys; at += 1u)
    {
        const Reddo2dKey *const key = &skeleton->keys[at];
        if (key->timeline == REDDO2D_TIMELINE_DEFORM)
        {
            deformed[REDDO2D_SKELETON_INDEX(key->target)] = 1u;
        }
    }
}

int bake_live_bends(const Reddo2dSkeleton *skeleton, const unsigned char *deformed, const Reddo2dAttachment *attachment)
{
    const int linked = attachment->type == REDDO2D_ATTACHMENT_LINKEDMESH;
    const int follows = linked && (attachment->value[REDDO2D_ATTACHMENT_TIMELINES] != 0.0);
    const Reddo2dAttachment *const held = follows ? bake_mesh_held(skeleton, attachment) : attachment;
    const int moves = bake_mesh_is(attachment) || (attachment->type == REDDO2D_ATTACHMENT_CLIPPING);
    return moves && ((deformed[held->slot] != 0u) || (deformed[attachment->slot] != 0u));
}

unsigned int bake_live_offsets(const Reddo2dSkeleton *skeleton, const unsigned char *deformed, embed_u32 *places)
{
    unsigned int pairs[REDDO2D_SLOTS] = {0u};
    for (unsigned int at = 0u; at < skeleton->count.attachments; at += 1u)
    {
        const Reddo2dAttachment *const attachment = &skeleton->attachments[at];
        if (!bake_live_bends(skeleton, deformed, attachment))
        {
            continue;
        }
        const Reddo2dAttachment *const mesh = bake_mesh_held(skeleton, attachment);
        const unsigned int own = 1u + ((mesh->weighted != 0u) ? mesh->links : mesh->vertices);
        pairs[attachment->slot] = (own > pairs[attachment->slot]) ? own : pairs[attachment->slot];
    }
    unsigned int whole = 0u;
    for (unsigned int slot = 0u; slot < skeleton->count.slots; slot += 1u)
    {
        if (places != EMBED_NULL)
        {
            places[slot] = (pairs[slot] != 0u) ? (whole + 1u) : 0u;
        }
        whole += pairs[slot];
    }
    return whole;
}

void bake_live_offsets_put(const Bake *bake, unsigned int frame)
{
    const Reddo2dLive *const live = bake->args->live;
    const Reddo2dSkeleton *const skeleton = bake->skeleton;
    embed_i32 *const offsets = &live->offsets[(embed_word)frame * live->counts.offsets * 2u];
    EMBED_CALL(memor.set, MemoriaCfg, .dst = offsets, .val = 0u,
               .bytes = (embed_word)live->counts.offsets * 2u * EMBED_SIZEOF(embed_i32));
    for (unsigned int slot = 0u; slot < skeleton->count.slots; slot += 1u)
    {
        const unsigned int at = bake->pose.slots[slot].attachment;
        const Reddo2dAttachment *const shown = (at == REDDO2D_NONE) ? EMBED_NULL : &skeleton->attachments[at];
        if ((live->offset_place[slot] == 0u) || (shown == EMBED_NULL) ||
            (!bake_mesh_is(shown) && (shown->type != REDDO2D_ATTACHMENT_CLIPPING)))
        {
            continue;
        }
        const unsigned int place = live->offset_place[slot] - 1u;
        const Reddo2dAttachment *const mesh = bake_mesh_held(skeleton, shown);
        // the place of an attachment in its table is far inside 31 bits
        offsets[2u * place] = (embed_i32)(mesh - skeleton->attachments) + 1;
        (void)EMBED_CALL(reddo2d_pose.offsets, Reddo2dPoseCfg, .pose_read = &bake->pose, .slot = slot,
                         .offsets_out = &offsets[2u * (place + 1u)], .room = 2u * (live->counts.offsets - place - 1u));
    }
}

void bake_live_matrices_put(const Bake *bake, unsigned int frame)
{
    const Reddo2dLive *const live = bake->args->live;
    embed_i32 *const matrices = &live->matrices[(embed_word)frame * live->counts.bones * 6u];
    for (unsigned int at = 0u; at < live->counts.bones; at += 1u)
    {
        const Reddo2dPoseBone *const bone = &bake->pose.bones[live->bones[at].bone];
        const float value[6] = {
            bone->a, bone->b, bone->c, bone->d, bone->world_x - bake->pose.x, bone->world_y - bake->pose.y};
        for (unsigned int part = 0u; part < 6u; part += 1u)
        {
            matrices[(6u * at) + part] = warp_fixed(value[part]);
        }
    }
}

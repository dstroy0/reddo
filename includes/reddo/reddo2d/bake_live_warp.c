// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// bake_live_warp.c: the capsules of a small image that a mesh moves. An image of a region gives a capsule for each run
// of pixels of one color in a row (bake_live.c). Under a mesh, a run also ends where it leaves its triangle.
//
// Inside a triangle, the mesh moves each point by one matrix. Thus the capsule stays straight, and its two ends carry
// the whole move. An end is a vertex with weights. Its weights are those of the three corners of its triangle, mixed
// by its place in the triangle. The same bone in two corners gives one weight.
//
// Each frame keeps the matrix of each bone that a weight names, as a joint keeps the matrix of its bone
#include "bake_internal.h"
#include "base/arith/arith.h"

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

// The end of a run at the place `place` of its triangle counted, and put into the tables where the warp has them. The
// answer is the place of its vertex plus 1
static embed_u32 warp_end_put(const BakeWarp *warp, const WarpPlace *place)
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
        warp->weighed[end.bone[at]] = 1u;
        counts->weights += 1u;
    }
    if (warp->live != EMBED_NULL)
    {
        warp->live->vertices[counts->vertices] = (Reddo2dLiveVertex){first, counts->weights - first};
    }
    counts->vertices += 1u;
    return counts->vertices;
}

void bake_live_warped(const BakeWarp *warp)
{
    const Raster *const image = warp->image;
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
            const embed_u32 start = warp_end_put(warp, &first);
            const embed_u32 end = warp_end_put(warp, &last);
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

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// scene_clip.c: the clip of the pictures of a live instance. The polygon of a clip goes into convex pieces, as the
// clipper of the runtimes of Spine takes it. A polygon that is its own hull is one piece. Each other polygon gives the
// triangles of its mesh (mesh.h). A clip with `convex` or `inverse` takes its hull (hull.h).
//
// A shape meets a piece as a polygon that each side of the piece cuts in turn (Sutherland and Hodgman). The part inside
// each side stays. For an inverse clip, the part outside a side goes to the caller, and the next side cuts the rest.
// Thus the parts outside never overlap.
//
// The cut of an edge always goes from its end inside to its end outside. Thus the two parts at a side share the same
// point, and no seam shows between them
#include "base/arith/arith.h"
#include "hull.h"
#include "mesh.h"
#include "scene_internal.h"

// The hull of the `count` places at `places` into the first piece of `clip`. The answer is 1 where the polygon goes
// round its hull place by place, and then the hull is the polygon
static int clip_hulled(SceneClip *clip, const float *places, unsigned int count)
{
    const unsigned int first = EMBED_CALL(reddo2d_hull.first, Reddo2dHullCfg, .places_read = places, .count = count);
    unsigned int at = first;
    unsigned int step = 0u;
    int same = 1;
    clip->sides = 0u;
    do
    {
        clip->piece[clip->sides][0] = places[2u * at];
        clip->piece[clip->sides][1] = places[(2u * at) + 1u];
        clip->sides += 1u;
        const unsigned int next =
            EMBED_CALL(reddo2d_hull.next, Reddo2dHullCfg, .places_read = places, .count = count, .at = at);
        const unsigned int way = ((next + count) - at) % count;
        step = (clip->sides == 1u) ? way : step;
        same = same && (way == step) && ((way == 1u) || (way == (count - 1u)));
        at = next;
    } while ((at != first) && (clip->sides < count));
    return same && (clip->sides == count);
}

void scene_clip_made(SceneClip *clip, const float *places, unsigned int count, unsigned int flags)
{
    clip->inverse = (flags & REDDO2D_LIVE_CLIP_INVERSE) != 0u;
    const int whole = clip_hulled(clip, places, count) || (flags != 0u);
    clip->pieces = (clip->sides >= 3u) ? 1u : 0u;
    if (whole)
    {
        return;
    }
    unsigned int corner[3u * REDDO2D_MESH_TRIANGLES];
    const unsigned int triangles = EMBED_CALL(reddo2d_mesh.triangulated, Reddo2dMeshCfg, .places = places,
                                              .vertices = count, .hull = count, .triangles_out = corner);
    // a polygon that crosses itself gives no triangles, and its hull stays
    if (triangles == 0u)
    {
        return;
    }
    clip->sides = 3u;
    clip->pieces = triangles;
    for (unsigned int at = 0u; at < (3u * triangles); at += 1u)
    {
        clip->piece[at][0] = places[2u * corner[at]];
        clip->piece[at][1] = places[(2u * corner[at]) + 1u];
    }
}

// A side of a piece: a place on it and the way along it. A place inside the piece is at 0 or above from it
typedef struct
{
    double x;
    double y;
    double way_x;
    double way_y;
} ClipSide;

// how far the corner `corner` lies inside the side `side`, times the length of the side
static double clip_inside(const ClipSide *side, const SceneCorner *corner)
{
    return (side->way_x * (corner->y - side->y)) - (side->way_y * (corner->x - side->x));
}

// The part of the polygon of the `count` corners at `from` inside the side `side`, or outside it where `outside` is 1,
// into `to`, which has room for `room` corners. The answer is the count of its corners
static unsigned int clip_halved(const ClipSide *side, const SceneCorner *from, unsigned int count, int outside,
                                SceneCorner *to, unsigned int room)
{
    unsigned int made = 0u;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        const SceneCorner *const one = &from[at];
        const SceneCorner *const other = &from[((at + 1u) == count) ? 0u : (at + 1u)];
        const double here = clip_inside(side, one);
        const double there = clip_inside(side, other);
        const int stays = outside ? (here <= 0.0) : (here >= 0.0);
        if (stays && (made < room))
        {
            to[made] = *one;
            made += 1u;
        }
        const int crosses = ((here > 0.0) && (there < 0.0)) || ((here < 0.0) && (there > 0.0));
        if (crosses && (made < room))
        {
            const SceneCorner *const in = (here > 0.0) ? one : other;
            const SceneCorner *const out = (here > 0.0) ? other : one;
            const double depth = (here > 0.0) ? here : there;
            const double height = (here > 0.0) ? there : here;
            const double share = depth / (depth - height);
            to[made] = (SceneCorner){in->x + (share * (out->x - in->x)), in->y + (share * (out->y - in->y)),
                                     in->u + (share * (out->u - in->u)), in->v + (share * (out->v - in->v))};
            made += 1u;
        }
    }
    return made;
}

// The side `side` of the piece `piece` of `clip`, at the scale `scale`. A piece whose corners go the other way round
// turns its sides, and `turn` is then -1
static ClipSide clip_side(const SceneClip *clip, unsigned int piece, unsigned int side, double scale, double turn)
{
    const float (*const corner)[2] = (const float (*)[2]) & clip->piece[(embed_word)piece * clip->sides];
    const float *const from = corner[side];
    const float *const to = corner[((side + 1u) == clip->sides) ? 0u : (side + 1u)];
    return (ClipSide){(double)from[0] * scale, (double)from[1] * scale, ((double)to[0] - (double)from[0]) * turn,
                      ((double)to[1] - (double)from[1]) * turn};
}

// 1 where the corners of the piece `piece` of `clip` have their inside at the left of their way, else -1
static double clip_turn(const SceneClip *clip, unsigned int piece)
{
    const float (*const corner)[2] = (const float (*)[2]) & clip->piece[(embed_word)piece * clip->sides];
    double area = 0.0;
    for (unsigned int at = 1u; (at + 1u) < clip->sides; at += 1u)
    {
        const double one_x = (double)corner[at][0] - (double)corner[0][0];
        const double one_y = (double)corner[at][1] - (double)corner[0][1];
        const double two_x = (double)corner[at + 1u][0] - (double)corner[0][0];
        const double two_y = (double)corner[at + 1u][1] - (double)corner[0][1];
        area += (one_x * two_y) - (one_y * two_x);
    }
    return (area < 0.0) ? -1.0 : 1.0;
}

void scene_clip_cut(const SceneClipCut *cut, const SceneCorner *from, unsigned int count)
{
    const SceneClip *const clip = cut->clip;
    if (clip->inverse && (clip->pieces == 0u))
    {
        cut->put(cut->context, from, count);
        return;
    }
    for (unsigned int piece = 0u; piece < clip->pieces; piece += 1u)
    {
        const double turn = clip_turn(clip, piece);
        const SceneCorner *held = from;
        unsigned int left = count;
        unsigned int next = 0u;
        for (unsigned int at = 0u; (left >= 3u) && (at < clip->sides); at += 1u)
        {
            const ClipSide side = clip_side(clip, piece, at, cut->scale, turn);
            if (clip->inverse)
            {
                const unsigned int out = clip_halved(&side, held, left, 1, cut->corners[2], cut->room);
                if (out >= 3u)
                {
                    cut->put(cut->context, cut->corners[2], out);
                }
            }
            left = clip_halved(&side, held, left, 0, cut->corners[next], cut->room);
            held = cut->corners[next];
            next = 1u - next;
        }
        if (!clip->inverse && (left >= 3u))
        {
            cut->put(cut->context, held, left);
        }
    }
}

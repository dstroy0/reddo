// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// skeleton_transform_copy.h: the copied transforms of bones and attachments and the copied places of vertices, and what
// a paste takes from them. The calls hold no state (skeleton_transform_copy.c)
#ifndef REDDO_SKELETON_TRANSFORM_COPY_H
#define REDDO_SKELETON_TRANSFORM_COPY_H
#include "../../../includes/reddo/reddo2d/edit.h"
#include "base/callback_cfg/callback_cfg.h"

// the copied transforms of one kind, in the order of their table
typedef struct
{
    unsigned int count;
    Reddo2dEditTransform copy[REDDO2D_BONES];
} ReddoSkeletonTransformCopied;
_Static_assert(REDDO2D_SLOTS <= REDDO2D_BONES, "skeleton_transform_copy.h: a copy holds each attachment on show");

// The selected vertices in the order of their selection: the selection that they belong to, their bits, and their
// places with the count of them
typedef struct
{
    unsigned int shape;
    unsigned long long picks[REDDO2D_EDIT_VERTEX_WORDS];
    unsigned int count;
    unsigned int vertex[REDDO2D_EDIT_VERTICES];
} ReddoSkeletonVertexOrder;

typedef struct ReddoSkeletonTransformCopyCfg ReddoSkeletonTransformCopyCfg;

// the transform of `drag` with the name `name` put after those of `copied_out`
void reddo_skeleton_transform_copy_put(const ReddoSkeletonTransformCopyCfg *args);
// 1 where `copied` has the name `name`
int reddo_skeleton_transform_copy_named(const ReddoSkeletonTransformCopyCfg *args);
// The transform of `copied` for the thing `at` of the selection with the name `name`. With `by_name` at 1 the names
// give it. Else its place gives it, or the only transform goes onto each. EMBED_NULL for none
const Reddo2dEditTransform *reddo_skeleton_transform_copy_given(const ReddoSkeletonTransformCopyCfg *args);
// The order `order_out` after a change of the selection `shape` to the bits `picks`. A vertex that the selection lost
// goes out, and a new one goes to the end. Another selection begins with no vertex
void reddo_skeleton_transform_copy_ordered(const ReddoSkeletonTransformCopyCfg *args);
// The places of the vertices of `order` in `vertices`, in the world into `world_out` and on `bone` into `local_out`, x
// and y for each. The answer is their count, 0 for a bone whose scale has no way back
unsigned int reddo_skeleton_transform_copy_places(const ReddoSkeletonTransformCopyCfg *args);

struct ReddoSkeletonTransformCopyCfg
{
    const ReddoSkeletonTransformCopied *copied;
    const char *name;
    const Reddo2dEditDrag *drag;
    unsigned int at;
    int by_name;
    unsigned int shape;
    const unsigned long long *picks;
    const ReddoSkeletonVertexOrder *order;
    const Reddo2dEditVertices *vertices;
    const Reddo2dPoseBone *bone;
    ReddoSkeletonTransformCopied *copied_out;
    ReddoSkeletonVertexOrder *order_out;
    float *world_out;
    float *local_out;
};

typedef struct
{
    void (*put)(const ReddoSkeletonTransformCopyCfg *args);
    int (*named)(const ReddoSkeletonTransformCopyCfg *args);
    const Reddo2dEditTransform *(*given)(const ReddoSkeletonTransformCopyCfg *args);
    void (*ordered)(const ReddoSkeletonTransformCopyCfg *args);
    unsigned int (*places)(const ReddoSkeletonTransformCopyCfg *args);
} ReddoSkeletonTransformCopyNs;
EMBED_TABLE_LAYOUT(ReddoSkeletonTransformCopyNs, put, named, given, ordered, places);
EMBED_TABLE_STORAGE ReddoSkeletonTransformCopyNs reddo_skeleton_transform_copy EMBED_UNUSED = {
    .put = reddo_skeleton_transform_copy_put,
    .named = reddo_skeleton_transform_copy_named,
    .given = reddo_skeleton_transform_copy_given,
    .ordered = reddo_skeleton_transform_copy_ordered,
    .places = reddo_skeleton_transform_copy_places,
};

#endif

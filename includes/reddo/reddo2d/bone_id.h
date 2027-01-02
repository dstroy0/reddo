// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// bone_id.h: the identity of a bone by what it can do, and not by its name. A bone can do one of three things. It moves
// what hangs on it, it turns what hangs on it, or it is a part of a chain that reaches for a place. An `ik` constraint
// of two bones is such a chain (bone_id.c).
//
// Two skeletons with other names, lengths and setup poses have the same identities where they can do the same. Thus an
// animation of one of them goes to the other (carry.h)
#ifndef REDDO2D_BONE_ID_H
#define REDDO2D_BONE_ID_H
#include "embed_dispatch_layout.h"
#include "skeleton.h"

// what a bone can do
#define REDDO2D_CAN_MOVE 1u
#define REDDO2D_CAN_TURN 2u
#define REDDO2D_CAN_REACH 3u

// The levels of the bones that move. The first one takes the whole character through the room. The first level of
// chains hangs on the second one, and the third one is in the head
#define REDDO2D_MOVE_ALL 0u
#define REDDO2D_MOVE_BODY 1u
#define REDDO2D_MOVE_FACE 2u
// the levels of the bones that turn: the body over the first level of chains, and the head
#define REDDO2D_TURN_BODY 0u
#define REDDO2D_TURN_HEAD 1u

// A chain that reaches: its two bones and the bone that it hangs on. A chain on a bone with `bar` hangs on the bone
// under the bar. `level` counts the bones above that one that other chains hang on, and `order` is its place among the
// chains of its level.
//
// `out` has the bar on each of its two bones, REDDO2D_NONE for none. Its turn takes that bone out of the plane of an
// animation, and over 0 the bone comes to the viewer of that plane
typedef struct
{
    unsigned int bone[2];
    unsigned int out[2];
    unsigned int base;
    unsigned int level;
    unsigned int order;
} Reddo2dReachChain;

// The identities of the bones of a skeleton. `id` has the identity of each bone, 0 for a bone with none. Then come the
// bones that move and turn, by their levels, REDDO2D_NONE for none. `top` is the bone that the chains of the second
// level share. `bar` has the bars of the hips and of the shoulders. `twist` has the bar on each of them, and its turn
// is the turn of that bar round the body, as from above.
//
// `neck` has the bar on the head, and its turn is the turn of the face to a side. Last are the chains with their count
typedef struct
{
    embed_u32 id[REDDO2D_BONES];
    unsigned int move[REDDO2D_MOVE_FACE + 1u];
    unsigned int turn[REDDO2D_TURN_HEAD + 1u];
    unsigned int top;
    unsigned int bar[2];
    unsigned int twist[2];
    unsigned int neck;
    Reddo2dReachChain reach[REDDO2D_CONSTRAINTS];
    unsigned int reaches;
} Reddo2dBoneIds;

typedef struct Reddo2dBoneIdCfg Reddo2dBoneIdCfg;

// The identities of the bones of `skeleton_read` into `ids_out`. The answer is the count of its chains. A skeleton with
// no chain has no identity
unsigned int reddo2d_bone_id_found(const Reddo2dBoneIdCfg *args);
// The bone of `ids_read` with the identity `id`, REDDO2D_NONE for none
unsigned int reddo2d_bone_id_bone(const Reddo2dBoneIdCfg *args);

struct Reddo2dBoneIdCfg
{
    const Reddo2dSkeleton *skeleton_read;
    Reddo2dBoneIds *ids_out;
    const Reddo2dBoneIds *ids_read;
    embed_u32 id;
};

typedef struct
{
    unsigned int (*found)(const Reddo2dBoneIdCfg *args);
    unsigned int (*bone)(const Reddo2dBoneIdCfg *args);
} Reddo2dBoneIdNs;
EMBED_TABLE_LAYOUT(Reddo2dBoneIdNs, found, bone);
EMBED_TABLE_STORAGE Reddo2dBoneIdNs reddo2d_bone_id EMBED_UNUSED = {
    .found = reddo2d_bone_id_found,
    .bone = reddo2d_bone_id_bone,
};

#endif

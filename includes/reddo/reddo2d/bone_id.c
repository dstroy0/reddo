// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// bone_id.c: the identity of each bone of a skeleton (bone_id.h). The chains come first, from the `ik` constraints. The
// bones that they hang on then give the body, as the rest of a skeleton has no statement of what it does
#include "bone_id.h"

#include "memoria_operor/memoria_operor.h"

// the start and the factor of the hash FNV-1a of 32 bits
#define ID_START 2166136261u
#define ID_FACTOR 16777619u

// the identity of a bone that can do `can`, at the level `level`, the place `order` and the place `part` in its chain
static embed_u32 id_hashed(unsigned int can, unsigned int level, unsigned int order, unsigned int part)
{
    const unsigned int word[4] = {can, level, order, part};
    embed_u32 hash = ID_START;
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        hash = (hash ^ word[at]) * ID_FACTOR;
    }
    return hash;
}

// 1 where the bone `over` is above the bone `bone`
static int id_above(const Reddo2dSkeleton *skeleton, unsigned int over, unsigned int bone)
{
    // a parent stands before its child bones in the table, and thus the walk ends
    unsigned int at = skeleton->bones[bone].parent;
    while ((at != REDDO2D_NONE) && (at > over))
    {
        at = skeleton->bones[at].parent;
    }
    return at == over;
}

// The bone that the bone `bone` hangs on. A bar is a part of the bone that it is on, as the shoulders are of the trunk
static unsigned int id_hangs(const Reddo2dSkeleton *skeleton, unsigned int bone)
{
    const unsigned int parent = skeleton->bones[bone].parent;
    const unsigned int over = (parent != REDDO2D_NONE) ? skeleton->bones[parent].parent : REDDO2D_NONE;
    const int bar = (over != REDDO2D_NONE) && (skeleton->bones[parent].value[REDDO2D_BONE_BAR] != 0.0);
    return bar ? over : parent;
}

// the first bar on the bone `bone` of a chain, REDDO2D_NONE for none
static unsigned int id_out(const Reddo2dSkeleton *skeleton, unsigned int bone)
{
    for (unsigned int at = bone + 1u; at < skeleton->count.bones; at += 1u)
    {
        if ((skeleton->bones[at].parent == bone) && (skeleton->bones[at].value[REDDO2D_BONE_BAR] != 0.0))
        {
            return at;
        }
    }
    return REDDO2D_NONE;
}

// the chains of the `ik` constraints of two bones into `ids`, in the order of their bones
static void id_chains_found(const Reddo2dSkeleton *skeleton, Reddo2dBoneIds *ids)
{
    for (unsigned int bone = 0u; bone < skeleton->count.bones; bone += 1u)
    {
        for (unsigned int at = 0u; at < skeleton->count.constraints; at += 1u)
        {
            const Reddo2dConstraint *const own = &skeleton->constraints[at];
            const int pair = (own->kind == REDDO2D_CONSTRAINT_IK) && (own->links == 2u);
            const unsigned int first = pair ? REDDO2D_SKELETON_INDEX(skeleton->links[own->first_link]) : REDDO2D_NONE;
            const unsigned int last =
                pair ? REDDO2D_SKELETON_INDEX(skeleton->links[own->first_link + 1u]) : REDDO2D_NONE;
            const int taken = (ids->reaches != 0u) && (ids->reach[ids->reaches - 1u].bone[0] == bone);
            if (!pair || taken || (first != bone) || (skeleton->bones[last].parent != first) ||
                (skeleton->bones[first].parent == REDDO2D_NONE))
            {
                continue;
            }
            ids->reach[ids->reaches] = (Reddo2dReachChain){
                {first, last}, {id_out(skeleton, first), id_out(skeleton, last)}, id_hangs(skeleton, first), 0u, 0u};
            ids->reaches += 1u;
        }
    }
}

// The level and the order of each chain of `ids`. A level counts the bones over the chain that other chains hang on.
// Two of those side by side, as the two shoulders of a crossbar, are one level. The order goes over the whole level
static void id_chains_placed(const Reddo2dSkeleton *skeleton, Reddo2dBoneIds *ids)
{
    for (unsigned int at = 0u; at < ids->reaches; at += 1u)
    {
        Reddo2dReachChain *const own = &ids->reach[at];
        for (unsigned int other = 0u; other < ids->reaches; other += 1u)
        {
            const unsigned int base = ids->reach[other].base;
            int first = 1;
            for (unsigned int before = 0u; before < other; before += 1u)
            {
                first = first && (ids->reach[before].base != base);
            }
            own->level += (first && id_above(skeleton, base, own->base)) ? 1u : 0u;
        }
    }
    for (unsigned int at = 0u; at < ids->reaches; at += 1u)
    {
        for (unsigned int other = 0u; other < at; other += 1u)
        {
            ids->reach[at].order += (ids->reach[other].level == ids->reach[at].level) ? 1u : 0u;
        }
    }
}

// The bone that the chains of the level `level` share: the last one that is over each of them, REDDO2D_NONE for none
static unsigned int id_base(const Reddo2dSkeleton *skeleton, const Reddo2dBoneIds *ids, unsigned int level)
{
    unsigned int shared = REDDO2D_NONE;
    for (unsigned int at = 0u; at < ids->reaches; at += 1u)
    {
        const unsigned int base = ids->reach[at].base;
        if (ids->reach[at].level != level)
        {
            continue;
        }
        shared = (shared == REDDO2D_NONE) ? base : shared;
        while ((shared != base) && !id_above(skeleton, shared, base) &&
               (skeleton->bones[shared].parent != REDDO2D_NONE))
        {
            shared = skeleton->bones[shared].parent;
        }
    }
    return shared;
}

// the first bone under `parent` that leads to no chain, is no bar and is not `other`, REDDO2D_NONE for none
static unsigned int id_child(const Reddo2dSkeleton *skeleton, const Reddo2dBoneIds *ids, unsigned int parent,
                             unsigned int other)
{
    for (unsigned int bone = 0u; (parent != REDDO2D_NONE) && (bone < skeleton->count.bones); bone += 1u)
    {
        int begins = 0;
        for (unsigned int at = 0u; at < ids->reaches; at += 1u)
        {
            begins = begins || (ids->reach[at].bone[0] == bone) || id_above(skeleton, bone, ids->reach[at].bone[0]);
        }
        const int bar = skeleton->bones[bone].value[REDDO2D_BONE_BAR] != 0.0;
        if ((skeleton->bones[bone].parent == parent) && !begins && !bar && (bone != other))
        {
            return bone;
        }
    }
    return REDDO2D_NONE;
}

// the identity of the bone `bone` of `ids` kept, where there is such a bone
static void id_kept(Reddo2dBoneIds *ids, unsigned int bone, embed_u32 id)
{
    if (bone != REDDO2D_NONE)
    {
        ids->id[bone] = id;
    }
}

// The bars of the hips and of the shoulders, and the bar on each of them
static void id_bars_found(const Reddo2dSkeleton *skeleton, Reddo2dBoneIds *ids)
{
    for (unsigned int level = 0u; level < 2u; level += 1u)
    {
        const unsigned int base = (level == 0u) ? ids->move[REDDO2D_MOVE_BODY] : ids->top;
        ids->bar[level] = REDDO2D_NONE;
        ids->twist[level] = REDDO2D_NONE;
        for (unsigned int bone = 0u; (base != REDDO2D_NONE) && (bone < skeleton->count.bones); bone += 1u)
        {
            const unsigned int parent = skeleton->bones[bone].parent;
            const int bar = (skeleton->bones[bone].value[REDDO2D_BONE_BAR] != 0.0) && (parent != REDDO2D_NONE);
            ids->bar[level] = (bar && (parent == base) && (ids->bar[level] == REDDO2D_NONE)) ? bone : ids->bar[level];
            ids->twist[level] = (bar && (parent == ids->bar[level])) ? bone : ids->twist[level];
        }
    }
}

unsigned int reddo2d_bone_id_found(const Reddo2dBoneIdCfg *args)
{
    const Reddo2dSkeleton *const skeleton = args->skeleton_read;
    Reddo2dBoneIds *const ids = args->ids_out;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = ids, .val = 0u, .bytes = EMBED_SIZEOF(Reddo2dBoneIds));
    id_chains_found(skeleton, ids);
    id_chains_placed(skeleton, ids);
    const unsigned int body = id_base(skeleton, ids, 0u);
    const unsigned int upper = id_base(skeleton, ids, 1u);
    unsigned int all = body;
    while ((all != REDDO2D_NONE) && (skeleton->bones[all].parent != REDDO2D_NONE))
    {
        all = skeleton->bones[all].parent;
    }
    unsigned int turns = upper;
    while ((turns != REDDO2D_NONE) && (skeleton->bones[turns].parent != body))
    {
        turns = skeleton->bones[turns].parent;
    }
    ids->top = (upper != REDDO2D_NONE) ? upper : body;
    ids->move[REDDO2D_MOVE_ALL] = all;
    ids->move[REDDO2D_MOVE_BODY] = body;
    id_bars_found(skeleton, ids);
    ids->turn[REDDO2D_TURN_BODY] = turns;
    ids->turn[REDDO2D_TURN_HEAD] = id_child(skeleton, ids, ids->top, REDDO2D_NONE);
    ids->neck =
        (ids->turn[REDDO2D_TURN_HEAD] != REDDO2D_NONE) ? id_out(skeleton, ids->turn[REDDO2D_TURN_HEAD]) : REDDO2D_NONE;
    ids->move[REDDO2D_MOVE_FACE] = id_child(skeleton, ids, ids->turn[REDDO2D_TURN_HEAD], REDDO2D_NONE);
    // a body that is the root has the identity of the bone that moves all
    for (unsigned int level = REDDO2D_MOVE_FACE + 1u; level > 0u; level -= 1u)
    {
        id_kept(ids, ids->move[level - 1u], id_hashed(REDDO2D_CAN_MOVE, level - 1u, 0u, 0u));
    }
    for (unsigned int level = 0u; level <= REDDO2D_TURN_HEAD; level += 1u)
    {
        id_kept(ids, ids->turn[level], id_hashed(REDDO2D_CAN_TURN, level, 0u, 0u));
    }
    for (unsigned int at = 0u; at < ids->reaches; at += 1u)
    {
        const Reddo2dReachChain *const own = &ids->reach[at];
        id_kept(ids, own->bone[0], id_hashed(REDDO2D_CAN_REACH, own->level, own->order, 0u));
        id_kept(ids, own->bone[1], id_hashed(REDDO2D_CAN_REACH, own->level, own->order, 1u));
    }
    return ids->reaches;
}

unsigned int reddo2d_bone_id_bone(const Reddo2dBoneIdCfg *args)
{
    unsigned int bone = 0u;
    while ((bone < REDDO2D_BONES) && ((args->id == 0u) || (args->ids_read->id[bone] != args->id)))
    {
        bone += 1u;
    }
    return (bone < REDDO2D_BONES) ? bone : REDDO2D_NONE;
}

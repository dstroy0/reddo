// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// physics_ragdoll_batch.c: the batches of the joints of a ragdoll, as a coloring of the graph of its links gives them.
// The joint of a point writes the point, its parent and the base of the joint. Two joints go in one batch only where
// they share no point. Thus the lanes of a batch read their points
// at once, solve, and write at once. The places are then the same as one joint after the other in the batch.
//
// A batch has a mark for each point that one of its joints writes. Each joint takes the first batch with no mark at
// its points, and that has fewer than PHYSICS_LANES joints. The search starts after the batches of its parent and of
// its base. Thus the joints go from the root outward, and no link pulls a point off a link that is already at its
// length.
//
// The joints of the loose points take batches after all the others. A cloth then changes no place of the body, not even
// by the order of the joints
#include "memoria_operor/memoria_operor.h"
#include "physics_ragdoll_internal.h"

// The first batch after the batch of the joint of `point`, or 0 where no joint before `at` moves it
static unsigned int batch_after(const PhysicsRagdoll *ragdoll, const embed_u16 *batch_of, unsigned int point,
                                unsigned int at)
{
    const int jointed = (point < at) && (ragdoll->parent[point] < point);
    return jointed ? (batch_of[point] + 1u) : 0u;
}

// The share of the move of a link that the parent of each point takes, by the masses of the two ends. Each end of a
// bone takes half of its mass, and a root takes the whole lump. The lighter end moves more: the parent takes the mass
// of the point over the sum of both. Two ends with no mass share the move by half.
static void batch_shared(PhysicsRagdoll *ragdoll, unsigned int count)
{
    embed_i64 point_mass[PHYSICS_POINTS] = {0};
    ragdoll_masses(ragdoll, count, point_mass);
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        const unsigned int parent = ragdoll->parent[at];
        const embed_i64 own = point_mass[at];
        const embed_i64 other = point_mass[(parent < at) ? parent : at];
        const embed_i64 sum = own + other;
        const int some = sum > 0;
        // a mass below 2^35 times 2^16 fits 51 bits, and a sum of 0 divides by 1
        const embed_i64 share = (own * PHYSICS_ONE) / (sum + (embed_i64)(some == 0));
        // the share is at most PHYSICS_ONE, which fits 32 bits
        ragdoll->parent_share[at] = some ? (embed_i32)share : (PHYSICS_ONE / 2);
    }
}

// The base of each joint of `ragdoll` is the parent of its parent. For a joint on a root, it is the first upright
// child of the root other than the joint. A point with no such base has PHYSICS_NO_PARENT
static void batch_based(PhysicsRagdoll *ragdoll, unsigned int count)
{
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        const unsigned int parent = ragdoll->parent[at];
        const int jointed = parent < at;
        const unsigned int above = jointed ? ragdoll->parent[parent] : PHYSICS_NO_PARENT;
        unsigned int base = (above < parent) ? above : PHYSICS_NO_PARENT;
        // each step of this search tests one point for an upright child of the root, and the first ends it
        for (unsigned int child = 0u; jointed && (base == PHYSICS_NO_PARENT) && (child < count); child += 1u)
        {
            const int upright = (ragdoll->parent[child] == parent) && (child != at) && (ragdoll->upright[child] != 0u);
            base = upright ? child : base;
        }
        // a base is below PHYSICS_POINTS or PHYSICS_NO_PARENT, which 16 bits hold
        ragdoll->base[at] = (embed_u16)base;
    }
}

void physics_ragdoll_batched(const PhysicsCfg *args)
{
    PhysicsRagdoll *const ragdoll = args->ragdoll;
    const unsigned int count = (ragdoll->count < PHYSICS_POINTS) ? ragdoll->count : PHYSICS_POINTS;
    const unsigned int words = RAGDOLL_SET_WORDS(count);
    embed_u32 writes[PHYSICS_POINTS * RAGDOLL_SET_MOST];
    unsigned char sizes[PHYSICS_POINTS] = {0u};
    embed_u16 batch_of[PHYSICS_POINTS] = {0u};
    // a batch has one joint at least, and thus the batches are no more than the points
    EMBED_CALL(memor.set, MemoriaCfg, .dst = writes, .val = 0u,
               .bytes = (embed_word)count * words * EMBED_SIZEOF(embed_u32));
    unsigned int batches = 0u;
    batch_based(ragdoll, count);
    // the joints of the body go first, and the joints of the loose points in batches of their own after them
    unsigned int body = 0u;
    for (unsigned int turn = 0u; turn < (2u * count); turn += 1u)
    {
        const unsigned int at = turn % count;
        const unsigned int parent = ragdoll->parent[at];
        const int swings = ragdoll_marked(ragdoll, at, PHYSICS_MARK_LOOSE);
        const int second = turn >= count;
        body = (turn == count) ? batches : body;
        const int pinned = ragdoll_marked(ragdoll, at, PHYSICS_MARK_PINNED);
        if ((parent >= at) || (swings != second) || pinned)
        {
            continue;
        }
        const unsigned int base = ragdoll->base[at];
        embed_u32 written[RAGDOLL_SET_MOST] = {0u};
        ragdoll_set_put(written, at);
        ragdoll_set_put(written, parent);
        ragdoll_set_put(written, (base < count) ? base : parent);
        const unsigned int after_parent = batch_after(ragdoll, batch_of, parent, at);
        const unsigned int after_base = batch_after(ragdoll, batch_of, base, at);
        const unsigned int after = (after_parent > after_base) ? after_parent : after_base;
        const unsigned int least = second ? body : 0u;
        unsigned int batch = (after > least) ? after : least;
        // each step of this search tests the sets of one batch, and a free batch is the end of it
        while ((batch < batches) &&
               (ragdoll_set_meets(written, &writes[batch * words], words) || (sizes[batch] >= PHYSICS_LANES)))
        {
            batch += 1u;
        }
        batches += (batch == batches) ? 1u : 0u;
        for (unsigned int word = 0u; word < words; word += 1u)
        {
            writes[(batch * words) + word] |= written[word];
        }
        sizes[batch] += 1u;
        // a batch is below PHYSICS_POINTS, which fits 16 bits
        batch_of[at] = (embed_u16)batch;
    }
    // the joints in the order of their batches, each batch in the order of its points
    unsigned int end = 0u;
    for (unsigned int batch = 0u; batch < batches; batch += 1u)
    {
        for (unsigned int at = 0u; at < count; at += 1u)
        {
            const int pinned = ragdoll_marked(ragdoll, at, PHYSICS_MARK_PINNED);
            const int joins = (ragdoll->parent[at] < at) && (batch_of[at] == batch) && !pinned;
            // a point is below PHYSICS_POINTS, which fits 16 bits
            ragdoll->order[end] = (embed_u16)at;
            end += joins ? 1u : 0u;
        }
        // an end is at most PHYSICS_POINTS, which fits 16 bits
        ragdoll->batch_end[batch] = (embed_u16)end;
    }
    ragdoll->batches = batches;
    batch_shared(ragdoll, count);
}

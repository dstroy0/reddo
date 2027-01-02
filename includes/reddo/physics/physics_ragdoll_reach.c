// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// physics_ragdoll_reach.c: the reaches of a ragdoll, as the ik constraint of Spine reaches, on the targets of the
// ragdoll before its step. A limb of two bones has an exact answer with no angle. Its end goes along the line from
// its root to the place. Its joint goes off that line by the root of l1 squared less a squared. Here a is the
// part of l1 along the line. A limb of one bone is a limb of two whose first bone has the length 0.
//
// Two reaches meet where one writes a point that the other reads or writes. A reach reads its root, its joint and its
// end, and it writes its joint, its end and each point under its end. The reaches that do not meet go in one batch,
// as the joints of the step do
#include "memoria_operor/memoria_operor.h"
#include "physics_ragdoll_internal.h"

_Static_assert(PHYSICS_REACHES < 256u, "the place of a reach fits a byte");

// The points under the point `end` of `ragdoll` into the set `below` of `words` words. A parent comes before its child.
// Thus one walk finds each point whose parent is the end or a point under it
static void reach_below(const PhysicsRagdoll *ragdoll, unsigned int end, embed_u32 *below, unsigned int words)
{
    for (unsigned int word = 0u; word < words; word += 1u)
    {
        below[word] = 0u;
    }
    for (unsigned int point = end + 1u; point < ragdoll->count; point += 1u)
    {
        const unsigned int parent = ragdoll->parent[point];
        // a parent past its point is a root, and a root is under no point
        const unsigned int from = (parent < point) ? parent : 0u;
        const embed_u32 under = ((below[from / 32u] >> (from % 32u)) & 1u) | ((parent == end) ? 1u : 0u);
        below[point / 32u] |= ((parent < point) ? under : 0u) << (point % 32u);
    }
}

// The batches of the `count` reaches at `reaches` into `batched`. The answer is 0 where a reach names a point past the
// count of `ragdoll`, else 1
static int reach_batched(const PhysicsRagdoll *ragdoll, const PhysicsReach *reaches, unsigned int count,
                         RagdollReaches *batched)
{
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        const PhysicsReach *const reach = &reaches[at];
        const int two = reach->joint != PHYSICS_NO_PARENT;
        if ((reach->root >= ragdoll->count) || (reach->end >= ragdoll->count) ||
            (two && (reach->joint >= ragdoll->count)))
        {
            return 0;
        }
    }
    const unsigned int words = RAGDOLL_SET_WORDS(ragdoll->count);
    embed_u32 writes[PHYSICS_REACHES * RAGDOLL_SET_MOST];
    embed_u32 reads[PHYSICS_REACHES * RAGDOLL_SET_MOST];
    unsigned int sizes[PHYSICS_REACHES] = {0u};
    unsigned char batch_of[PHYSICS_REACHES] = {0u};
    unsigned int batches = 0u;
    // a batch has one reach at least, and thus the batches are no more than the reaches
    const embed_word bytes = (embed_word)count * words * EMBED_SIZEOF(embed_u32);
    EMBED_CALL(memor.set, MemoriaCfg, .dst = writes, .val = 0u, .bytes = bytes);
    EMBED_CALL(memor.set, MemoriaCfg, .dst = reads, .val = 0u, .bytes = bytes);
    batched->words = words;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        const PhysicsReach *const reach = &reaches[at];
        const unsigned int joint = (reach->joint != PHYSICS_NO_PARENT) ? reach->joint : reach->root;
        embed_u32 *const below = &batched->below[at * words];
        reach_below(ragdoll, reach->end, below, words);
        embed_u32 written[RAGDOLL_SET_MOST] = {0u};
        embed_u32 read[RAGDOLL_SET_MOST] = {0u};
        for (unsigned int word = 0u; word < words; word += 1u)
        {
            written[word] = below[word];
        }
        ragdoll_set_put(written, joint);
        ragdoll_set_put(written, reach->end);
        ragdoll_set_put(read, reach->root);
        ragdoll_set_put(read, joint);
        ragdoll_set_put(read, reach->end);
        unsigned int batch = 0u;
        for (unsigned int other = 0u; other < batches; other += 1u)
        {
            const int meets = ragdoll_set_meets(written, &writes[other * words], words) ||
                              ragdoll_set_meets(written, &reads[other * words], words) ||
                              ragdoll_set_meets(read, &writes[other * words], words);
            batch = meets ? (other + 1u) : batch;
        }
        // each step of this search passes one full batch
        while ((batch < batches) && (sizes[batch] >= PHYSICS_LANES))
        {
            batch += 1u;
        }
        batches += (batch == batches) ? 1u : 0u;
        for (unsigned int word = 0u; word < words; word += 1u)
        {
            writes[(batch * words) + word] |= written[word];
            reads[(batch * words) + word] |= read[word];
        }
        sizes[batch] += 1u;
        // a batch is below PHYSICS_REACHES, which fits a byte
        batch_of[at] = (unsigned char)batch;
    }
    unsigned int filled = 0u;
    for (unsigned int batch = 0u; batch < batches; batch += 1u)
    {
        for (unsigned int at = 0u; at < count; at += 1u)
        {
            // a reach is below PHYSICS_REACHES, which fits a byte
            batched->order[filled] = (unsigned char)at;
            filled += (batch_of[at] == batch) ? 1u : 0u;
        }
        // an end is at most PHYSICS_REACHES, which fits a byte
        batched->batch_end[batch] = (unsigned char)filled;
    }
    batched->batches = batches;
    return 1;
}

// The reach `reach` on the targets of `ragdoll`, with `below` the set of the points under its end
static void reach_solved(PhysicsRagdoll *ragdoll, const PhysicsReach *reach, const embed_u32 *below)
{
    const unsigned int joint = (reach->joint != PHYSICS_NO_PARENT) ? reach->joint : reach->root;
    const embed_i64 root_x = ragdoll->target_x[reach->root];
    const embed_i64 root_y = ragdoll->target_y[reach->root];
    const embed_i64 joint_x = ragdoll->target_x[joint];
    const embed_i64 joint_y = ragdoll->target_y[joint];
    const embed_i64 end_x = ragdoll->target_x[reach->end];
    const embed_i64 end_y = ragdoll->target_y[reach->end];
    const embed_i64 upper_x = joint_x - root_x;
    const embed_i64 upper_y = joint_y - root_y;
    const embed_i64 lower_x = end_x - joint_x;
    const embed_i64 lower_y = end_y - joint_y;
    // a bone inside 512 pixels squared is below 2 to the power 51, and its root holds with a sign
    const embed_i64 upper = (embed_i64)arith_root_whole((embed_u64)((upper_x * upper_x) + (upper_y * upper_y)));
    const embed_i64 lower = (embed_i64)arith_root_whole((embed_u64)((lower_x * lower_x) + (lower_y * lower_y)));
    const embed_i64 across = (embed_i64)reach->target_x - root_x;
    const embed_i64 down = (embed_i64)reach->target_y - root_y;
    // a place inside 16384 pixels squared is below 2 to the power 62, and its root holds with a sign
    const embed_i64 distance = (embed_i64)arith_root_whole((embed_u64)((across * across) + (down * down)));
    const embed_i64 whole = upper + lower;
    const embed_i64 softness = reach->softness;
    const embed_i64 over = (distance - whole) + softness;
    const embed_i64 span = (softness > 0) ? (2 * softness) : 1;
    const embed_i64 part = (over * PHYSICS_ONE) / span;
    // the share eases a reach past its start alone, and the bounds from 0 to 1 keep its square small for each other one
    const embed_i64 begun = (part > 0) ? part : 0;
    const embed_i64 short_share = ((begun < PHYSICS_ONE) ? begun : PHYSICS_ONE) - PHYSICS_ONE;
    const embed_i64 eased =
        over - ((softness * (PHYSICS_ONE - ((short_share * short_share) / PHYSICS_ONE))) / PHYSICS_ONE);
    const embed_i64 wanted = ((softness > 0) && (over > 0)) ? (distance - eased) : distance;
    const embed_i64 apart = (upper > lower) ? (upper - lower) : (lower - upper);
    const embed_i64 kept = (wanted < whole) ? wanted : whole;
    const embed_i64 length = (kept > apart) ? kept : apart;
    const embed_i64 chord = length + ((length == 0) ? 1 : 0);
    const embed_i64 along = ((upper * upper) - (lower * lower) + (length * length)) / (2 * chord);
    const embed_i64 rise_square = (upper * upper) - (along * along);
    // a square at least 0 and below 2 to the power 51 has a root that holds with a sign
    const embed_i64 rise = (embed_i64)arith_root_whole((embed_u64)((rise_square > 0) ? rise_square : 0));
    const embed_i64 side = (embed_i64)reach->bend;
    const embed_i64 lift = rise * side;
    const embed_i64 divisor = distance + ((distance == 0) ? 1 : 0);
    // each new place lies inside 1024 pixels of the root, and each change of a target fits 32 bits
    const embed_i32 joint_across = (embed_i32)((root_x + (((along * across) + (lift * down)) / divisor)) - joint_x);
    const embed_i32 joint_down = (embed_i32)((root_y + (((along * down) - (lift * across)) / divisor)) - joint_y);
    const embed_i32 end_across = (embed_i32)((root_x + ((length * across) / divisor)) - end_x);
    const embed_i32 end_down = (embed_i32)((root_y + ((length * down) / divisor)) - end_y);
    const embed_i32 mix = (distance != 0) ? reach->mix : 0;
    ragdoll->target_x[joint] += ragdoll_share(joint_across, mix);
    ragdoll->target_y[joint] += ragdoll_share(joint_down, mix);
    const embed_i32 move_x = ragdoll_share(end_across, mix);
    const embed_i32 move_y = ragdoll_share(end_down, mix);
    ragdoll->target_x[reach->end] += move_x;
    ragdoll->target_y[reach->end] += move_y;
    for (unsigned int at = 0u; at < ragdoll->count; at += 1u)
    {
        const embed_i32 under = -(embed_i32)((below[at / 32u] >> (at % 32u)) & 1u);
        ragdoll->target_x[at] += move_x & under;
        ragdoll->target_y[at] += move_y & under;
    }
}

// The reaches of `args`, in the order of their batches. `lanes` takes each batch in one vector, where the target has
// vectors
static void reach_all(const PhysicsCfg *args, int lanes)
{
    PhysicsRagdoll *const ragdoll = args->ragdoll;
    // reach_batched fills each part that the solve reads
    RagdollReaches batched;
    const unsigned int count = args->count;
    if ((count == 0u) || (count > PHYSICS_REACHES) || (ragdoll->count > PHYSICS_POINTS) ||
        !reach_batched(ragdoll, args->reaches, count, &batched))
    {
        return;
    }
    unsigned int first = 0u;
    for (unsigned int batch = 0u; batch < batched.batches; batch += 1u)
    {
        const unsigned int end = batched.batch_end[batch];
#if RAGDOLL_VECTOR
        if (lanes)
        {
            physics_ragdoll_reached_lanes(ragdoll, args->reaches, &batched, first, end);
            first = end;
            continue;
        }
#else
        (void)lanes;
#endif
        for (unsigned int at = first; at < end; at += 1u)
        {
            const unsigned int reach = batched.order[at];
            reach_solved(ragdoll, &args->reaches[reach], &batched.below[reach * batched.words]);
        }
        first = end;
    }
}

void physics_ragdoll_reached(const PhysicsCfg *args)
{
    reach_all(args, 1);
}

void physics_ragdoll_reached_scalar(const PhysicsCfg *args)
{
    reach_all(args, 0);
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// physics_ragdoll_internal.h: the tables of one ragdoll step, and the math that the scalar form and the lanes share.
// The step fills the tables for each point once, the parents first. Then each joint, each link and each move reads
// its point in them. The lanes take the same operators of C on each lane, and so each lane gives the scalar value
#ifndef PHYSICS_RAGDOLL_INTERNAL_H
#define PHYSICS_RAGDOLL_INTERNAL_H
#include "embed_compiler_directives.h"
#include "physics_internal.h"

#if EMBED_HAS_VECTOR_SIZE && EMBED_HAS_BUILTIN(__builtin_convertvector) &&                                             \
    EMBED_HAS_BUILTIN(__builtin_elementwise_sqrt) && EMBED_HAS_BUILTIN(__builtin_elementwise_min) &&                   \
    EMBED_HAS_BUILTIN(__builtin_elementwise_max)
#define RAGDOLL_VECTOR 1
#else
#define RAGDOLL_VECTOR 0
#endif

// the most of a part of a bone in 1/64 of a pixel, 512 pixels
#define RAGDOLL_COARSE_MOST 32767

// The tables of one step, for each point. `weight` is the weight of the point in the turn of a joint, its inverse mass
// as a share of the most. A root is heavy by the stiffness, and takes less.
//
// `led` is its weight in the turn of a joint
// below it, which the stiffness takes off too. Thus a body that a strength holds leads its limbs, and the push of a
// limb does not ring in the joints above it. `based` is all ones where the joint of the point has a base, else 0. A
// joint with no base turns against the world, and its point takes the whole turn. `given` is the share of a link that
// the parent of the point takes. The stiffness takes off that share as well.
//
// `turns_parent` and `turns_base` are all ones where the joint of the point also moves its parent and its base, else 0.
// The joint of a loose point moves only the loose points above it. Thus a cloth follows its body and does not steer it.
// `leads` is 0 where the point is loose and its parent is not, else all ones. The link of such a point never moves the
// parent, and a cloth that friction holds to the floor does not hold the body.
//
// `spring` and `damper` are the shares of the gap and of the change of the gap that its drive takes in one substep.
// `rooted` is all ones for a root, else 0. The drive of a root pulls it toward its target, and the drive of a joint
// turns it toward the angle of its pose. `gravity_x` and `gravity_y` are its gravity of one substep, after the share
// that its drive holds.
//
// `radius` is the radius of the point against the tiles and the floor. A pose already puts its feet on the ground, and
// thus a ragdoll with a stiffness has none.
//
// Each substep fills the rest. `speed` is the move of the point in one substep, and `before` that move before the
// substep solves the constraints. `start` is its place at the start of the substep. `move` is the move of its target in
// the substep. `block` is the depth of its contact, the part of its move that the tiles and the floor stop.
//
// `side` is the way from the point to the side of its body that a contact stops on that axis. It is below 0 for the
// left and the top.
//
// `press` is the whole speed that the contact takes from the point: the depth and the move up to the contact. By the
// law of Coulomb, the friction is a share of it. `held` is all ones where static friction holds the point, else 0.
// `contact` is its place after the contacts, which the last links move from against the tiles.
//
// `low_*` and `high_*` are the cosine and the sine of the limits of its joint in 16.16, as the mirror gives them.
// `wide` is all ones where the limits span more than half a turn, and `limit` all ones where the joint has a limit.
// Then come the shares of the contact on each axis, after the mix with the surface of its tile. `grip` is the static
// friction, `rub` the dynamic friction and `back` the restitution. Last come those shares of the ragdoll itself, and
// the least speed into a contact that comes back on each axis.
//
// The tables lie one after the other in the room of the step, each at the count of the ragdoll. Thus the tables of a
// small ragdoll stay near each other
#define RAGDOLL_STEP_TABLES 42u
typedef struct
{
    embed_i32 *weight;
    embed_i32 *led;
    embed_i32 *based;
    embed_i32 *turns_parent;
    embed_i32 *turns_base;
    embed_i32 *leads;
    embed_i32 *given;
    embed_i32 *spring;
    embed_i32 *damper;
    embed_i32 *rooted;
    embed_i32 *gravity_x;
    embed_i32 *gravity_y;
    embed_i32 *radius;
    embed_i32 *speed_x;
    embed_i32 *speed_y;
    embed_i32 *before_x;
    embed_i32 *before_y;
    embed_i32 *start_x;
    embed_i32 *start_y;
    embed_i32 *move_x;
    embed_i32 *move_y;
    embed_i32 *block_x;
    embed_i32 *block_y;
    embed_i32 *side_x;
    embed_i32 *side_y;
    embed_i32 *press_x;
    embed_i32 *press_y;
    embed_i32 *held;
    embed_i32 *contact_x;
    embed_i32 *contact_y;
    embed_i32 *low_cosine;
    embed_i32 *low_sine;
    embed_i32 *high_cosine;
    embed_i32 *high_sine;
    embed_i32 *wide;
    embed_i32 *limit;
    embed_i32 *grip_x;
    embed_i32 *grip_y;
    embed_i32 *rub_x;
    embed_i32 *rub_y;
    embed_i32 *back_x;
    embed_i32 *back_y;
    embed_i32 static_friction;
    embed_i32 dynamic_friction;
    embed_i32 restitution;
    embed_i32 rebound_x;
    embed_i32 rebound_y;
} RagdollStep;

// The words of 32 bits of a set of `count` points, one bit for each point, and the most words of a set
#define RAGDOLL_SET_WORDS(count_) (((count_) + 31u) / 32u)
#define RAGDOLL_SET_MOST RAGDOLL_SET_WORDS(PHYSICS_POINTS)

// The batches of the reaches of one call. `below` holds the points under the end of each reach as a set of `words`
// words. `order` holds the reaches in the order of the batches, with one more place that the fill writes past the last
// reach. `batch_end` holds the end of each batch in `order`. A reach goes in the first batch after each batch that it
// meets, and so two reaches that meet keep the order of the call
typedef struct
{
    embed_u32 below[PHYSICS_REACHES * RAGDOLL_SET_MOST];
    unsigned int words;
    unsigned char order[PHYSICS_REACHES + 1u];
    unsigned char batch_end[PHYSICS_REACHES];
    unsigned int batches;
} RagdollReaches;

// whether the point `at` of `ragdoll` has the mark `mark`, a PHYSICS_MARK_* bit
static inline int ragdoll_marked(const PhysicsRagdoll *ragdoll, unsigned int at, unsigned int mark)
{
    return (ragdoll->marks[at] & mark) != 0u;
}

// the point `at` put into the set `set`
static inline void ragdoll_set_put(embed_u32 *set, unsigned int at)
{
    set[at / 32u] |= (embed_u32)1u << (at % 32u);
}

// whether the two sets `one` and `other` of `words` words share a point
static inline int ragdoll_set_meets(const embed_u32 *one, const embed_u32 *other, unsigned int words)
{
    embed_u32 shared = 0u;
    for (unsigned int word = 0u; word < words; word += 1u)
    {
        shared |= one[word] & other[word];
    }
    return shared != 0u;
}

// The mass of each of the `count` points of `ragdoll` into `masses`, all 0 before. Each end of a bone takes half of its
// mass, and a root takes the whole lump
static inline void ragdoll_masses(const PhysicsRagdoll *ragdoll, unsigned int count, embed_i64 *masses)
{
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        const unsigned int parent = ragdoll->parent[at];
        const int jointed = parent < at;
        const embed_i64 mass = ragdoll->mass[at];
        // a mass below 2^25 and the sum of PHYSICS_POINTS of them below 2^35
        masses[at] += jointed ? (mass / 2) : mass;
        masses[jointed ? parent : at] += jointed ? (mass - (mass / 2)) : 0;
    }
}

// the share `share` in 16.16 of `value`, rounded toward 0
static inline embed_i32 ragdoll_share(embed_i32 value, embed_i32 share)
{
    // a value inside 32768 pixels times a share of at most 65536 fits 64 bits, and the quotient fits the value
    return (embed_i32)(((embed_i64)value * (embed_i64)share) / PHYSICS_ONE);
}

// a part of a bone in 16.16 as 1/64 of a pixel, kept inside 512 pixels
static inline embed_i64 ragdoll_coarse(embed_i32 value)
{
    const embed_i64 coarse = (embed_i64)(value / 1024);
    const embed_i64 most = RAGDOLL_COARSE_MOST;
    return (coarse > most) ? most : ((coarse < -most) ? -most : coarse);
}

// the base of the joint of `at` in `ragdoll`, or its parent where it has none. A base at its parent gives a reference
// bone of no length
static inline unsigned int ragdoll_base(const PhysicsRagdoll *ragdoll, unsigned int at)
{
    const unsigned int base = ragdoll->base[at];
    return (base < PHYSICS_POINTS) ? base : ragdoll->parent[at];
}

// The lever of a bone is the turn of its angle for a move of its end across and down. It has 24 bits below the point,
// for each 1/64 of a pixel. A bone shorter than a pixel takes the lever of a pixel. A lever is at most 2 to the power
// 18
typedef struct
{
    embed_i64 x;
    embed_i64 y;
} RagdollLever;

// the least square of a bone of a lever, the square of one pixel in 1/64 of a pixel
#define RAGDOLL_LEVER_LEAST 4096LL
// one in a lever, and the levers times the moves in 16.16 over one turn in 16.16
#define RAGDOLL_LEVER_ONE (1LL << 24)
#define RAGDOLL_LEVER_TURN (1LL << 18)

// the lever of the bone `x`, `y` in 1/64 of a pixel, each inside 2 to the power 15
static inline RagdollLever ragdoll_lever(embed_i64 x, embed_i64 y)
{
    const embed_i64 square = (x * x) + (y * y);
    const embed_i64 divisor = (square > RAGDOLL_LEVER_LEAST) ? square : RAGDOLL_LEVER_LEAST;
    return (RagdollLever){(-y * RAGDOLL_LEVER_ONE) / divisor, (x * RAGDOLL_LEVER_ONE) / divisor};
}

// `value` kept inside `-most` and `most`, with `most` at 0 or above
static inline embed_i32 ragdoll_clamped(embed_i32 value, embed_i32 most)
{
    const embed_i32 low = (value < -most) ? -most : value;
    return (low > most) ? most : low;
}

// the size of `value`, which stays above the least value of 32 bits
static inline embed_i32 ragdoll_size(embed_i32 value)
{
    return (value < 0) ? -value : value;
}

// The move of a target from `before` to `after` up to the end of the substep `substep`, from the start of the step
static inline embed_i32 ragdoll_part(embed_i32 before, embed_i32 after, unsigned int substep)
{
    // two targets lie inside 32768 pixels of each other, and their gap times PHYSICS_SUBSTEPS fits 64 bits
    return (embed_i32)((((embed_i64)after - (embed_i64)before) * (embed_i64)substep) / (embed_i64)PHYSICS_SUBSTEPS);
}

#if RAGDOLL_VECTOR
// The joints of `ragdoll` in `order` from `first` to `end`, at most PHYSICS_LANES, in one vector of lanes. A batch has
// no two joints that meet, and the lanes give the places of one joint after the other
void physics_ragdoll_bent_lanes(PhysicsRagdoll *ragdoll, const RagdollStep *step, unsigned int first, unsigned int end);
// the limits of the joints of `ragdoll` in `order` from `first` to `end` in one vector of lanes, as the joints above
void physics_ragdoll_limited_lanes(PhysicsRagdoll *ragdoll, const RagdollStep *step, unsigned int first,
                                   unsigned int end);
// The links of the joints of `ragdoll` in `order` from `first` to `end` in one vector of lanes, as the joints above.
// `after` is all ones after the contacts, where friction holds its points, else 0
void physics_ragdoll_linked_lanes(PhysicsRagdoll *ragdoll, const RagdollStep *step, unsigned int first,
                                  unsigned int end, embed_i32 after);
// the move of PHYSICS_LANES points of `ragdoll` from `at` in the substep `substep` from 1, and the drive of each root
void physics_ragdoll_moved_lanes(PhysicsRagdoll *ragdoll, RagdollStep *step, unsigned int at, unsigned int substep);
// the floor `floor` and the static friction of PHYSICS_LANES points of `ragdoll` from `at`, after the tiles
void physics_ragdoll_floored_lanes(PhysicsRagdoll *ragdoll, RagdollStep *step, unsigned int at, embed_i32 floor);
// the speed, the restitution and the dynamic friction of PHYSICS_LANES points of `ragdoll` from `at`, after the solve
void physics_ragdoll_sped_lanes(const PhysicsRagdoll *ragdoll, RagdollStep *step, unsigned int at);
// The reaches at `reaches` in `order` of `batched` from `first` to `end` in one vector of lanes, on the targets of
// `ragdoll`. No two reaches of a batch meet, and so the lanes give the targets of one reach after the other
void physics_ragdoll_reached_lanes(PhysicsRagdoll *ragdoll, const PhysicsReach *reaches, const RagdollReaches *batched,
                                   unsigned int first, unsigned int end);
#endif

#endif

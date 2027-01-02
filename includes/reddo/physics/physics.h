// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// physics.h: the physics of the pose of a skeleton and of the world of a game, on one fixed step. The clock turns the
// time since the last call into whole steps, and it keeps the rest for the next call. The spring is the spring of the
// physics constraint of Spine. One step pulls its offset back to 0 by its strength, and slows it by its damping.
//
// The world of a game moves in 16.16, the place of a pixel times 65536, so that each run of the same inputs gives the
// same places. The motion is that of GameMaker for each tick: friction, then gravity, then the move. The sweep finds
// each pair of boxes that overlap. The tiles stop a box at the edge of a solid tile. A ragdoll is points that links
// join, each pulled toward the place that its pose gives.
//
// Each call works on the records that the caller gives, and takes no memory (physics_clock.c, physics_spring.c,
// physics_motion.c, physics_sweep.c, physics_tiles.c, physics_ragdoll.c, physics_ragdoll_limit.c)
#ifndef PHYSICS_H
#define PHYSICS_H
#include "embed_dispatch_layout.h"
#include "embed_types.h"

typedef struct PhysicsCfg PhysicsCfg;

// the most steps that one call of the clock gives, where the caller gives no cap of its own
#define PHYSICS_STEPS 1024u

// one pixel in 16.16
#define PHYSICS_ONE 65536

// The answers of the sweep. The first gives each pair. The second has more pairs than the room, and gives the count
#define PHYSICS_SWEPT 0u
#define PHYSICS_FULL 1u

// the sides of a box that a move against the tiles stops at, one bit for each
#define PHYSICS_HIT_LEFT 1u
#define PHYSICS_HIT_RIGHT 2u
#define PHYSICS_HIT_TOP 4u
#define PHYSICS_HIT_BOTTOM 8u

// The tiles of a place outside a grid of tiles. With open edges, each place outside the grid is open. With clamped
// edges, a line outside the grid takes the tiles of the nearest line at the edge. Thus a wall at the edge of the grid
// goes on past it, and an open tile at the edge stays open past it
#define PHYSICS_EDGES_OPEN 0u
#define PHYSICS_EDGES_CLAMPED 1u

// The bits of an inverse mass or an inverse inertia below the point, 8.24. Thus an inverse holds a mass from 1/128 up,
// and the inverse of a mass of 70 keeps 18 bits
#define PHYSICS_INVERSE_SHIFT 24
// pi in 16.16, and pi / 2 and pi in 2.30
#define PHYSICS_PI 205887
#define PHYSICS_HALF_PI_FINE 1686629713LL
#define PHYSICS_PI_FINE 3373259426LL
// the fine unit of a sine and a cosine, 2.30
#define PHYSICS_FINE_SHIFT 30

// The bodies of a world, a table for each value with `count` rows. Each holds its place, its speed, its gravity and
// its friction, each in 16.16 for each tick. Then come its angle in radians and its spin in radians for each tick,
// each in 16.16. Last come its inverse mass and its inverse inertia, each in 8.24. An inverse of 0 is a body that an
// impulse does not move or turn
typedef struct
{
    embed_i32 *x;
    embed_i32 *y;
    embed_i32 *hspeed;
    embed_i32 *vspeed;
    embed_i32 *gravity_x;
    embed_i32 *gravity_y;
    embed_i32 *friction;
    embed_i32 *angle;
    embed_i32 *spin;
    embed_i32 *inverse_mass;
    embed_i32 *inverse_inertia;
    unsigned int count;
} PhysicsBodies;

// The impulses on the bodies of a world, a table for each value with a row for each body. `jx` and `jy` are the
// impulse, a mass times a speed, in 16.16. `rx` and `ry` are the place that it acts on, from the center of the mass of
// the body, in 16.16. A row with an impulse of 0 moves nothing
typedef struct
{
    const embed_i32 *rx;
    const embed_i32 *ry;
    const embed_i32 *jx;
    const embed_i32 *jy;
} PhysicsImpulses;

// The mass of a body of bones. `mass` is its whole mass in 16.16, and `inverse_mass` is its inverse in 8.24. `x` and
// `y` are the center of its mass in 16.16. `inertia` is its moment of inertia about that center, a mass times the
// square of pixels in 16.16. `inverse_inertia` is its inverse in 8.24
typedef struct
{
    embed_i32 mass;
    embed_i32 inverse_mass;
    embed_i32 x;
    embed_i32 y;
    embed_i64 inertia;
    embed_i32 inverse_inertia;
} PhysicsMass;

// A box of a body in 16.16, from its left and top edges up to its right and bottom edges, which it does not hold. Then
// comes the body that it belongs to
typedef struct
{
    embed_i32 left;
    embed_i32 top;
    embed_i32 right;
    embed_i32 bottom;
    unsigned int body;
} PhysicsBox;

// two bodies whose boxes overlap, the lower first
typedef struct
{
    unsigned int one;
    unsigned int other;
} PhysicsPair;

// The place where a sweep stops at a full room. It has the box of each list, and the box that the test comes to
// next. All are 0 for a sweep that begins
typedef struct
{
    unsigned int at;
    unsigned int fixed_at;
    unsigned int next;
} PhysicsSweepPlace;

// The surface of a solid tile: its static friction, its dynamic friction and its restitution, each from 0 to 1 in
// 16.16. A share of PHYSICS_NO_SHARE is one that the tile does not give
#define PHYSICS_NO_SHARE (-1)
typedef struct
{
    embed_i32 static_friction;
    embed_i32 dynamic_friction;
    embed_i32 restitution;
} PhysicsTileSurface;

// A grid of tiles, `columns` across and `rows` down. `solid` holds a byte for each tile row by row, and `solid_down`
// holds the same bytes column by column. The reader of the map fills both as it reads each tile. A byte of 0 is open,
// and any other byte is solid. `width` and `height` are the sides of a tile in 16.16, each above 0.
//
// A byte of 1 is a solid tile with no surface of its own. A byte above it names the surface of the tile, from 2 for the
// first of the `surfaces_count` at `surfaces`. EMBED_NULL is none
//
// The grid starts at the place 0, 0. `edges` is PHYSICS_EDGES_OPEN or PHYSICS_EDGES_CLAMPED, and it gives the tiles
// of a place outside the grid
typedef struct
{
    const unsigned char *solid;
    const unsigned char *solid_down;
    unsigned int columns;
    unsigned int rows;
    embed_i32 width;
    embed_i32 height;
    unsigned int edges;
    const PhysicsTileSurface *surfaces;
    unsigned int surfaces_count;
} PhysicsTiles;

// A clock of fixed steps: the time of one step in seconds, the time not yet stepped, and the most steps of one call. A
// cap of 0 takes PHYSICS_STEPS
typedef struct
{
    float step;
    float remaining;
    unsigned int cap;
} PhysicsClock;

// a spring: its offset from rest, and its velocity
typedef struct
{
    float offset;
    float velocity;
} PhysicsSpring;

// The most points of one ragdoll: one at each end of each bone of the largest skeleton. Then the parent of a point with
// no link, and the substeps of one step. Each substep moves the points and solves each constraint once
#define PHYSICS_POINTS 512u
#define PHYSICS_NO_PARENT 65535u
#define PHYSICS_SUBSTEPS 4u
// The lanes of one vector of the ragdoll step, and the most joints of one batch
#define PHYSICS_LANES 8u
// The least stiffness of the drive of a joint with a base, in 16.16. It is below the pull of the gravity on a limb, and
// thus a limp ragdoll folds under its own weight. Its damper is the friction of the joint, which brings a limp limb to
// rest
#define PHYSICS_TONE (PHYSICS_ONE / 64)
// the most bend of a joint between two loose points, 0.6 radians in 16.16
#define PHYSICS_LOOSE_BEND ((PHYSICS_ONE * 6) / 10)

// The most mass of one bone of a ragdoll, in 16.16. The sums of the mass of a ragdoll stay inside 64 bits by it
#define PHYSICS_BONE_MASS_MOST (512 * PHYSICS_ONE)

// A ragdoll: points that links join, as Verlet keeps them. Each point has its place, and its place one step before.
// The move between the two is its speed. Each point also has its target, now and one step before, where its pose puts
// it.
//
// Each point links to its parent, PHYSICS_NO_PARENT for none, and the parent comes first. The link keeps the length
// `rest`. A point is upright, 1, on the line of the body from the root up. Each value is in 16.16.
//
// `mass` is the mass of the bone from the parent to the point, as a rod, from 0 to PHYSICS_BONE_MASS_MOST. The mass of
// a root is a lump at the root. Each end of a bone takes half of its mass.
//
// `radius` is the thickness of the body about
// the point, at 0 or above. A contact of a limp body, whose stiffness is 0, keeps the point that far from a surface. A
// point that starts nearer goes no nearer. A body with a stiffness stands on its points.
//
// Next are the batches of the joints that physics_ragdoll_batched gives. `order` holds the point of each joint, in the
// order of the batches. Each batch ends at its `batch_end` in `order`, and `batches` counts them. `parent_share` holds
// the share of the move of a link that the parent of each point takes, by the masses of the two ends.
//
// `base` is the point at the start of the reference bone of each joint, which ends at the parent of the joint. It is
// the parent of the parent. A joint on a root takes the first upright child of the root, other than itself. A joint
// with no such point has PHYSICS_NO_PARENT, and its drive aims the bone of its pose in the space of the world.
//
// `marks` holds the PHYSICS_MARK_* bits of each point. A loose point is one that the strength of the body does not
// drive, such as the end of a scarf. The point swings from the body as a point of a limp body does, and a body with a
// strength takes no pull from it.
//
// `swing` is the stiffness of the own drive of a loose point. `drag` is the share of its speed that the air takes in
// one step. Thus it trails. Each is in 16.16, and only a loose point reads them.
//
// The joint between two loose points bends at most PHYSICS_LOOSE_BEND from its first pose. Thus a chain of them makes a
// curve and no fold. The joint of a loose point on the body has no limit. With the mark PHYSICS_MARK_HELD,
// it bends as one between two loose points does.
//
// A pinned point rides on a bone of the body, such as the root of hair on a head. The bone
// goes from the parent of the point to the point `pin_tip`. Each substep puts the point at its place on that bone, as
// the targets have it. No joint solves such a point, and it pulls on nothing.
//
// Last are the limits of the joints. `low` and `high` are the least and the most angle of the bone of a point from
// its reference bone, in radians in 16.16. A positive angle turns from x toward y. The angles go from low up to high,
// less than a whole turn. A limited point has a joint with a limit, and a joint with no base has none.
//
// Each table has room for the `room` points that physics_ragdoll_laid got, and `count` of them are in use. The tables
// lie in one cell of the caller, and a copy of this record names the same tables
#define PHYSICS_MARK_LOOSE 1u
#define PHYSICS_MARK_HELD 2u
#define PHYSICS_MARK_PINNED 4u
#define PHYSICS_MARK_LIMITED 8u
typedef struct
{
    embed_i32 *x;
    embed_i32 *y;
    embed_i32 *x_previous;
    embed_i32 *y_previous;
    embed_i32 *target_x;
    embed_i32 *target_y;
    embed_i32 *target_x_previous;
    embed_i32 *target_y_previous;
    embed_i32 *rest;
    embed_i32 *mass;
    embed_i32 *radius;
    embed_i32 *swing;
    embed_i32 *drag;
    embed_i32 *parent_share;
    embed_i32 *low;
    embed_i32 *high;
    embed_u16 *parent;
    embed_u16 *pin_tip;
    embed_u16 *order;
    embed_u16 *batch_end;
    embed_u16 *base;
    unsigned char *upright;
    unsigned char *marks;
    unsigned int room;
    unsigned int count;
    unsigned int batches;
} PhysicsRagdoll;

// The range of the angle of a joint over a set of poses, in radians in 16.16, with no margin. `counted` is 1 where a
// pose gives the joint an angle. A joint with no base has no range
typedef struct
{
    embed_i32 least;
    embed_i32 most;
    embed_i32 counted;
} PhysicsRange;

// The most reaches of one ragdoll in one step: one for each constraint of the largest skeleton
#define PHYSICS_REACHES 64u

// A reach of a limb of a ragdoll toward a place, as the ik constraint of Spine reaches. `root` is the point at the
// start of the limb, and `joint` the point at its bend, PHYSICS_NO_PARENT for a limb of one bone. `end` is the point at
// its end. The place `target_x`, `target_y` is in the space of the world.
//
// `mix` is the share of the way from the pose to the reach. `softness` is the pixels short of the whole length where
// the limb begins to slow. Each is in 16.16.
// `bend` is 1 or -1, the side of the joint, as the bend direction of Spine gives it
typedef struct
{
    embed_u16 root;
    embed_u16 joint;
    embed_u16 end;
    embed_i32 target_x;
    embed_i32 target_y;
    embed_i32 mix;
    embed_i32 softness;
    embed_i32 bend;
} PhysicsReach;

// The `elapsed` seconds added to `clock`. The answer is the count of whole steps in the time not yet stepped, at most
// the cap. The rest of a step stays for the next call. The whole steps past the cap do not stay, as a game drops the
// ticks that it cannot run. A step of 0 or less, or an `elapsed` below 0, gives no step
unsigned int physics_clock_steps(const PhysicsCfg *args);

// One step of `step` seconds of `spring`, as the physics constraint of Spine steps it. The velocity takes the force
// less the offset times `strength`, times `mass_step`. `mass_step` is the inverse of the mass times the step. Then the
// offset takes the velocity times the step, and the velocity takes the damping of one step
void physics_spring_stepped(const PhysicsCfg *args);

// The damping of one step of `step` seconds, from the damping `damping` of one sixtieth of a second, as Spine gives it
float physics_spring_damping(const PhysicsCfg *args);

// One tick of the motion of each of `bodies`, as GameMaker moves an instance. Friction takes its amount off the speed,
// and stops a body slower than that. Then the speed takes the gravity, and the place takes the speed. The angle takes
// the spin. The vector form moves eight bodies at a time where the target has vectors.
//
// A place wraps past 32768 pixels from 0, and an angle past 32768 radians. A speed must stay below 16384 pixels for
// each tick, or the friction wraps
void physics_motion_moved(const PhysicsCfg *args);
// the same tick, one body at a time: the reference that the check holds the vector form to
void physics_motion_moved_scalar(const PhysicsCfg *args);
// The gravity of `gravity` pixels for each tick toward `direction` in degrees, put in 16.16 in `pull_out` as x and y.
// The direction is that of GameMaker: 0 is to the right, 90 is up, and 270 is down. A game finds it once, where the
// gravity changes
void physics_motion_pulled(const PhysicsCfg *args);

// Each pair of the `count` boxes at `boxes` that overlap, into `pairs_out`, which has room for `room` pairs. The boxes
// first go in the order of their left edges, which `scratch`, with room for `count` boxes, helps sort. Then one sweep
// across them tests each box against the boxes that start before its right edge. The count of the pairs goes into
// `pairs_count_out`. The answer is PHYSICS_SWEPT, or PHYSICS_FULL where the count passes the room. A full sweep writes
// the pairs up to the room.
//
// With a `place`, the sweep begins there and stops at a full room. It then puts its place into `place`, gives the count
// of the pairs that it wrote, and answers PHYSICS_FULL. Thus a call after each PHYSICS_FULL gives each pair one time
unsigned int physics_sweep_pairs(const PhysicsCfg *args);
// The pairs of a box of `boxes` with a box of `fixed`, both lists sorted by their left edges, into `pairs_out` as
// physics_sweep_pairs gives them. `one` of each pair is the body of the box of `boxes`, and `other` that of the box of
// `fixed`. No pair is of two boxes of one list
unsigned int physics_sweep_crossed(const PhysicsCfg *args);
// The `count` boxes at `boxes` in the order of their left edges, with `scratch`, room for `count` boxes. Two boxes with
// the same left edge keep their order
void physics_sweep_sorted(const PhysicsCfg *args);

// The impulse of each row of `impulses` on the body of the same row of `bodies`. The speed takes the impulse times the
// inverse mass. The spin takes the turn of the impulse about the center, rx * jy - ry * jx, times the inverse inertia.
// The vector form takes eight bodies at a time where the target has vectors, in lanes of 64 bits.
//
// The place of an impulse must stay inside 16384 pixels and the impulse inside 32768, or the turn wraps. The speed and
// the spin that one impulse adds must stay inside 32768 for each tick, or they wrap
void physics_body_impulsed(const PhysicsCfg *args);
// the same impulses, one body at a time: the reference that the check holds the vector form to
void physics_body_impulsed_scalar(const PhysicsCfg *args);
// The mass of `ragdoll` into `mass_out`, from the places of its points, or from its targets where `posed` is 1. Each
// bone is a rod from its point to its parent, with its mass at its middle. The inertia of a rod about its middle is
// its mass times the square of its length, over 12. The parallel axis adds its mass times the square of the way from
// its middle to the center. A root adds its lump at its place.
//
// A ragdoll with no mass has a center at its first point, and each inverse is 0. A point must stay inside 512 pixels of
// the first point, or the sums wrap. An inverse past the most of 8.24 stays at that most
void physics_body_massed(const PhysicsCfg *args);
// The spin of each of `bodies` kept to its angular momentum where its inertia changes. `inertia` holds the inertia of
// each body before, and `bodies` holds the inverse after. The spin takes the spin times the inertia before, times the
// inverse after. The inertia must change by less than 128 times in one call, or the share wraps
void physics_body_spun(const PhysicsCfg *args);
// The targets of `ragdoll` turned by `angle` radians in 16.16 about the place `center_x`, `center_y`. A positive
// angle turns from x toward y. Each target must stay inside 16384 pixels of the place
void physics_body_turned(const PhysicsCfg *args);
// The mass of the box `box` into `mass_out`, of `density` mass for each square pixel in 16.16, as GameMaker gives the
// mass of a fixture. The center is the middle of the box. The inertia of a box about its middle is its mass times the
// sum of the squares of its sides, over 12. Each side must fit 32 bits, and the density must be 16 at most. A mass past
// the most of 16.16 stays at that most
void physics_body_boxed(const PhysicsCfg *args);

// The box `box` moved by `dx` across, then by `dy` down, against `tiles`. Each move stops at the edge of the first
// solid tile on its way. The answer holds a PHYSICS_HIT_* bit for each side that stops, and for the side of the solid
// tiles that a box goes off. The whole move goes into `went_out`, across and then down, EMBED_NULL for none. An edge
// that goes past the end of the places stays at that end, and the move does not change by it.
//
// A box that lies on a solid tile first goes off it to open tiles inside the grid. That move goes down to the edge of
// a row, or not down. It also goes across to the edge of a column, or not across. Of these, the move with the least
// sum of its two sizes goes. Thus a box where a wall meets a floor goes up and across, and not through the wall
unsigned int physics_tiles_moved(const PhysicsCfg *args);

// The bytes of the tables of a ragdoll of `count` points, a multiple of 8. The room goes up to whole blocks of
// PHYSICS_LANES points
unsigned long long physics_ragdoll_bytes(const PhysicsCfg *args);
// The tables of `ragdoll` laid in `cell`, which has physics_ragdoll_bytes for `count` points and starts at a multiple
// of
// 8. The call writes the record alone, with a count of 0 points. The caller clears the cell where it starts a ragdoll
void physics_ragdoll_laid(const PhysicsCfg *args);

// One step of `ragdoll`, as an active ragdoll moves, in PHYSICS_SUBSTEPS substeps. The speed of a point is its move
// from its place one step before. Each substep moves each point by its speed and by the gravity `pull_x`, `pull_y`.
// Then it solves the drives, the limits, the links and the contacts once, as extended position based dynamics solves
// them, and the links again. The move of each point in the substep is then its speed.
//
// A drive pulls a point toward a place with a stiffness and a damping, each in 16.16. The stiffness s is the share of
// the gap that the spring alone closes in one step. `damping_ratio` is the share of the critical damping. In one
// substep of n the spring closes c = 1 - (1 - s) to the power 1 / n. Its spring is then a = c / (1 - c), with the
// frequency t = root(a), and its damper b = 2 * z * t for a ratio z.
//
// The drive takes a / (1 + a + b) of the gap and b / (1 + a + b) of the change of the gap in the substep. This is the
// drive with the compliance 1 / a of extended position based dynamics. Thus a drive is the same for each mass and each
// count of substeps. A stiffness of PHYSICS_ONE is rigid, and a ratio of PHYSICS_ONE comes to its place with no
// overshoot. The damping acts on the speed of the point from the speed of its place. Thus a drive follows a place that
// moves with no lag.
//
// The drive of a root pulls it toward its target with the stiffness `stiffness`. The drive of each joint turns its bone
// toward the angle that the bone has from its reference bone in the pose. The point, its parent and the base of the
// joint share the turn by their masses, and the lighter points move more. Thus a joint gives a limp body no speed and
// no spin. A root is heavy by the stiffness. A joint with no base turns its point alone, against the world.
//
// A joint on a root has the stiffness `stiffness`, and so does an upright point. Each other joint has the share
// `falloff` of the stiffness of the joint above it. A joint with a base has at least the larger of `tone` and
// PHYSICS_TONE. Thus the limbs of a limp ragdoll spring to its pose where `tone` is high and `damping_ratio` is low.
//
// A stiffness holds a share of the gravity of its point, its stiffness over `stiffness`. Thus the drives hold the body
// up, and a ragdoll with no stiffness takes the whole gravity.
//
// A limit turns the joint of its point back to the nearer of its angles, where the bone is outside them. The three
// points share that turn too. `mirrored` 1 gives each limit as a mirror gives it, from -high up to -low. Each link
// then goes back to its length, and the ends share the move by `parent_share`. A root is heavy by the stiffness: it
// moves by the part of its share that the stiffness does not hold.
//
// Then each point moves from its place before the substep against `tiles`, EMBED_NULL for none. It stops above `floor`,
// a place down, 0 for none. A stop is a contact. Its press is the whole speed that the stop takes: the part of the move
// past the contact, and the part up to it. Static friction cancels a move along the contact of at most
// `static_friction` times the press.
//
// Last, each link goes back to its length again, after the contacts, and `tiles` stop each of those moves. A point that
// static friction stops is as heavy as the ground there. Thus a foot on the ground does not creep,
// and its leg does not stretch. A link does not pull a point into a solid tile.
//
// The speed then comes from the move, and a contact leaves no speed into it. Dynamic friction takes off at most
// `dynamic_friction` times the press from the speed along the contact, as the law of Coulomb gives it. A speed into the
// contact above twice the gravity of a substep comes back as `restitution` times that speed. Thus a contact takes
// energy from the body, and gives it none. The shares are in 16.16, from 0 to PHYSICS_ONE.
//
// A tile with a surface mixes its shares with those of the ragdoll, as Box2D mixes two fixtures. A friction is the root
// of the product of the two, and thus ice under a rough body stays slippery. A restitution is the larger of the two. A
// share that the surface does not give is that of the ragdoll.
//
// A point must stay inside 16384 pixels of its parent, or the square of a link wraps. A bone of a pose must stay
// inside 512 pixels. The turn of a joint holds its reference bone inside 512 pixels.
//
// The joints and the links go in the order of the batches. Where the target has vectors, the vector form solves the
// joints of a batch in PHYSICS_LANES lanes at once. It also moves and stops PHYSICS_LANES points at once
void physics_ragdoll_stepped(const PhysicsCfg *args);
// the same step, one joint and one point at a time: the reference that the check holds the vector form to
void physics_ragdoll_stepped_scalar(const PhysicsCfg *args);
// The targets of `ragdoll` moved by the `count` reaches at `reaches`, at most PHYSICS_REACHES, before its step. Each
// reach turns its limb in the pose toward its place, and each point below the end of the limb moves as the end moves.
//
// A limb of two bones keeps the lengths of its bones in the pose. Its joint goes on the side of `bend`, as the joint of
// an IK of Spine does. A limb that cannot reach its place points at it. With a softness, the end slows as it comes
// near the whole length, as the softness of Spine gives it. A reach whose place is on its root moves nothing.
//
// The reaches that share no point go in one batch, and the vector form solves a batch in lanes. A reach must stay
// inside 16384 pixels of its root, and a bone of its limb inside 512 pixels
void physics_ragdoll_reached(const PhysicsCfg *args);
// the same reaches, one at a time: the reference that the check holds the vector form to
void physics_ragdoll_reached_scalar(const PhysicsCfg *args);
// The batches of the joints of `ragdoll`, from its parents and its count, with the base of each joint. A caller batches
// a ragdoll once after it sets the parents and the upright points, and before its first step. A ragdoll with no batches
// solves no joint and no link
void physics_ragdoll_batched(const PhysicsCfg *args);
// The limits of the joints of `ragdoll` from the `count` poses at `poses`, after its batches. Each pose holds
// `count` places of the ragdoll, x then y in 16.16. The limits of a joint are the range of its angle over the poses,
// with `margin` radians in 16.16 on each side. A pose whose bone or reference bone has no length does not count. A
// joint with no base, no pose, or a range and margins of a whole turn or more has no limit. A place must stay inside
// 16384 pixels of each other place of its pose.
//
// Where the caller gives `ranges`, the limits come from them, and the call
// reads no pose
void physics_ragdoll_limited(const PhysicsCfg *args);
// The ranges of the joints of `ragdoll` over the `count` poses at `poses`, after its batches, into the rows
// of `ranges_out`, one for each point. Each ragdoll with the same parents, upright points and poses has the same ranges
void physics_ragdoll_ranged(const PhysicsCfg *args);
// The ends of the bone of each joint of `ragdoll` at its limits, into `spans_out`. Each point gives 4 values in 16.16.
// First come the end at the low angle across and down, then the end at the high angle. Each end turns about the parent
// of the point from its reference bone, at the length of the link. `mirrored` 1 gives each limit as a mirror gives it,
// and a point with no limit gives its own place twice
void physics_ragdoll_spanned(const PhysicsCfg *args);
// The lean of the body of `ragdoll` in radians in 16.16, from -pi up to pi. It is the angle from straight up to the
// line from the root to the last upright point, and a positive angle leans toward x. A ragdoll with no upright point
// has 0
embed_i32 physics_ragdoll_leaned(const PhysicsCfg *args);

struct PhysicsCfg
{
    PhysicsClock *clock;
    float elapsed;
    PhysicsSpring *spring;
    float force;
    float strength;
    float mass_step;
    float step;
    float damping;
    PhysicsBodies *bodies;
    float gravity;
    float direction;
    embed_i32 *pull_out;
    PhysicsBox *boxes;
    PhysicsBox *scratch;
    unsigned int count;
    PhysicsPair *pairs_out;
    unsigned int room;
    unsigned int *pairs_count_out;
    const PhysicsTiles *tiles;
    PhysicsBox *box;
    embed_i32 dx;
    embed_i32 dy;
    embed_i32 *went_out;
    PhysicsRagdoll *ragdoll;
    void *cell;
    embed_i32 stiffness;
    embed_i32 falloff;
    embed_i32 damping_ratio;
    embed_i32 tone;
    embed_i32 pull_x;
    embed_i32 pull_y;
    embed_i32 static_friction;
    embed_i32 dynamic_friction;
    embed_i32 restitution;
    int mirrored;
    const embed_i32 *poses;
    const PhysicsRange *ranges;
    PhysicsRange *ranges_out;
    embed_i32 margin;
    embed_i32 floor;
    const PhysicsReach *reaches;
    const PhysicsImpulses *impulses;
    int posed;
    PhysicsMass *mass_out;
    const embed_i64 *inertia;
    embed_i32 angle;
    embed_i32 center_x;
    embed_i32 center_y;
    embed_i32 density;
    embed_i32 *spans_out;
    const PhysicsBox *fixed;
    unsigned int fixed_count;
    PhysicsSweepPlace *place;
};

typedef struct
{
    void (*impulsed)(const PhysicsCfg *args);
    void (*impulsed_scalar)(const PhysicsCfg *args);
    void (*massed)(const PhysicsCfg *args);
    void (*spun)(const PhysicsCfg *args);
    void (*turned)(const PhysicsCfg *args);
    void (*boxed)(const PhysicsCfg *args);
} PhysicsBodyNs;
EMBED_TABLE_LAYOUT(PhysicsBodyNs, impulsed, impulsed_scalar, massed, spun, turned, boxed);
EMBED_TABLE_STORAGE PhysicsBodyNs physics_body EMBED_UNUSED = {
    .impulsed = physics_body_impulsed,
    .impulsed_scalar = physics_body_impulsed_scalar,
    .massed = physics_body_massed,
    .spun = physics_body_spun,
    .turned = physics_body_turned,
    .boxed = physics_body_boxed,
};

typedef struct
{
    unsigned int (*steps)(const PhysicsCfg *args);
} PhysicsClockNs;
EMBED_TABLE_LAYOUT(PhysicsClockNs, steps);
EMBED_TABLE_STORAGE PhysicsClockNs physics_clock EMBED_UNUSED = {
    .steps = physics_clock_steps,
};

typedef struct
{
    void (*stepped)(const PhysicsCfg *args);
    float (*damping)(const PhysicsCfg *args);
} PhysicsSpringNs;
EMBED_TABLE_LAYOUT(PhysicsSpringNs, stepped, damping);
EMBED_TABLE_STORAGE PhysicsSpringNs physics_spring EMBED_UNUSED = {
    .stepped = physics_spring_stepped,
    .damping = physics_spring_damping,
};

typedef struct
{
    void (*moved)(const PhysicsCfg *args);
    void (*moved_scalar)(const PhysicsCfg *args);
    void (*pulled)(const PhysicsCfg *args);
} PhysicsMotionNs;
EMBED_TABLE_LAYOUT(PhysicsMotionNs, moved, moved_scalar, pulled);
EMBED_TABLE_STORAGE PhysicsMotionNs physics_motion EMBED_UNUSED = {
    .moved = physics_motion_moved,
    .moved_scalar = physics_motion_moved_scalar,
    .pulled = physics_motion_pulled,
};

typedef struct
{
    unsigned int (*pairs)(const PhysicsCfg *args);
    unsigned int (*crossed)(const PhysicsCfg *args);
    void (*sorted)(const PhysicsCfg *args);
} PhysicsSweepNs;
EMBED_TABLE_LAYOUT(PhysicsSweepNs, pairs, crossed, sorted);
EMBED_TABLE_STORAGE PhysicsSweepNs physics_sweep EMBED_UNUSED = {
    .pairs = physics_sweep_pairs,
    .crossed = physics_sweep_crossed,
    .sorted = physics_sweep_sorted,
};

typedef struct
{
    unsigned int (*moved)(const PhysicsCfg *args);
} PhysicsTilesNs;
EMBED_TABLE_LAYOUT(PhysicsTilesNs, moved);
EMBED_TABLE_STORAGE PhysicsTilesNs physics_tiles EMBED_UNUSED = {
    .moved = physics_tiles_moved,
};

typedef struct
{
    unsigned long long (*bytes)(const PhysicsCfg *args);
    void (*laid)(const PhysicsCfg *args);
    void (*stepped)(const PhysicsCfg *args);
    void (*stepped_scalar)(const PhysicsCfg *args);
    void (*batched)(const PhysicsCfg *args);
    void (*reached)(const PhysicsCfg *args);
    void (*reached_scalar)(const PhysicsCfg *args);
    void (*limited)(const PhysicsCfg *args);
    void (*ranged)(const PhysicsCfg *args);
    void (*spanned)(const PhysicsCfg *args);
    embed_i32 (*leaned)(const PhysicsCfg *args);
} PhysicsRagdollNs;
EMBED_TABLE_LAYOUT(PhysicsRagdollNs, bytes, laid, stepped, stepped_scalar, batched, reached, reached_scalar, limited,
                   ranged, spanned, leaned);
EMBED_TABLE_STORAGE PhysicsRagdollNs physics_ragdoll EMBED_UNUSED = {
    .bytes = physics_ragdoll_bytes,
    .laid = physics_ragdoll_laid,
    .stepped = physics_ragdoll_stepped,
    .stepped_scalar = physics_ragdoll_stepped_scalar,
    .batched = physics_ragdoll_batched,
    .reached = physics_ragdoll_reached,
    .reached_scalar = physics_ragdoll_reached_scalar,
    .limited = physics_ragdoll_limited,
    .ranged = physics_ragdoll_ranged,
    .spanned = physics_ragdoll_spanned,
    .leaned = physics_ragdoll_leaned,
};

#endif

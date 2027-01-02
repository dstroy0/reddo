// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// carry.c: an animation on the bones of another skeleton (carry.h). The keys of an animation go into groups by what
// their bones do. The groups are the move of all, the body, its turn, the head, the face and each chain. A group has a
// key at each time where one of its bones has one.
//
// At each time the first skeleton takes its pose in the world. Each group reads the move, the turn or the place of its
// end there, and gives the keys of the second skeleton. A place goes by the length of the chains of the two. Thus a
// foot that stands still on the ground does so there too
#include "carry.h"

#include "base/arith/arith.h"
#include "bone_id.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "dopesheet_internal.h"
#include "edit_internal.h"
#include "memoria_operor/memoria_operor.h"
#include "merge_internal.h"
#include "pose.h"

// the groups of the keys, and the group of a key that has none
#define CARRY_ALL 0u
#define CARRY_BODY 1u
#define CARRY_TURN 2u
#define CARRY_HEAD 3u
#define CARRY_FACE 4u
// the two bars, and then the two bars on them
#define CARRY_BAR 5u
// the bar on the head
#define CARRY_NECK 9u
#define CARRY_CHAIN 10u
// the bars on the two bones of each chain
#define CARRY_OUT (CARRY_CHAIN + REDDO2D_CONSTRAINTS)
#define CARRY_GROUPS (CARRY_OUT + (2u * REDDO2D_CONSTRAINTS))
#define CARRY_LOST 255u
// the kinds of the keys of a group as bits
#define CARRY_MOVES 1u
#define CARRY_TURNS 2u
// the poses of a second where a group has a curve, as the solve of a chain is no straight line
#define CARRY_RATE 30.0
// two times nearer than this are one time, in seconds
#define CARRY_NEAR 0.00001
// the part of the lengths of a chain under which its bend has no side
#define CARRY_STRAIGHT 0.02f
// the rounds of a turn and of a place: two digits after the point, and three
#define CARRY_TURN_ROUND 100.0
#define CARRY_PLACE_ROUND 1000.0

// A chain in its setup pose in the world: the turns of its two bones, in degrees, and their lengths
typedef struct
{
    float turn[2];
    float length[2];
} CarryChain;

// A side of the carry: its skeleton, its identities, its setup pose before the world and in the world, and its chains
// there. `lean` is the turn from the body to the top, in degrees, and `tall` is their distance
typedef struct
{
    const Reddo2dSkeleton *skeleton;
    Reddo2dBoneIds ids;
    Reddo2dPose setup;
    Reddo2dPose rest;
    CarryChain chain[REDDO2D_CONSTRAINTS];
    float lean;
    float tall;
} CarrySide;

// A group of an animation: the bits of the kinds of its keys, its first and its last time, and whether it has a curve.
// Then come the last two turns that it gave, as a turn goes on from the one before it. `bend` is the last side of a
// chain, and `rolls` is 1 where the foot at the end of a chain has keys
typedef struct
{
    unsigned int kinds;
    unsigned int counted;
    double first;
    double last;
    unsigned int curved;
    float turn[2];
    float source[2];
    float bend;
    unsigned int rolls;
} CarryGroup;

// The room of the carry: its two sides, the pose at work, and the groups of the animation at work. `legs` is the part
// of each move that the second side takes. `pair` has the chain of the second side for each one of the first,
// REDDO2D_NONE for none. `alone` is 1 for the carry of one limb
typedef struct
{
    CarrySide from;
    CarrySide into;
    Reddo2dPose pose;
    CarryGroup group[CARRY_GROUPS];
    float legs;
    unsigned int additive;
    unsigned int flat;
    unsigned int pair[REDDO2D_CONSTRAINTS];
    unsigned int alone;
} CarryRoom;

// the carry: its values, its room, the group of each key of the first skeleton, and the line of the new text
typedef struct
{
    const Reddo2dCarryCfg *args;
    CarryRoom *room;
    unsigned char *groups;
    VerbaLinea *out;
} Carry;

// a turn of degrees from -180 to 180
static float carry_short(float turn)
{
    return turn - (360.0f * arith_round_f32(turn / 360.0f));
}

// the turn `turn` the way round that is the nearest to `last`
static float carry_near(float turn, float last)
{
    return last + carry_short(turn - last);
}

// the turn of the way `across`, `down`, in degrees
static float carry_way(float across, float down)
{
    return arith_atan2_f32(down, across) * (float)(180.0 / ARITH_PI);
}

// the turn of the bone `bone` of `pose` in the world, in degrees
static float carry_turn(const Reddo2dPose *pose, unsigned int bone)
{
    return carry_way(pose->bones[bone].a, pose->bones[bone].c);
}

// the way `way` turned by `turn` degrees
static void carry_turned(float *way, float turn)
{
    const float angle = turn * (float)(ARITH_PI / 180.0);
    const float across = way[0];
    way[0] = (across * arith_cos_f32(angle)) - (way[1] * arith_sin_f32(angle));
    way[1] = (across * arith_sin_f32(angle)) + (way[1] * arith_cos_f32(angle));
}

// the first bone under `bone` that is away from its origin, REDDO2D_NONE for none
static unsigned int carry_child(const Reddo2dSkeleton *skeleton, unsigned int bone)
{
    for (unsigned int at = bone + 1u; at < skeleton->count.bones; at += 1u)
    {
        const double *const value = skeleton->bones[at].value;
        if ((skeleton->bones[at].parent == bone) && ((value[REDDO2D_BONE_X] != 0.0) || (value[REDDO2D_BONE_Y] != 0.0)))
        {
            return at;
        }
    }
    return REDDO2D_NONE;
}

// The far end of the lines that the setup pose draws on the bone `bone`, in the units of the bone, into `end`
static void carry_drawn(const Reddo2dSkeleton *skeleton, const Reddo2dPose *pose, unsigned int bone, float *end)
{
    float far = 0.0f;
    for (unsigned int slot = 0u; slot < skeleton->count.slots; slot += 1u)
    {
        const unsigned int shown = pose->slots[slot].attachment;
        const int own = (skeleton->slots[slot].bone == bone) && (shown != REDDO2D_NONE);
        const unsigned int shapes = own ? skeleton->attachments[shown].shapes : 0u;
        for (unsigned int at = 0u; at < shapes; at += 1u)
        {
            const Reddo2dShape *const shape = &skeleton->shapes[skeleton->attachments[shown].first_shape + at];
            const float *const number = &shape->number[2];
            const float square = (number[0] * number[0]) + (number[1] * number[1]);
            if ((shape->kind == REDDO2D_SHAPE_LINE) && (square > far))
            {
                far = square;
                end[0] = number[0];
                end[1] = number[1];
            }
        }
    }
}

// The end of the second bone of a chain in the world into `end`. It is the origin of the next bone, or one length along
// the bone, or the far end of what the bone draws
static void carry_end(const CarrySide *side, const Reddo2dPose *pose, unsigned int bone, float *end)
{
    const Reddo2dSkeleton *const skeleton = side->skeleton;
    const Reddo2dPoseBone *const own = &pose->bones[bone];
    const unsigned int child = carry_child(skeleton, bone);
    if (child != REDDO2D_NONE)
    {
        end[0] = pose->bones[child].world_x;
        end[1] = pose->bones[child].world_y;
        return;
    }
    // the length of a bone is far inside a float
    float along[2] = {(float)skeleton->bones[bone].value[REDDO2D_BONE_LENGTH], 0.0f};
    if (!(along[0] > 0.0f))
    {
        carry_drawn(skeleton, &side->setup, bone, along);
    }
    end[0] = own->world_x + (own->a * along[0]) + (own->b * along[1]);
    end[1] = own->world_y + (own->c * along[0]) + (own->d * along[1]);
}

// the ways of the two bones of the chain `reach` of `pose` in the world into `ways`
static void carry_ways(const CarrySide *side, const Reddo2dPose *pose, const Reddo2dReachChain *reach, float ways[2][2])
{
    const Reddo2dPoseBone *const one = &pose->bones[reach->bone[0]];
    const Reddo2dPoseBone *const two = &pose->bones[reach->bone[1]];
    float end[2];
    carry_end(side, pose, reach->bone[1], end);
    ways[0][0] = two->world_x - one->world_x;
    ways[0][1] = two->world_y - one->world_y;
    ways[1][0] = end[0] - two->world_x;
    ways[1][1] = end[1] - two->world_y;
}

// The side of `skeleton` made: its identities, its setup pose, and its chains there
static void carry_side_made(CarrySide *side, const Reddo2dSkeleton *skeleton)
{
    side->skeleton = skeleton;
    (void)EMBED_CALL(reddo2d_bone_id.found, Reddo2dBoneIdCfg, .skeleton_read = skeleton, .ids_out = &side->ids);
    EMBED_CALL(reddo2d_pose.setup, Reddo2dPoseCfg, .skeleton_read = skeleton, .pose = &side->setup,
               .skin = REDDO2D_NONE);
    side->rest = side->setup;
    EMBED_CALL(reddo2d_pose.world, Reddo2dPoseCfg, .pose = &side->rest);
    float top[2] = {0.0f, 0.0f};
    float count = 0.0f;
    for (unsigned int at = 0u; at < side->ids.reaches; at += 1u)
    {
        const Reddo2dReachChain *const reach = &side->ids.reach[at];
        float ways[2][2];
        carry_ways(side, &side->rest, reach, ways);
        for (unsigned int bone = 0u; bone < 2u; bone += 1u)
        {
            side->chain[at].turn[bone] = carry_way(ways[bone][0], ways[bone][1]);
            side->chain[at].length[bone] = arith_hypot_f32(ways[bone][0], ways[bone][1]);
        }
        if (reach->level == 1u)
        {
            top[0] += side->rest.bones[reach->bone[0]].world_x;
            top[1] += side->rest.bones[reach->bone[0]].world_y;
            count += 1.0f;
        }
    }
    const unsigned int body = side->ids.move[REDDO2D_MOVE_BODY];
    if ((count > 0.0f) && (body != REDDO2D_NONE))
    {
        // the chains of the second level hang at the top of the body
        const float across = (top[0] / count) - side->rest.bones[body].world_x;
        const float down = (top[1] / count) - side->rest.bones[body].world_y;
        side->lean = carry_way(across, down);
        side->tall = arith_hypot_f32(across, down);
    }
}

// the length of a chain
static float carry_long(const CarryChain *chain)
{
    return chain->length[0] + chain->length[1];
}

// the length of the first chain of the first level of the side `side`, 0 for none
static float carry_stands(const CarrySide *side)
{
    unsigned int at = 0u;
    while ((at < side->ids.reaches) && (side->ids.reach[at].level != 0u))
    {
        at += 1u;
    }
    return (at < side->ids.reaches) ? carry_long(&side->chain[at]) : 0.0f;
}

// the chain of `side` whose first bone has the name `name`, REDDO2D_NONE for none
static unsigned int carry_limb_found(const CarrySide *side, const char *name)
{
    for (unsigned int at = 0u; at < side->ids.reaches; at += 1u)
    {
        if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = side->skeleton->bones[side->ids.reach[at].bone[0]].name,
                       .other = name, .cap = REDDO2D_CHAIN_BYTES))
        {
            return at;
        }
    }
    return REDDO2D_NONE;
}

// The chain of the second side for each one of the first. They go by their identities, or the limb `limb` of one side
// goes with the one chain of the other side. 1, or 0 where there is no such limb
static int carry_paired(CarryRoom *room, const char *limb)
{
    const Reddo2dBoneIds *const from = &room->from.ids;
    const Reddo2dBoneIds *const into = &room->into.ids;
    for (unsigned int at = 0u; at < from->reaches; at += 1u)
    {
        room->pair[at] = REDDO2D_NONE;
        for (unsigned int other = 0u; (limb == EMBED_NULL) && (other < into->reaches); other += 1u)
        {
            const int same = from->id[from->reach[at].bone[0]] == into->id[into->reach[other].bone[0]];
            room->pair[at] = same ? other : room->pair[at];
        }
    }
    if (limb == EMBED_NULL)
    {
        return 1;
    }
    room->alone = 1u;
    const unsigned int first = (into->reaches == 1u) ? carry_limb_found(&room->from, limb) : REDDO2D_NONE;
    const unsigned int second = (from->reaches == 1u) ? carry_limb_found(&room->into, limb) : REDDO2D_NONE;
    if (first != REDDO2D_NONE)
    {
        room->pair[first] = 0u;
        return 1;
    }
    room->pair[0] = second;
    return second != REDDO2D_NONE;
}

// 1 where the bone `bone` lies on the way from `over` down to `under`, with `under` itself
static int carry_between(const Reddo2dSkeleton *skeleton, unsigned int bone, unsigned int over, unsigned int under)
{
    unsigned int at = under;
    // a parent stands before its child bones in the table, and thus the walk ends
    while ((at != REDDO2D_NONE) && (at != bone) && (at != over))
    {
        at = skeleton->bones[at].parent;
    }
    return (under != REDDO2D_NONE) && (at == bone) && (at != REDDO2D_NONE) && (bone != over);
}

// The group of a key of the bone `bone`. CARRY_LOST is a bone with no identity that the two sides have
static unsigned int carry_group(const CarryRoom *room, unsigned int bone)
{
    const CarrySide *const from = &room->from;
    const Reddo2dBoneIds *const ids = &from->ids;
    const Reddo2dBoneIds *const into = &room->into.ids;
    for (unsigned int at = 0u; at < ids->reaches; at += 1u)
    {
        if ((ids->reach[at].bone[0] == bone) || (ids->reach[at].bone[1] == bone))
        {
            return (room->pair[at] != REDDO2D_NONE) ? (CARRY_CHAIN + at) : CARRY_LOST;
        }
        if ((ids->reach[at].level == 0u) && (carry_child(from->skeleton, ids->reach[at].bone[1]) == bone))
        {
            // a foot goes with its leg
            return ((room->pair[at] != REDDO2D_NONE) && (room->alone == 0u)) ? (CARRY_CHAIN + at) : CARRY_LOST;
        }
        for (unsigned int step = 0u; step < 2u; step += 1u)
        {
            if (ids->reach[at].out[step] == bone)
            {
                const unsigned int pair = room->pair[at];
                const int there = (pair != REDDO2D_NONE) && (into->reach[pair].out[step] != REDDO2D_NONE);
                return there ? (CARRY_OUT + (2u * at) + step) : CARRY_LOST;
            }
        }
    }
    const unsigned int all = ids->move[REDDO2D_MOVE_ALL];
    const unsigned int body = ids->move[REDDO2D_MOVE_BODY];
    if (room->alone != 0u)
    {
        return CARRY_LOST;
    }
    for (unsigned int level = 0u; level < 2u; level += 1u)
    {
        if ((bone == ids->bar[level]) || (bone == ids->twist[level]))
        {
            const int twists = bone == ids->twist[level];
            const unsigned int other = twists ? into->twist[level] : into->bar[level];
            return (other != REDDO2D_NONE) ? (CARRY_BAR + level + (twists ? 2u : 0u)) : CARRY_LOST;
        }
    }
    if (bone == ids->neck)
    {
        return (into->neck != REDDO2D_NONE) ? CARRY_NECK : CARRY_LOST;
    }
    if ((bone == all) && (all != body))
    {
        return CARRY_ALL;
    }
    if ((bone == body) || carry_between(from->skeleton, bone, all, body))
    {
        return CARRY_BODY;
    }
    if (carry_between(from->skeleton, bone, body, ids->top) && (into->turn[REDDO2D_TURN_BODY] != REDDO2D_NONE))
    {
        return CARRY_TURN;
    }
    if ((bone == ids->turn[REDDO2D_TURN_HEAD]) && (into->turn[REDDO2D_TURN_HEAD] != REDDO2D_NONE))
    {
        return CARRY_HEAD;
    }
    const int face = (bone == ids->move[REDDO2D_MOVE_FACE]) && (into->move[REDDO2D_MOVE_FACE] != REDDO2D_NONE);
    return face ? CARRY_FACE : CARRY_LOST;
}

// the kind of the timeline `timeline`, 0 for one that no group takes
static unsigned int carry_kind(unsigned int timeline)
{
    const int moves = (timeline >= REDDO2D_TIMELINE_TRANSLATE) && (timeline <= REDDO2D_TIMELINE_TRANSLATE_Y);
    return moves ? CARRY_MOVES : ((timeline == REDDO2D_TIMELINE_ROTATE) ? CARRY_TURNS : 0u);
}

// 1 where the bone `bone` is the foot at the end of the chain of the group `group`
static int carry_foot_is(const CarryRoom *room, unsigned int group, unsigned int bone)
{
    const int chain = (group >= CARRY_CHAIN) && (group < CARRY_OUT);
    return chain && (carry_child(room->from.skeleton, room->from.ids.reach[group - CARRY_CHAIN].bone[1]) == bone);
}

// The groups of the animation `animation` begun, and the group of each of its keys. The answer is the count of the keys
// that go
static unsigned int carry_groups_begun(const Carry *carry, const Reddo2dAnimation *animation)
{
    CarryRoom *const room = carry->room;
    const Reddo2dSkeleton *const skeleton = room->from.skeleton;
    unsigned int goes = 0u;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = room->group, .val = 0u, .bytes = EMBED_SIZEOF(room->group));
    for (unsigned int at = animation->first_key; at < (animation->first_key + animation->keys); at += 1u)
    {
        const Reddo2dKey *const key = &skeleton->keys[at];
        const int bone = REDDO2D_SKELETON_KIND(key->target) == REDDO2D_SKELETON_BONE;
        const unsigned int found = bone ? carry_group(room, REDDO2D_SKELETON_INDEX(key->target)) : CARRY_LOST;
        // a chain takes each key of its bones, as its end moves with each of them
        const unsigned int kind = carry_kind(key->timeline) | ((found >= CARRY_CHAIN) ? CARRY_TURNS : 0u);
        const unsigned int group = (kind != 0u) ? found : CARRY_LOST;
        // a group is below CARRY_GROUPS or CARRY_LOST, which a byte holds
        carry->groups[at] = (unsigned char)group;
        if (group == CARRY_LOST)
        {
            *carry->args->lost_out += 1u;
            continue;
        }
        CarryGroup *const own = &room->group[group];
        own->first = (own->counted == 0u) ? key->time : arith_min(own->first, key->time);
        own->last = (own->counted == 0u) ? key->time : arith_max(own->last, key->time);
        own->kinds |= kind;
        const unsigned int place = REDDO2D_SKELETON_INDEX(key->target);
        own->rolls |= carry_foot_is(room, group, place) ? 1u : 0u;
        own->curved |= (((key->owned != 0u) ? key->own : key->curve) != REDDO2D_CURVE_LINEAR) ? 1u : 0u;
        own->counted += 1u;
        goes += 1u;
    }
    return goes;
}

// 1 where the group `group` has a key at the time `time`
static int carry_keyed(const Carry *carry, const Reddo2dAnimation *animation, unsigned int group, double time)
{
    const CarryGroup *const own = &carry->room->group[group];
    if ((own->counted == 0u) || (time < (own->first - CARRY_NEAR)) || (time > (own->last + CARRY_NEAR)))
    {
        return 0;
    }
    int keyed = own->curved != 0u;
    for (unsigned int at = animation->first_key; !keyed && (at < (animation->first_key + animation->keys)); at += 1u)
    {
        keyed =
            (carry->groups[at] == group) && (arith_abs(carry->room->from.skeleton->keys[at].time - time) < CARRY_NEAR);
    }
    return keyed;
}

// the timeline `timeline` of the bone `bone` begun on the new text
static void carry_key_begun(const Carry *carry, unsigned int bone, unsigned int timeline)
{
    statement_name_put(carry->out, carry->room->into.skeleton->bones[bone].name);
    mmgr_line_ch(carry->out, '.');
    skeleton_timeline_put(carry->out, timeline);
}

// a key of the turn `turn` of the bone `bone`
static void carry_rotate_put(const Carry *carry, unsigned int bone, float turn)
{
    carry_key_begun(carry, bone, REDDO2D_TIMELINE_ROTATE);
    dopesheet_number_put(carry->out, arith_round((double)turn * CARRY_TURN_ROUND) / CARRY_TURN_ROUND);
    mmgr_line_put(carry->out, ")\n");
}

// A key of the move `way` of the bone `bone`, as the world has it in the setup pose. The key has it in the parent
static void carry_translate_put(const Carry *carry, unsigned int bone, const float *way)
{
    const CarrySide *const into = &carry->room->into;
    const unsigned int parent = into->skeleton->bones[bone].parent;
    float own[2] = {way[0], way[1]};
    if (parent != REDDO2D_NONE)
    {
        const Reddo2dPoseBone *const over = &into->rest.bones[parent];
        const float size = (over->a * over->d) - (over->b * over->c);
        // a parent of no size moves no child
        const float share = (arith_abs_f32(size) > 0.0f) ? (1.0f / size) : 0.0f;
        own[0] = ((way[0] * over->d) - (way[1] * over->b)) * share;
        own[1] = ((way[1] * over->a) - (way[0] * over->c)) * share;
    }
    carry_key_begun(carry, bone, REDDO2D_TIMELINE_TRANSLATE);
    dopesheet_number_put(carry->out, arith_round((double)own[0] * CARRY_PLACE_ROUND) / CARRY_PLACE_ROUND);
    mmgr_line_ch(carry->out, ' ');
    dopesheet_number_put(carry->out, arith_round((double)own[1] * CARRY_PLACE_ROUND) / CARRY_PLACE_ROUND);
    mmgr_line_put(carry->out, ")\n");
}

// The turn of the bone `bone` against the bone `over` at the pose of the room, from the setup pose. `over` is
// REDDO2D_NONE for the world
static float carry_moved(const CarryRoom *room, unsigned int bone, unsigned int over)
{
    const float own = carry_turn(&room->pose, bone) - carry_turn(&room->from.rest, bone);
    const float under =
        (over != REDDO2D_NONE) ? (carry_turn(&room->pose, over) - carry_turn(&room->from.rest, over)) : 0.0f;
    return own - under;
}

// the turn of a group, which goes on from the last one
static float carry_goes_on(CarryGroup *group, float turn)
{
    group->turn[0] = carry_near(turn, group->turn[0]);
    return group->turn[0];
}

// The keys of the bone that moves all, of the body and of the face at the pose of the room. `over` is the bone that the
// move is against, and `share` is the part of the move that the other skeleton takes
static void carry_move_put(const Carry *carry, unsigned int group, unsigned int level, unsigned int over, float share)
{
    CarryRoom *const room = carry->room;
    const unsigned int bone = room->from.ids.move[level];
    const unsigned int other = room->into.ids.move[level];
    CarryGroup *const own = &room->group[group];
    if (own->kinds & CARRY_TURNS)
    {
        carry_rotate_put(carry, other, carry_goes_on(own, carry_moved(room, bone, over)));
    }
    // a turn of a bone over the body moves the body too
    const int swings = (group == CARRY_BODY) && ((own->kinds & CARRY_TURNS) != 0u) &&
                       (room->from.skeleton->bones[bone].parent != over);
    if (((own->kinds & CARRY_MOVES) == 0u) && !swings)
    {
        return;
    }
    const Reddo2dPoseBone *const now = &room->pose.bones[bone];
    const Reddo2dPoseBone *const rest = &room->from.rest.bones[bone];
    float way[2] = {now->world_x, now->world_y};
    float still[2] = {rest->world_x, rest->world_y};
    if (over != REDDO2D_NONE)
    {
        way[0] -= room->pose.bones[over].world_x;
        way[1] -= room->pose.bones[over].world_y;
        still[0] -= room->from.rest.bones[over].world_x;
        still[1] -= room->from.rest.bones[over].world_y;
        carry_turned(way, -carry_moved(room, over, REDDO2D_NONE));
    }
    way[0] = (way[0] - still[0]) * share;
    way[1] = (way[1] - still[1]) * share;
    carry_translate_put(carry, other, way);
}

// the turn that the body of the other skeleton needs to lean as the first one does, 0 for an additive animation
static float carry_leans(const CarryRoom *room)
{
    return (room->additive != 0u) ? 0.0f : carry_short(room->from.lean - room->into.lean);
}

// the keys of the turn of the body and of the head at the pose of the room
static void carry_turns_put(const Carry *carry, unsigned int group)
{
    CarryRoom *const room = carry->room;
    const Reddo2dBoneIds *const ids = &room->from.ids;
    if (group == CARRY_TURN)
    {
        const float turn = carry_moved(room, ids->top, ids->move[REDDO2D_MOVE_BODY]) + carry_leans(room);
        carry_rotate_put(carry, room->into.ids.turn[REDDO2D_TURN_BODY], carry_goes_on(&room->group[group], turn));
        return;
    }
    // the head keeps its own turn in the world where the body takes another lean
    const float leans = (room->group[CARRY_TURN].counted != 0u) ? carry_leans(room) : 0.0f;
    const float turn = carry_moved(room, ids->turn[REDDO2D_TURN_HEAD], ids->top) - leans;
    carry_rotate_put(carry, room->into.ids.turn[REDDO2D_TURN_HEAD], carry_goes_on(&room->group[group], turn));
}

// 1 where the bars on the bones of the chain `at` have keys
static int carry_goes_out(const CarryRoom *room, unsigned int at)
{
    return (room->group[CARRY_OUT + (2u * at)].counted != 0u) ||
           (room->group[CARRY_OUT + (2u * at) + 1u].counted != 0u);
}

// The place of the start of a chain from the middle of its bar, to the right and to the front. The bar turns round the
// body by `twist` radians. A side with no bar has its chain in the middle
static void carry_start(const CarrySide *side, const Reddo2dReachChain *reach, float twist, float *place)
{
    const unsigned int bar = side->ids.bar[(reach->level == 0u) ? 0u : 1u];
    const unsigned int first = reach->bone[0];
    const float apart = (bar != REDDO2D_NONE) ? ((float)side->skeleton->bones[first].value[REDDO2D_BONE_SIDE] +
                                                 (side->rest.bones[first].world_x - side->rest.bones[bar].world_x))
                                              : 0.0f;
    place[0] = apart * arith_cos_f32(twist);
    place[1] = 0.0f;
    place[2] = apart * arith_sin_f32(twist);
}

// The chain `at` of the first skeleton on the second one, in the room. The end keeps its place before the body, by the
// lengths of the two chains, and the bend keeps its side. `turned` has the turn that takes the lean of the body away.
// `turns` takes the ways of the two bones in the plane, and `outs` their turns out of it, in degrees
static void carry_room_solved(const CarryRoom *room, unsigned int at, float turned, float *turns, float *outs)
{
    const float degrees = (float)(180.0 / ARITH_PI);
    const Reddo2dReachChain *const reach = &room->from.ids.reach[at];
    const unsigned int other = room->pair[at];
    const CarryChain *const chain = &room->into.chain[other];
    float ways[2][2];
    float bones[2][3];
    carry_ways(&room->from, &room->pose, reach, ways);
    for (unsigned int bone = 0u; bone < 2u; bone += 1u)
    {
        const unsigned int bar = reach->out[bone];
        const float out =
            (bar != REDDO2D_NONE)
                ? ((room->pose.bones[bar].local.rotation - room->from.setup.bones[bar].local.rotation) / degrees)
                : 0.0f;
        const float length = arith_hypot_f32(ways[bone][0], ways[bone][1]);
        carry_turned(ways[bone], turned);
        bones[bone][0] = ways[bone][0] * arith_cos_f32(out);
        bones[bone][1] = ways[bone][1] * arith_cos_f32(out);
        bones[bone][2] = length * arith_sin_f32(out);
    }
    float starts[2][3] = {{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}};
    const unsigned int twist = room->from.ids.twist[(reach->level == 0u) ? 0u : 1u];
    if (room->alone == 0u)
    {
        const float round =
            (twist != REDDO2D_NONE)
                ? ((room->pose.bones[twist].local.rotation - room->from.setup.bones[twist].local.rotation) / degrees)
                : 0.0f;
        carry_start(&room->from, reach, round, starts[0]);
        carry_start(&room->into, &room->into.ids.reach[other], round, starts[1]);
    }
    const float share = carry_long(chain) / arith_max_f32(carry_long(&room->from.chain[at]), 0.001f);
    float way[3];
    float far = 0.0f;
    float along = 0.0f;
    float whole = 0.0f;
    for (unsigned int part = 0u; part < 3u; part += 1u)
    {
        const float reached = bones[0][part] + bones[1][part];
        way[part] = ((starts[0][part] + reached) * share) - starts[1][part];
        far += way[part] * way[part];
        along += bones[0][part] * way[part];
    }
    far = arith_root_f32(arith_max_f32(far, 0.000001f));
    const float one = chain->length[0];
    const float two = chain->length[1];
    const float least = (one + two) * 0.001f;
    const float long_way = arith_max_f32(arith_clamp_f32(far, arith_abs_f32(one - two), one + two), least);
    const float ahead = ((one * one) + (long_way * long_way) - (two * two)) / (2.0f * long_way);
    const float high = arith_root_f32(arith_max_f32((one * one) - (ahead * ahead), 0.0f));
    // the side of the bend is the part of the first bone that is not along the way to the end
    float side[3];
    for (unsigned int part = 0u; part < 3u; part += 1u)
    {
        side[part] = bones[0][part] - (way[part] * along / (far * far));
        whole += side[part] * side[part];
    }
    whole = arith_root_f32(arith_max_f32(whole, 0.000001f));
    float solved[2][3];
    for (unsigned int part = 0u; part < 3u; part += 1u)
    {
        solved[0][part] = (way[part] * ahead / far) + (side[part] * high / whole);
        solved[1][part] = (way[part] * long_way / far) - solved[0][part];
    }
    for (unsigned int bone = 0u; bone < 2u; bone += 1u)
    {
        turns[bone] = carry_way(solved[bone][0], solved[bone][1]);
        outs[bone] = arith_atan2_f32(solved[bone][2], arith_hypot_f32(solved[bone][0], solved[bone][1])) * degrees;
    }
}

// the turn that takes a way of the chain `at` against the bone that it hangs on, in degrees
static float carry_leaned(const CarryRoom *room, const Reddo2dReachChain *reach)
{
    const int leans = (reach->level > 0u) && (room->alone == 0u);
    return (leans ? (room->into.lean - room->from.lean) : 0.0f) - carry_moved(room, reach->base, REDDO2D_NONE);
}

// The key of a bar at the pose of the room. It is one of the two bars, the bar on it, or the bar on a bone of a chain.
// Its turn is against the bone that it is on
static void carry_bar_put(const Carry *carry, unsigned int group)
{
    CarryRoom *const room = carry->room;
    unsigned int bone = REDDO2D_NONE;
    unsigned int other = REDDO2D_NONE;
    if (group >= CARRY_OUT)
    {
        const unsigned int chain = (group - CARRY_OUT) / 2u;
        bone = room->from.ids.reach[chain].out[(group - CARRY_OUT) % 2u];
        other = room->into.ids.reach[room->pair[chain]].out[(group - CARRY_OUT) % 2u];
    }
    else if (group == CARRY_NECK)
    {
        bone = room->from.ids.neck;
        other = room->into.ids.neck;
    }
    else
    {
        const unsigned int level = (group - CARRY_BAR) % 2u;
        const int twists = (group - CARRY_BAR) >= 2u;
        bone = twists ? room->from.ids.twist[level] : room->from.ids.bar[level];
        other = twists ? room->into.ids.twist[level] : room->into.ids.bar[level];
    }
    float turn = room->pose.bones[bone].local.rotation - room->from.setup.bones[bone].local.rotation;
    if ((group >= CARRY_OUT) && (room->additive == 0u))
    {
        const unsigned int chain = (group - CARRY_OUT) / 2u;
        float turns[2];
        float outs[2];
        carry_room_solved(room, chain, carry_leaned(room, &room->from.ids.reach[chain]), turns, outs);
        turn = outs[(group - CARRY_OUT) % 2u];
    }
    carry_rotate_put(carry, other, carry_goes_on(&room->group[group], turn));
    carry_rotate_put(carry, other, carry_goes_on(&room->group[group], turn));
}

// The two turns of the chain `chain` that put its end at the way `way` from its start, into `turns`, in degrees. `bend`
// is the side of the bend, 1 or -1. A place that is too far or too near gives the nearest one
static void carry_solved(const CarryChain *chain, const float *way, float bend, float *turns)
{
    const float one = chain->length[0];
    const float two = chain->length[1];
    const float far = arith_clamp_f32(arith_hypot_f32(way[0], way[1]), arith_abs_f32(one - two), one + two);
    const float least = (one + two) * 0.001f;
    const float reach = arith_max_f32(far, least);
    const float cosine = ((one * one) + (reach * reach) - (two * two)) / (2.0f * arith_max_f32(one, least) * reach);
    const float open = arith_acos_f32(arith_clamp_f32(cosine, -1.0f, 1.0f)) * (float)(180.0 / ARITH_PI);
    const float to = carry_way(way[0], way[1]);
    turns[0] = to - (bend * open);
    float knee[2] = {one, 0.0f};
    float end[2] = {reach, 0.0f};
    carry_turned(knee, turns[0]);
    carry_turned(end, to);
    turns[1] = carry_way(end[0] - knee[0], end[1] - knee[1]);
}

// The keys that hold the bones at the end of a chain of the first level flat. Its last bone has the turn `turn` from
// its setup pose. The chain `flat` of the room stands flat in the setup pose, and gives the turns
static void carry_foot_put(const Carry *carry, unsigned int chain, float turn)
{
    const CarryRoom *const room = carry->room;
    const CarrySide *const into = &room->into;
    const unsigned int foot = carry_child(into->skeleton, into->ids.reach[chain].bone[1]);
    const unsigned int still = carry_child(into->skeleton, into->ids.reach[room->flat].bone[1]);
    if ((foot == REDDO2D_NONE) || (still == REDDO2D_NONE))
    {
        return;
    }
    const float gives = carry_short(carry_turn(&into->rest, still) - carry_turn(&into->rest, foot));
    carry_rotate_put(carry, foot, carry_short(gives - turn));
    const unsigned int toes = carry_child(into->skeleton, foot);
    const unsigned int others = carry_child(into->skeleton, still);
    if ((toes != REDDO2D_NONE) && (others != REDDO2D_NONE))
    {
        const float rests = carry_turn(&into->rest, others) - carry_turn(&into->rest, toes);
        carry_rotate_put(carry, toes, carry_short(rests - gives));
    }
}

// the keys of the chain `at` of the first skeleton at the pose of the room
static void carry_chain_put(const Carry *carry, unsigned int at)
{
    CarryRoom *const room = carry->room;
    const Reddo2dReachChain *const reach = &room->from.ids.reach[at];
    const unsigned int other = room->pair[at];
    const Reddo2dReachChain *const into = &room->into.ids.reach[other];
    const CarryChain *const chain = &room->into.chain[other];
    CarryGroup *const own = &room->group[CARRY_CHAIN + at];
    float turns[2] = {0.0f, 0.0f};
    if (room->additive != 0u)
    {
        turns[0] = carry_moved(room, reach->bone[0], reach->base);
        turns[1] = carry_moved(room, reach->bone[1], reach->bone[0]);
    }
    else
    {
        float ways[2][2];
        carry_ways(&room->from, &room->pose, reach, ways);
        const float side = (ways[0][0] * ways[1][1]) - (ways[0][1] * ways[1][0]);
        const float straight = CARRY_STRAIGHT * room->from.chain[at].length[0] * room->from.chain[at].length[1];
        const CarryChain *const first = &room->from.chain[at];
        const float rests = (carry_short(first->turn[1] - first->turn[0]) < 0.0f) ? -1.0f : 1.0f;
        own->bend = (own->bend == 0.0f) ? rests : own->bend;
        own->bend = (arith_abs_f32(side) > straight) ? ((side < 0.0f) ? -1.0f : 1.0f) : own->bend;
        const float share = carry_long(chain) / arith_max_f32(carry_long(first), 0.001f);
        float way[2] = {(ways[0][0] + ways[1][0]) * share, (ways[0][1] + ways[1][1]) * share};
        // the place is against the bone that the chain hangs on, and a chain over the body leans with it
        carry_turned(way, carry_leaned(room, reach));
        float solved[2];
        carry_solved(chain, way, own->bend, solved);
        if (carry_goes_out(room, at))
        {
            float outs[2];
            carry_room_solved(room, at, carry_leaned(room, reach), solved, outs);
        }
        turns[0] = carry_short(solved[0] - chain->turn[0]);
        turns[1] = carry_short(solved[1] - chain->turn[1]) - turns[0];
    }
    // a parent that reflects turns its child the other way
    const Reddo2dPoseBone *const over = &room->into.rest.bones[into->base];
    const float mirror = (((over->a * over->d) - (over->b * over->c)) < 0.0f) ? -1.0f : 1.0f;
    for (unsigned int bone = 0u; bone < 2u; bone += 1u)
    {
        own->turn[bone] = carry_near(turns[bone], own->turn[bone]);
        carry_rotate_put(carry, into->bone[bone], own->turn[bone] * mirror);
    }
    // A chain with no foot, and one whose foot takes no turn from the leg, give a flat foot. A foot with keys gives its
    // own turn against the ground
    const unsigned int end = carry_child(room->from.skeleton, reach->bone[1]);
    const int level = (end != REDDO2D_NONE) && (room->from.skeleton->bones[end].value[REDDO2D_BONE_INHERIT] ==
                                                (double)REDDO2D_INHERIT_NO_ROTATION_OR_REFLECTION);
    const int ends = (end == REDDO2D_NONE) || level || (own->rolls != 0u);
    const float roll = (own->rolls != 0u) ? carry_moved(room, end, reach->base) : 0.0f;
    if ((room->additive == 0u) && (into->level == 0u) && (room->alone == 0u) && ends)
    {
        carry_foot_put(carry, other, turns[0] + turns[1] - roll);
    }
}

// the keys of each group with a key at the time `time`
static void carry_time_put(const Carry *carry, const Reddo2dAnimation *animation, unsigned int place, double time)
{
    CarryRoom *const room = carry->room;
    const Reddo2dBoneIds *const ids = &room->from.ids;
    room->pose = room->from.setup;
    EMBED_CALL(reddo2d_pose.animated, Reddo2dPoseCfg, .skeleton_read = room->from.skeleton, .pose = &room->pose,
               .animation = place, .time = time);
    EMBED_CALL(reddo2d_pose.world, Reddo2dPoseCfg, .pose = &room->pose);
    skeleton_statement_put(carry->out, SKELETON_RULES_TIME);
    dopesheet_number_put(carry->out, time);
    mmgr_line_ch(carry->out, '\n');
    const unsigned int all = ids->move[REDDO2D_MOVE_ALL];
    const int apart = all != ids->move[REDDO2D_MOVE_BODY];
    for (unsigned int group = 0u; group < (CARRY_CHAIN + ids->reaches); group += 1u)
    {
        if (!carry_keyed(carry, animation, group, time))
        {
            continue;
        }
        switch (group)
        {
        case CARRY_ALL:
            carry_move_put(carry, group, REDDO2D_MOVE_ALL, REDDO2D_NONE, room->legs);
            break;
        case CARRY_BODY:
            carry_move_put(carry, group, REDDO2D_MOVE_BODY, apart ? all : REDDO2D_NONE, room->legs);
            break;
        case CARRY_TURN:
        case CARRY_HEAD:
            carry_turns_put(carry, group);
            break;
        case CARRY_FACE:
            carry_move_put(carry, group, REDDO2D_MOVE_FACE, ids->turn[REDDO2D_TURN_HEAD],
                           (room->from.tall > 0.0f) ? (room->into.tall / room->from.tall) : room->legs);
            break;
        case CARRY_BAR:
        case CARRY_BAR + 1u:
        case CARRY_BAR + 2u:
        case CARRY_BAR + 3u:
        case CARRY_NECK:
            if (room->group[group].kinds & CARRY_TURNS)
            {
                carry_bar_put(carry, group);
            }
            break;
        default:
            carry_chain_put(carry, group - CARRY_CHAIN);
            break;
        }
    }
    for (unsigned int group = CARRY_OUT; group < (CARRY_OUT + (2u * ids->reaches)); group += 1u)
    {
        if (carry_keyed(carry, animation, group, time))
        {
            carry_bar_put(carry, group);
        }
    }
}

// the order of two times
static int carry_time_order(const void *one, const void *other)
{
    const double first = *(const double *)one;
    const double second = *(const double *)other;
    return (first > second) - (first < second);
}

// The times of the animation into `times`, sorted, each one time. They are those of the keys that go, and each pose of
// CARRY_RATE where a group has a curve. The answer is their count
static unsigned int carry_times(const Carry *carry, const Reddo2dAnimation *animation, double *times, double *scratch)
{
    const Reddo2dSkeleton *const skeleton = carry->room->from.skeleton;
    unsigned int count = 0u;
    unsigned int curved = 0u;
    for (unsigned int at = animation->first_key; at < (animation->first_key + animation->keys); at += 1u)
    {
        if (carry->groups[at] != CARRY_LOST)
        {
            times[count] = skeleton->keys[at].time;
            count += 1u;
        }
    }
    for (unsigned int group = 0u; group < CARRY_GROUPS; group += 1u)
    {
        curved |= carry->room->group[group].curved;
    }
    for (unsigned int pose = 0u; (curved != 0u) && (((double)pose / CARRY_RATE) < animation->duration); pose += 1u)
    {
        times[count] = (double)pose / CARRY_RATE;
        count += 1u;
    }
    (void)EMBED_CALL(memor.sort, MemoriaCfg, .dst = times, .bytes = EMBED_SIZEOF(double), .scratch = scratch,
                     .count = count, .order = carry_time_order);
    unsigned int kept = 0u;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        if ((kept == 0u) || ((times[at] - times[kept - 1u]) >= CARRY_NEAR))
        {
            times[kept] = times[at];
            kept += 1u;
        }
    }
    return kept;
}

// the truth `place` of an animation onto the new text, where it is not 0
static void carry_truth_put(const Carry *carry, unsigned int place, unsigned int is)
{
    if (is != 0u)
    {
        skeleton_key_word_put(carry->out, SKELETON_RULES_ANIMATION, STATEMENT_NUMBER, place);
        mmgr_line_put(carry->out, "true");
    }
}

// The animation `place` of the first skeleton onto the new text, where a key of it goes
static void carry_animation_put(const Carry *carry, unsigned int place, double *times, double *scratch)
{
    const Reddo2dAnimation *const animation = &carry->room->from.skeleton->animations[place];
    carry->room->additive = animation->additive;
    if (carry_groups_begun(carry, animation) == 0u)
    {
        return;
    }
    skeleton_statement_put(carry->out, SKELETON_RULES_ANIMATION);
    statement_name_put(carry->out, animation->name);
    carry_truth_put(carry, SKELETON_SEQUENCE_LAYERED, animation->layered);
    carry_truth_put(carry, SKELETON_SEQUENCE_ADDITIVE, animation->additive);
    if (animation->yaw != 0.0)
    {
        skeleton_key_word_put(carry->out, SKELETON_RULES_ANIMATION, STATEMENT_NUMBER, SKELETON_SEQUENCE_YAW);
        dopesheet_number_put(carry->out, animation->yaw);
    }
    mmgr_line_ch(carry->out, '\n');
    const unsigned int count = carry_times(carry, animation, times, scratch);
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        carry_time_put(carry, animation, place, times[at]);
    }
    skeleton_end_put(carry->out);
}

// The chain of the first level of `into` whose end stands the flattest in the setup pose
static unsigned int carry_flat(const CarrySide *into)
{
    unsigned int flat = 0u;
    float least = 360.0f;
    for (unsigned int at = 0u; at < into->ids.reaches; at += 1u)
    {
        const unsigned int foot = carry_child(into->skeleton, into->ids.reach[at].bone[1]);
        if ((into->ids.reach[at].level != 0u) || (foot == REDDO2D_NONE))
        {
            continue;
        }
        const float turn = carry_turn(&into->rest, foot);
        const float away = arith_abs_f32(turn - (90.0f * arith_round_f32(turn / 90.0f)));
        flat = (away < least) ? at : flat;
        least = arith_min_f32(least, away);
    }
    return flat;
}

int reddo2d_carry_needed(const Reddo2dCarryCfg *args)
{
    const Reddo2dSkeleton *const from = args->from_read;
    if (args->limb != EMBED_NULL)
    {
        return 1;
    }
    unsigned int chains[2] = {0u, 0u};
    const Reddo2dSkeleton *const side[2] = {from, args->into_read};
    for (unsigned int at = 0u; at < 2u; at += 1u)
    {
        for (unsigned int each = 0u; each < side[at]->count.constraints; each += 1u)
        {
            const Reddo2dConstraint *const own = &side[at]->constraints[each];
            chains[at] += ((own->kind == REDDO2D_CONSTRAINT_IK) && (own->links == 2u)) ? 1u : 0u;
        }
    }
    int there = 1;
    unsigned char keyed[REDDO2D_BONES] = {0u};
    for (unsigned int at = 0u; at < from->count.keys; at += 1u)
    {
        const unsigned int target = from->keys[at].target;
        if (REDDO2D_SKELETON_KIND(target) == REDDO2D_SKELETON_BONE)
        {
            keyed[REDDO2D_SKELETON_INDEX(target)] = 1u;
        }
    }
    for (unsigned int bone = 0u; there && (bone < from->count.bones); bone += 1u)
    {
        there = (keyed[bone] == 0u) ||
                (EMBED_CALL(reddo2d_skeleton.found, Reddo2dSkeletonCfg, .skeleton_read = args->into_read,
                            .name = from->bones[bone].name) != REDDO2D_NONE);
    }
    return !there && (chains[0] != 0u) && (chains[1] != 0u);
}

unsigned int reddo2d_carry_carried(const Reddo2dCarryCfg *args)
{
    const Reddo2dSkeleton *const from = args->from_read;
    *args->lost_out = 0u;
    // the times of one animation are those of its keys and the poses of its seconds, and a skeleton has one key at
    // least
    unsigned long long most = 1ULL;
    for (unsigned int at = 0u; at < from->count.animations; at += 1u)
    {
        // an animation of a day has a few million poses
        const unsigned long long poses =
            (unsigned long long)(arith_max(from->animations[at].duration, 0.0) * CARRY_RATE) + 2ULL;
        const unsigned long long own = from->animations[at].keys + poses;
        most = (own > most) ? own : most;
    }
    CarryRoom *const room = g_platform_guard->temporary_buf_alloc(EMBED_SIZEOF(CarryRoom), args->owner);
    unsigned char *const groups = g_platform_guard->temporary_buf_alloc((embed_word)from->count.keys + 1u, args->owner);
    // the first half has the times, and the sort works in the other half
    double *const times =
        g_platform_guard->temporary_buf_alloc((embed_word)(most * 2ULL) * EMBED_SIZEOF(double), args->owner);
    const int there = (room != EMBED_NULL) && (groups != EMBED_NULL) && (times != EMBED_NULL);
    unsigned int answer = there ? REDDO2D_READ : REDDO2D_NO_CELL;
    if (there)
    {
        EMBED_CALL(memor.set, MemoriaCfg, .dst = room, .val = 0u, .bytes = EMBED_SIZEOF(CarryRoom));
        carry_side_made(&room->from, from);
        carry_side_made(&room->into, args->into_read);
        room->flat = carry_flat(&room->into);
        // the chains of the first level carry the body, and their lengths give the size of each move
        room->legs = carry_stands(&room->into) / arith_max_f32(carry_stands(&room->from), 0.001f);
        answer = carry_paired(room, args->limb) ? REDDO2D_READ : REDDO2D_NAME_UNKNOWN;
        const Carry carry = {.args = args, .room = room, .groups = groups, .out = &args->text_out->line};
        merge_head_put(args->into_read, args->text, args->length, carry.out);
        for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < from->count.animations); at += 1u)
        {
            carry_animation_put(&carry, at, times, times + most);
        }
    }
    void *const cell[3] = {times, groups, room};
    for (unsigned int at = 0u; at < 3u; at += 1u)
    {
        if (cell[at] != EMBED_NULL)
        {
            g_platform_guard->buf_release(cell[at], args->owner);
        }
    }
    return ((answer == REDDO2D_READ) && !mmgr_line_ok(&args->text_out->line)) ? REDDO2D_NO_CELL : answer;
}

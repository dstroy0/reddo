// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// carry_test.c: the check of the identities of the bones and of an animation on other bones (bone_id.h, carry.h). The
// three skeletons of the check have no name of a bone in common. The second one is the first one with other names, and
// it takes the same pose. The third one is smaller, its bones go along their y, and its limbs bend in the setup pose.
// The ends of its limbs go where those of the first one go, by the lengths of the limbs
#include "../../../../../../includes/reddo/reddo2d/bone_id.h"
#include "../../../../../../includes/reddo/reddo2d/carry.h"
#include "../../../../../../includes/reddo/reddo2d/pose.h"
#include "../../../check/check.h"
#include "base/arith/arith.h"
#include "cellularum_laboro/cellularum_laboro.h"

#define CHECK_BYTES 65536u
#define CHECK_CELL_DOUBLES (1u << 17u)
#define CHECK_FRAMES 48u

// a skeleton of the check, with its cell, its pose in the world and its setup pose there
typedef struct
{
    double cell[CHECK_CELL_DOUBLES];
    Reddo2dSkeleton skeleton;
    Reddo2dBoneIds ids;
    Reddo2dPose pose;
    Reddo2dPose rest;
} CheckSide;

static CheckSide s_from;
static CheckSide s_into;
static CheckSide s_made;
static char s_out[CHECK_BYTES];
static unsigned int s_lost;
// the limb of the next carry, EMBED_NULL for the whole body
static const char *s_limb;

// the bones of the first skeleton, with the name of each one
#define CHECK_TALL(all_, body_, trunk_, skull_, arm_, leg_)                                                            \
    "skeleton tall\nbone " all_ "\nbone " all_ ".spin y -60\nbone " all_ ".spin." body_ " y 10\n"                      \
    "bone " all_ ".spin." body_ "." trunk_ " rotation -90 length 40\n"                                                 \
    "bone " all_ ".spin." body_ "." trunk_ "." skull_ " x 40 length 20\n"                                              \
    "bone " all_ ".spin." body_ "." trunk_ "." arm_ " x 40 rotation 180 length 20\n"                                   \
    "bone " all_ ".spin." body_ "." trunk_ "." arm_ ".low x 20 length 20\n"                                            \
    "bone " all_ ".spin." body_ "." leg_ "_one rotation 90 length 25\n"                                                \
    "bone " all_ ".spin." body_ "." leg_ "_one.low x 25 length 25\n"                                                   \
    "bone " all_ ".spin." body_ "." leg_ "_two rotation 90 length 25\n"                                                \
    "bone " all_ ".spin." body_ "." leg_ "_two.low x 25 length 25\nbone " all_ ".aim\n"                                \
    "slot " all_ ".spin." body_ ".mark\n"                                                                              \
    "ik one bones " all_ ".spin." body_ "." leg_ "_one " all_ ".spin." body_ "." leg_ "_one.low target " all_          \
    ".aim mix 0\n"                                                                                                     \
    "ik two bones " all_ ".spin." body_ "." leg_ "_two " all_ ".spin." body_ "." leg_ "_two.low target " all_          \
    ".aim mix 0\n"                                                                                                     \
    "ik three bones " all_ ".spin." body_ "." trunk_ "." arm_ " " all_ ".spin." body_ "." trunk_ "." arm_              \
    ".low target " all_ ".aim mix 0\n"

// The animations of the first skeleton. `go` bends each limb and leans, `over` turns the whole body round one time, and
// `tremble` adds a turn of the trunk and of an arm. `paint` has a key of a slot alone
#define CHECK_MOTIONS                                                                                                  \
    "animation go\ntime 0\nr.spin.hips.translatey(4)\nr.spin.hips.trunk.rotate(deg 5)\n"                               \
    "r.spin.hips.trunk.arm.rotate(deg -50)\nr.spin.hips.trunk.arm.low.rotate(deg -70)\n"                               \
    "r.spin.hips.leg_one.rotate(deg -40)\nr.spin.hips.leg_one.low.rotate(deg 60)\n"                                    \
    "r.spin.hips.leg_two.rotate(deg 10)\nr.spin.hips.leg_two.low.rotate(deg 30)\n"                                     \
    "time 1\nr.spin.hips.translatey(8)\nr.spin.hips.trunk.rotate(deg 20)\n"                                            \
    "r.spin.hips.trunk.arm.rotate(deg -120)\nr.spin.hips.trunk.arm.low.rotate(deg -20)\n"                              \
    "r.spin.hips.leg_one.rotate(deg -60)\nr.spin.hips.leg_one.low.rotate(deg 90)\n"                                    \
    "r.spin.hips.leg_two.rotate(deg -20)\nr.spin.hips.leg_two.low.rotate(deg 50)\nend\n"                               \
    "animation over layered true\ntime 0\nr.translatex(0)\nr.spin.rotate(deg 0)\ntime 0.25\nr.spin.rotate(deg -90)\n"  \
    "time 0.5\nr.spin.rotate(deg -180)\ntime 0.75\nr.spin.rotate(deg -270)\ntime 1\nr.translatex(50)\n"                \
    "r.spin.rotate(deg -360)\nend\n"                                                                                   \
    "animation tremble layered true additive true\ntime 0\nr.spin.hips.trunk.rotate(deg 0)\n"                          \
    "r.spin.hips.trunk.arm.rotate(deg 0)\ntime 0.5\nr.spin.hips.trunk.rotate(deg 6)\n"                                 \
    "r.spin.hips.trunk.arm.rotate(deg -9)\nend\n"                                                                      \
    "animation paint\ntime 0\nr.spin.hips.mark.rgba(ff0000ff)\nend\n"

static const char s_tall[] = CHECK_TALL("r", "hips", "trunk", "skull", "arm", "leg") CHECK_MOTIONS;
static const char s_named[] = CHECK_TALL("all", "pelvis", "spine", "top", "wing", "stilt");

// A smaller skeleton. Its bones go along their y, its trunk has two bones, its limbs bend, and its legs have feet
static const char s_small[] =
    "skeleton small\nbone s\nbone s.pelvis y -26\nbone s.pelvis.belly rotation 8\nbone s.pelvis.belly.chest y -10\n"
    "bone s.pelvis.belly.chest.face y -10\nbone s.pelvis.belly.chest.paw y -8 rotation -30\n"
    "bone s.pelvis.belly.chest.paw.end y 9 rotation -80 length 1\nbone s.pelvis.belly.chest.paw.end.nail y 7\n"
    "bone s.pelvis.back rotation 12\nbone s.pelvis.back.shank y 13 rotation 35\n"
    "bone s.pelvis.back.shank.foot y 11 rotation -20\nbone s.pelvis.front rotation -30\n"
    "bone s.pelvis.front.shank y 13 rotation 45\nbone s.pelvis.front.shank.foot y 11 rotation -15\nbone s.aim\n"
    "ik a bones s.pelvis.back s.pelvis.back.shank target s.aim mix 0\n"
    "ik b bones s.pelvis.front s.pelvis.front.shank target s.aim mix 0\n"
    "ik c bones s.pelvis.belly.chest.paw s.pelvis.belly.chest.paw.end target s.aim mix 0 bendPositive false\n";

// The small skeleton with a bar over its chest, and an arm at each end of it
static const char s_barred[] =
    "skeleton barred\nbone b\nbone b.pelvis y -26\nbone b.pelvis.belly rotation 8\nbone b.pelvis.belly.chest y -18\n"
    "bone b.pelvis.belly.chest.near x 5\nbone b.pelvis.belly.chest.near.arm rotation -30\n"
    "bone b.pelvis.belly.chest.near.arm.end y 9 rotation -80\nbone b.pelvis.belly.chest.near.arm.end.nail y 7\n"
    "bone b.pelvis.belly.chest.far x -5\nbone b.pelvis.belly.chest.far.arm rotation 30\n"
    "bone b.pelvis.belly.chest.far.arm.end y 9 rotation -60\nbone b.pelvis.belly.chest.far.arm.end.nail y 7\n"
    "bone b.pelvis.belly.chest.face y -2\n"
    "bone b.pelvis.back rotation 12\nbone b.pelvis.back.shank y 13 rotation 35\nbone b.pelvis.back.shank.foot y 11\n"
    "bone b.pelvis.front rotation -30\nbone b.pelvis.front.shank y 13 rotation 45\n"
    "bone b.pelvis.front.shank.foot y 11\nbone b.aim\n"
    "ik a bones b.pelvis.back b.pelvis.back.shank target b.aim mix 0\n"
    "ik b bones b.pelvis.front b.pelvis.front.shank target b.aim mix 0\n"
    "ik c bones b.pelvis.belly.chest.near.arm b.pelvis.belly.chest.near.arm.end target b.aim mix 0\n"
    "ik d bones b.pelvis.belly.chest.far.arm b.pelvis.belly.chest.far.arm.end target b.aim mix 0\n";

static unsigned int length_of(const char *text)
{
    // a text of the check is under CHECK_BYTES
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = CHECK_BYTES);
}

// the text `text` read into `side`, with its identities and its setup pose: 1, or 0
static int reads(CheckSide *side, const char *text)
{
    Reddo2dSkeletonCounts counts;
    unsigned int line = 0u;
    const unsigned int length = length_of(text);
    if ((EMBED_CALL(reddo2d_skeleton.counted, Reddo2dSkeletonCfg, .text = text, .length = length,
                    .counts_out = &counts) != REDDO2D_READ) ||
        (EMBED_CALL(reddo2d_skeleton.bytes, Reddo2dSkeletonCfg, .counts = &counts) > EMBED_SIZEOF(side->cell)))
    {
        return 0;
    }
    EMBED_CALL(reddo2d_skeleton.laid, Reddo2dSkeletonCfg, .counts = &counts, .cell = side->cell,
               .skeleton = &side->skeleton);
    const unsigned int answer = EMBED_CALL(reddo2d_skeleton.read, Reddo2dSkeletonCfg, .text = text, .length = length,
                                           .skeleton = &side->skeleton, .owner = g_view_owner, .line_out = &line);
    (void)EMBED_CALL(reddo2d_bone_id.found, Reddo2dBoneIdCfg, .skeleton_read = &side->skeleton, .ids_out = &side->ids);
    EMBED_CALL(reddo2d_pose.setup, Reddo2dPoseCfg, .skeleton_read = &side->skeleton, .pose = &side->rest,
               .skin = REDDO2D_NONE);
    EMBED_CALL(reddo2d_pose.world, Reddo2dPoseCfg, .pose = &side->rest);
    return answer == REDDO2D_READ;
}

static unsigned int place_of(const CheckSide *side, const char *name)
{
    return EMBED_CALL(reddo2d_skeleton.found, Reddo2dSkeletonCfg, .skeleton_read = &side->skeleton, .name = name);
}

// the pose of the animation `name` of `side` at the time `time`, in the world
static void posed(CheckSide *side, const char *name, double time)
{
    EMBED_CALL(reddo2d_pose.setup, Reddo2dPoseCfg, .skeleton_read = &side->skeleton, .pose = &side->pose,
               .skin = REDDO2D_NONE);
    EMBED_CALL(reddo2d_pose.animated, Reddo2dPoseCfg, .skeleton_read = &side->skeleton, .pose = &side->pose,
               .animation = REDDO2D_SKELETON_INDEX(place_of(side, name)), .time = time);
    EMBED_CALL(reddo2d_pose.world, Reddo2dPoseCfg, .pose = &side->pose);
}

// the animations of the first skeleton on the bones of the text `into`, read into s_made: 1, or 0
static int carried(const char *into)
{
    PlatformText text;
    platform_text_begun(&text, CHECK_BYTES, platform_owner_place(g_view_owner), PLATFORM_TIER_MOVABLE);
    const int read = reads(&s_into, into);
    const unsigned int answer =
        read ? EMBED_CALL(reddo2d_carry.carried, Reddo2dCarryCfg, .from_read = &s_from.skeleton,
                          .into_read = &s_into.skeleton, .text = into, .length = length_of(into), .text_out = &text,
                          .lost_out = &s_lost, .limb = s_limb, .owner = g_view_owner)
             : REDDO2D_NO_CELL;
    const char *const bytes = platform_text_bytes(&text);
    EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = s_out, .src = (bytes != EMBED_NULL) ? bytes : "",
               .cap = CHECK_BYTES);
    platform_text_ended(&text);
    return (answer == REDDO2D_READ) && reads(&s_made, s_out);
}

static int needed(void)
{
    return EMBED_CALL(reddo2d_carry.needed, Reddo2dCarryCfg, .from_read = &s_from.skeleton,
                      .into_read = &s_into.skeleton);
}

// The end of the chain `at` of `side` from its start, against the turn of the bone that it hangs on, into `way`. The
// answer is the side of its bend
static float end_of(const CheckSide *side, unsigned int at, float *way)
{
    const Reddo2dReachChain *const reach = &side->ids.reach[at];
    const Reddo2dPoseBone *const one = &side->pose.bones[reach->bone[0]];
    const Reddo2dPoseBone *const two = &side->pose.bones[reach->bone[1]];
    // the small skeleton has a bone at the end of each chain, and the tall one has the length of the last bone
    const int next = ((reach->bone[1] + 1u) < side->skeleton.count.bones) &&
                     (side->skeleton.bones[reach->bone[1] + 1u].parent == reach->bone[1]);
    const Reddo2dPoseBone *const tip = &side->pose.bones[next ? (reach->bone[1] + 1u) : reach->bone[1]];
    const float length = next ? 0.0f : (float)side->skeleton.bones[reach->bone[1]].value[REDDO2D_BONE_LENGTH];
    const float end[2] = {tip->world_x + (tip->a * length), tip->world_y + (tip->c * length)};
    way[0] = end[0] - one->world_x;
    way[1] = end[1] - one->world_y;
    return ((two->world_x - one->world_x) * (end[1] - two->world_y)) -
           ((two->world_y - one->world_y) * (end[0] - two->world_x));
}

static int near(float value, float other, float within)
{
    return arith_abs_f32(value - other) <= within;
}

static void identities_checked(void)
{
    check_that(reads(&s_from, s_tall) && reads(&s_into, s_small) && (s_from.ids.reaches == 3u) &&
                   (s_into.ids.reaches == 3u),
               "each `ik` constraint of two bones is a chain");
    static const char *const s_same[][2] = {{"r", "s"},
                                            {"r.spin.hips", "s.pelvis"},
                                            {"r.spin.hips.trunk", "s.pelvis.belly"},
                                            {"r.spin.hips.trunk.skull", "s.pelvis.belly.chest.face"},
                                            {"r.spin.hips.trunk.arm", "s.pelvis.belly.chest.paw"},
                                            {"r.spin.hips.trunk.arm.low", "s.pelvis.belly.chest.paw.end"},
                                            {"r.spin.hips.leg_one", "s.pelvis.back"},
                                            {"r.spin.hips.leg_two.low", "s.pelvis.front.shank"}};
    int same = 1;
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_same) / EMBED_SIZEOF(s_same[0])); at += 1u)
    {
        const unsigned int one = REDDO2D_SKELETON_INDEX(place_of(&s_from, s_same[at][0]));
        const unsigned int two = REDDO2D_SKELETON_INDEX(place_of(&s_into, s_same[at][1]));
        const embed_u32 id = s_from.ids.id[one];
        same = same && (id != 0u) &&
               (EMBED_CALL(reddo2d_bone_id.bone, Reddo2dBoneIdCfg, .ids_read = &s_into.ids, .id = id) == two);
    }
    check_that(same, "a bone has the identity of the bone that does the same in a skeleton of other names and lengths");
    check_that(
        (s_into.ids.id[REDDO2D_SKELETON_INDEX(place_of(&s_into, "s.aim"))] == 0u) &&
            (EMBED_CALL(reddo2d_bone_id.bone, Reddo2dBoneIdCfg, .ids_read = &s_into.ids, .id = 0u) == REDDO2D_NONE),
        "a bone that does none of these has no identity");
    check_that(needed(), "a skeleton with other names needs the carry");
    check_that(reads(&s_into, s_tall) && !needed(), "a skeleton with the same names does not");
}

static void names_checked(void)
{
    check_that(carried(s_named) && (s_made.skeleton.count.animations == 3u) && (s_lost == 1u),
               "each animation of a bone goes, and the key of a slot is lost");
    int same = 1;
    for (unsigned int frame = 0u; frame <= CHECK_FRAMES; frame += 1u)
    {
        const double time = (double)frame / (double)CHECK_FRAMES;
        posed(&s_from, "go", time);
        posed(&s_made, "go", time);
        for (unsigned int bone = 0u; bone < s_from.skeleton.count.bones; bone += 1u)
        {
            const Reddo2dPoseBone *const one = &s_from.pose.bones[bone];
            const Reddo2dPoseBone *const two = &s_made.pose.bones[bone];
            same = same && near(one->a, two->a, 0.02f) && near(one->c, two->c, 0.02f) &&
                   near(one->world_x, two->world_x, 0.5f) && near(one->world_y, two->world_y, 0.5f);
        }
    }
    check_that(same, "a skeleton with other names alone takes the same pose at each time");
}

static void places_checked(void)
{
    check_that(carried(s_small), "the animations go to a skeleton of another size");
    const float share[3] = {16.0f / 40.0f, 24.0f / 50.0f, 24.0f / 50.0f};
    int there = 1;
    int bends = 1;
    for (unsigned int frame = 0u; frame <= 1u; frame += 1u)
    {
        posed(&s_from, "go", (double)frame);
        posed(&s_made, "go", (double)frame);
        for (unsigned int at = 0u; at < 3u; at += 1u)
        {
            float one[2];
            float two[2];
            const float first = end_of(&s_from, at, one);
            const float second = end_of(&s_made, at, two);
            there = there && near(one[0] * share[at], two[0], 0.1f) && near(one[1] * share[at], two[1], 0.1f);
            bends = bends && ((first < 0.0f) == (second < 0.0f));
        }
    }
    check_that(there, "the end of each chain goes to the same place by the lengths of the chains");
    check_that(bends, "each chain bends to the same side");
    posed(&s_made, "go", 0.5);
    const unsigned int foot = REDDO2D_SKELETON_INDEX(place_of(&s_made, "s.pelvis.back.shank.foot"));
    const unsigned int other = REDDO2D_SKELETON_INDEX(place_of(&s_made, "s.pelvis.front.shank.foot"));
    check_that(near(s_made.pose.bones[foot].c, 0.0f, 0.05f) && near(s_made.pose.bones[other].c, 0.0f, 0.05f),
               "a foot that the first skeleton does not have stays flat");
    posed(&s_made, "over", 1.0);
    const unsigned int body = REDDO2D_SKELETON_INDEX(place_of(&s_made, "s.pelvis"));
    check_that(near(s_made.pose.bones[0].world_x, 24.0f, 0.1f) &&
                   near(s_made.pose.bones[body].local.rotation, -360.0f, 0.1f),
               "a way goes by the lengths of the legs, and a whole turn stays a whole turn");
    posed(&s_made, "over", 0.5);
    check_that(near(s_made.pose.bones[body].local.rotation, -180.0f, 0.1f) &&
                   near(s_made.pose.bones[body].world_y, -26.0f - (20.0f * 24.0f / 50.0f), 0.1f),
               "a turn about a place over the body takes the body round that place");
    posed(&s_made, "tremble", 0.5);
    const unsigned int trunk = REDDO2D_SKELETON_INDEX(place_of(&s_made, "s.pelvis.belly"));
    const unsigned int arm = REDDO2D_SKELETON_INDEX(place_of(&s_made, "s.pelvis.belly.chest.paw"));
    check_that((s_made.skeleton.animations[REDDO2D_SKELETON_INDEX(place_of(&s_made, "tremble"))].additive == 1u) &&
                   near(s_made.pose.bones[trunk].local.rotation, 8.0f + 6.0f, 0.02f) &&
                   near(s_made.pose.bones[arm].local.rotation, -30.0f - 9.0f, 0.02f),
               "an additive animation gives the change of each turn alone");
}

// the identity of the bone `name` of `side`
static embed_u32 id_of(const CheckSide *side, const char *name)
{
    return side->ids.id[REDDO2D_SKELETON_INDEX(place_of(side, name))];
}

static void bar_checked(void)
{
    check_that(
        carried(s_barred) && (s_into.ids.reaches == 4u) &&
            (id_of(&s_into, "b.pelvis.belly.chest.near.arm") == id_of(&s_from, "r.spin.hips.trunk.arm")) &&
            (id_of(&s_into, "b.pelvis.belly.chest.far.arm") != id_of(&s_into, "b.pelvis.belly.chest.near.arm")) &&
            (id_of(&s_into, "b.pelvis.belly.chest.far.arm") != 0u),
        "an arm at the end of a bar has the identity of an arm on the trunk, and the other arm has another one");
    check_that((id_of(&s_into, "b.pelvis.belly.chest.face") == id_of(&s_from, "r.spin.hips.trunk.skull")) &&
                   (id_of(&s_into, "b.pelvis.belly") == id_of(&s_from, "r.spin.hips.trunk")) &&
                   (id_of(&s_into, "b.pelvis.belly.chest.near") == 0u),
               "the trunk and the head keep their identities under a bar, and the bar has none");
    int there = 1;
    for (unsigned int frame = 0u; frame <= 1u; frame += 1u)
    {
        posed(&s_from, "go", (double)frame);
        posed(&s_made, "go", (double)frame);
        float one[2];
        float two[2];
        (void)end_of(&s_from, 0u, one);
        (void)end_of(&s_made, 0u, two);
        there = there && near(one[0] * 0.4f, two[0], 0.1f) && near(one[1] * 0.4f, two[1], 0.1f);
    }
    check_that(there, "the hand of an arm on a bar goes to the same place from its shoulder");
}

// An arm on its own, with no body. Its bones go along their y, and it bends in its setup pose
static const char s_arm[] = "skeleton arm\nbone a\nbone a.up y -40 rotation -30\nbone a.up.low y 9 rotation -80\n"
                            "bone a.up.low.hand y 7\nbone a.aim\n"
                            "ik one bones a.up a.up.low target a.aim mix 0\n";

// 1 where the hand of the chain `at` of s_made goes where that of the chain `other` of s_from goes, by `share`
static int hand_same(unsigned int other, unsigned int at, float share)
{
    int same = 1;
    for (unsigned int frame = 0u; frame <= 1u; frame += 1u)
    {
        posed(&s_from, "go", (double)frame);
        posed(&s_made, "go", (double)frame);
        float one[2];
        float two[2];
        (void)end_of(&s_from, other, one);
        (void)end_of(&s_made, at, two);
        // the trunk leans in the first skeleton, and the arm on its own hangs on nothing that leans
        const unsigned int base = s_from.ids.reach[other].base;
        const Reddo2dPoseBone *const now = &s_from.pose.bones[base];
        const Reddo2dPoseBone *const rest = &s_from.rest.bones[base];
        const float lean = arith_atan2_f32(now->c, now->a) - arith_atan2_f32(rest->c, rest->a);
        const float across = (one[0] * arith_cos_f32(lean)) + (one[1] * arith_sin_f32(lean));
        const float down = (one[1] * arith_cos_f32(lean)) - (one[0] * arith_sin_f32(lean));
        same = same && near(across * share, two[0], 0.1f) && near(down * share, two[1], 0.1f);
    }
    return same;
}

static void limb_checked(void)
{
    s_limb = "r.spin.hips.trunk.arm";
    check_that(reads(&s_from, s_tall) && carried(s_arm) && (s_made.skeleton.count.animations == 2u) &&
                   hand_same(0u, 0u, 16.0f / 40.0f),
               "an arm on its own takes the motions of an arm of a body, and nothing else");
    static char s_kept[CHECK_BYTES];
    EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = s_kept, .src = s_out, .cap = CHECK_BYTES);
    s_limb = "s.pelvis.belly.chest.paw";
    check_that(reads(&s_from, s_kept) && carried(s_small) && hand_same(0u, 0u, 1.0f),
               "the arm goes on another body, and its hand does the same there");
    s_limb = "s.pelvis.nothing";
    check_that(!carried(s_small), "a limb that is not there is a refusal");
    s_limb = EMBED_NULL;
}

// The first skeleton with a foot that takes no turn from its leg. In `push` its heel is up by 20 degrees, and in `bend`
// it has no key
static const char s_footed[] = CHECK_TALL(
    "r", "hips", "trunk", "skull", "arm",
    "leg") "bone r.spin.hips.leg_one.low.foot x 25 length 8 inherit noRotationOrReflection\n"
           "animation push\ntime 0\nr.spin.hips.leg_one.rotate(deg -40)\nr.spin.hips.leg_one.low.rotate(deg 60)\n"
           "r.spin.hips.leg_one.low.foot.rotate(deg 20)\nend\n"
           "animation bend\ntime 0\nr.spin.hips.leg_one.rotate(deg -40)\nr.spin.hips.leg_one.low.rotate(deg 60)\nend\n";

// a foot goes to another body by its turn against the ground, and one with no key stays flat
static void foot_checked(void)
{
    const int goes = reads(&s_from, s_footed) && carried(s_small);
    float slope[2] = {0.0f, 0.0f};
    static const char *const s_names[2] = {"push", "bend"};
    for (unsigned int at = 0u; goes && (at < 2u); at += 1u)
    {
        posed(&s_made, s_names[at], 0.0);
        const unsigned int foot = REDDO2D_SKELETON_INDEX(place_of(&s_made, "s.pelvis.back.shank.foot"));
        const Reddo2dPoseBone *const own = &s_made.pose.bones[foot];
        slope[at] = arith_atan2_f32(own->c, own->a) * (float)(180.0 / ARITH_PI);
    }
    check_that(goes && near(slope[0] - slope[1], 20.0f, 0.1f) && near(slope[1], 0.0f, 3.0f),
               "a foot keeps its turn against the ground, and one with no key stays flat");
}

// A body whose two hands meet before its chest, and a body with wide shoulders on a bar and longer arms
static const char s_meets[] =
    "skeleton tall\n"
    "bone r\n"
    "bone r.spin y -60\n"
    "bone r.spin.hips y 10\n"
    "bone r.spin.hips.trunk rotation -90 length 40\n"
    "bone r.spin.hips.trunk.bar x 40 rotation 90 scaleX 0.01 bar true\n"
    "bone r.spin.hips.trunk.near x 40 rotation 180 length 20 side -10\n"
    "bone r.spin.hips.trunk.near.out bar true\n"
    "bone r.spin.hips.trunk.near.low x 20 length 20\n"
    "bone r.spin.hips.trunk.near.low.out bar true\n"
    "bone r.spin.hips.trunk.far x 40 rotation 180 length 20 side 10\n"
    "bone r.spin.hips.trunk.far.out bar true\n"
    "bone r.spin.hips.trunk.far.low x 20 length 20\n"
    "bone r.spin.hips.trunk.far.low.out bar true\n"
    "bone r.spin.hips.one rotation 90 length 25 side -4\n"
    "bone r.spin.hips.one.low x 25 length 25\n"
    "bone r.spin.hips.two rotation 90 length 25 side 4\n"
    "bone r.spin.hips.two.low x 25 length 25\n"
    "bone r.aim\n"
    "ik near bones r.spin.hips.trunk.near r.spin.hips.trunk.near.low target r.aim mix 0\n"
    "ik far bones r.spin.hips.trunk.far r.spin.hips.trunk.far.low target r.aim mix 0\n"
    "ik one bones r.spin.hips.one r.spin.hips.one.low target r.aim mix 0\n"
    "ik two bones r.spin.hips.two r.spin.hips.two.low target r.aim mix 0\n"
    "animation meets layered true\ntime 0\n"
    "r.spin.hips.trunk.near.rotate(deg 16.388)\nr.spin.hips.trunk.near.low.rotate(deg -131.843)\n"
    "r.spin.hips.trunk.near.out.rotate(deg 26.559)\nr.spin.hips.trunk.near.low.out.rotate(deg 33.565)\n"
    "r.spin.hips.trunk.far.rotate(deg -16.388)\nr.spin.hips.trunk.far.low.rotate(deg -228.157)\n"
    "r.spin.hips.trunk.far.out.rotate(deg 26.559)\nr.spin.hips.trunk.far.low.out.rotate(deg 33.565)\n"
    "end\n";
static const char s_wide[] =
    "skeleton wide\n"
    "bone b\n"
    "bone b.all y -80\n"
    "bone b.all.pelvis y 10\n"
    "bone b.all.pelvis.chest rotation -90 length 60\n"
    "bone b.all.pelvis.chest.bar x 60 rotation 90 length 20 bar true\n"
    "bone b.all.pelvis.chest.bar.wing x -20 rotation 90 length 30\n"
    "bone b.all.pelvis.chest.bar.wing.out bar true\n"
    "bone b.all.pelvis.chest.bar.wing.low x 30 length 30\n"
    "bone b.all.pelvis.chest.bar.wing.low.out bar true\n"
    "bone b.all.pelvis.chest.bar.other x 20 rotation 90 length 30\n"
    "bone b.all.pelvis.chest.bar.other.out bar true\n"
    "bone b.all.pelvis.chest.bar.other.low x 30 length 30\n"
    "bone b.all.pelvis.chest.bar.other.low.out bar true\n"
    "bone b.all.pelvis.stilt rotation 90 length 25 side -4\n"
    "bone b.all.pelvis.stilt.low x 25 length 25\n"
    "bone b.all.pelvis.peg rotation 90 length 25 side 4\n"
    "bone b.all.pelvis.peg.low x 25 length 25\n"
    "bone b.aim\n"
    "ik wing bones b.all.pelvis.chest.bar.wing b.all.pelvis.chest.bar.wing.low target b.aim mix 0\n"
    "ik other bones b.all.pelvis.chest.bar.other b.all.pelvis.chest.bar.other.low target b.aim mix 0\n"
    "ik stilt bones b.all.pelvis.stilt b.all.pelvis.stilt.low target b.aim mix 0\n"
    "ik peg bones b.all.pelvis.peg b.all.pelvis.peg.low target b.aim mix 0\n";

// the place of the hand of the chain `at` of `side` from the middle of the shoulders: across, down and to the front
static void hand_of(const CheckSide *side, unsigned int at, float *place)
{
    const Reddo2dReachChain *const reach = &side->ids.reach[at];
    const unsigned int first = reach->bone[0];
    const unsigned int bar = side->ids.bar[1];
    place[0] = (float)side->skeleton.bones[first].value[REDDO2D_BONE_SIDE] +
               (side->rest.bones[first].world_x - side->rest.bones[bar].world_x);
    place[1] = 0.0f;
    place[2] = 0.0f;
    for (unsigned int bone = 0u; bone < 2u; bone += 1u)
    {
        const Reddo2dPoseBone *const own = &side->pose.bones[reach->bone[bone]];
        const float length = (float)side->skeleton.bones[reach->bone[bone]].value[REDDO2D_BONE_LENGTH];
        // a turn of a few degrees is far inside a float
        const float out = side->pose.bones[reach->out[bone]].local.rotation * (float)(ARITH_PI / 180.0);
        place[0] += own->a * length * arith_cos_f32(out);
        place[1] += own->c * length * arith_cos_f32(out);
        place[2] += length * arith_sin_f32(out);
    }
}

// two hands that meet before the chest meet on a body with wider shoulders
static void room_checked(void)
{
    int meets = reads(&s_from, s_meets) && carried(s_wide);
    unsigned int hands = 0u;
    if (meets)
    {
        posed(&s_made, "meets", 0.0);
    }
    for (unsigned int at = 0u; meets && (at < s_made.ids.reaches); at += 1u)
    {
        if (s_made.ids.reach[at].level == 1u)
        {
            float place[3];
            hand_of(&s_made, at, place);
            meets = near(place[0], 0.0f, 0.2f) && near(place[1], 15.0f, 0.2f) && near(place[2], 30.0f, 0.2f);
            hands += 1u;
        }
    }
    check_that(meets && (hands == 2u), "two hands that meet before the chest meet on a body with wider shoulders");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    identities_checked();
    names_checked();
    places_checked();
    bar_checked();
    limb_checked();
    foot_checked();
    room_checked();
    return check_ended();
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// merge_mix_test.c: the check of a mix, an animation that plays others at one time (merge.h). The pose of a mix is the
// pose of a state with each part on a track of its own, at each time. Two mixes share the sliders that do the same
// work. The last frame of a mix is the end of its longest part, and each other animation stays as it was
#include "../../../../../../includes/reddo/reddo2d/merge.h"
#include "../../../../../../includes/reddo/reddo2d/state.h"
#include "../../../check/check.h"
#include "base/arith/arith.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "platform/platform.h"

#define CHECK_BYTES 65536u
#define CHECK_CELL_DOUBLES (1u << 16u)
#define CHECK_FRAMES 60u
#define CHECK_SECONDS 1.2

static double s_cell[CHECK_CELL_DOUBLES];
static Reddo2dSkeleton s_skeleton;
static Reddo2dPose s_setup;
static Reddo2dPose s_pose;
static Reddo2dPose s_other;
static Reddo2dState s_state;
static char s_text[CHECK_BYTES];
static char s_out[CHECK_BYTES];
static unsigned int s_refused;
static unsigned int s_line;
static unsigned int s_steps = 1u;
static double s_blend;

#define CHECK_BONES "skeleton hero\nbone root\nbone root.arm x 4 rotation 20 length 20\nbone root.arm.hand x 20\n"
#define CHECK_RUN                                                                                                      \
    "animation run\ntime 0\nroot.translatey(0)\nroot.arm.rotate(deg 0)\nroot.arm.hand.rotate(deg 5)\n"                 \
    "time 0.5\nroot.translatey(-6)\nroot.arm.rotate(deg 60)\n"                                                         \
    "time 1\nroot.translatey(0)\nroot.arm.rotate(deg -25)\nroot.arm.hand.rotate(deg 5)\nend\n"
#define CHECK_WAVE                                                                                                     \
    "animation wave layered true\ntime 0\nroot.arm.hand.rotate(deg -40)\n"                                             \
    "time 0.2\nroot.arm.hand.rotate(deg 40)\ntime 0.4\nroot.arm.hand.rotate(deg -40)\nend\n"
#define CHECK_SHAKE                                                                                                    \
    "animation shake layered true\ntime 0\nroot.translatex(0)\nroot.arm.rotate(deg 0)\n"                               \
    "time 0.15\nroot.translatex(3)\nroot.arm.rotate(deg 9)\ntime 0.3\nroot.translatex(0)\nroot.arm.rotate(deg "        \
    "0)\nend\n"
#define CHECK_STILL "animation still\ntime 0\nroot.arm.rotate(deg 33)\nend\n"
// a way of 30 units that turns round one time, and a step of a half second
#define CHECK_WAY "animation way layered true\ntime 0\nroot.translatex(0)\ntime 0.5\nroot.translatex(30)\nend\n"
#define CHECK_WHOLE CHECK_BONES CHECK_RUN CHECK_WAVE CHECK_SHAKE CHECK_STILL CHECK_WAY

static unsigned int length_of(const char *text)
{
    // a text of the check is under CHECK_BYTES
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = CHECK_BYTES);
}

// the mix `name` of the `parts` parts at `part` put into the text `into`. The new text goes into s_out
static unsigned int mixed(const char *into, const char *name, const Reddo2dMixPart *part, unsigned int parts,
                          double seconds, int replaces)
{
    PlatformText text;
    platform_text_begun(&text, CHECK_BYTES, platform_owner_place(g_view_owner), PLATFORM_TIER_MOVABLE);
    const unsigned int answer = EMBED_CALL(
        reddo2d_merge.mixed, Reddo2dMergeCfg, .into = {into, length_of(into)}, .name = name, .parts_read = part,
        .parts = parts, .steps = s_steps, .seconds_read = &seconds, .blend = s_blend, .replaces = replaces,
        .text_out = &text, .refused_out = &s_refused, .line_out = &s_line, .owner = g_view_owner);
    const char *const bytes = platform_text_bytes(&text);
    EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = s_out, .src = (bytes != EMBED_NULL) ? bytes : "",
               .cap = CHECK_BYTES);
    platform_text_ended(&text);
    return answer;
}

// the text in s_out as the text of the next mix
static const char *out_kept(void)
{
    EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = s_text, .src = s_out, .cap = CHECK_BYTES);
    return s_text;
}

// the text `text` read into the skeleton of the check, and its setup pose: 1, or 0
static int reads(const char *text)
{
    Reddo2dSkeletonCounts counts;
    unsigned int line = 0u;
    const unsigned int length = length_of(text);
    if ((EMBED_CALL(reddo2d_skeleton.counted, Reddo2dSkeletonCfg, .text = text, .length = length,
                    .counts_out = &counts) != REDDO2D_READ) ||
        (EMBED_CALL(reddo2d_skeleton.bytes, Reddo2dSkeletonCfg, .counts = &counts) > EMBED_SIZEOF(s_cell)))
    {
        return 0;
    }
    EMBED_CALL(reddo2d_skeleton.laid, Reddo2dSkeletonCfg, .counts = &counts, .cell = s_cell, .skeleton = &s_skeleton);
    const unsigned int answer = EMBED_CALL(reddo2d_skeleton.read, Reddo2dSkeletonCfg, .text = text, .length = length,
                                           .skeleton = &s_skeleton, .owner = g_view_owner, .line_out = &line);
    EMBED_CALL(reddo2d_pose.setup, Reddo2dPoseCfg, .skeleton_read = &s_skeleton, .pose = &s_setup,
               .skin = REDDO2D_NONE);
    return answer == REDDO2D_READ;
}

static unsigned int animation_of(const char *name)
{
    return REDDO2D_SKELETON_INDEX(
        EMBED_CALL(reddo2d_skeleton.found, Reddo2dSkeletonCfg, .skeleton_read = &s_skeleton, .name = name));
}

// 1 where each bone of the two poses has the same matrix in the world
static int poses_same(void)
{
    int same = 1;
    for (unsigned int at = 0u; at < s_skeleton.count.bones; at += 1u)
    {
        const Reddo2dPoseBone *const one = &s_pose.bones[at];
        const Reddo2dPoseBone *const two = &s_other.bones[at];
        const float apart = arith_abs_f32(one->a - two->a) + arith_abs_f32(one->b - two->b) +
                            arith_abs_f32(one->c - two->c) + arith_abs_f32(one->d - two->d);
        const float away = arith_abs_f32(one->world_x - two->world_x) + arith_abs_f32(one->world_y - two->world_y);
        same = same && (apart < 0.001f) && (away < 0.01f);
    }
    return same;
}

// The animation `name` at the time `time` on the pose of the check, in the world
static void posed(const char *name, double time)
{
    s_pose = s_setup;
    EMBED_CALL(reddo2d_pose.animated, Reddo2dPoseCfg, .skeleton_read = &s_skeleton, .pose = &s_pose,
               .animation = animation_of(name), .time = time);
    EMBED_CALL(reddo2d_pose.world, Reddo2dPoseCfg, .pose = &s_pose);
}

// the count of the frames of the mix `name` whose pose is that of a state with the parts on its tracks
static unsigned int frames_same(const char *name, const Reddo2dMixPart *part, unsigned int parts, double seconds)
{
    unsigned int same = 0u;
    for (unsigned int frame = 0u; frame <= CHECK_FRAMES; frame += 1u)
    {
        const double time = (seconds * (double)frame) / (double)CHECK_FRAMES;
        EMBED_CALL(reddo2d_state.cleared, Reddo2dStateCfg, .state = &s_state);
        for (unsigned int at = 0u; at < parts; at += 1u)
        {
            const unsigned int animation = animation_of(part[at].name);
            const unsigned int repeats = (s_skeleton.animations[animation].duration < seconds) ? 1u : 0u;
            (void)EMBED_CALL(reddo2d_state.set, Reddo2dStateCfg, .state = &s_state, .skeleton_read = &s_skeleton,
                             .track = at, .animation = animation, .loop = repeats, .additive = part[at].additive);
        }
        EMBED_CALL(reddo2d_state.stepped, Reddo2dStateCfg, .state = &s_state, .delta = time);
        EMBED_CALL(reddo2d_state.applied, Reddo2dStateCfg, .state = &s_state, .pose_read = &s_setup, .pose = &s_other);
        posed(name, time);
        same += poses_same() ? 1u : 0u;
    }
    return same;
}

static const Reddo2dMixPart s_parts[] = {{"run", 0u, 0u, 0u}, {"wave", 0u, 0u, 0u}, {"shake", 1u, 0u, 0u}};
#define CHECK_PARTS 3u

static void poses_checked(void)
{
    const int made = mixed(CHECK_WHOLE, "run_and_wave", s_parts, CHECK_PARTS, 0.0, 0) == REDDO2D_READ;
    check_that(made && reads(s_out) && (s_skeleton.count.constraints == CHECK_PARTS) &&
                   (s_skeleton.animations[animation_of("run_and_wave")].duration == 1.0),
               "a mix has a slider for each part, and it is as long as its longest part");
    check_that(frames_same("run_and_wave", s_parts, CHECK_PARTS, 1.0) == (CHECK_FRAMES + 1u),
               "each frame of a mix has the pose of a state with the parts on its tracks");
    posed("run", 0.3);
    s_other = s_pose;
    check_that(reads(CHECK_WHOLE), "the skeleton before the mix reads");
    posed("run", 0.3);
    check_that(poses_same(), "another animation of the skeleton has the pose that it had before the mix");
    check_that((mixed(CHECK_WHOLE, "long", s_parts, CHECK_PARTS, CHECK_SECONDS, 0) == REDDO2D_READ) && reads(s_out) &&
                   (frames_same("long", s_parts, CHECK_PARTS, CHECK_SECONDS) == (CHECK_FRAMES + 1u)),
               "with a length of its own, each shorter part of a mix repeats");
    static const Reddo2dMixPart s_still[] = {{"still", 0u, 0u, 0u}};
    check_that((mixed(CHECK_WHOLE, "pose", s_still, 1u, 0.0, 0) == REDDO2D_READ) && reads(s_out) &&
                   (s_skeleton.animations[animation_of("pose")].duration == 0.0) &&
                   (frames_same("pose", s_still, 1u, 0.0) == (CHECK_FRAMES + 1u)),
               "a mix of one pose is that pose");
}

static void shared_checked(void)
{
    static const Reddo2dMixPart s_other_way[] = {{"wave", 0u, 0u, 0u}, {"run", 0u, 0u, 0u}};
    (void)mixed(CHECK_WHOLE, "one", s_parts, CHECK_PARTS, 0.0, 0);
    check_that((mixed(out_kept(), "two", s_parts, 2u, 0.0, 0) == REDDO2D_READ) && reads(s_out) &&
                   (s_skeleton.count.constraints == CHECK_PARTS) &&
                   (frames_same("two", s_parts, 2u, 1.0) == (CHECK_FRAMES + 1u)),
               "a second mix takes the sliders of the first one that do the same work");
    check_that((mixed(out_kept(), "three", s_other_way, 2u, 0.0, 0) == REDDO2D_READ) && reads(s_out) &&
                   (s_skeleton.count.constraints == (CHECK_PARTS + 1u)) &&
                   (frames_same("three", s_other_way, 2u, 1.0) == (CHECK_FRAMES + 1u)) &&
                   (frames_same("one", s_parts, CHECK_PARTS, 1.0) == (CHECK_FRAMES + 1u)),
               "a mix in another order takes a new slider where the order needs it, and the first mix stays");
    const unsigned int animations = s_skeleton.count.animations;
    check_that((mixed(out_kept(), "one", s_other_way, 2u, 0.0, 1) == REDDO2D_READ) && reads(s_out) &&
                   (s_skeleton.count.animations == animations) &&
                   (frames_same("one", s_other_way, 2u, 1.0) == (CHECK_FRAMES + 1u)),
               "with replace, a mix takes the place of the one with its name");
    (void)mixed(CHECK_WHOLE, "one", s_parts, CHECK_PARTS, 0.0, 0);
    (void)mixed(out_kept(), "two", s_parts, 1u, 0.0, 0);
    check_that((mixed(out_kept(), "one", s_other_way, 1u, 0.0, 1) == REDDO2D_READ) && reads(s_out) &&
                   (s_skeleton.count.constraints == 2u) &&
                   (frames_same("two", s_parts, 1u, 1.0) == (CHECK_FRAMES + 1u)),
               "the sliders of the old mix go out, and the one that another mix has stays");
}

// 1 where the mix `name` at the time `time` has the pose of `other` at the time `inside`, moved by `across`
static int pose_as(const char *name, double time, const char *other, double inside, float across)
{
    posed(other, inside);
    s_other = s_pose;
    for (unsigned int bone = 0u; bone < s_skeleton.count.bones; bone += 1u)
    {
        s_other.bones[bone].world_x += across;
    }
    posed(name, time);
    return poses_same();
}

static void steps_checked(void)
{
    // the run and its way, then the pose that stays for its given time, then the way two times with the run
    static const Reddo2dMixPart s_story[] = {
        {"run", 0u, 0u, 0u}, {"way", 0u, 0u, 2u}, {"still", 0u, 1u, 0u}, {"run", 0u, 2u, 0u}, {"way", 0u, 2u, 0u}};
    static const double s_seconds[] = {0.0, 0.4, 0.0};
    PlatformText text;
    platform_text_begun(&text, CHECK_BYTES, platform_owner_place(g_view_owner), PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_merge.mixed, Reddo2dMergeCfg, .into = {CHECK_WHOLE, length_of(CHECK_WHOLE)}, .name = "story",
                   .parts_read = s_story, .parts = 5u, .steps = 3u, .seconds_read = s_seconds, .text_out = &text,
                   .refused_out = &s_refused, .line_out = &s_line, .owner = g_view_owner);
    const char *const bytes = platform_text_bytes(&text);
    EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = s_out, .src = (bytes != EMBED_NULL) ? bytes : "",
               .cap = CHECK_BYTES);
    platform_text_ended(&text);
    check_that((answer == REDDO2D_READ) && reads(s_out) &&
                   arith_abs(s_skeleton.animations[animation_of("story")].duration - 2.4) < 0.0001,
               "a mix of steps is as long as its steps");
    check_that(pose_as("story", 0.25, "run", 0.25, 15.0f) && pose_as("story", 0.75, "run", 0.75, 45.0f),
               "a way that goes round goes on from its last place");
    check_that(pose_as("story", 1.2, "still", 0.0, 60.0f),
               "the next step plays alone, at the place of the way before it");
    check_that(pose_as("story", 1.9, "run", 0.5, 90.0f) && pose_as("story", 2.4, "run", 1.0, 120.0f),
               "a later way goes on from the sum of the ways before it");
    static const Reddo2dMixPart s_twice[] = {{"story", 0u, 0u, 2u}};
    check_that((mixed(out_kept(), "twice", s_twice, 1u, 0.0, 0) == REDDO2D_READ) && reads(s_out) &&
                   pose_as("twice", 1.9, "story", 1.9, 0.0f) && pose_as("twice", 2.4 + 1.2, "still", 0.0, 180.0f) &&
                   pose_as("twice", 4.8, "run", 1.0, 240.0f),
               "a mix that repeats plays each of its steps again, and its ways go on");
}

static void blend_checked(void)
{
    static const Reddo2dMixPart s_two[] = {{"still", 0u, 0u, 0u}, {"turned", 0u, 1u, 0u}};
    static const char s_poses[] = CHECK_BONES "animation still\ntime 0\nroot.arm.rotate(deg 30)\ntime 1\n"
                                              "root.arm.rotate(deg 30)\nend\n"
                                              "animation turned\ntime 0\nroot.arm.rotate(deg 70)\ntime 1\n"
                                              "root.arm.rotate(deg 70)\nend\n";
    s_steps = 2u;
    s_blend = 0.2;
    PlatformText text;
    platform_text_begun(&text, CHECK_BYTES, platform_owner_place(g_view_owner), PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_merge.mixed, Reddo2dMergeCfg, .into = {s_poses, length_of(s_poses)}, .name = "both",
                   .parts_read = s_two, .parts = 2u, .steps = s_steps, .blend = s_blend, .text_out = &text,
                   .refused_out = &s_refused, .line_out = &s_line, .owner = g_view_owner);
    const char *const bytes = platform_text_bytes(&text);
    EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = s_out, .src = (bytes != EMBED_NULL) ? bytes : "",
               .cap = CHECK_BYTES);
    platform_text_ended(&text);
    s_steps = 1u;
    s_blend = 0.0;
    const double at[4] = {0.9, 1.1, 1.2, 1.9};
    const float turn[4] = {30.0f, 50.0f, 70.0f, 70.0f};
    int blends = (answer == REDDO2D_READ) && reads(s_out);
    for (unsigned int place = 0u; blends && (place < 4u); place += 1u)
    {
        posed("both", at[place]);
        // the arm has a turn of 20 degrees in the setup pose
        blends = arith_abs_f32(s_pose.bones[1].applied.rotation - 20.0f - turn[place]) < 0.01f;
    }
    check_that(blends, "over the blend, a step takes the place of the one before it");
}

static void refusals_checked(void)
{
    static const Reddo2dMixPart s_swim[] = {{"run", 0u, 0u, 0u}, {"swim", 0u, 0u, 0u}};
    check_that((mixed(CHECK_WHOLE, "a", s_swim, 2u, 0.0, 0) == REDDO2D_NAME_UNKNOWN) && (s_refused == 1u) &&
                   (s_out[0] == '\0'),
               "a part that the skeleton does not have is a refusal with its place");
    check_that((mixed(CHECK_WHOLE, "run", s_parts, 2u, 0.0, 0) == REDDO2D_TWICE) && (s_line != 0u),
               "a name that is there is a refusal with its line");
    check_that(mixed(CHECK_WHOLE, "run", s_parts, 2u, 0.0, 1) == REDDO2D_RANGE, "a mix does not play itself");
    check_that(mixed(CHECK_WHOLE, "a", s_parts, 0u, 0.0, 0) == REDDO2D_RANGE, "a mix of no part is a refusal");
    static const Reddo2dMixPart s_nested[] = {{"one", 0u, 0u, 0u}};
    (void)mixed(CHECK_WHOLE, "one", s_parts, CHECK_PARTS, 0.0, 0);
    check_that((mixed(out_kept(), "a", s_nested, 1u, 0.0, 0) == REDDO2D_READ) && reads(s_out) &&
                   (frames_same("a", s_parts, CHECK_PARTS, 1.0) == (CHECK_FRAMES + 1u)),
               "a mix of a mix has the pose of that mix");
    s_steps = 2u;
    check_that(mixed(CHECK_WHOLE, "a", s_parts, 2u, 0.0, 0) == REDDO2D_RANGE, "a step with no part is a refusal");
    s_steps = 1u;
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    poses_checked();
    shared_checked();
    steps_checked();
    blend_checked();
    refusals_checked();
    return check_ended();
}

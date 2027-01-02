// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// turn_test.c: the check of an animation from other sides (turn.h). From the side that it shows in the file, a motion
// is the same. From the other side it is the mirror of that. A limb that points ahead is short from the front, and the
// two shoulders go one behind the other from the side. A view from above moves what is near down. A way goes as far as
// the view shows, and a whole turn of the body stays a whole turn
#include "../../../../../../includes/reddo/reddo2d/pose.h"
#include "../../../../../../includes/reddo/reddo2d/turn.h"
#include "../../../check/check.h"
#include "base/arith/arith.h"
#include "cellularum_laboro/cellularum_laboro.h"

#define CHECK_BYTES 262144u
#define CHECK_CELL_DOUBLES (1u << 18u)
#define CHECK_FRAMES 30u

static double s_cell[CHECK_CELL_DOUBLES];
static double s_other_cell[CHECK_CELL_DOUBLES];
static Reddo2dSkeleton s_skeleton;
static Reddo2dSkeleton s_turned;
static Reddo2dPose s_pose;
static Reddo2dPose s_other;
static char s_out[CHECK_BYTES];
// the limb that holds the pose `grip` in the next turn, EMBED_NULL for none
static const char *s_hold;
// the part of its swing that this limb keeps
static double s_sway;

// A body with two arms, two legs, a head with a face, and a bar for the shoulders. A slider plays `go`, as a mix does,
// and the new text has neither of them. `go` shows the side. In it the near
// arm points ahead at the start. `lift` shows the front
static const char s_text[] =
    "skeleton body\nbone r\nbone r.spin y -60\nbone r.spin.hips y 10\nbone r.spin.hips.trunk rotation -90 length 40\n"
    "bone r.spin.hips.trunk.head x 40 length 15\nbone r.spin.hips.trunk.head.face x 15 front 8\n"
    "bone r.spin.hips.trunk.bar x 40 rotation 90 scaleX 0.01 bar true\n"
    "bone r.spin.hips.trunk.near x 40 rotation 180 length 20 side 10\nbone r.spin.hips.trunk.near.low x 20 length 20\n"
    "bone r.spin.hips.trunk.far x 40 rotation 180 length 20 side -10\nbone r.spin.hips.trunk.far.low x 20 length 20\n"
    "bone r.spin.hips.one rotation 90 length 25 side 4\nbone r.spin.hips.one.low x 25 length 25 inherit noScale\n"
    "bone r.spin.hips.two rotation 90 length 25 side -4\nbone r.spin.hips.two.low x 25 length 25 inherit noScale\n"
    "bone r.aim\nslot r.spin.hips.trunk.far.art attachment arm\nslot r.spin.hips.trunk.art attachment coat\n"
    "slot r.spin.hips.trunk.head.face.eyes attachment open\nslot r.spin.hips.trunk.near.art attachment arm\n"
    "ik a bones r.spin.hips.trunk.near r.spin.hips.trunk.near.low target r.aim mix 0\n"
    "ik b bones r.spin.hips.trunk.far r.spin.hips.trunk.far.low target r.aim mix 0\n"
    "ik c bones r.spin.hips.one r.spin.hips.one.low target r.aim mix 0\n"
    "ik d bones r.spin.hips.two r.spin.hips.two.low target r.aim mix 0\n"
    "slider play animation go mix 0\n"
    "skin default\nattachment r.spin.hips.trunk.far.art.arm region\nline 0 0 20 0 color ffffffff stroke 3\nend\n"
    "attachment r.spin.hips.trunk.art.coat region\nline 0 0 40 0 color ffffffff stroke 9\nend\n"
    "attachment r.spin.hips.trunk.art.coat_back region\nline 0 0 40 0 color 808080ff stroke 9\nend\n"
    "attachment r.spin.hips.trunk.head.face.eyes.open region\ncircle 0 0 2 color 000000ff\nend\n"
    "attachment r.spin.hips.trunk.near.art.arm region\nline 0 0 20 0 color ffffffff stroke 3\nend\nend\n"
    "animation go yaw 90\ntime 0\nr.spin.hips.trunk.near.rotate(deg -90)\nr.spin.hips.trunk.near.low.rotate(deg 0)\n"
    "r.spin.hips.one.rotate(deg -30)\nr.spin.hips.one.low.rotate(deg 50)\nr.spin.hips.translatey(3)\n"
    "time 1\nr.spin.hips.trunk.near.rotate(deg 30)\nr.spin.hips.trunk.near.low.rotate(deg -60)\n"
    "r.spin.hips.one.rotate(deg 25)\nr.spin.hips.one.low.rotate(deg 10)\nr.spin.hips.translatey(6)\nend\n"
    "animation lift layered true\ntime 0\nr.spin.hips.trunk.near.rotate(deg -90)\nend\n"
    "animation over layered true yaw 90\ntime 0\nr.translatex(0)\nr.spin.rotate(deg 0)\ntime 0.25\n"
    "r.spin.rotate(deg 90)\ntime 0.5\nr.spin.rotate(deg 180)\ntime 0.75\nr.spin.rotate(deg 270)\ntime 1\n"
    "r.translatex(50)\nr.spin.rotate(deg 360)\nend\n"
    "animation tremble layered true additive true yaw 90\ntime 0\nr.spin.hips.trunk.near.rotate(deg 0)\ntime 0.5\n"
    "r.spin.hips.trunk.near.rotate(deg 8)\nend\n"
    "animation grip_side yaw 90\ntime 0\nr.spin.hips.trunk.near.low.rotate(deg -90)\nend\n";

static unsigned int length_of(const char *text)
{
    // a text of the check is under CHECK_BYTES
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = CHECK_BYTES);
}

// the text `text` read into `skeleton` at the cell `cell`: 1, or 0
static int reads(Reddo2dSkeleton *skeleton, double *cell, const char *text)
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
    EMBED_CALL(reddo2d_skeleton.laid, Reddo2dSkeletonCfg, .counts = &counts, .cell = cell, .skeleton = skeleton);
    return EMBED_CALL(reddo2d_skeleton.read, Reddo2dSkeletonCfg, .text = text, .length = length, .skeleton = skeleton,
                      .owner = g_view_owner, .line_out = &line) == REDDO2D_READ;
}

// the animation `name` turned to the yaw `yaw`, down by `pitch`, and the new text read
static unsigned int turned(const char *name, double yaw, double pitch)
{
    PlatformText text;
    platform_text_begun(&text, CHECK_BYTES, platform_owner_place(g_view_owner), PLATFORM_TIER_MOVABLE);
    unsigned int answer =
        EMBED_CALL(reddo2d_turn.turned, Reddo2dTurnCfg, .skeleton_read = &s_skeleton, .text = s_text,
                   .length = length_of(s_text), .names_read = &name, .names = 1u, .yaws_read = &yaw, .yaws = 1u,
                   .pitch = pitch, .hold = "grip", .holds_read = &s_hold, .holds = (s_hold != EMBED_NULL) ? 1u : 0u,
                   .sway = s_sway, .text_out = &text, .owner = g_view_owner);
    const char *const bytes = platform_text_bytes(&text);
    EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = s_out, .src = (bytes != EMBED_NULL) ? bytes : "",
               .cap = CHECK_BYTES);
    platform_text_ended(&text);
    answer = ((answer == REDDO2D_READ) && !reads(&s_turned, s_other_cell, s_out)) ? REDDO2D_UNREAD : answer;
    return answer;
}

// the pose of the animation `animation` of `skeleton` at the time `time` into `pose`, in the world
static void posed(const Reddo2dSkeleton *skeleton, Reddo2dPose *pose, unsigned int animation, double time)
{
    EMBED_CALL(reddo2d_pose.setup, Reddo2dPoseCfg, .skeleton_read = skeleton, .pose = pose, .skin = REDDO2D_NONE);
    EMBED_CALL(reddo2d_pose.animated, Reddo2dPoseCfg, .skeleton_read = skeleton, .pose = pose, .animation = animation,
               .time = time);
    EMBED_CALL(reddo2d_pose.world, Reddo2dPoseCfg, .pose = pose);
}

static unsigned int place_of(const char *name)
{
    return REDDO2D_SKELETON_INDEX(
        EMBED_CALL(reddo2d_skeleton.found, Reddo2dSkeletonCfg, .skeleton_read = &s_skeleton, .name = name));
}

static int near(float value, float other, float within)
{
    return arith_abs_f32(value - other) <= within;
}

// the end of the bone `name` of `pose`, one length along it, into `end`
static void end_of(const Reddo2dPose *pose, const char *name, float *end)
{
    const unsigned int bone = place_of(name);
    const Reddo2dPoseBone *const own = &pose->bones[bone];
    const float length = (float)s_skeleton.bones[bone].value[REDDO2D_BONE_LENGTH];
    end[0] = own->world_x + (own->a * length);
    end[1] = own->world_y + (own->c * length);
}

// The frames of `go` whose turn by `yaw` has each joint where the first one has it, across times `across`. A joint of a
// bone with a `side` keeps its distance to the side, as `aside` of it shows. A bone keeps a twentieth of its length at
// least, and thus an end that points at the viewer is a unit from its place
static unsigned int frames_same(float across, float aside, float within)
{
    static const char *const s_ends[] = {"r.spin.hips.trunk",          "r.spin.hips.trunk.head",
                                         "r.spin.hips.trunk.near.low", "r.spin.hips.trunk.far.low",
                                         "r.spin.hips.one.low",        "r.spin.hips.two.low"};
    static const float s_side[] = {0.0f, 0.0f, 10.0f, -10.0f, 4.0f, -4.0f};
    unsigned int same = 0u;
    for (unsigned int frame = 0u; frame <= CHECK_FRAMES; frame += 1u)
    {
        const double time = (double)frame / (double)CHECK_FRAMES;
        int whole = 1;
        posed(&s_skeleton, &s_pose, 0u, time);
        posed(&s_turned, &s_other, 0u, time);
        for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_side) / EMBED_SIZEOF(s_side[0])); at += 1u)
        {
            float one[2];
            float two[2];
            end_of(&s_pose, s_ends[at], one);
            end_of(&s_other, s_ends[at], two);
            whole =
                whole && near((one[0] * across) + (s_side[at] * aside), two[0], within) && near(one[1], two[1], within);
        }
        same += whole ? 1u : 0u;
    }
    return same;
}

static void sides_checked(void)
{
    check_that((turned("go", 90.0, 0.0) == REDDO2D_READ) && (frames_same(1.0f, 0.0f, 0.6f) == (CHECK_FRAMES + 1u)),
               "from the side that it was drawn in, a motion has each joint in its place");
    check_that((turned("go", 270.0, 0.0) == REDDO2D_READ) && (frames_same(-1.0f, 0.0f, 0.6f) == (CHECK_FRAMES + 1u)),
               "from the other side it is the mirror of that");
    check_that((turned("go", 45.0, 0.0) == REDDO2D_READ) &&
                   (frames_same(0.70711f, 0.70711f, 0.6f) == (CHECK_FRAMES + 1u)),
               "between the front and the side, each joint is between, and the shoulders are apart");
    check_that((turned("go", 0.0, 0.0) == REDDO2D_READ) && (frames_same(0.0f, 1.0f, 1.1f) == (CHECK_FRAMES + 1u)),
               "from the front, what goes ahead shows no way across");
}

static void view_checked(void)
{
    (void)turned("go", 0.0, 0.0);
    posed(&s_turned, &s_other, 0u, 0.0);
    const Reddo2dPoseBone *const arm = &s_other.bones[place_of("r.spin.hips.trunk.near")];
    check_that(near(arith_hypot_f32(arm->a, arm->c), 0.05f, 0.01f) &&
                   near(arith_hypot_f32(arm->b, arm->d), 1.0f, 0.02f),
               "an arm that points at the viewer is short, and as wide as before");
    const Reddo2dPoseBone *const bar = &s_other.bones[place_of("r.spin.hips.trunk.bar")];
    check_that(near(bar->a, 1.0f, 0.02f) && near(bar->c, 0.0f, 0.02f), "the bar of the shoulders goes across");
    (void)turned("go", 90.0, 30.0);
    posed(&s_turned, &s_other, 0u, 1.0);
    const float near_arm = s_other.bones[place_of("r.spin.hips.trunk.near")].world_y;
    const float far_arm = s_other.bones[place_of("r.spin.hips.trunk.far")].world_y;
    check_that(near(far_arm - near_arm, 10.0f, 0.3f), "from above, the shoulder that is nearer is lower");
    const Reddo2dPoseBone *const head = &s_other.bones[place_of("r.spin.hips.trunk.head")];
    check_that(near(arith_hypot_f32(head->a, head->c), 1.0f, 0.02f), "a head keeps its size");
    const unsigned int first = s_other.order[0];
    check_that(first == place_of("r.spin.hips.trunk.near.art"), "the arm that is farther draws first");
    (void)turned("go", 180.0, 0.0);
    posed(&s_turned, &s_other, 0u, 0.0);
    const unsigned int shown = s_other.slots[place_of("r.spin.hips.trunk.art")].attachment;
    check_that((s_other.slots[place_of("r.spin.hips.trunk.head.face.eyes")].color[3] == 0.0f) &&
                   (shown != REDDO2D_NONE) &&
                   EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = s_turned.attachments[shown].name, .other = "coat_back",
                              .cap = REDDO2D_CHAIN_BYTES),
               "from behind, the face does not show, and the coat has its back");
}

static void layers_checked(void)
{
    check_that((turned("lift", 90.0, 0.0) == REDDO2D_READ) && (s_turned.count.keys != 0u),
               "a layered motion turns too");
    int own = 1;
    for (unsigned int at = 0u; at < s_turned.count.keys; at += 1u)
    {
        own = own && (REDDO2D_SKELETON_INDEX(s_turned.keys[at].target) == place_of("r.spin.hips.trunk.near"));
    }
    check_that(own && (s_turned.animations[0].layered == 1u), "a layered motion has keys for its own bones alone");
    check_that(turned("over", 45.0, 0.0) == REDDO2D_READ, "a way of the whole body turns");
    posed(&s_turned, &s_other, 0u, 1.0);
    check_that(near(s_other.bones[0].world_x, 35.36f, 0.1f) &&
                   near(s_other.bones[place_of("r.spin")].local.rotation, 360.0f, 0.3f),
               "a way goes as far as the view shows, and a whole turn stays a whole turn");
    posed(&s_turned, &s_other, 0u, 0.5);
    check_that(near(s_other.bones[place_of("r.spin.hips")].world_y, -70.0f, 0.3f),
               "a body that is upside down has its hips over its middle");
    check_that(turned("tremble", 45.0, 0.0) == REDDO2D_READ, "an additive motion turns too");
    posed(&s_turned, &s_other, 0u, 0.0);
    const Reddo2dPoseValues *const arm = &s_other.bones[place_of("r.spin.hips.trunk.near")].local;
    check_that(near(arm->rotation, 180.0f, 0.1f) && near(arm->x, 40.0f, 0.1f) && near(arm->y, 0.0f, 0.1f),
               "an additive motion gives its change alone, and not the place of the shoulder");
}

// A limb that holds its place: its wrist is as far from its shoulder in each frame as the pose has it, from both sides
static void held_checked(void)
{
    const unsigned int shoulder = place_of("r.spin.hips.trunk.near");
    const unsigned int elbow = place_of("r.spin.hips.trunk.near.low");
    static const double s_yaws[2] = {90.0, 270.0};
    int holds = 1;
    for (unsigned int yaw = 0u; yaw < 2u; yaw += 1u)
    {
        s_hold = "r.spin.hips.trunk.near";
        holds = holds && (turned("go", s_yaws[yaw], 0.0) == REDDO2D_READ);
        for (unsigned int frame = 0u; holds && (frame <= CHECK_FRAMES); frame += 1u)
        {
            // the frames of a second are far inside a double
            posed(&s_turned, &s_other, 0u, (double)frame / (double)CHECK_FRAMES);
            const Reddo2dPoseBone *const low = &s_other.bones[elbow];
            const float down = low->world_y - s_other.bones[shoulder].world_y;
            const float across = low->world_x - s_other.bones[shoulder].world_x;
            // the forearm goes ahead of the body, and that way turns round from the other side
            const float ahead = (yaw == 0u) ? low->a : -low->a;
            holds = (arith_abs_f32(down - 20.0f) < 0.3f) && (arith_abs_f32(across) < 0.3f) && (ahead > 0.99f);
        }
    }
    check_that(holds, "a limb that holds its place does not swing, from each side");
    // the upper arm of `go` turns from -90 to 30, and a fourth of that is 30 degrees
    s_sway = 0.25;
    const int sways = turned("go", 90.0, 0.0) == REDDO2D_READ;
    float turn[2] = {0.0f, 0.0f};
    for (unsigned int end = 0u; sways && (end < 2u); end += 1u)
    {
        // the two ends of the animation are 0 and 1 second
        posed(&s_turned, &s_other, 0u, (double)end);
        turn[end] = arith_atan2_f32(s_other.bones[shoulder].c, s_other.bones[shoulder].a) * (float)(180.0 / ARITH_PI);
    }
    check_that(sways && (arith_abs_f32((turn[1] - turn[0]) - 30.0f) < 0.6f),
               "with a sway, such a limb keeps that part of its swing");
    s_sway = 2.0;
    check_that(turned("go", 90.0, 0.0) == REDDO2D_RANGE, "a sway over 1 is a refusal");
    s_sway = 0.0;
    s_hold = "r.spin.hips.trunk.head";
    check_that(turned("go", 90.0, 0.0) == REDDO2D_NAME_UNKNOWN, "a bone that begins no limb is a refusal");
    s_hold = EMBED_NULL;
}

// The animation `name` of `text` at the yaw `yaw`, and the pose of its start into `s_other`. 1 where it reads
static int start_turned(const char *text, const char *name, double yaw, double pitch)
{
    PlatformText out;
    platform_text_begun(&out, CHECK_BYTES, platform_owner_place(g_view_owner), PLATFORM_TIER_MOVABLE);
    const unsigned int answer = EMBED_CALL(
        reddo2d_turn.turned, Reddo2dTurnCfg, .skeleton_read = &s_skeleton, .text = text, .length = length_of(text),
        .names_read = &name, .names = 1u, .yaws_read = &yaw, .yaws = 1u, .pitch = pitch, .hold = "grip",
        .holds_read = &s_hold, .holds = (s_hold != EMBED_NULL) ? 1u : 0u, .text_out = &out, .owner = g_view_owner);
    const char *const bytes = platform_text_bytes(&out);
    EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = s_out, .src = (bytes != EMBED_NULL) ? bytes : "",
               .cap = CHECK_BYTES);
    platform_text_ended(&out);
    const int whole = (answer == REDDO2D_READ) && reads(&s_turned, s_other_cell, s_out);
    if (whole)
    {
        posed(&s_turned, &s_other, 0u, 0.0);
    }
    return whole;
}

// Two arms on the ends of a bar, which turns round the body. From the front they are as far apart as the bar is long.
// From the side, one is before the other. The bar does not move them in the plane of the animation
static void bar_checked(void)
{
    static const char s_bar[] =
        "skeleton body\nbone r\nbone r.spin y -60\nbone r.spin.hips y 10\nbone r.spin.hips.trunk rotation -90 length "
        "40\n"
        "bone r.spin.hips.trunk.bar x 40 rotation 90 length 10 bar true\nbone r.spin.hips.trunk.bar.twist bar true\n"
        "bone r.spin.hips.trunk.bar.near x 10 rotation 90 length 20\nbone r.spin.hips.trunk.bar.near.low x 20 length "
        "20\n"
        "bone r.spin.hips.trunk.bar.far x -10 rotation 90 length 20\nbone r.spin.hips.trunk.bar.far.low x 20 length "
        "20\n"
        "bone r.spin.hips.bar length 4 bar true\nbone r.spin.hips.bar.one x 4 rotation 90 length 25\n"
        "bone r.spin.hips.bar.one.low x 25 length 25\nbone r.spin.hips.bar.two x -4 rotation 90 length 25\n"
        "bone r.spin.hips.bar.two.low x 25 length 25\nbone r.aim\n"
        "ik a bones r.spin.hips.trunk.bar.near r.spin.hips.trunk.bar.near.low target r.aim mix 0\n"
        "ik b bones r.spin.hips.trunk.bar.far r.spin.hips.trunk.bar.far.low target r.aim mix 0\n"
        "ik c bones r.spin.hips.bar.one r.spin.hips.bar.one.low target r.aim mix 0\n"
        "ik d bones r.spin.hips.bar.two r.spin.hips.bar.two.low target r.aim mix 0\n"
        "animation go yaw 90\ntime 0\nr.spin.hips.trunk.bar.near.rotate(deg -90)\nr.spin.hips.trunk.rotate(deg "
        "10)\nend\n"
        "animation round yaw 90\ntime 0\nr.spin.hips.trunk.bar.twist.rotate(deg 30)\nend\n"
        "animation twists layered true yaw 90\ntime 0\nr.spin.hips.trunk.bar.twist.rotate(deg 30)\nend\n";
    // with a turn of 30 degrees, the ends are 20 cos 30 apart from the front and 20 sin 30 from the side
    static const char *const s_names[4] = {"go", "go", "round", "round"};
    static const double s_yaws[4] = {0.0, 90.0, 0.0, 90.0};
    static const float s_apart[4] = {20.0f, 0.0f, 17.32f, 10.0f};
    int keeps = reads(&s_skeleton, s_cell, s_bar);
    const unsigned int near = place_of("r.spin.hips.trunk.bar.near");
    const unsigned int far = place_of("r.spin.hips.trunk.bar.far");
    for (unsigned int yaw = 0u; keeps && (yaw < 4u); yaw += 1u)
    {
        PlatformText text;
        platform_text_begun(&text, CHECK_BYTES, platform_owner_place(g_view_owner), PLATFORM_TIER_MOVABLE);
        const unsigned int answer =
            EMBED_CALL(reddo2d_turn.turned, Reddo2dTurnCfg, .skeleton_read = &s_skeleton, .text = s_bar,
                       .length = length_of(s_bar), .names_read = &s_names[yaw], .names = 1u, .yaws_read = &s_yaws[yaw],
                       .yaws = 1u, .text_out = &text, .owner = g_view_owner);
        const char *const bytes = platform_text_bytes(&text);
        EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = s_out, .src = (bytes != EMBED_NULL) ? bytes : "",
                   .cap = CHECK_BYTES);
        platform_text_ended(&text);
        keeps = (answer == REDDO2D_READ) && reads(&s_turned, s_other_cell, s_out);
        if (keeps)
        {
            posed(&s_turned, &s_other, 0u, 0.0);
            const float apart = s_other.bones[near].world_x - s_other.bones[far].world_x;
            const float down = s_other.bones[near].world_y - s_other.bones[far].world_y;
            keeps = (arith_abs_f32(apart - s_apart[yaw]) < 0.2f) && (arith_abs_f32(down) < 0.2f);
        }
    }
    check_that(keeps, "the arms on the ends of a bar go in a circle round the body as the bar turns");
    check_that(reads(&s_skeleton, s_cell, s_bar) && start_turned(s_bar, "twists", 0.0, 0.0) &&
                   EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = s_out, .other = "bar.near.translatex(",
                              .other_len = 20u, .cap = CHECK_BYTES) &&
                   !EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = s_out, .other = "bar.near.rotate(", .other_len = 16u,
                               .cap = CHECK_BYTES),
               "a bar that turns over another motion moves the arms on it, and it does not turn them");
}

// 1 where the view has the drawing `drawing` with the length `length` and the turn `turn` on the page
static int thing_shows(const char *drawing, float turn, float length)
{
    const Reddo2dPoseValues *const own = &s_other.bones[0].local;
    const float off = own->rotation - 90.0f - turn;
    const float round = off - (360.0f * arith_round_f32(off / 360.0f));
    return EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = s_out, .other = drawing, .other_len = length_of(drawing),
                      .cap = CHECK_BYTES) &&
           (arith_abs_f32(round) < 0.2f) && (arith_abs_f32(own->scale_x - length) < 0.002f);
}

// the place of the slot `name` in the draw order of the pose of the view
static unsigned int drawn_at(const char *name)
{
    const unsigned int place =
        EMBED_CALL(reddo2d_skeleton.found, Reddo2dSkeletonCfg, .skeleton_read = &s_turned, .name = name);
    unsigned int at = 0u;
    while ((at < s_turned.count.slots) && (s_other.order[at] != REDDO2D_SKELETON_INDEX(place)))
    {
        at += 1u;
    }
    return at;
}

// An arm of an animation of the front that points at the viewer by 60 degrees. It gets short there, it points ahead
// from the side, and from the back the body hides it
static void depth_checked(void)
{
    static const char s_reach[] =
        "skeleton body\nbone r\nbone r.spin y -60\nbone r.spin.hips y 10\nbone r.spin.hips.trunk rotation -90 length "
        "40\n"
        "bone r.spin.hips.trunk.near x 40 rotation 180 length 20 side 10\nbone r.spin.hips.trunk.near.out bar true\n"
        "bone r.spin.hips.trunk.near.low x 20 length 20\nbone r.spin.hips.trunk.near.low.out bar true\n"
        "bone r.spin.hips.one rotation 90 length 25 side 4\nbone r.spin.hips.one.low x 25 length 25\n"
        "bone r.aim\nslot r.spin.hips.trunk.near.low.art attachment arm\nslot r.spin.hips.trunk.art attachment coat\n"
        "ik a bones r.spin.hips.trunk.near r.spin.hips.trunk.near.low target r.aim mix 0\n"
        "ik c bones r.spin.hips.one r.spin.hips.one.low target r.aim mix 0\n"
        "skin default\nattachment r.spin.hips.trunk.near.low.art.arm region\nattachment "
        "r.spin.hips.trunk.near.low.art.arm_front region\nattachment r.spin.hips.trunk.near.low.art.arm_back region\n"
        "attachment r.spin.hips.trunk.art.coat region\nend\n"
        "animation reach layered true\ntime 0\nr.spin.hips.trunk.near.out.rotate(deg 60)\n"
        "r.spin.hips.trunk.near.low.out.rotate(deg 60)\nend\n";
    check_that(reads(&s_skeleton, s_cell, s_reach), "the body with an arm that goes ahead reads");
    const unsigned int arm = place_of("r.spin.hips.trunk.near");
    const unsigned int low = place_of("r.spin.hips.trunk.near.low");
    const int front = start_turned(s_reach, "reach", 0.0, 0.0);
    const float down = s_other.bones[low].world_y - s_other.bones[arm].world_y;
    check_that(front && (arith_abs_f32(down - 10.0f) < 0.1f) &&
                   (drawn_at("r.spin.hips.trunk.near.low.art") > drawn_at("r.spin.hips.trunk.art")),
               "an arm that comes to the viewer gets short, and it goes over the chest");
    const int side = start_turned(s_reach, "reach", 90.0, 0.0);
    const float ahead = s_other.bones[low].world_x - s_other.bones[arm].world_x;
    check_that(side && (arith_abs_f32(ahead - 17.32f) < 0.1f), "the same arm points ahead from the side");
    check_that(start_turned(s_reach, "reach", 180.0, 0.0) &&
                   (drawn_at("r.spin.hips.trunk.near.low.art") < drawn_at("r.spin.hips.trunk.art")),
               "the back hides an arm that is before the chest");
    // in `go` the near arm points ahead, and the animation is one of the whole body
    check_that(reads(&s_skeleton, s_cell, s_text) && start_turned(s_text, "go", 180.0, 0.0) &&
                   (drawn_at("r.spin.hips.trunk.near.art") < drawn_at("r.spin.hips.trunk.art")) &&
                   start_turned(s_text, "go", 0.0, 0.0) &&
                   (drawn_at("r.spin.hips.trunk.near.art") > drawn_at("r.spin.hips.trunk.art")),
               "a motion from the side gives the draw order of its arms for the front and for the back");
}

// An arm that holds a pose which a sheet has from the front and from the side. The forearm goes to the right in both of
// them, and it thus goes to the right and ahead in the room. Between those views it shows its whole length from one
// side, and it points at the viewer from the other one
static void firm_checked(void)
{
    static const char s_firm[] =
        "skeleton body\nbone r\nbone r.spin y -60\nbone r.spin.hips y 10\nbone r.spin.hips.trunk rotation -90 length "
        "40\n"
        "bone r.spin.hips.trunk.near x 40 rotation 180 length 20 side 10\n"
        "bone r.spin.hips.trunk.near.low x 20 length 20\nbone r.spin.hips.trunk.near.low.hand x 20 length 8\n"
        "bone r.spin.hips.one rotation 90 length 25 side 4\nbone r.spin.hips.one.low x 25 length 25\nbone r.aim\n"
        "ik a bones r.spin.hips.trunk.near r.spin.hips.trunk.near.low target r.aim mix 0\n"
        "ik c bones r.spin.hips.one r.spin.hips.one.low target r.aim mix 0\n"
        "animation grip_front\ntime 0\nr.spin.hips.trunk.near.rotate(deg 0)\n"
        "r.spin.hips.trunk.near.low.rotate(deg -90)\nend\n"
        "animation grip_side yaw 90\ntime 0\nr.spin.hips.trunk.near.rotate(deg 0)\n"
        "r.spin.hips.trunk.near.low.rotate(deg -90)\nend\n"
        // the view from the back does not draw the arm, and it does not count
        "animation grip_back yaw 180\ntime 0\nr.spin.hips.one.rotate(deg 0)\nend\n"
        "animation go yaw 90\ntime 0\nr.spin.hips.trunk.near.rotate(deg -40)\nend\n";
    static const double s_yaws[4] = {0.0, 45.0, 90.0, 315.0};
    static const float s_across[4] = {14.14f, 20.0f, 14.14f, 0.0f};
    int holds = reads(&s_skeleton, s_cell, s_firm);
    const unsigned int low = place_of("r.spin.hips.trunk.near.low");
    const unsigned int hand = place_of("r.spin.hips.trunk.near.low.hand");
    s_hold = "r.spin.hips.trunk.near";
    for (unsigned int view = 0u; holds && (view < 4u); view += 1u)
    {
        holds = start_turned(s_firm, "go", s_yaws[view], 0.0);
        const float across = s_other.bones[hand].world_x - s_other.bones[low].world_x;
        const float down = s_other.bones[hand].world_y - s_other.bones[low].world_y;
        holds = holds && (arith_abs_f32(across - s_across[view]) < 1.1f) && (arith_abs_f32(down) < 1.1f);
    }
    s_hold = EMBED_NULL;
    check_that(holds, "the views of a pose that an arm holds are one pose in the room");
}

// The head of a body with a drawing for each side, which looks over the right shoulder. From the front its side shows,
// and the face is to the left of the page. From that side the face is to the viewer
static void neck_checked(void)
{
    static const char s_neck[] =
        "skeleton body\nbone r\nbone r.spin y -60\nbone r.spin.hips y 10\nbone r.spin.hips.trunk rotation -90 length "
        "40\n"
        "bone r.spin.hips.trunk.head x 40 length 15\nbone r.spin.hips.trunk.head.turn bar true\n"
        "bone r.spin.hips.trunk.head.face x 15 front 8\n"
        "bone r.spin.hips.trunk.near x 40 rotation 180 length 20 side 10\n"
        "bone r.spin.hips.trunk.near.low x 20 length 20\n"
        "bone r.spin.hips.one rotation 90 length 25 side 4\nbone r.spin.hips.one.low x 25 length 25\nbone r.aim\n"
        "slot r.spin.hips.trunk.head.art attachment art_front\nslot r.spin.hips.trunk.art attachment coat_front\n"
        "ik a bones r.spin.hips.trunk.near r.spin.hips.trunk.near.low target r.aim mix 0\n"
        "ik c bones r.spin.hips.one r.spin.hips.one.low target r.aim mix 0\n"
        "skin default\nattachment r.spin.hips.trunk.head.art.art_front region\n"
        "attachment r.spin.hips.trunk.head.art.art_side region\nattachment r.spin.hips.trunk.head.art.art_back region\n"
        "attachment r.spin.hips.trunk.art.coat_front region\nattachment r.spin.hips.trunk.art.coat_side region\nend\n"
        "animation look\ntime 0\nr.spin.hips.trunk.head.turn.rotate(deg 90)\nend\n";
    check_that(reads(&s_skeleton, s_cell, s_neck), "the body with a neck reads");
    const unsigned int face = place_of("r.spin.hips.trunk.head.face");
    const int front = start_turned(s_neck, "look", 0.0, 0.0);
    check_that(front &&
                   EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = s_out, .other = "attachment(art_side)",
                              .other_len = 20u, .cap = CHECK_BYTES) &&
                   EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = s_out, .other = "attachment(coat_front)",
                              .other_len = 22u, .cap = CHECK_BYTES) &&
                   (arith_abs_f32(s_other.bones[face].world_x + 8.0f) < 0.1f),
               "a head that looks to the right shows its side, and the body its front");
    const int side = start_turned(s_neck, "look", 90.0, 0.0);
    check_that(side &&
                   EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = s_out, .other = "attachment(art_front)",
                              .other_len = 21u, .cap = CHECK_BYTES) &&
                   (arith_abs_f32(s_other.bones[face].world_x) < 0.1f),
               "from that side, the face is to the viewer");
}

// A hand of an arm that points ahead, which goes from a little under level to a little over it. From the front it
// points at the viewer, and it does not jump from down to up
static void hand_checked(void)
{
    static const char s_hand[] =
        "skeleton body\nbone r\nbone r.spin y -60\nbone r.spin.hips y 10\nbone r.spin.hips.trunk rotation -90 length "
        "40\n"
        "bone r.spin.hips.trunk.near x 40 rotation 180 length 20 side 10\n"
        "bone r.spin.hips.trunk.near.low x 20 length 20\nbone r.spin.hips.trunk.near.low.hand x 20 length 8\n"
        "bone r.spin.hips.one rotation 90 length 25 side 4\nbone r.spin.hips.one.low x 25 length 25\nbone r.aim\n"
        "ik a bones r.spin.hips.trunk.near r.spin.hips.trunk.near.low target r.aim mix 0\n"
        "ik c bones r.spin.hips.one r.spin.hips.one.low target r.aim mix 0\n"
        "animation rise yaw 90\ntime 0\nr.spin.hips.trunk.near.rotate(deg -75)\ntime 1\n"
        "r.spin.hips.trunk.near.rotate(deg -105)\nend\n";
    int keeps = reads(&s_skeleton, s_cell, s_hand);
    const unsigned int hand = place_of("r.spin.hips.trunk.near.low.hand");
    for (unsigned int view = 0u; view < 2u; view += 1u)
    {
        // from over his back the hand goes up on the page, and from over his face it goes down
        const float side = (view == 0u) ? 1.0f : -1.0f;
        keeps = keeps && start_turned(s_hand, "rise", 180.0 * (double)view, 20.0);
        for (unsigned int step = 0u; keeps && (step <= 10u); step += 1u)
        {
            posed(&s_turned, &s_other, 0u, (double)step * 0.1);
            const Reddo2dPoseBone *const own = &s_other.bones[hand];
            keeps = (own->c * side) > (0.9f * arith_hypot_f32(own->a, own->c));
        }
    }
    check_that(keeps, "a hand that points at the viewer keeps its side");
}

// A sword that points up and at the viewer by 60 degrees, one that lies to the right, and one that rolls a quarter
static void thing_checked(void)
{
    static const char s_thing[] =
        "skeleton sword\nbone hand rotation 90\nbone hand.out bar true\nbone hand.out.roll bar true\n"
        "slot hand.blade attachment face\nskin default\nattachment hand.blade.face region\n"
        "attachment hand.blade.angle region\nattachment hand.blade.edge region\nattachment hand.blade.top region\n"
        "attachment hand.blade.bottom region\nend\n"
        "animation out\ntime 0\nhand.out.rotate(deg 60)\nend\n"
        "animation flat\ntime 0\nhand.rotate(deg 90)\nend\n"
        "animation roll\ntime 0\nhand.out.roll.rotate(deg 90)\nend\n";
    check_that(reads(&s_skeleton, s_cell, s_thing), "the sword of the check reads");
    check_that(start_turned(s_thing, "out", 0.0, 0.0) && thing_shows("attachment(face)", 0.0f, 0.5f),
               "a sword that comes to the viewer gets short");
    check_that(start_turned(s_thing, "out", 90.0, 0.0) && thing_shows("attachment(edge)", 60.0f, 1.0f),
               "the same sword from the side points ahead at its whole length, and its edge shows");
    check_that(start_turned(s_thing, "flat", 270.0, 0.0) && thing_shows("attachment(top)", 90.0f, 1.0f) &&
                   start_turned(s_thing, "flat", 90.0, 0.0) && thing_shows("attachment(bottom)", 90.0f, 1.0f),
               "a sword along the view shows its point, or its handle from the other side");
    check_that(start_turned(s_thing, "roll", 0.0, 0.0) && thing_shows("attachment(edge)", 0.0f, 1.0f) &&
                   start_turned(s_thing, "roll", 90.0, 0.0) && thing_shows("attachment(face)", 0.0f, 1.0f),
               "a sword that rolls a quarter shows its edge, and its face to the side");
}

// The hips are the same bone from each side, and an animation from the side goes over one from the front
static void hips_checked(void)
{
    static const double s_yaws[4] = {0.0, 90.0, 180.0, 270.0};
    int same = reads(&s_skeleton, s_cell, s_text);
    const unsigned int hips = place_of("r.spin.hips");
    for (unsigned int yaw = 0u; same && (yaw < 4u); yaw += 1u)
    {
        same = (hips != REDDO2D_NONE) && start_turned(s_text, "go", s_yaws[yaw], 20.0) &&
               (arith_abs_f32(s_other.bones[hips].a - 1.0f) < 0.01f) &&
               (arith_abs_f32(s_other.bones[hips].d - 1.0f) < 0.01f);
    }
    check_that(same, "the hips of a body that stands are the same bone from each side");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_that(reads(&s_skeleton, s_cell, s_text), "the skeleton of the check reads");
    sides_checked();
    view_checked();
    layers_checked();
    check_that((turned("swim", 0.0, 0.0) == REDDO2D_NAME_UNKNOWN) && (turned("go", 0.0, 91.0) == REDDO2D_RANGE),
               "a name with no animation and a pitch out of its range refuse");
    held_checked();
    bar_checked();
    hips_checked();
    thing_checked();
    depth_checked();
    hand_checked();
    neck_checked();
    firm_checked();
    return check_ended();
}

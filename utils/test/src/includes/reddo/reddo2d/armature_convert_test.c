// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// armature_convert_test.c: the check of an armature of DragonBones as a skeleton. The text of the armature becomes the
// JSON of Spine, and that becomes the text of a skeleton. The pose of the skeleton gives the places of the check.
//
// `harness.py reddo2d armature` gives a list of skeletons in the folder `armature`, one path on each line. The check
// writes the pose of each beside it, and the harness compares it with a pose of its own from the file of DragonBones
#include "../../../../../../includes/reddo/reddo2d/armature_convert.h"
#include "../../../../../../includes/reddo/reddo2d/pose.h"
#include "../../../../../../includes/reddo/reddo2d/skeleton.h"
#include "../../../../../../includes/reddo/reddo2d/spine.h"
#include "../../../check/check.h"
#include "base/arith/arith.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "platform/platform.h"

// the bytes of a text of the check at most, and the parts of an animation that a pose of the list is at
#define CHECK_TEXT 65536u
#define CHECK_PARTS 10u
// the numbers of the vertices of one slot at most
#define CHECK_PLACES 65536u
static char s_json[CHECK_TEXT];
static char s_notes[CHECK_TEXT];
static float s_places[CHECK_PLACES];
static Reddo2dPose s_pose;

static const char s_atlas[] = "format dragonbones variant 8\n"
                              "atlas width 64 height 64 name hero imagePath hero_tex.png :\n"
                              "  region name arm x 1 y 2 width 20 height 10\n"
                              "  region name cut x 30 y 2 width 8 height 6 frameX -1 frameY -2 frameWidth 12 "
                              "frameHeight 16\n"
                              "end\n";

static const char s_armature[] =
    "format dragonbones variant 8\n"
    "skeleton frameRate 10 name file version \"5.5\" :\n"
    "  armature name hero :\n"
    "    bone name tip parent arm transform.x 10\n"
    "    bone name root transform.y 5\n"
    "    bone name arm parent root transform.x 4 transform.y -3 transform.skX 90 transform.skY 90\n"
    "    slot name arm parent arm color.rM 50\n"
    "    slot name skewed parent root displayIndex 1 blendMode add\n"
    "    slot name child parent root blendMode darken\n"
    "    slot name skin parent root\n"
    "    skin name \"\" :\n"
    "      placeholder name arm :\n"
    "        display name arm transform.x 2 pivot.x 0 pivot.y 0.5\n"
    "      end\n"
    "      placeholder name skewed :\n"
    "        display name cut\n"
    "        display name cut transform.skX 30\n"
    "      end\n"
    "      placeholder name child :\n"
    "        display type armature name other\n"
    "      end\n"
    "      placeholder name skin :\n"
    "        display type mesh name arm vertices [0,0,10,0,0,10] uvs [0,0,1,0,0,1] triangles [0,1,2] "
    "weights [1,1,1,1,2,1,2,1,0.5,2,0.5] slotPose [1,0,0,1,0,0] bonePose [1,1,0,0,1,0,5,2,0,1,-1,0,4,2]\n"
    "      end\n"
    "    end\n"
    "    animation duration 10 playTimes 0 name wave :\n"
    "      frame duration 4\n"
    "      frame duration 6 :\n"
    "        event name step bone root\n"
    "      end\n"
    "      bonetimeline name arm :\n"
    "        rotate duration 5 tweenEasing 0 rotate 170\n"
    "        rotate duration 5 tweenEasing 0 rotate -170\n"
    "        translate duration 5 tweenEasing -1\n"
    "        translate duration 5 x 10 y 20\n"
    "      end\n"
    "      slottimeline name skewed :\n"
    "        attachment duration 5 value -1\n"
    "        attachment duration 5\n"
    "      end\n"
    "      deform name arm slot skin :\n"
    "        vertices duration 5 tweenEasing 0\n"
    "        vertices duration 5 offset 2 vertices [4,6]\n"
    "      end\n"
    "    end\n"
    "  end\n"
    "end\n";

static unsigned int length_of(const char *text)
{
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = CHECK_TEXT);
}

static int holds(const char *text, const char *part)
{
    return EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = text, .cap = length_of(text), .other = part,
                      .other_len = length_of(part), .other_cap = length_of(part)) != 0;
}

// the bytes of `text` into `out` of CHECK_TEXT bytes with a 0 after them, and then the end of `text`
static void text_kept(PlatformText *text, char *out)
{
    const unsigned long long size = platform_text_size(text);
    const unsigned long long kept = (size < CHECK_TEXT) ? size : 0ULL;
    out[platform_text_read(text, 0ULL, out, kept) ? kept : 0ULL] = '\0';
    platform_text_ended(text);
}

// The skeleton of the `length` bytes at `text` into `skeleton`: its cell, which the caller gives back, or EMBED_NULL
static void *skeleton_read(const char *text, unsigned int length, Reddo2dSkeleton *skeleton)
{
    Reddo2dSkeletonCounts counts;
    unsigned int line = 0u;
    if (EMBED_CALL(reddo2d_skeleton.counted, Reddo2dSkeletonCfg, .text = text, .length = length,
                   .counts_out = &counts) != REDDO2D_READ)
    {
        return EMBED_NULL;
    }
    void *const cell = g_platform_guard->temporary_buf_alloc(
        EMBED_CALL(reddo2d_skeleton.bytes, Reddo2dSkeletonCfg, .counts = &counts), g_view_owner);
    if (cell == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    EMBED_CALL(reddo2d_skeleton.laid, Reddo2dSkeletonCfg, .counts = &counts, .cell = cell, .skeleton = skeleton);
    if (EMBED_CALL(reddo2d_skeleton.read, Reddo2dSkeletonCfg, .text = text, .length = length, .skeleton = skeleton,
                   .owner = g_view_owner, .line_out = &line) != REDDO2D_READ)
    {
        g_platform_guard->buf_release(cell, g_view_owner);
        return EMBED_NULL;
    }
    return cell;
}

// the pose of `skeleton` at the time `time` of its animation `animation`
static void posed(const Reddo2dSkeleton *skeleton, unsigned int animation, double time)
{
    EMBED_CALL(reddo2d_pose.setup, Reddo2dPoseCfg, .skeleton_read = skeleton, .pose = &s_pose, .skin = REDDO2D_NONE);
    EMBED_CALL(reddo2d_pose.animated, Reddo2dPoseCfg, .pose = &s_pose, .animation = animation, .time = time);
    EMBED_CALL(reddo2d_pose.world, Reddo2dPoseCfg, .pose = &s_pose);
}

// The places of the attachment of the slot `slot` of the pose into s_places: the count of its vertices. A region has
// its corners, from the top left one with the clock
static unsigned int places_of(const Reddo2dSkeleton *skeleton, unsigned int slot)
{
    static const float s_corners[][2] = {{-0.5f, -0.5f}, {0.5f, -0.5f}, {0.5f, 0.5f}, {-0.5f, 0.5f}};
    const Reddo2dAttachment *const shown = &skeleton->attachments[s_pose.slots[slot].attachment];
    const Reddo2dPoseBone *const bone = &s_pose.bones[skeleton->slots[slot].bone];
    const double *const value = shown->value;
    if (shown->type != REDDO2D_ATTACHMENT_REGION)
    {
        return EMBED_CALL(reddo2d_pose.vertices, Reddo2dPoseCfg, .pose_read = &s_pose, .slot = slot,
                          .positions_out = s_places, .room = CHECK_PLACES);
    }
    const double turn = value[REDDO2D_ATTACHMENT_ROTATION] * (ARITH_PI / 180.0);
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        const double across = s_corners[at][0] * value[REDDO2D_ATTACHMENT_WIDTH] * value[REDDO2D_ATTACHMENT_SCALE_X];
        const double down = s_corners[at][1] * value[REDDO2D_ATTACHMENT_HEIGHT] * value[REDDO2D_ATTACHMENT_SCALE_Y];
        const double x = value[REDDO2D_ATTACHMENT_X] + (arith_cos(turn) * across) - (arith_sin(turn) * down);
        const double y = value[REDDO2D_ATTACHMENT_Y] + (arith_sin(turn) * across) + (arith_cos(turn) * down);
        // the places of a check are far inside the range of a float
        s_places[2u * at] = (float)(bone->world_x + (bone->a * x) + (bone->b * y));
        s_places[(2u * at) + 1u] = (float)(bone->world_y + (bone->c * x) + (bone->d * y));
    }
    return 4u;
}

// whether the vertex `vertex` of the last slot is within a hundredth of the place `x`, `y`
static int place_is(unsigned int vertex, float x, float y)
{
    return (arith_abs_f32(s_places[2u * vertex] - x) < 0.01f) &&
           (arith_abs_f32(s_places[(2u * vertex) + 1u] - y) < 0.01f);
}

// the pose of the skeleton of the check, from its setup and from its animation
static void poses_checked(const Reddo2dSkeleton *skeleton)
{
    check_that((skeleton->count.bones == 3u) && (skeleton->count.slots == 4u) && (skeleton->count.animations == 1u),
               "a bone goes in after its parent, and each slot goes in");
    EMBED_CALL(reddo2d_pose.setup, Reddo2dPoseCfg, .skeleton_read = skeleton, .pose = &s_pose, .skin = REDDO2D_NONE);
    EMBED_CALL(reddo2d_pose.world, Reddo2dPoseCfg, .pose = &s_pose);
    // the arm is at 4, 2 with a turn of 90 degrees, and its image goes from 2 to 22 along it
    (void)places_of(skeleton, 0u);
    check_that(place_is(0u, 9.0f, 4.0f) && place_is(1u, 9.0f, 24.0f) && place_is(2u, -1.0f, 24.0f),
               "an image has its place from its pivot");
    // the second display has a frame of 12 by 16, and its y axis leans by 30 degrees
    (void)places_of(skeleton, 1u);
    check_that(place_is(0u, -6.0f + 4.0f, 5.0f - 6.9282f) && place_is(2u, 6.0f - 4.0f, 5.0f + 6.9282f),
               "an image with a skew is a mesh of its corners");
    check_that((places_of(skeleton, 3u) == 3u) && place_is(0u, 0.0f, 0.0f) && place_is(1u, 10.0f, 0.0f) &&
                   place_is(2u, 0.0f, 10.0f),
               "a mesh with weights has its places of the setup pose");
    posed(skeleton, 0u, 0.25);
    // the ease in is a square, and thus the way is 0.25 at the half
    check_that((arith_abs_f32(s_pose.bones[1].world_x - 6.5f) < 0.01f) &&
                   (arith_abs_f32(s_pose.bones[1].world_y - 7.0f) < 0.01f),
               "an ease of a frame has the way of the runtime");
    check_that(arith_abs_f32(s_pose.bones[1].a) < 0.001f, "a turn from 170 to -170 degrees goes the short way");
    check_that(s_pose.slots[1].attachment == REDDO2D_NONE, "a display of -1 shows nothing");
    posed(skeleton, 0u, 0.75);
    check_that((s_pose.slots[1].attachment != REDDO2D_NONE) && (arith_abs_f32(s_pose.bones[1].world_x - 14.0f) < 0.01f),
               "a frame with no tween holds, and a frame shows the first display");
    check_that((skeleton->animations[0].duration > 0.9999) && (skeleton->animations[0].duration < 1.0001),
               "an animation has the length of its frames");
}

// the armature of the check as a skeleton
static void armature_checked(void)
{
    char name[REDDO2D_CHAIN_BYTES];
    unsigned int count = 0u;
    unsigned int line = 0u;
    PlatformText json;
    PlatformText notes;
    PlatformText text;
    platform_text_begun(&json, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    platform_text_begun(&notes, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer = EMBED_CALL(
        reddo2d_armature_convert.skeleton, Reddo2dArmatureConvertCfg, .text = s_armature,
        .length = length_of(s_armature), .atlas = s_atlas, .atlas_length = length_of(s_atlas), .text_out = &json,
        .notes_out = &notes, .name_out = name, .count_out = &count, .owner = g_view_owner, .line_out = &line);
    text_kept(&notes, s_notes);
    text_kept(&json, s_json);
    check_that((answer == REDDO2D_READ) && (count == 1u) && holds(name, "hero"), "an armature goes to Spine");
    check_that(holds(s_notes, "other: an armature inside") && holds(s_notes, "child: this blend mode"),
               "a thing with no match has a note");
    check_that(holds(s_json, "\"events\":[{\"time\":0.4,\"name\":\"step\",\"string\":\"root\"}]"),
               "an event has its time and its bone");
    platform_text_begun(&text, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int read =
        EMBED_CALL(reddo2d_spine.imported, Reddo2dSpineCfg, .text = s_json, .length = length_of(s_json), .name = "hero",
                   .text_out = &text, .owner = g_view_owner, .line_out = &line);
    static char s_text[CHECK_TEXT];
    text_kept(&text, s_text);
    Reddo2dSkeleton skeleton;
    void *const cell = (read == REDDO2D_READ) ? skeleton_read(s_text, length_of(s_text), &skeleton) : EMBED_NULL;
    check_that(cell != EMBED_NULL, "and its JSON reads as a skeleton");
    if (cell != EMBED_NULL)
    {
        poses_checked(&skeleton);
        g_platform_guard->buf_release(cell, g_view_owner);
    }
    const unsigned int none =
        EMBED_CALL(reddo2d_armature_convert.skeleton, Reddo2dArmatureConvertCfg, .text = s_armature,
                   .length = length_of(s_armature), .armature = 1u, .text_out = &json, .name_out = name,
                   .count_out = &count, .owner = g_view_owner, .line_out = &line);
    check_that(none == REDDO2D_NAME_UNKNOWN, "an armature that is not there is a refusal");
}

// The armature of a parent with two sizes of scale, a bone that takes no scale from it, and an IK of two such bones.
// The frames of the first one have an ease, and its parent turns
static const char s_bent[] = "format dragonbones variant 8\n"
                             "skeleton frameRate 10 name file version \"5.5\" :\n"
                             "  armature name bent :\n"
                             "    bone name root\n"
                             "    bone name wide parent root transform.scX 2\n"
                             "    bone name lean parent wide inheritScale false transform.x 5 transform.skX 45 "
                             "transform.skY 45\n"
                             "    bone name upper parent wide inheritScale false length 10\n"
                             "    bone name lower parent upper inheritScale false length 10 transform.x 10\n"
                             "    bone name goal parent root transform.x 10 transform.y 10\n"
                             "    slot name lean parent lean\n"
                             "    ik name reach bone lower target goal chain 1 bendPositive true\n"
                             "    animation duration 10 playTimes 1 name turn :\n"
                             "      bonetimeline name wide :\n"
                             "        rotate duration 10 tweenEasing 0\n"
                             "        rotate duration 0 rotate 90\n"
                             "      end\n"
                             "    end\n"
                             "  end\n"
                             "end\n";

// whether the bone `name` of the pose is at `x`, `y` with its x axis to `across`, `down`
static int bone_is(const Reddo2dSkeleton *skeleton, const char *name, float x, float y, float across, float down)
{
    const Reddo2dPoseBone *const bone = &s_pose.bones[REDDO2D_SKELETON_INDEX(
        EMBED_CALL(reddo2d_skeleton.found, Reddo2dSkeletonCfg, .skeleton_read = skeleton, .name = name))];
    const float length = arith_root_f32((bone->a * bone->a) + (bone->c * bone->c));
    return (arith_abs_f32(bone->world_x - x) < 0.01f) && (arith_abs_f32(bone->world_y - y) < 0.01f) &&
           (arith_abs_f32((bone->a / length) - across) < 0.001f) && (arith_abs_f32((bone->c / length) - down) < 0.001f);
}

static void bent_checked(void)
{
    char name[REDDO2D_CHAIN_BYTES];
    static char s_text[CHECK_TEXT];
    unsigned int count = 0u;
    unsigned int line = 0u;
    PlatformText json;
    PlatformText text;
    platform_text_begun(&json, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    (void)EMBED_CALL(reddo2d_armature_convert.skeleton, Reddo2dArmatureConvertCfg, .text = s_bent,
                     .length = length_of(s_bent), .text_out = &json, .name_out = name, .count_out = &count,
                     .owner = g_view_owner, .line_out = &line);
    text_kept(&json, s_json);
    platform_text_begun(&text, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int read =
        EMBED_CALL(reddo2d_spine.imported, Reddo2dSpineCfg, .text = s_json, .length = length_of(s_json), .name = "bent",
                   .text_out = &text, .owner = g_view_owner, .line_out = &line);
    text_kept(&text, s_text);
    Reddo2dSkeleton skeleton;
    void *const cell = (read == REDDO2D_READ) ? skeleton_read(s_text, length_of(s_text), &skeleton) : EMBED_NULL;
    check_that(cell != EMBED_NULL, "bones that take no scale from their parent read as a skeleton");
    if (cell == EMBED_NULL)
    {
        return;
    }
    const float half = 0.70711f;
    posed(&skeleton, 0u, 0.0);
    check_that(bone_is(&skeleton, "root.wide.lean", 10.0f, 0.0f, half, half),
               "a parent with two sizes of scale does not lean the turn of such a bone");
    check_that(bone_is(&skeleton, "root.wide.upper-ik-parent.upper", 0.0f, 0.0f, 1.0f, 0.0f) &&
                   bone_is(&skeleton, "root.wide.upper-ik-parent.upper.lower", 10.0f, 0.0f, 0.0f, 1.0f),
               "an IK of two such bones reaches its goal with the bend of the runtime");
    posed(&skeleton, 0u, 0.5);
    check_that(bone_is(&skeleton, "root.wide.lean", 10.0f * half, 10.0f * half, 0.0f, 1.0f),
               "the bone turns with its parent alone");
    check_that(bone_is(&skeleton, "root.wide.upper-ik-parent.upper.lower", 10.0f, 0.0f, 0.0f, 1.0f),
               "and the IK holds while the parent turns");
    g_platform_guard->buf_release(cell, g_view_owner);
}

static void atlas_checked(void)
{
    unsigned int line = 0u;
    PlatformText text;
    platform_text_begun(&text, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_armature_convert.atlas, Reddo2dArmatureConvertCfg, .atlas = s_atlas,
                   .atlas_length = length_of(s_atlas), .text_out = &text, .owner = g_view_owner, .line_out = &line);
    text_kept(&text, s_json);
    check_that((answer == REDDO2D_READ) && holds(s_json, "hero_tex.png\nsize: 64, 64\n") &&
                   holds(s_json, "cut\n  rotate: false\n  xy: 30, 2\n  size: 8, 6\n  orig: 12, 16\n  offset: 1, 8\n"),
               "an atlas has the frame of its images from the bottom");
}

// the pose of each animation of the skeleton at `path` at each part of it, onto `out`
static void skeleton_dumped(const Reddo2dSkeleton *skeleton, VerbaLinea *out)
{
    for (unsigned int animation = 0u; animation < skeleton->count.animations; animation += 1u)
    {
        const double duration = skeleton->animations[animation].duration;
        mmgr_line_put(out, "animation ");
        mmgr_line_general(out, duration, 9u, 0u, EMBED_FALSE);
        mmgr_line_ch(out, ' ');
        mmgr_line_put(out, skeleton->animations[animation].name);
        mmgr_line_ch(out, '\n');
        for (unsigned int part = 0u; part < CHECK_PARTS; part += 1u)
        {
            posed(skeleton, animation, (duration * ((double)part + 0.3)) / (double)CHECK_PARTS);
            for (unsigned int slot = 0u; slot < skeleton->count.slots; slot += 1u)
            {
                const int shown = s_pose.slots[slot].attachment != REDDO2D_NONE;
                const unsigned int count = shown ? places_of(skeleton, slot) : 0u;
                mmgr_line_decimal(out, slot, 1u);
                for (unsigned int each = 0u; shown && (each < 4u); each += 1u)
                {
                    mmgr_line_ch(out, ' ');
                    mmgr_line_general(out, s_pose.slots[slot].color[each], 4u, 0u, EMBED_FALSE);
                }
                for (unsigned int each = 0u; each < (2u * count); each += 1u)
                {
                    mmgr_line_ch(out, ' ');
                    mmgr_line_general(out, s_places[each], 7u, 0u, EMBED_FALSE);
                }
                mmgr_line_ch(out, '\n');
            }
        }
    }
}

// The file at `path` whole into a cell with a 0 after it, which the caller gives back, or EMBED_NULL
static char *file_read(const char *path, unsigned long long *size)
{
    char *const cell = platform_file_size(path, size)
                           ? (char *)g_platform_guard->temporary_buf_alloc((embed_word)*size + 1u, g_view_owner)
                           : EMBED_NULL;
    if (cell != EMBED_NULL)
    {
        const int read = platform_file_read(path, cell, *size, size);
        cell[read ? *size : 0ULL] = '\0';
    }
    return cell;
}

// the pose of each skeleton of the list of the harness, into the file with `.pose` after its path
static void list_dumped(void)
{
    unsigned long long size = 0ULL;
    char *const list = file_read("armature/list.txt", &size);
    unsigned int at = 0u;
    unsigned int read = 0u;
    unsigned int count = 0u;
    while ((list != EMBED_NULL) && (at < size))
    {
        char path[PATH_MAX_LEN];
        char out[PATH_MAX_LEN];
        // a path of the list is far below PATH_MAX_LEN
        const unsigned int length = (unsigned int)EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = list + at,
                                                             .cap = size - at, .other = "\r\n");
        VerbaLinea line = mmgr_line_over(path, EMBED_SIZEOF(path));
        (void)mmgr_line_put_n(&line, list + at, length);
        (void)mmgr_line_finish(&line);
        line = mmgr_line_over(out, EMBED_SIZEOF(out));
        mmgr_line_put(&line, path);
        mmgr_line_put(&line, ".pose");
        (void)mmgr_line_finish(&line);
        unsigned long long bytes = 0ULL;
        char *const text = file_read(path, &bytes);
        Reddo2dSkeleton skeleton;
        void *const cell = (text != EMBED_NULL) ? skeleton_read(text, (unsigned int)bytes, &skeleton) : EMBED_NULL;
        if (cell != EMBED_NULL)
        {
            PlatformText pose;
            platform_text_begun(&pose, REDDO2D_FILE_BYTES, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
            skeleton_dumped(&skeleton, &pose.line);
            const char *const made = platform_text_bytes(&pose);
            read += ((made != EMBED_NULL) && platform_file_written(out, made, platform_text_size(&pose))) ? 1u : 0u;
            platform_text_ended(&pose);
            g_platform_guard->buf_release(cell, g_view_owner);
        }
        if (text != EMBED_NULL)
        {
            g_platform_guard->buf_release(text, g_view_owner);
        }
        count += 1u;
        at += length;
        at +=
            (unsigned int)EMBED_CALL(cellul.span, CatenaFinitaCfg, .src = list + at, .cap = size - at, .other = "\r\n");
    }
    if (list != EMBED_NULL)
    {
        check_that(read == count, "each skeleton of the list has its pose");
        g_platform_guard->buf_release(list, g_view_owner);
    }
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    armature_checked();
    bent_checked();
    atlas_checked();
    list_dumped();
    return check_ended();
}

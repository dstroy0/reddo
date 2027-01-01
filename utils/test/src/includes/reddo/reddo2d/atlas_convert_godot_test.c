// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// atlas_convert_godot_test.c: the check of the sprites of Godot with a grid of frames in the atlas for a game. First
// come the frames of a sprite, and then the animations that give them, in Godot 4 and in Godot 3. Last are two sprites
// of one name, and a track that the atlas cannot hold
#include "../../../../../../includes/reddo/reddo2d/atlas_convert.h"
#include "../../../../../../includes/reddo/reddo2d/godot_text.h"
#include "../../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "platform/platform.h"

#define CHECK_TEXT 16384u
static char s_text[CHECK_TEXT];
static char s_made[CHECK_TEXT];
static char s_notes[CHECK_TEXT];
static unsigned int s_line;

static unsigned int length_of(const char *text)
{
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = CHECK_TEXT);
}

static int has(const char *text, const char *part)
{
    return EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = text, .cap = length_of(text), .other = part,
                      .other_len = length_of(part), .other_cap = length_of(part)) != 0;
}

// the text `text` copied into `out` of CHECK_TEXT bytes, terminated, and then ended. A longer one gives an empty text
static void text_kept(PlatformText *text, char *out)
{
    const unsigned long long size = platform_text_size(text);
    const unsigned long long kept = (size < CHECK_TEXT) ? size : 0ULL;
    const int whole = platform_text_read(text, 0ULL, out, kept);
    out[whole ? kept : 0ULL] = '\0';
    platform_text_ended(text);
}

// each image of the check has 64 by 32 pixels. It is `sized` of atlas_convert.h
static int image_sized(void *context, const char *path, unsigned int *up, unsigned int *width, unsigned int *height)
{
    (void)context;
    (void)path;
    *up = 0u;
    *width = 64u;
    *height = 32u;
    return 1;
}

// the scene `scene` as an atlas into s_made: the answer
static unsigned int converted(const char *scene)
{
    PlatformText text;
    PlatformText made;
    PlatformText notes;
    unsigned int root = 0u;
    platform_text_begun(&text, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int read =
        EMBED_CALL(reddo2d_godot_text.imported, Reddo2dGodotTextCfg, .text = scene, .length = length_of(scene),
                   .text_out = &text, .owner = g_view_owner, .root_out = &root, .line_out = &s_line);
    text_kept(&text, s_text);
    platform_text_begun(&made, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    platform_text_begun(&notes, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const Reddo2dAtlasConvertCfg cfg = {.text = s_text,
                                        .length = length_of(s_text),
                                        .image = "a.png",
                                        .sized = image_sized,
                                        .text_out = &made,
                                        .notes_out = &notes,
                                        .owner = g_view_owner,
                                        .line_out = &s_line};
    const unsigned int answer = (read == REDDO2D_READ) ? reddo2d_atlas_godot_converted(&cfg) : REDDO2D_UNREAD;
    text_kept(&notes, s_notes);
    text_kept(&made, s_made);
    return answer;
}

#define SCENE_NEW                                                                                                      \
    "[gd_scene load_steps=4 format=3]\n\n[ext_resource type=\"Texture2D\" path=\"res://a.png\" id=\"1\"]\n\n"
#define SCENE_OLD "[gd_scene load_steps=3 format=2]\n\n[ext_resource path=\"res://a.png\" type=\"Texture\" id=1]\n\n"
// a track on the frame of `Hero`, which goes from the frame 0 to the frame 2 in a tenth of a second
#define TRACK_GLIDES(floats_)                                                                                          \
    "length = 0.1\ntracks/0/type = \"value\"\ntracks/0/path = NodePath(\"Hero:frame\")\ntracks/0/interp = 1\n"         \
    "tracks/0/loop_wrap = true\ntracks/0/keys = {\n\"times\": " floats_ "(0, 0.1),\n\"transitions\": " floats_         \
    "(1, 1),\n\"update\": 0,\n\"values\": [0, 2]\n}\n\n"

static void frames_checked(void)
{
    check_that(
        (converted(SCENE_NEW "[node name=\"Root\" type=\"Node2D\"]\n\n"
                             "[node name=\"Hero\" type=\"Sprite2D\" parent=\".\"]\ntexture = ExtResource(\"1\")\n"
                             "hframes = 4\nvframes = 2\noffset = Vector2(0, -8)\n") == REDDO2D_READ) &&
            has(s_made, "Hero\n  index: 00\n  bounds: 0, 0, 16, 16\n  pivot: 8, 16\n") &&
            has(s_made, "Hero\n  index: 05\n  bounds: 16, 16, 16, 16\n  pivot: 8, 16\n") && !has(s_made, "index: 08"),
        "each frame of the grid is a region, with the origin of the sprite");
    check_that(
        (converted(SCENE_NEW
                   "[node name=\"Hero\" type=\"Sprite2D\"]\ntexture = ExtResource(\"1\")\nhframes = 2\n"
                   "centered = false\nregion_enabled = true\nregion_rect = Rect2(32, 8, 32, 16)\n") == REDDO2D_READ) &&
            has(s_made, "Hero\n  index: 01\n  bounds: 48, 8, 16, 16\n  pivot: 0, 0\n"),
        "a region of the image has the grid in it");
}

static void tracks_checked(void)
{
    check_that(converted(SCENE_NEW "[sub_resource type=\"Animation\" id=\"a\"]\n" TRACK_GLIDES(
                   "PackedFloat32Array") "[sub_resource type=\"Animation\" id=\"b\"]\nlength = 0.3\n"
                                         "loop_mode = 1\ntracks/0/type = \"value\"\n"
                                         "tracks/0/path = NodePath(\"Hero:frame\")\ntracks/0/interp = 1\n"
                                         "tracks/0/keys = {\n\"times\": PackedFloat32Array(0.1, 0.2),\n"
                                         "\"transitions\": PackedFloat32Array(1, 1),\n\"update\": 1,\n"
                                         "\"values\": [3, 1]\n}\n\n"
                                         "[sub_resource type=\"AnimationLibrary\" id=\"l\"]\n_data = {\n"
                                         "&\"glide\": SubResource(\"a\"),\n\"walk\": SubResource(\"b\")\n}\n\n"
                                         "[node name=\"Root\" type=\"Node2D\"]\n\n"
                                         "[node name=\"Hero\" type=\"Sprite2D\" parent=\".\"]\n"
                                         "texture = ExtResource(\"1\")\nhframes = 4\n\n"
                                         "[node name=\"P\" type=\"AnimationPlayer\" parent=\".\"]\n"
                                         "libraries = {\n\"\": SubResource(\"l\")\n}\n") == REDDO2D_READ,
               "a scene with a player gives an atlas");
    check_that(has(s_made, "Hero/glide\n  index: 00\n  bounds: 0, 0, 16, 32\n  pivot: 8, 16\n  duration: 25\n") &&
                   has(s_made, "Hero/glide\n  index: 01\n  bounds: 16, 0, 16, 32\n  pivot: 8, 16\n  duration: 50\n") &&
                   has(s_made, "Hero/glide\n  index: 02\n  bounds: 32, 0, 16, 32\n  pivot: 8, 16\n  duration: 25\n"),
               "Godot 4 rounds the way between two frames");
    check_that(has(s_made, "Hero/walk\n  index: 00\n  bounds: 16, 0, 16, 32\n  pivot: 8, 16\n  duration: 100\n") &&
                   has(s_made, "Hero/walk\n  index: 01\n  bounds: 48, 0, 16, 32\n  pivot: 8, 16\n  duration: 100\n") &&
                   has(s_made, "Hero/walk\n  index: 02\n  bounds: 16, 0, 16, 32\n  pivot: 8, 16\n  duration: 100\n"),
               "a loop shows its last frame before its first key");
    check_that(
        (converted(SCENE_OLD "[sub_resource type=\"Animation\" id=2]\n" TRACK_GLIDES("PoolRealArray") //
                   "[node name=\"Root\" type=\"Node2D\"]\n\n"
                   "[node name=\"Hero\" type=\"Sprite\" parent=\".\"]\ntexture = ExtResource( 1 )\nhframes = 4\n\n"
                   "[node name=\"P\" type=\"AnimationPlayer\" parent=\".\"]\nanims/glide = SubResource( 2 )\n") ==
         REDDO2D_READ) &&
            has(s_made, "Hero/glide\n  index: 00\n  bounds: 0, 0, 16, 32\n  pivot: 8, 16\n  duration: 50\n") &&
            has(s_made, "Hero/glide\n  index: 01\n  bounds: 16, 0, 16, 32\n  pivot: 8, 16\n  duration: 50\n") &&
            !has(s_made, "Hero/glide\n  index: 02"),
        "Godot 3 cuts the way between two frames");
}

static void names_checked(void)
{
    check_that((converted(SCENE_NEW "[node name=\"Root\" type=\"Node2D\"]\n\n"
                                    "[node name=\"S\" type=\"Sprite2D\" parent=\".\"]\ntexture = ExtResource(\"1\")\n"
                                    "hframes = 2\n\n[node name=\"Arm\" type=\"Node2D\" parent=\".\"]\n\n"
                                    "[node name=\"S\" type=\"Sprite2D\" parent=\"Arm\"]\ntexture = ExtResource(\"1\")\n"
                                    "hframes = 4\n") == REDDO2D_READ) &&
                   has(s_made, "S\n  index: 01\n  bounds: 32, 0, 32, 32\n") &&
                   has(s_made, "Arm/S\n  index: 03\n  bounds: 48, 0, 16, 32\n"),
               "a second sprite of one name has its path");
    check_that((converted(SCENE_NEW "[sub_resource type=\"Animation\" id=\"a\"]\nlength = 1.0\n"
                                    "tracks/0/path = NodePath(\".:frame\")\ntracks/0/interp = 2\ntracks/0/keys = {\n"
                                    "\"times\": PackedFloat32Array(0, 1),\n\"transitions\": PackedFloat32Array(1, 1),\n"
                                    "\"update\": 0,\n\"values\": [0, 1]\n}\n\n"
                                    "[sub_resource type=\"AnimationLibrary\" id=\"l\"]\n_data = {\n"
                                    "&\"bend\": SubResource(\"a\")\n}\n\n"
                                    "[node name=\"S\" type=\"Sprite2D\"]\ntexture = ExtResource(\"1\")\nhframes = 2\n\n"
                                    "[node name=\"P\" type=\"AnimationPlayer\" parent=\".\"]\n"
                                    "libraries/ = SubResource(\"l\")\n") == REDDO2D_READ) &&
                   has(s_made, "S\n  index: 01\n") && !has(s_made, "S/bend") &&
                   has(s_notes, "0: the animation bend has a curve between its frames"),
               "a track with a curve stays out with a note, and its sprite stays");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    frames_checked();
    tracks_checked();
    names_checked();
    return check_ended();
}

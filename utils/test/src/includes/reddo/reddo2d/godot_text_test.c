// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// godot_text_test.c: the check of the text of a file of Godot. A file of each version goes into the text and comes back
// with each byte. So does a file with each kind of value, with comments, with blanks of its own, and with the line ends
// of Windows. Then comes a text that a person wrote, and the atlas of a game from the animations of a scene. Last are
// the refusals, each with its line
#include "../../../../../../includes/reddo/reddo2d/atlas_convert.h"
#include "../../../../../../includes/reddo/reddo2d/godot_text.h"
#include "../../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "platform/platform.h"

// the bytes of a text of the check at most
#define CHECK_TEXT 8192u
static char s_text[CHECK_TEXT];
static char s_back[CHECK_TEXT];
static char s_notes[CHECK_TEXT];
static unsigned int s_line;
static unsigned int s_root;

static const char s_three[] =
    "[gd_scene load_steps=2 format=3 uid=\"uid://abc\"]\n\n"
    "[ext_resource type=\"Script\" path=\"res://a.gd\" id=\"1_x\"]\n"
    "[ext_resource type=\"Texture2D\" path=\"res://a.png\" id=\"2_x\"]\n\n"
    "[sub_resource type=\"Animation\" id=\"A\"]\n"
    "tracks/0/path = NodePath(\"Box:scale\")\n"
    "tracks/0/keys = {\n\"times\": PackedFloat32Array(0, 1),\n\"values\": [Vector3(1, 1, 1), Vector3(0, 0, 0)]\n}\n\n"
    "[node name=\"A\" type=\"Node2D\" groups=[\"x\", \"y\"]]\n\n"
    "[node name=\"B\" parent=\".\" instance=ExtResource(\"1_x\")]\nposition = Vector2(-1.5, 2e-05)\n\n"
    "[connection signal=\"s\" from=\".\" to=\"B\" method=\"m\" binds= [1, Vector2(1, 2)]]\n";
static const char s_two[] = "[gd_resource type=\"SpriteFrames\" load_steps=2 format=2]\n\n"
                            "[ext_resource path=\"res://a.png\" type=\"Texture\" id=1]\n\n"
                            "[resource]\nanimations = [ {\n\"frames\": [ ExtResource( 1 ) ],\n\"name\": \"e\"\n} ]\n"
                            "path = NodePath(\"a\")\nnone = [  ]\nmore = PoolIntArray(  )\n";
static const char s_one[] = "[gd_scene load_steps=1 format=1]\n\n"
                            "[node name=\"a\" type=\"Area2D\" groups=[\n\"enemy\",\n]]\n\n"
                            "keys = { \"cont\":false, \"values\":[ 0, 1 ] }\n\n\n";
static const char s_odd[] =
    "; made by hand\n[gd_resource type=\"A\" format=3]\n\n[resource] ; a comment\n"
    "code = \"one\n\\\"two\\\" & three\n\"\nend = 5\n\"odd key\" = Array[ExtResource(\"1\")]([null, &\"a\"])\n"
    "map=Dictionary[StringName, int]({\n&\"a\": 1,\n\"end\": [1, [2, 3], ],\n\"true\": {},\n7: nan\n})\n"
    "made = Object(Key,\"device\":-1,\"list\":[])\n; the end";

static unsigned int length_of(const char *text)
{
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = CHECK_TEXT);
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

static unsigned int imported(const char *file)
{
    PlatformText text;
    PlatformText notes;
    platform_text_begun(&text, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    platform_text_begun(&notes, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer = EMBED_CALL(reddo2d_godot_text.imported, Reddo2dGodotTextCfg, .text = file,
                                           .length = length_of(file), .text_out = &text, .notes_out = &notes,
                                           .owner = g_view_owner, .root_out = &s_root, .line_out = &s_line);
    text_kept(&notes, s_notes);
    text_kept(&text, s_text);
    return answer;
}

static unsigned int exported(const char *from)
{
    PlatformText text;
    platform_text_begun(&text, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_godot_text.exported, Reddo2dGodotTextCfg, .text = from, .length = length_of(from),
                   .text_out = &text, .owner = g_view_owner, .root_out = &s_root, .line_out = &s_line);
    text_kept(&text, s_back);
    return answer;
}

static int same(const char *one, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = one, .other = other, .cap = CHECK_TEXT) != 0;
}

static int has(const char *text, const char *part)
{
    return EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = text, .cap = length_of(text), .other = part,
                      .other_len = length_of(part), .other_cap = length_of(part)) != 0;
}

// whether the file `file` comes back with each byte and with no note
static int trips(const char *file)
{
    return (imported(file) == REDDO2D_READ) && (s_notes[0] == '\0') && (exported(s_text) == REDDO2D_READ) &&
           same(s_back, file);
}

static void versions_checked(void)
{
    check_that(trips(s_three) && (s_root == REDDO2D_GODOT_SCENE), "a scene of Godot 4 comes back");
    check_that(has(s_text, "format godot3\ngd_scene load_steps 2 format 3 uid \"uid://abc\"\n"),
               "the blanks of the writer of Godot 4 need no statement");
    check_that(has(s_text, "  tracks/0/keys dictionary :\n    times PackedFloat32Array 0 1\n    values list :\n"
                           "      item Vector3 1 1 1\n      item Vector3 0 0 0\n    end\n  end\nend\n"),
               "a value with values inside it has a body");
    check_that(has(s_text, "\nnode name \"A\" type \"Node2D\" groups list \"x\" \"y\"\n") &&
                   has(s_text, " method \"m\" :\n  head binds list :\n    item 1\n    item Vector2 1 2\n  end\nend\n"),
               "the head of a section is on its line, and a key with a body goes into the section");
    check_that(trips(s_two) && (s_root == REDDO2D_GODOT_RESOURCE) && has(s_text, "format godot2\ngd_resource "),
               "a resource of Godot 3 comes back, with the blanks inside its brackets");
    check_that(trips(s_one) && has(s_text, "format godot1_line\ngd_scene ") &&
                   has(s_text, " groups list \"enemy\" , :\n"),
               "a scene of Godot 2 comes back, with a dictionary on one line and a comma after its last group");
}

static void values_checked(void)
{
    check_that(trips(s_odd), "a file with each kind of value, comments and blanks of its own comes back");
    check_that(has(s_text, "format godot3\nblank "), "each blank that is not that of the writer has a statement");
    check_that(has(s_text, "  code string :\n    line \"one\"\n    line \"&quot;two&quot; &amp; three\"\n  end\n"),
               "a string of more lines has a statement for each line");
    check_that(
        has(s_text, "  set end 5\n  \"odd key\" Array :\n    of ExtResource \"1\"\n    item list null & \"a\"\n"),
        "a property with the name of a statement, a key in quotes and a typed list have their words");
    check_that(has(s_text, "      pair :\n        item & \"a\"\n        item 1\n      end\n      \"end\" list :\n") &&
                   has(s_text, "        item list 2 3\n        ,\n      end\n      \"true\" dictionary\n      7 nan\n"),
               "an entry has its key as a word, in quotes, or in a pair");
    check_that(trips("[gd_scene format=3]\r\n\r\n[node name=\"a\"]\r\ntext = \"b\r\nc\nd\"\r\n") &&
                   has(s_text, "format godot3\r\n") && has(s_text, "    line \"b\"\r\n    part \"c&#10;\"\r\n"),
               "a file with the line ends of Windows comes back, also with another line end in a string");
    check_that(trips("[gd_scene format=3]"), "a file with no line end comes back");
}

static void written_checked(void)
{
    check_that((exported("; by hand\nformat godot3\n\ngd_scene format 3\nnode name \"A\" type \"Node2D\" :\n"
                         "  position Vector2 1 2\nend\nnode name \"B\" parent \".\"\n") == REDDO2D_READ) &&
                   same(s_back, "[gd_scene format=3]\n\n[node name=\"A\" type=\"Node2D\"]\nposition = Vector2(1, 2)\n\n"
                                "[node name=\"B\" parent=\".\"]\n"),
               "a text that a person wrote gives a file with the blanks of Godot");
}

// the size of an image of the check, whose project is one folder up. It is `sized` of atlas_convert.h
static int image_sized(void *context, const char *path, unsigned int *up, unsigned int *width, unsigned int *height)
{
    (void)context;
    *up = 1u;
    *width = 64u;
    *height = 32u;
    return !same(path, "res://none.png");
}

// the text s_text as the atlas of a game into s_back: the answer
static unsigned int converted(void)
{
    PlatformText text;
    platform_text_begun(&text, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const Reddo2dAtlasConvertCfg cfg = {.text = s_text,
                                        .length = length_of(s_text),
                                        .image = "s.png",
                                        .sized = image_sized,
                                        .text_out = &text,
                                        .owner = g_view_owner,
                                        .line_out = &s_line};
    const unsigned int answer = reddo2d_atlas_godot_converted(&cfg);
    text_kept(&text, s_back);
    return answer;
}

static void atlas_checked(void)
{
    static const char s_sheet[] =
        "[gd_scene format=3]\n\n[ext_resource type=\"Texture2D\" path=\"res://art/a.png\" id=\"1\"]\n"
        "[ext_resource type=\"Texture2D\" path=\"res://b.png\" id=\"2\"]\n\n"
        "[sub_resource type=\"AtlasTexture\" id=\"A\"]\natlas = ExtResource(\"1\")\nregion = Rect2(8, 4, 16, 12.5)\n"
        "margin = Rect2(1, 2, 6, 5)\n\n"
        "[sub_resource type=\"SpriteFrames\" id=\"S\"]\nanimations = [{\n\"frames\": [{\n\"duration\": 1.0,\n"
        "\"texture\": SubResource(\"A\")\n}, {\n\"duration\": 2.0,\n\"texture\": ExtResource(\"2\")\n}, {\n"
        "\"duration\": 1.0,\n\"texture\": SubResource(\"A\")\n}],\n\"loop\": true,\n\"name\": &\"walk\",\n"
        "\"speed\": 24.0\n}, {\n\"frames\": [],\n\"name\": &\"none\",\n\"speed\": 5.0\n}]\n\n"
        "[node name=\"Hero\" type=\"AnimatedSprite2D\"]\nsprite_frames = SubResource(\"S\")\n";
    check_that(imported(s_sheet) == REDDO2D_READ, "a scene with animations goes into a text");
    check_that(converted() == REDDO2D_READ, "its text gives the atlas of a game");
    check_that(same(s_back, "../art/a.png\nsize: 64, 32\nwalk\n  index: 00\n  bounds: 8, 4, 16, 12\n"
                            "  offsets: 1, 3, 22, 17\n  duration: 42\nwalk\n  index: 02\n  bounds: 8, 4, 16, 12\n"
                            "  offsets: 1, 3, 22, 17\n  duration: 42\n\n"
                            "../b.png\nsize: 64, 32\nwalk\n  index: 01\n  bounds: 0, 0, 64, 32\n  duration: 83\n"),
               "each frame has its box, its place in the whole image and its time, and the times add up");
    check_that(
        (imported("[gd_resource type=\"SpriteFrames\" format=2]\n\n"
                  "[ext_resource path=\"res://b.png\" type=\"Texture\" id=1]\n\n[resource]\n"
                  "animations = [ {\n\"frames\": [ ExtResource( 1 ) ],\n\"name\": \"e\",\n\"speed\": 5.0\n} ]\n") ==
         REDDO2D_READ) &&
            (converted() == REDDO2D_READ) &&
            same(s_back, "../b.png\nsize: 64, 32\ne\n  index: 00\n  bounds: 0, 0, 64, 32\n  duration: 200\n"),
        "a resource of Godot 3 has the textures alone as its frames");
    check_that((imported(s_three) == REDDO2D_READ) && (converted() == REDDO2D_READ) && (s_back[0] == '\0'),
               "a scene with no such animation gives no atlas");
    check_that(
        (imported("[gd_resource type=\"SpriteFrames\" format=2]\n\n"
                  "[ext_resource path=\"res://none.png\" type=\"Texture\" id=1]\n\n[resource]\n"
                  "animations = [ {\n\"frames\": [ ExtResource( 1 ) ],\n\"name\": \"e\"\n} ]\n") == REDDO2D_READ) &&
            (converted() == REDDO2D_NO_IMAGE) && (s_line == 3u),
        "an image that is not there is a refusal at its line");
}

static void refusals_checked(void)
{
    check_that((imported("[node name=\"a\"]\n") == REDDO2D_NO_HEAD) && (imported("") == REDDO2D_NO_HEAD),
               "a file with another first section is a refusal");
    check_that((imported("[gd_scene format=3]\n\n[node name=\"a\"]\nx = [1, 2\n") == REDDO2D_UNREAD) &&
                   (imported("[gd_scene format=3]\n\n[node name=\"a\"]\nx = \"open\n") == REDDO2D_UNREAD),
               "a bracket or a quote with no end is a refusal");
    check_that((imported("[gd_scene format=3]\n\n[node name=\"a\"]\nx = other\n") == REDDO2D_UNREAD) && (s_line >= 4u),
               "a word that is no value of Godot is a refusal at its line");
    check_that((exported("atlas :\n") == REDDO2D_NO_HEAD) &&
                   (exported("format godot3\nnode name \"a\"\n") == REDDO2D_NO_HEAD),
               "another text is a refusal");
    check_that(
        (exported("format godot3\ngd_scene format 3\nnode name \"a\" :\n  x\nend\n") == REDDO2D_WORD_COUNT) &&
            (s_line == 4u) &&
            (exported("format godot3\ngd_scene format 3\nnode name \"a\" :\n  x 1 2\nend\n") == REDDO2D_WORD_COUNT),
        "a key with no value and words after a value are refusals at their line");
    check_that(
        (exported("format godot3\ngd_scene format 3\nnode name \"a\" :\n  x 1\n") == REDDO2D_BLOCK) &&
            (exported("format godot3\ngd_scene format 3\nnode name \"a\" :\n  item 1\nend\n") == REDDO2D_UNKNOWN),
        "a body with no end and a statement in the wrong body are refusals");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    versions_checked();
    values_checked();
    written_checked();
    atlas_checked();
    refusals_checked();
    return check_ended();
}

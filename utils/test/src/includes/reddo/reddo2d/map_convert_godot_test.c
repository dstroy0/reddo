// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_convert_godot_test.c: the check of the tile maps of a scene of Godot as a map for a game. First comes a scene of
// Godot 4 with two layers, turned tiles, pictures and flags. Then come its isometric and its hexagonal grid, and a
// scene of Godot 3. Last are the layers that a map cannot hold, and the refusals
#include "../../../../../../includes/reddo/reddo2d/atlas_convert.h"
#include "../../../../../../includes/reddo/reddo2d/godot_text.h"
#include "../../../../../../includes/reddo/reddo2d/map.h"
#include "../../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "platform/platform.h"

#define CHECK_TEXT 16384u
#define CHECK_PIXELS 4096u
static char s_text[CHECK_TEXT];
static char s_made[CHECK_TEXT];
static char s_notes[CHECK_TEXT];
static Color s_page[CHECK_PIXELS];
static unsigned int s_width;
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

static int same(const char *one, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = one, .other = other, .cap = CHECK_TEXT) != 0;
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

// the tile set of a file. It is `file` of atlas_convert.h
static int file_loaded(void *context, const char *path, char **bytes, embed_word *size)
{
    static const char s_set[] =
        "[gd_resource type=\"TileSet\" load_steps=2 format=2]\n\n"
        "[ext_resource path=\"res://a.png\" type=\"Texture\" id=1]\n\n\n"
        "[sub_resource type=\"RectangleShape2D\" id=2]\nextents = Vector2( 4, 4 )\n\n"
        "[resource]\n0/name = \"a\"\n0/texture = ExtResource( 1 )\n0/tex_offset = Vector2( 1, 0 )\n"
        "0/modulate = Color( 1, 1, 1, 1 )\n0/region = Rect2( 8, 0, 8, 8 )\n0/tile_mode = 0\n"
        "0/shapes = [ {\n\"autotile_coord\": Vector2( 0, 0 ),\n\"one_way\": false,\n\"shape\": SubResource( 2 ),\n"
        "\"shape_transform\": Transform2D( 1, 0, 0, 1, 4, 4 )\n} ]\n";
    (void)context;
    if (!same(path, "res://set.tres"))
    {
        return 0;
    }
    *size = EMBED_SIZEOF(s_set) - 1u;
    *bytes = (char *)g_platform_guard->temporary_buf_alloc(EMBED_SIZEOF(s_set), g_view_owner);
    if (*bytes != EMBED_NULL)
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = *bytes, .src = s_set, .bytes = EMBED_SIZEOF(s_set));
    }
    return *bytes != EMBED_NULL;
}

// An image of 32 by 32 pixels whose colors tell their place. It is `pixels` of atlas_convert.h
static int image_loaded(void *context, const char *path, Raster *raster)
{
    (void)context;
    if (!same(path, "res://a.png"))
    {
        return 0;
    }
    raster->width = 32u;
    raster->height = 32u;
    raster->pixels =
        (Color *)g_platform_guard->temporary_buf_alloc((embed_word)32u * 32u * EMBED_SIZEOF(Color), g_view_owner);
    for (unsigned int at = 0u; (raster->pixels != EMBED_NULL) && (at < (32u * 32u)); at += 1u)
    {
        raster->pixels[at] = FORMATS_RGB(at % 32u, at / 32u, 200u);
    }
    return raster->pixels != EMBED_NULL;
}

// the image of the map kept for the check. It is `page_put` of atlas_convert.h
static unsigned int page_kept(void *context, const Raster *page)
{
    (void)context;
    const embed_word count = (embed_word)page->width * page->height;
    const int fits = count <= CHECK_PIXELS;
    s_width = page->width;
    if (fits)
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_page, .src = page->pixels, .bytes = count * EMBED_SIZEOF(Color));
    }
    return fits ? REDDO2D_READ : REDDO2D_RANGE;
}

// the scene `scene` as the map of a game into s_made: the answer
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
                                        .image = "a.game.png",
                                        .file = file_loaded,
                                        .pixels = image_loaded,
                                        .page_put = page_kept,
                                        .text_out = &made,
                                        .notes_out = &notes,
                                        .owner = g_view_owner,
                                        .line_out = &s_line};
    const unsigned int answer = (read == REDDO2D_READ) ? reddo2d_map_godot_converted(&cfg) : REDDO2D_UNREAD;
    text_kept(&notes, s_notes);
    text_kept(&made, s_made);
    return answer;
}

#define SCENE_HEAD                                                                                                     \
    "[gd_scene load_steps=3 format=4]\n\n[ext_resource type=\"Texture2D\" path=\"res://a.png\" id=\"1_a\"]\n\n"
#define SCENE_SOURCE                                                                                                   \
    "[sub_resource type=\"TileSetAtlasSource\" id=\"s\"]\ntexture = ExtResource(\"1_a\")\n"                            \
    "texture_region_size = Vector2i(8, 8)\n0:0/0 = 0\n"                                                                \
    "0:0/0/physics_layer_0/polygon_0/points = PackedVector2Array(-4, -4, 4, -4, 4, 4, -4, 4)\n"                        \
    "0:0/0/custom_data_0 = true\n1:0/animation_speed = 2.0\n1:0/animation_frame_0/duration = 1.0\n"                    \
    "1:0/animation_frame_1/duration = 0.5\n1:0/0 = 0\n\n"
#define SCENE_SET                                                                                                      \
    "[sub_resource type=\"TileSet\" id=\"t\"]\n%tile_size = Vector2i(8, 8)\nphysics_layer_0/collision_layer = 1\n"     \
    "custom_data_layer_0/name = \"wet\"\ncustom_data_layer_0/type = 1\nsources/0 = SubResource(\"s\")\n\n"

// a scene of Godot 4 with the grid `form` and the nodes `nodes` into `out` of CHECK_TEXT bytes
static const char *scene_of(const char *form, const char *nodes, char *out)
{
    VerbaLinea line = mmgr_line_over(out, CHECK_TEXT);
    static const char s_set[] = SCENE_SET;
    const char *const mark =
        EMBED_CALL(cellul.chr, CatenaFinitaCfg, .src = s_set, .cap = EMBED_SIZEOF(s_set), .byte = '%');
    mmgr_line_put(&line, SCENE_HEAD SCENE_SOURCE);
    (void)mmgr_line_put_n(&line, s_set, (embed_word)(mark - s_set));
    mmgr_line_put(&line, form);
    mmgr_line_put(&line, mark + 1);
    mmgr_line_put(&line, nodes);
    (void)mmgr_line_finish(&line);
    return out;
}

static char s_scene[CHECK_TEXT];

static void new_checked(void)
{
    static Reddo2dMap s_map;
    // The first layer has the tile 0:0 at -1, 0 and the same tile with a flip across and a transpose at 1, 1. The
    // second one is lower, and it has the tile 1:0 at 0, 0
    check_that(
        converted(scene_of("",
                           "[node name=\"Root\" type=\"Node2D\"]\nposition = Vector2(5, 5)\n\n"
                           "[node name=\"Front\" type=\"TileMapLayer\" parent=\".\"]\nmodulate = Color(1, 0.5, 1, 1)\n"
                           "tile_map_data = PackedByteArray(0, 0, 255, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, "
                           "0, 0, 0, 0, 0, 0, 0, 80)\ntile_set = SubResource(\"t\")\n\n"
                           "[node name=\"Back\" type=\"TileMapLayer\" parent=\".\"]\nvisible = false\nz_index = -1\n"
                           "position = Vector2(2, 0)\n"
                           "tile_map_data = PackedByteArray(\"AAAAAAAAAAABAAAAAAA=\")\ntile_set = SubResource(\"t\")\n",
                           s_scene)) == REDDO2D_READ,
        "a scene of Godot 4 gives a map");
    check_that(has(s_made,
                   "map version 1.10 orientation orthogonal renderorder right-down width 3 height 2 tilewidth 8 "
                   "tileheight 8 infinite 0 :\n"
                   "  tileset firstgid 1 name tiles tilewidth 8 tileheight 8 tilecount 4 columns 4 :\n"
                   "    image source \"a.game.png\" width 32 height 8\n"),
               "the image has a box for each tile, and the map its grid");
    check_that(has(s_made, "    tile id 0 :\n      properties :\n        property name \"wet\" type bool value true\n"
                           "        property name \"collision\" type bool value true\n"
                           "        property name \"solid\" type bool value true\n      end\n    end\n"),
               "a tile has its custom data and its shape as flags");
    check_that(has(s_made, "    tile id 2 :\n      animation :\n        frame tileid 2 duration 500\n"
                           "        frame tileid 3 duration 250\n      end\n    end\n"),
               "a tile has its pictures with their times");
    check_that(has(s_made, "  layer id 1 name \"Back\" width 3 height 2 visible 0 :\n    data encoding csv :\n"
                           "      0 3 0\n      0 0 0\n    end\n  end\n"
                           "  layer id 2 name \"Front\" width 3 height 2 tintcolor \"#ffff80ff\" offsetx -2 :\n"
                           "    data encoding csv :\n      1 0 0\n      0 0 2\n    end\n  end\n"),
               "the layers go by their height, with their place, their color and whether they show");
    // the box 1 has the transpose and then the flip across. Its first pixel is thus the pixel 0, 7 of the image
    check_that((s_page[0] == FORMATS_RGB(0u, 0u, 200u)) && (s_page[8] == FORMATS_RGB(0u, 7u, 200u)) &&
                   (s_page[15] == FORMATS_RGB(0u, 0u, 200u)) && (s_page[s_width + 8u] == FORMATS_RGB(1u, 7u, 200u)) &&
                   (s_page[24] == FORMATS_RGB(16u, 0u, 200u)),
               "a turned tile stands turned in the image");
    check_that(EMBED_CALL(reddo2d_map.read, Reddo2dMapCfg, .text = s_made, .length = length_of(s_made), .map = &s_map,
                          .owner = g_view_owner, .line_out = &s_line) == REDDO2D_READ,
               "a game reads that map");
    EMBED_CALL(reddo2d_map.ended, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner);
}

// a layer with the tile 0:0 at 0, 0 and at 0, 1
#define SCENE_TWO                                                                                                      \
    "[node name=\"a\" type=\"TileMapLayer\"]\ntile_map_data = PackedByteArray(0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, " \
    "0, "                                                                                                              \
    "0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0)\ntile_set = SubResource(\"t\")\n"

static void grids_checked(void)
{
    check_that((converted(scene_of("tile_shape = 1\ntile_layout = 5\n", SCENE_TWO, s_scene)) == REDDO2D_READ) &&
                   has(s_made, "orientation isometric renderorder right-down width 1 height 2 ") &&
                   !has(s_made, "solid"),
               "the diamonds of Godot are those of Tiled, and no tile of them is solid");
    check_that((converted(scene_of("tile_shape = 1\n", SCENE_TWO, s_scene)) == REDDO2D_READ) &&
                   has(s_made, "orientation isometric renderorder right-down width 2 height 1 ") &&
                   has(s_made, "      1 1\n"),
               "the lines of a stacked grid go to the diamonds");
    check_that((converted(scene_of("tile_shape = 3\n", SCENE_TWO, s_scene)) == REDDO2D_READ) &&
                   has(s_made, "orientation hexagonal renderorder right-down width 1 height 2 tilewidth 8 tileheight 8 "
                               "hexsidelength 4 staggeraxis y staggerindex odd ") &&
                   (s_notes[0] == '\0'),
               "a grid of hexagons has its straight side and its axis");
}

static void old_checked(void)
{
    // the cells -1, 0 and 0, 0 with the tile 0, and the second one with a flip across
    check_that(
        converted("[gd_scene load_steps=2 format=2]\n\n"
                  "[ext_resource path=\"res://set.tres\" type=\"TileSet\" id=1]\n\n"
                  "[node name=\"old\" type=\"TileMap\"]\ntile_set = ExtResource( 1 )\ncell_size = Vector2( 8, 8 )\n"
                  "format = 1\ntile_data = PoolIntArray( 65535, 0, 0, 0, 536870912, 0 )\n") == REDDO2D_READ,
        "a scene of Godot 3 gives a map");
    check_that(has(s_made, "  tileset firstgid 1 name tiles tilewidth 10 tileheight 8 tilecount 2 columns 2 :\n"
                           "    tileoffset x -1 y 0\n") &&
                   has(s_made, "        property name \"solid\" type bool value true\n") && has(s_made, "      1 2\n"),
               "the offset of a tile turns with the tile, and one box holds both");
    check_that((s_page[0] == 0u) && (s_page[2] == FORMATS_RGB(8u, 0u, 200u)) &&
                   (s_page[10] == FORMATS_RGB(15u, 0u, 200u)) && (s_page[18] == 0u),
               "each of them stands in its box at its place");
}

static void refusals_checked(void)
{
    check_that((converted(scene_of("",
                                   "[node name=\"a\" type=\"TileMapLayer\"]\nrotation = 1.0\n"
                                   "tile_map_data = PackedByteArray(\"AAAAAAAAAAABAAAAAAA=\")\n"
                                   "tile_set = SubResource(\"t\")\n",
                                   s_scene)) == REDDO2D_READ) &&
                   (s_made[0] == '\0') && has(s_notes, "0: the layer a has a turn or a mirror"),
               "a layer with a turn stays out with a note");
    check_that((converted(SCENE_HEAD "[node name=\"a\" type=\"Node2D\"]\n") == REDDO2D_READ) && (s_made[0] == '\0') &&
                   (s_notes[0] == '\0'),
               "a scene with no tile gives no map");
    check_that(
        (converted(
             "[gd_scene load_steps=2 format=1]\n\n[ext_resource path=\"res://set.tres\" type=\"TileSet\" id=1]\n\n"
             "[node name=\"a\" type=\"TileMap\"]\ntile_set = ExtResource( 1 )\ntile_data = IntArray( 0, 0 )\n") ==
         REDDO2D_READ) &&
            (s_made[0] == '\0') && has(s_notes, "0: the layer a is of Godot 2"),
        "a layer of Godot 2 stays out with a note");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    new_checked();
    grids_checked();
    old_checked();
    refusals_checked();
    return check_ended();
}

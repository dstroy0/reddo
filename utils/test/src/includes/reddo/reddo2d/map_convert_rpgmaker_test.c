// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_convert_rpgmaker_test.c: the check of a map of RPG Maker as a map for a game. First come the parts of the tiles.
// Then a small map gives its layers, its flags, its water, its events and its image. A map of VX Ace, one of XP, one of
// VX and one of 2000 come after it. Last are the refusals
#include "../../../../../../includes/reddo/reddo2d/atlas_convert.h"
#include "../../../../../../includes/reddo/reddo2d/json_text.h"
#include "../../../../../../includes/reddo/reddo2d/lcf_text.h"
#include "../../../../../../includes/reddo/reddo2d/map.h"
#include "../../../../../../includes/reddo/reddo2d/rpgmaker_tiles.h"
#include "../../../../../../includes/reddo/reddo2d/ruby_text.h"
#include "../../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "platform/platform.h"

#define CHECK_TEXT 16384u
// the image of the check: 32 tiles of 4 pixels across, and one row of them
#define CHECK_WIDTH 128u
#define CHECK_HEIGHT 4u
static char s_text[CHECK_TEXT];
static char s_made[CHECK_TEXT];
static char s_back[CHECK_TEXT];
static Color s_page[CHECK_WIDTH * CHECK_HEIGHT];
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

// The files beside the map of the check. It is `file` of atlas_convert.h
static int file_loaded(void *context, const char *path, char **bytes, embed_word *size)
{
    static const char s_tilesets[] =
        "[\nnull,\n{\"id\":1,\"flags\":[16,1551,0,21],\"mode\":1,\"name\":\"a\",\"note\":\"\","
        "\"tilesetNames\":[\"A1\",\"\",\"\",\"\",\"\",\"B\",\"\",\"\",\"\"]},\n"
        "{\"id\":2,\"flags\":[16],\"mode\":1,\"name\":\"b\",\"note\":\"\","
        "\"tilesetNames\":[\"none\",\"\",\"\",\"\",\"\",\"\",\"\",\"\",\"\"]}\n]";
    static const char s_system[] = "{\"gameTitle\":\"a\",\"tileSize\":4}";
    (void)context;
    const char *const text = same(path, "Tilesets.json") ? s_tilesets : s_system;
    *size = length_of(text);
    *bytes = (char *)g_platform_guard->temporary_buf_alloc(*size + 1u, g_view_owner);
    if (*bytes != EMBED_NULL)
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = *bytes, .src = text, .bytes = *size + 1u);
    }
    return *bytes != EMBED_NULL;
}

// An image of 64 by 64 pixels whose colors tell their place. It is `pixels` of atlas_convert.h
static int image_loaded(void *context, const char *path, Raster *raster)
{
    (void)context;
    if (same(path, "../img/tilesets/none.png"))
    {
        return 0;
    }
    const unsigned int blue = same(path, "../img/tilesets/A1.png") ? 1u : 2u;
    raster->width = 64u;
    raster->height = 64u;
    raster->pixels =
        (Color *)g_platform_guard->temporary_buf_alloc((embed_word)64u * 64u * EMBED_SIZEOF(Color), g_view_owner);
    for (unsigned int at = 0u; (raster->pixels != EMBED_NULL) && (at < (64u * 64u)); at += 1u)
    {
        raster->pixels[at] = FORMATS_RGB(at % 64u, at / 64u, blue);
    }
    return raster->pixels != EMBED_NULL;
}

// the image of the map kept for the check. It is `page_put` of atlas_convert.h
static unsigned int page_kept(void *context, const Raster *page)
{
    (void)context;
    const int fits = (page->width == CHECK_WIDTH) && (page->height == CHECK_HEIGHT);
    if (fits)
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_page, .src = page->pixels, .bytes = EMBED_SIZEOF(s_page));
    }
    return fits ? REDDO2D_READ : REDDO2D_RANGE;
}

// the map file `file` as the map of a game into s_made: the answer
static unsigned int converted(const char *file)
{
    PlatformText text;
    PlatformText made;
    unsigned int root = 0u;
    platform_text_begun(&text, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int read = EMBED_CALL(reddo2d_json_text.imported, Reddo2dJsonTextCfg, .text = file,
                                         .length = length_of(file), .program = REDDO2D_JSON_RPGMAKER, .text_out = &text,
                                         .owner = g_view_owner, .root_out = &root, .line_out = &s_line);
    text_kept(&text, s_text);
    platform_text_begun(&made, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const Reddo2dAtlasConvertCfg cfg = {.text = s_text,
                                        .length = length_of(s_text),
                                        .image = "a.game.png",
                                        .file = file_loaded,
                                        .pixels = image_loaded,
                                        .page_put = page_kept,
                                        .text_out = &made,
                                        .owner = g_view_owner,
                                        .line_out = &s_line};
    const unsigned int answer = (read == REDDO2D_READ) ? reddo2d_map_rpgmaker_converted(&cfg) : REDDO2D_UNREAD;
    text_kept(&made, s_made);
    return answer;
}

// ---- the maps of Ruby ----

// The tilesets of the check. That of VX Ace has the flags of MV. That of XP has a tile that closes its left side with a
// priority, a tile with a terrain, and an autotile
static const char s_ace_sets[] =
    "format ruby 4.8 strings utf8\nvalue list :\n  item nil\n  item object RPG::Tileset id 1 :\n"
    "    tileset_names [ \"\" \"\" \"\" \"\" \"\" \"B\" \"\" \"\" \"\" ]\n    flags table Table 3 :\n      16 1551 0\n "
    "   end\n"
    "  end\nend\n";
static const char s_xp_sets[] =
    "format ruby 4.8 strings bare\nvalue list :\n  item nil\n  item object RPG::Tileset :\n"
    "    autotile_names [ \"sea\" \"\" \"\" \"\" \"\" \"\" \"\" ]\n    tileset_name \"land\"\n"
    "    passages table Table 387 :\n";

// The system of VX: the empty tile with its star, one that no walk and no boat enters, a star, a bush and a counter
static const char s_vx_system[] = "format ruby 4.8 strings bare\nvalue object RPG::System :\n"
                                  "  passages table Table 5 :\n    16 3 16 64 128\n  end\nend\n";

// the text `text` of a file of Ruby as its file. The bytes go into a cell for the caller
static int ruby_made(const char *text, unsigned int length, char **bytes, embed_word *size)
{
    PlatformText file;
    platform_text_begun(&file, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_ruby_text.exported, Reddo2dRubyTextCfg, .text = text, .length = length, .text_out = &file,
                   .owner = g_view_owner, .line_out = &s_line);
    // the file is below CHECK_TEXT
    *size = (answer == REDDO2D_READ) ? (embed_word)platform_text_size(&file) : 0u;
    *bytes = (*size != 0u) ? (char *)g_platform_guard->temporary_buf_alloc(*size, g_view_owner) : EMBED_NULL;
    const int read = (*bytes != EMBED_NULL) && platform_text_read(&file, 0ULL, *bytes, *size);
    platform_text_ended(&file);
    return read;
}

// 387 numbers of a table of XP onto `line`: `first`, then 0, and then the three of `last`
static void xp_table_put(VerbaLinea *line, const char *first, const char *last)
{
    mmgr_line_put(line, "\n");
    mmgr_line_put(line, first);
    for (unsigned int at = 1u; at < 384u; at += 1u)
    {
        mmgr_line_put(line, ((at % 32u) == 0u) ? "\n0" : " 0");
    }
    mmgr_line_ch(line, '\n');
    mmgr_line_put(line, last);
    mmgr_line_put(line, "\nend\n");
}

// The tilesets beside a map of Ruby. It is `file` of atlas_convert.h
static int ruby_loaded(void *context, const char *path, char **bytes, embed_word *size)
{
    (void)context;
    if (same(path, "System.rvdata"))
    {
        return ruby_made(s_vx_system, length_of(s_vx_system), bytes, size);
    }
    if (same(path, "Tilesets.rvdata2"))
    {
        return ruby_made(s_ace_sets, length_of(s_ace_sets), bytes, size);
    }
    VerbaLinea line = mmgr_line_over(s_back, EMBED_SIZEOF(s_back));
    mmgr_line_put(&line, s_xp_sets);
    xp_table_put(&line, "0", "0 2 15");
    mmgr_line_put(&line, "priorities table Table 387 :");
    xp_table_put(&line, "5", "0 1 0");
    mmgr_line_put(&line, "terrain_tags table Table 387 :");
    xp_table_put(&line, "0", "3 0 0");
    mmgr_line_put(&line, "end\nend\n");
    return same(path, "Tilesets.rxdata") && (mmgr_line_finish(&line) != 0u) &&
           ruby_made(s_back, length_of(s_back), bytes, size);
}

// An autotile of XP with two pictures. It is `sized` of atlas_convert.h
static int ruby_sized(void *context, const char *path, unsigned int *up, unsigned int *width, unsigned int *height)
{
    (void)context;
    *up = 0u;
    *width = 192u;
    *height = 128u;
    return same(path, "../Graphics/Autotiles/sea.png");
}

// any image of a map of Ruby is good. It is `page_put` of atlas_convert.h
static unsigned int page_taken(void *context, const Raster *page)
{
    (void)context;
    return (page->width == (32u * 32u)) ? REDDO2D_READ : REDDO2D_RANGE;
}

// the text `text` of a map of Ruby as the map of a game into s_made: the answer
static unsigned int ruby_converted(const char *text)
{
    PlatformText made;
    platform_text_begun(&made, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const Reddo2dAtlasConvertCfg cfg = {.text = text,
                                        .length = length_of(text),
                                        .image = "a.game.png",
                                        .sized = ruby_sized,
                                        .file = ruby_loaded,
                                        .pixels = image_loaded,
                                        .page_put = page_taken,
                                        .text_out = &made,
                                        .owner = g_view_owner,
                                        .line_out = &s_line};
    const unsigned int answer = reddo2d_map_rpgmaker_converted(&cfg);
    text_kept(&made, s_made);
    return answer;
}

static void ruby_checked(void)
{
    // the cells of VX Ace: the tile 1 on the ground, and in the fourth layer the shadow 5 with the region 2
    check_that((ruby_converted("format ruby 4.8 strings utf8\nvalue object RPG::Map tileset_id 1 width 2 height 1 :\n"
                               "  data table Table 2 1 4 :\n    1 2\n    0 0\n    0 0\n    517 0\n  end\n"
                               "  events hash :\n    key 4 object RPG::Event id 4 name utf8 \"Door\" x 1 y 0\n  end\n"
                               "end\n") == REDDO2D_READ) &&
                   has(s_made, "width 2 height 1 tilewidth 32 tileheight 32"),
               "a map of VX Ace gives a map");
    check_that(has(s_made, "name \"layer 1\" width 2 height 1 :\n    data encoding csv :\n      1 2\n") &&
                   has(s_made, "name \"shadow\" width 2 height 1 :\n    data encoding csv :\n      3 0\n") &&
                   has(s_made, "        property name region_2 type bool value true\n") &&
                   has(s_made, "    object id 4 name \"Door\" x 32 y 0 width 32 height 32\n"),
               "its fourth layer has the shadow and the region, and a name can have an encoding");
    // a map of VX Ace with a cell for each of its 63 regions
    static char text[2048];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, "format ruby 4.8 strings utf8\nvalue object RPG::Map tileset_id 1 width 63 height 1 :\n"
                         "  data table Table 63 1 4 :\n");
    for (unsigned int at = 0u; at < (63u * 4u); at += 1u)
    {
        const unsigned int region = (at < (63u * 3u)) ? 0u : (at - (63u * 3u) + 1u);
        mmgr_line_put(&line, ((at % 63u) == 0u) ? "   " : "");
        mmgr_line_ch(&line, ' ');
        mmgr_line_decimal(&line, (at < 63u) ? 1u : (region * 256u), 1u);
        mmgr_line_put(&line, ((at % 63u) == 62u) ? "\n" : "");
    }
    mmgr_line_put(&line, "  end\n  events hash :\n  end\nend\n");
    check_that((mmgr_line_finish(&line) != 0u) && (ruby_converted(text) == REDDO2D_READ) &&
                   has(s_made, "property name region_1 type bool value true\n") &&
                   has(s_made, "property name region_32 type bool value true\n") &&
                   has(s_made, "property name region_63 type bool value true\n") && has(s_made, "name \"region\""),
               "a map keeps each of its regions past 32 of them");
    // the cells of XP: the sea, then a tile with a priority over an open one, then a closed one over that
    check_that((ruby_converted(
                    "format ruby 4.8 strings bare\nvalue object RPG::Map :\n  tileset_id 1\n"
                    "  data with :\n    item table Table 3 1 3 :\n      95 384 384\n      0 385 386\n      0 0 0\n"
                    "    end\n    changed true\n  end\n  events hash :\n    key 2 object RPG::Event :\n"
                    "      name \"Boat\"\n      y 0\n      x 2\n      id 2\n    end\n  end\nend\n") == REDDO2D_READ) &&
                   has(s_made, "        frame tileid 0 duration 375\n        frame tileid 1 duration 375\n      end\n"),
               "a map of XP gives a map, and its autotile has the pictures of its image");
    check_that(has(s_made, "name \"layer 1\" width 3 height 1 :\n    data encoding csv :\n      1 3 3\n") &&
                   has(s_made, "name \"layer 2\" width 3 height 1 :\n    data encoding csv :\n      0 0 5\n") &&
                   has(s_made, "name \"over 2 priority 1\" width 3 height 1 :\n    properties :\n"
                               "      property name tilemap_mode value individual\n"
                               "      property name sort_offset_y type int value 0\n    end\n"
                               "    data encoding csv :\n      0 4 0\n"),
               "a tile of XP with a priority draws among the instances, at the foot of its cell");
    check_that(has(s_made, "        property name no_left type bool value true\n"
                           "        property name terrain_3 type bool value true\n") &&
                   has(s_made, "        property name solid type bool value true\n") &&
                   has(s_made, "    object id 2 name \"Boat\" x 64 y 0 width 32 height 32\n"),
               "a tile with a priority closes its side, and the tile below it opens the others");
    check_that(ruby_converted("format ruby 4.8 strings utf8\nvalue object RPG::Map tileset_id 7 :\n"
                              "  data table Table 1 1 4 :\n    1\n    0\n    0\n    0\n  end\nend\n") ==
                   REDDO2D_NO_IMAGE,
               "a map of Ruby with no tileset is a refusal");
    check_that((ruby_converted("format ruby 4.8 strings utf8\nvalue list :\n  item 1\nend\n") == REDDO2D_READ) &&
                   (s_made[0] == '\0'),
               "another file of Ruby gives no map");
}

// ---- the maps of 2000 and 2003 ----

// The database beside a map of 2000. The first part of the lower layer has no open side, and the seventh is a wall. The
// first tile of the upper layer goes over the characters, and the second one is a counter that is open at its foot
// alone
static int database_loaded(void *context, const char *path, char **bytes, embed_word *size)
{
    static const char s_database[] =
        "format lcf\nDatabase :\n  chipsets :\n    Chipset 2 name \"a\" chipset_name \"land\" :\n"
        "      terrain_data :\n        7 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 1 300\n      end\n"
        "      passable_data_lower :\n        0 15 15 15 15 15 32\n      end\n"
        "      passable_data_upper :\n        31 65\n      end\n"
        "      animation_type 1\n      animation_speed 1\n    end\n  end\nend\n";
    PlatformText file;
    (void)context;
    platform_text_begun(&file, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_lcf_text.exported, Reddo2dLcfTextCfg, .text = s_database, .length = length_of(s_database),
                   .text_out = &file, .owner = g_view_owner, .line_out = &s_line);
    // the file is below CHECK_TEXT
    *size = (answer == REDDO2D_READ) ? (embed_word)platform_text_size(&file) : 0u;
    *bytes = (*size != 0u) ? (char *)g_platform_guard->temporary_buf_alloc(*size, g_view_owner) : EMBED_NULL;
    const int read = (*bytes != EMBED_NULL) && platform_text_read(&file, 0ULL, *bytes, *size);
    platform_text_ended(&file);
    return read && same(path, "RPG_RT.ldb");
}

// the chipset of the check. It is `keyed` of atlas_convert.h
static int chipset_loaded(void *context, const char *path, Raster *raster)
{
    return same(path, "ChipSet/land") && image_loaded(context, path, raster);
}

// the image of a map of 2000, 32 tiles of 16 pixels across. It is `page_put` of atlas_convert.h
static unsigned int chipset_page(void *context, const Raster *page)
{
    (void)context;
    return ((page->width == 512u) && (page->height == 16u)) ? REDDO2D_READ : REDDO2D_RANGE;
}

// the text `text` of a map of 2000 as the map of a game into s_made: the answer
static unsigned int chipset_converted(const char *text)
{
    PlatformText made;
    platform_text_begun(&made, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const Reddo2dAtlasConvertCfg cfg = {.text = text,
                                        .length = length_of(text),
                                        .image = "a.game.png",
                                        .file = database_loaded,
                                        .keyed = chipset_loaded,
                                        .page_put = chipset_page,
                                        .text_out = &made,
                                        .owner = g_view_owner,
                                        .line_out = &s_line};
    const unsigned int answer = reddo2d_map_rpgmaker_converted(&cfg);
    text_kept(&made, s_made);
    return answer;
}

static void chipset_checked(void)
{
    // the cells: water, a tile with four pictures, the front of a wall, and a plain tile under a counter
    check_that(
        (chipset_converted("format lcf\nMap chipset_id 2 width 4 height 1 :\n  lower_layer :\n    0 3000 4020 5000\n"
                           "  end\n  upper_layer :\n    10000 10000 10000 10001\n  end\n  events :\n"
                           "    Event 3 name \"Ship\" x -1 y 2\n  end\nend\n") == REDDO2D_READ) &&
            has(s_made, "width 4 height 1 tilewidth 16 tileheight 16"),
        "a map of 2000 gives a map");
    check_that(has(s_made, "        frame tileid 0 duration 200\n        frame tileid 1 duration 200\n"
                           "        frame tileid 2 duration 200\n      end\n") &&
                   has(s_made, "        frame tileid 5 duration 100\n        frame tileid 6 duration 100\n      end\n"),
               "its water goes in a circle at the fast time, and the other tile has four pictures");
    check_that(has(s_made, "name \"layer 1\" width 4 height 1 :\n    data encoding csv :\n      1 4 8 9\n") &&
                   has(s_made, "name \"layer 2\" width 4 height 1 :\n    data encoding csv :\n      0 0 0 11\n") &&
                   has(s_made, "name \"over 2\" width 4 height 1 :\n    data encoding csv :\n      10 10 10 0\n"),
               "a tile over the characters goes over the events");
    check_that(has(s_made, "    data encoding csv :\n      13 12 12 14\n") &&
                   has(s_made, "        property name no_up type bool value true\n"
                               "        property name counter type bool value true\n") &&
                   has(s_made, "        property name terrain_7 type bool value true\n") &&
                   has(s_made, "        property name terrain_300 type bool value true\n"),
               "the front of a wall is open, and a terrain can have a number past 255");
    check_that(has(s_made, "    object id 3 name \"Ship\" x -16 y 32 width 16 height 16\n"),
               "an event can stand outside the map");
    check_that(chipset_converted("format lcf\nMap chipset_id 9 :\n  lower_layer :\n    0\n  end\nend\n") ==
                   REDDO2D_NO_IMAGE,
               "a map with no chipset is a refusal");
}

static void chipset_tiles_checked(void)
{
    RpgmakerPart parts[RPGMAKER_PARTS];
    check_that((rpgmaker_chip_tile(0u, 0) == 1u) && (rpgmaker_chip_tile(3150u, 0) == 0u) &&
                   (rpgmaker_chip_tile(5143u, 0) == 5144u) && (rpgmaker_chip_tile(5144u, 0) == 0u) &&
                   (rpgmaker_chip_tile(10143u, 1) == 6144u) && (rpgmaker_chip_tile(5000u, 1) == 0u),
               "each number of a tile of 2000 has its place, and another one is no tile");
    check_that((rpgmaker_chip_part(1u) == 0u) && (rpgmaker_chip_part(3101u) == 5u) &&
                   (rpgmaker_chip_part(4551u) == 17u) && (rpgmaker_chip_part(5144u) == 161u) &&
                   (rpgmaker_chip_part(6144u) == 305u) && (rpgmaker_chip_part(0u) > 305u),
               "each tile has its part of the database");
    // the second shore with the shape 46, which is an outer corner in each quarter
    check_that((rpgmaker_chip_parts(1047u, 1u, parts) == 4u) && (parts[0].from_x == 16u) && (parts[0].from_y == 0u) &&
                   (parts[3].from_x == 18u) && (parts[3].from_y == 2u),
               "a shore has its corners in the first row");
    // deep water in the first quarter alone
    check_that((rpgmaker_chip_parts(51u, 2u, parts) == 4u) && (parts[0].from_x == 8u) && (parts[0].from_y == 20u) &&
                   (parts[1].from_x == 10u) && (parts[1].from_y == 16u),
               "a bit of a tile of water makes its quarter deep");
    check_that((rpgmaker_chip_parts(4550u, 0u, parts) == 4u) && (parts[0].from_x == 24u) && (parts[0].from_y == 48u),
               "the last shape of an autotile is the tile alone");
}

static void vx_checked(void)
{
    // The first column is a wall. At its right are the ground of A2, a tile of A5, and a tile of the first row of A5
    check_that((ruby_converted("format ruby 4.8 strings bare\nvalue object RPG::Map scroll_type 0 :\n"
                               "  data table Table 3 3 3 :\n    4352 2816 0\n    4352 1552 0\n    4352 1536 0\n"
                               "    3 1 0\n    4 0 0\n    0 0 0\n    0 0 2\n    0 0 0\n    0 0 0\n  end\nend\n") ==
                REDDO2D_READ) &&
                   has(s_made, "width 3 height 3 tilewidth 32 tileheight 32"),
               "a map of VX gives a map");
    check_that(
        has(s_made,
            "name \"shadow\" width 3 height 3 :\n    data encoding csv :\n      0 9 0\n      0 9 0\n      0 0 0\n"),
        "a wall casts a shadow on the ground at its right, and not on the first rows of A5");
    check_that(
        has(s_made,
            "        property name solid type bool value true\n        property name no_boat type bool value true\n"),
        "one mark of VX closes each side, and another one stops a boat");
    // the counter stands in the second layer, where VX does not read it, and the bush stands there too
    check_that(has(s_made, "property name bush ") && !has(s_made, "property name counter ") &&
                   has(s_made, "name \"over 3\" width 3 height 3 :\n    data encoding csv :\n      0 0 2\n"),
               "VX reads a bush in the second layer and a counter in the first one alone");
    // a table of the first layer over a wall, and one of the second layer over another table
    check_that(
        (ruby_converted("format ruby 4.8 strings bare\nvalue object RPG::Map scroll_type 0 :\n"
                        "  data table Table 2 2 3 :\n    3198 0\n    4352 0\n"
                        "    0 3198\n    0 3582\n    0 0\n    0 0\n  end\nend\n") == REDDO2D_READ) &&
            has(s_made, "name \"table edge 1\" width 2 height 2 :\n    data encoding csv :\n      0 0\n      ") &&
            has(s_made, "name \"table edge 2\" width 2 height 2 :\n    data encoding csv :\n      0 0\n      0 "),
        "a table of VX draws its edge from each of the two layers, over a wall and over another table");
    RpgmakerPart parts[RPGMAKER_PARTS];
    check_that((rpgmaker_edge_parts(3152u, 1, parts) == 0u) && (rpgmaker_edge_parts(3152u, 0, parts) == 2u) &&
                   (rpgmaker_edge_parts(3152u + 4u, 1, parts) == 1u) && (parts[0].x == 2u),
               "a table that goes on in the cell below has no legs, and one can have legs at its right alone");
    check_that(!rpgmaker_tile_shaded(2816u + (6u * 48u)) && rpgmaker_tile_shaded(2816u + (7u * 48u)) &&
                   rpgmaker_tile_table(2816u + (7u * 48u)) && !rpgmaker_tile_table(2816u) &&
                   rpgmaker_tile_wall(5888u) && !rpgmaker_tile_wall(4351u),
               "the last column of A2 has the tables, and the one before it takes no shadow");
}

static void xp_tiles_checked(void)
{
    RpgmakerPart parts[RPGMAKER_PARTS];
    check_that((rpgmaker_xp_image(47u) == RPGMAKER_IMAGES) && (rpgmaker_xp_image(48u) == 0u) &&
                   (rpgmaker_xp_image(383u) == 6u) && (rpgmaker_xp_image(384u) == RPGMAKER_XP_TILESET) &&
                   (rpgmaker_xp_image(8192u) == RPGMAKER_IMAGES),
               "a tile of XP is in the image of its number");
    // the shape 47 is a tile alone, and the shape 0 is the middle of the block
    check_that((rpgmaker_xp_parts(95u, 1u, 0, parts) == 4u) && (parts[0].from_x == 12u) && (parts[0].from_y == 0u) &&
                   (rpgmaker_xp_parts(48u, 0u, 0, parts) == 4u) && (parts[3].from_x == 6u) && (parts[3].from_y == 10u),
               "an autotile of XP takes its quarters from its block");
    check_that((rpgmaker_xp_parts(48u, 3u, 1, parts) == 1u) && (parts[0].from_x == 12u) &&
                   (rpgmaker_xp_parts(393u, 0u, 0, parts) == 1u) && (parts[0].from_x == 4u) && (parts[0].from_y == 4u),
               "a small autotile and another tile are one part");
}

static void tiles_checked(void)
{
    RpgmakerPart parts[RPGMAKER_PARTS];
    check_that((rpgmaker_tile_image(0u) == RPGMAKER_IMAGES) && (rpgmaker_tile_image(1u) == 5u) &&
                   (rpgmaker_tile_image(1100u) == RPGMAKER_IMAGES) && (rpgmaker_tile_image(1536u) == 4u) &&
                   (rpgmaker_tile_image(8192u) == RPGMAKER_IMAGES),
               "a tile is in the image of its number");
    check_that((rpgmaker_tile_image(4352u + 15u) == RPGMAKER_IMAGE_A3) &&
                   (rpgmaker_tile_image(4352u + 16u) == RPGMAKER_IMAGES),
               "a wall has 16 shapes");
    check_that((rpgmaker_tile_steps(2048u) == 4u) && (rpgmaker_tile_steps(2048u + 96u) == 1u) &&
                   (rpgmaker_tile_steps(2048u + 240u) == 3u) && (rpgmaker_tile_pictures(2048u) == 3u),
               "water goes over four steps, a waterfall over three, and the kinds 2 and 3 stand still");
    // the shape 46 of a floor: its lowest quarters are (0, 5) and (3, 5)
    check_that((rpgmaker_tile_parts(2816u + 46u, 0u, 1, parts) == 6u) && (parts[2].from_y == 6u) &&
                   (parts[2].height == 2u) && (parts[3].from_y == 10u) && (parts[3].y == 3u) && (parts[3].height == 1u),
               "a table draws its legs under its front");
    check_that((rpgmaker_edge_parts(2816u + 46u, 0, parts) == 2u) && (parts[0].from_y == 11u) && (parts[0].y == 0u) &&
                   (parts[1].x == 2u) && (rpgmaker_edge_parts(1536u, 0, parts) == 0u),
               "the edge of a table goes to the top of the cell below it");
}

#define CHECK_HEAD "{\n\"encounterList\":[],\"height\":1,\"note\":\"\",\"scrollType\":0,\"tilesetId\":"
#define CHECK_EVENTS                                                                                                   \
    "\"events\":[\nnull,\n{\"id\":1,\"name\":\"Door\",\"note\":\"\",\"pages\":[],\"x\":2,\"y\":0}\n]\n}"

static void maps_checked(void)
{
    static Reddo2dMap s_map;
    // the tiles 2, 3 and 0, then water in the last cell. The shadow has the bits 1 and 4, and a high bit that is none
    check_that(converted(CHECK_HEAD "1,\"width\":4,\n\"data\":[2,3,0,2048,1,0,0,0,0,0,0,0,0,0,0,0,1073741829,0,0,0,0,0,"
                                    "7,0],\n" CHECK_EVENTS) == REDDO2D_READ,
               "a map of RPG Maker gives a map");
    check_that(has(s_made,
                   "map version 1.10 orientation orthogonal renderorder right-down width 4 height 1 tilewidth 4 "
                   "tileheight 4 infinite 0 :\n") &&
                   has(s_made, "    image source \"a.game.png\" width 128 height 4\n"),
               "the side of a tile comes from the system file");
    check_that(has(s_made, "        frame tileid 3 duration 500\n        frame tileid 4 duration 500\n"
                           "        frame tileid 5 duration 500\n        frame tileid 4 duration 500\n"),
               "water has its three pictures, there and back");
    check_that(has(s_made, "name \"layer 1\" width 4 height 1 :\n    data encoding csv :\n      2 0 0 4\n") &&
                   has(s_made, "name \"layer 2\" width 4 height 1 :\n    data encoding csv :\n      1 0 0 0\n") &&
                   has(s_made, "name \"over 1\" width 4 height 1 :\n    data encoding csv :\n      0 3 0 0\n") &&
                   !has(s_made, "over 2"),
               "a tile with a star goes over the events");
    check_that(has(s_made, "    object id 1 name \"Door\" x 8 y 0 width 4 height 4\n"), "an event is an object");
    check_that(has(s_made, "        property name solid type bool value true\n") &&
                   has(s_made, "        property name region_7 type bool value true\n") &&
                   has(s_made, "name \"passage\" width 4 height 1 visible 0 :\n"),
               "a cell has its passage and its region");
    // the tile 2 of B begins at 8 pixels, and the first quarter of the shape 0 of the water at (4, 8)
    check_that((s_page[4] == FORMATS_RGB(8u, 0u, 2u)) && (s_page[12] == FORMATS_RGB(4u, 8u, 1u)) &&
                   (s_page[16] == FORMATS_RGB(12u, 8u, 1u)),
               "the image has the tiles, and each picture of the water");
    check_that((s_page[24] == RGBA(0u, 0u, 0u, 128u)) && (s_page[26] == 0u) &&
                   (s_page[(2u * CHECK_WIDTH) + 24u] == RGBA(0u, 0u, 0u, 128u)),
               "a shadow covers the quarters of its bits");
    check_that(EMBED_CALL(reddo2d_map.read, Reddo2dMapCfg, .text = s_made, .length = length_of(s_made), .map = &s_map,
                          .owner = g_view_owner, .line_out = &s_line) == REDDO2D_READ,
               "a game reads that map");
    EMBED_CALL(reddo2d_map.ended, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner);
}

static void refusals_checked(void)
{
    check_that(converted(CHECK_HEAD "2,\"width\":1,\n\"data\":[2048,0,0,0,0,0],\n" CHECK_EVENTS) == REDDO2D_NO_IMAGE,
               "a map whose image is not there is a refusal");
    check_that(converted(CHECK_HEAD "9,\"width\":1,\n\"data\":[2048,0,0,0,0,0],\n" CHECK_EVENTS) == REDDO2D_NO_IMAGE,
               "so is a map with no tileset");
    check_that((converted(CHECK_HEAD "1,\"width\":0,\n\"data\":[],\n" CHECK_EVENTS) == REDDO2D_READ) &&
                   (s_made[0] == '\0'),
               "a map with no cell gives no map");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    tiles_checked();
    maps_checked();
    xp_tiles_checked();
    chipset_tiles_checked();
    ruby_checked();
    vx_checked();
    chipset_checked();
    refusals_checked();
    return check_ended();
}

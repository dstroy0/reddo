// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_convert_rpgmaker_test.c: the check of a map of RPG Maker as a map for a game. First come the parts of the tiles.
// Then a small map gives its layers, its flags, its water, its events and its image. Last are the refusals
#include "../../../../../../includes/reddo/reddo2d/atlas_convert.h"
#include "../../../../../../includes/reddo/reddo2d/json_text.h"
#include "../../../../../../includes/reddo/reddo2d/map.h"
#include "../../../../../../includes/reddo/reddo2d/rpgmaker_tiles.h"
#include "../../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "platform/platform.h"

#define CHECK_TEXT 16384u
// the image of the check: 32 tiles of 4 pixels across, and one row of them
#define CHECK_WIDTH 128u
#define CHECK_HEIGHT 4u
static char s_text[CHECK_TEXT];
static char s_made[CHECK_TEXT];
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
    check_that((rpgmaker_edge_parts(2816u + 46u, parts) == 2u) && (parts[0].from_y == 11u) && (parts[0].y == 0u) &&
                   (parts[1].x == 2u) && (rpgmaker_edge_parts(1536u, parts) == 0u),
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
    refusals_checked();
    return check_ended();
}

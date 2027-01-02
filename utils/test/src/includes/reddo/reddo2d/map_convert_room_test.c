// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_convert_room_test.c: the check of a room of GameMaker as a map of Tiled. The files of the project come from a
// table of the check. The room has a background with a sprite and one with a color. An instance has a turn and a
// scale, and a layer has each turn and flip of a tile.
//
// For a tile, the check moves the four corners of a picture as the runtime of GameMaker does, and then as Tiled does.
// The two must show the same corners. Then come the ids of GameMaker 2.0, and a project whose files are not there
#include "../../../../../../includes/reddo/reddo2d/json_text.h"
#include "../../../../../../includes/reddo/reddo2d/map.h"
#include "../../../../../../includes/reddo/reddo2d/map_convert.h"
#include "../../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform.h"

// the bytes of a text of the check at most
#define CHECK_TEXT 32768u
static char s_map[CHECK_TEXT];
static char s_notes[CHECK_TEXT];
static char s_name[REDDO2D_CHAIN_BYTES];
static unsigned int s_line;
static unsigned int s_count;

// a file of the project of the check, as a text of reddo whose export is that file
typedef struct
{
    const char *path;
    const char *text;
} CheckFile;

static const char s_room[] =
    "format gamemaker2024\n"
    "map name start parent folders/Rooms.yy height 20 width 32 :\n"
    "  objectgroup name Instances :\n"
    "    object name inst_1 object obj_hero x 8.0 y 16.5\n"
    "    object name inst_2 object obj_door colour 4278190335 rotation 90.0 scalex 2.0 x 4.0 y 2.0\n"
    "  end\n"
    "  layer name Tiles visible false x 3 y 4 height 2 width 4 tileset walls :\n"
    "    data.packed :\n"
    "      5 268435461 536870917 805306373\n"
    "      1073741829 1342177285 1610612741 1879048197\n"
    "    end\n"
    "  end\n"
    "  imagelayer name Sky image spr_sky htiled true\n"
    "  imagelayer name Ground colour 4281348096\n"
    "end\n";

static const CheckFile s_files[] = {
    {"tilesets/walls/walls.yy", "format gamemaker2024\ntileset name walls parent folders/Tiles.yy image spr_walls "
                                "tilehsep 1 tilevsep 1 tilexoff 2 tileyoff 2 tileheight 8 tilewidth 8 tilecount 8\n"},
    {"sprites/spr_walls/spr_walls.yy", "format gamemaker2024\nsprite name spr_walls parent folders/S.yy height 20 "
                                       "width 38 :\n  frame name wall-1\nend\n"},
    {"sprites/spr_sky/spr_sky.yy",
     "format gamemaker2024\nsprite name spr_sky parent folders/S.yy height 64 width 48 :\n  frame name sky-1\nend\n"}};

// the bytes of `text` into `out` of CHECK_TEXT bytes with a 0 after them, and then the end of `text`
static void text_kept(PlatformText *text, char *out)
{
    const unsigned long long size = platform_text_size(text);
    const unsigned long long kept = (size < CHECK_TEXT) ? size : 0ULL;
    const int whole = platform_text_read(text, 0ULL, out, kept);
    out[whole ? kept : 0ULL] = '\0';
    platform_text_ended(text);
}

static unsigned int length_of(const char *text)
{
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = CHECK_TEXT);
}

static int same(const char *one, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = one, .other = other, .cap = CHECK_TEXT) != 0;
}

static int holds(const char *text, const char *part)
{
    return EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = text, .cap = length_of(text), .other = part,
                      .other_len = length_of(part), .other_cap = length_of(part)) != 0;
}

// the `size` bytes at `from` as a cell of the caller, as a read of a file gives it
static int file_given(const char *from, embed_word size, char **bytes, embed_word *size_out)
{
    char *const cell = (char *)g_platform_guard->temporary_buf_alloc(size, g_view_owner);
    if (cell == EMBED_NULL)
    {
        return 0;
    }
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = cell, .src = from, .bytes = size);
    *bytes = cell;
    *size_out = size;
    return 1;
}

// the file at `path` of the project of the check, made from its text
static int project_file(void *context, const char *path, char **bytes, embed_word *size)
{
    static char s_made[CHECK_TEXT];
    (void)context;
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_files) / EMBED_SIZEOF(s_files[0])); at += 1u)
    {
        if (same(s_files[at].path, path))
        {
            PlatformText file;
            unsigned int root = 0u;
            unsigned int line = 0u;
            platform_text_begun(&file, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
            const unsigned int answer =
                EMBED_CALL(reddo2d_json_text.exported, Reddo2dJsonTextCfg, .text = s_files[at].text,
                           .length = length_of(s_files[at].text), .program = REDDO2D_JSON_GAMEMAKER, .text_out = &file,
                           .owner = g_view_owner, .root_out = &root, .line_out = &line);
            text_kept(&file, s_made);
            return (answer == REDDO2D_READ) && file_given(s_made, length_of(s_made), bytes, size);
        }
    }
    return 0;
}

// the project file of a project of GameMaker 2.0, with the path of each id
static int early_file(void *context, const char *path, char **bytes, embed_word *size)
{
    static const char s_project[] =
        "{\"resources\": [{\n\"Key\": \"0b-1\",\n\"Value\": {\n\"id\": \"77\",\n"
        "\"resourcePath\": \"objects\\\\obj_gun\\\\obj_gun.yy\",\n\"resourceType\": \"GMObject\"}}]}";
    (void)context;
    return (path[0] == '\0') && file_given(s_project, EMBED_SIZEOF(s_project) - 1u, bytes, size);
}

// the room `text` as a map text into s_map, with its files from `file`: the answer
static unsigned int converted(const char *text, int (*file)(void *, const char *, char **, embed_word *))
{
    PlatformText map;
    PlatformText notes;
    platform_text_begun(&map, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    platform_text_begun(&notes, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_map_convert.level, Reddo2dMapConvertCfg, .file = file, .before = "../../", .text = text,
                   .length = length_of(text), .text_out = &map, .notes_out = &notes, .name_out = s_name,
                   .count_out = &s_count, .owner = g_view_owner, .line_out = &s_line);
    text_kept(&notes, s_notes);
    text_kept(&map, s_map);
    return answer;
}

static void room_checked(void)
{
    const int read = converted(s_room, project_file) == REDDO2D_READ;
    check_that(read && same(s_name, "start") && (s_count == 1u) && (s_notes[0] != '\0'), "a room is one level");
    check_that(holds(s_map,
                     "map version 1.10 orientation orthogonal renderorder right-down width 4 height 3 tilewidth 8 "
                     "tileheight 8 infinite 0 backgroundcolor \"#003030\" :\n") &&
                   holds(s_notes, "start: the size of the room goes up to a whole tile"),
               read ? "the map has the tiles of the room, and the color of its ground" : s_notes);
    check_that(holds(s_map, "  tileset firstgid 1 name \"walls\" tilewidth 8 tileheight 8 spacing 1 margin 2 tilecount "
                            "8 columns 4 :\n    image source \"../../sprites/spr_walls/wall-1.png\" width 38 height "
                            "20\n  end\n"),
               "a tileset has the image of its sprite, and its columns from the size of that");
    check_that(holds(s_map, "  imagelayer id 1 name \"Ground\" :\n") &&
                   holds(s_map, "  imagelayer id 2 name \"Sky\" repeatx 1 :\n") &&
                   holds(s_map, "    end\n    image source \"../../sprites/spr_sky/sky-1.png\" width 48 height 64\n") &&
                   holds(s_map, "  layer id 3 name \"Tiles\" width 4 height 3 visible 0 offsetx 3 offsety 4 :\n"),
               "the lowest layer goes first, and a layer has the size of the map");
    check_that(holds(s_map, "    object id 1 name \"inst_1\" type \"obj_hero\" x 8 y 16.5\n    object id 2 name "
                            "\"inst_2\" type \"obj_door\" x 4 y 2 rotation -90 :\n      properties :\n        property "
                            "name scalex type float value 2\n        property name colour type color value "
                            "\"#ffff0000\"\n      end\n    end\n"),
               "an instance has its object as its type, and its scale and color as properties");
}

// The corners `corner` of a picture, by rows from the top left, moved by `order`
static void corners_moved(unsigned int *corner, const unsigned int *order)
{
    const unsigned int was[4] = {corner[0], corner[1], corner[2], corner[3]};
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        corner[at] = was[order[at]];
    }
}

// each of the 8 turns and flips of a tile, which a game reads from the text of the room
static void turns_checked(void)
{
    static const unsigned int s_across[4] = {1u, 0u, 3u, 2u};
    static const unsigned int s_down[4] = {2u, 3u, 0u, 1u};
    static const unsigned int s_turn[4] = {2u, 0u, 3u, 1u};
    static const unsigned int s_diagonal[4] = {0u, 2u, 1u, 3u};
    static Reddo2dMap s_read;
    const int converts = converted(s_room, project_file) == REDDO2D_READ;
    const unsigned int answer = EMBED_CALL(reddo2d_map.read, Reddo2dMapCfg, .text = s_map, .length = length_of(s_map),
                                           .map = &s_read, .owner = g_view_owner, .line_out = &s_line);
    int turned = converts && (answer == REDDO2D_READ) && (s_read.width == 4u) && (s_read.height == 3u);
    for (unsigned int tile = 0u; turned && (tile < 8u); tile += 1u)
    {
        const embed_u32 gid = s_read.gids[tile];
        unsigned int theirs[4] = {0u, 1u, 2u, 3u};
        unsigned int own[4] = {0u, 1u, 2u, 3u};
        // the bits of the tile are its place: a flip across, one down, and then a turn
        if ((tile & 1u) != 0u)
        {
            corners_moved(theirs, s_across);
        }
        if ((tile & 2u) != 0u)
        {
            corners_moved(theirs, s_down);
        }
        if ((tile & 4u) != 0u)
        {
            corners_moved(theirs, s_turn);
        }
        if ((gid & REDDO2D_MAP_FLIP_DIAGONAL) != 0u)
        {
            corners_moved(own, s_diagonal);
        }
        if ((gid & REDDO2D_MAP_FLIP_ACROSS) != 0u)
        {
            corners_moved(own, s_across);
        }
        if ((gid & REDDO2D_MAP_FLIP_DOWN) != 0u)
        {
            corners_moved(own, s_down);
        }
        turned = ((gid & REDDO2D_MAP_GID) == 6u) &&
                 (EMBED_CALL(memor.cmp, MemoriaCfg, .src = theirs, .other = own, .bytes = EMBED_SIZEOF(own)) == 0);
    }
    check_that(turned, "each turn and flip of a tile shows the same corners in Tiled");
    check_that((answer == REDDO2D_READ) && (s_read.gids[8] == 0u) && (s_read.objects_count == 2u),
               "the row that the layer does not have is empty");
    if (answer == REDDO2D_READ)
    {
        EMBED_CALL(reddo2d_map.ended, Reddo2dMapCfg, .map = &s_read, .owner = g_view_owner);
    }
}

static void projects_checked(void)
{
    static const char s_early[] =
        "format gamemaker2\n"
        "map name old id r-1 orders [] physicsSettings.id p roomSettings.id s height 64 width "
        "64 viewSettings.id v :\n"
        "  objectgroup name Instances id l-1 :\n"
        "    object name inst_1 id i-1 object 0b-1 x 1 y 2\n"
        "    object name inst_2 id i-2 object 0b-9 x 3 y 4\n"
        "  end\n"
        "end\n";
    const int read = converted(s_early, early_file) == REDDO2D_READ;
    check_that(read && holds(s_map, "name \"inst_1\" type \"obj_gun\" x 1 y 2 :\n"),
               "an id of GameMaker 2.0 has its name from the project file");
    check_that(read && holds(s_map, "name \"inst_2\" type \"0b-9\" x 3 y 4 :\n"), "an id that is not there stays");
    check_that((converted(s_room, EMBED_NULL) == REDDO2D_READ) && !holds(s_map, "tileset firstgid") &&
                   holds(s_map, "property name \"gamemaker.image\" value \"spr_sky\"\n") &&
                   holds(s_notes, "walls: a tileset that is not in the project stays out") &&
                   holds(s_notes, "Tiles: a layer with another tile size than the map, or with no tileset"),
               "a room with no project has its instances, and a note for each other thing");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    room_checked();
    turns_checked();
    projects_checked();
    return check_ended();
}

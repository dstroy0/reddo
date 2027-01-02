// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_room_test.c: the check of a map of Tiled as a room of GameMaker. The map has a layer with two tilesets and with
// each turn and flip of a tile. It has two objects of one name, an object with no type, and a background.
//
// The text of the room must read as a file of GameMaker (json_text.h). Last are the refusals
#include "../../../../../../includes/reddo/reddo2d/json_text.h"
#include "../../../../../../includes/reddo/reddo2d/map_room.h"
#include "../../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "platform/platform.h"

// the bytes of a text of the check at most
#define CHECK_TEXT 32768u
static char s_room[CHECK_TEXT];
static char s_file[CHECK_TEXT];
static char s_notes[CHECK_TEXT];
static unsigned int s_line;

// The first 8 gids are the tile 5 of the first tileset with each turn and flip of GameMaker. They are in the order of
// its bits, a flip across, one down, and a turn. They are those that map_convert_room_test.c proves by the corners of
// the tile
static const char s_map[] =
    "map version 1.10 orientation orthogonal width 4 height 3 tilewidth 8 tileheight 8 infinite 0 backgroundcolor "
    "#102030 :\n"
    "  tileset firstgid 1 name walls tilewidth 8 tileheight 8 tilecount 8 columns 4 :\n"
    "    image source walls.png width 32 height 16\n"
    "    tile id 2 :\n"
    "      objectgroup :\n"
    "        object id 1 x 0 y 0\n"
    "      end\n"
    "    end\n"
    "  end\n"
    "  tileset firstgid 9 source sets/trees.tsx\n"
    "  imagelayer id 1 name Sky repeatx 1 tintcolor #80ff0000 :\n"
    "    image source ../../sprites/spr_sky/sky-1.png width 48 height 64\n"
    "  end\n"
    "  layer id 2 name Ground width 4 height 3 visible 0 offsetx 3 offsety 4 :\n"
    "    data encoding csv :\n"
    "      6 2147483654 1073741830 3221225478\n"
    "      2684354566 3758096390 536870918 1610612742\n"
    "      1 0 9 11\n"
    "    end\n"
    "  end\n"
    "  objectgroup id 3 name \"Things &lt;1&gt; &amp; \\more\" :\n"
    "    object id 7 name hero type obj_hero x 8 y 16.5\n"
    "    object id 8 name hero type obj_hero x 1 y 2 rotation -90 :\n"
    "      properties :\n"
    "        property name scalex type float value 2\n"
    "        property name colour type color value #ffff0000\n"
    "        property name hp type int value 3\n"
    "      end\n"
    "    end\n"
    "    object id 9 name box x 1 y 2\n"
    "  end\n"
    "end\n";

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

static int holds(const char *text, const char *part)
{
    return EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = text, .cap = length_of(text), .other = part,
                      .other_len = length_of(part), .other_cap = length_of(part)) != 0;
}

// the map text `text` as a room into s_room, with its notes into s_notes: the answer
static unsigned int put(const char *text)
{
    PlatformText room;
    PlatformText notes;
    platform_text_begun(&room, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    platform_text_begun(&notes, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_map_room.put, Reddo2dMapRoomCfg, .text = text, .length = length_of(text), .name = "start",
                   .text_out = &room, .notes_out = &notes, .owner = g_view_owner, .line_out = &s_line);
    text_kept(&notes, s_notes);
    text_kept(&room, s_room);
    return answer;
}

// an instance layer of a room has no place, and the offsets of the layer and of its group go into the instances
static void offsets_checked(void)
{
    const int read = put("map width 4 height 3 tilewidth 8 tileheight 8 :\n"
                         "  group id 1 name far offsetx 10 offsety 20 :\n"
                         "    objectgroup id 2 name Things offsetx 3 offsety 4 :\n"
                         "      object id 7 type obj_hero x 1 y 2\n"
                         "    end\n"
                         "  end\n"
                         "end\n") == REDDO2D_READ;
    const int moved = read && holds(s_room, "object \"obj_hero\" x 14.0 y 26.0\n");
    check_that(moved, moved ? "an instance has the offsets of its layer and of its group" : s_room);
}

static void room_checked(void)
{
    const int read = put(s_map) == REDDO2D_READ;
    check_that(read && holds(s_room, "map name \"start\" parent null viewSettings.clearViewBackground false "
                                     "height 24 width 32 :\n"),
               "a room has the size of its map in pixels");
    check_that(holds(s_room,
                     "  order name \"hero\"\n  order name inst_00000008\n  objectgroup name \"Things <1> &amp; "
                     "\\\\more\" depth 0 userdefinedDepth false :\n    object name \"hero\" object \"obj_hero\" "
                     "x 8.0 y 16.5\n    object name inst_00000008 object \"obj_hero\" rotation 90.0 x 1.0 y 2.0 "
                     "scalex 2.0 colour 4278190335\n  end\n"),
               read ? "an instance has its object, and the second one of a name has a name from its number" : s_notes);
    check_that(holds(s_notes, "27: a room has this property in the object of the instance") &&
                   holds(s_notes, "30: an object with no type stays out"),
               "a property and an object with no place in a room have a note with their line");
    check_that(holds(s_room,
                     "  layer name \"Ground_walls\" depth 100 userdefinedDepth false visible false x 3 y 4 height 3 "
                     "width 4 tileset \"walls\" :\n    data.packed :\n"
                     "      5 268435461 536870917 805306373\n"
                     "      1073741829 1342177285 1610612741 1879048197\n"
                     "      0 0 0 0\n    end\n  end\n"),
               "a tile has the bits of each turn and flip");
    check_that(
        holds(s_room, "  layer name \"Ground_trees\" depth 200 ") &&
            holds(s_room, "tileset \"trees\" :\n    data.packed :\n      0 0 0 0\n      0 0 0 0\n      0 0 0 2\n") &&
            holds(s_notes, "14: the first tile of a tileset is empty in GameMaker"),
        "a layer with two tilesets is two layers, and a first tile has a note");
    check_that(holds(s_room,
                     "  imagelayer name \"Sky\" depth 300 userdefinedDepth false htiled true stretch false image "
                     "\"spr_sky\" colour 2147483903\n  imagelayer name Background depth 400 stretch false colour "
                     "4281344016\n  view\n"),
               "a background has the sprite of its image, and the color of the map is the lowest one");
}

// the text of the room as the file of GameMaker
static void file_checked(void)
{
    PlatformText file;
    unsigned int root = 0u;
    unsigned int line = 0u;
    platform_text_begun(&file, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_json_text.exported, Reddo2dJsonTextCfg, .text = s_room, .length = length_of(s_room),
                   .program = REDDO2D_JSON_GAMEMAKER, .text_out = &file, .owner = g_view_owner, .root_out = &root,
                   .line_out = &line);
    text_kept(&file, s_file);
    check_that((answer == REDDO2D_READ) && (root == REDDO2D_JSON_MAP) &&
                   holds(s_file, "\"name\":\"Things <1> & \\\\more\"") &&
                   holds(s_file, "\"path\":\"rooms/start/start.yy\"") && holds(s_file, "\"TileCompressedData\":["),
               "the text of the room is a file of GameMaker");
}

// the refusal `answer` of the map text `text` at the line `line`
static void refusal_checked(const char *text, unsigned int answer, unsigned int line, const char *what)
{
    const unsigned int given = put(text);
    check_that((given == answer) && (s_line == line), what);
}

#define CHECK_HEAD "map width 1 height 1 tilewidth 8 tileheight 8"

static void refusals_checked(void)
{
    refusal_checked("tileset name a\n", REDDO2D_NO_HEAD, 1u, "a tileset is no room");
    refusal_checked("\n" CHECK_HEAD " orientation isometric\n", REDDO2D_UNKNOWN, 2u, "a room has square cells");
    refusal_checked(CHECK_HEAD " infinite 1\n", REDDO2D_UNKNOWN, 1u, "a room has a size");
    refusal_checked("map width 1\n", REDDO2D_NUMBER, 1u, "a map has the size of its tiles");
    refusal_checked(CHECK_HEAD " :\n  tileset firstgid 0 name a\nend\n", REDDO2D_NUMBER, 2u, "a gid is above 0");
    refusal_checked(CHECK_HEAD " :\n  tileset firstgid 1 name a\n  layer name b width 1 height 1 :\n    data :\n"
                               "      1x\n    end\n  end\nend\n",
                    REDDO2D_NUMBER, 3u, "a tile is a number");
    check_that((put(CHECK_HEAD "\n") == REDDO2D_READ) && holds(s_room, "height 8 width 8 :\n  view\n"),
               "a map with no layer is a room with its views");
}

// what stands past an end is no part of the map, and each has a note with its line
static void past_checked(void)
{
    const unsigned int answer =
        put("map version 1.10 orientation orthogonal width 2 height 1 tilewidth 16 tileheight 16 :\n"
            "  objectgroup id 1 name Things :\n  end stray\nend\ngroup id 2\n");
    check_that((answer == REDDO2D_READ) &&
                   holds(s_notes, "3: the words after an `end` are no part of the map: end stray\n") &&
                   holds(s_notes, "5: a line after the `end` of the map is no part of it: group id 2\n"),
               "the words after an end and a line after the root have a note");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    room_checked();
    file_checked();
    refusals_checked();
    past_checked();
    offsets_checked();
    return check_ended();
}

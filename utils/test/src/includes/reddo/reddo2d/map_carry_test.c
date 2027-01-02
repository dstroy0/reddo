// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_carry_test.c: the check of a room of GameMaker that goes to Tiled and back (map_carry.h). The room has a thing of
// each kind that Tiled does not have. They are a path, an effect, a creation order of its own, views, and an object
// with other members than its record.
//
// The file of the room that comes back must have each byte of the file that went. Then come maps with a change, whose
// change alone must be in the room
#include "../../../../../../includes/reddo/reddo2d/json_text.h"
#include "../../../../../../includes/reddo/reddo2d/map_convert.h"
#include "../../../../../../includes/reddo/reddo2d/map_room.h"
#include "../../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform_pool.h"

// the bytes of a text of the check at most
#define CHECK_TEXT 65536u
static char s_file[CHECK_TEXT];
static char s_again[CHECK_TEXT];
static char s_map[CHECK_TEXT];
static char s_back[CHECK_TEXT];
static char s_notes[CHECK_TEXT];
static char s_name[REDDO2D_CHAIN_BYTES];
static unsigned int s_count;
static unsigned int s_line;

// a file of the project of the check, as a text of reddo whose export is that file
typedef struct
{
    const char *path;
    const char *text;
} CheckFile;

static const char s_room[] =
    "format gamemaker2024\n"
    "map name start parent \"folders/A &amp; B.yy\" creationCodeFile \"${project_dir}/a.gml\" height 20 width 30 :\n"
    "  order name inst_2\n"
    "  order name inst_gone\n"
    "  order name inst_1\n"
    "  layerfolder name Top visible true depth 0 :\n"
    "    effectlayer name Leaves effectType _effect_leaves :\n"
    "      effectproperty name speed value \"0.5\"\n"
    "    end\n"
    "    pathlayer name Way depth 50 pathId null\n"
    "  end\n"
    "  assetlayer name Trees depth 100 :\n"
    "    graphic name graphic_1 image spr_tree x 100.5 y 60.25 rotation 33.0 scalex -1.5 scaley 0.75\n"
    "    graphic name graphic_2 image spr_tree x 3.1415927 y 0.0 headPosition 2.0 colour 2164260863\n"
    "    graphic name graphic_3 image spr_gone x 5.0 y 6.0\n"
    "    graphic name graphic_6 image spr_tree x 0.0 y 0.0 rotation 90.0 scalex 2.0\n"
    "    sequencegraphic name graphic_4 sequence seq_title x 7.0 y 8.0 rotation 5.0\n"
    "    graphic object resourceType GMRSpriteGraphic name graphic_5 x 9.0 y 10.0\n"
    "  end\n"
    "  objectgroup name Instances depth 200 gridx 8 :\n"
    "    object name inst_1 object obj_hero x 8.0 y 16.5 :\n"
    "      property object obj_hero propertyId object value \"1 &lt; 2\"\n"
    "    end\n"
    "    object name inst_2 object obj_door x 1234567.25 y 2.0\n"
    "  end\n"
    "  layer name Tiles depth 300 height 2 width 3 tileset walls :\n"
    "    data.packed :\n"
    "      0 -2147483648 5\n"
    "      -2147483648 0 268435461\n"
    "    end\n"
    "  end\n"
    "  layer name Odd depth 350 height 2 width 3 tileset walls :\n"
    "    data.packed :\n"
    "      1610612736 -2147483648 524293\n"
    "      -1879048192 0 268435461\n"
    "    end\n"
    "  end\n"
    "  layer name Gone depth 360 x 3 y 0.25 height 1 width 2 tileset nowhere :\n"
    "    data.packed :\n"
    "      1 2\n"
    "    end\n"
    "  end\n"
    "  layer name Void depth 400 height 1 width 2 tileset walls :\n"
    "    data.packed :\n"
    "      0 0\n"
    "    end\n"
    "  end\n"
    "  imagelayer name Sky depth 500 image spr_tree htiled true hspeed 2.0\n"
    "  imagelayer name Ground depth 600 colour 1078001664\n"
    "  view visible true wview 640\n"
    "  view\n"
    "end\n";

static const CheckFile s_files[] = {
    {"tilesets/walls/walls.yy",
     "format gamemaker2024\ntileset name walls parent folders/Tiles.yy image spr_walls tileheight 8 tilewidth 8 "
     "tilecount 8\n"},
    {"sprites/spr_walls/spr_walls.yy", "format gamemaker2024\nsprite name spr_walls parent folders/S.yy height 16 "
                                       "width 32 :\n  frame name wall-1\nend\n"},
    {"sprites/spr_tree/spr_tree.yy", "format gamemaker2024\nsprite name spr_tree parent folders/S.yy height 64 width "
                                     "48 sequence.xorigin 24 sequence.yorigin 60 :\n  frame name tree-1\nend\n"}};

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

static const char *place_of(const char *text, const char *part)
{
    return EMBED_CALL(cellul.find, CatenaFinitaCfg, .src = text, .cap = length_of(text), .other = part,
                      .other_len = length_of(part), .other_cap = length_of(part));
}

// the text `text` as the file of GameMaker into `out`: 1, or 0 for a refusal
static int exported(const char *text, char *out)
{
    PlatformText file;
    unsigned int root = 0u;
    platform_text_begun(&file, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_json_text.exported, Reddo2dJsonTextCfg, .text = text, .length = length_of(text),
                   .program = REDDO2D_JSON_GAMEMAKER, .text_out = &file, .owner = g_view_owner, .root_out = &root,
                   .line_out = &s_line);
    text_kept(&file, out);
    return answer == REDDO2D_READ;
}

// the file at `path` of the project of the check, made from its text
static int project_file(void *context, const char *path, char **bytes, embed_word *size)
{
    static char s_made[CHECK_TEXT];
    (void)context;
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_files) / EMBED_SIZEOF(s_files[0])); at += 1u)
    {
        if (same(s_files[at].path, path) && exported(s_files[at].text, s_made))
        {
            const embed_word length = length_of(s_made);
            char *const cell = (char *)g_platform_guard->temporary_buf_alloc(length, g_view_owner);
            if (cell != EMBED_NULL)
            {
                EMBED_CALL(memor.cpy, MemoriaCfg, .dst = cell, .src = s_made, .bytes = length);
                *bytes = cell;
                *size = length;
            }
            return cell != EMBED_NULL;
        }
    }
    return 0;
}

// the room `text` as a map of Tiled into s_map: 1, or 0 for a refusal
static int there(const char *text)
{
    PlatformText map;
    PlatformText notes;
    platform_text_begun(&map, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    platform_text_begun(&notes, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_map_convert.level, Reddo2dMapConvertCfg, .file = project_file, .text = text,
                   .length = length_of(text), .text_out = &map, .notes_out = &notes, .name_out = s_name,
                   .count_out = &s_count, .owner = g_view_owner, .line_out = &s_line);
    text_kept(&notes, s_notes);
    text_kept(&map, s_map);
    return answer == REDDO2D_READ;
}

// the map in s_map as a room into s_back, with its file into s_again: 1, or 0 for a refusal
static int back(void)
{
    PlatformText room;
    PlatformText notes;
    platform_text_begun(&room, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    platform_text_begun(&notes, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_map_room.put, Reddo2dMapRoomCfg, .text = s_map, .length = length_of(s_map), .name = "start",
                   .text_out = &room, .notes_out = &notes, .owner = g_view_owner, .line_out = &s_line);
    text_kept(&notes, s_notes);
    text_kept(&room, s_back);
    return (answer == REDDO2D_READ) && exported(s_back, s_again);
}

// the first `part` of s_map gives its place to `other`, which has the same count of bytes: 1, or 0 for no such part
static int changed(const char *part, const char *other)
{
    const char *const found = place_of(s_map, part);
    if ((found == EMBED_NULL) || (length_of(part) != length_of(other)))
    {
        return 0;
    }
    // the place lies inside the map
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &s_map[found - s_map], .src = other, .bytes = length_of(other));
    return 1;
}

static void trip_checked(void)
{
    const int went = exported(s_room, s_file) && there(s_room);
    check_that(went && (place_of(s_map, "  group id 9 name \"Top\" :\n") != EMBED_NULL) &&
                   (place_of(s_map, "    objectgroup id ") == EMBED_NULL),
               went ? "a folder of layers is a group" : s_notes);
    check_that(place_of(s_map, "    tile id 0 :\n      properties :\n        property name originx type float value "
                               "24\n        property name originy type float value 60\n      end\n      image source "
                               "\"sprites/spr_tree/tree-1.png\" width 48 height 64\n    end\n") != EMBED_NULL,
               "a sprite of an asset is a tile with its image and its origin");
    // graphic_2 is 48 by 64 with its origin at 24 60, and thus its corner is 24 to the left and 4 below it
    check_that(place_of(s_map, "name \"graphic_2\" gid 9 x -20.8584073 y 4 width 48 height 64 :\n") != EMBED_NULL,
               "an asset has its corner at the bottom left");
    const int came = back();
    check_that(came && same(s_file, s_again), came ? "a room comes back with each byte that it had" : s_back);
}

static void blanks_checked(void)
{
    static const char s_blank[] = "format gamemaker2024\nblank 3 \"\\n\\t\"\nblank 5 \"\"\n"
                                  "map name start parent folders/Rooms.yy height 8 width 8\n";
    const int went = exported(s_blank, s_file) && there(s_blank) && back();
    check_that(went && same(s_file, s_again) &&
                   (place_of(s_file, "{\n  \"$GMRoom\":\n\t\"v1\",\"%Name\"") != EMBED_NULL),
               went ? "the blanks of a file that a person changed come back" : s_again);
}

static void changes_checked(void)
{
    int went = there(s_room) && changed("x 8 y 16.5", "x 9 y 17.5") && back();
    check_that(
        went && (place_of(s_back, "name \"inst_1\" object \"obj_hero\" x 9.0 y 17.5") != EMBED_NULL) &&
            (place_of(s_back, "      property object obj_hero propertyId object value \"1 &lt; 2\"\n") != EMBED_NULL),
        went ? "an instance that moved in Tiled keeps its other members" : s_back);
    went = there(s_room) && changed("0 0 6 0\n      0 0 2147483654 0\n", "0 0 6 0       0 0 2147483654 0\n") && back();
    check_that(went && (place_of(s_back, "      0 -2147483648 5\n      -2147483648 0 268435461\n") != EMBED_NULL),
               went ? "the tiles of a layer can be on lines of any length" : s_back);
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    trip_checked();
    blanks_checked();
    changes_checked();
    return check_ended();
}

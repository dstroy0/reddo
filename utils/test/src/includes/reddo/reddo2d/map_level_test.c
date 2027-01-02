// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_level_test.c: the check of a map of Tiled as a new project of LDtk. The map has a group, two objects of one type,
// and a template. Its tileset is a file of its own, and the image of that has a part of a tile at the right.
//
// The check looks for the parts of the project in its file, which the export of the text gives. Last are the refusals
#include "../../../../../../includes/reddo/reddo2d/json_text.h"
#include "../../../../../../includes/reddo/reddo2d/map_level.h"
#include "../../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"

// the bytes of a text of the check at most
#define CHECK_TEXT 32768u
static char s_text[CHECK_TEXT];
static char s_file[CHECK_TEXT];
static char s_notes[CHECK_TEXT];
static unsigned int s_line;

static const char s_map[] =
    "map version 1.10 orientation orthogonal width 2 height 2 tilewidth 8 tileheight 8 infinite 0 "
    "backgroundcolor #102030 :\n"
    "  properties :\n"
    "    property name \"the rain\" type bool value true\n"
    "  end\n"
    "  tileset firstgid 1 source sets/walls.tsx\n"
    "  group id 9 name far opacity 0.5 offsetx 3 :\n"
    "    layer id 1 name \"the ground\" opacity 0.5 parallaxx 0.25 width 2 height 2 :\n"
    "      data encoding csv :\n"
    "        1 5\n"
    "        0 2147483652\n"
    "      end\n"
    "    end\n"
    "  end\n"
    "  objectgroup id 2 name Things :\n"
    "    object id 7 name Ann type Guard x 1.5 y 2 width 8 height 4 :\n"
    "      properties :\n"
    "        property name note value \"a \\ b\"\n"
    "        property name next type object value 8\n"
    "        property name place type class propertytype Spot :\n"
    "          properties :\n"
    "            property name depth type int value 3\n"
    "          end\n"
    "        end\n"
    "      end\n"
    "    end\n"
    "    object id 8 type Guard x 4 y 4 rotation 45 :\n"
    "      polygon points \"0,0 4,0 4,4\"\n"
    "    end\n"
    "    object id 9 template hero.tx x 0 y 8\n"
    "  end\n"
    "end\n";

// four columns of 8 pixels and a part of 4, which LDtk counts as a fifth column
static const char s_walls[] = "tileset name walls tilewidth 8 tileheight 8 tilecount 8 columns 4 :\n"
                              "  image source walls.png width 36 height 16\n"
                              "  tile id 5 type solid\n"
                              "end\n";
static const char s_hero[] = "template :\n"
                             "  tileset firstgid 1 source sets/walls.tsx\n"
                             "  object type Hero gid 6 width 8 height 8\n"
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

static int same(const char *one, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = one, .other = other, .cap = CHECK_TEXT) != 0;
}

static int holds(const char *text, const char *part)
{
    return EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = text, .cap = length_of(text), .other = part,
                      .other_len = length_of(part), .other_cap = length_of(part)) != 0;
}

// the files that the map names, which is `file` of map_level.h
static int map_file(void *context, const char *path, char **bytes, embed_word *size)
{
    const char *const text = same(path, "sets/walls.tsx") ? s_walls : (same(path, "hero.tx") ? s_hero : EMBED_NULL);
    (void)context;
    if (text == EMBED_NULL)
    {
        return 0;
    }
    *size = length_of(text);
    *bytes = (char *)g_platform_guard->temporary_buf_alloc(*size + 1u, g_view_owner);
    if (*bytes == EMBED_NULL)
    {
        return 0;
    }
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = *bytes, .src = text, .bytes = *size + 1u);
    return 1;
}

// the map `map` as a project into s_text, and as its file into s_file: the answer
static unsigned int leveled(const char *map)
{
    PlatformText text;
    PlatformText notes;
    PlatformText file;
    unsigned int root = 0u;
    platform_text_begun(&text, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    platform_text_begun(&notes, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    platform_text_begun(&file, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    unsigned int answer = EMBED_CALL(reddo2d_map_level.put, Reddo2dMapLevelCfg, .file = map_file, .text = map,
                                     .length = length_of(map), .name = "2 rooms", .text_out = &text,
                                     .notes_out = &notes, .owner = g_view_owner, .line_out = &s_line);
    text_kept(&text, s_text);
    text_kept(&notes, s_notes);
    answer = (answer == REDDO2D_READ)
                 ? EMBED_CALL(reddo2d_json_text.exported, Reddo2dJsonTextCfg, .text = s_text,
                              .length = length_of(s_text), .program = REDDO2D_JSON_LDTK, .text_out = &file,
                              .owner = g_view_owner, .root_out = &root, .line_out = &s_line)
                 : answer;
    text_kept(&file, s_file);
    return answer;
}

// whether the text of the project has `part`
static void part_checked(const char *part, const char *what)
{
    const int has = holds(s_text, part);
    check_that(has, has ? what : s_text);
}

static void project_checked(void)
{
    const int read = leveled(s_map) == REDDO2D_READ;
    check_that(read && (s_notes[0] == '\0'), read ? "a map goes out as a project with no note" : s_text);
    part_checked("level name _2_rooms ", "a name with a digit first and a blank has the letters of LDtk");
    check_that(holds(s_file, "\"__header__\": {") && holds(s_file, "\"jsonVersion\": \"1.5.3\""),
               "the file has the head of LDtk");
}

static void tiles_checked(void)
{
    part_checked("tilesetdef columns 5 rows 2 name walls ", "a part of a tile is a column in LDtk");
    part_checked(" image \"sets/walls.png\" ", "the image goes from the folder of the map");
    // the gid 5 is the first tile of the second row, which comes after five tiles in LDtk
    part_checked("tile at [8,0] src [0,8] flip 0 tile 5 d [1]\n", "a tile has the number that LDtk counts");
    part_checked("tile at [8,8] src [24,0] flip 1 tile 3 d [3]\n", "a tile has its flip and the number of its cell");
    part_checked("customdata tileId 6 data \"tile id 5 type solid\"", "the words of a tile stay as its data");
    part_checked("identifier the_ground doc \"the ground\" type Tiles", "a layer keeps the name that it has in Tiled");
    part_checked(" displayOpacity 0.25 pxOffsetX 3 pxOffsetY 0 parallaxFactorX 0.75 ",
                 "a layer has what its group gives, and its parallax");
}

static void entities_checked(void)
{
    part_checked("entitydef identifier Guard ", "a type of objects is an entity");
    part_checked("fielddef identifier the_rain doc \"the rain\" __type Bool ",
                 "a property of the map is one of the level");
    part_checked("field name note type String value \"a \\\\ b\" ", "a property is a field");
    part_checked("field name place_depth type Int value 3 ", "a member of a class is a field with both names");
    part_checked("field name tiled_name type String value \"Ann\" ", "the name of an object stays");
    part_checked("field name tiled_polygon type String value \"0,0 4,0 4,4\" ", "the shape of an object stays");
    part_checked("field name tiled_rotation type Float value 45 ", "the turn of an object stays");
    part_checked("field name tiled_x type Float value 1.5 ", "a place between two pixels stays");
    part_checked("value object entityIid ", "a property with an object refers to its entity");
    // the gid 6 of the template is the second tile of the second row
    part_checked(" x 8 y 8 w 8 h 8\n", "an object of a template has the tile of it");
}

static void refusals_checked(void)
{
    check_that(leveled("map orientation isometric width 1 height 1 tilewidth 8 tileheight 8\n") == REDDO2D_UNKNOWN,
               "an isometric map is a refusal");
    check_that(leveled("map width 1 height 1 tilewidth 8 tileheight 8 infinite 1\n") == REDDO2D_UNKNOWN,
               "an infinite map is a refusal");
    check_that(leveled("map width 1 height 1 tilewidth 8 tileheight 16\n") == REDDO2D_UNKNOWN,
               "a map with no square tiles is a refusal");
    check_that(leveled("tileset name walls\n") == REDDO2D_NO_HEAD, "a tileset is no map");
    check_that((leveled("map width 1 height 1 tilewidth 8 tileheight 8 :\n  tileset firstgid 1 source no.tsx\nend\n") ==
                REDDO2D_READ) &&
                   holds(s_notes, "2: the file of a tileset does not read"),
               "a tileset that does not read has a note with its line");
}

// what stands past an end is no part of the map, and each has a note with its line
static void past_checked(void)
{
    const unsigned int answer =
        leveled("map version 1.10 orientation orthogonal width 2 height 1 tilewidth 16 tileheight 16 :\n"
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
    project_checked();
    tiles_checked();
    entities_checked();
    refusals_checked();
    past_checked();
    return check_ended();
}

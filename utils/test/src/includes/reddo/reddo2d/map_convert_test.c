// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_convert_test.c: the check of a project of LDtk as a map of Tiled. The project has two levels. The first one has
// tiles that lie on each other, flips, a tile between two places, an entity with fields, and a grid of values.
//
// The check compares the map text line by line, and a game then reads the text of the project as its first level. Last
// are the refusals
#include "../../../../../../includes/reddo/reddo2d/map.h"
#include "../../../../../../includes/reddo/reddo2d/map_convert.h"
#include "../../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "platform/platform.h"

// the bytes of a text of the check at most
#define CHECK_TEXT 16384u
static char s_map[CHECK_TEXT];
static char s_notes[CHECK_TEXT];
static char s_name[REDDO2D_CHAIN_BYTES];
static unsigned int s_line;
static unsigned int s_count;

// a layer of a level of the project, whose members with no default the early format leaves out
#define CHECK_GRID " width 2 height 2 tilewidth 8 "
static const char s_project[] =
    "format ldtk_early\n"
    "map :\n"
    "  defs :\n"
    "    tilesetdef columns 4 rows 2 name walls uid 7 image art/walls.png imagewidth 32 imageheight 16 tilewidth 8 "
    "spacing 0 margin 0\n"
    "    tilesetdef columns 1 rows 1 name icons uid 9 image null tilewidth 8\n"
    "  end\n"
    "  level name One width 16 height 12 backgroundcolor #102030 :\n"
    "    layer name Things type Entities" CHECK_GRID ":\n"
    "      object name Door pivot [0.5,1] width 8 height 12 at [8,12] :\n"
    "        field name open type Bool value true\n"
    "        field name note type String value \"a &quot;b&quot;\"\n"
    "        field name none type Int value null\n"
    "      end\n"
    "    end\n"
    "    layer name Ground type Tiles" CHECK_GRID "opacity 0.5 tileset 7 :\n"
    "      tile at [0,0] flip 0 tile 0\n"
    "      tile at [0,0] flip 3 tile 5\n"
    "      tile at [8,8] flip 1 tile 2\n"
    "      tile at [3,8] flip 0 tile 1\n"
    "    end\n"
    "    layer name Values type IntGrid" CHECK_GRID ":\n"
    "      data :\n"
    "        1 0\n"
    "        0 1\n"
    "      end\n"
    "    end\n"
    "  end\n"
    "  level name Two width 8 height 8 :\n"
    "    layer name Things type Entities" CHECK_GRID "objects []\n"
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

// the level `level` of the project `text` as a map text into s_map, with its notes into s_notes: the answer
static unsigned int converted(const char *text, unsigned int level)
{
    PlatformText map;
    PlatformText notes;
    platform_text_begun(&map, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    platform_text_begun(&notes, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_map_convert.level, Reddo2dMapConvertCfg, .text = text, .length = length_of(text),
                   .level = level, .text_out = &map, .notes_out = &notes, .name_out = s_name, .count_out = &s_count,
                   .owner = g_view_owner, .line_out = &s_line);
    text_kept(&notes, s_notes);
    text_kept(&map, s_map);
    return answer;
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

static void level_checked(void)
{
    const int read = converted(s_project, 0u) == REDDO2D_READ;
    check_that(read && same(s_name, "One") && (s_count == 2u), "the first level has its name, and the project has two");
    check_that(holds(s_map,
                     "map version 1.10 orientation orthogonal renderorder right-down width 2 height 2 tilewidth 8 "
                     "tileheight 8 infinite 0 backgroundcolor \"#102030\" :\n"),
               read ? "a map has whole tiles, and it goes up to them" : s_map);
    check_that(holds(s_map, "  tileset firstgid 1 name \"walls\" tilewidth 8 tileheight 8 spacing 0 margin 0 tilecount "
                            "8 columns 4 :\n    image source \"art/walls.png\" width 32 height 16\n  end\n") &&
                   !holds(s_map, "icons") && holds(s_notes, "icons: a tileset with no image"),
               "a tileset has its image, and one with none has a note");
    // the gid 6 with both flips, and the gid 3 with the one across
    check_that(holds(s_map, "  layer id 1 name \"Ground\" opacity 0.5 width 2 height 2 :\n    data encoding csv :\n"
                            "      1 0\n      0 2147483651\n    end\n  end\n") &&
                   holds(s_map, "  layer id 2 name \"Ground\" class part opacity 0.5 width 2 height 2 :\n"
                                "    data encoding csv :\n      3221225478 0\n      0 0\n    end\n  end\n"),
               "a tile on another one goes into a layer above it, each with its flips");
    check_that(holds(s_map, "  objectgroup id 3 name \"Ground\" class tiles opacity 0.5 :\n"
                            "    object id 1 gid 2 x 3 y 16 width 8 height 8\n  end\n"),
               "a tile between two places goes in as an object");
    check_that(holds(s_map,
                     "  objectgroup id 4 name \"Things\" :\n    object id 2 name \"Door\" type \"Door\" x 4 y 0 "
                     "width 8 height 12 :\n      properties :\n        property name \"open\" type bool value "
                     "\"true\"\n        property name \"note\" type string value \"a &quot;b&quot;\"\n      end\n"),
               "an entity has its top left from its pivot, and its fields as properties");
    check_that(!holds(s_map, "Values") && holds(s_notes, "Values: a grid of values with no tile stays out"),
               "a grid of values has a note");
    check_that((converted(s_project, 1u) == REDDO2D_READ) && same(s_name, "Two") &&
                   holds(s_map, "objectgroup id 1 name \"Things\" :\n  end\n"),
               "the second level goes by its place");
}

// a game reads the text of the project as its first level
static void game_checked(void)
{
    static Reddo2dMap s_read;
    const unsigned int answer =
        EMBED_CALL(reddo2d_map.read, Reddo2dMapCfg, .text = s_project, .length = length_of(s_project), .map = &s_read,
                   .owner = g_view_owner, .line_out = &s_line);
    check_that((answer == REDDO2D_READ) && (s_read.width == 2u) && (s_read.height == 2u) &&
                   (s_read.tilesets_count == 1u) && (s_read.layers_count == 4u) && (s_read.objects_count == 2u) &&
                   (s_read.gids[0] == 1u) && (s_read.gids[4] == (6u | REDDO2D_MAP_FLIP_ACROSS | REDDO2D_MAP_FLIP_DOWN)),
               "a game reads the project as the map of its first level");
    EMBED_CALL(reddo2d_map.ended, Reddo2dMapCfg, .map = &s_read, .owner = g_view_owner);
}

static void refusals_checked(void)
{
    check_that(converted(s_project, 2u) == REDDO2D_NAME_UNKNOWN, "a project with two levels has no third one");
    check_that(converted("format ldtk_early\nmap :\n  defs tilesets []\n  level name A width 8 height 8\nend\n", 0u) ==
                   REDDO2D_UNKNOWN,
               "a level whose layers are in another file has no map");
    check_that((converted("format ldtk_early\nmap :\n  fog\nend\n", 0u) == REDDO2D_UNKNOWN) && (s_line == 3u),
               "a refusal of the text has its line");
    check_that(!EMBED_CALL(reddo2d_map_convert.is, Reddo2dMapConvertCfg, .text = "map version 1.10\n", .length = 17u),
               "a map text of Tiled is no project");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    level_checked();
    game_checked();
    refusals_checked();
    return check_ended();
}

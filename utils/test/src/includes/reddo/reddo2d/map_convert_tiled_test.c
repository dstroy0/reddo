// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// map_convert_tiled_test.c: the check of a JSON file of Tiled. It goes into a text and back with each byte, in the
// lines of each version of Tiled and in those of JavaScript. Then its text goes out as a map text, and the check looks
// for the parts of the map there. The map text of a new file gives that file again (map_json.h)
#include "../../../../../../includes/reddo/reddo2d/json_text.h"
#include "../../../../../../includes/reddo/reddo2d/map_convert.h"
#include "../../../../../../includes/reddo/reddo2d/map_json.h"
#include "../../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "platform/platform.h"

// the bytes of a text of the check at most
#define CHECK_TEXT 16384u
static char s_text[CHECK_TEXT];
static char s_file[CHECK_TEXT];
static char s_map[CHECK_TEXT];
static char s_notes[CHECK_TEXT];
static unsigned int s_line;

// A map of Tiled 1.10: a list goes on after as many numbers as the map has columns, and a slash has a backslash
static const char s_new[] = "{ \"compressionlevel\":-1,\n"
                            " \"height\":2,\n"
                            " \"infinite\":false,\n"
                            " \"layers\":[\n"
                            "        {\n"
                            "         \"data\":[1, 2,\n"
                            "            0, 2147483649],\n"
                            "         \"height\":2,\n"
                            "         \"id\":1,\n"
                            "         \"name\":\"the ground\",\n"
                            "         \"opacity\":0.5,\n"
                            "         \"type\":\"tilelayer\",\n"
                            "         \"visible\":true,\n"
                            "         \"width\":2,\n"
                            "         \"x\":0,\n"
                            "         \"y\":0\n"
                            "        }, \n"
                            "        {\n"
                            "         \"draworder\":\"topdown\",\n"
                            "         \"id\":2,\n"
                            "         \"name\":\"Things\",\n"
                            "         \"objects\":[\n"
                            "                {\n"
                            "                 \"height\":0,\n"
                            "                 \"id\":7,\n"
                            "                 \"name\":\"\",\n"
                            "                 \"polyline\":[\n"
                            "                        {\n"
                            "                         \"x\":0,\n"
                            "                         \"y\":0\n"
                            "                        }, \n"
                            "                        {\n"
                            "                         \"x\":4,\n"
                            "                         \"y\":-2.5\n"
                            "                        }],\n"
                            "                 \"rotation\":0,\n"
                            "                 \"type\":\"rope\",\n"
                            "                 \"visible\":false,\n"
                            "                 \"width\":0,\n"
                            "                 \"x\":1,\n"
                            "                 \"y\":2\n"
                            "                }],\n"
                            "         \"opacity\":1,\n"
                            "         \"type\":\"objectgroup\",\n"
                            "         \"visible\":true,\n"
                            "         \"x\":0,\n"
                            "         \"y\":0\n"
                            "        }],\n"
                            " \"orientation\":\"orthogonal\",\n"
                            " \"properties\":[\n"
                            "        {\n"
                            "         \"name\":\"tale\",\n"
                            "         \"type\":\"string\",\n"
                            "         \"value\":\"one\\ntwo \\u00e9 \\ud83d\\ude00\"\n"
                            "        }],\n"
                            " \"renderorder\":\"right-down\",\n"
                            " \"tileheight\":8,\n"
                            " \"tilesets\":[\n"
                            "        {\n"
                            "         \"firstgid\":1,\n"
                            "         \"source\":\"sets\\/walls.tsj\"\n"
                            "        }],\n"
                            " \"tilewidth\":8,\n"
                            " \"type\":\"map\",\n"
                            " \"version\":\"1.10\",\n"
                            " \"width\":2\n"
                            "}";

// A map of Tiled 1.0: the properties and the tiles are objects, and a list is on one line. An empty object has an empty
// line in it
static const char s_old[] = "{ \"height\":1,\n"
                            " \"layers\":[\n"
                            "        {\n"
                            "         \"data\":\"AQAAAAIAAAADAAAA\",\n"
                            "         \"encoding\":\"base64\",\n"
                            "         \"height\":1,\n"
                            "         \"name\":\"\",\n"
                            "         \"type\":\"tilelayer\",\n"
                            "         \"width\":3\n"
                            "        }],\n"
                            " \"properties\":\n"
                            "    {\n"
                            "\n"
                            "    },\n"
                            " \"tileheight\":8,\n"
                            " \"tilesets\":[\n"
                            "        {\n"
                            "         \"firstgid\":1,\n"
                            "         \"image\":\"walls.png\",\n"
                            "         \"imageheight\":8,\n"
                            "         \"imagewidth\":24,\n"
                            "         \"name\":\"walls\",\n"
                            "         \"tileheight\":8,\n"
                            "         \"tileproperties\":\n"
                            "            {\n"
                            "             \"2\":\n"
                            "                {\n"
                            "                 \"solid\":true\n"
                            "                }\n"
                            "            },\n"
                            "         \"tilepropertytypes\":\n"
                            "            {\n"
                            "             \"2\":\n"
                            "                {\n"
                            "                 \"solid\":\"bool\"\n"
                            "                }\n"
                            "            },\n"
                            "         \"tilewidth\":8,\n"
                            "         \"transparentcolor\":\"#ff00ff\"\n"
                            "        }],\n"
                            " \"tilewidth\":8,\n"
                            " \"width\":3\n"
                            "}";

// a tileset in the lines of JavaScript, with a blank for each depth two times
static const char s_script[] = "{\n"
                               "  \"columns\": 2,\n"
                               "  \"image\": \"a/b.png\",\n"
                               "  \"name\": \"b\",\n"
                               "  \"tiles\": [\n"
                               "    {\n"
                               "      \"id\": 1,\n"
                               "      \"terrain\": [\n"
                               "        0,\n"
                               "        -1\n"
                               "      ]\n"
                               "    }\n"
                               "  ],\n"
                               "  \"tilewidth\": 8\n"
                               "}\n";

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

// The file `file` into its text and back with each byte and no note, and that text as a map text into s_map
static void trip_checked(const char *file, unsigned int root, const char *what)
{
    PlatformText text;
    PlatformText notes;
    PlatformText back;
    PlatformText map;
    char name[REDDO2D_CHAIN_BYTES];
    unsigned int roots[2] = {REDDO2D_JSON_ASSET, REDDO2D_JSON_ASSET};
    unsigned int count = 0u;
    platform_text_begun(&text, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    platform_text_begun(&notes, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    platform_text_begun(&back, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    platform_text_begun(&map, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    unsigned int answer =
        EMBED_CALL(reddo2d_json_text.imported, Reddo2dJsonTextCfg, .text = file, .length = length_of(file),
                   .program = REDDO2D_JSON_TILED, .text_out = &text, .notes_out = &notes, .owner = g_view_owner,
                   .root_out = &roots[0], .line_out = &s_line);
    text_kept(&text, s_text);
    text_kept(&notes, s_notes);
    answer = (answer == REDDO2D_READ)
                 ? EMBED_CALL(reddo2d_json_text.exported, Reddo2dJsonTextCfg, .text = s_text,
                              .length = length_of(s_text), .program = REDDO2D_JSON_TILED, .text_out = &back,
                              .owner = g_view_owner, .root_out = &roots[1], .line_out = &s_line)
                 : answer;
    text_kept(&back, s_file);
    const int whole = (answer == REDDO2D_READ) && same(s_file, file) && (s_notes[0] == '\0') && (roots[0] == root) &&
                      (roots[1] == root);
    check_that(whole, whole ? what : s_text);
    answer =
        EMBED_CALL(reddo2d_map_convert.level, Reddo2dMapConvertCfg, .text = s_text, .length = length_of(s_text),
                   .text_out = &map, .name_out = name, .count_out = &count, .owner = g_view_owner, .line_out = &s_line);
    text_kept(&map, s_map);
    check_that((answer == REDDO2D_READ) && (count == 1u), "and its text is a map text too");
}

static void part_checked(const char *part, const char *what)
{
    const int has = holds(s_map, part);
    check_that(has, has ? what : s_map);
}

// the map text in s_map as a JSON file again, which has each byte of `file`
static void back_checked(const char *file, unsigned int root, const char *what)
{
    PlatformText back;
    unsigned int own = REDDO2D_JSON_ASSET;
    platform_text_begun(&back, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_map_json.put, Reddo2dMapJsonCfg, .text = s_map, .length = length_of(s_map),
                   .text_out = &back, .owner = g_view_owner, .root_out = &own, .line_out = &s_line);
    text_kept(&back, s_file);
    const int whole = (answer == REDDO2D_READ) && (own == root) && same(s_file, file);
    check_that(whole, whole ? what : s_file);
}

static void new_checked(void)
{
    trip_checked(s_new, REDDO2D_JSON_MAP, "a map of Tiled 1.10 comes back with each byte");
    check_that(
        holds(s_text,
              "format tiled_json\nmap compressionlevel -1 height 2 infinite false :\n  layer :\n    data :\n      1 2\n"
              "      0 2147483649\n    end\n") &&
            holds(s_text, "source \"sets/walls.tsj\""),
        "its text has the words of a map text, and a slash with no backslash");
    part_checked("map version \"1.10\" orientation \"orthogonal\" renderorder \"right-down\" width 2 height 2 "
                 "tilewidth 8 tileheight 8 infinite 0 :\n",
                 "a map has its keys in the order of TMX");
    part_checked(
        "    property name \"tale\" :\n      line \"one\"\n      line \"two \xc3\xa9 \xf0\x9f\x98\x80\"\n    end\n",
        "a text of two lines has a statement for each");
    part_checked("  layer id 1 name \"the ground\" width 2 height 2 opacity 0.5 :\n    data encoding csv :\n"
                 "      1 2\n      0 2147483649\n    end\n  end\n",
                 "a layer has its tiles, and it leaves out what is the default");
    part_checked("    object id 7 type \"rope\" x 1 y 2 visible 0 :\n      polyline points \"0,0 4,-2.5\"\n    end\n",
                 "an object has its shape");
    back_checked(s_new, REDDO2D_JSON_MAP, "the map text gives the JSON file again");
}

static void old_checked(void)
{
    trip_checked(s_old, REDDO2D_JSON_MAP, "a map of Tiled 1.0 comes back with each byte");
    part_checked("    data encoding \"base64\" :\n      1 2 3\n", "packed tiles are rows of numbers");
    part_checked("    image source \"walls.png\" trans \"ff00ff\" width 24 height 8\n", "a tileset has its image");
    part_checked("    tile id 2 :\n      properties :\n        property name \"solid\" type bool value true\n",
                 "a tile has its properties with their types");
}

static void script_checked(void)
{
    trip_checked(s_script, REDDO2D_JSON_TILESET, "a file with the lines of JavaScript comes back with each byte");
    part_checked(
        "tileset name \"b\" tilewidth 8 columns 2 :\n  image source \"a/b.png\"\n  tile id 1 terrain \"0,\" :\n",
        "a tileset is a root of its own, and a corner with no terrain is empty");
}

// the JSON file of the map text `text` into the file of this check
static unsigned int json_of(const char *text)
{
    PlatformText json;
    unsigned int root = REDDO2D_JSON_ASSET;
    platform_text_begun(&json, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_map_json.put, Reddo2dMapJsonCfg, .text = text, .length = length_of(text), .text_out = &json,
                   .owner = g_view_owner, .root_out = &root, .line_out = &s_line);
    text_kept(&json, s_file);
    return answer;
}

// the map text `text` as the JSON file of the version `version` into s_file: the answer
static unsigned int json_versioned(const char *text, const char *version)
{
    PlatformText json;
    unsigned int root = REDDO2D_JSON_ASSET;
    platform_text_begun(&json, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_map_json.put, Reddo2dMapJsonCfg, .text = text, .length = length_of(text), .version = version,
                   .text_out = &json, .owner = g_view_owner, .root_out = &root, .line_out = &s_line);
    text_kept(&json, s_file);
    return answer;
}

// The JSON files of the versions of Tiled. Before 1.2 the properties and the tiles are objects
static void versions_checked(void)
{
    static const char s_sheet[] =
        "tileset version 1.10 name t :\n  tile id 2 type wall :\n    properties :\n"
        "      property name solid type bool value true\n    end\n  end\n"
        "  tile id 7 :\n    properties :\n      property name k value v\n    end\n  end\nend\n";
    check_that((json_versioned(s_sheet, "1.10") == REDDO2D_READ) && holds(s_file, "\"version\":\"1.10\"") &&
                   holds(s_file, "\"tiles\":[") && holds(s_file, "\"type\":\"wall\""),
               "the version is a text from 1.6 on, and the tiles are a list");
    check_that((json_versioned(s_sheet, "1.9") == REDDO2D_READ) && holds(s_file, "\"class\":\"wall\""),
               "1.9 has the class of a tile");
    check_that((json_versioned(s_sheet, "1.5") == REDDO2D_READ) && holds(s_file, "\"version\":1.5"),
               "the version is a number before 1.6");
    check_that((json_versioned(s_sheet, "1.1") == REDDO2D_READ) && !holds(s_file, "\"version\"") &&
                   holds(s_file, "\"tileproperties\":") && holds(s_file, "\"solid\":true") &&
                   holds(s_file, "\"solid\":\"bool\"") && holds(s_file, "\"k\":\"v\""),
               "1.1 has the properties of the tiles by the numbers of the tiles");
    check_that(json_versioned(s_sheet, "1.99") == REDDO2D_NAME_UNKNOWN, "an unknown version is a refusal");
}

// A map reuses the object of a template file. Thus that file has each default, and an object of a map that names the
// template has its own values alone
static void template_checked(void)
{
    const unsigned int whole = json_of("template :\n  object name \"crate\" template \"box.tx\" width 8\nend\n");
    check_that((whole == REDDO2D_READ) && holds(s_file, "\"height\":0") && holds(s_file, "\"rotation\":0") &&
                   holds(s_file, "\"visible\":true") && holds(s_file, "\"template\":\"box.tx\""),
               "the object of a template file has each default, also where it names a template");
    const unsigned int own = json_of("map width 1 height 1 :\n  objectgroup id 1 :\n"
                                     "    object id 2 template \"box.tx\" x 3 y 4\n  end\nend\n");
    check_that((own == REDDO2D_READ) && holds(s_file, "\"template\":\"box.tx\"") && !holds(s_file, "\"rotation\""),
               "an object of a map that names a template has its own values alone");
}

// A property keeps its value also where its type is for another value, and the file stays JSON
static void values_checked(void)
{
    const unsigned int odd = json_of("map width 1 height 1 :\n  properties :\n"
                                     "    property name a type float value \"some &lt;text\"\n"
                                     "    property name b type bool value maybe\n"
                                     "    property name c type int value 007\n"
                                     "    property name d type float value -1.5\n"
                                     "    property name e type bool value 1\n"
                                     "  end\nend\n");
    check_that((odd == REDDO2D_READ) && holds(s_file, "\"value\":\"some <text\"") &&
                   holds(s_file, "\"value\":\"maybe\"") && holds(s_file, "\"value\":\"007\""),
               "a text that is no number and no truth is a string");
    check_that(holds(s_file, "\"value\":-1.5") && holds(s_file, "\"value\":true"),
               "a number and a truth stay what they are");
}

// The JSON file of a map of Tiled 1.10 and its text. A tileset with no size of a tile is a tileset by its type. Packed
// tiles keep the bytes of their program
static void exact_checked(void)
{
    static const char s_sheet[] = "{ \"name\":\"walls\",\n"
                                  " \"type\":\"tileset\"\n"
                                  "}";
    static const char s_layer[] = "{ \"height\":2,\n"
                                  " \"layers\":[\n"
                                  "        {\n"
                                  "         \"compression\":\"zlib\",\n"
                                  "         \"data\":\"eAFjZ2Bg4EDDQC4DKxAzATEAA\\/AALw==\",\n"
                                  "         \"encoding\":\"base64\",\n"
                                  "         \"height\":2,\n"
                                  "         \"type\":\"tilelayer\",\n"
                                  "         \"width\":4\n"
                                  "        }],\n"
                                  " \"type\":\"map\",\n"
                                  " \"width\":4\n"
                                  "}";
    trip_checked(s_sheet, REDDO2D_JSON_TILESET, "a tileset with a name and a type alone is a tileset");
    trip_checked(s_layer, REDDO2D_JSON_MAP, "packed tiles with a slash come back");
    check_that(holds(s_map, "packed \"eAFjZ2Bg4EDDQC4DKxAzATEAA/AALw==\""), "and the map text has their bytes");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    new_checked();
    old_checked();
    script_checked();
    template_checked();
    values_checked();
    exact_checked();
    versions_checked();
    return check_ended();
}

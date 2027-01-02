// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// json_text_test.c: the check of the texts of the JSON files of GameMaker and LDtk. Each text goes out as its file, and
// the file comes in as the same text. The check looks for the lines of each program in its file.
//
// The property list of Cocos2d goes the same way, with strings that JSON would write in another way.
//
// Then come packed tiles, a thing that no ruleset has, and a file with other lines than its program writes. Last are
// the refusals, each with its line
#include "../../../../../../includes/reddo/reddo2d/json_text.h"
#include "../../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "platform/platform.h"

// the bytes of a text or of a file of the check at most
#define CHECK_TEXT 32768u
static char s_file[CHECK_TEXT];
static char s_text[CHECK_TEXT];
static char s_notes[CHECK_TEXT];
static unsigned int s_line;
static unsigned int s_root;
// whether the next export keeps the bytes of its text that the file has no place for
static int s_keeps;

static unsigned int length_of(const char *text)
{
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = CHECK_TEXT);
}

// the bytes of `text` into `out` of CHECK_TEXT bytes with a 0 after them, and then the end of `text`
static void text_kept(PlatformText *text, char *out)
{
    const unsigned long long size = platform_text_size(text);
    const unsigned long long kept = (size < CHECK_TEXT) ? size : 0ULL;
    const int whole = platform_text_read(text, 0ULL, out, kept);
    out[whole ? kept : 0ULL] = '\0';
    platform_text_ended(text);
}

// the text `text` as a file of the program `program` into s_file: the answer
static unsigned int exported(unsigned int program, const char *text)
{
    PlatformText file;
    PlatformText notes;
    platform_text_begun(&file, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    platform_text_begun(&notes, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_json_text.exported, Reddo2dJsonTextCfg, .text = text, .length = length_of(text),
                   .program = program, .keeps = s_keeps, .text_out = &file, .notes_out = &notes, .owner = g_view_owner,
                   .root_out = &s_root, .line_out = &s_line);
    text_kept(&file, s_file);
    text_kept(&notes, s_notes);
    return answer;
}

// the file `file` as a text into s_text, with its notes into s_notes: the answer
static unsigned int imported(unsigned int program, const char *file)
{
    PlatformText text;
    PlatformText notes;
    platform_text_begun(&text, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    platform_text_begun(&notes, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer = EMBED_CALL(
        reddo2d_json_text.imported, Reddo2dJsonTextCfg, .text = file, .length = length_of(file), .program = program,
        .text_out = &text, .notes_out = &notes, .owner = g_view_owner, .root_out = &s_root, .line_out = &s_line);
    text_kept(&notes, s_notes);
    text_kept(&text, s_text);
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

// the trip of the text `text` into a file whose root is `root`, and back, with no note
static void trip_checked(unsigned int program, const char *text, unsigned int root, const char *what)
{
    const unsigned int out = exported(program, text);
    const int rooted = s_root == root;
    const unsigned int in = (out == REDDO2D_READ) ? imported(program, s_file) : out;
    const int whole = rooted && (in == REDDO2D_READ) && (s_root == root) && (s_notes[0] == '\0') && same(s_text, text);
    check_that(whole, (whole || (in != REDDO2D_READ)) ? what : s_text);
}

static const char s_room[] = "format gamemaker2024\n"
                             "map name start parent folders/Rooms.yy height 720 width 1280 :\n"
                             "  order name inst_1\n"
                             "  objectgroup name Instances userdefinedDepth false :\n"
                             "    object name inst_1 object obj_hero x 8.0 y 16.5 properties []\n"
                             "  end\n"
                             "  imagelayer colour 4278190080 depth 100 name Background image spr_sky stretch false\n"
                             "  view visible true\n"
                             "end\n";

static void gamemaker_checked(void)
{
    trip_checked(
        REDDO2D_JSON_GAMEMAKER,
        "format gamemaker2024\n"
        "tileset macroPageTiles.TileSerialiseData [] name walls parent folders/Tiles.yy image spr_walls tileheight 16 "
        "tilewidth 16 tilecount 4\n",
        REDDO2D_JSON_TILESET, "a tileset of 2024 comes back");
    (void)exported(REDDO2D_JSON_GAMEMAKER, s_text);
    check_that(
        holds(s_file, "{\n  \"$GMTileSet\":\"v1\",\n  \"%Name\":\"walls\",\n") &&
            holds(s_file, "  \"parent\":{\n    \"name\":\"Tiles\",\n    \"path\":\"folders/Tiles.yy\",\n  },\n") &&
            holds(s_file, "\"path\":\"sprites/spr_walls/spr_walls.yy\",\n") && holds(s_file, "  \"tile_count\":4,\n}"),
        "it has a comma after each member, its name two times, and the path of its sprite");
    trip_checked(REDDO2D_JSON_GAMEMAKER,
                 "format gamemaker2_3\n"
                 "tileset image spr_walls tilewidth 16 tileheight 16 tilecount 4 parent folders/Tiles.yy name walls\n",
                 REDDO2D_JSON_TILESET, "a tileset of 2.3 comes back");
}

static void rooms_checked(void)
{
    const unsigned int out = exported(REDDO2D_JSON_GAMEMAKER, s_room);
    check_that((out == REDDO2D_READ) && (s_root == REDDO2D_JSON_MAP) &&
                   holds(s_file, "  \"instanceCreationOrder\":[\n    {\"name\":\"inst_1\",\"path\":"
                                 "\"rooms/start/start.yy\",},\n  ],\n") &&
                   holds(s_file, "\"instances\":[\n        {\"$GMRInstance\":\"v4\",\"%Name\":\"inst_1\",") &&
                   holds(s_file, "  \"roomSettings\":{\n    \"Height\":720,\n"),
               "a room has each instance on one line, and its settings on lines of their own");
    const int in = imported(REDDO2D_JSON_GAMEMAKER, s_file) == REDDO2D_READ;
    PlatformText first;
    platform_text_begun(&first, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    (void)mmgr_line_put_n(&first.line, s_file, length_of(s_file));
    const int again = in && (s_notes[0] == '\0') && (exported(REDDO2D_JSON_GAMEMAKER, s_text) == REDDO2D_READ);
    static char s_first[CHECK_TEXT];
    text_kept(&first, s_first);
    check_that(again && same(s_first, s_file), "the text of the import gives the room again");
}

// The members of a body in another order than that of the ruleset, and then a list with an object that does not fit
static void bodies_checked(void)
{
    static char s_first[CHECK_TEXT];
    static const char s_heads[] = "format gamemaker2024\nmap name a parent folders/R.yy height 8 width 8 :\n";
    static const char s_views[] = "  view visible true\n  view\n";
    static const char s_layers[] =
        "  objectgroup name b :\n    object name c x 1.0 y 2.0\n  end\n  objectgroup name d\n";
    char text[512];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, s_heads);
    mmgr_line_put(&line, s_layers);
    mmgr_line_put(&line, s_views);
    mmgr_line_put(&line, "end\n");
    int out = (mmgr_line_finish(&line) != 0u) && (exported(REDDO2D_JSON_GAMEMAKER, text) == REDDO2D_READ);
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_first, .src = s_file, .bytes = CHECK_TEXT);
    line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, s_heads);
    mmgr_line_put(&line, s_views);
    mmgr_line_put(&line, s_layers);
    mmgr_line_put(&line, "end\n");
    out = out && (mmgr_line_finish(&line) != 0u) && (exported(REDDO2D_JSON_GAMEMAKER, text) == REDDO2D_READ);
    check_that(out && same(s_first, s_file), out ? "the members of a body can have any order" : s_first);

    static const char s_odd[] =
        "format gamemaker2024\nmap name a parent folders/R.yy height 8 width 8 :\n  objectgroup name b :\n"
        "    object name c x 1.0 y 2.0\n    object object resourceType GMRInstance x 3.0 name d\n  end\nend\n";
    const int odd = exported(REDDO2D_JSON_GAMEMAKER, s_odd) == REDDO2D_READ;
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_first, .src = s_file, .bytes = CHECK_TEXT);
    const int in = odd && (imported(REDDO2D_JSON_GAMEMAKER, s_first) == REDDO2D_READ);
    check_that(in &&
                   holds(s_text, "    object name c x 1.0 y 2.0\n    object object resourceType GMRInstance x 3.0 "
                                 "name d\n") &&
                   (exported(REDDO2D_JSON_GAMEMAKER, s_text) == REDDO2D_READ) && same(s_first, s_file),
               in ? "an object that does not fit its record leaves the others as they are" : s_text);
}

// the line of a refusal in a body of a body
static void lines_checked(void)
{
    static const char s_short[] =
        "format gamemaker2_3\nmap name a parent folders/R.yy height 8 width 8 :\n  objectgroup name b :\n"
        "    object name c object o x 1.0 y 2.0 :\n      property object o propertyId object value 1\n    end\n"
        "  end\n  view\nend\n";
    check_that((exported(REDDO2D_JSON_GAMEMAKER, s_short) == REDDO2D_WORD_COUNT) && (s_line == 5u),
               "a statement with too few keys has its own line in the refusal");
}

// a layer of tiles as the runs that GameMaker has
static void packed_checked(void)
{
    static const char s_tiles[] = "format gamemaker2024\n"
                                  "map name start parent folders/Rooms.yy height 64 width 64 :\n"
                                  "  layer depth 100 name Tiles height 2 width 4 tileset walls x 0 y 0 :\n"
                                  "    data.packed :\n"
                                  "      5 5 5 5\n"
                                  "      1 2 2 0\n"
                                  "    end\n"
                                  "  end\n"
                                  "end\n";
    const unsigned int out = exported(REDDO2D_JSON_GAMEMAKER, s_tiles);
    check_that((out == REDDO2D_READ) && holds(s_file, "\"TileCompressedData\":[-4,5,4,1,2,2,0,]"),
               (out == REDDO2D_READ) ? "equal tiles go out as a run, and the others with their count" : "tiles go out");
    check_that((imported(REDDO2D_JSON_GAMEMAKER, s_file) == REDDO2D_READ) &&
                   holds(s_text, "    data.packed :\n      5 5 5 5\n      1 2 2 0\n    end\n"),
               "and the runs come in as rows");
    static const char s_wide[] = "format gamemaker2024\n"
                                 "map name start parent folders/Rooms.yy height 64 width 64 :\n"
                                 "  layer depth 100 name Tiles height 3 width 10 tileset walls x 0 y 0 :\n"
                                 "    data.packed :\n"
                                 "      -2147483648 -2147483648 1 2 3 4 5 6 7 8\n"
                                 "      1000000001 1000000002 1000000003 1000000004 1000000005 6 7 8 9 10\n"
                                 "      1000000001 1000000002 1000000003 1000000004 1000000005 6 7 8 9 10\n"
                                 "    end\n"
                                 "  end\n"
                                 "end\n";
    check_that((exported(REDDO2D_JSON_GAMEMAKER, s_wide) == REDDO2D_READ) &&
                   holds(s_file, "\"TileCompressedData\":[\n          -2,-2147483648,28,1,2,3,4,5,6,7,8,1000000001,"
                                 "1000000002,1000000003,1000000004,1000000005,6,7,8,9,10,\n          1000000001,"),
               "two equal tiles are a run where no other tile waits, and a line ends after 100 bytes");
}

// the file `file` of GameMaker comes in as a text that begins with `head`, and goes out with each of its bytes
static void bytes_checked(const char *file, const char *head, const char *what)
{
    const int in = imported(REDDO2D_JSON_GAMEMAKER, file) == REDDO2D_READ;
    const int begun = in && (s_notes[0] == '\0') &&
                      (EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = s_text, .cap = length_of(s_text),
                                  .other = head, .other_len = length_of(head), .other_cap = length_of(head)) != 0);
    const int whole = begun && (exported(REDDO2D_JSON_GAMEMAKER, s_text) == REDDO2D_READ) && same(s_file, file);
    check_that(whole, whole ? what : s_text);
}

// The files of the versions between 2.3 and 2024. Each one has an order of its own for its members
static void versions_checked(void)
{
    bytes_checked(
        "{\n  \"resourceType\": \"GMRoom\",\n  \"resourceVersion\": \"1.0\",\n  \"name\": \"start\",\n"
        "  \"isDnd\": false,\n  \"volume\": 1.0,\n  \"parentRoom\": null,\n  \"views\": [],\n  \"layers\": [\n"
        "    {\"resourceType\":\"GMRTileLayer\",\"resourceVersion\":\"1.1\",\"name\":\"Tiles\",\"tiles\":"
        "{\"TileDataFormat\":1,\"SerialiseWidth\":4,\"SerialiseHeight\":2,\"TileCompressedData\":[\n"
        "-2,5,2,1,\n2,-4,0,],},},\n  ],\n}",
        "format gamemaker2022\n", "the last row of the tiles of 2022 has the bracket on its line");
    bytes_checked("{\n  \"resourceType\": \"GMSpriteFrame\",\n  \"resourceVersion\": \"1.1\",\n  \"name\": \"a\",\n}",
                  "format gamemaker20", "a frame has its type first");
    bytes_checked("{\n  \"%Name\": \"start\",\n  \"creationCodeFile\": \"\",\n  \"isDnd\": false,\n  \"layers\": [],\n"
                  "  \"name\": \"start\",\n  \"resourceType\": \"GMRoom\",\n  \"resourceVersion\": \"2.0\",\n}",
                  "format gamemaker2023_11\n", "a room of 2023.11 has its name first, with a blank after each point");
    bytes_checked("\xef\xbb\xbf{\r\n  \"$GMRoom\":\"v1\",\r\n  \"%Name\":\"start\",\r\n  \"layers\":[],\r\n"
                  "  \"name\":\"start\",\r\n  \"resourceType\":\"GMRoom\",\r\n  \"resourceVersion\":\"2.0\",\r\n}\r\n",
                  "format gamemaker2024 tail 1 mark 1 crlf 1\n", "a file keeps the line ends of Windows and its mark");
}

// a file of a program that gives its members no fixed order
static void dragonbones_checked(void)
{
    static const char s_ske[] = "{\"frameRate\":24,\"isGlobal\":0,\"armature\":[{\"skin\":[{\"slot\":[{\"display\":[{"
                                "\"name\":\"a/arm\",\"transform\":"
                                "{\"y\":1.50,\"x\":-2}},{\"transform\":{},\"type\":\"mesh\",\"name\":\"b\",\"uvs\":[0,"
                                "1],\"vertices\":[1,2,3,4,5,6,7,8,9,"
                                "10,11,12,13,14,15,16,17,18]}],\"name\":\"arm\"}],\"name\":\"\"}],\"bone\":[{\"name\":"
                                "\"root\"}],\"slot\":[],\"name\":"
                                "\"hero\"}],\"version\":\"5.0\"}";
    const int in = imported(REDDO2D_JSON_DRAGONBONES, s_ske) == REDDO2D_READ;
    check_that(in && (s_root == REDDO2D_JSON_SKELETON) && (s_notes[0] == '\0') &&
                   holds(s_text, "        display name a/arm transform.y 1.50 transform.x -2\n") &&
                   holds(s_text, "        display transform {} type mesh name b uvs [0,1] :\n          vertices :\n") &&
                   holds(s_text, "    bone name root\n    set slot [] name hero\n  end\n  set version \"5.0\"\nend\n"),
               "a skeleton of DragonBones has its members in the order of its file");
    check_that((exported(REDDO2D_JSON_DRAGONBONES, s_text) == REDDO2D_READ) && same(s_file, s_ske),
               "and its file comes back");
    static const char s_other[] = "{\"armature\":[{\"bone\":[{\"name\":\"a\",\"mine\":{\"q\":1}},{\"name\":\"b\"}]}]}";
    check_that((imported(REDDO2D_JSON_DRAGONBONES, s_other) == REDDO2D_READ) && holds(s_text, "bone name b\n") &&
                   (exported(REDDO2D_JSON_DRAGONBONES, s_text) == REDDO2D_READ) && same(s_file, s_other),
               "a member that the ruleset does not have stays with its bone alone");
    trip_checked(REDDO2D_JSON_DRAGONBONES,
                 "format dragonbones variant 8\natlas width 256 height 128 name hero imagePath hero_tex.png :\n"
                 "  region width 40 height 12 y 1 name arm x 1\nend\n",
                 REDDO2D_JSON_ATLAS, "a texture atlas comes back");
}

static void ldtk_checked(void)
{
    // the first object is short, the second one is not, and the list of numbers is a long one
    static const char s_level[] = "{\n\t\"identifier\": \"A\",\n\t\"iid\": \"a-1\",\n\t\"uid\": 0,\n\t\"extra\": "
                                  "{ \"x\": 1, \"y\": [2,3], \"z\": {} },\n\t\"layerInstances\": []\n}";
    check_that((imported(REDDO2D_JSON_LDTK, s_level) == REDDO2D_READ) && (s_root == REDDO2D_JSON_LEVEL) &&
                   (s_notes[0] != '\0'),
               "an object with a line that LDtk does not write has a note");
    static const char s_kept[] = "{\n\t\"identifier\": \"A\",\n\t\"iid\": \"a-1\",\n\t\"uid\": 0,\n\t\"extra\": "
                                 "{ \"x\": 1, \"y\": [2,3], \"z\" : {} },\n\t\"layerInstances\": []\n}";
    check_that((imported(REDDO2D_JSON_LDTK, s_kept) == REDDO2D_READ) && (s_notes[0] == '\0') &&
                   holds(s_text, "extra object x 1 y [2,3] z {}") &&
                   (exported(REDDO2D_JSON_LDTK, s_text) == REDDO2D_READ) && same(s_file, s_kept),
               "a member that the ruleset does not have stays in its place");
    check_that((imported(REDDO2D_JSON_LDTK, "{\"a\":\"say \\\"hi\\\" & go\",\"b\":[true,null]}") == REDDO2D_READ) &&
                   holds(s_text, "\"say &quot;hi&quot; &amp; go\"") &&
                   (exported(REDDO2D_JSON_LDTK, s_text) == REDDO2D_READ) &&
                   same(s_file, "{\"a\":\"say \\\"hi\\\" & go\",\"b\":[true,null]}"),
               "a file with no blank comes back, with its quotes");
}

// The file `file` of an atlas comes in with no note, its text has the words `words`, and it goes out as the same file
static void atlas_checked(const char *file, const char *words, const char *what)
{
    const unsigned int in = imported(REDDO2D_JSON_TEXTUREPACKER, file);
    const int read = (in == REDDO2D_READ) && (s_notes[0] == '\0') && (s_root == REDDO2D_JSON_ATLAS);
    const int worded = read && holds(s_text, words);
    const int out = worded && (exported(REDDO2D_JSON_TEXTUREPACKER, s_text) == REDDO2D_READ) && same(s_file, file);
    check_that(out, (out || !worded) ? what : s_file);
}

static const char s_packer[] = "{\"frames\": {\n"
                               "\n"
                               "\"a b\":\n"
                               "{\n"
                               "\t\"frame\": {\"x\":2,\"y\":3,\"w\":32,\"h\":26},\n"
                               "\t\"rotated\": false,\n"
                               "\t\"pivot\": {\"x\":0.5,\"y\":0.5}\n"
                               "},\n"
                               "\"say \\\"b\\\"\":\n"
                               "{\n"
                               "\t\"frame\": {\"x\":36,\"y\":3,\"w\":8,\"h\":9},\n"
                               "\t\"rotated\": true,\n"
                               "\t\"vertices\": [[0,1],[2,3]]\n"
                               "}},\n"
                               "\"meta\": {\n"
                               "\t\"app\": \"https://www.codeandweb.com/texturepacker\",\n"
                               "\t\"size\": {\"w\":64,\"h\":32},\n"
                               "\t\"scale\": \"1\"\n"
                               "}\n"
                               "}\n";
static const char s_flash[] = "{\"frames\": [\n"
                              "\n"
                              "{\n"
                              "\t\"filename\": \"a0000\",\n"
                              "\t\"frame\": {\"x\":0,\"y\":0,\"w\":4,\"h\":4}\n"
                              "}\n"
                              ",{\n"
                              "\t\"filename\": \"a0001\",\n"
                              "\t\"frame\": {\"x\":4,\"y\":0,\"w\":4,\"h\":4}\n"
                              "}],\n"
                              "\"meta\": {\n"
                              "\t\"app\": \"Adobe Flash CS6\"\n"
                              "}\n"
                              "}\n";
static const char s_aseprite[] = "{ \"frames\": [\n"
                                 "   {\n"
                                 "    \"filename\": \"0\",\n"
                                 "    \"frame\": { \"x\": 0, \"y\": 0, \"w\": 32, \"h\": 26 },\n"
                                 "    \"duration\": 100\n"
                                 "   }\n"
                                 " ],\n"
                                 " \"meta\": {\n"
                                 "  \"app\": \"https://www.aseprite.org/\",\n"
                                 "  \"size\": { \"w\": 32, \"h\": 26 },\n"
                                 "  \"frameTags\": [\n"
                                 "  ],\n"
                                 "  \"slices\": [\n"
                                 "   { \"name\": \"hit\", \"keys\": [{ \"frame\": 0, \"bounds\": {\"x\": 1, \"y\": 2, "
                                 "\"w\": 3, \"h\": 4 }, \"pivot\": {\"x\": 1, \"y\": 1 } }] }\n"
                                 "  ]\n"
                                 " }\n"
                                 "}\n";
static const char s_script[] = "{\n"
                               "\t\"textures\": [\n"
                               "\t\t{\n"
                               "\t\t\t\"image\": \"a.png\",\n"
                               "\t\t\t\"scale\": 1,\n"
                               "\t\t\t\"frames\": [\n"
                               "\t\t\t\t{\n"
                               "\t\t\t\t\t\"filename\": \"a\",\n"
                               "\t\t\t\t\t\"frame\": {\n"
                               "\t\t\t\t\t\t\"x\": 1,\n"
                               "\t\t\t\t\t\t\"y\": 2\n"
                               "\t\t\t\t\t}\n"
                               "\t\t\t\t}\n"
                               "\t\t\t]\n"
                               "\t\t}\n"
                               "\t],\n"
                               "\t\"meta\": {\n"
                               "\t\t\"version\": \"3.0\"\n"
                               "\t}\n"
                               "}\n";

// the atlases of TexturePacker, of Adobe Flash and of Aseprite, and the refusals of a sprite with no name
static void atlases_checked(void)
{
    atlas_checked(s_packer, "  sprite \"say &quot;b&quot;\" frame.x 36 frame.y 3",
                  "a hash of TexturePacker comes back");
    atlas_checked(s_flash, "  sprite filename a0001 frame.x 4", "an array of Adobe Flash comes back");
    atlas_checked(s_aseprite, "slicekey frame 0 bounds.x 1", "a sheet of Aseprite comes back with its slices");
    atlas_checked(s_script, "  texture image a.png scale 1 :\n", "an atlas with a list of its textures comes back");
    atlas_checked("{\"frames\":{},\"meta\":{}}", "frames", "an atlas with no sprite and no blank comes back");
    check_that((exported(REDDO2D_JSON_TEXTUREPACKER,
                         "format texturepacker\natlas :\n  sprite \"a\" frame.x 1\n  sprite frame.x 2\nend\n") ==
                REDDO2D_WORD_COUNT) &&
                   (s_line == 4u),
               "each sprite of a hash has its name");
}

// the property list `file` comes in as a text with `words` and goes out with each of its bytes. It has notes or not
static void list_checked(const char *file, const char *words, int noted, const char *what)
{
    const unsigned int in = imported(REDDO2D_JSON_COCOS, file);
    const int told = (s_notes[0] != '\0') == (noted != 0);
    const int has = (in == REDDO2D_READ) && holds(s_text, words);
    const unsigned int out = (in == REDDO2D_READ) ? exported(REDDO2D_JSON_COCOS, s_text) : in;
    const int whole = has && told && (out == REDDO2D_READ) && same(s_file, file);
    check_that(whole, (whole || (in != REDDO2D_READ)) ? what : s_text);
}

#define CHECK_APPLE                                                                                                    \
    "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" "              \
    "\"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n<plist version=\"1.0\">\n"

static void lists_checked(void)
{
    list_checked(
        CHECK_APPLE "<dict>\n\t<key>texture</key>\n\t<dict>\n\t\t<key>width</key>\n\t\t<integer>64</integer>\n"
                    "\t</dict>\n\t<key>frames</key>\n\t<dict>\n\t\t<key>a.png</key>\n\t\t<dict>\n"
                    "\t\t\t<key>offsetX</key>\n\t\t\t<real>1</real>\n\t\t\t<key>offsetY</key>\n"
                    "\t\t\t<real>-0.5</real>\n\t\t\t<key>x</key>\n\t\t\t<integer>3</integer>\n\t\t</dict>\n"
                    "\t</dict>\n</dict>\n</plist>",
        "format cocos variant 1\natlas :\n  texture width 64\n  sprite \"a.png\" offsetX 1 offsetY -0.5 x 3\nend\n", 0,
        "a property list of the tools of Apple comes back, with its `real` numbers");
    list_checked("<plist version=\"1.0\">\n<!-- by hand -->\n<dict><key>frames</key>\n<dict>\n"
                 "<key>&lt;a&gt; &amp; \"b\"\\</key><dict><key>aliases</key><array/>"
                 "<key>note</key><string>one\n two\\</string><key>empty</key><string></string>"
                 "<key>blank</key><string> </string><key>rows</key><array><integer>1</integer><real>2.5</real></array>"
                 "</dict></dict></dict></plist>\n",
                 "note \"one&#10; two\\\" empty \"\"", 1,
                 "a property list by hand comes back, with its comment, its entities, its quotes and its line ends");
    check_that(imported(REDDO2D_JSON_COCOS, "<plist><dict><key>a</key><date>2026</date></dict></plist>") ==
                   REDDO2D_UNKNOWN,
               "an element that no atlas has is a refusal");
    check_that(imported(REDDO2D_JSON_COCOS, "<plist><dict><key>a</key></dict></plist>") == REDDO2D_UNKNOWN,
               "a key with no value is a refusal");
    check_that((imported(REDDO2D_JSON_COCOS, "<plist>\n<dict>\n</plist>") == REDDO2D_MARKUP) && (s_line == 3u),
               "an element that does not close is a refusal at its line");
}

// whether the file `file` of RPG Maker comes back with each byte and with no note, and what its root is
static int rpgmaker_trips(const char *file, unsigned int root)
{
    return (imported(REDDO2D_JSON_RPGMAKER, file) == REDDO2D_READ) && (s_notes[0] == '\0') && (s_root == root) &&
           (exported(REDDO2D_JSON_RPGMAKER, s_text) == REDDO2D_READ) && same(s_file, file);
}

static void rpgmaker_checked(void)
{
    static const char s_map[] =
        "{\n\"displayName\":\"\",\"encounterList\":[],\"height\":2,\"width\":2,\n"
        "\"data\":[1,2,3,4,5,6,7,8],\n\"events\":[\nnull,\n"
        "{\"id\":1,\"name\":\"a b\",\"pages\":[{\"list\":[{\"code\":101,\"indent\":0,"
        "\"parameters\":[\"A\",0]},{\"code\":0,\"indent\":0,\"parameters\":[]}]}],\"x\":3}\n]\n}";
    check_that(rpgmaker_trips(s_map, REDDO2D_JSON_MAP), "a map of RPG Maker comes back with its lines");
    check_that(holds(s_text, "  data :\n    1 2\n    3 4\n    5 6\n    7 8\n  end\n") &&
                   holds(s_text, "    item null\n") && holds(s_text, "        command code 0 indent 0 parameters []\n"),
               "a row of tiles, a number with no event and a command have their lines");
    check_that(
        rpgmaker_trips("{\n\"encounterList\":[],\"width\":1,\n\"data\":[0],\n\"events\":[\n]\n}", REDDO2D_JSON_MAP),
        "a map with no event comes back");
    check_that(
        rpgmaker_trips("[\nnull,\n{\"id\":1,\"name\":\"\"},\n{\"id\":2,\"flags\":[16,0]}\n]", REDDO2D_JSON_ASSET),
        "a list of the database comes back with a line for each thing");
    check_that(rpgmaker_trips("{\"gameTitle\":\"a\",\"list\":[{\"b\":true}]}", REDDO2D_JSON_ASSET),
               "a file on one line comes back");
    check_that(rpgmaker_trips("{\n  \"encounterList\": [],\n  \"width\": 2,\n  \"data\": [\n    1,\n    2\n  ],\n"
                              "  \"events\": [\n    null\n  ]\n}\n",
                              REDDO2D_JSON_MAP) &&
                   holds(s_text, "format rpgmaker variant 1 tail 1\n"),
               "a map with each value on its line is a variant");
}

// a key that no member has, and a body with no end, in a text with the order of the file
static void order_refused(void)
{
    check_that((exported(REDDO2D_JSON_DRAGONBONES, "format dragonbones\nskeleton :\n  armature length 1\nend\n") ==
                REDDO2D_UNKNOWN) &&
                   (s_line == 3u),
               "a key that no member has is a refusal at its line");
    check_that(exported(REDDO2D_JSON_DRAGONBONES, "format dragonbones\nskeleton :\n  armature name a :\n") ==
                   REDDO2D_MARKUP,
               "a body with no end is a refusal");
}

// the refusal `answer` of the text `text` of GameMaker at the line `line`
static void refusal_checked(const char *text, unsigned int answer, unsigned int line, const char *what)
{
    const unsigned int given = exported(REDDO2D_JSON_GAMEMAKER, text);
    check_that((given == answer) && (s_line == line), what);
}

#define CHECK_MAP "format gamemaker2024\nmap name start parent folders/Rooms.yy height 64 width 64"

static void refusals_checked(void)
{
    refusal_checked("map name start\n", REDDO2D_NO_HEAD, 1u, "the first statement names the format");
    refusal_checked("format ldtk\n", REDDO2D_NO_HEAD, 1u, "the format is one of the program");
    refusal_checked("format gamemaker2024\nfog\n", REDDO2D_NO_HEAD, 2u, "the root is a thing of the format");
    refusal_checked("format gamemaker2024\nmap name start\n", REDDO2D_WORD_COUNT, 2u,
                    "a member with no default has its key");
    refusal_checked(CHECK_MAP " mood 3\n", REDDO2D_UNKNOWN, 2u, "a key is one of its record");
    refusal_checked(CHECK_MAP " :\n  fog\nend\n", REDDO2D_UNKNOWN, 3u, "a statement is one of its record");
    refusal_checked(CHECK_MAP " :\n  view\n", REDDO2D_MARKUP, 4u, "a body has its end");
    check_that((imported(REDDO2D_JSON_GAMEMAKER, "{\n\"a\":1,\n\"b\"\n}") == REDDO2D_MARKUP) && (s_line == 4u),
               "a member with no value is no JSON");
    check_that(imported(REDDO2D_JSON_GAMEMAKER, "{\"a\":fog}") == REDDO2D_MARKUP, "a value is one of JSON");
}

// the text `text` of the JSON of Tiled as a file, and that file as a text again
static void kept_checked(const char *text, const char *what)
{
    s_keeps = 1;
    check_that((exported(REDDO2D_JSON_TILED, text) == REDDO2D_READ) &&
                   (imported(REDDO2D_JSON_TILED, s_file) == REDDO2D_READ) &&
                   (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = s_text, .other = text, .cap = CHECK_TEXT) != 0),
               what);
    s_keeps = 0;
}

// whether s_file has the member with the bytes of its text
static int file_keeps(void)
{
    static const char s_member[] = "{\"reddo.text\":\"";
    return EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = s_file, .cap = CHECK_TEXT, .other = s_member,
                      .other_len = length_of(s_member), .other_cap = length_of(s_member)) != 0;
}

// A text of the JSON of Tiled that a person wrote comes back, with each thing that the file has no place for
static void texts_checked(void)
{
    static const char s_plain[] = "{ \"height\":1,\n \"infinite\":false,\n \"layers\":[],\n \"type\":\"map\",\n"
                                  " \"width\":2\n}";
    static char s_own[CHECK_TEXT];
    static char s_by_hand[CHECK_TEXT];
    check_that(imported(REDDO2D_JSON_TILED, s_plain) == REDDO2D_READ, "a small map of Tiled reads");
    (void)EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = s_own, .src = s_text, .cap = CHECK_TEXT);
    kept_checked(s_own, "a text of the import comes back");
    check_that(!file_keeps(), "and its file has no member for it");
    VerbaLinea line = mmgr_line_over(s_by_hand, CHECK_TEXT);
    mmgr_line_put(&line, "; by hand -- \"with\" a \\ and a \t tab\n\n");
    mmgr_line_put(&line, s_own);
    mmgr_line_put(&line, "map width 2\n; the last line, with no line end");
    (void)mmgr_line_finish(&line);
    kept_checked(s_by_hand, "comments, an empty line and a line after the root come back");
    check_that(file_keeps(), "and the first member of the root has them");
    (void)exported(REDDO2D_JSON_TILED, s_by_hand);
    check_that(!file_keeps() &&
                   (EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = s_notes, .cap = CHECK_TEXT,
                               .other = "no part of it: map width 2\n", .other_len = 27u, .other_cap = 27u) != 0),
               "an export that does not keep them has a note for the line after the root");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    gamemaker_checked();
    rooms_checked();
    lines_checked();
    bodies_checked();
    packed_checked();
    versions_checked();
    ldtk_checked();
    dragonbones_checked();
    atlases_checked();
    lists_checked();
    rpgmaker_checked();
    order_refused();
    refusals_checked();
    texts_checked();
    return check_ended();
}

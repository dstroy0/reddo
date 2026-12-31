// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// atlas_convert_test.c: the check of a JSON atlas as an atlas that a game plays from. The check compares each byte of
// the atlas with the bytes that it must have. It has names with an index, a turned image, a trimmed one, and an origin.
// Then come the tags of Aseprite in each direction, two pages, and names that come to one region. Last are an XML
// atlas and the PLIST atlases of Cocos2d
#include "../../../../../../includes/reddo/reddo2d/atlas_convert.h"
#include "../../../../../../includes/reddo/reddo2d/json_text.h"
#include "../../../../../../includes/reddo/reddo2d/map_text.h"
#include "../../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "platform/platform.h"

// the bytes of a text of the check at most
#define CHECK_TEXT 16384u
static char s_text[CHECK_TEXT];
static char s_atlas[CHECK_TEXT];
static unsigned int s_line;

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

// the atlas `file` as an atlas of a game into s_atlas: the answer. A file that begins with `<` is an XML atlas, and one
// that begins with `<plist` is a PLIST atlas
static unsigned int converted(const char *file)
{
    PlatformText text;
    PlatformText notes;
    PlatformText atlas;
    unsigned int root = 0u;
    platform_text_begun(&text, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    platform_text_begun(&notes, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    platform_text_begun(&atlas, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const int listed = EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = file, .cap = CHECK_TEXT, .other = "<plist",
                                  .other_cap = 7u) != 0;
    const int marked = !listed && (file[0] == '<');
    unsigned int answer =
        marked ? EMBED_CALL(reddo2d_map_text.imported, Reddo2dMapTextCfg, .text = file, .length = length_of(file),
                            .program = REDDO2D_MAP_TEXT_STARLING, .text_out = &text, .notes_out = &notes,
                            .owner = g_view_owner, .line_out = &s_line)
               : EMBED_CALL(reddo2d_json_text.imported, Reddo2dJsonTextCfg, .text = file, .length = length_of(file),
                            .program = listed ? REDDO2D_JSON_COCOS : REDDO2D_JSON_TEXTUREPACKER, .text_out = &text,
                            .notes_out = &notes, .owner = g_view_owner, .root_out = &root, .line_out = &s_line);
    platform_text_ended(&notes);
    text_kept(&text, s_text);
    const Reddo2dAtlasConvertCfg cfg = {.text = s_text,
                                        .length = length_of(s_text),
                                        .image = "own.png",
                                        .text_out = &atlas,
                                        .owner = g_view_owner,
                                        .line_out = &s_line};
    if (answer == REDDO2D_READ)
    {
        answer = marked   ? reddo2d_atlas_xml_converted(&cfg)
                 : listed ? reddo2d_atlas_plist_converted(&cfg)
                          : reddo2d_atlas_converted(&cfg);
    }
    text_kept(&atlas, s_atlas);
    return answer;
}

// whether the JSON atlas `file` gives the atlas `atlas`
static void atlas_checked(const char *file, const char *atlas, const char *what)
{
    check_that((converted(file) == REDDO2D_READ) &&
                   EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = s_atlas, .other = atlas, .cap = CHECK_TEXT),
               what);
}

static void packer_checked(void)
{
    atlas_checked("{\"frames\":{\n"
                  "\"walk_00.png\":{\"frame\":{\"x\":2,\"y\":3,\"w\":10,\"h\":20},\"rotated\":true,\"trimmed\":true,"
                  "\"spriteSourceSize\":{\"x\":4,\"y\":5,\"w\":10,\"h\":20},\"sourceSize\":{\"w\":30,\"h\":40},"
                  "\"pivot\":{\"x\":0.5,\"y\":1}},\n"
                  "\"walk_01.png\":{\"frame\":{\"x\":40,\"y\":3,\"w\":10,\"h\":20},\"rotated\":false,"
                  "\"trimmed\":false,\"spriteSourceSize\":{\"x\":0,\"y\":0,\"w\":10,\"h\":20},"
                  "\"sourceSize\":{\"w\":10,\"h\":20}},\n"
                  "\"ui/key_a.png\":{\"frame\":{\"x\":60,\"y\":3,\"w\":8,\"h\":8},\"anchor\":{\"x\":0.25,\"y\":0}},\n"
                  "\"v1.5\":{\"frame\":{\"x\":70,\"y\":3,\"w\":8,\"h\":8}}},\n"
                  "\"meta\":{\"app\":\"a\",\"image\":\"hero.png\",\"size\":{\"w\":128,\"h\":64},\"scale\":\"1\"}}",
                  "hero.png\nsize: 128, 64\n"
                  "walk\n  index: 00\n  bounds: 2, 3, 10, 20\n  offsets: 4, 15, 30, 40\n  rotate: 270\n"
                  "  pivot: 11, 35\n"
                  "walk\n  index: 01\n  bounds: 40, 3, 10, 20\n"
                  "ui/key_a\n  bounds: 60, 3, 8, 8\n  pivot: 2, 0\n"
                  "v1.5\n  bounds: 70, 3, 8, 8\n",
                  "an atlas of TexturePacker gives its frames, its turn, its offsets and its origins");
    atlas_checked("{\"frames\":[{\"filename\":\"a\",\"frame\":{\"x\":1,\"y\":2,\"w\":3,\"h\":4}}],"
                  "\"meta\":{\"app\":\"a\"}}",
                  "own.png\nsize: 0, 0\na\n  bounds: 1, 2, 3, 4\n",
                  "an atlas that names no image takes the name of the caller");
    atlas_checked("{\"frames\":[{\"filename\":\"a\",\"frame\":{\"x\":1,\"y\":2,\"w\":3,\"h\":4}}],"
                  "\"meta\":{\"app\":\"a\",\"image\":\"C:\\\\art\\\\tank.png\"}}",
                  "tank.png\nsize: 0, 0\na\n  bounds: 1, 2, 3, 4\n",
                  "a page with the whole path of a machine takes the name of its file");
    atlas_checked("{\"frames\":[{\"filename\":\"a\",\"frame\":{\"x\":1,\"y\":2,\"w\":3,\"h\":4}}],"
                  "\"meta\":{\"app\":\"a\",\"image\":\"art/tank.png\"}}",
                  "art/tank.png\nsize: 0, 0\na\n  bounds: 1, 2, 3, 4\n",
                  "a page in a folder beside the atlas keeps its path");
    atlas_checked("{\"textures\":[{\"image\":\"one.png\",\"size\":{\"w\":8,\"h\":8},\"frames\":[{\"filename\":\"a_1\","
                  "\"frame\":{\"x\":0,\"y\":0,\"w\":8,\"h\":8}}]},{\"image\":\"two.png\",\"size\":{\"w\":16,\"h\":8},"
                  "\"frames\":[{\"filename\":\"a_2\",\"frame\":{\"x\":0,\"y\":0,\"w\":16,\"h\":8}}]}],"
                  "\"meta\":{\"app\":\"a\"}}",
                  "one.png\nsize: 8, 8\na\n  index: 1\n  bounds: 0, 0, 8, 8\n"
                  "\ntwo.png\nsize: 16, 8\na\n  index: 2\n  bounds: 0, 0, 16, 8\n",
                  "a list of textures gives a page for each");
}

// a sheet of Aseprite with three frames, whose tag `one` has the direction and the name of the arguments
#define CHECK_FRAME(place_, name_)                                                                                     \
    "{\"filename\":\"" name_ "\",\"frame\":{\"x\":" place_ ",\"y\":0,\"w\":1,\"h\":1},\"duration\":100}"
#define CHECK_SHEET(tag_, direction_)                                                                                  \
    "{\"frames\":[" CHECK_FRAME("0", "hero 0.ase") "," CHECK_FRAME("1", "hero 1.ase") "," CHECK_FRAME(                 \
        "2", "hero 2.ase") "],\"meta\":{\"app\":\"a\",\"image\":\"h.png\",\"size\":{\"w\":3,\"h\":1},"                 \
                           "\"frameTags\":[{\"name\":\"" tag_ "\",\"from\":0,\"to\":2,\"direction\":\"" direction_     \
                           "\"}]}}"
#define CHECK_REGION(name_, index_, place_)                                                                            \
    name_ "\n  index: " index_ "\n  bounds: " place_ ", 0, 1, 1\n  duration: 100\n"
#define CHECK_HERO                                                                                                     \
    "h.png\nsize: 3, 1\n" CHECK_REGION("hero", "0", "0") CHECK_REGION("hero", "1", "1") CHECK_REGION("hero", "2", "2")

static void tags_checked(void)
{
    atlas_checked(CHECK_SHEET("run", "forward"),
                  CHECK_HERO CHECK_REGION("run", "0", "0") CHECK_REGION("run", "1", "1") CHECK_REGION("run", "2", "2"),
                  "a tag is an animation of its name, and each frame has its time");
    atlas_checked(CHECK_SHEET("run", "reverse"),
                  CHECK_HERO CHECK_REGION("run", "0", "2") CHECK_REGION("run", "1", "1") CHECK_REGION("run", "2", "0"),
                  "a tag with `reverse` goes from its last frame to its first");
    atlas_checked(CHECK_SHEET("run", "pingpong"),
                  CHECK_HERO CHECK_REGION("run", "0", "0") CHECK_REGION("run", "1", "1") CHECK_REGION("run", "2", "2")
                      CHECK_REGION("run", "3", "1"),
                  "a tag with `pingpong` goes there and back, each end once");
    atlas_checked(CHECK_SHEET("run", "pingpong_reverse"),
                  CHECK_HERO CHECK_REGION("run", "0", "2") CHECK_REGION("run", "1", "1") CHECK_REGION("run", "2", "0")
                      CHECK_REGION("run", "3", "1"),
                  "a tag with `pingpong_reverse` starts at its last frame");
}

// the XML atlases of Starling: a turned image, cut edges, the digits of Adobe Animate, and a pivot
static void starling_checked(void)
{
    atlas_checked(
        "<TextureAtlas imagePath=\"sea.png\" width=\"64\" height=\"32\">\n"
        "<SubTexture name=\"crab10000\" x=\"1\" y=\"2\" width=\"20\" height=\"10\" frameX=\"-4\" frameY=\"-5\" "
        "frameWidth=\"30\" frameHeight=\"40\" rotated=\"true\" pivotX=\"15\" pivotY=\"40\"/>\n"
        "<SubTexture name=\"crab10001\" x=\"30\" y=\"2\" width=\"10\" height=\"20\" frameX=\"-0\" frameY=\"0\" "
        "frameWidth=\"0\" frameHeight=\"0\"/>\n"
        "<SubTexture name=\"salt &amp; sand_2.png\" x=\"50\" y=\"2\" width=\"8\" height=\"9\"/>\n</TextureAtlas>\n",
        "sea.png\nsize: 64, 32\n"
        "crab1\n  index: 0000\n  bounds: 1, 2, 10, 20\n  offsets: 4, 15, 30, 40\n  rotate: 270\n"
        "  pivot: 11, 35\n"
        "crab1\n  index: 0001\n  bounds: 30, 2, 10, 20\n  pivot: 15, 40\n"
        "salt & sand\n  index: 2\n  bounds: 50, 2, 8, 9\n",
        "an XML atlas gives its upright sizes, its frames, and the pivot of an animation to each image of it");
    atlas_checked("<TextureAtlas><SubTexture name=\"a\" x=\"1\" y=\"2\" width=\"3\" height=\"4\"/></TextureAtlas>",
                  "own.png\nsize: 0, 0\na\n  bounds: 1, 2, 3, 4\n",
                  "an XML atlas that names no image takes the name of the caller");
    check_that((converted("<TextureAtlas>\n<SubTexture name=\"a\" x=\"wide\"/>\n</TextureAtlas>") != REDDO2D_READ) &&
                   (s_line == 2u),
               "a number that does not read is a refusal at its line");
}

// the PLIST atlases of Cocos2d: the members of each format, a turned image, an alias and an anchor
static void cocos_checked(void)
{
    atlas_checked("<plist><dict><key>frames</key><dict><key>a &amp; b_1.png</key><dict><key>aliases</key><array>"
                  "<string>c.png</string></array><key>anchor</key><string>{0.5,0.25}</string><key>spriteOffset</key>"
                  "<string>{-2,3.5}</string><key>spriteSize</key><string>{10,21}</string><key>spriteSourceSize</key>"
                  "<string>{20,40}</string><key>textureRect</key><string>{{1,2},{10,21}}</string>"
                  "<key>textureRotated</key><true/></dict></dict><key>metadata</key><dict><key>format</key>"
                  "<integer>3</integer><key>realTextureFileName</key><string>sea.png</string><key>size</key>"
                  "<string>{64,32}</string></dict></dict></plist>",
                  "sea.png\nsize: 64, 32\n"
                  "a & b\n  index: 1\n  bounds: 1, 2, 10, 21\n  offsets: 3, 13, 20, 40\n  rotate: 270\n  pivot: 7, 24\n"
                  "c\n  bounds: 1, 2, 10, 21\n  offsets: 3, 13, 20, 40\n  rotate: 270\n  pivot: 7, 24\n",
                  "format 3 gives its turn, its offsets, its anchor and an image for each alias");
    atlas_checked("<plist><dict><key>frames</key><dict><key>a</key><dict><key>frame</key><string>{{1,2},{9,8}}</string>"
                  "<key>offset</key><string>{0,0}</string><key>rotated</key><false/><key>sourceColorRect</key>"
                  "<string>{{6,1},{9,8}}</string><key>sourceSize</key><string>{20,10}</string></dict></dict>"
                  "<key>metadata</key><dict><key>format</key><integer>2</integer></dict></dict></plist>",
                  "own.png\nsize: 0, 0\na\n  bounds: 1, 2, 9, 8\n  offsets: 6, 1, 20, 10\n",
                  "format 2 takes the exact corner from the box of the cut image");
    atlas_checked(
        "<plist><dict><key>texture</key><dict><key>width</key><integer>64</integer><key>height</key>"
        "<integer>32</integer></dict><key>frames</key><dict><key>a</key><dict><key>x</key><integer>1</integer>"
        "<key>y</key><integer>2</integer><key>width</key><integer>9</integer><key>height</key>"
        "<integer>8</integer><key>offsetX</key><real>1</real><key>offsetY</key><real>-0.5</real>"
        "<key>originalWidth</key><integer>-20</integer><key>originalHeight</key><integer>10</integer></dict>"
        "</dict></dict></plist>",
        "own.png\nsize: 64, 32\na\n  bounds: 1, 2, 9, 8\n  offsets: 6, 1, 20, 10\n",
        "format 0 has its numbers apart, and half a pixel goes to the pixel before it");
    check_that(converted("<plist><dict><key>frames</key><dict><key>a</key><dict><key>offset</key><string>{0,0}</string>"
                         "</dict></dict></dict></plist>") == REDDO2D_NUMBER,
               "an image with no place on the page is a refusal");
}

// names that come to one region twice, and a text that is no atlas
static void twice_checked(void)
{
    atlas_checked("{\"frames\":[{\"filename\":\"a_1.png\",\"frame\":{\"x\":0,\"y\":0,\"w\":1,\"h\":1}},"
                  "{\"filename\":\"a_01.png\",\"frame\":{\"x\":1,\"y\":0,\"w\":1,\"h\":1}}],\"meta\":{\"app\":\"a\"}}",
                  "own.png\nsize: 0, 0\na_1.png\n  bounds: 0, 0, 1, 1\na_01.png\n  bounds: 1, 0, 1, 1\n",
                  "two images of one name and one index keep their whole names");
    atlas_checked(CHECK_SHEET("hero", "forward"),
                  "h.png\nsize: 3, 1\nhero 0.ase\n  bounds: 0, 0, 1, 1\n  duration: 100\n"
                  "hero 1.ase\n  bounds: 1, 0, 1, 1\n  duration: 100\n"
                  "hero 2.ase\n  bounds: 2, 0, 1, 1\n  duration: 100\n" CHECK_REGION("hero", "0", "0")
                      CHECK_REGION("hero", "1", "1") CHECK_REGION("hero", "2", "2"),
                  "a tag with the name of the images keeps its animation, and the images keep their whole names");
    check_that(converted("{\"frames\":[{\"filename\":\"a\",\"frame\":{\"x\":0,\"y\":0,\"w\":1,\"h\":1}},"
                         "{\"filename\":\"a\",\"frame\":{\"x\":1,\"y\":0,\"w\":1,\"h\":1}}],"
                         "\"meta\":{\"app\":\"a\"}}") == REDDO2D_TWICE,
               "two images of one whole name are a refusal");
    check_that(converted("{\"frames\":[{\"filename\":\"a:b\",\"frame\":{\"x\":0,\"y\":0,\"w\":1,\"h\":1}}],"
                         "\"meta\":{\"app\":\"a\"}}") == REDDO2D_UNKNOWN,
               "a name that an atlas cannot hold is a refusal");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    packer_checked();
    tags_checked();
    starling_checked();
    cocos_checked();
    twice_checked();
    return check_ended();
}

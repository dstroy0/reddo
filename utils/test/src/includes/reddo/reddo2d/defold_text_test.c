// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// defold_text_test.c: the check of the text of a file of Defold. A file goes into the text and comes back with each
// byte. So does one with a text inside a string, with lists, with comments, with blanks of its own, and with the line
// ends of Windows. Then come the atlas of a game from an atlas and from a tile source, and the map of a game from a
// tile map. Last are the refusals, each with its line
#include "../../../../../../includes/reddo/reddo2d/atlas_convert.h"
#include "../../../../../../includes/reddo/reddo2d/defold_text.h"
#include "../../../../../../includes/reddo/reddo2d/map.h"
#include "../../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "platform/platform.h"

// the bytes of a text of the check at most
#define CHECK_TEXT 8192u
static char s_text[CHECK_TEXT];
static char s_back[CHECK_TEXT];
static char s_notes[CHECK_TEXT];
static unsigned int s_line;

static unsigned int length_of(const char *text)
{
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = CHECK_TEXT);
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

static unsigned int imported(const char *file)
{
    PlatformText text;
    PlatformText notes;
    platform_text_begun(&text, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    platform_text_begun(&notes, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_defold_text.imported, Reddo2dDefoldTextCfg, .text = file, .length = length_of(file),
                   .text_out = &text, .notes_out = &notes, .owner = g_view_owner, .line_out = &s_line);
    text_kept(&notes, s_notes);
    text_kept(&text, s_text);
    return answer;
}

static unsigned int exported(const char *from)
{
    PlatformText text;
    platform_text_begun(&text, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_defold_text.exported, Reddo2dDefoldTextCfg, .text = from, .length = length_of(from),
                   .text_out = &text, .owner = g_view_owner, .line_out = &s_line);
    text_kept(&text, s_back);
    return answer;
}

static int same(const char *one, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = one, .other = other, .cap = CHECK_TEXT) != 0;
}

static int has(const char *text, const char *part)
{
    return EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = text, .cap = length_of(text), .other = part,
                      .other_len = length_of(part), .other_cap = length_of(part)) != 0;
}

// whether the file `file` comes back with each byte and with no note
static int trips(const char *file)
{
    return (imported(file) == REDDO2D_READ) && (s_notes[0] == '\0') && (exported(s_text) == REDDO2D_READ) &&
           same(s_back, file);
}

static void files_checked(void)
{
    check_that(trips("images {\n  image: \"/a.png\"\n}\nmargin: 0\nextrude_borders: 2\n") &&
                   same(s_text, "format defold\nimages :\n  image \"/a.png\"\nend\nmargin 0\nextrude_borders 2\n"),
               "an atlas comes back, and a message is a statement with a body");
    check_that(trips("data: \"type: \\\"sprite\\\"\\n\"\n  \"size {\\n\"\n  \"  x: 1.0\\n\"\n  \"}\\n\"\n  \"\"\n") &&
                   same(s_text, "format defold\ndata message :\n  type \"sprite\"\n  size :\n    x 1.0\n  end\nend\n"),
               "a text inside a string has its own statements");
    check_that(trips("data: \"a: \\\"b: \\\\\\\"c\\\\\\\"\\\\n\\\"\\n\\\"\\\"\\n\"\n  \"\"\n"),
               "a string with a text in a text comes back");
    check_that(trips("data: \"x: 1\\n\"\n") && has(s_text, "data packed :\n  x 1\nend\n"),
               "such a text in one piece has its own word");
    check_that(trips("data: \"no text\"\ntext: \"one\\n\"\n  \"two & \\\"three\\\"\"\n") &&
                   has(s_text, "data \"no text\"\ntext string :\n  part \"one\\n\"\n") &&
                   has(s_text, "  part \"two &amp; &quot;three&quot;\"\n"),
               "a string with another text stays as it is, with each of its pieces");
}

static void values_checked(void)
{
    check_that(trips("a: [1, 2.5, -3]\nb: [{\n  c: X\n}, {\n}]\nd: 'one \"two\"'\ne: {\n}\nend: 5\n") &&
                   has(s_text, "a list 1 2.5 -3\nb list :\n  item :\n    c X\n  end\n  item :\n  end\nend\n") &&
                   has(s_text, "d single \"one &quot;two&quot;\"\ne colon :\nend\nset end 5\n"),
               "a list, a single quote, a colon and a field with the name of a statement come back");
    check_that(trips("# by hand\nx:1 y : 2\n\n\nz {w: 3}") && has(s_text, "format defold\nblank ") &&
                   has(s_text, "comment \"# by hand\"\nx 1\ny 2\nz :\n  w 3\nend\n"),
               "a file with comments and blanks of its own comes back");
    check_that(trips("a: 1\r\nb {\r\n  c: \"d\"\r\n}\r\n") && has(s_text, "format defold\r\na 1\r\n"),
               "a file with the line ends of Windows comes back");
    check_that(trips(""), "an empty file comes back");
    check_that((exported("; by hand\nformat defold\n\nimages :\n  image \"/b.png\"\nend\n") == REDDO2D_NO_HEAD) &&
                   (exported("format defold\n; by hand\nimages :\n  image \"/b.png\"\nend\n") == REDDO2D_READ) &&
                   same(s_back, "images {\n  image: \"/b.png\"\n}\n"),
               "a text that a person wrote gives a file with the blanks of Defold");
}

// the size of an image of the check, whose project is one folder up. It is `sized` of atlas_convert.h
static int image_sized(void *context, const char *path, unsigned int *up, unsigned int *width, unsigned int *height)
{
    (void)context;
    *up = 1u;
    *width = 64u;
    *height = 32u;
    return !same(path, "/none.png");
}

// the file `file` as the atlas of a game into s_back: the answer
static unsigned int converted(const char *file)
{
    PlatformText text;
    PlatformText notes;
    if (imported(file) != REDDO2D_READ)
    {
        return REDDO2D_UNREAD;
    }
    platform_text_begun(&text, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    platform_text_begun(&notes, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const Reddo2dAtlasConvertCfg cfg = {.text = s_text,
                                        .length = length_of(s_text),
                                        .image = "s.png",
                                        .sized = image_sized,
                                        .text_out = &text,
                                        .notes_out = &notes,
                                        .owner = g_view_owner,
                                        .line_out = &s_line};
    const unsigned int answer = reddo2d_atlas_defold_converted(&cfg);
    text_kept(&notes, s_notes);
    text_kept(&text, s_back);
    return answer;
}

static void atlas_checked(void)
{
    check_that(
        (converted("images {\n  image: \"/art/hat_normal.png\"\n  pivot_x: 0.25\n}\nanimations {\n  id: \"walk\"\n"
                   "  images {\n    image: \"/a.png\"\n  }\n  images {\n    image: \"/art/hat_normal.png\"\n  }\n"
                   "  playback: PLAYBACK_LOOP_BACKWARD\n  fps: 24\n}\nrename_patterns: \"_normal=,hat=cat\"\n") ==
         REDDO2D_READ) &&
            same(s_back, "../a.png\nsize: 64, 32\nwalk\n  bounds: 0, 0, 64, 32\n  index: 1\n  duration: 41\n\n"
                         "../art/hat_normal.png\nsize: 64, 32\ncat\n  bounds: 0, 0, 64, 32\n  pivot: 16, 16\n"
                         "walk\n  bounds: 0, 0, 64, 32\n  index: 0\n  duration: 42\n"),
        "an image has its new name and its pivot, and an animation goes back with its times");
    check_that(
        (converted("image: \"/t.png\"\ntile_width: 8\ntile_height: 8\ntile_margin: 1\ntile_spacing: 2\n"
                   "animations {\n  id: \"a\"\n  start_tile: 5\n  end_tile: 7\n"
                   "  playback: PLAYBACK_LOOP_PINGPONG\n  fps: 10\n  flip_horizontal: 1\n}\n") == REDDO2D_READ) &&
            has(s_back, "a\n  bounds: 49, 1, 8, 8\n  index: 0\n") &&
            has(s_back, "a\n  bounds: 1, 13, 8, 8\n  index: 1\n") &&
            has(s_back, "a\n  bounds: 13, 13, 8, 8\n  index: 2\n") &&
            has(s_back, "a\n  bounds: 1, 13, 8, 8\n  index: 3\n") && has(s_notes, "`a` has a flip"),
        "a tile source has its tiles by their margin and their spacing, and a flip is a note");
    check_that((converted("name: \"x\"\ninstances {\n  id: \"a\"\n}\n") == REDDO2D_READ) && (s_back[0] == '\0'),
               "another file of Defold gives no atlas");
    check_that((converted("images {\n  image: \"/none.png\"\n}\n") == REDDO2D_NO_IMAGE) && (s_line == 2u),
               "an image that is not there is a refusal at its line");
    check_that(
        converted("image: \"/t.png\"\ntile_width: 32\ntile_height: 32\nanimations {\n  id: \"a\"\n  frames: 3\n}\n") ==
            REDDO2D_RANGE,
        "a tile past the image is a refusal");
}

// the tile source of the check for each path but `/none.tilesource`. It is `file` of atlas_convert.h
static int source_loaded(void *context, const char *path, char **bytes, embed_word *size)
{
    static const char s_source[] = "image: \"/t.png\"\ntile_width: 8\ntile_height: 8\ntile_margin: 1\ntile_spacing: 2\n"
                                   "convex_hulls {\n  index: 0\n  count: 0\n  collision_group: \"\"\n}\n"
                                   "convex_hulls {\n  index: 0\n  count: 4\n  collision_group: \"solid\"\n}\n";
    (void)context;
    *size = EMBED_SIZEOF(s_source) - 1u;
    *bytes = same(path, "/none.tilesource")
                 ? EMBED_NULL
                 : (char *)g_platform_guard->temporary_buf_alloc(EMBED_SIZEOF(s_source), g_view_owner);
    if (*bytes != EMBED_NULL)
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = *bytes, .src = s_source, .bytes = EMBED_SIZEOF(s_source));
    }
    return *bytes != EMBED_NULL;
}

// the tile map `file` as a map text into s_back: the answer
static unsigned int mapped(const char *file)
{
    PlatformText text;
    if (imported(file) != REDDO2D_READ)
    {
        return REDDO2D_UNREAD;
    }
    platform_text_begun(&text, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const Reddo2dAtlasConvertCfg cfg = {.text = s_text,
                                        .length = length_of(s_text),
                                        .sized = image_sized,
                                        .file = source_loaded,
                                        .text_out = &text,
                                        .owner = g_view_owner,
                                        .line_out = &s_line};
    const unsigned int answer = reddo2d_map_defold_converted(&cfg);
    text_kept(&text, s_back);
    return answer;
}

static void maps_checked(void)
{
    static Reddo2dMap s_map;
    check_that(mapped("tile_set: \"/t.tilesource\"\nlayers {\n  id: \"front\"\n  z: 0.5\n  is_visible: 0\n  cell {\n"
                      "    x: -1\n    y: 2\n    tile: 1\n    h_flip: 1\n  }\n}\nlayers {\n  id: \"back\"\n  z: -0.5\n"
                      "  cell {\n    x: 0\n    y: 1\n    tile: 0\n    rotate90: 1\n  }\n  cell {\n    x: 0\n    y: 2\n"
                      "    tile: 2\n    v_flip: 1\n    rotate90: 1\n  }\n}\n") == REDDO2D_READ,
               "a tile map of Defold gives a map");
    check_that(
        same(s_back,
             "map version 1.10 orientation orthogonal renderorder right-down width 2 height 2 tilewidth 8 "
             "tileheight 8 infinite 0 :\n"
             "  tileset firstgid 1 name tiles tilewidth 8 tileheight 8 spacing 4 margin 1 tilecount 10 columns 5 :\n"
             "    image source \"../t.png\" width 64 height 32\n"
             "    tile id 1 :\n      properties :\n        property name \"solid\" type bool value true\n"
             "      end\n    end\n  end\n"
             "  layer id 1 name \"back\" width 2 height 2 :\n    data encoding csv :\n"
             "      0 536870915\n      0 2684354561\n    end\n  end\n"
             "  layer id 2 name \"front\" width 2 height 2 visible 0 :\n    data encoding csv :\n"
             "      2147483650 0\n      0 0\n    end\n  end\nend\n"),
        "its layers go by their height, its rows go down, and a tile has its flips and its group");
    check_that((EMBED_CALL(reddo2d_map.read, Reddo2dMapCfg, .text = s_back, .length = length_of(s_back), .map = &s_map,
                           .owner = g_view_owner, .line_out = &s_line) == REDDO2D_READ),
               "a game reads that map");
    EMBED_CALL(reddo2d_map.ended, Reddo2dMapCfg, .map = &s_map, .owner = g_view_owner);
    check_that((mapped("tile_set: \"/none.tilesource\"\nlayers {\n  id: \"a\"\n  z: 0\n  cell {\n    x: 0\n    y: 0\n"
                       "    tile: 0\n  }\n}\n") == REDDO2D_NO_IMAGE) &&
                   (mapped("tile_set: \"/t.tilesource\"\nlayers {\n  id: \"a\"\n  z: 0\n}\n") == REDDO2D_READ) &&
                   (s_back[0] == '\0'),
               "a map with no tile source is a refusal, and one with no cell gives no map");
}

static void refusals_checked(void)
{
    check_that((imported("a {\n  b: 1\n") == REDDO2D_UNREAD) && (imported("a: \"b\n") == REDDO2D_UNREAD) &&
                   (imported("a: 1\n}\n") == REDDO2D_UNREAD) && (s_line == 2u),
               "a bracket or a quote with no pair is a refusal at its line");
    check_that((imported("a 1\n") == REDDO2D_UNREAD) && (imported("a:\n") == REDDO2D_UNREAD),
               "a value with no colon and a field with no value are refusals");
    check_that((exported("atlas :\n") == REDDO2D_NO_HEAD) && (exported("format defold\na\n") == REDDO2D_WORD_COUNT) &&
                   (s_line == 2u) && (exported("format defold\na 1 2\n") == REDDO2D_WORD_COUNT),
               "another text, a field with no value and words after a value are refusals");
    check_that((exported("format defold\na :\n  b 1\n") == REDDO2D_BLOCK) &&
                   (exported("format defold\nend\n") == REDDO2D_BLOCK) &&
                   (exported("format defold\na string :\n  b 1\nend\n") == REDDO2D_UNKNOWN),
               "a body with no end, an end with no body and a statement in the wrong body are refusals");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    files_checked();
    values_checked();
    atlas_checked();
    maps_checked();
    refusals_checked();
    return check_ended();
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// sprite_text_test.c: the check of the sprite text. A text goes out as a file of Aseprite, and that file comes in as
// the same text. The text has each kind of chunk: layers, cels, a tilemap with its tileset, palettes, tags, slices and
// the data with properties of each type.
//
// The bytes of a small file are as the specification of Aseprite gives them. A chunk that the format does not have, and
// one with more bytes than its fields, stay as their bytes. Last are the refusals, each with its line
#include "../../../../../../includes/reddo/reddo2d/sprite_text.h"
#include "../../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform.h"

// the bytes of a text or of a file of the check at most
#define CHECK_TEXT 32768u
static char s_file[CHECK_TEXT];
static char s_text[CHECK_TEXT];
static char s_again[CHECK_TEXT];
static char s_notes[CHECK_TEXT];
static unsigned int s_size;
static unsigned int s_line;

static unsigned int length_of(const char *text)
{
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = CHECK_TEXT);
}

// The bytes of `text` into `out` of CHECK_TEXT bytes with a 0 after them, and then the end of `text`. The answer is
// their count, 0 for more than fit
static unsigned int text_kept(PlatformText *text, char *out)
{
    const unsigned long long size = platform_text_size(text);
    const unsigned long long kept = (size < CHECK_TEXT) ? size : 0ULL;
    const int whole = platform_text_read(text, 0ULL, out, kept);
    // the count is below CHECK_TEXT
    const unsigned int count = whole ? (unsigned int)kept : 0u;
    out[count] = '\0';
    platform_text_ended(text);
    return count;
}

// the sprite text `text` as a file into s_file, with its size into s_size: the answer
static unsigned int exported(const char *text)
{
    PlatformText file;
    platform_text_begun(&file, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_sprite_text.exported, Reddo2dSpriteTextCfg, .text = text, .length = length_of(text),
                   .text_out = &file, .owner = g_view_owner, .line_out = &s_line);
    s_size = text_kept(&file, s_file);
    return answer;
}

// the `size` bytes of s_file as a text into s_text, with its notes into s_notes: the answer
static unsigned int imported(unsigned int size)
{
    PlatformText text;
    PlatformText notes;
    platform_text_begun(&text, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    platform_text_begun(&notes, CHECK_TEXT, platform_place_g_program_owner, PLATFORM_TIER_MOVABLE);
    const unsigned int answer =
        EMBED_CALL(reddo2d_sprite_text.imported, Reddo2dSpriteTextCfg, .text = s_file, .length = size,
                   .text_out = &text, .notes_out = &notes, .owner = g_view_owner, .line_out = &s_line);
    (void)text_kept(&notes, s_notes);
    (void)text_kept(&text, s_text);
    return answer;
}

static int same(const char *one, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = one, .other = other, .cap = CHECK_TEXT) != 0;
}

// the trip of the text `text` into a file and back, with no note
static void trip_checked(const char *text, const char *what)
{
    const unsigned int out = exported(text);
    const unsigned int in = (out == REDDO2D_READ) ? imported(s_size) : out;
    const int whole = (in == REDDO2D_READ) && (s_notes[0] == '\0') && same(s_text, text);
    check_that(whole, (whole || (in != REDDO2D_READ)) ? what : s_text);
}

// A sprite of 4 bytes for each pixel, with a group, a cel, a link to it, a precise size, and an early raw image
static const char s_pixels[] =
    "sprite width 2 height 2 depth 32 layerOpacity true speed 100 colors 256 :\n"
    "  frame duration 100 :\n"
    "    profile type sRGB\n"
    "    layer visible true editable true type group name \"body &amp; &quot;arm&quot;\"\n"
    "    layer visible true level 1 blend multiply opacity 128 name \"arm\"\n"
    "    cel layer 1 x -1 y 3 type image z -2 width 2 height 2 :\n"
    "      row ff0000ff 00ff00ff\n"
    "      row 0000ff80 00000000\n"
    "    end\n"
    "    precise bounds true x 0.5 y -1.25 width 2 height 2\n"
    "    cel layer 1 width 1 height 1 :\n"
    "      row 01020304\n"
    "    end\n"
    "    tags :\n"
    "      tag to 1 direction pingpong repeat 3 color 0a0b0c name \"walk\"\n"
    "    end\n"
    "    data color 11223344\n"
    "  end\n"
    "  frame duration 50 :\n"
    "    cel layer 1 type link\n"
    "    slice nine true pivot true name \"head\" :\n"
    "      key width 2 height 2 centerX 1 centerY 0 centerWidth 1 centerHeight 1 pivotX -1 pivotY 5\n"
    "    end\n"
    "  end\n"
    "end\n";

// a sprite of one byte for each pixel, with a palette of each kind, a tileset and a tilemap
static const char s_tiles[] =
    "sprite width 2 height 2 depth 8 speed 100 transparent 3 colors 2 pixelWidth 1 pixelHeight 1 gridWidth 16 "
    "gridHeight 16 :\n"
    "  frame duration 100 :\n"
    "    palette size 2 :\n"
    "      color rgba 000000ff\n"
    "      color rgba ffffff80 name \"snow\"\n"
    "    end\n"
    "    colors :\n"
    "      packet :\n"
    "        row 000000 ffffff\n"
    "      end\n"
    "    end\n"
    "    external :\n"
    "      file id 1 type properties name \"publisher/name\"\n"
    "    end\n"
    "    tileset inside true zeroEmpty true count 2 tileWidth 2 tileHeight 1 name \"walls\" :\n"
    "      row 00 00\n"
    "      row 01 01\n"
    "    end\n"
    "    layer visible true type tilemap name \"map\" tileset 0\n"
    "    cel type tilemap width 1 height 2 :\n"
    "      row 1\n"
    "      row 536870913\n"
    "    end\n"
    "  end\n"
    "end\n";

// the data of a sprite with a property of each type
static const char s_properties[] = "sprite width 1 height 1 depth 16 :\n"
                                   "  frame :\n"
                                   "    data text \"two&#10;lines\" :\n"
                                   "      properties 0 :\n"
                                   "        property \"truth\" bool true\n"
                                   "        property \"low\" int8 -128\n"
                                   "        property \"top\" uint8 255\n"
                                   "        property \"short\" int16 -2\n"
                                   "        property \"long\" uint64 18446744073709551615\n"
                                   "        property \"least\" int64 -9223372036854775808\n"
                                   "        property \"step\" fixed 1.5\n"
                                   "        property \"real\" float 0.100000001\n"
                                   "        property \"small\" double 8.1249999999999994e-12\n"
                                   "        property \"text\" string \"a word\"\n"
                                   "        property \"box\" rect 1 -2 3 4\n"
                                   "        property \"id\" uuid 000102030405060708090a0b0c0d0e0f\n"
                                   "        property \"list\" vector uint16 :\n"
                                   "          item 7\n"
                                   "          item 8\n"
                                   "        end\n"
                                   "        property \"mixed\" vector mixed :\n"
                                   "          item bool false\n"
                                   "          item vector point :\n"
                                   "            item 1 2\n"
                                   "          end\n"
                                   "        end\n"
                                   "        property \"none\" vector int8\n"
                                   "        property \"inner\" map :\n"
                                   "          property \"deep\" size 5 6\n"
                                   "        end\n"
                                   "      end\n"
                                   "      properties 4\n"
                                   "    end\n"
                                   "  end\n"
                                   "end\n";

static void trips_checked(void)
{
    trip_checked(s_pixels, "a sprite of colors comes back: its layers, its cels, its tags and its slices");
    trip_checked(s_tiles, "a sprite with a palette comes back: its colors, its tileset and its tilemap");
    trip_checked(s_properties, "the properties of each type come back");
    trip_checked("sprite width 9 height 8 depth 32\n", "a sprite with no frame comes back");
}

// the bytes of a small file, by the specification
static void bytes_checked(void)
{
    static const unsigned char s_frame[] = {
        // the size of the frame, its mark, the count of its chunks, its time, 2 zeros and the later count
        0x34, 0, 0, 0, 0xfa, 0xf1, 1, 0, 100, 0, 0, 0, 1, 0, 0, 0,
        // the size of the chunk, its type 2004, the flags, the type, the level and the size of a layer
        0x24, 0, 0, 0, 0x04, 0x20, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        // the blend, the opacity, 3 zeros, and the name with its count of bytes
        1, 0, 255, 0, 0, 0, 12, 0, 'b', 'a', 'c', 'k', 'g', 'r', 'o', 'u', 'n', 'd', ' ', '1'};
    const unsigned int answer =
        exported("sprite width 3 height 2 depth 8 :\nframe duration 100 :\n"
                 "layer visible true editable true blend multiply name \"background 1\"\nend\nend\n");
    check_that((answer == REDDO2D_READ) && (s_size == (128u + EMBED_SIZEOF(s_frame))) &&
                   (EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_file + 128, .other = s_frame,
                               .bytes = EMBED_SIZEOF(s_frame)) == 0),
               "a frame and a layer have the bytes of the specification");
    // Explicit cast reads the bytes of the file with no sign
    const unsigned char *const head = (const unsigned char *)s_file;
    check_that((head[0] == (128u + EMBED_SIZEOF(s_frame))) && (head[4] == 0xe0u) && (head[5] == 0xa5u) &&
                   (head[6] == 1u) && (head[8] == 3u) && (head[10] == 2u) && (head[12] == 8u),
               "the header has the size of the file, its mark, its frames and the size of the sprite");
}

static void bare_checked(void)
{
    static const char s_bare[] = "sprite width 1 height 1 depth 8 :\n"
                                 "  frame :\n"
                                 "    chunk 2017 :\n"
                                 "      row 0102\n"
                                 "    end\n"
                                 "    chunk 2004 :\n"
                                 "      row 01\n"
                                 "    end\n"
                                 "  end\n"
                                 "end\n";
    const int out = exported(s_bare) == REDDO2D_READ;
    check_that(out && (imported(s_size) == REDDO2D_READ) && same(s_text, s_bare) &&
                   same(s_notes, "144: a chunk that stays as its bytes: 2017\n"
                                 "152: a chunk that stays as its bytes: 2004\n"),
               "a chunk that the format does not have, and a layer with too few bytes, stay as their bytes");
    // the mark of a file, and a frame that passes the end of the file
    s_file[4] = 'x';
    check_that(imported(s_size) == REDDO2D_MARKUP, "bytes with another mark are no file of Aseprite");
    (void)exported(s_bare);
    check_that((imported(s_size - 4u) == REDDO2D_UNREAD) && (imported(64u) == REDDO2D_MARKUP),
               "a file that ends inside a frame, and one that ends inside its header, do not import");
}

// the refusal `answer` of the sprite text `text` at the line `line`
static void refusal_checked(const char *text, unsigned int answer, unsigned int line, const char *what)
{
    const unsigned int given = exported(text);
    check_that((given == answer) && (s_line == line), what);
}

#define CHECK_CEL "sprite width 2 height 1 depth 8 :\nframe :\nlayer name \"a\"\ncel type image width 2 height 1 :\n"

static void refusals_checked(void)
{
    refusal_checked("frame\n", REDDO2D_NO_HEAD, 1u, "the first statement is the sprite");
    refusal_checked("sprite width 2 height 1 depth 24\n", REDDO2D_RANGE, 1u, "a pixel has 1, 2 or 4 bytes");
    refusal_checked("sprite width 2 height 1 depth 8 mood 3\n", REDDO2D_UNKNOWN, 1u, "a key is one of its record");
    refusal_checked("sprite width 70000 height 1 depth 8\n", REDDO2D_RANGE, 1u, "a width has 2 bytes");
    refusal_checked("sprite width\n", REDDO2D_WORD_COUNT, 1u, "a key has a value");
    refusal_checked("sprite width 1 height 1 depth 8 :\nframe :\nfog\nend\nend\n", REDDO2D_UNKNOWN, 3u,
                    "a statement is one of the format");
    refusal_checked(CHECK_CEL "row 01\nend\nend\nend\n", REDDO2D_RANGE, 6u, "an image has the pixels of its size");
    refusal_checked(CHECK_CEL "row 01 0g\nend\nend\nend\n", REDDO2D_NUMBER, 5u, "a pixel is hex digits");
    refusal_checked(CHECK_CEL "row 01 02\n", REDDO2D_MARKUP, 5u, "a body has its end");
    check_that(exported("sprite width 1 height 1 depth 8\nsprite\n") == REDDO2D_READ,
               "a line after the sprite is no part of the file");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    trips_checked();
    bytes_checked();
    bare_checked();
    refusals_checked();
    return check_ended();
}

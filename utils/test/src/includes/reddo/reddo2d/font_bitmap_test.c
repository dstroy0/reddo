// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// font_bitmap_test.c: the check of the bitmap font of a game. A font of three characters reads from a text of each form
// that has its words. Its characters draw with their colors at the size of the font and at twice the size. Its kernings
// move the pen, and a clip cuts an image. A packed font takes its shape from one channel. Last are the refusals
#include "../../../../../../includes/reddo/reddo2d/font_bitmap.h"
#include "../../../check/check.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "platform/platform.h"

#define CHECK_SIDE 16u
#define CHECK_RED 0xffff0000u
#define CHECK_GREEN 0xff00ff00u
#define CHECK_BLACK 0xff000000u
static Reddo2dFontBitmap s_font;
static Color s_pixels[CHECK_SIDE * CHECK_SIDE];
static unsigned int s_line;

// a font of 4 pixels with hard pixels: A is a red and a green pixel, B is a pixel one line down, and a blank
#define CHECK_CHARS                                                                                                    \
    "char id 66 x 2 y 0 width 1 height 1 xoffset 1 yoffset 2 xadvance 3 page 0 chnl 15\n"                              \
    "char id 32 x 0 y 0 width 0 height 0 xoffset 0 yoffset 0 xadvance 2 page 0 chnl 15\n"                              \
    "char id 65 x 0 y 0 width 2 height 1 xoffset 0 yoffset 1 xadvance 3 page 0 chnl 15\n"                              \
    "char id -1 x 0 y 0 width 1 height 1 page 0\n"
static const char s_lines[] = "font text\ninfo face \"A\" size -4 smooth 0\ncommon lineHeight 5 base 3 packed 0\n"
                              "page id 0 file \"a &amp; b.png\"\nchars count 4\n" CHECK_CHARS
                              "kernings count 1\nkerning first 65 second 66 amount -1\n";
static const char s_xml[] =
    "font :\n  info size 4 smooth 0\n  common lineHeight 5 base 3\n  pages :\n"
    "    page id 0 file p.png\n  end\n  chars count 4 :\n" CHECK_CHARS "  end\nend\nindent \"\\t\"\n";

static unsigned int length_of(const char *text)
{
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = 4096u);
}

static unsigned int font_of(const char *text)
{
    return EMBED_CALL(reddo2d_font_bitmap.read, Reddo2dFontBitmapCfg, .font = &s_font, .text = text,
                      .length = length_of(text), .owner = g_view_owner, .line_out = &s_line);
}

static void font_ended(void)
{
    EMBED_CALL(reddo2d_font_bitmap.ended, Reddo2dFontBitmapCfg, .font = &s_font, .owner = g_view_owner);
}

static unsigned int asked(unsigned int code)
{
    return EMBED_CALL(reddo2d_font_bitmap.asked, Reddo2dFontBitmapCfg, .font = &s_font, .code = code);
}

// the page of the font: a red, a green and a clear pixel, whose color holds a shape in its green channel
static void paged(Color third)
{
    Color *const pixels = (Color *)g_platform_guard->persistent_buf_alloc(3u * EMBED_SIZEOF(Color), g_view_owner);
    pixels[0] = CHECK_RED;
    pixels[1] = CHECK_GREEN;
    pixels[2] = third;
    s_font.pages[0] = (Raster){.width = 3u, .height = 1u, .pixels = pixels};
}

static void sized(unsigned int size)
{
    EMBED_CALL(reddo2d_font_bitmap.sized, Reddo2dFontBitmapCfg, .font = &s_font, .size = size);
}

static unsigned int made(void)
{
    return EMBED_CALL(reddo2d_font_bitmap.drawn, Reddo2dFontBitmapCfg, .font = &s_font, .owner = g_view_owner);
}

// the character at the place `glyph` over a black raster at `x`, `y`, inside a clip of `clip` pixels
static void shown(unsigned int glyph, embed_i32 x, embed_i32 y, embed_i32 clip)
{
    Raster raster = {.width = CHECK_SIDE, .height = CHECK_SIDE, .pixels = s_pixels};
    for (unsigned int at = 0u; at < (CHECK_SIDE * CHECK_SIDE); at += 1u)
    {
        s_pixels[at] = CHECK_BLACK;
    }
    EMBED_CALL(reddo2d_font_bitmap.over, Reddo2dFontBitmapCfg, .font_read = &s_font, .glyph = glyph, .x = x, .y = y,
               .clip = {0, 0, clip, clip}, .raster = &raster);
}

static void drawn_checked(void)
{
    check_that((font_of(s_lines) == REDDO2D_READ) && (s_font.glyphs_count == 3u) && (s_font.kernings_count == 1u) &&
                   (s_font.pages_count == 1u) && (s_font.paths[0][2] == '&') && (s_font.paths[0][3] == ' '),
               "a font reads its characters, its kernings and its page, and passes over the character -1");
    paged(0x80ffffffu);
    sized(4u);
    const unsigned int letter = asked(65u);
    const unsigned int other = asked(66u);
    check_that((letter == 1u) && (other == 2u) && (asked(67u) == REDDO2D_NONE),
               "a text finds each character by number");
    check_that((made() == REDDO2D_READ) && (s_font.baseline == 3) && (s_font.glyphs[letter].top == 2) &&
                   (s_font.glyphs[letter].advance == REDDO2D_FIXED(3)),
               "a character has its place above the baseline and its advance");
    shown(letter, 1, 1, 16);
    check_that((s_pixels[CHECK_SIDE + 1u] == CHECK_RED) && (s_pixels[CHECK_SIDE + 2u] == CHECK_GREEN) &&
                   (s_pixels[CHECK_SIDE + 3u] == CHECK_BLACK),
               "a character draws with its colors");
    shown(other, 0, 0, 16);
    check_that(s_pixels[0] == 0xff808080u, "a clear pixel lets the picture show through");
    shown(letter, -1, 0, 16);
    check_that((s_pixels[0] == CHECK_GREEN) && (s_pixels[1] == CHECK_BLACK), "an edge of the picture cuts a character");
    shown(letter, 0, 0, 1);
    check_that((s_pixels[0] == CHECK_RED) && (s_pixels[1] == CHECK_BLACK), "a clip cuts it too");
    check_that((EMBED_CALL(reddo2d_font_bitmap.kerned, Reddo2dFontBitmapCfg, .font_read = &s_font, .before = letter,
                           .glyph = other) == REDDO2D_FIXED(-1)) &&
                   (EMBED_CALL(reddo2d_font_bitmap.kerned, Reddo2dFontBitmapCfg, .font_read = &s_font, .before = other,
                               .glyph = letter) == 0) &&
                   (EMBED_CALL(reddo2d_font_bitmap.kerned, Reddo2dFontBitmapCfg, .font_read = &s_font,
                               .before = REDDO2D_NONE, .glyph = other) == 0),
               "a kerning is for its two characters in their order");
    sized(8u);
    (void)asked(65u);
    check_that((made() == REDDO2D_READ) && (s_font.glyphs[letter].drawn_width == 4u) &&
                   (s_font.glyphs[letter].advance == REDDO2D_FIXED(6)) && (s_font.glyphs[letter].top == 4),
               "twice the size gives twice the image, the advance and the place");
    shown(letter, 0, 0, 16);
    check_that((s_pixels[1] == CHECK_RED) && (s_pixels[2] == CHECK_GREEN) && (s_pixels[CHECK_SIDE + 3u] == CHECK_GREEN),
               "a font of hard pixels keeps them as squares");
    font_ended();
}

static void forms_checked(void)
{
    check_that((font_of(s_xml) == REDDO2D_READ) && (s_font.glyphs_count == 3u) && (s_font.size == 4.0f),
               "the text of an XML file gives the same font");
    font_ended();
    check_that(font_of("font text\ninfo size 4\ncommon lineHeight 4 base 3 packed 1\npage id 0 file p.png\n"
                       "char id 65 x 1 y 0 width 1 height 1 chnl 2\nchar id 66 x 0 y 0 width 1 height 1 chnl 2\n") ==
                   REDDO2D_READ,
               "a packed font reads");
    paged(0u);
    sized(4u);
    (void)asked(65u);
    (void)asked(66u);
    check_that(made() == REDDO2D_READ, "a packed font draws");
    shown(0u, 0, 0, 16);
    const Color shape = s_pixels[0];
    shown(1u, 0, 0, 16);
    check_that((shape == 0xffffffffu) && (s_pixels[0] == CHECK_BLACK),
               "a packed character is white in its own channel");
    font_ended();
    check_that(font_of("font text\ncommon lineHeight 4 base 3 alphaChnl 4 redChnl 0\npage id 0 file p.png\n"
                       "char id 65 x 0 y 0 width 1 height 1\nchar id 66 x 1 y 0 width 1 height 1\n") == REDDO2D_READ,
               "a font with no `info` takes the height of its line as its size");
    paged(0u);
    sized(4u);
    (void)asked(65u);
    (void)asked(66u);
    (void)made();
    shown(0u, 0, 0, 16);
    const Color grey = s_pixels[0];
    shown(1u, 0, 0, 16);
    check_that((grey == 0xffffffffu) && (s_pixels[0] == CHECK_BLACK), "an alpha that is a constant is no shape");
    font_ended();
}

static void refusals_checked(void)
{
    check_that((font_of("; a font\natlas :\n") == REDDO2D_NO_HEAD) && (s_line == 2u), "another text is a refusal");
    check_that((font_of("font text\ncommon lineHeight 4\nchar id A\n") == REDDO2D_NUMBER) && (s_line == 3u),
               "a number that does not read is a refusal at its line");
    check_that(font_of("font text\ncommon lineHeight 4\nchar id 65 width 1 height 1 page 1\n") == REDDO2D_NAME_UNKNOWN,
               "a character on a page that is not there is a refusal");
    check_that(font_of("font text\ncommon lineHeight 4\nchar id 65\nchar id 65\n") == REDDO2D_TWICE,
               "a character has one image");
    check_that(font_of("font text\nchar id 65\n") == REDDO2D_RANGE, "a font must have a size");
    check_that(font_of("font text\npage id 64 file a.png\n") == REDDO2D_TABLE_FULL, "a font has 64 pages at most");
    check_that(font_of("font text\ncommon lineHeight 4\npage id 0 file p.png\nchar id 65 x 3 y 0 width 1 height 1\n") ==
                   REDDO2D_READ,
               "a box past its page reads");
    paged(0u);
    sized(4u);
    (void)asked(65u);
    check_that(made() == REDDO2D_RANGE, "and it is a refusal where a text asks for it");
    font_ended();
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    drawn_checked();
    forms_checked();
    refusals_checked();
    return check_ended();
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// font_bitmap.h: the bitmap font of a font text (font_text.h), as a game draws its texts with it. The font has its
// characters and its kernings in two sorted tables, and an image for each page.
//
// A text asks for each of its characters at one size. Then one call makes the image of each character that a text asked
// for. It copies the box of the character out of its page and gives it the size (font_bitmap.c)
#ifndef REDDO2D_FONT_BITMAP_H
#define REDDO2D_FONT_BITMAP_H
#include "embed_dispatch_layout.h"
#include "graphics/compositor/compositor.h"
#include "graphics/raster/raster.h"
#include "locus_carcerum/locus_carcerum.h"
#include "reddo2d.h"

typedef struct Reddo2dFontBitmapCfg Reddo2dFontBitmapCfg;

// the pages of a font at most, and the bytes of the path of one with its end
#define REDDO2D_FONT_PAGES 64u
#define REDDO2D_FONT_PATH 256u

// Where a pixel of a page has the shape of a character, as the statement `common` tells. It is in the color and the
// alpha, or in the one channel that the character names. The third is the red channel, where the alpha is a constant
#define REDDO2D_FONT_COLORED 0u
#define REDDO2D_FONT_PACKED 1u
#define REDDO2D_FONT_GREY 2u

// A character. It has its number in Unicode, its box on its page, its page and its channel. Then come its offsets and
// its advance in pixels of the font. `used` is 1 for one that a text asked for, and `advance` is its advance in 16.16
// at the size.
//
// Last is its image: its size, its left from the pen, its top above the baseline, and the place of its first pixel
typedef struct
{
    embed_u32 id;
    unsigned int x;
    unsigned int y;
    unsigned int width;
    unsigned int height;
    unsigned int page;
    unsigned int channel;
    float xoffset;
    float yoffset;
    float xadvance;
    unsigned int used;
    embed_i32 advance;
    unsigned int drawn_width;
    unsigned int drawn_height;
    embed_i32 left;
    embed_i32 top;
    embed_u64 place;
} Reddo2dFontGlyph;

// a kerning: the numbers of its two characters in one word, the first one in the high half, and its pixels
typedef struct
{
    embed_u64 pair;
    float amount;
} Reddo2dFontKerning;

// A bitmap font: its tables with their counts in one cell, and its pages with their paths. `size` is the size that the
// font has on its pages, and `line_height` and `base` are those of `common`. `smooth` is 0 for a font of hard pixels.
//
// `ratio` is the size of the texts over the size of the font, and `baseline` is the baseline from the top of a text in
// whole pixels. `drawn` is the cell of the images of its characters
typedef struct
{
    void *cell;
    Reddo2dFontGlyph *glyphs;
    unsigned int glyphs_count;
    Reddo2dFontKerning *kernings;
    unsigned int kernings_count;
    char paths[REDDO2D_FONT_PAGES][REDDO2D_FONT_PATH];
    Raster pages[REDDO2D_FONT_PAGES];
    unsigned int pages_count;
    float size;
    float line_height;
    float base;
    unsigned int smooth;
    unsigned int form;
    float ratio;
    embed_i32 baseline;
    Color *drawn;
} Reddo2dFontBitmap;

// The font text of `length` bytes at `text` read into `font`, with its tables in one cell of `owner` on the persistent
// tier. The caller puts the image of each path into `pages`, and `ended` gives it back. The answer is REDDO2D_READ, or
// one of these refusals at the line in `line_out`:
// - REDDO2D_NO_HEAD for a text whose first statement is not `font`
// - REDDO2D_NUMBER or REDDO2D_RANGE for a number that does not read, and for a font with no size and no line height
// - REDDO2D_NAME_UNKNOWN for a character on a page that the font does not have
// - REDDO2D_TWICE for a second character of one number
// - REDDO2D_TABLE_FULL past REDDO2D_FONT_PAGES, REDDO2D_TEXT_LONG for a path past its bound, or REDDO2D_NO_CELL
unsigned int reddo2d_font_bitmap_read(const Reddo2dFontBitmapCfg *args);
// the font `font` made ready for texts at `size` pixels, with no character asked for
void reddo2d_font_bitmap_sized(const Reddo2dFontBitmapCfg *args);
// the place of the character `code` in the table of `font_read`, REDDO2D_NONE for none
unsigned int reddo2d_font_bitmap_found(const Reddo2dFontBitmapCfg *args);
// The place of the character `code` in the table of `font`, and it marks the character as used. REDDO2D_NONE is
// none
unsigned int reddo2d_font_bitmap_asked(const Reddo2dFontBitmapCfg *args);
// the pixels in 16.16 that the pen moves between the characters at the places `before` and `glyph`, 0 for no kerning
embed_i32 reddo2d_font_bitmap_kerned(const Reddo2dFontBitmapCfg *args);
// The image of each character that a text asked for, in one cell of `owner` on the persistent tier. The answer is
// REDDO2D_READ, REDDO2D_RANGE for a box that passes its page, REDDO2D_TOO_LARGE, or REDDO2D_NO_CELL
unsigned int reddo2d_font_bitmap_drawn(const Reddo2dFontBitmapCfg *args);
// The image of the character at the place `glyph` put over `raster` with its top left at `x`, `y`, inside `clip`
void reddo2d_font_bitmap_over(const Reddo2dFontBitmapCfg *args);
// each cell of `font` given back to `owner`, the pages too
void reddo2d_font_bitmap_ended(const Reddo2dFontBitmapCfg *args);

struct Reddo2dFontBitmapCfg
{
    Reddo2dFontBitmap *font;
    const Reddo2dFontBitmap *font_read;
    const char *text;
    unsigned int length;
    unsigned int size;
    unsigned int code;
    unsigned int before;
    unsigned int glyph;
    embed_i32 x;
    embed_i32 y;
    CompositorRect clip;
    Raster *raster;
    const CellOwner *owner;
    unsigned int *line_out;
};

typedef struct
{
    unsigned int (*read)(const Reddo2dFontBitmapCfg *args);
    void (*sized)(const Reddo2dFontBitmapCfg *args);
    unsigned int (*found)(const Reddo2dFontBitmapCfg *args);
    unsigned int (*asked)(const Reddo2dFontBitmapCfg *args);
    embed_i32 (*kerned)(const Reddo2dFontBitmapCfg *args);
    unsigned int (*drawn)(const Reddo2dFontBitmapCfg *args);
    void (*over)(const Reddo2dFontBitmapCfg *args);
    void (*ended)(const Reddo2dFontBitmapCfg *args);
} Reddo2dFontBitmapNs;
EMBED_TABLE_LAYOUT(Reddo2dFontBitmapNs, read, sized, found, asked, kerned, drawn, over, ended);
EMBED_TABLE_STORAGE Reddo2dFontBitmapNs reddo2d_font_bitmap EMBED_UNUSED = {
    .read = reddo2d_font_bitmap_read,
    .sized = reddo2d_font_bitmap_sized,
    .found = reddo2d_font_bitmap_found,
    .asked = reddo2d_font_bitmap_asked,
    .kerned = reddo2d_font_bitmap_kerned,
    .drawn = reddo2d_font_bitmap_drawn,
    .over = reddo2d_font_bitmap_over,
    .ended = reddo2d_font_bitmap_ended,
};

#endif

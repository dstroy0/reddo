// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// studio_text.c: a text drawn as pixels of the sprite. The font is one of the system or one of a file. The outline of a
// glyph gives the share of each pixel that it covers. The text floats over the canvas, as a paste does
#include "studio.h"

#include "base/arith/arith.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "graphics/font/font.h"
#include "graphics/font/font_families.h"
#include "platform/platform.h"
#include "text/utf8/utf8.h"

// the bytes of a font file at most, and those of its ranges
#define TEXT_FONT_BYTES (1ULL << 26u)
#define TEXT_RANGE_BYTES ((unsigned long long)FONT_RANGES * 3ULL * EMBED_SIZEOF(unsigned int))
// the character in place of one that the font does not have
#define TEXT_MISSING 0x3fu
#define TEXT_LINE_FEED 0x0au

// A text on its way to an image. It has the font with the cell of its file, and the outline of one glyph. Then the
// scale of the font, the pen, and the box of the pixels so far. `image` is EMBED_NULL while the box grows
typedef struct
{
    Font font;
    unsigned char *file;
    FontContours *contours;
    float scale;
    float pen;
    int baseline;
    int smooth;
    int whole;
    int left;
    int top;
    int right;
    int bottom;
    Color color;
    PixelImage *image;
} TextPage;

// the path of the font of the options: a file of the reader, or the face of a family of the system in its style
static void font_path_put(const StudioText *text, char path[PATH_MAX_LEN])
{
    char paths[4][PATH_MAX_LEN];
    VerbaLinea line = mmgr_line_over(path, PATH_MAX_LEN);
    if (text->face == STUDIO_FACE_FILE)
    {
        mmgr_line_put(&line, text->font);
        (void)mmgr_line_finish(&line);
        return;
    }
    if (text->face == STUDIO_FACE_MONO)
    {
        EMBED_CALL(font_families.monospace, FontFamiliesCfg, .paths = paths);
    }
    else
    {
        EMBED_CALL(font_families.sans, FontFamiliesCfg, .paths = paths);
    }
    const unsigned int style = ((text->bold != 0u) ? 1u : 0u) + ((text->italic != 0u) ? 2u : 0u);
    // a family with no face of the style draws with its regular one
    mmgr_line_put(&line, (paths[style][0] != 0) ? paths[style] : paths[0]);
    (void)mmgr_line_finish(&line);
}

static int page_opened(TextPage *page, const StudioText *text, const char *path)
{
    unsigned long long size = 0ULL;
    unsigned long long got = 0ULL;
    if ((path[0] == 0) || !platform_file_size(path, &size) || (size > TEXT_FONT_BYTES))
    {
        return 0;
    }
    page->contours = (FontContours *)pixel_work(EMBED_SIZEOF(FontContours));
    page->file = (unsigned char *)pixel_work(TEXT_RANGE_BYTES + size);
    if ((page->file == EMBED_NULL) || (page->contours == EMBED_NULL))
    {
        return 0;
    }
    // the ranges stand first, at the alignment of the cell
    unsigned int (*const ranges)[3] = (unsigned int (*)[3])(void *)page->file;
    unsigned char *const data = page->file + TEXT_RANGE_BYTES;
    if (!platform_file_read(path, data, size, &got) ||
        !EMBED_CALL(font_data.read, FontDataCfg, .font_out = &page->font, .data = data, .size = got, .ranges = ranges))
    {
        return 0;
    }
    page->scale = (float)text->size / page->font.units;
    return 1;
}

static void page_closed(TextPage *page)
{
    pixel_cell_free(page->contours);
    pixel_cell_free(page->file);
}

// the pixels of a glyph with its left top at x, y put into the image. Two glyphs that touch keep the higher share
static void glyph_put(const TextPage *page, const FontMask *mask, int x, int y)
{
    const unsigned int alpha = page->color >> 24u;
    // the sides of a glyph are below PIXEL_SIDE
    const int wide = (int)mask->width;
    const int high = (int)mask->height;
    for (int down = 0; down < high; down += 1)
    {
        for (int across = 0; across < wide; across += 1)
        {
            const float share = arith_clamp_f32(mask->cover[(down * wide) + across], 0.0f, 1.0f);
            const unsigned int put =
                page->smooth ? (unsigned int)((share * (float)alpha) + 0.5f) : ((share >= 0.5f) ? alpha : 0u);
            if (put > (pixel_image_at(page->image, x + across, y + down, 0u) >> 24u))
            {
                pixel_image_put(page->image, x + across, y + down, (page->color & 0xffffffu) | (put << 24u));
            }
        }
    }
}

// one character at the pen, whose pixels grow the box or go into the image
static int character_drawn(TextPage *page, unsigned int code)
{
    const Font *const font = &page->font;
    const unsigned int own = EMBED_CALL(font_character.glyph, FontCfg, .font = font, .character = code);
    const unsigned int glyph =
        (own != 0u) ? own : EMBED_CALL(font_character.glyph, FontCfg, .font = font, .character = TEXT_MISSING);
    const float place = arith_floor_f32(page->pen);
    const float matrix[6] = {page->scale, 0.0f, 0.0f, page->scale, page->pen - place, 0.0f};
    page->contours->points = 0u;
    page->contours->contours = 0u;
    page->contours->matrices = 0u;
    EMBED_CALL(font_glyph_matrix.outline, FontGlyphMatrixCfg, .font = font, .glyph = glyph, .matrix = matrix,
               .depth = 0u, .out = page->contours);
    const float step = EMBED_CALL(font_glyph_table.advance, FontGlyphCfg, .font = font, .glyph = glyph) * page->scale;
    // a text of whole pixels has whole steps, and thus each copy of a letter has the same pixels
    page->pen += page->smooth ? step : arith_floor_f32(step + 0.5f);
    FontMask mask;
    EMBED_CALL(font_contours.rasterize, FontContoursCfg, .contours = page->contours, .mask_bits = &mask);
    if ((mask.width == 0ULL) || (mask.width > PIXEL_SIDE) || (mask.height > PIXEL_SIDE) ||
        ((mask.width * mask.height) > PIXEL_PIXELS))
    {
        return mask.width == 0ULL;
    }
    const int x = (int)place + mask.left;
    const int y = page->baseline - mask.top;
    if (page->image == EMBED_NULL)
    {
        const int right = x + (int)mask.width;
        const int bottom = y + (int)mask.height;
        page->left = (page->whole && (page->left < x)) ? page->left : x;
        page->top = (page->whole && (page->top < y)) ? page->top : y;
        page->right = (page->whole && (page->right > right)) ? page->right : right;
        page->bottom = (page->whole && (page->bottom > bottom)) ? page->bottom : bottom;
        page->whole = 1;
        return 1;
    }
    const unsigned long long capacity = (mask.width * mask.height) + 4ULL;
    const unsigned long long scratch = EMBED_CALL(font_contours.bytes, FontContoursCfg, .contours = page->contours);
    float *const cover = (float *)pixel_work((capacity * EMBED_SIZEOF(float)) + scratch);
    if (cover == EMBED_NULL)
    {
        return 0;
    }
    EMBED_CALL(font_contours.rasterize, FontContoursCfg, .contours = page->contours, .mask_bits = &mask, .cover = cover,
               .capacity = capacity, .scratch = cover + capacity, .scratch_bytes = scratch);
    glyph_put(page, &mask, x - page->left, y - page->top);
    pixel_cell_free(cover);
    return 1;
}

// each character of the text, line after line
static int text_walked(TextPage *page, const char *text, embed_word length)
{
    const float high = page->font.ascent + arith_abs_f32(page->font.descent);
    const int line = (int)((high * page->scale) + 0.5f);
    page->pen = 0.0f;
    page->baseline = (int)((page->font.ascent * page->scale) + 0.5f);
    int drawn = 1;
    for (embed_word at = 0u; drawn && (at < length);)
    {
        unsigned long long bytes = 0ULL;
        const unsigned int code =
            EMBED_CALL(utf8_at.character, Utf8AtCfg, .text = text, .at = at, .size = length, .length = &bytes);
        at += (bytes != 0ULL) ? bytes : 1ULL;
        if (code == TEXT_LINE_FEED)
        {
            page->pen = 0.0f;
            page->baseline += line;
            continue;
        }
        drawn = character_drawn(page, code);
    }
    return drawn;
}

int studio_text_put(Studio *studio, const char *text, int x, int y)
{
    const StudioText *const how = &studio->text;
    TextPage page = {.smooth = how->smooth != 0u, .color = studio->fore};
    char path[PATH_MAX_LEN];
    font_path_put(how, path);
    if (!page_opened(&page, how, path))
    {
        page_closed(&page);
        return studio_refused(studio, STUDIO_SAY_FONT_UNREAD, path);
    }
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = STUDIO_VALUE);
    const int measured = text_walked(&page, text, length);
    const int fits = measured && page.whole && (page.right > page.left) && (page.bottom > page.top) &&
                     pixel_sides_good((unsigned int)(page.right - page.left), (unsigned int)(page.bottom - page.top));
    if (!fits)
    {
        page_closed(&page);
        return studio_refused(studio, STUDIO_SAY_TEXT_EMPTY, EMBED_NULL);
    }
    // the box has at least one pixel, and at most PIXEL_SIDE on a side
    page.image = pixel_image_made((unsigned int)(page.right - page.left), (unsigned int)(page.bottom - page.top), 0u);
    const int drawn = (page.image != EMBED_NULL) && text_walked(&page, text, length);
    page_closed(&page);
    if (!drawn)
    {
        pixel_image_free(page.image);
        return studio_refused(studio, STUDIO_SAY_MEMORY, EMBED_NULL);
    }
    return studio_image_floated(studio, page.image, x + page.left, y + page.top);
}

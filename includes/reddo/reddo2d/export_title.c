// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// export_title.c: the title text of an export. The call writes the title as one SVG document in the pixels of the
// frame, and the paint of the regions draws it (svg.h). Each character is a text of its own at the place that the
// advances of the font give it. Thus the outline of one glyph is the most that a shape holds
#include "export_title.h"

#include "base/arith/arith.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "graphics/font/font_families.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"
#include "svg_file.h"
#include "text/utf8/utf8.h"
#include "verba_scribo/verba_linea.h"

// The size of the text as a share of the height of the frame, with its least and its most in pixels
#define TITLE_SHARE 0.08f
#define TITLE_LEAST 12.0f
#define TITLE_MOST 48.0f
// the parts of the title in its size: the height of the ground, the baseline from its top, and the room at each end
#define TITLE_HIGH 1.5f
#define TITLE_BASE 1.1f
#define TITLE_ENDS 0.5f
// the bytes of the document with no character, and those of the element of a character at most. Then the digits of a
// number
#define TITLE_BYTES 512u
#define TITLE_CHARACTER_BYTES 96u
#define TITLE_DIGITS 7u
// the bytes of a font file at most, and those of its ranges
#define TITLE_FONT_BYTES (1ULL << 26u)
#define TITLE_RANGE_BYTES ((embed_word)FONT_RANGES * 3u * EMBED_SIZEOF(unsigned int))

unsigned int reddo2d_export_title_begun(const Reddo2dExportTitleCfg *args)
{
    Reddo2dExportTitle *const title = args->title;
    char paths[4][PATH_MAX_LEN];
    unsigned long long size = 0ULL;
    title->cell = EMBED_NULL;
    EMBED_CALL(font_families.sans, FontFamiliesCfg, .paths = paths);
    if ((paths[0][0] == 0) || !platform_file_size(paths[0], &size) || (size > TITLE_FONT_BYTES))
    {
        return REDDO2D_UNREAD;
    }
    title->cell = g_platform_guard->temporary_buf_alloc(TITLE_RANGE_BYTES + (embed_word)size, args->owner);
    if (title->cell == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    // the ranges stand first, at the alignment of the cell
    unsigned int (*const ranges)[3] = (unsigned int (*)[3])(void *)title->cell;
    unsigned char *const file = title->cell + TITLE_RANGE_BYTES;
    unsigned long long got = 0ULL;
    const int reads =
        platform_file_read(paths[0], (char *)file, size, &got) &&
        EMBED_CALL(font_read, FontDataCfg, .font_out = &title->face, .data = file, .size = got, .ranges = ranges);
    if (!reads)
    {
        reddo2d_export_title_ended(args);
        return REDDO2D_UNREAD;
    }
    return REDDO2D_READ;
}

void reddo2d_export_title_ended(const Reddo2dExportTitleCfg *args)
{
    if (args->title->cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(args->title->cell, args->owner);
        args->title->cell = EMBED_NULL;
    }
}

// The glyph of the character `code`, and that of `?` for a character that the font does not have. The character that
// draws goes into `shown`
static unsigned int title_glyph(const Font *face, unsigned int code, unsigned int *shown)
{
    const unsigned int own = EMBED_CALL(font_glyph, FontCfg, .font = face, .character = code);
    *shown = (own != 0u) ? code : (unsigned int)0x3fu;
    return (own != 0u) ? own : EMBED_CALL(font_glyph, FontCfg, .font = face, .character = 0x3fu);
}

// the way of the pen over the glyph `glyph` for a text of one pixel
static float title_advance(const Font *face, unsigned int glyph)
{
    return EMBED_CALL(font_advance, FontGlyphCfg, .font = face, .glyph = glyph) / face->units;
}

static void title_number_put(VerbaLinea *line, const char *front, float number)
{
    mmgr_line_put(line, front);
    mmgr_line_general(line, (double)number, TITLE_DIGITS, 0u, EMBED_FALSE);
}

// The title of `args` as an SVG document on `line`. `length` is the bytes of its text
static void title_written(const Reddo2dExportTitleCfg *args, embed_word length, VerbaLinea *line)
{
    const Font *const face = &args->title->face;
    // the sides of a frame are under 2 to the power 15, which a float holds whole
    const float width = (float)args->raster->width;
    const float height = (float)args->raster->height;
    float across = 2.0f * TITLE_ENDS;
    unsigned int shown = 0u;
    for (embed_word at = 0u; at < length;)
    {
        unsigned long long bytes = 0ULL;
        const unsigned int code =
            EMBED_CALL(utf8_at.character, Utf8AtCfg, .text = args->text, .at = at, .size = length, .length = &bytes);
        across += title_advance(face, title_glyph(face, code, &shown));
        at += (bytes != 0ULL) ? bytes : 1ULL;
    }
    const float wished = arith_clamp_f32(height * TITLE_SHARE, TITLE_LEAST, TITLE_MOST);
    const float wide = arith_min_f32(wished, width / across);
    const float size = arith_min_f32(wide, height / TITLE_HIGH);
    const float left = (width - (across * size)) / 2.0f;
    mmgr_line_put(line, "<svg xmlns=\"http://www.w3.org/2000/svg\"><rect fill=\"#000000a0\"");
    title_number_put(line, " x=\"", left);
    title_number_put(line, "\" width=\"", across * size);
    title_number_put(line, "\" height=\"", TITLE_HIGH * size);
    title_number_put(line, "\"/><g fill=\"#ffffff\" font-size=\"", size);
    mmgr_line_put(line, "\">");
    float pen = left + (TITLE_ENDS * size);
    for (embed_word at = 0u; at < length;)
    {
        unsigned long long bytes = 0ULL;
        const unsigned int code =
            EMBED_CALL(utf8_at.character, Utf8AtCfg, .text = args->text, .at = at, .size = length, .length = &bytes);
        const unsigned int glyph = title_glyph(face, code, &shown);
        // a blank moves the pen alone. The number of a character needs no other form for a sign of the markup
        if (shown > 0x20u)
        {
            title_number_put(line, "<text x=\"", pen);
            title_number_put(line, "\" y=\"", TITLE_BASE * size);
            mmgr_line_put(line, "\">&#");
            mmgr_line_decimal(line, shown, 1u);
            mmgr_line_put(line, ";</text>");
        }
        pen += title_advance(face, glyph) * size;
        at += (bytes != 0ULL) ? bytes : 1ULL;
    }
    mmgr_line_put(line, "</g></svg>");
}

unsigned int reddo2d_export_title_drawn(const Reddo2dExportTitleCfg *args)
{
    const embed_word length =
        EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = args->text, .cap = REDDO2D_EXPORT_TITLE_BYTES);
    const embed_word room = TITLE_BYTES + (length * TITLE_CHARACTER_BYTES);
    char *const text = (length != 0u) ? g_platform_guard->temporary_buf_alloc(room, args->owner) : EMBED_NULL;
    if (text == EMBED_NULL)
    {
        return (length != 0u) ? REDDO2D_NO_CELL : REDDO2D_READ;
    }
    VerbaLinea line = mmgr_line_over(text, room);
    title_written(args, length, &line);
    unsigned int refused = 0u;
    unsigned int answer = (mmgr_line_finish(&line) != 0u) ? REDDO2D_READ : REDDO2D_TOO_LARGE;
    if (answer == REDDO2D_READ)
    {
        Reddo2dSvgFile file;
        // the text is a few characters with a bound each, far inside an unsigned int
        answer = EMBED_CALL(reddo2d_svg_file.read, Reddo2dSvgFileCfg, .text = text, .length = (unsigned int)line.at,
                            .file = &file, .owner = args->owner, .line_out = &refused);
        if (answer == REDDO2D_READ)
        {
            answer = EMBED_CALL(reddo2d_svg_painted, Reddo2dSvgPaintCfg, .document_read = &file.document,
                                .raster = args->raster, .transform = {.scale_x = 1.0f, .scale_y = 1.0f},
                                .shapes = file.document.shapes_count, .face = &args->title->face, .owner = args->owner,
                                .shape_out = &refused, .premultiplied = 1u);
            EMBED_CALL(reddo2d_svg_file.ended, Reddo2dSvgFileCfg, .file = &file, .owner = args->owner);
        }
    }
    g_platform_guard->buf_release(text, args->owner);
    return answer;
}

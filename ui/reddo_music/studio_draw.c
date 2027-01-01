// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// studio_draw.c: the draws that the parts of the studio share (studio.h). Each one goes into the raster of the window
// through the window library, inside a clip
#include "studio.h"

#include "cellularum_laboro/cellularum_laboro.h"
#include "text/messages/messages.h"
#include "window/glyphs.h"
#include "window/icons.h"

// the side of an icon in pixels of the page
#define ICON_SIDE 14

int studio_paged(int pixels)
{
    return EMBED_CALL(window_frame_pixels.scale, FramePixelsCfg, .pixels = pixels,
                      .scale = studio_window()->frame.scale);
}

int studio_holds(Rect rect, int x, int y)
{
    return EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg, .rect = rect, .x = x, .y = y);
}

Rect studio_met(Rect one, Rect other)
{
    return EMBED_CALL(raster_one.rect_intersect, RasterOneCfg, .one = one, .other = other);
}

void studio_box(Rect rect, Rect clip, Color color)
{
    const Rect met = studio_met(rect, clip);
    if ((met.width > 0) && (met.height > 0))
    {
        EMBED_CALL(raster_rect_color.fill, RasterRectColorCfg, .raster = studio_window()->raster, .rect = met,
                   .color = color);
    }
}

void studio_round(Rect rect, int radius, Color color)
{
    if ((rect.width > 0) && (rect.height > 0))
    {
        // no corner's bit rounds all four
        EMBED_CALL(raster_rect_color.round, RasterRectColorCfg, .raster = studio_window()->raster, .rect = rect,
                   .radius = (unsigned int)studio_paged(radius), .color = color, .corners = 0u);
    }
}

static unsigned long long text_length(const char *text)
{
    return EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = PATH_MAX_LEN);
}

int studio_text_wide(unsigned int size, const char *text)
{
    // a text of the window is far below the range of an int
    return (int)EMBED_CALL(glyphs_face_size.text_width, GlyphsFaceSizeCfg, .face = FACE_HEAD,
                           .size = (unsigned int)studio_paged((int)size), .text = text, .length = text_length(text)) +
           1;
}

void studio_text(Rect line, unsigned int size, const char *text, Color color, Rect clip)
{
    const unsigned int pixels = (unsigned int)studio_paged((int)size);
    const Rect met = studio_met(line, clip);
    if ((met.width <= 0) || (met.height <= 0))
    {
        return;
    }
    (void)EMBED_CALL(glyphs_face_size.text_draw, GlyphsFaceSizeCfg, .raster = studio_window()->raster,
                     .face = FACE_HEAD, .size = pixels, .x_f32 = (float)line.x,
                     .y = EMBED_CALL(glyphs_face.baseline, GlyphsFaceCfg, .face = FACE_HEAD, .size = pixels,
                                     .top = line.y, .pixel_height = line.height),
                     .text = text, .length = text_length(text), .color = color, .clip = met);
}

void studio_number_put(VerbaLinea *line, embed_i64 number)
{
    if (number < 0)
    {
        mmgr_line_ch(line, '-');
    }
    mmgr_line_decimal(line, (embed_u64)((number < 0) ? -number : number), 1u);
}

static int word_is(const char *word, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = word, .other = other, .cap = LABEL_MAX_LEN) != 0;
}

int studio_switch_word(const char *word)
{
    const int digit = ((word[0] == '0') || (word[0] == '1')) && (word[1] == '\0');
    if (digit)
    {
        return word[0] == '1';
    }
    const int on = word_is(word, command_line_message("music.word.on"));
    return (on || word_is(word, command_line_message("music.word.off"))) ? on : -1;
}

void studio_icon(Rect rect, const char *icon, Color color, Rect clip)
{
    const unsigned int side = (unsigned int)studio_paged(ICON_SIDE);
    const RasterMask *const mask = EMBED_CALL(window_icons.icon, IconsCfg, .name = icon, .size = side,
                                              .stroke = ICON_STROKE * (float)side / ICON_UNITS);
    if (mask != EMBED_NULL)
    {
        // the side of an icon is far inside an int
        EMBED_CALL(raster_xy_color.mask_bits, RasterXYColorCfg, .raster = studio_window()->raster, .mask_bits = mask,
                   .x = rect.x + ((rect.width - (int)side) / 2), .y = rect.y + ((rect.height - (int)side) / 2),
                   .color = color, .clip = clip);
    }
}

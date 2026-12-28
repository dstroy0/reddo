// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_mark.c: the mark of reddo at the head of the bar. The draw of the icon of the program gives the prism white on
// black, and a byte of each pixel is thus its cover. The cover stays for the frames after it, as the side of the mark
// changes only while the bar moves
#include "reddo_mark.h"

#include "../../includes/reddo/icon/reddo_icon.h"
#include "platform/platform_pool.h"
#include "window/bar_mark.h"

// the cover of the prism, and the side that it is for, 0 for none
static unsigned char s_mark_cover[REDDO_MARK_SIDE * REDDO_MARK_SIDE];
static unsigned int s_mark_side;

// the cover of the prism for the side `side`. 1, or 0 where the pool has no cell
static int mark_covered(unsigned int side)
{
    if (side == s_mark_side)
    {
        return 1;
    }
    PathIcon icon = s_reddo_icon;
    icon.ground = FORMATS_RGB(0u, 0u, 0u);
    icon.mark = FORMATS_RGB(255u, 255u, 255u);
    Color *const pixels =
        g_platform_guard->temporary_buf_alloc((embed_word)side * side * EMBED_SIZEOF(Color), g_reddo_owner);
    if (pixels == EMBED_NULL)
    {
        return 0;
    }
    const Raster drawn = {.width = side, .height = side, .pixels = pixels};
    const int made = EMBED_CALL(path_icon.drawn, PathIconCfg, .icon = &icon, .raster = &drawn, .owner = g_reddo_owner);
    for (unsigned int at = 0u; made && (at < (side * side)); at += 1u)
    {
        // the low byte of a gray is its cover
        s_mark_cover[at] = (unsigned char)(pixels[at] & 0xffu);
    }
    g_platform_guard->buf_release(pixels, g_reddo_owner);
    s_mark_side = made ? side : 0u;
    return made;
}

void reddo_mark_draw(const ReddoMarkCfg *args)
{
    const Rect square = EMBED_CALL(window_bar_mark.rect, BarMarkCfg, .frame = args->frame);
    // the sides of a square that is not empty are over 0
    const unsigned int side = (square.width > 0) ? (unsigned int)square.width : 0u;
    if ((side == 0u) || (side > REDDO_MARK_SIDE) || !mark_covered(side))
    {
        return;
    }
    const RasterMask mask = {.width = side, .height = side, .cover = s_mark_cover};
    // the sides of the raster are far inside an int
    EMBED_CALL(raster_xy_color.mask_bits, RasterXYColorCfg, .raster = args->raster, .mask_bits = &mask, .x = square.x,
               .y = square.y, .color = args->color,
               .clip = (Rect){0, 0, (int)args->raster->width, (int)args->raster->height});
}

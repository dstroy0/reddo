// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// bake_live_picture.c: the page of the pictures of a live skeleton (live.h). The image of each picture takes a place
// on the one page of the skeleton by the skyline of the compositor (skyline.h). An image that several attachments show
// takes one place.
//
// The draw of a picture keeps each texel inside the rectangle of its image. Thus two images lie side by side with no
// room between them, and none shows a texel of the other
#include "bake_internal.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform_pool.h"

// the side of the first page that the pictures try, and the most side of a page. REDDO2D_LIVE_PICTURE_PIXELS in images
// of any shape fit a page of the most side
#define PICTURE_PAGE_LEAST 128u
#define PICTURE_PAGE_MOST 16384u

// the image of the picture of the record `at` of a live skeleton, EMBED_NULL for none
static const Raster *picture_image(const Bake *bake, unsigned int at)
{
    const BakeRegion *const region = &bake->regions[at];
    // the region of a part holds the size of its image alone
    const Reddo2dBakeCfg *const args = bake->args;
    return (region->pictured == 0u) ? EMBED_NULL : args->rasters[args->parts_read[region->source].file];
}

// the first record before `at` with the same image as `image`, REDDO2D_NONE for none
static unsigned int picture_shared(const Bake *bake, unsigned int at, const Raster *image)
{
    for (unsigned int other = 0u; other < at; other += 1u)
    {
        const Raster *const held = picture_image(bake, other);
        if ((held != EMBED_NULL) && (held->pixels == image->pixels))
        {
            return other;
        }
    }
    return REDDO2D_NONE;
}

// Each picture put on a page of `skyline`, and the reach of the page into the bake. The answer is 1, or 0 where a
// picture has no room
static int pictures_fitted(Bake *bake, Skyline *skyline)
{
    EMBED_CALL(compositor_skyline.cleared, SkylineCfg, .skyline = skyline);
    bake->live_page[0] = 0u;
    bake->live_page[1] = 0u;
    for (unsigned int at = 0u; at < bake->records; at += 1u)
    {
        BakeRegion *const region = &bake->regions[at];
        const Raster *const image = picture_image(bake, at);
        if (image == EMBED_NULL)
        {
            continue;
        }
        const unsigned int shared = picture_shared(bake, at, image);
        if (shared != REDDO2D_NONE)
        {
            region->page_x = bake->regions[shared].page_x;
            region->page_y = bake->regions[shared].page_y;
            continue;
        }
        embed_u32 x = 0u;
        embed_u32 y = 0u;
        const embed_u32 place = EMBED_CALL(compositor_skyline.fit, SkylineCfg, .skyline_read = skyline,
                                           .width = image->width, .height = image->height, .x_out = &x, .y_out = &y);
        if (place >= skyline->segments)
        {
            return 0;
        }
        EMBED_CALL(compositor_skyline.taken, SkylineCfg, .skyline = skyline, .width = image->width,
                   .height = image->height, .at = place, .y_out = &y);
        region->page_x = x;
        region->page_y = y;
        const unsigned int right = x + image->width;
        const unsigned int bottom = y + image->height;
        bake->live_page[0] = (right > bake->live_page[0]) ? right : bake->live_page[0];
        bake->live_page[1] = (bottom > bake->live_page[1]) ? bottom : bake->live_page[1];
    }
    return 1;
}

unsigned int bake_live_pictures_placed(Bake *bake)
{
    int some = 0;
    for (unsigned int at = 0u; at < bake->records; at += 1u)
    {
        some = some || (picture_image(bake, at) != EMBED_NULL);
    }
    if (!some)
    {
        return REDDO2D_READ;
    }
    // the slots of the widest page fit a size
    const embed_word slots = (embed_word)SKYLINE_SLOTS(PICTURE_PAGE_MOST) * EMBED_SIZEOF(embed_u16);
    unsigned char *const cell = (unsigned char *)g_platform_guard->temporary_buf_alloc(3u * slots, bake->args->owner);
    if (cell == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    int fitted = 0;
    for (unsigned int side = PICTURE_PAGE_LEAST; !fitted && (side <= PICTURE_PAGE_MOST); side *= 2u)
    {
        Skyline skyline = {.segment_x = (embed_u16 *)(void *)cell,
                           .segment_y = (embed_u16 *)(void *)(cell + slots),
                           .segment_width = (embed_u16 *)(void *)(cell + (2u * slots)),
                           .page_width = side,
                           .page_height = side};
        fitted = pictures_fitted(bake, &skyline);
    }
    g_platform_guard->buf_release(cell, bake->args->owner);
    return fitted ? REDDO2D_READ : REDDO2D_TABLE_FULL;
}

// `pixel` with its colors multiplied by its alpha, each rounded as the compositor rounds it
static Color picture_premultiplied(Color pixel)
{
    const Color alpha = pixel >> 24u;
    const Color sides = ((pixel & 0x00ff00ffu) * alpha) + 0x00800080u;
    const Color green = (((pixel >> 8u) & 0xffu) * alpha) + 128u;
    return (alpha << 24u) | (((sides + ((sides >> 8u) & 0x00ff00ffu)) >> 8u) & 0x00ff00ffu) |
           (((green + (green >> 8u)) >> 8u) << 8u);
}

void bake_live_page_filled(const Bake *bake, Raster *page)
{
    for (unsigned int at = 0u; (bake->live_page[0] != 0u) && (at < bake->records); at += 1u)
    {
        const BakeRegion *const region = &bake->regions[at];
        const Raster *const image = picture_image(bake, at);
        for (unsigned int y = 0u; (image != EMBED_NULL) && (y < image->height); y += 1u)
        {
            const Color *const row = &image->pixels[(embed_word)y * image->width];
            Color *const put = &page->pixels[((embed_word)(region->page_y + y) * page->width) + region->page_x];
            for (unsigned int x = 0u; x < image->width; x += 1u)
            {
                put[x] = picture_premultiplied(row[x]);
            }
        }
    }
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_select.c: the selection of a sprite, an image of words of 0 and 1. A sprite with no pixel selected has no
// image, and an edit then goes to each pixel
#include "pixel.h"

int pixel_masked(const PixelSprite *sprite, int x, int y)
{
    return (sprite->mask == EMBED_NULL) || (pixel_image_at(sprite->mask, x, y, 0u) != 0u);
}

void pixel_select_put(PixelSprite *sprite, PixelImage *mask)
{
    if ((mask != EMBED_NULL) && (pixel_image_bounds(mask, 0u).width == 0))
    {
        pixel_image_free(mask);
        pixel_image_free(sprite->mask);
        sprite->mask = EMBED_NULL;
        return;
    }
    pixel_image_free(sprite->mask);
    sprite->mask = mask;
}

// the mask of the sprite as an image that the caller writes, empty where the sprite has none
static PixelImage *mask_copied(const PixelSprite *sprite)
{
    return (sprite->mask != EMBED_NULL) ? pixel_image_copied(sprite->mask)
                                        : pixel_image_made(sprite->width, sprite->height, 0u);
}

// the mask word `held` joined with the new one `put`
static embed_u32 mask_joined(embed_u32 held, embed_u32 put, unsigned int how)
{
    switch (how)
    {
    case PIXEL_SELECT_ADD:
        return held | put;
    case PIXEL_SELECT_SUBTRACT:
        return held & (put ^ 1u);
    case PIXEL_SELECT_MEET:
        return held & put;
    default:
        return put;
    }
}

void pixel_select_cover(PixelSprite *sprite, const PixelCover *cover, unsigned int how)
{
    PixelImage *const mask = mask_copied(sprite);
    if (mask == EMBED_NULL)
    {
        return;
    }
    const embed_word count = (embed_word)mask->width * mask->height;
    for (embed_word at = 0u; at < count; at += 1u)
    {
        mask->pixels[at] = mask_joined(mask->pixels[at], (cover->count[at] != 0u) ? 1u : 0u, how);
    }
    pixel_select_put(sprite, mask);
}

Rect pixel_select_box(const PixelSprite *sprite)
{
    return (sprite->mask != EMBED_NULL) ? pixel_image_bounds(sprite->mask, 0u)
                                        : (Rect){0, 0, (int)sprite->width, (int)sprite->height};
}

void pixel_select_all(PixelSprite *sprite)
{
    PixelImage *const mask = pixel_image_made(sprite->width, sprite->height, 1u);
    if (mask != EMBED_NULL)
    {
        pixel_select_put(sprite, mask);
    }
}

void pixel_select_inverse(PixelSprite *sprite)
{
    PixelImage *const mask = mask_copied(sprite);
    if (mask == EMBED_NULL)
    {
        return;
    }
    const embed_word count = (embed_word)mask->width * mask->height;
    for (embed_word at = 0u; at < count; at += 1u)
    {
        mask->pixels[at] ^= 1u;
    }
    pixel_select_put(sprite, mask);
}

// 1 where a pixel of the mask `mask` with the word `wanted` is at most `by` from x, y
static int mask_near(const PixelImage *mask, int x, int y, int by, int round, embed_u32 wanted)
{
    for (int down = -by; down <= by; down += 1)
    {
        for (int across = -by; across <= by; across += 1)
        {
            const int inside = !round || (((across * across) + (down * down)) <= ((by * by) + 1));
            // a place past the sprite has the word 0, and thus a selection gets smaller from the sides too
            if (inside && (pixel_image_at(mask, x + across, y + down, 0u) == wanted))
            {
                return 1;
            }
        }
    }
    return 0;
}

void pixel_select_grown(PixelSprite *sprite, int by, int round)
{
    PixelImage *const mask = (sprite->mask != EMBED_NULL) ? pixel_image_copied(sprite->mask) : EMBED_NULL;
    if (mask == EMBED_NULL)
    {
        return;
    }
    const int reach = (by < 0) ? -by : by;
    for (int y = 0; y < (int)mask->height; y += 1)
    {
        for (int x = 0; x < (int)mask->width; x += 1)
        {
            const embed_u32 held = pixel_image_at(sprite->mask, x, y, 0u);
            const embed_u32 wanted = (by > 0) ? 1u : 0u;
            if ((held != wanted) && mask_near(sprite->mask, x, y, reach, round, wanted))
            {
                mask->pixels[((embed_word)y * mask->width) + (embed_word)x] = wanted;
            }
        }
    }
    pixel_select_put(sprite, mask);
}

void pixel_select_border(PixelSprite *sprite, int by)
{
    PixelImage *const whole = (sprite->mask != EMBED_NULL) ? pixel_image_copied(sprite->mask) : EMBED_NULL;
    if (whole == EMBED_NULL)
    {
        return;
    }
    pixel_select_grown(sprite, -by, 0);
    const embed_word count = (embed_word)whole->width * whole->height;
    for (embed_word at = 0u; (sprite->mask != EMBED_NULL) && (at < count); at += 1u)
    {
        whole->pixels[at] &= sprite->mask->pixels[at] ^ 1u;
    }
    pixel_select_put(sprite, whole);
}

void pixel_select_color(PixelSprite *sprite, unsigned int layer, unsigned int frame, Color color,
                        unsigned int tolerance, unsigned int how)
{
    PixelImage *const canvas = pixel_cel_canvas(sprite, layer, frame);
    PixelImage *const mask = mask_copied(sprite);
    if ((canvas == EMBED_NULL) || (mask == EMBED_NULL))
    {
        pixel_image_free(canvas);
        pixel_image_free(mask);
        return;
    }
    const embed_word count = (embed_word)mask->width * mask->height;
    for (embed_word at = 0u; at < count; at += 1u)
    {
        const Color read = pixel_word_color(sprite, canvas->pixels[at]);
        embed_u32 near = 1u;
        for (unsigned int shift = 0u; shift < 32u; shift += 8u)
        {
            const unsigned int one = (read >> shift) & 0xffu;
            const unsigned int two = (color >> shift) & 0xffu;
            near = (((one > two) ? (one - two) : (two - one)) > tolerance) ? 0u : near;
        }
        mask->pixels[at] = mask_joined(mask->pixels[at], near, how);
    }
    pixel_image_free(canvas);
    pixel_select_put(sprite, mask);
}

void pixel_select_moved(PixelSprite *sprite, int across, int down)
{
    if (sprite->mask == EMBED_NULL)
    {
        return;
    }
    PixelImage *const mask =
        pixel_image_part(sprite->mask, (Rect){-across, -down, (int)sprite->width, (int)sprite->height}, 0u);
    if (mask != EMBED_NULL)
    {
        pixel_select_put(sprite, mask);
    }
}

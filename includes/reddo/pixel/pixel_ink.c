// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_ink.c: the inks. An ink reads the pixels from before the stroke and writes those that the cover holds
#include "pixel.h"

#include "base/arith/arith.h"

embed_u32 pixel_random(embed_u32 *seed)
{
    // the generator xorshift of Marsaglia, whose state is never 0
    embed_u32 word = (*seed != 0u) ? *seed : 0x9e3779b9u;
    word ^= word << 13u;
    word ^= word >> 17u;
    word ^= word << 5u;
    *seed = word;
    return word;
}

float pixel_dither_at(unsigned int dither, int x, int y)
{
    if ((dither == PIXEL_DITHER_NONE) || (dither > PIXEL_DITHER_BAYER8))
    {
        return 0.5f;
    }
    // the threshold of Bayer: the bits of x xor y and of y, one after the other from the lowest up
    unsigned int value = 0u;
    for (unsigned int bit = 0u; bit < dither; bit += 1u)
    {
        const unsigned int across = ((unsigned int)x >> bit) & 1u;
        const unsigned int down = ((unsigned int)y >> bit) & 1u;
        value = (value << 2u) | (((across ^ down) << 1u) | down);
    }
    return ((float)value + 0.5f) / (float)(1u << (2u * dither));
}

// the color of the ramp `step` places after `color`, or `color` where the ramp does not have it
static Color ramp_moved(const PixelInk *ink, Color color)
{
    for (unsigned int at = 0u; at < ink->ramp_count; at += 1u)
    {
        if (ink->ramp[at] == color)
        {
            const int to = (int)at + ink->step;
            const int last = (int)ink->ramp_count - 1;
            return ink->ramp[(to < 0) ? 0 : ((to > last) ? last : to)];
        }
    }
    return color;
}

// the mean of the pixels round x, y, each by its alpha
static Color blurred(const PixelSprite *sprite, const PixelImage *from, int x, int y)
{
    unsigned int sum[4] = {0u, 0u, 0u, 0u};
    unsigned int count = 0u;
    for (int down = -1; down <= 1; down += 1)
    {
        for (int across = -1; across <= 1; across += 1)
        {
            const int inside = (x + across >= 0) && (y + down >= 0) && (x + across < (int)from->width) &&
                               (y + down < (int)from->height);
            if (!inside)
            {
                continue;
            }
            const Color color = pixel_word_color(sprite, pixel_image_at(from, x + across, y + down, 0u));
            const unsigned int alpha = ALPHA_OF(color);
            sum[0] += RED_OF(color) * alpha;
            sum[1] += GREEN_OF(color) * alpha;
            sum[2] += BLUE_OF(color) * alpha;
            sum[3] += alpha;
            count += 1u;
        }
    }
    if (sum[3] == 0u)
    {
        return 0u;
    }
    return RGBA(sum[0] / sum[3], sum[1] / sum[3], sum[2] / sum[3], sum[3] / count);
}

// The share of the second color of a gradient at x, y
static float gradient_share(const PixelInk *ink, int x, int y)
{
    const float across = (float)(ink->ends[2] - ink->ends[0]);
    const float down = (float)(ink->ends[3] - ink->ends[1]);
    const float to_x = (float)(x - ink->ends[0]);
    const float to_y = (float)(y - ink->ends[1]);
    const float square = (across * across) + (down * down);
    if (square <= 0.0f)
    {
        return 1.0f;
    }
    const float share = (ink->gradient == PIXEL_GRADIENT_RADIAL)
                            ? arith_root_f32(((to_x * to_x) + (to_y * to_y)) / square)
                            : (((to_x * across) + (to_y * down)) / square);
    return arith_clamp_f32(share, 0.0f, 1.0f);
}

static embed_u32 gradient_word(const PixelSprite *sprite, const PixelInk *ink, embed_u32 under, int x, int y)
{
    const Color one = pixel_word_color(sprite, ink->word);
    const Color two = pixel_word_color(sprite, ink->back);
    const float share = gradient_share(ink, x, y);
    if (ink->dither != PIXEL_DITHER_NONE)
    {
        return (share > pixel_dither_at(ink->dither, x, y)) ? ink->back : ink->word;
    }
    const Color mixed = pixel_mixed(one, two, share);
    return pixel_color_word(sprite, pixel_over(pixel_word_color(sprite, under), mixed, 0u, ink->opacity));
}

// the word that `ink` makes of the pixel x, y with the word `under`. `word` is the word of the stroke there
static embed_u32 word_inked(const PixelSprite *sprite, const PixelInk *ink, const PixelImage *from, embed_u32 under,
                            embed_u32 word, int x, int y)
{
    const Color below = pixel_word_color(sprite, under);
    const Color above = pixel_word_color(sprite, word);
    switch (ink->ink)
    {
    case PIXEL_INK_SIMPLE:
        // an opaque color and a place in the palette go down as they are
        if ((sprite->mode == PIXEL_INDEXED) || ((ALPHA_OF(above) == 255u) && (ink->opacity == 255u)))
        {
            return word;
        }
        return pixel_color_word(sprite, pixel_over(below, above, 0u, ink->opacity));
    case PIXEL_INK_ALPHA:
        return pixel_color_word(sprite, pixel_over(below, above, 0u, ink->opacity));
    case PIXEL_INK_COPY:
        return word;
    case PIXEL_INK_LOCK: {
        if (ALPHA_OF(below) == 0u)
        {
            return under;
        }
        const Color made = pixel_over(below | 0xff000000u, above, 0u, ink->opacity);
        return pixel_color_word(sprite, (made & 0x00ffffffu) | (below & 0xff000000u));
    }
    case PIXEL_INK_SHADE:
        return (ALPHA_OF(below) == 0u) ? under : pixel_color_word(sprite, ramp_moved(ink, below));
    case PIXEL_INK_ERASE: {
        if (ink->background != 0u)
        {
            return ink->back;
        }
        if ((ink->opacity == 255u) || (sprite->mode == PIXEL_INDEXED))
        {
            return pixel_clear_word(sprite);
        }
        const unsigned int rest = (ALPHA_OF(below) * (255u - ink->opacity)) / 255u;
        return pixel_color_word(sprite, (below & 0x00ffffffu) | (rest << 24u));
    }
    case PIXEL_INK_BLUR:
        return pixel_color_word(sprite, pixel_mixed(below, blurred(sprite, from, x, y), (float)ink->opacity / 255.0f));
    case PIXEL_INK_JUMBLE: {
        const embed_u32 random = pixel_random(ink->seed);
        const int across = x + (int)(random % 3u) - 1;
        const int down = y + (int)((random >> 8u) % 3u) - 1;
        return pixel_image_at(from, across, down, under);
    }
    default:
        return gradient_word(sprite, ink, under, x, y);
    }
}

typedef struct
{
    const PixelSprite *sprite;
    const PixelInk *ink;
} InkJoin;

static void words_inked(void *context, embed_u32 *words, const embed_u32 *others, unsigned int count)
{
    // Explicit cast reads the context as the join that the call gave
    const InkJoin *const join = (const InkJoin *)context;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        words[at] = (others[at] != 0u)
                        ? word_inked(join->sprite, join->ink, EMBED_NULL, words[at], join->ink->word, 0, 0)
                        : words[at];
    }
}

// A fill with an ink that looks at the pixel alone, a block at a time. `to` has the pixels under the fill. 1, or 0
// where the pool has no cell for the cover inside the selection
static int flood_inked(const PixelSprite *sprite, const PixelCover *cover, const PixelInk *ink, PixelImage *to)
{
    PixelImage *const count = pixel_image_work_copied(cover->count);
    if (count == EMBED_NULL)
    {
        return 0;
    }
    pixel_unmasked_put(sprite->mask, count, 0u);
    InkJoin join = {sprite, ink};
    const int whole = count->failed == 0u;
    if (whole)
    {
        pixel_image_joined(to, count, words_inked, &join);
    }
    pixel_image_free(count);
    return whole;
}

void pixel_ink(const PixelSprite *sprite, const PixelCover *cover, const PixelInk *ink, const PixelImage *from,
               PixelImage *to)
{
    const int painted = (cover->paint != EMBED_NULL) && (ink->ink <= PIXEL_INK_LOCK);
    if ((cover->flooded != 0u) && !painted && (ink->ink <= PIXEL_INK_ERASE) && flood_inked(sprite, cover, ink, to))
    {
        return;
    }
    const int covered = cover->count->empty != 0u;
    for (int y = cover->box.y; y < (cover->box.y + cover->box.height); y += 1)
    {
        for (int x = cover->box.x; x < (cover->box.x + cover->box.width);)
        {
            // the box is inside the cover, and thus no place is below 0
            unsigned int run = 0u;
            const embed_u32 *const counts = pixel_image_words(cover->count, (unsigned int)x, (unsigned int)y, &run);
            const unsigned int rest = (unsigned int)((cover->box.x + cover->box.width) - x);
            run = (run < rest) ? run : rest;
            unsigned int first = 0u;
            const int some = (counts != EMBED_NULL) || covered;
            while (some && (first < run) &&
                   (((counts != EMBED_NULL) && (counts[first] == 0u)) || !pixel_masked(sprite, x + (int)first, y)))
            {
                first += 1u;
            }
            // a block that the stroke misses stays shared
            unsigned int room = 0u;
            const int inked = some && (first < run);
            embed_u32 *const put =
                inked ? pixel_image_own_words(to, (unsigned int)x, (unsigned int)y, &room) : EMBED_NULL;
            // the canvas can have other blocks than the cover
            run = (inked && (room < run)) ? room : run;
            for (unsigned int at = first; (put != EMBED_NULL) && (at < run); at += 1u)
            {
                const int across = x + (int)at;
                if (((counts == EMBED_NULL) || (counts[at] != 0u)) &&
                    ((sprite->mask == EMBED_NULL) || pixel_masked(sprite, across, y)))
                {
                    const embed_u32 word = painted ? pixel_image_at(cover->paint, across, y, 0u) : ink->word;
                    put[at] = word_inked(sprite, ink, from, pixel_image_at(from, across, y, 0u), word, across, y);
                }
            }
            x += (int)run;
        }
    }
}

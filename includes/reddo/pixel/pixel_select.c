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

// How the words of a selection meet those of a canvas or of another selection
typedef struct
{
    const PixelSprite *sprite;
    embed_u32 word;
    embed_u32 keep;
    unsigned int how;
    Color color;
    unsigned int tolerance;
} MaskJoin;

// the words made `word` where the selection does not have the word `keep`
static void words_put(void *context, embed_u32 *words, const embed_u32 *others, unsigned int count)
{
    // Explicit cast reads the context as the join that the call gave, and so in each run below
    const MaskJoin *const join = (const MaskJoin *)context;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        words[at] = (((others[at] != 0u) ? 1u : 0u) == join->keep) ? words[at] : join->word;
    }
}

void pixel_mask_put(const PixelImage *mask, PixelImage *canvas, embed_u32 word)
{
    if (mask == EMBED_NULL)
    {
        pixel_image_cleared(canvas, word);
        return;
    }
    MaskJoin join = {.word = word, .keep = 0u};
    pixel_image_joined(canvas, mask, words_put, &join);
}

void pixel_unmasked_put(const PixelImage *mask, PixelImage *canvas, embed_u32 word)
{
    MaskJoin join = {.word = word, .keep = 1u};
    if (mask != EMBED_NULL)
    {
        pixel_image_joined(canvas, mask, words_put, &join);
    }
}

int pixel_mask_edged(const PixelImage *mask, Rect part)
{
    // an edge is between a pixel and the one beside it, and the selection ends at the sides of the image
    const Rect wide = {part.x - 1, part.y - 1, part.width + 2, part.height + 2};
    const int inside = (wide.x >= 0) && (wide.y >= 0) && ((wide.x + wide.width) <= (int)mask->width) &&
                       ((wide.y + wide.height) <= (int)mask->height);
    return pixel_image_occupied(mask, wide) || ((mask->empty != 0u) && !inside);
}

static void counts_joined(void *context, embed_u32 *words, const embed_u32 *others, unsigned int count)
{
    const MaskJoin *const join = (const MaskJoin *)context;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        words[at] = mask_joined(words[at], (others[at] != 0u) ? 1u : 0u, join->how);
    }
}

void pixel_select_cover(PixelSprite *sprite, const PixelCover *cover, unsigned int how)
{
    PixelImage *const mask = mask_copied(sprite);
    if (mask == EMBED_NULL)
    {
        return;
    }
    MaskJoin join = {.how = how};
    pixel_image_joined(mask, cover->count, counts_joined, &join);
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

static void words_inverted(void *context, embed_u32 *words, unsigned int count)
{
    (void)context;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        words[at] ^= 1u;
    }
}

void pixel_select_inverse(PixelSprite *sprite)
{
    PixelImage *const mask = mask_copied(sprite);
    if (mask == EMBED_NULL)
    {
        return;
    }
    pixel_image_mapped(mask, words_inverted, EMBED_NULL);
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
    // no pixel farther than `by` from the selection changes
    const Rect held_box = pixel_image_bounds(mask, 0u);
    const Rect box = pixel_rect_met(
        (Rect){held_box.x - reach, held_box.y - reach, held_box.width + (2 * reach), held_box.height + (2 * reach)},
        (Rect){0, 0, (int)mask->width, (int)mask->height});
    for (int y = box.y; y < (box.y + box.height); y += 1)
    {
        for (int x = box.x; x < (box.x + box.width); x += 1)
        {
            const embed_u32 held = pixel_image_at(sprite->mask, x, y, 0u);
            const embed_u32 wanted = (by > 0) ? 1u : 0u;
            if ((held != wanted) && mask_near(sprite->mask, x, y, reach, round, wanted))
            {
                pixel_image_put(mask, x, y, wanted);
            }
        }
    }
    pixel_select_put(sprite, mask);
}

static void words_cut(void *context, embed_u32 *words, const embed_u32 *others, unsigned int count)
{
    (void)context;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        words[at] &= others[at] ^ 1u;
    }
}

void pixel_select_border(PixelSprite *sprite, int by)
{
    PixelImage *const whole = (sprite->mask != EMBED_NULL) ? pixel_image_copied(sprite->mask) : EMBED_NULL;
    if (whole == EMBED_NULL)
    {
        return;
    }
    pixel_select_grown(sprite, -by, 0);
    if (sprite->mask != EMBED_NULL)
    {
        pixel_image_joined(whole, sprite->mask, words_cut, EMBED_NULL);
    }
    pixel_select_put(sprite, whole);
}

static void colors_joined(void *context, embed_u32 *words, const embed_u32 *others, unsigned int count)
{
    const MaskJoin *const join = (const MaskJoin *)context;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        const Color read = pixel_word_color(join->sprite, others[at]);
        embed_u32 near = 1u;
        for (unsigned int shift = 0u; shift < 32u; shift += 8u)
        {
            const unsigned int one = (read >> shift) & 0xffu;
            const unsigned int two = (join->color >> shift) & 0xffu;
            near = (((one > two) ? (one - two) : (two - one)) > join->tolerance) ? 0u : near;
        }
        words[at] = mask_joined(words[at], near, join->how);
    }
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
    MaskJoin join = {.sprite = sprite, .how = how, .color = color, .tolerance = tolerance};
    pixel_image_joined(mask, canvas, colors_joined, &join);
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

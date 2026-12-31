// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_turn.c: images made larger, smaller, turned and slanted. The nearest pixel keeps each color. The bilinear mix
// makes new ones. RotSprite makes the image larger with the rule of Scale2x first, up to eight times. It then takes the
// nearest pixel of the large image, and thus a turned line stays a line
#include "pixel.h"

#include "base/arith/arith.h"

// the most pixels of a large image of RotSprite
#define TURN_PIXELS_MOST (1ULL << 26u)

// `image` at twice its size by the rule of Scale2x
static PixelImage *scaled_twice(const PixelImage *image)
{
    PixelImage *const made = pixel_image_work(image->width * 2u, image->height * 2u, 0u);
    if (made == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    const int width = (int)image->width;
    const int height = (int)image->height;
    for (int y = 0; y < height; y += 1)
    {
        for (int x = 0; x < width; x += 1)
        {
            const embed_u32 here = pixel_image_at(image, x, y, 0u);
            const embed_u32 up = pixel_image_at(image, x, y - 1, here);
            const embed_u32 down = pixel_image_at(image, x, y + 1, here);
            const embed_u32 left = pixel_image_at(image, x - 1, y, here);
            const embed_u32 right = pixel_image_at(image, x + 1, y, here);
            embed_u32 *const to = made->pixels + (((embed_word)y * 2u) * made->width) + ((embed_word)x * 2u);
            const int edge = (up != down) && (left != right);
            to[0] = (edge && (left == up)) ? left : here;
            to[1] = (edge && (up == right)) ? right : here;
            to[made->width] = (edge && (left == down)) ? left : here;
            to[made->width + 1u] = (edge && (down == right)) ? right : here;
        }
    }
    return made;
}

// `image` as the method reads it, with one reference for the caller
static PixelImage *source_made(const PixelImage *image, unsigned int method)
{
    PixelImage *held = pixel_image_work_copied(image);
    for (unsigned int step = 0u; (method == PIXEL_ROTSPRITE) && (held != EMBED_NULL) && (step < 3u); step += 1u)
    {
        if (((unsigned long long)held->width * held->height * 4ULL) > TURN_PIXELS_MOST ||
            (held->width * 2u > PIXEL_SIDE))
        {
            break;
        }
        PixelImage *const twice = scaled_twice(held);
        if (twice == EMBED_NULL)
        {
            break;
        }
        pixel_image_free(held);
        held = twice;
    }
    return held;
}

// the mix of the four pixels round the place across, down of `image`, in pixels
static embed_u32 bilinear_at(const PixelSprite *sprite, const PixelImage *image, double across, double down)
{
    const double left = arith_floor(across - 0.5);
    const double top = arith_floor(down - 0.5);
    const float share_x = (float)(across - 0.5 - left);
    const float share_y = (float)(down - 0.5 - top);
    float sum[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    for (unsigned int at = 0u; at < 4u; at += 1u)
    {
        int x = (int)left + (int)(at & 1u);
        int y = (int)top + (int)(at >> 1u);
        x = (x < 0) ? 0 : ((x >= (int)image->width) ? ((int)image->width - 1) : x);
        y = (y < 0) ? 0 : ((y >= (int)image->height) ? ((int)image->height - 1) : y);
        const Color color = pixel_word_color(sprite, pixel_image_at(image, x, y, 0u));
        const float weight = (((at & 1u) != 0u) ? share_x : (1.0f - share_x)) *
                             (((at >> 1u) != 0u) ? share_y : (1.0f - share_y)) * (float)ALPHA_OF(color);
        sum[0] += weight * (float)RED_OF(color);
        sum[1] += weight * (float)GREEN_OF(color);
        sum[2] += weight * (float)BLUE_OF(color);
        sum[3] += weight;
    }
    if (sum[3] < 0.5f)
    {
        return pixel_clear_word(sprite);
    }
    // each mean is from 0 to 255
    return pixel_color_word(sprite, RGBA((unsigned int)arith_round_whole_f32(sum[0] / sum[3]),
                                         (unsigned int)arith_round_whole_f32(sum[1] / sum[3]),
                                         (unsigned int)arith_round_whole_f32(sum[2] / sum[3]),
                                         (unsigned int)arith_round_whole_f32(sum[3])));
}

PixelImage *pixel_scaled(const PixelSprite *sprite, const PixelImage *image, unsigned int width, unsigned int height,
                         unsigned int method)
{
    PixelImage *const made = pixel_image_made(width, height, 0u);
    PixelImage *const from = source_made(image, method);
    if ((made == EMBED_NULL) || (from == EMBED_NULL))
    {
        pixel_image_free(made);
        pixel_image_free(from);
        return EMBED_NULL;
    }
    for (unsigned int y = 0u; y < height; y += 1u)
    {
        for (unsigned int x = 0u; x < width; x += 1u)
        {
            embed_u32 *const to = &made->pixels[((embed_word)y * width) + x];
            if (method == PIXEL_BILINEAR)
            {
                *to = bilinear_at(sprite, from, ((double)x + 0.5) * from->width / width,
                                  ((double)y + 0.5) * from->height / height);
                continue;
            }
            // the middle of the pixel in the source, in whole numbers. The products of two sides fit 64 bits
            const unsigned long long across = ((2ULL * x) + 1ULL) * from->width / (2ULL * width);
            const unsigned long long down = ((2ULL * y) + 1ULL) * from->height / (2ULL * height);
            *to = from->pixels[(down * from->width) + across];
        }
    }
    pixel_image_free(from);
    return made;
}

void pixel_turned(const PixelSprite *sprite, const PixelImage *image, const PixelImage *mask, const PixelTurn *turn,
                  PixelImage *to, PixelImage *mask_to)
{
    if ((arith_abs_f32(turn->width) < 0.01f) || (arith_abs_f32(turn->height) < 0.01f))
    {
        return;
    }
    PixelImage *const from = source_made(image, turn->method);
    if (from == EMBED_NULL)
    {
        return;
    }
    const double angle = (double)turn->angle * 3.14159265358979323846 / 180.0;
    const double cosine = arith_cos(angle);
    const double sine = arith_sin(angle);
    const double slant = arith_tan((double)turn->slant * 3.14159265358979323846 / 180.0);
    const double pivot_x = turn->x + (turn->pivot_x * turn->width);
    const double pivot_y = turn->y + (turn->pivot_y * turn->height);
    const embed_u32 clear = pixel_clear_word(sprite);
    // the box of the four turned corners bounds the walk
    double left = 1.0e9;
    double right = -1.0e9;
    double top = 1.0e9;
    double bottom = -1.0e9;
    for (unsigned int corner = 0u; corner < 4u; corner += 1u)
    {
        const double down = turn->y + (((corner >> 1u) != 0u) ? turn->height : 0.0f) - pivot_y;
        const double across = (turn->x + (((corner & 1u) != 0u) ? turn->width : 0.0f) - pivot_x) + (down * slant);
        const double x = pivot_x + (across * cosine) - (down * sine);
        const double y = pivot_y + (across * sine) + (down * cosine);
        left = arith_min(left, x);
        right = arith_max(right, x);
        top = arith_min(top, y);
        bottom = arith_max(bottom, y);
    }
    const int from_x = (int)arith_clamp(arith_floor(left), 0.0, to->width);
    const int to_x = (int)arith_clamp(arith_ceil(right), 0.0, to->width);
    const int from_y = (int)arith_clamp(arith_floor(top), 0.0, to->height);
    const int to_y = (int)arith_clamp(arith_ceil(bottom), 0.0, to->height);
    for (int y = from_y; y < to_y; y += 1)
    {
        for (int x = from_x; x < to_x; x += 1)
        {
            const double off_x = (double)x + 0.5 - pivot_x;
            const double off_y = (double)y + 0.5 - pivot_y;
            const double down = (off_y * cosine) - (off_x * sine);
            const double across = (off_x * cosine) + (off_y * sine) - (down * slant);
            double u = (across + pivot_x - turn->x) / turn->width;
            double v = (down + pivot_y - turn->y) / turn->height;
            // the smallest step keeps a place on the line between two pixels on one side of it
            u += 1.0e-9;
            v += 1.0e-9;
            if ((u < 0.0) || (v < 0.0) || (u >= 1.0) || (v >= 1.0))
            {
                continue;
            }
            u = (turn->flip_x != 0u) ? (1.0 - u) : u;
            v = (turn->flip_y != 0u) ? (1.0 - v) : v;
            const int mask_x = (int)arith_min(arith_floor(u * image->width), (double)image->width - 1.0);
            const int mask_y = (int)arith_min(arith_floor(v * image->height), (double)image->height - 1.0);
            if ((mask != EMBED_NULL) && (pixel_image_at(mask, mask_x, mask_y, 0u) == 0u))
            {
                continue;
            }
            const embed_word at = ((embed_word)y * to->width) + (embed_word)x;
            const embed_u32 word =
                (turn->method == PIXEL_BILINEAR)
                    ? bilinear_at(sprite, from, u * from->width, v * from->height)
                    : pixel_image_at(from, (int)arith_min(arith_floor(u * from->width), (double)from->width - 1.0),
                                     (int)arith_min(arith_floor(v * from->height), (double)from->height - 1.0), clear);
            if (word != clear)
            {
                to->pixels[at] = (sprite->mode == PIXEL_INDEXED) ? word : pixel_over(to->pixels[at], word, 0u, 255u);
            }
            if (mask_to != EMBED_NULL)
            {
                mask_to->pixels[at] = 1u;
            }
        }
    }
    pixel_image_free(from);
}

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
    PixelImage *const made = pixel_image_work(image->width * 2u, image->height * 2u, image->empty);
    if (made == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    const int width = (int)image->width;
    const int height = (int)image->height;
    for (int y = 0; y < height; y += 1)
    {
        int looked = 0;
        for (int x = 0; x < width; x += 1)
        {
            if (x == looked)
            {
                // empty pixels among empty pixels stay empty
                int run = 0;
                const int empty = pixel_image_empty_run(image, x, y, 1, &run);
                looked = x + run;
                if (empty)
                {
                    x = looked - 1;
                    continue;
                }
            }
            const embed_u32 here = pixel_image_at(image, x, y, 0u);
            const embed_u32 up = pixel_image_at(image, x, y - 1, here);
            const embed_u32 down = pixel_image_at(image, x, y + 1, here);
            const embed_u32 left = pixel_image_at(image, x - 1, y, here);
            const embed_u32 right = pixel_image_at(image, x + 1, y, here);
            const int edge = (up != down) && (left != right);
            pixel_image_put(made, 2 * x, 2 * y, (edge && (left == up)) ? left : here);
            pixel_image_put(made, (2 * x) + 1, 2 * y, (edge && (up == right)) ? right : here);
            pixel_image_put(made, 2 * x, (2 * y) + 1, (edge && (left == down)) ? left : here);
            pixel_image_put(made, (2 * x) + 1, (2 * y) + 1, (edge && (down == right)) ? right : here);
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

// the word of the pixel x, y of `from` at the size `width` by `height`
static embed_u32 scaled_at(const PixelSprite *sprite, const PixelImage *from, int x, int y, unsigned int width,
                           unsigned int height, unsigned int method)
{
    if (method == PIXEL_BILINEAR)
    {
        return bilinear_at(sprite, from, ((double)x + 0.5) * from->width / width,
                           ((double)y + 0.5) * from->height / height);
    }
    // the middle of the pixel in the source, in whole numbers. The products of two sides fit 64 bits
    const long long across = ((2LL * x) + 1LL) * from->width / (2LL * width);
    const long long down = ((2LL * y) + 1LL) * from->height / (2LL * height);
    return pixel_image_at(from, (int)across, (int)down, 0u);
}

PixelImage *pixel_scaled(const PixelSprite *sprite, const PixelImage *image, unsigned int width, unsigned int height,
                         unsigned int method)
{
    PixelImage *const made = pixel_image_made(width, height, image->empty);
    PixelImage *const from = source_made(image, method);
    if ((made == EMBED_NULL) || (from == EMBED_NULL))
    {
        pixel_image_free(made);
        pixel_image_free(from);
        return EMBED_NULL;
    }
    const unsigned int blocks = pixel_image_blocks(made);
    const int clears = from->empty == pixel_clear_word(sprite);
    for (unsigned int at = 0u; at < blocks; at += 1u)
    {
        Rect place;
        (void)pixel_image_block(made, at, &place);
        // the pixels that the block reads, with the one beside them that the bilinear method takes too
        const Rect read = {(int)(((long long)place.x * from->width) / width) - 1,
                           (int)(((long long)place.y * from->height) / height) - 1,
                           (int)(((long long)place.width * from->width) / width) + 4,
                           (int)(((long long)place.height * from->height) / height) + 4};
        if (clears && !pixel_image_occupied(from, read))
        {
            continue;
        }
        for (int y = place.y; y < (place.y + place.height); y += 1)
        {
            for (int x = place.x; x < (place.x + place.width); x += 1)
            {
                pixel_image_put(made, x, y, scaled_at(sprite, from, x, y, width, height, method));
            }
        }
    }
    pixel_image_free(from);
    return pixel_image_whole(made);
}

// a turn as it goes over the blocks of the canvas, with the numbers that each pixel needs
typedef struct
{
    const PixelSprite *sprite;
    const PixelImage *image;
    const PixelImage *from;
    const PixelImage *mask;
    const PixelTurn *turn;
    PixelImage *to;
    PixelImage *mask_to;
    double cosine;
    double sine;
    double slant;
    double pivot_x;
    double pivot_y;
    embed_u32 clear;
    PixelBlockFilled filled;
} TurnRun;

// the place of the pixel x, y of the canvas in the image before the turn, as a share of each side
static void turn_shares(const TurnRun *run, int x, int y, double *u, double *v)
{
    const PixelTurn *const turn = run->turn;
    const double off_x = (double)x + 0.5 - run->pivot_x;
    const double off_y = (double)y + 0.5 - run->pivot_y;
    const double down = (off_y * run->cosine) - (off_x * run->sine);
    const double across = (off_x * run->cosine) + (off_y * run->sine) - (down * run->slant);
    // the smallest step keeps a place on the line between two pixels on one side of it
    *u = ((across + run->pivot_x - turn->x) / turn->width) + 1.0e-9;
    *v = ((down + run->pivot_y - turn->y) / turn->height) + 1.0e-9;
}

static void pixel_turned_put(const TurnRun *run, int x, int y)
{
    const PixelTurn *const turn = run->turn;
    const PixelImage *const image = run->image;
    const PixelImage *const from = run->from;
    double u = 0.0;
    double v = 0.0;
    turn_shares(run, x, y, &u, &v);
    if ((u < 0.0) || (v < 0.0) || (u >= 1.0) || (v >= 1.0))
    {
        return;
    }
    u = (turn->flip_x != 0u) ? (1.0 - u) : u;
    v = (turn->flip_y != 0u) ? (1.0 - v) : v;
    const int mask_x = (int)arith_min(arith_floor(u * image->width), (double)image->width - 1.0);
    const int mask_y = (int)arith_min(arith_floor(v * image->height), (double)image->height - 1.0);
    if ((run->mask != EMBED_NULL) && (pixel_image_at(run->mask, mask_x, mask_y, 0u) == 0u))
    {
        return;
    }
    const embed_u32 word =
        (turn->method == PIXEL_BILINEAR)
            ? bilinear_at(run->sprite, from, u * from->width, v * from->height)
            : pixel_image_at(from, (int)arith_min(arith_floor(u * from->width), (double)from->width - 1.0),
                             (int)arith_min(arith_floor(v * from->height), (double)from->height - 1.0), run->clear);
    if (word != run->clear)
    {
        const embed_u32 under = pixel_image_at(run->to, x, y, run->clear);
        pixel_image_put(run->to, x, y, (run->sprite->mode == PIXEL_INDEXED) ? word : pixel_over(under, word, 0u, 255u));
    }
    if (run->mask_to != EMBED_NULL)
    {
        pixel_image_put(run->mask_to, x, y, 1u);
    }
}

// The pixels of an image of `width` by `height` pixels that the shares `low` to `high` read, with those beside them
static Rect turn_read(const double *low, const double *high, unsigned int width, unsigned int height)
{
    const int left = (int)arith_floor(low[0] * width) - 2;
    const int top = (int)arith_floor(low[1] * height) - 2;
    return (Rect){left, top, (int)arith_floor(high[0] * width) + 3 - left,
                  (int)arith_floor(high[1] * height) + 3 - top};
}

// The pixels `place` of one block of the canvas turned at once. 1, or 0 where the pixels go one by one. The turn keeps
// lines straight, and thus the corners of the place bound the shares of each pixel in it
static int turn_block(TurnRun *run, Rect place)
{
    double low[2] = {1.0e9, 1.0e9};
    double high[2] = {-1.0e9, -1.0e9};
    for (int corner = 0; corner < 4; corner += 1)
    {
        double share[2];
        turn_shares(run, place.x + (((corner & 1) != 0) ? (place.width - 1) : 0),
                    place.y + (((corner >> 1) != 0) ? (place.height - 1) : 0), &share[0], &share[1]);
        for (int side = 0; side < 2; side += 1)
        {
            low[side] = arith_min(low[side], share[side]);
            high[side] = arith_max(high[side], share[side]);
        }
    }
    // the last bits of the shares can differ from the bounds, by far less than this step
    const double step = 1.0e-10;
    if ((high[0] < -step) || (high[1] < -step) || (low[0] > (1.0 + step)) || (low[1] > (1.0 + step)))
    {
        return 1;
    }
    const PixelTurn *const turn = run->turn;
    const int flips[2] = {turn->flip_x != 0u, turn->flip_y != 0u};
    double first[2];
    double last[2];
    for (int side = 0; side < 2; side += 1)
    {
        const double from = arith_clamp(low[side], 0.0, 1.0);
        const double to = arith_clamp(high[side], 0.0, 1.0);
        first[side] = flips[side] ? (1.0 - to) : from;
        last[side] = flips[side] ? (1.0 - from) : to;
    }
    const PixelImage *const mask = run->mask;
    const int still =
        (mask != EMBED_NULL) && !pixel_image_occupied(mask, turn_read(first, last, mask->width, mask->height));
    if (still && (mask->empty == 0u))
    {
        return 1;
    }
    if ((run->from->empty != run->clear) ||
        pixel_image_occupied(run->from, turn_read(first, last, run->from->width, run->from->height)))
    {
        return 0;
    }
    if (run->mask_to == EMBED_NULL)
    {
        return 1;
    }
    const int inside = (low[0] > step) && (low[1] > step) && (high[0] < (1.0 - step)) && (high[1] < (1.0 - step));
    if (!inside || !(still || (mask == EMBED_NULL)))
    {
        return 0;
    }
    pixel_image_block_filled(run->mask_to, place, 1u, &run->filled);
    return 1;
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
    TurnRun run = {.sprite = sprite,
                   .image = image,
                   .from = from,
                   .mask = mask,
                   .turn = turn,
                   .to = to,
                   .mask_to = mask_to,
                   .cosine = cosine,
                   .sine = sine,
                   .slant = slant,
                   .pivot_x = pivot_x,
                   .pivot_y = pivot_y,
                   .clear = pixel_clear_word(sprite)};
    const Rect box = {from_x, from_y, to_x - from_x, to_y - from_y};
    const unsigned int blocks = pixel_image_blocks(to);
    for (unsigned int at = 0u; at < blocks; at += 1u)
    {
        Rect place;
        (void)pixel_image_block(to, at, &place);
        const Rect met = pixel_rect_met(place, box);
        if ((met.width <= 0) || (met.height <= 0) || turn_block(&run, met))
        {
            continue;
        }
        for (int y = met.y; y < (met.y + met.height); y += 1)
        {
            for (int x = met.x; x < (met.x + met.width); x += 1)
            {
                pixel_turned_put(&run, x, y);
            }
        }
    }
    pixel_image_free(from);
}

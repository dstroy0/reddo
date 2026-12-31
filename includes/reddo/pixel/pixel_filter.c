// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_filter.c: the filters. Each reads the pixels of one image and writes those of another, inside the selection and
// for the channels of the filter alone
#include "pixel.h"

#include "base/arith/arith.h"

// the most pixels of the window of a despeckle, and the most points of a curve
#define FILTER_WINDOW 225u
#define FILTER_WINDOW_SIDE 15
// the least lines of a band of a filter that goes to the workers
#define FILTER_LINES 16u
// a color in the four lanes of a word: 1 in each, the bit over a byte of each, and the high bit of each
#define LANES_ONE 0x0001000100010001ULL
#define LANES_CARRY 0x0100010001000100ULL
#define LANES_HIGH 0x8000800080008000ULL

static unsigned int byte_of(int value)
{
    return (value < 0) ? 0u : ((value > 255) ? 255u : (unsigned int)value);
}

static Color filter_read(const PixelFilter *filter, int x, int y)
{
    return pixel_word_color(filter->sprite, pixel_image_at(filter->from, x, y, pixel_clear_word(filter->sprite)));
}

// the color `made` written at x, y, with each channel that the filter leaves out as before
static void filter_put(const PixelFilter *filter, int x, int y, Color made)
{
    if (!pixel_masked(filter->sprite, x, y))
    {
        return;
    }
    const Color held = filter_read(filter, x, y);
    Color keep = ((filter->channels & PIXEL_CHANNEL_RED) != 0u) ? 0u : 0x00ff0000u;
    keep |= ((filter->channels & PIXEL_CHANNEL_GREEN) != 0u) ? 0u : 0x0000ff00u;
    keep |= ((filter->channels & PIXEL_CHANNEL_BLUE) != 0u) ? 0u : 0x000000ffu;
    keep |= ((filter->channels & PIXEL_CHANNEL_ALPHA) != 0u) ? 0u : 0xff000000u;
    const Color joined = (held & keep) | (made & ~keep);
    if (joined != held)
    {
        filter->to->pixels[((embed_word)y * filter->to->width) + (embed_word)x] =
            pixel_color_word(filter->sprite, joined);
    }
}

void pixel_filter_outline(const PixelFilter *filter, Color color, unsigned int place, unsigned int matrix)
{
    for (int y = 0; y < (int)filter->from->height; y += 1)
    {
        for (int x = 0; x < (int)filter->from->width; x += 1)
        {
            const int here = ALPHA_OF(filter_read(filter, x, y)) != 0u;
            if (here != (place == PIXEL_OUTLINE_INSIDE))
            {
                continue;
            }
            // the matrix has a bit for each of the nine pixels round x, y, row after row
            int found = 0;
            for (unsigned int bit = 0u; bit < 9u; bit += 1u)
            {
                const int across = x + (int)(bit % 3u) - 1;
                const int down = y + (int)(bit / 3u) - 1;
                const int there = ALPHA_OF(filter_read(filter, across, down)) != 0u;
                found = found || ((((matrix >> bit) & 1u) != 0u) && (there != here));
            }
            if (found)
            {
                filter_put(filter, x, y, color);
            }
        }
    }
}

void pixel_filter_replaced(const PixelFilter *filter, Color from, Color to, unsigned int tolerance)
{
    for (int y = 0; y < (int)filter->from->height; y += 1)
    {
        for (int x = 0; x < (int)filter->from->width; x += 1)
        {
            const Color read = filter_read(filter, x, y);
            int near = 1;
            for (unsigned int shift = 0u; shift < 32u; shift += 8u)
            {
                const unsigned int one = (read >> shift) & 0xffu;
                const unsigned int two = (from >> shift) & 0xffu;
                near = near && (((one > two) ? (one - two) : (two - one)) <= tolerance);
            }
            if (near)
            {
                filter_put(filter, x, y, to);
            }
        }
    }
}

void pixel_filter_inverted(const PixelFilter *filter)
{
    for (int y = 0; y < (int)filter->from->height; y += 1)
    {
        for (int x = 0; x < (int)filter->from->width; x += 1)
        {
            const Color read = filter_read(filter, x, y);
            if ((ALPHA_OF(read) != 0u) || ((filter->channels & PIXEL_CHANNEL_ALPHA) != 0u))
            {
                filter_put(filter, x, y, ~read);
            }
        }
    }
}

void pixel_filter_bright(const PixelFilter *filter, int brightness, int contrast)
{
    unsigned int table[256];
    const float slope = arith_tan_f32((((float)contrast / 100.0f) + 1.0f) * 0.78539816f * 0.9999f);
    for (int value = 0; value < 256; value += 1)
    {
        const float light = ((float)value / 255.0f) + ((float)brightness / 100.0f);
        table[value] =
            (unsigned int)arith_round_whole_f32(arith_clamp_f32(((light - 0.5f) * slope) + 0.5f, 0.0f, 1.0f) * 255.0f);
    }
    for (int y = 0; y < (int)filter->from->height; y += 1)
    {
        for (int x = 0; x < (int)filter->from->width; x += 1)
        {
            const Color read = filter_read(filter, x, y);
            if (ALPHA_OF(read) != 0u)
            {
                filter_put(filter, x, y,
                           RGBA(table[RED_OF(read)], table[GREEN_OF(read)], table[BLUE_OF(read)], ALPHA_OF(read)));
            }
        }
    }
}

void pixel_filter_hue(const PixelFilter *filter, int hue, int saturation, int lightness, int alpha, unsigned int value)
{
    for (int y = 0; y < (int)filter->from->height; y += 1)
    {
        for (int x = 0; x < (int)filter->from->width; x += 1)
        {
            const Color read = filter_read(filter, x, y);
            if (ALPHA_OF(read) == 0u)
            {
                continue;
            }
            PixelHsv made = (value != 0u) ? pixel_hsv(read) : pixel_hsl(read);
            made.hue = arith_remainder_f32(made.hue + (float)hue + 720.0f, 360.0f);
            made.saturation = arith_clamp_f32(made.saturation * (1.0f + ((float)saturation / 100.0f)), 0.0f, 1.0f);
            made.value = arith_clamp_f32(made.value + ((float)lightness / 100.0f), 0.0f, 1.0f);
            const unsigned int opaque = byte_of((int)ALPHA_OF(read) + ((alpha * 255) / 100));
            filter_put(filter, x, y, (value != 0u) ? pixel_hsv_color(made, opaque) : pixel_hsl_color(made, opaque));
        }
    }
}

void pixel_filter_curve(const PixelFilter *filter, const int *points, unsigned int count)
{
    unsigned int table[256];
    for (int value = 0; value < 256; value += 1)
    {
        unsigned int at = 0u;
        while ((at < count) && (points[2u * at] < value))
        {
            at += 1u;
        }
        if ((count == 0u) || (at == 0u) || (at == count))
        {
            // before the first point and past the last one, the curve is flat
            const int flat = (count == 0u) ? value : points[(2u * ((at == 0u) ? 0u : (count - 1u))) + 1u];
            table[value] = byte_of(flat);
            continue;
        }
        const int x0 = points[2u * (at - 1u)];
        const int y0 = points[(2u * (at - 1u)) + 1u];
        const int x1 = points[2u * at];
        const int y1 = points[(2u * at) + 1u];
        table[value] = byte_of((x1 == x0) ? y1 : (y0 + (((y1 - y0) * (value - x0)) / (x1 - x0))));
    }
    for (int y = 0; y < (int)filter->from->height; y += 1)
    {
        for (int x = 0; x < (int)filter->from->width; x += 1)
        {
            const Color read = filter_read(filter, x, y);
            if (ALPHA_OF(read) != 0u)
            {
                filter_put(
                    filter, x, y,
                    RGBA(table[RED_OF(read)], table[GREEN_OF(read)], table[BLUE_OF(read)], table[ALPHA_OF(read)]));
            }
        }
    }
}

// the place `at`, or the nearest of the `count` places for one past them
static int side_kept(int at, int count)
{
    return (at < 0) ? 0 : ((at >= count) ? (count - 1) : at);
}

// a filter whose lines go to the workers in bands, with the numbers of its call
typedef struct
{
    const PixelFilter *filter;
    const int *weights;
    int width;
    int height;
    int over;
    int bias;
} FilterBands;

static void matrix_run(void *context, unsigned int from, unsigned int to)
{
    const FilterBands *const bands = (const FilterBands *)context;
    const PixelFilter *const filter = bands->filter;
    const int width = (int)filter->from->width;
    const int height = (int)filter->from->height;
    const int side = bands->width;
    const int reach = side / 2;
    for (int y = (int)from; y < (int)to; y += 1)
    {
        for (int x = 0; x < width; x += 1)
        {
            int parts[4] = {0, 0, 0, 0};
            const Color here = filter_read(filter, x, y);
            for (int at = 0; at < (side * side); at += 1)
            {
                const Color read = filter_read(filter, side_kept(x + (at % side) - reach, width),
                                               side_kept(y + (at / side) - reach, height));
                // an empty pixel gives no color. The color of the middle stands in for it
                const Color color = (ALPHA_OF(read) != 0u) ? read : (here & 0x00ffffffu);
                parts[0] += bands->weights[at] * (int)RED_OF(color);
                parts[1] += bands->weights[at] * (int)GREEN_OF(color);
                parts[2] += bands->weights[at] * (int)BLUE_OF(color);
                parts[3] += bands->weights[at] * (int)ALPHA_OF(read);
            }
            const Color made =
                RGBA(byte_of((parts[0] / bands->over) + bands->bias), byte_of((parts[1] / bands->over) + bands->bias),
                     byte_of((parts[2] / bands->over) + bands->bias), byte_of(parts[3] / bands->over));
            if ((ALPHA_OF(here) != 0u) || ((filter->channels & PIXEL_CHANNEL_ALPHA) != 0u))
            {
                filter_put(filter, x, y, made);
            }
        }
    }
}

void pixel_filter_matrix(const PixelFilter *filter, const int *weights, unsigned int side, int divisor, int bias)
{
    int sum = 0;
    for (unsigned int at = 0u; at < (side * side); at += 1u)
    {
        sum += weights[at];
    }
    FilterBands bands = {.filter = filter,
                         .weights = weights,
                         .width = (int)side,
                         .over = (divisor != 0) ? divisor : ((sum != 0) ? sum : 1),
                         .bias = bias};
    pixel_bands_run(matrix_run, &bands, filter->from->height, FILTER_LINES);
}

// The middle of the `count` colors at `lanes` for each channel. A channel has 16 bits of a word. The search makes the
// middle from its high bit down: a bit is 1 where enough of the colors are as large
static Color lanes_middle(const embed_u64 *lanes, unsigned int count)
{
    const embed_u64 wanted = LANES_ONE * (count - (count / 2u));
    embed_u64 middle = 0ULL;
    for (unsigned int bit = 8u; bit > 0u; bit -= 1u)
    {
        const embed_u64 tried = middle | (LANES_ONE << (bit - 1u));
        embed_u64 large = 0ULL;
        for (unsigned int at = 0u; at < count; at += 1u)
        {
            // the bit 8 of a lane stays 1 where the color is not below the tried one
            large += (((lanes[at] | LANES_CARRY) - tried) >> 8u) & LANES_ONE;
        }
        // the counts are below 2^15, and thus the bit 15 of a lane tells which are enough
        const embed_u64 enough = (((large | LANES_HIGH) - wanted) >> 15u) & LANES_ONE;
        middle |= enough << (bit - 1u);
    }
    return pixel_lanes_color(middle);
}

static void despeckle_run(void *context, unsigned int from, unsigned int to)
{
    const FilterBands *const bands = (const FilterBands *)context;
    const PixelFilter *const filter = bands->filter;
    embed_u64 lanes[FILTER_WINDOW];
    for (int y = (int)from; y < (int)to; y += 1)
    {
        for (int x = 0; x < (int)filter->from->width; x += 1)
        {
            unsigned int count = 0u;
            for (int down = 0; down < bands->height; down += 1)
            {
                for (int across = 0; across < bands->width; across += 1)
                {
                    // a pixel past a side is the last one before it
                    lanes[count] = pixel_color_lanes(
                        filter_read(filter, side_kept(x + across - (bands->width / 2), (int)filter->from->width),
                                    side_kept(y + down - (bands->height / 2), (int)filter->from->height)));
                    count += 1u;
                }
            }
            filter_put(filter, x, y, lanes_middle(lanes, count));
        }
    }
}

void pixel_filter_despeckled(const PixelFilter *filter, unsigned int width, unsigned int height)
{
    const int whole = (width != 0u) && (height != 0u) && ((width * height) <= FILTER_WINDOW);
    FilterBands bands = {.filter = filter,
                         .width = whole ? (int)width : FILTER_WINDOW_SIDE,
                         .height = whole ? (int)height : FILTER_WINDOW_SIDE};
    pixel_bands_run(despeckle_run, &bands, filter->from->height, FILTER_LINES);
}

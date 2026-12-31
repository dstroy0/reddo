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
#define FILTER_LINES PIXEL_BLOCK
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

// the word `word` with the color `made`, with each channel that the filter leaves out as before
static embed_u32 word_filtered(const PixelFilter *filter, embed_u32 word, Color made)
{
    const Color held = pixel_word_color(filter->sprite, word);
    Color keep = ((filter->channels & PIXEL_CHANNEL_RED) != 0u) ? 0u : 0x00ff0000u;
    keep |= ((filter->channels & PIXEL_CHANNEL_GREEN) != 0u) ? 0u : 0x0000ff00u;
    keep |= ((filter->channels & PIXEL_CHANNEL_BLUE) != 0u) ? 0u : 0x000000ffu;
    keep |= ((filter->channels & PIXEL_CHANNEL_ALPHA) != 0u) ? 0u : 0xff000000u;
    const Color joined = (held & keep) | (made & ~keep);
    return (joined != held) ? pixel_color_word(filter->sprite, joined) : word;
}

static void filter_put(const PixelFilter *filter, int x, int y, Color made)
{
    if (!pixel_masked(filter->sprite, x, y))
    {
        return;
    }
    const embed_u32 word = pixel_image_at(filter->from, x, y, pixel_clear_word(filter->sprite));
    const embed_u32 put = word_filtered(filter, word, made);
    if (put != word)
    {
        pixel_image_put(filter->to, x, y, put);
    }
}

// ---- the filters that look at one pixel ----

// A filter that makes a color of a color, with the numbers of its call. `read` and `made` are the last pixel, since the
// pixels of one color are often side by side
typedef struct FilterColors
{
    const PixelFilter *filter;
    Color (*color)(const struct FilterColors *colors, Color read);
    const unsigned int *table;
    Color from;
    Color to;
    unsigned int tolerance;
    int hue;
    int saturation;
    int lightness;
    int alpha;
    unsigned int value;
    int some;
    embed_u32 word;
    embed_u32 made;
} FilterColors;

static embed_u32 word_colored(FilterColors *colors, embed_u32 word)
{
    if (!colors->some || (word != colors->word))
    {
        const PixelFilter *const filter = colors->filter;
        colors->some = 1;
        colors->word = word;
        colors->made = word_filtered(filter, word, colors->color(colors, pixel_word_color(filter->sprite, word)));
    }
    return colors->made;
}

static void words_colored(void *context, embed_u32 *words, unsigned int count)
{
    // Explicit cast reads the context as the filter that the call gave, and so in the run below
    FilterColors *const colors = (FilterColors *)context;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        words[at] = word_colored(colors, words[at]);
    }
}

static void words_masked(void *context, embed_u32 *words, const embed_u32 *others, unsigned int count)
{
    FilterColors *const colors = (FilterColors *)context;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        words[at] = (others[at] != 0u) ? word_colored(colors, words[at]) : words[at];
    }
}

// The filter run over the blocks of `to`, which has the pixels of `from`. The empty pixels change with one word
static void filter_colored(FilterColors *colors)
{
    const PixelFilter *const filter = colors->filter;
    if (filter->sprite->mask == EMBED_NULL)
    {
        pixel_image_mapped(filter->to, words_colored, colors);
        return;
    }
    pixel_image_joined(filter->to, filter->sprite->mask, words_masked, colors);
}

static Color color_replaced(const FilterColors *colors, Color read)
{
    int near = 1;
    for (unsigned int shift = 0u; shift < 32u; shift += 8u)
    {
        const unsigned int one = (read >> shift) & 0xffu;
        const unsigned int two = (colors->from >> shift) & 0xffu;
        near = near && (((one > two) ? (one - two) : (two - one)) <= colors->tolerance);
    }
    return near ? colors->to : read;
}

void pixel_filter_replaced(const PixelFilter *filter, Color from, Color to, unsigned int tolerance)
{
    FilterColors colors = {.filter = filter, .color = color_replaced, .from = from, .to = to, .tolerance = tolerance};
    filter_colored(&colors);
}

static Color color_inverted(const FilterColors *colors, Color read)
{
    return ((ALPHA_OF(read) != 0u) || ((colors->filter->channels & PIXEL_CHANNEL_ALPHA) != 0u)) ? ~read : read;
}

void pixel_filter_inverted(const PixelFilter *filter)
{
    FilterColors colors = {.filter = filter, .color = color_inverted};
    filter_colored(&colors);
}

static Color color_bright(const FilterColors *colors, Color read)
{
    const unsigned int *const table = colors->table;
    return (ALPHA_OF(read) != 0u)
               ? RGBA(table[RED_OF(read)], table[GREEN_OF(read)], table[BLUE_OF(read)], ALPHA_OF(read))
               : read;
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
    FilterColors colors = {.filter = filter, .color = color_bright, .table = table};
    filter_colored(&colors);
}

static Color color_hued(const FilterColors *colors, Color read)
{
    if (ALPHA_OF(read) == 0u)
    {
        return read;
    }
    PixelHsv made = (colors->value != 0u) ? pixel_hsv(read) : pixel_hsl(read);
    made.hue = arith_remainder_f32(made.hue + (float)colors->hue + 720.0f, 360.0f);
    made.saturation = arith_clamp_f32(made.saturation * (1.0f + ((float)colors->saturation / 100.0f)), 0.0f, 1.0f);
    made.value = arith_clamp_f32(made.value + ((float)colors->lightness / 100.0f), 0.0f, 1.0f);
    const unsigned int opaque = byte_of((int)ALPHA_OF(read) + ((colors->alpha * 255) / 100));
    return (colors->value != 0u) ? pixel_hsv_color(made, opaque) : pixel_hsl_color(made, opaque);
}

void pixel_filter_hue(const PixelFilter *filter, int hue, int saturation, int lightness, int alpha, unsigned int value)
{
    FilterColors colors = {.filter = filter,
                           .color = color_hued,
                           .hue = hue,
                           .saturation = saturation,
                           .lightness = lightness,
                           .alpha = alpha,
                           .value = value};
    filter_colored(&colors);
}

static Color color_curved(const FilterColors *colors, Color read)
{
    const unsigned int *const table = colors->table;
    return (ALPHA_OF(read) != 0u)
               ? RGBA(table[RED_OF(read)], table[GREEN_OF(read)], table[BLUE_OF(read)], table[ALPHA_OF(read)])
               : read;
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
    FilterColors colors = {.filter = filter, .color = color_curved, .table = table};
    filter_colored(&colors);
}

// ---- the filters that look round a pixel ----

// How many pixels from x, y the filter passes by, since they and those up to `reach` pixels from them are empty and
// stay so. `looked` is the next pixel to look from, one time for each block of the row
static int empties_passed(const PixelFilter *filter, int x, int y, int reach, int *looked)
{
    if (x != *looked)
    {
        return 0;
    }
    int run = 0;
    const int empty = pixel_image_empty_run(filter->from, x, y, reach, &run);
    *looked = x + run;
    return empty ? run : 0;
}

void pixel_filter_outline(const PixelFilter *filter, Color color, unsigned int place, unsigned int matrix)
{
    // the pixels past the canvas have no color, and thus empty pixels with one have an edge there
    const int clear = ALPHA_OF(pixel_word_color(filter->sprite, filter->from->empty)) == 0u;
    for (int y = 0; y < (int)filter->from->height; y += 1)
    {
        int looked = clear ? 0 : -1;
        for (int x = 0; x < (int)filter->from->width; x += 1)
        {
            const int passed = empties_passed(filter, x, y, 1, &looked);
            if (passed > 0)
            {
                x += passed - 1;
                continue;
            }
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

// the place `at`, or the nearest of the `count` places for one past them
static int side_kept(int at, int count)
{
    return (at < 0) ? 0 : ((at >= count) ? (count - 1) : at);
}

// A filter whose lines go to the workers in bands, with the numbers of its call. `still` is 1 where an empty pixel
// among empty pixels stays as it is
typedef struct
{
    const PixelFilter *filter;
    const int *weights;
    int width;
    int height;
    int over;
    int bias;
    int still;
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
        int looked = (bands->still != 0) ? 0 : -1;
        for (int x = 0; x < width; x += 1)
        {
            const int passed = empties_passed(filter, x, y, reach, &looked);
            if (passed > 0)
            {
                x += passed - 1;
                continue;
            }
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
    const int over = (divisor != 0) ? divisor : ((sum != 0) ? sum : 1);
    // what the matrix makes of an empty pixel among empty pixels
    const embed_u32 empty = filter->from->empty;
    const Color read = pixel_word_color(filter->sprite, empty);
    const Color made =
        RGBA(byte_of(((sum * (int)RED_OF(read)) / over) + bias), byte_of(((sum * (int)GREEN_OF(read)) / over) + bias),
             byte_of(((sum * (int)BLUE_OF(read)) / over) + bias), byte_of((sum * (int)ALPHA_OF(read)) / over));
    const int changes = (ALPHA_OF(read) != 0u) || ((filter->channels & PIXEL_CHANNEL_ALPHA) != 0u);
    FilterBands bands = {.filter = filter,
                         .weights = weights,
                         .width = (int)side,
                         .over = over,
                         .bias = bias,
                         .still = !changes || (word_filtered(filter, empty, made) == empty)};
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
    const int reach = ((bands->width > bands->height) ? bands->width : bands->height) / 2;
    for (int y = (int)from; y < (int)to; y += 1)
    {
        int looked = 0;
        for (int x = 0; x < (int)filter->from->width; x += 1)
        {
            // the middle of equal colors is that color
            const int passed = empties_passed(filter, x, y, reach, &looked);
            if (passed > 0)
            {
                x += passed - 1;
                continue;
            }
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

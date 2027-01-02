// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_palette.c: colors as hue, saturation and light, and the palette of a sprite with its sorts, its ramps and its
// files. Here too is the change of the mode of a sprite
#include "pixel.h"

#include "base/arith/arith.h"
#include "text/text.h"

// the bins of the count of the colors: 4 bits of each channel
#define PALETTE_BINS 65536u

unsigned int pixel_light(Color color)
{
    // the weights of the light of Rec. 709, over 2^16
    return ((RED_OF(color) * 13933u) + (GREEN_OF(color) * 46871u) + (BLUE_OF(color) * 4732u) + 32768u) >> 16u;
}

Color pixel_mixed(Color one, Color other, float share)
{
    const float one_alpha = (float)ALPHA_OF(one) * (1.0f - share);
    const float other_alpha = (float)ALPHA_OF(other) * share;
    const float alpha = one_alpha + other_alpha;
    if (alpha < 0.5f)
    {
        return 0u;
    }
    unsigned int byte[3];
    for (unsigned int channel = 0u; channel < 3u; channel += 1u)
    {
        const unsigned int shift = 16u - (8u * channel);
        // the colors mix by their alpha, and thus an empty one gives no color
        const float whole =
            (((float)((one >> shift) & 0xffu) * one_alpha) + ((float)((other >> shift) & 0xffu) * other_alpha)) / alpha;
        byte[channel] = (unsigned int)arith_round_whole_f32(arith_clamp_f32(whole, 0.0f, 255.0f));
    }
    return RGBA(byte[0], byte[1], byte[2], (unsigned int)arith_round_whole_f32(alpha));
}

// the hue of a color with the least and the most of its channels
static float hue_of(const float *part, float least, float most)
{
    const float span = most - least;
    if (span <= 0.0f)
    {
        return 0.0f;
    }
    float hue = 0.0f;
    if (most <= part[0])
    {
        hue = (part[1] - part[2]) / span;
    }
    else if (most <= part[1])
    {
        hue = 2.0f + ((part[2] - part[0]) / span);
    }
    else
    {
        hue = 4.0f + ((part[0] - part[1]) / span);
    }
    hue *= 60.0f;
    return (hue < 0.0f) ? (hue + 360.0f) : hue;
}

static void parts_of(Color color, float *part, float *least, float *most)
{
    part[0] = (float)RED_OF(color) / 255.0f;
    part[1] = (float)GREEN_OF(color) / 255.0f;
    part[2] = (float)BLUE_OF(color) / 255.0f;
    *least = arith_min_f32(part[0], arith_min_f32(part[1], part[2]));
    *most = arith_max_f32(part[0], arith_max_f32(part[1], part[2]));
}

PixelHsv pixel_hsv(Color color)
{
    float part[3];
    float least = 0.0f;
    float most = 0.0f;
    parts_of(color, part, &least, &most);
    return (PixelHsv){hue_of(part, least, most), (most > 0.0f) ? ((most - least) / most) : 0.0f, most};
}

PixelHsv pixel_hsl(Color color)
{
    float part[3];
    float least = 0.0f;
    float most = 0.0f;
    parts_of(color, part, &least, &most);
    const float light = (least + most) / 2.0f;
    const float room = 1.0f - arith_abs_f32((2.0f * light) - 1.0f);
    return (PixelHsv){hue_of(part, least, most), (room > 0.0f) ? ((most - least) / room) : 0.0f, light};
}

// the color of the hue `hue` with the chroma `chroma` over the least channel `least`
static Color chroma_color(float hue, float chroma, float least, unsigned int alpha)
{
    const float place = arith_remainder_f32(hue + 360.0f, 360.0f) / 60.0f;
    const float second = chroma * (1.0f - arith_abs_f32(arith_remainder_f32(place, 2.0f) - 1.0f));
    static const unsigned char s_first[6] = {0u, 1u, 1u, 2u, 2u, 0u};
    static const unsigned char s_second[6] = {1u, 0u, 2u, 1u, 0u, 2u};
    const unsigned int part = (unsigned int)arith_clamp_f32(place, 0.0f, 5.0f);
    float channel[3] = {least, least, least};
    channel[s_first[part]] += chroma;
    channel[s_second[part]] += second;
    unsigned int byte[3];
    for (unsigned int at = 0u; at < 3u; at += 1u)
    {
        byte[at] = (unsigned int)arith_round_whole_f32(arith_clamp_f32(channel[at], 0.0f, 1.0f) * 255.0f);
    }
    return RGBA(byte[0], byte[1], byte[2], alpha);
}

Color pixel_hsv_color(PixelHsv hsv, unsigned int alpha)
{
    const float chroma = hsv.value * hsv.saturation;
    return chroma_color(hsv.hue, chroma, hsv.value - chroma, alpha);
}

unsigned int pixel_tone_most(unsigned int channel)
{
    if (channel == PIXEL_TONE_HUE)
    {
        return 359u;
    }
    return ((channel == PIXEL_TONE_SATURATION) || (channel == PIXEL_TONE_VALUE)) ? 100u : 255u;
}

// the bits below a part of a color that is a byte of its word
static unsigned int channel_shift(unsigned int channel)
{
    return (channel == PIXEL_TONE_ALPHA) ? 24u : (16u - (8u * channel));
}

unsigned int pixel_tone(Color color, unsigned int channel)
{
    const PixelHsv hsv = pixel_hsv(color);
    switch (channel)
    {
    case PIXEL_TONE_HUE:
        return (unsigned int)(hsv.hue + 0.5f) % 360u;
    case PIXEL_TONE_SATURATION:
        return (unsigned int)((hsv.saturation * 100.0f) + 0.5f);
    case PIXEL_TONE_VALUE:
        return (unsigned int)((hsv.value * 100.0f) + 0.5f);
    default:
        return (color >> channel_shift(channel)) & 0xffu;
    }
}

Color pixel_tone_put(Color color, unsigned int channel, unsigned int value)
{
    PixelHsv hsv = pixel_hsv(color);
    switch (channel)
    {
    case PIXEL_TONE_HUE:
        hsv.hue = (float)value;
        break;
    case PIXEL_TONE_SATURATION:
        hsv.saturation = (float)value / 100.0f;
        break;
    case PIXEL_TONE_VALUE:
        hsv.value = (float)value / 100.0f;
        break;
    default:
        return (color & ~(0xffu << channel_shift(channel))) | (value << channel_shift(channel));
    }
    return pixel_hsv_color(hsv, ALPHA_OF(color));
}

Color pixel_hsl_color(PixelHsv hsl, unsigned int alpha)
{
    const float chroma = (1.0f - arith_abs_f32((2.0f * hsl.value) - 1.0f)) * hsl.saturation;
    return chroma_color(hsl.hue, chroma, hsl.value - (chroma / 2.0f), alpha);
}

int pixel_palette_sized(PixelSprite *sprite, unsigned int colors)
{
    if ((colors == 0u) || (colors > PIXEL_COLORS))
    {
        return 0;
    }
    for (unsigned int at = sprite->colors; at < colors; at += 1u)
    {
        sprite->palette[at] = 0xff000000u;
    }
    sprite->colors = colors;
    return 1;
}

// each place of the palette made the one that the table of the context gives it
static void places_mapped(void *context, embed_u32 *words, unsigned int count)
{
    // Explicit cast reads the context as the table of the call
    const unsigned int *const places = (const unsigned int *)context;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        words[at] = (words[at] < PIXEL_COLORS) ? places[words[at]] : 0u;
    }
}

// 1 where a cel of the same layer before the cel `at` has the image `image`. The map of that cel gave it to both
static int image_mapped(const PixelSprite *sprite, unsigned long long at, const PixelImage *image)
{
    for (unsigned long long before = at % sprite->layers; before < at; before += sprite->layers)
    {
        if (pixel_cel_at(sprite, before).image == image)
        {
            return 1;
        }
    }
    return 0;
}

void pixel_palette_mapped(PixelSprite *sprite, const unsigned int *places)
{
    if (sprite->mode != PIXEL_INDEXED)
    {
        return;
    }
    const unsigned long long cels = (unsigned long long)sprite->layers * sprite->frames;
    for (unsigned long long at = 0ULL; at < (cels + sprite->tilesets); at += 1ULL)
    {
        const int tiles = at >= cels;
        // the place is that of a cel first, and then of a tileset, whose count is far below its range
        const unsigned int place = tiles ? (unsigned int)(at - cels) : 0u;
        PixelImage *const old = tiles ? pixel_tileset(sprite, place).image : pixel_cel_at(sprite, at).image;
        const int map = !tiles && (pixel_layer(sprite, at % sprite->layers).type == PIXEL_LAYER_TILEMAP);
        const int done = (old == EMBED_NULL) || map || (!tiles && image_mapped(sprite, at, old));
        PixelImage *const image = done ? EMBED_NULL : pixel_image_copied(old);
        if (image == EMBED_NULL)
        {
            continue;
        }
        // Explicit cast gives the table to the run, which only reads it
        pixel_image_mapped(image, places_mapped, (void *)places);
        // the linked cels go on with one image
        for (unsigned long long other = at; !tiles && (other < cels); other += sprite->layers)
        {
            PixelCel cel = pixel_cel_at(sprite, other);
            if (cel.image == old)
            {
                cel.image = pixel_image_held(image);
                pixel_cel_at_put(sprite, other, &cel);
                pixel_image_free(old);
            }
        }
        if (tiles)
        {
            PixelTileset set = pixel_tileset(sprite, place);
            set.image = pixel_image_held(image);
            pixel_tileset_put(sprite, place, &set);
            pixel_image_free(old);
        }
        pixel_image_free(image);
    }
    sprite->clear = places[sprite->clear & 0xffu];
}

// what the sort compares of `color`
static float sort_key(Color color, unsigned int by)
{
    const PixelHsv hsv = pixel_hsv(color);
    switch (by)
    {
    case PIXEL_SORT_HUE:
        return hsv.hue;
    case PIXEL_SORT_SATURATION:
        return hsv.saturation;
    case PIXEL_SORT_BRIGHTNESS:
        return hsv.value;
    case PIXEL_SORT_LUMINANCE:
        return (float)pixel_light(color);
    case PIXEL_SORT_RED:
        return (float)RED_OF(color);
    case PIXEL_SORT_GREEN:
        return (float)GREEN_OF(color);
    case PIXEL_SORT_BLUE:
        return (float)BLUE_OF(color);
    case PIXEL_SORT_ALPHA:
        return (float)ALPHA_OF(color);
    default:
        return 0.0f;
    }
}

void pixel_palette_sorted(PixelSprite *sprite, unsigned int from, unsigned int to, unsigned int by)
{
    unsigned int order[PIXEL_COLORS];
    unsigned int places[PIXEL_COLORS];
    Color colors[PIXEL_COLORS];
    for (unsigned int at = 0u; at < PIXEL_COLORS; at += 1u)
    {
        order[at] = at;
        colors[at] = sprite->palette[at];
    }
    const unsigned int end = (to < sprite->colors) ? to : (sprite->colors - 1u);
    for (unsigned int at = from; at <= end; at += 1u)
    {
        unsigned int put = at;
        if (by == PIXEL_SORT_REVERSE)
        {
            order[at] = end - (at - from);
            continue;
        }
        const float key = sort_key(colors[at], by);
        for (; (put > from) && (sort_key(colors[order[put - 1u]], by) > key); put -= 1u)
        {
            order[put] = order[put - 1u];
        }
        order[put] = at;
    }
    for (unsigned int at = 0u; at < PIXEL_COLORS; at += 1u)
    {
        places[order[at]] = at;
        sprite->palette[at] = colors[order[at]];
    }
    pixel_palette_mapped(sprite, places);
}

void pixel_palette_ramp(PixelSprite *sprite, unsigned int from, unsigned int to, unsigned int hue)
{
    if ((to >= sprite->colors) || (from >= to))
    {
        return;
    }
    const Color one = sprite->palette[from];
    const Color other = sprite->palette[to];
    const PixelHsv start = pixel_hsv(one);
    const PixelHsv end = pixel_hsv(other);
    float turn = end.hue - start.hue;
    turn = (turn > 180.0f) ? (turn - 360.0f) : ((turn < -180.0f) ? (turn + 360.0f) : turn);
    for (unsigned int at = from + 1u; at < to; at += 1u)
    {
        const float share = (float)(at - from) / (float)(to - from);
        const Color mixed = pixel_mixed(one, other, share);
        const PixelHsv between = {start.hue + (turn * share),
                                  start.saturation + ((end.saturation - start.saturation) * share),
                                  start.value + ((end.value - start.value) * share)};
        sprite->palette[at] = (hue != 0u) ? pixel_hsv_color(between, ALPHA_OF(mixed)) : mixed;
    }
}

// a bin of colors: the sums of its channels and its count
typedef struct
{
    unsigned long long sum[4];
    unsigned long long count;
} ColorBin;

// a box of the median cut: its bins in the list
typedef struct
{
    unsigned int from;
    unsigned int to;
    unsigned int channel;
    unsigned int span;
} ColorBox;

// the mean of `channel` in the bin
static unsigned int bin_part(const ColorBin *bin, unsigned int channel)
{
    return (unsigned int)(bin->sum[channel] / bin->count);
}

static ColorBox box_measured(const ColorBin *bins, unsigned int from, unsigned int to)
{
    ColorBox box = {.from = from, .to = to};
    for (unsigned int channel = 0u; channel < 4u; channel += 1u)
    {
        unsigned int least = 255u;
        unsigned int most = 0u;
        for (unsigned int at = from; at < to; at += 1u)
        {
            const unsigned int part = bin_part(&bins[at], channel);
            least = (part < least) ? part : least;
            most = (part > most) ? part : most;
        }
        const unsigned int span = (most > least) ? (most - least) : 0u;
        if (span > box.span)
        {
            box.span = span;
            box.channel = channel;
        }
    }
    return box;
}

// the bins of the box in the order of its widest channel, by a sort of Shell
static void box_sorted(ColorBin *bins, const ColorBox *box)
{
    const unsigned int count = box->to - box->from;
    ColorBin *const first = bins + box->from;
    for (unsigned int gap = count / 2u; gap > 0u; gap /= 2u)
    {
        for (unsigned int at = gap; at < count; at += 1u)
        {
            const ColorBin held = first[at];
            const unsigned int key = bin_part(&held, box->channel);
            unsigned int put = at;
            for (; (put >= gap) && (bin_part(&first[put - gap], box->channel) > key); put -= gap)
            {
                first[put] = first[put - gap];
            }
            first[put] = held;
        }
    }
}

// The `count` bins cut into `most` boxes at the most, and the mean of each box into `made`. The answer is their count
static unsigned int bins_cut(ColorBin *bins, unsigned int count, unsigned int most, Color *made)
{
    ColorBox boxes[PIXEL_COLORS];
    unsigned int held = 1u;
    boxes[0] = box_measured(bins, 0u, count);
    while (held < most)
    {
        unsigned int widest = 0u;
        for (unsigned int at = 1u; at < held; at += 1u)
        {
            widest = (boxes[at].span > boxes[widest].span) ? at : widest;
        }
        const ColorBox box = boxes[widest];
        if ((box.span == 0u) || ((box.to - box.from) < 2u))
        {
            break;
        }
        box_sorted(bins, &box);
        const unsigned int middle = box.from + ((box.to - box.from) / 2u);
        boxes[widest] = box_measured(bins, box.from, middle);
        boxes[held] = box_measured(bins, middle, box.to);
        held += 1u;
    }
    for (unsigned int at = 0u; at < held; at += 1u)
    {
        unsigned long long sum[4] = {0ULL, 0ULL, 0ULL, 0ULL};
        unsigned long long pixels = 0ULL;
        for (unsigned int bin = boxes[at].from; bin < boxes[at].to; bin += 1u)
        {
            for (unsigned int channel = 0u; channel < 4u; channel += 1u)
            {
                sum[channel] += bins[bin].sum[channel];
            }
            pixels += bins[bin].count;
        }
        // each mean is a byte
        made[at] = RGBA((unsigned int)(sum[0] / pixels), (unsigned int)(sum[1] / pixels),
                        (unsigned int)(sum[2] / pixels), (unsigned int)(sum[3] / pixels));
    }
    return held;
}

// the bin of a color: the high four bits of its alpha and of each channel
static unsigned int bin_of(Color color)
{
    return ((color >> 16u) & 0xf000u) | ((color >> 12u) & 0x0f00u) | ((color >> 8u) & 0x00f0u) |
           ((color >> 4u) & 0x000fu);
}

static void color_counted(ColorBin *bin, Color color)
{
    for (unsigned int channel = 0u; channel < 3u; channel += 1u)
    {
        bin->sum[channel] += (color >> (16u - (8u * channel))) & 0xffu;
    }
    bin->sum[3] += ALPHA_OF(color);
    bin->count += 1u;
}

int pixel_palette_found(PixelSprite *sprite, unsigned int most, unsigned int alpha)
{
    ColorBin *const bins = (ColorBin *)pixel_work(PALETTE_BINS * EMBED_SIZEOF(ColorBin));
    if (bins == EMBED_NULL)
    {
        return 0;
    }
    Color made[PIXEL_COLORS];
    unsigned int exact = 0u;
    const unsigned int room = (most > 1u) ? ((most < PIXEL_COLORS) ? most : PIXEL_COLORS) : 2u;
    int fits = 1;
    for (unsigned int frame = 0u; frame < sprite->frames; frame += 1u)
    {
        PixelImage *const flat = pixel_flat(sprite, frame);
        Color last = 0u;
        for (unsigned int y = 0u; (flat != EMBED_NULL) && (y < flat->height); y += 1u)
        {
            unsigned int run = 0u;
            for (unsigned int x = 0u; x < flat->width; x += run)
            {
                // an empty run has no color
                const embed_u32 *const words = pixel_image_words(flat, x, y, &run);
                for (unsigned int at = 0u; (words != EMBED_NULL) && (at < run); at += 1u)
                {
                    const Color color = (alpha != 0u) ? words[at] : (words[at] | 0xff000000u);
                    if (ALPHA_OF(words[at]) == 0u)
                    {
                        continue;
                    }
                    color_counted(&bins[bin_of(color)], color);
                    if (!fits || (color == last))
                    {
                        continue;
                    }
                    last = color;
                    unsigned int found = 0u;
                    while ((found < exact) && (made[found] != color))
                    {
                        found += 1u;
                    }
                    if (found == exact)
                    {
                        fits = exact < (room - 1u);
                        made[exact] = fits ? color : made[exact];
                        exact += fits ? 1u : 0u;
                    }
                }
            }
        }
        pixel_image_free(flat);
    }
    if (!fits)
    {
        unsigned int used = 0u;
        for (unsigned int bin = 0u; bin < PALETTE_BINS; bin += 1u)
        {
            if (bins[bin].count != 0ULL)
            {
                bins[used] = bins[bin];
                used += 1u;
            }
        }
        exact = bins_cut(bins, used, room - 1u, made);
    }
    pixel_cell_free(bins);
    if (exact == 0u)
    {
        // a palette of no colors leaves nothing to draw with
        return 1;
    }
    // the place 0 has no color
    sprite->palette[0] = 0u;
    for (unsigned int at = 0u; at < exact; at += 1u)
    {
        sprite->palette[at + 1u] = made[at];
    }
    sprite->colors = exact + 1u;
    return 1;
}

// the bytes of a color table of Photoshop: 256 colors of 3 bytes, then their count and the clear color
#define ACT_COLORS_BYTES 768ULL
#define ACT_BYTES 772ULL
#define PALETTE_WEB 216u

// The color of the line of `length` bytes at `text` into `color`: six hex digits, or three numbers below 256. A fourth
// number is the alpha where the type has one. 1, or 0 for a line with no color, as the first lines of a file are
static int palette_line_read(unsigned int type, const char *text, unsigned long long length, Color *color)
{
    unsigned int part[4] = {0u, 0u, 0u, 255u};
    const unsigned int most = (type == PIXEL_TYPE_HEX) ? 1u : ((type == PIXEL_TYPE_PAL) ? 4u : 3u);
    unsigned int count = 0u;
    unsigned long long at = 0ULL;
    unsigned long long from = 0ULL;
    unsigned long long bytes = 0ULL;
    while ((count < most) && EMBED_CALL(text_word, TextSizeLengthCfg, .text = text, .size = length, .at_pointer = &at,
                                        .word_text = &from, .length = &bytes))
    {
        double value = 0.0;
        // a line of a file below 2^31 bytes
        const StatementWord word = {text + from, (unsigned int)bytes};
        if (type == PIXEL_TYPE_HEX)
        {
            const int read = statement_color(word, 6u, &value) == REDDO2D_READ;
            *color = read ? (0xff000000u | (Color)value) : *color;
            return read;
        }
        if ((statement_number(word, &value) != REDDO2D_READ) || (value < 0.0) || (value > 255.0))
        {
            break;
        }
        part[count] = (unsigned int)value;
        count += 1u;
    }
    *color = (count >= 3u) ? RGBA(part[0], part[1], part[2], part[3]) : *color;
    return count >= 3u;
}

static int palette_text_read(PixelSprite *sprite, unsigned int type, const char *text, unsigned int length)
{
    unsigned int count = 0u;
    unsigned int at = 0u;
    while ((at < length) && (count < PIXEL_COLORS))
    {
        const StatementLine line = statement_line(text, length, at);
        count += palette_line_read(type, line.text, line.length, &sprite->palette[count]) ? 1u : 0u;
        at = line.next;
    }
    sprite->colors = (count != 0u) ? count : sprite->colors;
    return count != 0u;
}

void pixel_preset(PixelSprite *sprite, unsigned int preset)
{
    if (preset < bundled_palettes_count())
    {
        const BundledFile *const file = &bundled_palettes()[preset];
        // Explicit casts read the bytes as a text, and a palette of the program is a few hundred bytes
        (void)palette_text_read(sprite, PIXEL_TYPE_HEX, (const char *)file->text, (unsigned int)file->size);
        return;
    }
    const int web = preset == PIXEL_PRESET_WEB;
    sprite->colors = web ? PALETTE_WEB : PIXEL_COLORS;
    for (unsigned int at = 0u; at < sprite->colors; at += 1u)
    {
        sprite->palette[at] =
            web ? FORMATS_RGB((at / 36u) * 51u, ((at / 6u) % 6u) * 51u, (at % 6u) * 51u) : FORMATS_RGB(at, at, at);
    }
}

// the word with its first two bytes, the high one first in the file, as a number
static unsigned int act_number(embed_u64 word)
{
    return (unsigned int)(((word & 0xffULL) << 8u) | ((word >> 8u) & 0xffULL));
}

static int palette_act_read(PixelSprite *sprite, const unsigned char *bytes, unsigned long long length)
{
    if (length < ACT_COLORS_BYTES)
    {
        return 0;
    }
    const unsigned int counted = (length >= ACT_BYTES) ? act_number(pixel_load(bytes, ACT_COLORS_BYTES)) : PIXEL_COLORS;
    pixel_rgb_widened(sprite->palette, bytes, PIXEL_COLORS);
    sprite->colors = ((counted != 0u) && (counted <= PIXEL_COLORS)) ? counted : PIXEL_COLORS;
    return 1;
}

int pixel_palette_read(PixelSprite *sprite, const char *path)
{
    const unsigned int type = pixel_path_type(path);
    if (type >= PIXEL_TYPE_GPL)
    {
        unsigned long long length = 0ULL;
        unsigned char *const bytes = pixel_file_bytes(path, &length);
        // a file of the studio is below 2^31 bytes
        const int read =
            (bytes != EMBED_NULL) &&
            ((type == PIXEL_TYPE_ACT) ? palette_act_read(sprite, bytes, length)
                                      : palette_text_read(sprite, type, (const char *)bytes, (unsigned int)length));
        pixel_cell_free(bytes);
        return read;
    }
    PixelSprite *const other = pixel_file_read(path);
    if (other == EMBED_NULL)
    {
        return 0;
    }
    if (other->mode == PIXEL_RGB)
    {
        (void)pixel_palette_found(other, PIXEL_COLORS, 1u);
    }
    pixel_copy(sprite->palette, other->palette, PIXEL_COLORS * EMBED_SIZEOF(Color));
    sprite->colors = other->colors;
    pixel_sprite_free(other);
    return 1;
}

static int palette_strip_written(const PixelSprite *sprite, const char *path)
{
    PixelPlain *const strip = pixel_plain_work(sprite->colors, 1u);
    if (strip == EMBED_NULL)
    {
        return 0;
    }
    pixel_copy(strip->pixels, sprite->palette, sprite->colors * EMBED_SIZEOF(Color));
    const Raster raster = {.width = strip->width, .height = 1u, .pixels = strip->pixels};
    const int written = pixel_png_written(path, &raster);
    pixel_cell_free(strip);
    return written;
}

static void palette_act_put(Reddo2dShadow *out, const PixelSprite *sprite)
{
    for (unsigned int at = 0u; at < PIXEL_COLORS; at += 1u)
    {
        const Color color = (at < sprite->colors) ? sprite->palette[at] : 0u;
        pixel_number_put(out, RED_OF(color) | (GREEN_OF(color) << 8u) | (BLUE_OF(color) << 16u), 3u);
    }
    pixel_number_put(out, act_number(sprite->colors), 2u);
    // no color is the clear one
    pixel_number_put(out, 0xffffu, 2u);
}

static void palette_text_put(VerbaLinea *line, const PixelSprite *sprite, unsigned int type)
{
    if (type != PIXEL_TYPE_HEX)
    {
        const StatementWords *const head = pixel_words((type == PIXEL_TYPE_GPL) ? PIXEL_WORDS_GPL : PIXEL_WORDS_PAL);
        for (unsigned int at = 0u; at < head->count; at += 1u)
        {
            mmgr_line_put(line, head->words[at]);
            mmgr_line_ch(line, '\n');
        }
    }
    if (type == PIXEL_TYPE_PAL)
    {
        mmgr_line_decimal(line, sprite->colors, 1u);
        mmgr_line_ch(line, '\n');
    }
    for (unsigned int at = 0u; at < sprite->colors; at += 1u)
    {
        const Color color = sprite->palette[at];
        if (type == PIXEL_TYPE_HEX)
        {
            mmgr_line_hex(line, color & 0x00ffffffu, 6u);
        }
        else
        {
            mmgr_line_decimal(line, RED_OF(color), 1u);
            mmgr_line_ch(line, ' ');
            mmgr_line_decimal(line, GREEN_OF(color), 1u);
            mmgr_line_ch(line, ' ');
            mmgr_line_decimal(line, BLUE_OF(color), 1u);
        }
        mmgr_line_ch(line, '\n');
    }
}

int pixel_palette_written(const PixelSprite *sprite, const char *path)
{
    const unsigned int type = pixel_path_type(path);
    if (type == PIXEL_TYPE_PNG)
    {
        return palette_strip_written(sprite, path);
    }
    if (type < PIXEL_TYPE_GPL)
    {
        return 0;
    }
    Reddo2dShadow out;
    pixel_out_begun(&out);
    if (type == PIXEL_TYPE_ACT)
    {
        palette_act_put(&out, sprite);
    }
    else
    {
        palette_text_put(&out.line, sprite, type);
    }
    return pixel_out_filed(&out, path);
}

// The colors of `image` changed into places of the palette, with the error of each pixel given to those after it. The
// words of `to` are the clear one, and a pixel with no color stays so
static void image_diffused(const PixelSprite *indexed, const PixelImage *colors, PixelImage *to)
{
    const unsigned int width = colors->width;
    int *const errors = (int *)pixel_work(2ULL * (width + 2ULL) * 3ULL * EMBED_SIZEOF(int));
    if (errors == EMBED_NULL)
    {
        return;
    }
    for (unsigned int y = 0u; y < colors->height; y += 1u)
    {
        int *const here = errors + ((y & 1u) * (width + 2u) * 3u);
        int *const next = errors + (((y + 1u) & 1u) * (width + 2u) * 3u);
        for (unsigned int at = 0u; at < ((width + 2u) * 3u); at += 1u)
        {
            next[at] = 0;
        }
        for (unsigned int x = 0u; x < width; x += 1u)
        {
            // a side of an image fits an int
            const Color color = pixel_image_at(colors, (int)x, (int)y, 0u);
            if (ALPHA_OF(color) == 0u)
            {
                continue;
            }
            int part[3];
            for (unsigned int channel = 0u; channel < 3u; channel += 1u)
            {
                const int whole =
                    (int)((color >> (16u - (8u * channel))) & 0xffu) + (here[((x + 1u) * 3u) + channel] / 16);
                part[channel] = (whole < 0) ? 0 : ((whole > 255) ? 255 : whole);
            }
            const unsigned int found = pixel_palette_nearest(
                indexed, FORMATS_RGB((unsigned int)part[0], (unsigned int)part[1], (unsigned int)part[2]));
            pixel_image_put(to, (int)x, (int)y, found);
            for (unsigned int channel = 0u; channel < 3u; channel += 1u)
            {
                // the shares of Floyd and Steinberg, in sixteenths
                const int error = part[channel] - (int)((indexed->palette[found] >> (16u - (8u * channel))) & 0xffu);
                here[((x + 2u) * 3u) + channel] += error * 7;
                next[(x * 3u) + channel] += error * 3;
                next[((x + 1u) * 3u) + channel] += error * 5;
                next[((x + 2u) * 3u) + channel] += error;
            }
        }
    }
    pixel_cell_free(errors);
}

// a change of colors into the words of a sprite, with the last color and its word
typedef struct
{
    const PixelSprite *to;
    Color last;
    embed_u32 last_word;
} WordChange;

// a color as a word of the sprite. A run of one color looks for its place in the palette one time
static embed_u32 color_worded(WordChange *change, Color color)
{
    if (color != change->last)
    {
        change->last = color;
        change->last_word = pixel_color_word(change->to, color);
    }
    return change->last_word;
}

static void colors_changed(void *context, embed_u32 *words, unsigned int count)
{
    // Explicit cast reads the context as the change that the call gave
    WordChange *const change = (WordChange *)context;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        words[at] = color_worded(change, words[at]);
    }
}

// the color of the pixel x, y moved by the threshold of the matrix `dither`, by up to 32 of 255 to each side
static Color color_dithered(Color color, unsigned int dither, int x, int y)
{
    const int by = (int)arith_round_whole_f32((pixel_dither_at(dither, x, y) - 0.5f) * 64.0f);
    unsigned int part[3];
    for (unsigned int channel = 0u; channel < 3u; channel += 1u)
    {
        const int whole = (int)((color >> (16u - (8u * channel))) & 0xffu) + by;
        part[channel] = (whole < 0) ? 0u : ((whole > 255) ? 255u : (unsigned int)whole);
    }
    return RGBA(part[0], part[1], part[2], ALPHA_OF(color));
}

// `image`, whose words are of `from`, as an image of the words of `to`
static PixelImage *image_converted(const PixelSprite *from, const PixelSprite *to, const PixelImage *image,
                                   unsigned int dither)
{
    PixelImage *const made = pixel_image_copied(image);
    if (made == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    WordChange change = {to, 0u, pixel_color_word(to, 0u)};
    pixel_words_colored(from, made);
    const int places = (to->mode == PIXEL_INDEXED) && (dither != PIXEL_DITHER_NONE);
    if (!places)
    {
        pixel_image_mapped(made, colors_changed, &change);
        return pixel_image_whole(made);
    }
    // the word of a pixel comes from its place too, and thus the pixels go one by one
    PixelImage *const spread = pixel_image_made(image->width, image->height, to->clear);
    if ((spread != EMBED_NULL) && (dither == PIXEL_DITHER_DIFFUSION))
    {
        image_diffused(to, made, spread);
    }
    for (int y = 0; (spread != EMBED_NULL) && (dither != PIXEL_DITHER_DIFFUSION) && (y < (int)image->height); y += 1)
    {
        for (int x = 0; x < (int)image->width; x += 1)
        {
            const Color color = pixel_image_at(made, x, y, 0u);
            if (ALPHA_OF(color) != 0u)
            {
                pixel_image_put(spread, x, y, color_worded(&change, color_dithered(color, dither, x, y)));
            }
        }
    }
    const int whole = made->failed == 0u;
    pixel_image_free(made);
    if (!whole)
    {
        pixel_image_free(spread);
        return EMBED_NULL;
    }
    return pixel_image_whole(spread);
}

int pixel_mode_changed(PixelSprite *sprite, unsigned int mode, unsigned int dither, unsigned int most)
{
    if (sprite->mode == mode)
    {
        return 1;
    }
    PixelSprite *const from = pixel_sprite_copied(sprite);
    if (from == EMBED_NULL)
    {
        return 0;
    }
    if (mode == PIXEL_INDEXED)
    {
        if (most != 0u)
        {
            (void)pixel_palette_found(sprite, most, 0u);
        }
        sprite->clear = 0u;
    }
    sprite->mode = mode;
    const unsigned long long cels = (unsigned long long)sprite->layers * sprite->frames;
    int whole = 1;
    for (unsigned long long at = 0ULL; whole && (at < (cels + sprite->tilesets)); at += 1ULL)
    {
        const int tiles = at >= cels;
        const unsigned int place = tiles ? (unsigned int)(at - cels) : 0u;
        PixelImage *const now = tiles ? pixel_tileset(sprite, place).image : pixel_cel_at(sprite, at).image;
        const PixelImage *const old = tiles ? pixel_tileset(from, place).image : pixel_cel_at(from, at).image;
        const int map = !tiles && (pixel_layer(sprite, at % sprite->layers).type == PIXEL_LAYER_TILEMAP);
        if ((now == EMBED_NULL) || (now != old) || map)
        {
            continue;
        }
        PixelImage *const made = image_converted(from, sprite, old, dither);
        whole = made != EMBED_NULL;
        for (unsigned long long other = at; whole && !tiles && (other < cels); other += sprite->layers)
        {
            PixelCel cel = pixel_cel_at(sprite, other);
            if (cel.image == old)
            {
                pixel_image_free(cel.image);
                cel.image = pixel_image_held(made);
                pixel_cel_at_put(sprite, other, &cel);
            }
        }
        if (whole && tiles)
        {
            PixelTileset set = pixel_tileset(sprite, place);
            pixel_image_free(set.image);
            set.image = pixel_image_held(made);
            pixel_tileset_put(sprite, place, &set);
        }
        pixel_image_free(made);
    }
    pixel_sprite_free(from);
    return whole;
}

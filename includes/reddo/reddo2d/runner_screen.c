// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// runner_screen.c: the tint, the flash and the fade of the screen on the picture of a runner, under the texts.
//
// The gray of a tint takes the saturation of HSL off a pixel, and the hue and the lightness stay. Thus each channel
// goes toward the middle of the largest and the smallest channel. The parts of the tint then add to the channels. The
// flash goes over them by its alpha, and last the brightness multiplies them
//
// Each product fits 16 bits without a sign, as a share has 256 parts. Thus one vector takes eight pixels where the
// target has one, and a scalar takes the rest. Both ways give the same pixels
#include "memoria_operor/memoria_operor.h"
#include "runner_internal.h"
#include "statement.h"

#if EMBED_HAS_VECTOR_SIZE
#define SCREEN_VECTOR 1
#else
#define SCREEN_VECTOR 0
#endif

// the parts of a whole share
#define SCREEN_SHARE 256
// the pixels of one vector
#define SCREEN_PIXELS 8

// the gray of the dark that a weather lays over the room, and its alpha for each part of its power
#define SCREEN_DIM 80
#define SCREEN_DIM_POWER 6

Reddo2dLook runner_look_under(const Reddo2dScreen *screen)
{
    Reddo2dLook look = {{0, 0, 0}, 0, 0, {0, 0, 0}};
    const embed_i64 full = REDDO2D_FIXED(REDDO2D_SCREEN_FULL);
    const int weathered = screen->weather != REDDO2D_WEATHER_NONE;
    // a power is 9 at most, and thus the alpha is 54
    const embed_i32 alpha = weathered ? ((screen->weather_power * SCREEN_DIM_POWER) >> REDDO2D_FIXED_SHIFT) : 0;
    const embed_i32 dark = (alpha * SCREEN_SHARE) / REDDO2D_SCREEN_FULL;
    // a share is from 0 to SCREEN_SHARE
    look.keep = (embed_i32)(((full - screen->tone[3]) * SCREEN_SHARE) / full);
    look.scale = SCREEN_SHARE - dark;
    for (unsigned int part = 0u; part < 3u; part += 1u)
    {
        look.add[part] = statement_fixed_whole(screen->tone[part]);
        look.put[part] = SCREEN_DIM * dark;
    }
    return look;
}

Reddo2dLook runner_look_over(const Reddo2dScreen *screen)
{
    Reddo2dLook look = {{0, 0, 0}, SCREEN_SHARE, 0, {0, 0, 0}};
    const embed_i64 full = REDDO2D_FIXED(REDDO2D_SCREEN_FULL);
    // the product of two parts of 255 in 16.16, as one of the parts of a share
    const embed_i64 share = full * REDDO2D_SCREEN_FULL * SCREEN_SHARE;
    look.scale = (embed_i32)(((full - screen->flash) * screen->brightness) / share);
    for (unsigned int part = 0u; part < 3u; part += 1u)
    {
        const embed_i64 color = (screen->flash_color >> (16u - (8u * part))) & 0xffu;
        // a channel is 255 at most, in the parts of a share
        look.put[part] = (embed_i32)((color * screen->flash * screen->brightness) / share);
    }
    return look;
}

Reddo2dLook runner_look(const Reddo2dScreen *screen)
{
    Reddo2dLook look = runner_look_under(screen);
    const Reddo2dLook over = runner_look_over(screen);
    for (unsigned int part = 0u; part < 3u; part += 1u)
    {
        // the product of a channel in 256 parts and a share is below 2 to the power of 24
        look.put[part] = ((look.put[part] * over.scale) / SCREEN_SHARE) + over.put[part];
    }
    look.scale = (look.scale * over.scale) / SCREEN_SHARE;
    return look;
}

int runner_look_plain(const Reddo2dLook *look)
{
    return (look->add[0] == 0) && (look->add[1] == 0) && (look->add[2] == 0) && (look->keep == SCREEN_SHARE) &&
           (look->scale == SCREEN_SHARE);
}

// the channel `channel` of a pixel with the lightness `middle`, with the part `part` of `look`
EMBED_INLINE embed_i32 screen_channel(const Reddo2dLook *look, embed_i32 channel, embed_i32 middle, unsigned int part)
{
    const embed_i32 gray = ((channel * look->keep) + (middle * (SCREEN_SHARE - look->keep)) + 128) >> 8;
    const embed_i32 sum = gray + look->add[part];
    const embed_i32 kept = (sum < 0) ? 0 : ((sum > 255) ? 255 : sum);
    return ((kept * look->scale) + look->put[part] + 128) >> 8;
}

// the pixel `pixel` under `look`
static Color screen_pixel(const Reddo2dLook *look, Color pixel)
{
    // each channel is below 256
    const embed_i32 red = (embed_i32)((pixel >> 16u) & 0xffu);
    const embed_i32 green = (embed_i32)((pixel >> 8u) & 0xffu);
    const embed_i32 blue = (embed_i32)(pixel & 0xffu);
    const embed_i32 high = (red > green) ? red : green;
    const embed_i32 low = (red < green) ? red : green;
    const embed_i32 middle = (((high > blue) ? high : blue) + ((low < blue) ? low : blue) + 1) >> 1;
    // each channel of the result is from 0 to 255
    return (pixel & 0xff000000u) | ((Color)screen_channel(look, red, middle, 0u) << 16u) |
           ((Color)screen_channel(look, green, middle, 1u) << 8u) | (Color)screen_channel(look, blue, middle, 2u);
}

#if SCREEN_VECTOR
// Eight pixels, and the sixteen channels of 16 bits of one half of their channels. The blue and the red go together,
// and the green and the alpha
typedef embed_u32 ScreenPixels EMBED_VECTOR(32);
typedef embed_u16 ScreenChannels EMBED_VECTOR(32);
typedef embed_i16 ScreenSigned EMBED_VECTOR(32);

// The parts of a look for one half of the channels. The lanes of the alpha leave it as it is
typedef struct
{
    ScreenChannels keep;
    ScreenChannels leave;
    ScreenSigned add;
    ScreenChannels scale;
    ScreenChannels put;
} ScreenHalf;

// the half of `look` whose low lanes are the part `low` and whose high lanes are the part `high`, 3 for the alpha
static ScreenHalf screen_half(const Reddo2dLook *look, unsigned int low, unsigned int high)
{
    ScreenHalf half;
    const unsigned int parts[2] = {low, high};
    for (unsigned int lane = 0u; lane < 16u; lane += 1u)
    {
        const unsigned int part = parts[lane & 1u];
        const int alpha = part == 3u;
        // each part of a look fits 16 bits (Reddo2dLook)
        half.keep[lane] = (embed_u16)(alpha ? SCREEN_SHARE : look->keep);
        half.leave[lane] = (embed_u16)(alpha ? 0 : (SCREEN_SHARE - look->keep));
        half.add[lane] = (embed_i16)(alpha ? 0 : look->add[part]);
        half.scale[lane] = (embed_u16)(alpha ? SCREEN_SHARE : look->scale);
        half.put[lane] = (embed_u16)(alpha ? 0 : look->put[part]);
    }
    return half;
}

// the larger of each two lanes, each below 32768
EMBED_INLINE ScreenSigned screen_larger(ScreenSigned one, ScreenSigned other)
{
    const ScreenSigned mask = one > other;
    return (one & mask) | (other & ~mask);
}

// the smaller of each two lanes, each below 32768
EMBED_INLINE ScreenSigned screen_smaller(ScreenSigned one, ScreenSigned other)
{
    const ScreenSigned mask = one > other;
    return (other & mask) | (one & ~mask);
}

// the channels `channels` of eight pixels with the lightness `middle`, under the half `half` of a look
EMBED_INLINE ScreenChannels screen_channels(const ScreenHalf *half, ScreenChannels channels, ScreenChannels middle)
{
    const ScreenChannels gray = ((channels * half->keep) + (middle * half->leave) + 128u) >> 8u;
    // a channel and a part of a tint hold in 16 bits with a sign, and so does their sum
    const ScreenSigned sum = (ScreenSigned)gray + half->add;
    const ScreenSigned none = {0};
    const ScreenSigned kept = screen_smaller(screen_larger(sum, none), none + 255);
    return (((ScreenChannels)kept * half->scale) + half->put + 128u) >> 8u;
}

// the eight pixels at `pixels` under the halves `outer`, of the blue and the red, and `inner`, of the green
static void screen_eight(const ScreenHalf *outer, const ScreenHalf *inner, Color *pixels)
{
    ScreenPixels from;
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &from, .src = pixels, .bytes = EMBED_SIZEOF(from));
    const ScreenPixels ends = from & 0x00ff00ffu;
    const ScreenPixels mids = (from >> 8u) & 0x00ff00ffu;
    // the low lane of each pixel has the blue, the red or the green
    const ScreenSigned blue = (ScreenSigned)(ends & 0xffffu);
    const ScreenSigned red = (ScreenSigned)(ends >> 16u);
    const ScreenSigned green = (ScreenSigned)(mids & 0xffffu);
    const ScreenSigned high = screen_larger(screen_larger(red, green), blue);
    const ScreenSigned low = screen_smaller(screen_smaller(red, green), blue);
    const ScreenPixels one = ((ScreenPixels)(high + low) + 1u) >> 1u;
    const ScreenChannels middle = (ScreenChannels)(one | (one << 16u));
    const ScreenPixels made = (ScreenPixels)screen_channels(outer, (ScreenChannels)ends, middle) |
                              ((ScreenPixels)screen_channels(inner, (ScreenChannels)mids, middle) << 8u);
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = pixels, .src = &made, .bytes = EMBED_SIZEOF(made));
}
#endif

void runner_look_put(Raster *raster, CompositorRect box, const Reddo2dLook *look)
{
#if SCREEN_VECTOR
    const ScreenHalf outer = screen_half(look, 2u, 0u);
    const ScreenHalf inner = screen_half(look, 1u, 3u);
#endif
    for (embed_i32 row = 0; row < box.height; row += 1)
    {
        // the box lies inside the raster, and thus each place is at 0 or above
        Color *const pixels = &raster->pixels[((embed_u64)(box.y + row) * raster->width) + (embed_u64)box.x];
        embed_i32 at = 0;
#if SCREEN_VECTOR
        for (; (at + SCREEN_PIXELS) <= box.width; at += SCREEN_PIXELS)
        {
            screen_eight(&outer, &inner, &pixels[at]);
        }
#endif
        for (; at < box.width; at += 1)
        {
            pixels[at] = screen_pixel(look, pixels[at]);
        }
    }
}

// the look `look` on the box `box` of `raster`, where it changes a pixel
static void screen_look_laid(Raster *raster, CompositorRect box, const Reddo2dLook *look)
{
    if (!runner_look_plain(look))
    {
        runner_look_put(raster, box, look);
    }
}

void runner_screen_put(Reddo2dRunner *runner, CompositorRect box)
{
    const Reddo2dWorld *const world = &runner->world;
    if ((world->pictures == 0u) && (world->screen.weather == REDDO2D_WEATHER_NONE))
    {
        // with nothing between the two looks, each pixel goes once
        screen_look_laid(&runner->picture, box, &runner->look);
        return;
    }
    const Reddo2dLook under = runner_look_under(&world->screen);
    const Reddo2dLook over = runner_look_over(&world->screen);
    screen_look_laid(&runner->picture, box, &under);
    runner_weather_put(runner, box);
    runner_pictures_put(runner, box);
    screen_look_laid(&runner->picture, box, &over);
}

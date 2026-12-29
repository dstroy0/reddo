// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// video_scenes.h: the scenes that the checks of the writers of videos draw. They move, turn, fade and change at once
#ifndef VIDEO_SCENES_H
#define VIDEO_SCENES_H
#include "base/arith/arith.h"
#include "graphics/raster/raster.h"

#define SCENE_WIDTH 278u
#define SCENE_HEIGHT 155u
#define SCENE_PIXELS (SCENE_WIDTH * SCENE_HEIGHT)
#define SCENE_FRAMES 36u
#define SCENE_KEYS 15u

// `value` from 0 to 1 as a byte
EMBED_INLINE unsigned int unit_byte(double value)
{
    const double kept = arith_min(arith_max(value, 0.0), 1.0);
    // the value is 0 to 255
    return (unsigned int)((kept * 255.0) + 0.5);
}

// a smooth picture with no end, at `x`, `y` in pixels
EMBED_INLINE Color picture_at(double x, double y)
{
    const double red = 0.5 + (0.3 * arith_sin(x * 0.21)) + (0.2 * arith_sin(y * 0.17));
    const double green = 0.5 + (0.3 * arith_sin((x + y) * 0.13)) + (0.15 * arith_sin((x - (2.0 * y)) * 0.29));
    const double blue = 0.5 + (0.4 * arith_sin((x * 0.07) + 1.0) * arith_sin(y * 0.11));
    return RGBA(unit_byte(red), unit_byte(green), unit_byte(blue), 255u);
}

// a picture that goes across the frame by 3.25 and 1.5 pixels in a frame
EMBED_INLINE void pan_drawn(Color *pixels, unsigned int width, unsigned int height, unsigned int frame)
{
    for (unsigned int at = 0u; at < (width * height); at += 1u)
    {
        pixels[at] = picture_at((double)(at % width) + (3.25 * frame), (double)(at / width) - (1.5 * frame));
    }
}

// a disc with a pattern that turns and goes out over the right edge, on a clear ground
EMBED_INLINE void disc_drawn(Color *pixels, unsigned int width, unsigned int height, unsigned int frame)
{
    const double middle_x = 60.0 + (7.3 * frame);
    const double middle_y = 70.0 + (20.0 * arith_sin(0.3 * frame));
    const double angle = 0.09 * frame;
    const double sine = arith_sin(angle);
    const double cosine = arith_sin(angle + 1.5707963267948966);
    for (unsigned int at = 0u; at < (width * height); at += 1u)
    {
        const double x = (double)(at % width) - middle_x;
        const double y = (double)(at / width) - middle_y;
        const double edge = 40.0 - arith_hypot(x, y);
        const Color color = picture_at((x * cosine) + (y * sine), (y * cosine) - (x * sine));
        pixels[at] = (edge <= 0.0) ? 0u : ((color & 0xffffffu) | (unit_byte(edge) << 24u));
    }
}

// a picture that fades to black, whose left half stays
EMBED_INLINE void fade_drawn(Color *pixels, unsigned int width, unsigned int height, unsigned int frame)
{
    const double level = 1.0 - ((double)frame / (double)SCENE_FRAMES);
    for (unsigned int at = 0u; at < (width * height); at += 1u)
    {
        const unsigned int x = at % width;
        const Color color = picture_at((double)x, (double)(at / width));
        const double by = (x < (width / 2u)) ? 1.0 : level;
        pixels[at] = RGBA(unit_byte(by * RED_OF(color) / 255.0), unit_byte(by * GREEN_OF(color) / 255.0),
                          unit_byte(by * BLUE_OF(color) / 255.0), 255u);
    }
}

// squares of colors that a frame draws anew, with the ones of the frame before in one half
EMBED_INLINE void noise_drawn(Color *pixels, unsigned int width, unsigned int height, unsigned int frame)
{
    for (unsigned int at = 0u; at < (width * height); at += 1u)
    {
        const unsigned int square = (((at / width) / 5u) * 97u) + ((at % width) / 7u);
        const unsigned int turn = ((at % width) < (width / 2u)) ? (frame / 2u) : frame;
        unsigned int value = (square + (turn * 7919u) + 1u) * 2654435761u;
        value ^= value >> 15u;
        pixels[at] = 0xff000000u | ((value * 2246822519u) >> 8u);
    }
}

// a picture that does not change
EMBED_INLINE void still_drawn(Color *pixels, unsigned int width, unsigned int height, unsigned int frame)
{
    (void)frame;
    pan_drawn(pixels, width, height, 0u);
}

#endif

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// studio_draws.h: what the checks of the pixel studio share. They have one session, a new sprite for each part, a
// stroke by its two ends, and the picture as rows of letters
#ifndef REDDO_TEST_STUDIO_DRAWS_H
#define REDDO_TEST_STUDIO_DRAWS_H
#include "../../../../../../includes/reddo/pixel/studio.h"
#include "../../../check/check.h"

#define RED 0xffff0000u
#define GREEN 0xff00ff00u
#define BLUE 0xff0000ffu
#define BLACK 0xff000000u
#define WHITE 0xffffffffu
#define BUTTON_FORE 0u
#define BUTTON_BACK 2u
#define DRAWS_ROWS 8192u

static Studio s_studio;
static char s_rows[DRAWS_ROWS];
// the options of each tool as the session begins
static StudioOptions s_options[STUDIO_TOOLS];

static inline void draws_begun(void)
{
    (void)pool_made(POOL_BYTES);
    studio_begun(&s_studio);
    pixel_copy(s_options, s_studio.option, EMBED_SIZEOF(s_options));
}

// A new sprite of `width` by `height` in the mode `mode`, open as the only one, with the tool `tool` in red over blue.
// Each tool has its first options again
static inline PixelSprite *sprite_begun(unsigned int width, unsigned int height, unsigned int mode, unsigned int tool)
{
    while (s_studio.docs != 0u)
    {
        studio_closed(&s_studio, 0u);
    }
    for (unsigned int at = 0u; at < STUDIO_TOOLS; at += 1u)
    {
        pixel_brush_free(&s_studio.option[at].brush);
    }
    pixel_copy(s_studio.option, s_options, EMBED_SIZEOF(s_options));
    PixelSprite *const sprite = pixel_sprite_plain(width, height, mode, 1u);
    pixel_preset(sprite, PIXEL_PRESET_DB32);
    (void)studio_opened(&s_studio, sprite, "", "check");
    s_studio.tool = tool;
    s_studio.fore = RED;
    s_studio.back = BLUE;
    s_studio.failed = 0u;
    return sprite;
}

static inline void begun(unsigned int width, unsigned int height, unsigned int tool)
{
    (void)sprite_begun(width, height, PIXEL_RGB, tool);
}

static inline void dragged(unsigned int button, int from_x, int from_y, int to_x, int to_y, unsigned int mods)
{
    studio_pressed(&s_studio, button, from_x, from_y, mods);
    studio_moved(&s_studio, to_x, to_y, mods);
    studio_released(&s_studio, to_x, to_y, mods);
}

// the pointer goes to x, y, and its button goes down and up there, as the window gives a click of a long stroke
static inline void clicked(int x, int y)
{
    studio_moved(&s_studio, x, y, 0u);
    studio_pressed(&s_studio, BUTTON_FORE, x, y, 0u);
    studio_released(&s_studio, x, y, 0u);
}

static inline Color flat_at(unsigned int frame, int x, int y)
{
    PixelImage *const flat = pixel_flat(studio_sprite(&s_studio), frame);
    const Color color = pixel_image_at(flat, x, y, 0u);
    pixel_image_free(flat);
    return color;
}

static inline char letter_of(Color color)
{
    switch (color)
    {
    case 0u:
        return '.';
    case RED:
        return 'r';
    case GREEN:
        return 'g';
    case BLACK:
        return 'k';
    case WHITE:
        return 'w';
    case BLUE:
        return 'b';
    default:
        return '?';
    }
}

// the frame `frame` as rows: `.` for clear, the first letter of red, green, blue and white, `k` for black, and `?` for
// another color
static inline const char *frame_rows(unsigned int frame)
{
    PixelImage *const flat = pixel_flat(studio_sprite(&s_studio), frame);
    unsigned int at = 0u;
    for (unsigned int y = 0u; y < flat->height; y += 1u)
    {
        for (unsigned int x = 0u; x < flat->width; x += 1u)
        {
            s_rows[at] = letter_of(pixel_image_at(flat, (int)x, (int)y, 0u));
            at += 1u;
        }
        s_rows[at] = '\n';
        at += 1u;
    }
    pixel_image_free(flat);
    s_rows[at] = '\0';
    return s_rows;
}

static inline void frame_checked(unsigned int frame, const char *required, const char *what)
{
    const char *const text = frame_rows(frame);
    check_text(text, pixel_length(text), required, what);
}

static inline void rows_checked(const char *required, const char *what)
{
    frame_checked(studio_doc(&s_studio)->frame, required, what);
}

// the selection as rows: `#` for a selected pixel
static inline void mask_checked(const char *required, const char *what)
{
    const PixelSprite *const sprite = studio_sprite(&s_studio);
    unsigned int at = 0u;
    for (unsigned int y = 0u; y < sprite->height; y += 1u)
    {
        for (unsigned int x = 0u; x < sprite->width; x += 1u)
        {
            s_rows[at] = ((sprite->mask != EMBED_NULL) && pixel_masked(sprite, (int)x, (int)y)) ? '#' : '.';
            at += 1u;
        }
        s_rows[at] = '\n';
        at += 1u;
    }
    check_text(s_rows, at, required, what);
}

// whether the last call was a refusal with the reason `say`. The next part begins with no refusal
static inline void refusal_checked(unsigned int say, const char *what)
{
    check_that((s_studio.failed != 0u) && (s_studio.said == say), what);
    s_studio.failed = 0u;
}

#endif

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_canvas_test.c: the check of the changes of the whole canvas. Each pixel after a flip, a turn, a cut or a scale
// must be the one that the check finds for its place. A merge and a flatten must show the frames of before
#include "../../../../../../includes/reddo/pixel/pixel.h"
#include "../../../check/check.h"

// the canvas of the check. Its sides are not equal, and thus a turn that keeps them shows
#define CHECK_WIDTH 7
#define CHECK_HEIGHT 5

// a sprite of two frames with two layers. The second frame of the lower layer is a link to its first
static PixelSprite *sprite_made(void)
{
    PixelSprite *const sprite = pixel_sprite_plain(CHECK_WIDTH, CHECK_HEIGHT, PIXEL_RGB, 2u);
    int whole = (sprite != EMBED_NULL) && pixel_layers_opened(sprite, 1u, 1u);
    PixelImage *const ground = pixel_image_made(CHECK_WIDTH, CHECK_HEIGHT, 0u);
    PixelImage *const front = pixel_image_made(3u, 2u, 0xff00aa55u);
    whole = whole && (ground != EMBED_NULL) && (front != EMBED_NULL);
    check_that(whole, "a sprite with two layers for the check of the canvas");
    if (!whole)
    {
        return EMBED_NULL;
    }
    for (unsigned int at = 0u; at < (CHECK_WIDTH * CHECK_HEIGHT); at += 1u)
    {
        ground->pixels[at] = ((at % 6u) == 5u) ? 0u : (0xff000000u | (at * 0x00050301u));
    }
    front->pixels[1] = 0x80ff0000u;
    ground->refs += 1u;
    pixel_cel_put(sprite, 0u, 0u, ground, 0, 0);
    pixel_cel_put(sprite, 0u, 1u, ground, 0, 0);
    pixel_cel_put(sprite, 1u, 1u, front, 3, 1);
    return sprite;
}

// the pixel of `image` at the place, clear past its sides
static Color pixel_of(const PixelImage *image, int x, int y)
{
    const int inside = (x >= 0) && (y >= 0) && (x < (int)image->width) && (y < (int)image->height);
    return inside ? image->pixels[((unsigned int)y * image->width) + (unsigned int)x] : 0u;
}

// the pixel that the change `shape` must put at the place, from the picture before it
static Color required_at(const PixelImage *before, const PixelReshape *shape, int x, int y)
{
    switch (shape->kind)
    {
    case PIXEL_RESHAPE_PART:
        return pixel_of(before, x + shape->part.x, y + shape->part.y);
    case PIXEL_RESHAPE_FLIP_X:
        return pixel_of(before, CHECK_WIDTH - 1 - x, y);
    case PIXEL_RESHAPE_FLIP_Y:
        return pixel_of(before, x, CHECK_HEIGHT - 1 - y);
    case PIXEL_RESHAPE_RIGHT:
        return pixel_of(before, y, CHECK_HEIGHT - 1 - x);
    case PIXEL_RESHAPE_HALF:
        return pixel_of(before, CHECK_WIDTH - 1 - x, CHECK_HEIGHT - 1 - y);
    case PIXEL_RESHAPE_LEFT:
        return pixel_of(before, CHECK_WIDTH - 1 - y, x);
    default:
        // the scale of the check is 3 on each side
        return pixel_of(before, x / 3, y / 3);
    }
}

static void reshape_checked(const PixelReshape *shape, unsigned int width, unsigned int height, const char *what)
{
    PixelSprite *const sprite = sprite_made();
    PixelImage *before[2] = {pixel_flat(sprite, 0u), pixel_flat(sprite, 1u)};
    int same = pixel_reshaped(sprite, shape) && (sprite->width == width) && (sprite->height == height);
    for (unsigned int frame = 0u; frame < 2u; frame += 1u)
    {
        PixelImage *const after = pixel_flat(sprite, frame);
        same = same && (after != EMBED_NULL) && (after->width == width) && (after->height == height);
        for (unsigned int at = 0u; same && (at < (width * height)); at += 1u)
        {
            same = after->pixels[at] == required_at(before[frame], shape, (int)(at % width), (int)(at / width));
        }
        pixel_image_free(after);
        pixel_image_free(before[frame]);
    }
    check_that(same, what);
    pixel_sprite_free(sprite);
}

static void reshapes_checked(void)
{
    reshape_checked(&(PixelReshape){.kind = PIXEL_RESHAPE_FLIP_X}, 7u, 5u, "the canvas flips from side to side");
    reshape_checked(&(PixelReshape){.kind = PIXEL_RESHAPE_FLIP_Y}, 7u, 5u, "the canvas flips from top to bottom");
    reshape_checked(&(PixelReshape){.kind = PIXEL_RESHAPE_RIGHT}, 5u, 7u, "the canvas turns by 90 degrees clockwise");
    reshape_checked(&(PixelReshape){.kind = PIXEL_RESHAPE_HALF}, 7u, 5u, "the canvas turns by 180 degrees");
    reshape_checked(&(PixelReshape){.kind = PIXEL_RESHAPE_LEFT}, 5u, 7u,
                    "the canvas turns by 90 degrees counterclockwise");
    reshape_checked(&(PixelReshape){.kind = PIXEL_RESHAPE_PART, .part = {2, 1, 4, 3}}, 4u, 3u, "a part of the canvas");
    reshape_checked(&(PixelReshape){.kind = PIXEL_RESHAPE_PART, .part = {-2, -3, 12, 9}}, 12u, 9u, "a larger canvas");
    reshape_checked(&(PixelReshape){.kind = PIXEL_RESHAPE_SCALE, .part = {0, 0, 21, 15}, .method = PIXEL_NEAREST}, 21u,
                    15u, "the canvas at three times its size");
}

static void refusal_checked(void)
{
    PixelSprite *const sprite = sprite_made();
    check_that(!pixel_reshaped(sprite, &(PixelReshape){.kind = PIXEL_RESHAPE_PART, .part = {0, 0, 0, 5}}) &&
                   (sprite->width == CHECK_WIDTH) && (sprite->height == CHECK_HEIGHT),
               "a canvas with no width is refused, and the sprite stays");
    pixel_sprite_free(sprite);
}

// the frames after the merge or the flatten show what they showed before
static void joined_checked(int flatten, const char *what)
{
    PixelSprite *const sprite = sprite_made();
    PixelImage *before[2] = {pixel_flat(sprite, 0u), pixel_flat(sprite, 1u)};
    int same = (flatten ? pixel_flattened(sprite, "all") : pixel_layer_merged(sprite, 1u)) && (sprite->layers == 1u);
    for (unsigned int frame = 0u; frame < 2u; frame += 1u)
    {
        PixelImage *const after = pixel_flat(sprite, frame);
        same = same && pixel_image_equal(before[frame], after);
        pixel_image_free(after);
        pixel_image_free(before[frame]);
    }
    check_that(same, what);
    pixel_sprite_free(sprite);
}

unsigned long long program_pool_bytes(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    return POOL_BYTES;
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    reshapes_checked();
    refusal_checked();
    joined_checked(0, "a layer merged down shows the same frames");
    joined_checked(1, "a sprite made flat shows the same frames");
    return check_ended();
}

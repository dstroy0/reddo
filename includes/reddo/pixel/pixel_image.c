// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_image.c: the images of the pixel studio, their cells and their counts of references
#include "pixel.h"

#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"

// a table with no record takes a cell too, so that EMBED_NULL always says that the pool is full
static unsigned long long cell_bytes(unsigned long long bytes)
{
    return (bytes + 15ULL) & ~7ULL;
}

static void *cell_cleared(void *cell, unsigned long long bytes)
{
    if (cell != EMBED_NULL)
    {
        EMBED_CALL(memor.set, MemoriaCfg, .dst = cell, .val = 0u, .bytes = bytes);
    }
    return cell;
}

// A cell of the temporary tier. The largest region of that tier has a fixed size, and the canvas of a large sprite can
// pass it. Such work takes a persistent cell, which goes back the same way
static void *work_taken(unsigned long long bytes)
{
    void *const cell = g_platform_guard->temporary_buf_alloc(bytes, PIXEL_OWNER);
    return (cell != EMBED_NULL) ? cell : g_platform_guard->persistent_buf_alloc(bytes, PIXEL_OWNER);
}

void *pixel_cell(unsigned long long bytes)
{
    const unsigned long long whole = cell_bytes(bytes);
    return cell_cleared(g_platform_guard->persistent_buf_alloc(whole, PIXEL_OWNER), whole);
}

void *pixel_work(unsigned long long bytes)
{
    const unsigned long long whole = cell_bytes(bytes);
    return cell_cleared(work_taken(whole), whole);
}

void pixel_cell_free(void *cell)
{
    if (cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(cell, PIXEL_OWNER);
    }
}

void pixel_copy(void *to, const void *from, unsigned long long bytes)
{
    if (bytes != 0ULL)
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = to, .src = from, .bytes = bytes);
    }
}

void pixel_name_put(char *to, unsigned int room, const char *from)
{
    (void)EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = to, .src = from, .cap = room);
}

// an image in a cell of the persistent tier, or of the temporary tier where `work` is 1
static PixelImage *image_taken(unsigned int width, unsigned int height, embed_u32 word, int work)
{
    if ((width == 0u) || (height == 0u) || (width > PIXEL_SIDE) || (height > (PIXEL_SIDE * 64u)))
    {
        return EMBED_NULL;
    }
    const embed_word count = (embed_word)width * height;
    const embed_word bytes = EMBED_SIZEOF(PixelImage) + (count * EMBED_SIZEOF(embed_u32));
    PixelImage *const image =
        (PixelImage *)(work ? work_taken(bytes) : g_platform_guard->persistent_buf_alloc(bytes, PIXEL_OWNER));
    if (image == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    image->refs = 1u;
    image->width = width;
    image->height = height;
    image->spare = 0u;
    for (embed_word at = 0u; at < count; at += 1u)
    {
        image->pixels[at] = word;
    }
    return image;
}

PixelImage *pixel_image_made(unsigned int width, unsigned int height, embed_u32 word)
{
    return image_taken(width, height, word, 0);
}

PixelImage *pixel_image_work(unsigned int width, unsigned int height, embed_u32 word)
{
    return image_taken(width, height, word, 1);
}

PixelImage *pixel_image_held(PixelImage *image)
{
    if (image != EMBED_NULL)
    {
        image->refs += 1u;
    }
    return image;
}

void pixel_image_free(PixelImage *image)
{
    if (image == EMBED_NULL)
    {
        return;
    }
    image->refs -= 1u;
    if (image->refs == 0u)
    {
        g_platform_guard->buf_release(image, PIXEL_OWNER);
    }
}

static PixelImage *image_filled(PixelImage *made, const PixelImage *image)
{
    if (made != EMBED_NULL)
    {
        pixel_copy(made->pixels, image->pixels, (embed_word)image->width * image->height * EMBED_SIZEOF(embed_u32));
    }
    return made;
}

PixelImage *pixel_image_copied(const PixelImage *image)
{
    return image_filled(pixel_image_made(image->width, image->height, 0u), image);
}

PixelImage *pixel_image_work_copied(const PixelImage *image)
{
    return image_filled(pixel_image_work(image->width, image->height, 0u), image);
}

embed_u32 pixel_image_at(const PixelImage *image, int x, int y, embed_u32 outside)
{
    // a side of an image fits an int
    const int inside = (x >= 0) && (y >= 0) && (x < (int)image->width) && (y < (int)image->height);
    return inside ? image->pixels[((embed_word)y * image->width) + (embed_word)x] : outside;
}

int pixel_image_equal(const PixelImage *one, const PixelImage *other)
{
    if (one == other)
    {
        return 1;
    }
    if ((one == EMBED_NULL) || (other == EMBED_NULL) || (one->width != other->width) || (one->height != other->height))
    {
        return 0;
    }
    return EMBED_CALL(memor.cmp, MemoriaCfg, .src = one->pixels, .other = other->pixels,
                      .bytes = (embed_word)one->width * one->height * EMBED_SIZEOF(embed_u32)) == 0;
}

Rect pixel_image_bounds(const PixelImage *image, embed_u32 clear)
{
    const int width = (int)image->width;
    const int height = (int)image->height;
    int left = width;
    int top = height;
    int right = -1;
    int bottom = -1;
    for (int y = 0; y < height; y += 1)
    {
        const embed_u32 *const row = image->pixels + ((embed_word)y * image->width);
        int first = 0;
        while ((first < width) && (row[first] == clear))
        {
            first += 1;
        }
        if (first == width)
        {
            continue;
        }
        int last = width - 1;
        while (row[last] == clear)
        {
            last -= 1;
        }
        left = (first < left) ? first : left;
        right = (last > right) ? last : right;
        top = (y < top) ? y : top;
        bottom = y;
    }
    return (right < 0) ? (Rect){0, 0, 0, 0} : (Rect){left, top, right - left + 1, bottom - top + 1};
}

static PixelImage *part_taken(const PixelImage *image, Rect part, embed_u32 outside, int work)
{
    if ((part.width <= 0) || (part.height <= 0))
    {
        return EMBED_NULL;
    }
    PixelImage *const made = image_taken((unsigned int)part.width, (unsigned int)part.height, outside, work);
    if (made == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    const Rect met = pixel_rect_met(part, (Rect){0, 0, (int)image->width, (int)image->height});
    for (int y = 0; y < met.height; y += 1)
    {
        // the overlap is inside both images, and thus no place is below 0
        pixel_copy(made->pixels + ((embed_word)(met.y - part.y + y) * made->width) + (embed_word)(met.x - part.x),
                   image->pixels + ((embed_word)(met.y + y) * image->width) + (embed_word)met.x,
                   (embed_word)met.width * EMBED_SIZEOF(embed_u32));
    }
    return made;
}

PixelImage *pixel_image_part(const PixelImage *image, Rect part, embed_u32 outside)
{
    return part_taken(image, part, outside, 0);
}

PixelImage *pixel_image_work_part(const PixelImage *image, Rect part, embed_u32 outside)
{
    return part_taken(image, part, outside, 1);
}

PixelImage *pixel_image_flipped(const PixelImage *image, int across, int down)
{
    PixelImage *const made = pixel_image_made(image->width, image->height, 0u);
    if (made == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    for (unsigned int y = 0u; y < image->height; y += 1u)
    {
        const embed_u32 *const from =
            image->pixels + ((embed_word)(down ? (image->height - 1u - y) : y) * image->width);
        embed_u32 *const to = made->pixels + ((embed_word)y * image->width);
        for (unsigned int x = 0u; x < image->width; x += 1u)
        {
            to[x] = from[across ? (image->width - 1u - x) : x];
        }
    }
    return made;
}

PixelImage *pixel_image_turned(const PixelImage *image, unsigned int quarters)
{
    const unsigned int turn = quarters & 3u;
    if (turn == 0u)
    {
        return pixel_image_copied(image);
    }
    if (turn == 2u)
    {
        return pixel_image_flipped(image, 1, 1);
    }
    PixelImage *const made = pixel_image_made(image->height, image->width, 0u);
    if (made == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    for (unsigned int y = 0u; y < made->height; y += 1u)
    {
        for (unsigned int x = 0u; x < made->width; x += 1u)
        {
            const unsigned int from_x = (turn == 1u) ? y : (image->width - 1u - y);
            const unsigned int from_y = (turn == 1u) ? (image->height - 1u - x) : x;
            made->pixels[((embed_word)y * made->width) + x] =
                image->pixels[((embed_word)from_y * image->width) + from_x];
        }
    }
    return made;
}

Rect pixel_rect_joined(Rect one, Rect other)
{
    if ((one.width <= 0) || (one.height <= 0))
    {
        return other;
    }
    if ((other.width <= 0) || (other.height <= 0))
    {
        return one;
    }
    const int left = (one.x < other.x) ? one.x : other.x;
    const int top = (one.y < other.y) ? one.y : other.y;
    const int one_right = one.x + one.width;
    const int other_right = other.x + other.width;
    const int one_bottom = one.y + one.height;
    const int other_bottom = other.y + other.height;
    return (Rect){left, top, ((one_right > other_right) ? one_right : other_right) - left,
                  ((one_bottom > other_bottom) ? one_bottom : other_bottom) - top};
}

Rect pixel_rect_met(Rect one, Rect other)
{
    const int left = (one.x > other.x) ? one.x : other.x;
    const int top = (one.y > other.y) ? one.y : other.y;
    const int one_right = one.x + one.width;
    const int other_right = other.x + other.width;
    const int one_bottom = one.y + one.height;
    const int other_bottom = other.y + other.height;
    const int right = (one_right < other_right) ? one_right : other_right;
    const int bottom = (one_bottom < other_bottom) ? one_bottom : other_bottom;
    const int empty = (right <= left) || (bottom <= top);
    return empty ? (Rect){0, 0, 0, 0} : (Rect){left, top, right - left, bottom - top};
}

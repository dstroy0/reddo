// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_cover.c: the pixels that a tool touches. Each shape puts its pixels into a cover, and an ink then draws them.
// Thus a stroke that crosses itself draws each pixel one time, and a shape can move before its button goes up
#include "pixel.h"

#include "base/arith/arith.h"
#include "memoria_operor/memoria_operor.h"

static int cover_taken(PixelCover *cover, unsigned int width, unsigned int height, int paint,
                       void *(*take)(unsigned long long))
{
    const unsigned long long bytes = (unsigned long long)width * height * EMBED_SIZEOF(embed_u32);
    *cover = (PixelCover){.width = width, .height = height};
    cover->count = (embed_u32 *)take(bytes);
    cover->paint = paint ? (embed_u32 *)take(bytes) : EMBED_NULL;
    return (cover->count != EMBED_NULL) && (!paint || (cover->paint != EMBED_NULL));
}

int pixel_cover_begun(PixelCover *cover, unsigned int width, unsigned int height, int paint)
{
    return cover_taken(cover, width, height, paint, pixel_cell);
}

int pixel_cover_work(PixelCover *cover, unsigned int width, unsigned int height, int paint)
{
    return cover_taken(cover, width, height, paint, pixel_work);
}

void pixel_cover_free(PixelCover *cover)
{
    pixel_cell_free(cover->count);
    pixel_cell_free(cover->paint);
    *cover = (PixelCover){0};
}

void pixel_cover_cleared(PixelCover *cover)
{
    for (int y = cover->box.y; y < (cover->box.y + cover->box.height); y += 1)
    {
        EMBED_CALL(memor.set, MemoriaCfg,
                   .dst = cover->count + ((embed_word)y * cover->width) + (embed_word)cover->box.x, .val = 0u,
                   .bytes = (embed_word)cover->box.width * EMBED_SIZEOF(embed_u32));
    }
    cover->box = (Rect){0, 0, 0, 0};
}

static int wrapped(int value, int side)
{
    const int rest = value % side;
    return (rest < 0) ? (rest + side) : rest;
}

// The count of the pixel x, y moved by `by`, 1 or -1, with the word `word` where the cover has a paint
static void dot_put(PixelCover *cover, const PixelRepeat *repeat, int x, int y, int by, embed_u32 word)
{
    const int width = (int)cover->width;
    const int height = (int)cover->height;
    const int across = ((repeat->tiled & PIXEL_TILED_X) != 0u) ? wrapped(x, width) : x;
    const int down = ((repeat->tiled & PIXEL_TILED_Y) != 0u) ? wrapped(y, height) : y;
    if ((across < 0) || (down < 0) || (across >= width) || (down >= height))
    {
        return;
    }
    const embed_word at = ((embed_word)down * cover->width) + (embed_word)across;
    embed_u32 *const count = &cover->count[at];
    *count += (by > 0) ? 1u : 0u;
    *count -= ((by < 0) && (*count > 0u)) ? 1u : 0u;
    if (cover->paint != EMBED_NULL)
    {
        cover->paint[at] = word;
    }
    cover->box = pixel_rect_joined(cover->box, (Rect){across, down, 1, 1});
}

// The pixel and its mirrors. Each step of the walk mirrors the places that it has in one more axis
static void dot_repeated(PixelCover *cover, const PixelRepeat *repeat, int x, int y, int by, embed_u32 word)
{
    int place[16][2] = {{x, y}};
    unsigned int count = 1u;
    for (unsigned int axis = 0u; axis < 4u; axis += 1u)
    {
        if ((repeat->symmetry & (1u << axis)) == 0u)
        {
            continue;
        }
        const unsigned int held = count;
        for (unsigned int at = 0u; at < held; at += 1u)
        {
            const int across = place[at][0];
            const int down = place[at][1];
            // The axes are in halves of a pixel, and the center of the pixel x is at 2x + 1
            const int from_x = (2 * across) + 1 - repeat->axis_x;
            const int from_y = (2 * down) + 1 - repeat->axis_y;
            int to_x = from_x;
            int to_y = from_y;
            if (axis == 0u)
            {
                to_x = -from_x;
            }
            else if (axis == 1u)
            {
                to_y = -from_y;
            }
            else
            {
                const int sign = (axis == 2u) ? 1 : -1;
                to_x = sign * from_y;
                to_y = sign * from_x;
            }
            // the cast holds a place on a canvas
            const int made_x = (int)arith_floor_whole((double)(to_x + repeat->axis_x - 1) / 2.0);
            const int made_y = (int)arith_floor_whole((double)(to_y + repeat->axis_y - 1) / 2.0);
            int there = 0;
            for (unsigned int other = 0u; other < count; other += 1u)
            {
                there = there || ((place[other][0] == made_x) && (place[other][1] == made_y));
            }
            if (!there)
            {
                place[count][0] = made_x;
                place[count][1] = made_y;
                count += 1u;
            }
        }
    }
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        dot_put(cover, repeat, place[at][0], place[at][1], by, word);
    }
}

void pixel_cover_dot(PixelCover *cover, const PixelRepeat *repeat, int x, int y)
{
    dot_repeated(cover, repeat, x, y, 1, 0u);
}

void pixel_cover_undot(PixelCover *cover, const PixelRepeat *repeat, int x, int y)
{
    dot_repeated(cover, repeat, x, y, -1, 0u);
}

// 1 where the pixel x, y of a box of `size` pixels is in the circle of that size
static int circle_has(int size, int x, int y)
{
    // twice the distance from the middle, so that an even size has whole numbers too
    const int across = (2 * x) + 1 - size;
    const int down = (2 * y) + 1 - size;
    return ((across * across) + (down * down)) <= ((size * size) - ((size > 2) ? 1 : 0));
}

// the dots of a brush of the type line: a line through the middle at the angle of the brush
static void stamp_line(PixelCover *cover, const PixelBrush *brush, const PixelRepeat *repeat, int x, int y)
{
    const double turn = (double)brush->angle * 3.14159265358979 / 180.0;
    const double reach = ((double)brush->size - 1.0) / 2.0;
    const int across = (int)arith_round_whole(arith_cos(turn) * reach);
    const int down = (int)arith_round_whole(arith_sin(turn) * reach);
    const PixelBrush dot = {.type = PIXEL_BRUSH_CIRCLE, .size = 1u};
    const int ends[4] = {x - across, y + down, x + across, y - down};
    pixel_cover_line(cover, &dot, repeat, ends);
}

static void stamp_image(PixelCover *cover, const PixelBrush *brush, const PixelRepeat *repeat, int x, int y)
{
    const PixelImage *const image = brush->image;
    const int width = (int)image->width;
    const int height = (int)image->height;
    for (int down = 0; down < height; down += 1)
    {
        for (int across = 0; across < width; across += 1)
        {
            const int to_x = x - (width / 2) + across;
            const int to_y = y - (height / 2) + down;
            const embed_u32 word = (brush->pattern != 0u)
                                       ? pixel_image_at(image, wrapped(to_x, width), wrapped(to_y, height), 0u)
                                       : pixel_image_at(image, across, down, 0u);
            if (word != repeat->clear)
            {
                dot_repeated(cover, repeat, to_x, to_y, 1, word);
            }
        }
    }
}

void pixel_cover_stamp(PixelCover *cover, const PixelBrush *brush, const PixelRepeat *repeat, int x, int y)
{
    if ((brush->type == PIXEL_BRUSH_IMAGE) && (brush->image != EMBED_NULL))
    {
        stamp_image(cover, brush, repeat, x, y);
        return;
    }
    if (brush->size <= 1u)
    {
        pixel_cover_dot(cover, repeat, x, y);
        return;
    }
    if (brush->type == PIXEL_BRUSH_LINE)
    {
        stamp_line(cover, brush, repeat, x, y);
        return;
    }
    // a brush has 128 pixels a side at the most
    const int size = (int)brush->size;
    const double turn = (double)brush->angle * 3.14159265358979 / 180.0;
    const int turned = (brush->type == PIXEL_BRUSH_SQUARE) && ((brush->angle % 90) != 0);
    if (turned)
    {
        const double across_x = arith_cos(turn);
        const double across_y = arith_sin(turn);
        for (int down = -size; down <= size; down += 1)
        {
            for (int across = -size; across <= size; across += 1)
            {
                const double u = (across * across_x) - (down * across_y);
                const double v = (across * across_y) + (down * across_x);
                if ((arith_abs(u) * 2.0 < size) && (arith_abs(v) * 2.0 < size))
                {
                    pixel_cover_dot(cover, repeat, x + across, y + down);
                }
            }
        }
        return;
    }
    for (int down = 0; down < size; down += 1)
    {
        for (int across = 0; across < size; across += 1)
        {
            if ((brush->type == PIXEL_BRUSH_SQUARE) || circle_has(size, across, down))
            {
                pixel_cover_dot(cover, repeat, x - (size / 2) + across, y - (size / 2) + down);
            }
        }
    }
}

void pixel_cover_line(PixelCover *cover, const PixelBrush *brush, const PixelRepeat *repeat, const int *ends)
{
    int x = ends[0];
    int y = ends[1];
    const int across = (ends[2] > x) ? (ends[2] - x) : (x - ends[2]);
    const int down = (ends[3] > y) ? (ends[3] - y) : (y - ends[3]);
    const int step_x = (ends[2] > x) ? 1 : -1;
    const int step_y = (ends[3] > y) ? 1 : -1;
    int error = across - down;
    for (;;)
    {
        pixel_cover_stamp(cover, brush, repeat, x, y);
        if ((x == ends[2]) && (y == ends[3]))
        {
            return;
        }
        const int twice = 2 * error;
        if (twice > -down)
        {
            error -= down;
            x += step_x;
        }
        if (twice < across)
        {
            error += across;
            y += step_y;
        }
    }
}

// the pixels of the row y from `left` to `right`, with the image of the brush as their pattern where it has one
static void span_put(PixelCover *cover, const PixelBrush *brush, const PixelRepeat *repeat, int left, int right, int y)
{
    const PixelImage *const image = (brush->type == PIXEL_BRUSH_IMAGE) ? brush->image : EMBED_NULL;
    for (int x = left; x <= right; x += 1)
    {
        if (image == EMBED_NULL)
        {
            pixel_cover_dot(cover, repeat, x, y);
            continue;
        }
        const embed_u32 word =
            pixel_image_at(image, wrapped(x, (int)image->width), wrapped(y, (int)image->height), repeat->clear);
        if (word != repeat->clear)
        {
            dot_repeated(cover, repeat, x, y, 1, word);
        }
    }
}

void pixel_cover_rect(PixelCover *cover, const PixelBrush *brush, const PixelRepeat *repeat, Rect rect, int filled)
{
    const int right = rect.x + rect.width - 1;
    const int bottom = rect.y + rect.height - 1;
    if (filled)
    {
        for (int y = rect.y; y <= bottom; y += 1)
        {
            span_put(cover, brush, repeat, rect.x, right, y);
        }
        return;
    }
    for (int x = rect.x; x <= right; x += 1)
    {
        pixel_cover_stamp(cover, brush, repeat, x, rect.y);
        if (bottom != rect.y)
        {
            pixel_cover_stamp(cover, brush, repeat, x, bottom);
        }
    }
    for (int y = rect.y + 1; y < bottom; y += 1)
    {
        pixel_cover_stamp(cover, brush, repeat, rect.x, y);
        if (right != rect.x)
        {
            pixel_cover_stamp(cover, brush, repeat, right, y);
        }
    }
}

// The four pixels of an ellipse at one step, or the two spans between them
static void ellipse_step(PixelCover *cover, const PixelBrush *brush, const PixelRepeat *repeat, const long long *at,
                         int filled)
{
    // the corners of an ellipse are places of a sprite, which fit an int
    const int left = (int)at[0];
    const int right = (int)at[1];
    const int top = (int)at[2];
    const int bottom = (int)at[3];
    if (filled)
    {
        span_put(cover, brush, repeat, left, right, top);
        if (bottom != top)
        {
            span_put(cover, brush, repeat, left, right, bottom);
        }
        return;
    }
    pixel_cover_stamp(cover, brush, repeat, left, top);
    pixel_cover_stamp(cover, brush, repeat, right, top);
    pixel_cover_stamp(cover, brush, repeat, left, bottom);
    pixel_cover_stamp(cover, brush, repeat, right, bottom);
}

void pixel_cover_ellipse(PixelCover *cover, const PixelBrush *brush, const PixelRepeat *repeat, Rect rect, int filled)
{
    if ((rect.width <= 2) || (rect.height <= 2))
    {
        pixel_cover_rect(cover, brush, repeat, rect, filled);
        return;
    }
    // The walk of Zingl over the ellipse in a rectangle. The terms are products of three sides of 16384 at the most,
    // which 64 bits hold
    const long long a = rect.width - 1;
    const long long b = rect.height - 1;
    long long odd = b & 1LL;
    long long dx = 4LL * (1LL - a) * b * b;
    long long dy = 4LL * (odd + 1LL) * a * a;
    long long error = dx + dy + (odd * a * a);
    long long at[4] = {rect.x, rect.x + a, rect.y + ((b + 1LL) / 2LL), rect.y + ((b + 1LL) / 2LL) - odd};
    const long long step_x = 8LL * b * b;
    const long long step_y = 8LL * a * a;
    long long last = at[2] + 1LL;
    do
    {
        // a filled ellipse draws each row one time, at its widest
        if (!filled || (at[2] != last))
        {
            ellipse_step(cover, brush, repeat, at, filled);
        }
        last = at[2];
        const long long twice = 2LL * error;
        if (twice <= dy)
        {
            at[2] += 1LL;
            at[3] -= 1LL;
            dy += step_y;
            error += dy;
        }
        if ((twice >= dx) || ((2LL * error) > dy))
        {
            at[0] += 1LL;
            at[1] -= 1LL;
            dx += step_x;
            error += dx;
        }
    } while (at[0] <= at[1]);
    while ((at[2] - at[3]) <= b)
    {
        // a flat ellipse ends before its tips
        const long long tip[4] = {at[0] - 1LL, at[1] + 1LL, at[2], at[3]};
        ellipse_step(cover, brush, repeat, tip, 0);
        at[2] += 1LL;
        at[3] -= 1LL;
    }
}

void pixel_cover_curve(PixelCover *cover, const PixelBrush *brush, const PixelRepeat *repeat, const int *points)
{
    int length = 1;
    for (unsigned int at = 0u; at < 6u; at += 1u)
    {
        const int part = points[at + 2u] - points[at];
        length += (part < 0) ? -part : part;
    }
    int last[2] = {points[0], points[1]};
    for (int step = 1; step <= length; step += 1)
    {
        const double t = (double)step / length;
        const double u = 1.0 - t;
        int next[2];
        for (unsigned int axis = 0u; axis < 2u; axis += 1u)
        {
            const double place = (u * u * u * points[axis]) + (3.0 * u * u * t * points[2u + axis]) +
                                 (3.0 * u * t * t * points[4u + axis]) + (t * t * t * points[6u + axis]);
            next[axis] = (int)arith_round_whole(place);
        }
        if ((next[0] == last[0]) && (next[1] == last[1]) && (step != length))
        {
            continue;
        }
        const int ends[4] = {last[0], last[1], next[0], next[1]};
        pixel_cover_line(cover, brush, repeat, ends);
        last[0] = next[0];
        last[1] = next[1];
    }
}

void pixel_cover_polygon(PixelCover *cover, const PixelRepeat *repeat, const int *points, unsigned int count)
{
    const PixelBrush dot = {.type = PIXEL_BRUSH_CIRCLE, .size = 1u};
    int top = points[1];
    int bottom = points[1];
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        const unsigned int next = (at + 1u) % count;
        const int ends[4] = {points[2u * at], points[(2u * at) + 1u], points[2u * next], points[(2u * next) + 1u]};
        pixel_cover_line(cover, &dot, repeat, ends);
        top = (ends[1] < top) ? ends[1] : top;
        bottom = (ends[1] > bottom) ? ends[1] : bottom;
    }
    top = (top < 0) ? 0 : top;
    bottom = (bottom >= (int)cover->height) ? ((int)cover->height - 1) : bottom;
    double *const cross = (double *)pixel_work((count + 1ULL) * EMBED_SIZEOF(double));
    if (cross == EMBED_NULL)
    {
        return;
    }
    for (int y = top; y <= bottom; y += 1)
    {
        unsigned int crossed = 0u;
        for (unsigned int at = 0u; at < count; at += 1u)
        {
            const unsigned int next = (at + 1u) % count;
            const int y0 = points[(2u * at) + 1u];
            const int y1 = points[(2u * next) + 1u];
            if ((y0 <= y) == (y1 <= y))
            {
                continue;
            }
            const double share = (double)(y - y0) / (double)(y1 - y0);
            const double x = points[2u * at] + (share * (points[2u * next] - points[2u * at]));
            unsigned int put = crossed;
            for (; (put > 0u) && (cross[put - 1u] > x); put -= 1u)
            {
                cross[put] = cross[put - 1u];
            }
            cross[put] = x;
            crossed += 1u;
        }
        for (unsigned int at = 0u; (at + 1u) < crossed; at += 2u)
        {
            span_put(cover, &dot, repeat, (int)arith_ceil_whole(cross[at]), (int)arith_floor_whole(cross[at + 1u]), y);
        }
    }
    pixel_cell_free(cross);
}

// 1 where the color of `word` is at most `tolerance` from that of `other` in each channel
static int word_near(const PixelSprite *sprite, embed_u32 word, embed_u32 other, unsigned int tolerance)
{
    if ((word == other) || (tolerance == 0u))
    {
        return word == other;
    }
    const Color one = pixel_word_color(sprite, word);
    const Color two = pixel_word_color(sprite, other);
    for (unsigned int shift = 0u; shift < 32u; shift += 8u)
    {
        const unsigned int left = (one >> shift) & 0xffu;
        const unsigned int right = (two >> shift) & 0xffu;
        if (((left > right) ? (left - right) : (right - left)) > tolerance)
        {
            return 0;
        }
    }
    return 1;
}

void pixel_cover_flood(PixelCover *cover, const PixelSprite *sprite, const PixelImage *image, int x, int y,
                       unsigned int tolerance, unsigned int contiguous, unsigned int diagonal, Rect stop)
{
    const PixelRepeat plain = {0};
    const Rect whole = {0, 0, (int)image->width, (int)image->height};
    const Rect room = (stop.width > 0) ? pixel_rect_met(whole, stop) : whole;
    if ((x < room.x) || (y < room.y) || (x >= (room.x + room.width)) || (y >= (room.y + room.height)))
    {
        return;
    }
    const embed_u32 seed = pixel_image_at(image, x, y, 0u);
    if (contiguous == 0u)
    {
        for (int down = room.y; down < (room.y + room.height); down += 1)
        {
            for (int across = room.x; across < (room.x + room.width); across += 1)
            {
                if (word_near(sprite, pixel_image_at(image, across, down, 0u), seed, tolerance))
                {
                    pixel_cover_dot(cover, &plain, across, down);
                }
            }
        }
        return;
    }
    // A pixel goes on the stack as the walk marks it, and thus one time at the most
    const embed_word count = (embed_word)room.width * (embed_word)room.height;
    unsigned int *const stack = (unsigned int *)pixel_work(count * EMBED_SIZEOF(unsigned int));
    if (stack == EMBED_NULL)
    {
        return;
    }
    static const int s_steps[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, 1}, {1, -1}, {-1, -1}};
    embed_word held = 1u;
    stack[0] = ((unsigned int)y * image->width) + (unsigned int)x;
    pixel_cover_dot(cover, &plain, x, y);
    while (held > 0u)
    {
        held -= 1u;
        const int at_x = (int)(stack[held] % image->width);
        const int at_y = (int)(stack[held] / image->width);
        for (unsigned int step = 0u; step < ((diagonal != 0u) ? 8u : 4u); step += 1u)
        {
            const int to_x = at_x + s_steps[step][0];
            const int to_y = at_y + s_steps[step][1];
            if ((to_x < room.x) || (to_y < room.y) || (to_x >= (room.x + room.width)) ||
                (to_y >= (room.y + room.height)))
            {
                continue;
            }
            const unsigned int to = ((unsigned int)to_y * image->width) + (unsigned int)to_x;
            if ((cover->count[to] == 0u) && word_near(sprite, image->pixels[to], seed, tolerance))
            {
                pixel_cover_dot(cover, &plain, to_x, to_y);
                stack[held] = to;
                held += 1u;
            }
        }
    }
    pixel_cell_free(stack);
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// sent.c: the send of the pixels of a window that changed (sent.h)
#include "sent.h"

#include "memoria_operor/memoria_operor.h"
#include "platform/platform_pool.h"

void reddo_kept_lost(ReddoKept *kept)
{
    // no raster has a width of 0, and the room stays for the next frame
    kept->width = 0u;
}

void reddo_kept_released(ReddoKept *kept)
{
    if (kept->pixels != EMBED_NULL)
    {
        g_platform_guard->buf_release(kept->pixels, g_game_owner);
    }
    *kept = (ReddoKept){.room = 0ULL};
}

// the runs of rows of a part that a frame sends at most, and the rows with no change between two runs at least
#define REDDO_CHANGED_RUNS 8u
#define REDDO_CHANGED_GAP 16

// 1 where the `count` pixels of `row` are those of `kept`
static int reddo_pixels_same(const Color *row, const Color *kept, int count)
{
    // a count of the pixels of a row is not negative
    return memor.cmp(&(MemoriaCfg){
               .src = row, .other = kept, .bytes = (unsigned long long)(unsigned int)count * EMBED_SIZEOF(Color)}) == 0;
}

// The sides of `box` moved out to the pixels that differ between `row` and `kept`, `width` pixels each. A box with no
// width takes the first pixel and the last one. The two rows differ in one pixel at least. Most rows differ inside the
// box alone, and one compare of each side then tells that
static void reddo_row_widened(const Color *row, const Color *kept, int width, Rect *box)
{
    const int bare = box->width == 0;
    const int end = box->x + box->width;
    int left = box->x;
    if (bare || !reddo_pixels_same(row, kept, box->x))
    {
        left = 0;
        while (row[left] == kept[left])
        {
            left += 1;
        }
    }
    int right = end;
    if (bare || !reddo_pixels_same(&row[end], &kept[end], width - end))
    {
        right = width;
        while (row[right - 1] == kept[right - 1])
        {
            right -= 1;
        }
    }
    box->x = left;
    box->width = right - left;
}

// The boxes of the pixels of `part` that differ from `kept`, the window as the last frame sent it, into `runs`. The
// answer is their count. The last box takes each row past the most runs
static unsigned int reddo_part_changed(const Raster *raster, Rect part, const Color *kept,
                                       Rect runs[REDDO_CHANGED_RUNS])
{
    unsigned int count = 0u;
    for (int line = part.y; line < (part.y + part.height); line += 1)
    {
        // the part is inside the raster, and thus its place and its sides are not negative
        const unsigned long long first = ((unsigned long long)line * raster->width) + (unsigned int)part.x;
        const Color *const row = &raster->pixels[first];
        if (reddo_pixels_same(row, &kept[first], part.width))
        {
            continue;
        }
        const int apart =
            (count == 0u) || ((line - (runs[count - 1u].y + runs[count - 1u].height)) >= REDDO_CHANGED_GAP);
        if (apart && (count < REDDO_CHANGED_RUNS))
        {
            runs[count] = (Rect){0, line, 0, 0};
            count += 1u;
        }
        Rect *const run = &runs[count - 1u];
        run->height = (line + 1) - run->y;
        reddo_row_widened(row, &kept[first], part.width, run);
    }
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        runs[at].x += part.x;
    }
    return count;
}

// the pixels of `box` of `raster` put into `kept`, which has the sides of the raster
static void reddo_box_kept(const Raster *raster, Color *kept, Rect box)
{
    for (int line = box.y; line < (box.y + box.height); line += 1)
    {
        // a box is inside the raster
        const unsigned long long first = ((unsigned long long)line * raster->width) + (unsigned int)box.x;
        memor.cpy(&(MemoriaCfg){.dst = &kept[first],
                                .src = &raster->pixels[first],
                                .bytes = (unsigned long long)(unsigned int)box.width * EMBED_SIZEOF(Color)});
    }
}

// Room for the pixels of `raster` in `kept`. 1 where the room holds the window as the last frame sent it, at the sides
// of the raster. 0 where the window needs each of its pixels, as at its first frame and at a new size
static int reddo_kept_ready(const Raster *raster, ReddoKept *kept)
{
    if ((kept->pixels != EMBED_NULL) && (kept->width == raster->width) && (kept->height == raster->height))
    {
        return 1;
    }
    const unsigned long long pixels = (unsigned long long)raster->width * raster->height;
    if (pixels > kept->room)
    {
        reddo_kept_released(kept);
        // the pixels last from frame to frame, past this call: the persistent tier
        kept->pixels =
            (Color *)g_platform_guard->persistent_buf_alloc((embed_word)(pixels * EMBED_SIZEOF(Color)), g_game_owner);
        kept->room = (kept->pixels != EMBED_NULL) ? pixels : 0ULL;
    }
    kept->width = raster->width;
    kept->height = raster->height;
    return 0;
}

// The boxes of the part `part` that the window does not show yet, into `runs`, with their pixels put into `kept` for
// the next frame. The answer is the count of the boxes. The whole raster goes where `kept` has no window of its sides
static unsigned int reddo_part_runs(const Raster *raster, ReddoKept *kept, Rect part, Rect runs[REDDO_CHANGED_RUNS])
{
    // the sides of a raster are far inside an int
    const Rect whole = {0, 0, (int)raster->width, (int)raster->height};
    const Rect inside = EMBED_CALL(raster_one.rect_intersect, RasterOneCfg, .one = part, .other = whole);
    unsigned int count = 1u;
    runs[0] = whole;
    if (reddo_kept_ready(raster, kept))
    {
        count = reddo_part_changed(raster, inside, kept->pixels, runs);
    }
    for (unsigned int at = 0u; (kept->pixels != EMBED_NULL) && (at < count); at += 1u)
    {
        reddo_box_kept(raster, kept->pixels, runs[at]);
    }
    return count;
}

void reddo_raster_sent(const ReddoSentCfg *args)
{
    Rect runs[REDDO_CHANGED_RUNS];
    const unsigned int count = reddo_part_runs(args->raster, args->kept, args->part, runs);
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        EMBED_CALL(system_raster.present_part, SystemRasterCfg, .system = args->system, .raster = args->raster,
                   .part = runs[at], .border_active = args->border_active, .border_inactive = args->border_inactive);
    }
}

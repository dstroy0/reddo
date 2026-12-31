// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// bake_kept.c: the pixels of the frames of a bake, kept from their draw until their page fills. A frame draws before
// the pack knows its place, as the pack needs its trim. The trim of the frame then goes onto the page from its cell,
// and the frame draws once.
//
// The cells are on the temporary tier, and each goes back before the bake returns. A lane keeps the frames that fit its
// share of BAKE_KEPT_BYTES. A page with a frame that has no cell draws its frames again. Where a pass finds no cell for
// its own work, the kept frames go back first, and the bake keeps no more
#include "bake_internal.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform_pool.h"

void bake_kept_begun(Bake *bake)
{
    bake->keeps = ((bake->args->live == EMBED_NULL) && (bake->args->pose_bake == EMBED_NULL)) ? 1u : 0u;
    for (unsigned int at = 0u; at < bake->measure->frames; at += 1u)
    {
        bake->frames[at].kept = EMBED_NULL;
    }
}

void bake_frame_kept(Bake *bake, BakeFrame *frame)
{
    // the sides of a frame widen, and its pixels are BAKE_FRAME_PIXELS at most
    const unsigned long long bytes = (unsigned long long)frame->width * frame->height * EMBED_SIZEOF(Color);
    frame->kept = EMBED_NULL;
    if ((bake->keeps == 0u) || (bytes > bake->kept_left))
    {
        return;
    }
    frame->kept = (Color *)g_platform_guard->temporary_buf_alloc((embed_word)bytes, bake->args->owner);
    if (frame->kept == EMBED_NULL)
    {
        return;
    }
    bake->kept_left -= bytes;
    for (unsigned int line = 0u; line < frame->height; line += 1u)
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = frame->kept + ((embed_word)line * frame->width),
                   .src = bake->frame.pixels + ((embed_word)(frame->top + line) * bake->width) + frame->left,
                   .bytes = (embed_word)frame->width * EMBED_SIZEOF(Color));
    }
}

int bake_page_kept(const Bake *bake, unsigned int page, Raster *raster)
{
    int whole = 1;
    for (unsigned int at = 0u; whole && (at < bake->frames_count); at += 1u)
    {
        const BakeFrame *const frame = &bake->frames[at];
        whole = (frame->page != page) || (frame->alias != 0u) || (frame->kept != EMBED_NULL);
    }
    for (unsigned int at = 0u; whole && (at < bake->frames_count); at += 1u)
    {
        const BakeFrame *const frame = &bake->frames[at];
        const unsigned int lines = ((frame->page == page) && (frame->alias == 0u)) ? frame->height : 0u;
        for (unsigned int line = 0u; line < lines; line += 1u)
        {
            // a place inside a page widens to a size
            EMBED_CALL(memor.cpy, MemoriaCfg,
                       .dst = raster->pixels + ((embed_word)(frame->y + line) * raster->width) + frame->x,
                       .src = frame->kept + ((embed_word)line * frame->width),
                       .bytes = (embed_word)frame->width * EMBED_SIZEOF(Color));
        }
    }
    return whole;
}

int bake_kept_ended(Bake *bake)
{
    int some = 0;
    for (unsigned int at = 0u; at < bake->measure->frames; at += 1u)
    {
        some = some || (bake->frames[at].kept != EMBED_NULL);
        g_platform_guard->buf_release(bake->frames[at].kept, bake->args->owner);
        bake->frames[at].kept = EMBED_NULL;
    }
    bake->keeps = 0u;
    return some;
}

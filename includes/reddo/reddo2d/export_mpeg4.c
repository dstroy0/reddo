// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// export_mpeg4.c: the frames of an AVI or a MOV as MPEG-4. A frame takes its pixels from the frame before it, and the
// file thus needs the numbers of its key frames. There is one each five seconds, from which a player can start
// (mpeg4.h)
#include "export_sink_internal.h"

#include "platform/platform_pool.h"

// the seconds between two key frames at least, and the places in a cell that a part of it can start at
#define MPEG4_KEY_SECONDS 5u
#define MPEG4_CELL_ALIGNED 16ULL

// `bytes` up to a place where a part of the cell can start
static unsigned long long mpeg4_cell_aligned(unsigned long long bytes)
{
    return (bytes + MPEG4_CELL_ALIGNED - 1ULL) & ~(MPEG4_CELL_ALIGNED - 1ULL);
}

// the video of `settings` begun in `cell` for rasters of `width` by `height`: 1 where it begins
static int mpeg4_begun(const Reddo2dExportSettings *settings, void *cell, unsigned int width, unsigned int height)
{
    return EMBED_CALL(formats_mpeg4.video_begun, Mpeg4Cfg, .video = cell, .width = width, .height = height,
                      .rate = export_sink_rate(settings), .quality = export_coded_quality(settings)) == MPEG4_WRITTEN;
}

unsigned int export_mpeg4_opened(const Reddo2dExportSinkCfg *args)
{
    Reddo2dExportSink *const sink = args->sink;
    const Mpeg4Cfg sides = {.width = args->width, .height = args->height};
    const unsigned long long video = formats_mpeg4.video_bytes(&sides);
    const unsigned int keys = (sink->frames / (MPEG4_KEY_SECONDS * export_sink_rate(sink->settings))) + 1u;
    const unsigned long long state = mpeg4_cell_aligned(EMBED_SIZEOF(Reddo2dExportMpeg4));
    if (video == 0ULL)
    {
        return REDDO2D_RANGE;
    }
    // a side is at most 8190 and the frames are 2^20 at most, and thus the bytes fit a size
    const embed_word whole =
        (embed_word)(state + mpeg4_cell_aligned(video) + ((unsigned long long)keys * EMBED_SIZEOF(unsigned int)));
    unsigned char *const cell = g_platform_guard->temporary_buf_alloc(whole, args->owner);
    if (cell == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    // the cell starts at a multiple of the widest type, and each part of it does so too
    Reddo2dExportMpeg4 *const mpeg4 = (Reddo2dExportMpeg4 *)(void *)cell;
    *mpeg4 = (Reddo2dExportMpeg4){.video = cell + state,
                                  .keys = (unsigned int *)(void *)(cell + state + mpeg4_cell_aligned(video))};
    sink->mpeg4 = mpeg4;
    unsigned long long setup = 0ULL;
    const int begins = mpeg4_begun(sink->settings, mpeg4->video, args->width, args->height) &&
                       (EMBED_CALL(formats_mpeg4.setup, Mpeg4Cfg, .video = mpeg4->video, .out = mpeg4->setup,
                                   .room = MPEG4_SETUP, .size_out = &setup) == MPEG4_WRITTEN);
    // the setup is at most MPEG4_SETUP bytes
    mpeg4->setup_bytes = (unsigned int)setup;
    // the head of the file has the sides of the frames, which are even
    sink->width = MPEG4_EVEN(args->width);
    sink->height = MPEG4_EVEN(args->height);
    return begins ? REDDO2D_READ : REDDO2D_RANGE;
}

unsigned int export_mpeg4_put(const Reddo2dExportSinkCfg *args, unsigned int time, unsigned int from,
                              unsigned long long *size)
{
    const Reddo2dExportSink *const sink = args->sink;
    Reddo2dExportMpeg4 *const mpeg4 = sink->mpeg4;
    Mpeg4Cfg frame = {.video = mpeg4->video,
                      .raster = args->raster,
                      .out = args->out + from,
                      .room = args->room - from,
                      .size_out = size};
    if (time != 0u)
    {
        return (formats_mpeg4.video_held(&frame) == MPEG4_WRITTEN) ? REDDO2D_READ : REDDO2D_RANGE;
    }
    const int key = (mpeg4->keys_count == 0u) ||
                    ((sink->put - mpeg4->key) >= (MPEG4_KEY_SECONDS * export_sink_rate(sink->settings)));
    if (key)
    {
        mpeg4->keys[mpeg4->keys_count] = sink->put;
        mpeg4->keys_count += 1u;
        mpeg4->key = sink->put;
    }
    frame.key = key ? 1u : 0u;
    return (formats_mpeg4.video_frame(&frame) == MPEG4_WRITTEN) ? REDDO2D_READ : REDDO2D_RANGE;
}

unsigned int export_mpeg4_shown(const Reddo2dExportSinkCfg *args)
{
    const Raster *const raster = args->raster;
    const Mpeg4Cfg sides = {.width = raster->width, .height = raster->height};
    const unsigned long long bytes = formats_mpeg4.video_bytes(&sides);
    if (bytes == 0ULL)
    {
        return REDDO2D_RANGE;
    }
    void *const cell = g_platform_guard->temporary_buf_alloc((embed_word)bytes, args->owner);
    if (cell == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    const int put =
        mpeg4_begun(args->sink->settings, cell, raster->width, raster->height) &&
        (EMBED_CALL(formats_mpeg4.video_frame, Mpeg4Cfg, .video = cell, .raster = raster, .shown = raster, .key = 1u,
                    .out = args->out, .room = args->room, .size_out = args->size_out) == MPEG4_WRITTEN);
    g_platform_guard->buf_release(cell, args->owner);
    return put ? REDDO2D_READ : REDDO2D_RANGE;
}

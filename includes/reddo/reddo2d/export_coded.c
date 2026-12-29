// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// export_coded.c: what the two videos of an export share whose frames take their pixels from the frame before, a WebM
// and an MP4. That is their Quality and their Compression, a video of AV1 and its preview
#include "export_sink_internal.h"

#include "formats/av1/av1.h"
#include "formats/vp8/vp8.h"
#include "platform/platform_pool.h"

unsigned int export_coded_quality(const Reddo2dExportSettings *settings)
{
    const double given = (settings->quality < 0.0) ? 0.0 : settings->quality;
    return (given < (double)VP8_QUALITY_MOST) ? (unsigned int)(given + 0.5) : VP8_QUALITY_MOST;
}

unsigned int export_coded_effort(const Reddo2dExportSettings *settings)
{
    const double effort = (settings->compression < 0.0) ? 0.0 : settings->compression;
    return (effort < (double)VP8_EFFORT_MOST) ? (unsigned int)(effort + 0.5) : VP8_EFFORT_MOST;
}
_Static_assert((AV1_QUALITY_MOST == VP8_QUALITY_MOST) && (AV1_EFFORT_MOST == VP8_EFFORT_MOST),
               "export_coded.c: both encodings must take the same Quality and Compression");

int export_coded_begun(const Reddo2dExportSink *sink, void *cell)
{
    return EMBED_CALL(formats_av1.video_begun, Av1Cfg, .video = cell, .width = sink->width, .height = sink->height,
                      .rate = export_sink_rate(sink->settings), .quality = export_coded_quality(sink->settings),
                      .effort = export_coded_effort(sink->settings)) == AV1_WRITTEN;
}

unsigned int export_coded_shown(const Reddo2dExportSinkCfg *args)
{
    const Raster *const raster = args->raster;
    const Av1Cfg sides = {.width = raster->width, .height = raster->height};
    const unsigned long long bytes = formats_av1.video_bytes(&sides);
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
        export_coded_begun(args->sink, cell) &&
        (EMBED_CALL(formats_av1.video_frame, Av1Cfg, .video = cell, .raster = raster, .shown = raster, .key = 1u,
                    .out = args->out, .room = args->room, .size_out = args->size_out) == AV1_WRITTEN);
    g_platform_guard->buf_release(cell, args->owner);
    return put ? REDDO2D_READ : REDDO2D_RANGE;
}

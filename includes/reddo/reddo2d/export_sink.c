// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// export_sink.c: the files of an export of images. Each format has its encoder in includes/formats, and the PNG has its
// own here (png_write.h). A video leaves the room of its head, and the head goes there at the close
#include "export_sink.h"
#include "export_sink_internal.h"

#include "base/arith/arith.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "codecs/deflate/deflate.h"
#include "formats/av1/av1.h"
#include "formats/avi/avi.h"
#include "formats/gif/gif.h"
#include "formats/jpeg/jpeg.h"
#include "formats/jpeg/jpeg_write.h"
#include "formats/mov/mov.h"
#include "formats/png/apng.h"
#include "formats/prores/prores.h"
#include "formats/psd/psd.h"
#include "formats/webp/webp.h"
#include "graphics/raster/raster_straight.h"
#include "platform/platform_pool.h"
#include "png_write.h"

// The ground of a format with no alpha where the settings have no background, white as in Spine. sink_grounded has it
// too
#define SINK_GROUND 0xffffffffu
// the bytes that each encoder of a video can need round the bytes of a frame
#define SINK_AROUND 64ULL
// the parts of a second that the delay of a GIF counts, and those of an APNG and of a WebP
#define SINK_GIF_PARTS 100.0
#define SINK_APNG_PARTS 1000.0

_Static_assert((AVI_HEAD_BYTES <= 256u) && (MOV_HEAD_BYTES <= 256u) && (APNG_HEAD_BYTES <= 256u) &&
                   (GIF_HEAD_BYTES <= 256u) && (WEBP_HEAD_BYTES <= 256u),
               "export_sink.c: the room of a head must hold the head of each format");
#define SINK_HEAD_BYTES 512u
_Static_assert(((AVI_HEAD_BYTES + AVI_SOUND_HEAD_BYTES) <= SINK_HEAD_BYTES) &&
                   (AVI_AC3_HEAD_BYTES >= AVI_SOUND_HEAD_BYTES) &&
                   ((AVI_HEAD_BYTES + AVI_AC3_HEAD_BYTES) <= SINK_HEAD_BYTES),
               "export_sink.c: the room of a head must hold the head of an AVI with sound");
_Static_assert((AVI_SOUND_STEP == MOV_SOUND_STEP) && (AVI_SOUND_STEP == (AUDIO_CHANNELS * EMBED_SIZEOF(embed_i16))) &&
                   (AVI_CHUNK_BYTES <= 16u),
               "export_sink.c: a sample of a video must be one of the mixer, and a chunk must fit its room");

_Static_assert((PSD_NORMAL == REDDO2D_BLEND_NORMAL) && (PSD_ADDITIVE == REDDO2D_BLEND_ADDITIVE) &&
                   (PSD_MULTIPLY == REDDO2D_BLEND_MULTIPLY) && (PSD_SCREEN == REDDO2D_BLEND_SCREEN) &&
                   (PSD_HEAD_BYTES <= SINK_HEAD_BYTES),
               "export_sink.c: the blend codes of a slot must be those of a layer, and the head must fit its room");

// 1 where `settings` make a video whose frames have an encoding of the settings
static int sink_video(const Reddo2dExportSettings *settings)
{
    return (settings->format == REDDO2D_FORMAT_AVI) || (settings->format == REDDO2D_FORMAT_MOV);
}

// 1 where the sound of `sink` is AC-3, which an AVI alone has
static int sink_ac3(const Reddo2dExportSink *sink)
{
    return (sink->track != EMBED_NULL) && (sink->settings->format == REDDO2D_FORMAT_AVI) &&
           (sink->settings->audio_encoding == REDDO2D_AUDIO_AC3);
}

// 1 where `settings` make a WebP file, still or animated
static int sink_webp(const Reddo2dExportSettings *settings)
{
    return (settings->format == REDDO2D_FORMAT_WEBP) || (settings->format == REDDO2D_FORMAT_AWEBP);
}

// 1 where the format or the encoding of `settings` writes each frame as JPEG
static int sink_jpeg(const Reddo2dExportSettings *settings)
{
    return (settings->format == REDDO2D_FORMAT_JPEG) ||
           (sink_video(settings) && (settings->encoding == REDDO2D_ENCODING_JPEG));
}

// 1 where the frames of a MOV of `settings` are ProRes 4444
static int sink_prores(const Reddo2dExportSettings *settings)
{
    return (settings->format == REDDO2D_FORMAT_MOV) && (settings->encoding == REDDO2D_ENCODING_PRORES);
}

// 1 where the frames of an AVI or a MOV of `settings` are MPEG-4, which has no alpha
static int sink_mpeg4(const Reddo2dExportSettings *settings)
{
    return sink_video(settings) && (settings->encoding == REDDO2D_ENCODING_MPEG4);
}

// the encoding of `settings` as an AVI names it
static unsigned int sink_avi_code(const Reddo2dExportSettings *settings)
{
    return (settings->encoding == REDDO2D_ENCODING_RAW)    ? AVI_RAW
           : (settings->encoding == REDDO2D_ENCODING_JPEG) ? AVI_JPEG
           : sink_mpeg4(settings)                          ? AVI_MPEG4
                                                           : AVI_PNG;
}

// 1 where the format or the encoding of `settings` writes the pixels of each frame with no code
static int sink_raw(const Reddo2dExportSettings *settings)
{
    return sink_video(settings) && (settings->encoding == REDDO2D_ENCODING_RAW);
}

// the number `value` of the settings as a whole number from `least` to `most`
static unsigned int sink_whole(double value, unsigned int least, unsigned int most)
{
    const double kept = (value < (double)least) ? (double)least : ((value > (double)most) ? (double)most : value);
    // a number between two unsigned ints fits one
    return (unsigned int)(kept + 0.5);
}

unsigned int export_sink_rate(const Reddo2dExportSettings *settings)
{
    return sink_whole(settings->fps, 1u, AVI_RATE_MAX);
}

unsigned long long reddo2d_export_sink_samples(const Reddo2dExportSinkCfg *args)
{
    // the count of the frames widens before the product
    return ((unsigned long long)args->count * REDDO2D_EXPORT_SOUND_RATE) / export_sink_rate(args->settings_read);
}

// The level of the deflate of the settings. A Compression of 0 puts the pixels with no code
static unsigned int sink_level(const Reddo2dExportSettings *settings)
{
    const unsigned int level = sink_whole(settings->compression, 0u, DEFLATE_LEVEL_MOST);
    return (level == 0u) ? DEFLATE_LEVEL_STORED : level;
}

// the effort of a WebP of the settings
static unsigned int sink_effort(const Reddo2dExportSettings *settings)
{
    return sink_whole(settings->compression, 0u, WEBP_EFFORT_MOST);
}

// the answer of the encoder of a WebP as an answer of this grammar
static unsigned int sink_webp_answer(unsigned int answer)
{
    static const unsigned int s_answers[4] = {REDDO2D_READ, REDDO2D_RANGE, REDDO2D_TOO_LARGE, REDDO2D_NO_CELL};
    return s_answers[answer & 3u];
}

// The strength of a dither of the settings, from 0 to 1, in the steps of the GIF
static unsigned int sink_dither(double share)
{
    return sink_whole(share * (double)GIF_DITHER_FULL, 0u, GIF_DITHER_FULL);
}

// the encoding of the layers of a PSD. A setting that a PSD does not have gives RLE, the default of Spine
static unsigned int sink_layered(const Reddo2dExportSettings *settings)
{
    return (settings->encoding == REDDO2D_ENCODING_RAW)    ? PSD_RAW
           : (settings->encoding == REDDO2D_ENCODING_ZLIB) ? PSD_ZLIB
                                                           : PSD_RLE;
}

// the answer of the encoder of a PSD as an answer of this grammar
static unsigned int sink_psd_answer(unsigned int answer)
{
    static const unsigned int s_answers[4] = {REDDO2D_READ, REDDO2D_RANGE, REDDO2D_TOO_LARGE, REDDO2D_NO_CELL};
    return s_answers[answer & 3u];
}

unsigned long long reddo2d_export_sink_room(const Reddo2dExportSinkCfg *args)
{
    const Reddo2dExportSettings *const settings = args->settings_read;
    unsigned long long bound = 0ULL;
    if (settings->format == REDDO2D_FORMAT_GIF)
    {
        bound = EMBED_CALL(formats_gif.frame_bound, GifCfg, .width = args->width, .height = args->height);
    }
    else if (settings->format == REDDO2D_FORMAT_PSD)
    {
        // the merged image, then the record of a layer, then its channels
        const PsdCfg psd = {.width = args->width, .height = args->height, .encoding = sink_layered(settings)};
        const unsigned long long layer = formats_psd.layer_bound(&psd);
        bound = (layer == 0ULL) ? 0ULL : (formats_psd.merged_bound(&psd) + PSD_RECORD_BYTES + layer);
    }
    else if (sink_webp(settings))
    {
        bound = EMBED_CALL(formats_webp.bound, WebpCfg, .width = args->width, .height = args->height,
                           .lossy = settings->lossless == 0u);
    }
    else if (settings->format == REDDO2D_FORMAT_WEBM)
    {
        // a preview shows the colors of a frame through a WebP, which has the same loss
        const unsigned long long frame = export_webm_room(args->width, args->height);
        const unsigned long long shown =
            EMBED_CALL(formats_webp.bound, WebpCfg, .width = args->width, .height = args->height, .lossy = 1);
        bound = (frame > shown) ? frame : shown;
    }
    else if (settings->format == REDDO2D_FORMAT_MP4)
    {
        bound = EMBED_CALL(formats_av1.bound, Av1Cfg, .width = args->width, .height = args->height);
    }
    else if (sink_jpeg(settings))
    {
        bound = EMBED_CALL(formats_jpeg_write.bound, JpegWriteCfg, .width = args->width, .height = args->height,
                           .quality = sink_whole(settings->quality, 1u, JPEG_WRITE_BEST));
    }
    else if (sink_mpeg4(settings))
    {
        bound = EMBED_CALL(formats_mpeg4.bound, Mpeg4Cfg, .width = args->width, .height = args->height);
    }
    else if (sink_prores(settings))
    {
        bound = EMBED_CALL(formats_prores.bound, ProresCfg, .width = args->width, .height = args->height);
    }
    else if (sink_raw(settings))
    {
        // both sides widen before the product
        bound = (unsigned long long)args->width * args->height * EMBED_SIZEOF(Color);
    }
    else
    {
        bound = EMBED_CALL(reddo2d_png.bound, Reddo2dPngCfg, .width = args->width, .height = args->height);
    }
    return (bound == 0ULL) ? 0ULL : (bound + SINK_AROUND);
}

const char *reddo2d_export_sink_extension(const Reddo2dExportSinkCfg *args)
{
    static const char *const s_extensions[REDDO2D_FORMATS] = {".json", ".skel", ".gif", ".png", ".png",
                                                              ".webp", ".webp", ".psd", ".jpg", ".avi",
                                                              ".mov",  ".webm", ".mp4", ".html"};
    const unsigned int format = args->settings_read->format;
    return s_extensions[(format < REDDO2D_FORMATS) ? format : REDDO2D_FORMAT_PNG];
}

unsigned int export_sink_grown(Reddo2dExportSink *sink, const unsigned char *data, unsigned long long bytes)
{
    const int written = (sink->at == 0ULL) ? platform_file_written(sink->path, data, bytes)
                                           : platform_file_written_at(sink->path, sink->at, data, bytes);
    sink->at += bytes;
    return written ? REDDO2D_READ : REDDO2D_UNWRITTEN;
}

unsigned int reddo2d_export_sink_opened(const Reddo2dExportSinkCfg *args)
{
    Reddo2dExportSink *const sink = args->sink;
    const Reddo2dExportSettings *const settings = args->settings_read;
    *sink = (Reddo2dExportSink){.settings = settings,
                                .width = args->width,
                                .height = args->height,
                                .frames = args->frames,
                                .sizes = args->sizes,
                                .sounds = args->sounds,
                                .track = REDDO2D_FORMAT_VIDEO(settings->format) ? args->track : EMBED_NULL,
                                .sound_room = args->sound_room,
                                .names = args->names};
    if (!EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = sink->path, .src = args->path, .cap = REDDO2D_ART_PATH))
    {
        return REDDO2D_TEXT_LONG;
    }
    if (settings->format == REDDO2D_FORMAT_WEBM)
    {
        return export_webm_opened(args);
    }
    if (settings->format == REDDO2D_FORMAT_MP4)
    {
        return export_mp4_opened(args);
    }
    unsigned char head[SINK_HEAD_BYTES] = {0u};
    unsigned long long size = 0ULL;
    unsigned int answer = GIF_WRITTEN;
    if (settings->format == REDDO2D_FORMAT_GIF)
    {
        answer =
            EMBED_CALL(formats_gif.head, GifCfg, .width = args->width, .height = args->height,
                       .forever = settings->forever != 0u, .out = head, .room = EMBED_SIZEOF(head), .size_out = &size);
    }
    else if (sink_video(settings))
    {
        // the head of a video goes over these bytes at the close
        const unsigned long long sound = sink_ac3(sink)                ? AVI_AC3_HEAD_BYTES
                                         : (sink->track != EMBED_NULL) ? AVI_SOUND_HEAD_BYTES
                                                                       : 0ULL;
        size = (settings->format == REDDO2D_FORMAT_AVI) ? (AVI_HEAD_BYTES + sound) : MOV_HEAD_BYTES;
    }
    else if (settings->format == REDDO2D_FORMAT_AWEBP)
    {
        // the head has the bytes of all the frames, and goes over these bytes at the close
        size = WEBP_HEAD_BYTES;
    }
    if (settings->format == REDDO2D_FORMAT_PSD)
    {
        // the head goes over these bytes at the close, and each record goes to its place with its layer
        const unsigned long long start =
            EMBED_CALL(formats_psd.start, PsdCfg, .layers = args->frames, .names = args->names);
        const unsigned int written =
            (start != 0ULL) ? export_sink_grown(sink, head, PSD_HEAD_BYTES) : REDDO2D_TOO_LARGE;
        sink->at = start;
        return written;
    }
    if (answer != GIF_WRITTEN)
    {
        return REDDO2D_RANGE;
    }
    unsigned int begun = sink_mpeg4(settings) ? export_mpeg4_opened(args) : REDDO2D_READ;
    begun = ((begun == REDDO2D_READ) && sink_ac3(sink)) ? export_ac3_opened(args) : begun;
    return ((begun == REDDO2D_READ) && (size != 0ULL)) ? export_sink_grown(sink, head, size) : begun;
}

// The delay of a frame that stays for `times` frames, in `parts` of a second. Each frame ends at the part near its own
// time. Thus the next delay takes the parts that one delay leaves out
static unsigned int sink_delay(Reddo2dExportSink *sink, unsigned int times, double parts, unsigned int most)
{
    // the frames of an export are far inside a double
    sink->passed += times;
    const double next = (double)sink->passed * (parts / sink->settings->fps);
    const long long end = arith_round_whole(next);
    // the times of an export only grow
    const unsigned long long delay = (unsigned long long)end - sink->shown;
    sink->shown = (unsigned long long)end;
    // the lesser of the two fits an unsigned int
    return (unsigned int)((delay > most) ? most : delay);
}

// The frame of a GIF put into `out`. Its colors go into `shown` where that is not EMBED_NULL
static unsigned int sink_gif_put(const Reddo2dExportSinkCfg *args, unsigned int delay, Raster *shown,
                                 unsigned long long *size)
{
    const Reddo2dExportSettings *const settings = args->sink->settings;
    const unsigned int ground = (settings->transparent == 0u)      ? GIF_GROUND_FULL
                                : (settings->has_background != 0u) ? GIF_GROUND_MATTE
                                                                   : GIF_GROUND_EMPTY;
    const Color color = (settings->has_background != 0u) ? (settings->background | 0xff000000u) : SINK_GROUND;
    return EMBED_CALL(
        formats_gif.frame, GifCfg, .width = args->raster->width, .height = args->raster->height, .raster = args->raster,
        .shown = shown, .colors = sink_whole(settings->colors, GIF_COLORS_MIN, GIF_COLORS_MAX),
        .color_dither = sink_dither(settings->color_dither),
        .alpha_threshold = sink_whole(settings->alpha_threshold, 0u, 255u),
        .alpha_dither = sink_dither(settings->alpha_dither), .alpha_type = settings->alpha_dither_type,
        .alpha_option = settings->alpha_dither_option, .quality = sink_whole(settings->quality, 1u, GIF_QUALITY_MOST),
        .ground_kind = ground, .ground = color, .delay = delay, .out = args->out, .room = args->room, .size_out = size,
        .owner = args->owner);
}

// each pixel of `raster` as a straight color
static void sink_straightened(Raster *raster)
{
    // both sides of a raster widen to a size
    const embed_word pixels = (embed_word)raster->width * raster->height;
    for (embed_word at = 0u; at < pixels; at += 1u)
    {
        raster->pixels[at] = raster_straight(raster->pixels[at]);
    }
}

// each pixel of `raster` over the ground of a format with no alpha
static void sink_grounded(Raster *raster)
{
    // both sides of a raster widen to a size
    const embed_word pixels = (embed_word)raster->width * raster->height;
    for (embed_word at = 0u; at < pixels; at += 1u)
    {
        // no channel is above its alpha, and thus the white under it adds up to a byte
        const unsigned int rest = 255u - ALPHA_OF(raster->pixels[at]);
        raster->pixels[at] += rest * 0x01010101u;
    }
}

// 1 where the frames of `settings` are AV1, which has no alpha
static int sink_coded(const Reddo2dExportSettings *settings)
{
    return (settings->format == REDDO2D_FORMAT_MP4) ||
           ((settings->format == REDDO2D_FORMAT_WEBM) && (settings->encoding == REDDO2D_ENCODING_AV1));
}

// The frame of `args` encoded into its room at `from`, with its bytes into `size`. The colors of a raster with an alpha
// lose it first, as a PNG and a raw frame hold straight colors
static unsigned int sink_encoded(const Reddo2dExportSinkCfg *args, unsigned int from, unsigned long long *size)
{
    const Reddo2dExportSettings *const settings = args->sink->settings;
    Raster *const raster = args->raster;
    unsigned char *const out = args->out + from;
    const unsigned long long room = args->room - from;
    if (sink_jpeg(settings))
    {
        const unsigned int answer =
            EMBED_CALL(formats_jpeg_write.written, JpegWriteCfg, .width = raster->width, .height = raster->height,
                       .raster = raster, .quality = sink_whole(settings->quality, 1u, JPEG_WRITE_BEST),
                       .ground = SINK_GROUND, .out = out, .room = room, .size_out = size);
        return (answer == JPEG_WRITTEN) ? REDDO2D_READ : REDDO2D_RANGE;
    }
    sink_straightened(raster);
    const int video = settings->format == REDDO2D_FORMAT_WEBM;
    if (sink_webp(settings) || video)
    {
        // only a preview of a WebM comes here
        return sink_webp_answer(EMBED_CALL(formats_webp.written, WebpCfg, .width = raster->width,
                                           .height = raster->height, .raster = raster, .effort = sink_effort(settings),
                                           .lossy = video || (settings->lossless == 0u),
                                           .quality = sink_whole(settings->quality, 0u, WEBP_QUALITY_MOST), .out = out,
                                           .room = room, .size_out = size, .owner = args->owner));
    }
    if (sink_prores(settings))
    {
        const unsigned int answer = EMBED_CALL(formats_prores.frame, ProresCfg, .raster = raster, .shown = args->shown,
                                               .quality = sink_whole(settings->quality, 0u, PRORES_QUALITY_MOST),
                                               .out = out, .room = room, .size_out = size, .owner = args->owner);
        return (answer == PRORES_WRITTEN) ? REDDO2D_READ : (answer == PRORES_NO_CELL) ? REDDO2D_NO_CELL : REDDO2D_RANGE;
    }
    if (!sink_raw(settings))
    {
        return EMBED_CALL(reddo2d_png.written, Reddo2dPngCfg, .width = raster->width, .height = raster->height,
                          .raster = raster, .out = out, .room = room, .size_out = size, .owner = args->owner,
                          .level = sink_level(settings));
    }
    const unsigned int answer =
        (settings->format == REDDO2D_FORMAT_AVI)
            ? EMBED_CALL(formats_avi.raw, AviCfg, .width = raster->width, .height = raster->height, .raster = raster,
                         .out = args->out, .room = args->room, .size_out = size)
            : EMBED_CALL(formats_mov.raw, MovCfg, .width = raster->width, .height = raster->height, .raster = raster,
                         .out = args->out, .room = args->room, .size_out = size);
    return (answer == AVI_WRITTEN) ? REDDO2D_READ : REDDO2D_RANGE;
}

unsigned int export_sink_mixed(const Reddo2dExportSink *sink, unsigned int frame, embed_i16 *samples)
{
    const Reddo2dExportSinkCfg from = {.settings_read = sink->settings, .count = frame};
    const Reddo2dExportSinkCfg to = {.settings_read = sink->settings, .count = frame + 1u};
    // a frame lasts a second at most, and its samples fit the room
    const unsigned int count = (unsigned int)(reddo2d_export_sink.samples(&to) - reddo2d_export_sink.samples(&from));
    EMBED_CALL(reddo2d_soundtrack.mixed, Reddo2dSoundtrackCfg, .track = sink->track, .out = samples, .count = count);
    return count;
}

// The sound of the frame `frame` of the video `sink` taken from its track and put after the frame, with its bytes at
// `sounds`. An AVI has it in a chunk, as PCM or as AC-3
static unsigned int sink_sound_put(Reddo2dExportSink *sink, unsigned int frame)
{
    if (sink_ac3(sink))
    {
        return export_ac3_put(sink, frame);
    }
    const int chunked = sink->settings->format == REDDO2D_FORMAT_AVI;
    // the samples start 16 bytes into the room, and thus lie at a multiple of their size
    unsigned char *const samples = sink->sound_room + 16u;
    const unsigned int count = export_sink_mixed(sink, frame, (embed_i16 *)(void *)samples);
    sink->sounds[frame] = count * AVI_SOUND_STEP;
    if (!chunked)
    {
        return export_sink_grown(sink, samples, sink->sounds[frame]);
    }
    unsigned long long size = 0ULL;
    const unsigned int put = EMBED_CALL(formats_avi.frame, AviCfg, .bytes = sink->sounds[frame], .sound = 1,
                                        .out = samples - AVI_CHUNK_BYTES,
                                        .room = REDDO2D_EXPORT_SOUND_BYTES - 16u + AVI_CHUNK_BYTES, .size_out = &size);
    return (put == AVI_WRITTEN) ? export_sink_grown(sink, samples - AVI_CHUNK_BYTES, size) : REDDO2D_TOO_LARGE;
}

// The frame of a video put `times` times, with its bytes at `sizes`. The sound of each time follows it
static unsigned int sink_video_put(const Reddo2dExportSinkCfg *args)
{
    Reddo2dExportSink *const sink = args->sink;
    const int chunked = sink->settings->format == REDDO2D_FORMAT_AVI;
    const int coded = sink_mpeg4(sink->settings);
    const unsigned int from = chunked ? AVI_CHUNK_BYTES : 0u;
    unsigned long long data = 0ULL;
    unsigned long long size = 0ULL;
    unsigned int answer = REDDO2D_READ;
    if (coded)
    {
        sink_grounded(args->raster);
    }
    for (unsigned int time = 0u; (answer == REDDO2D_READ) && (time < args->times); time += 1u)
    {
        // a frame that stands alone has the same bytes at each of its times
        if (coded || (time == 0u))
        {
            answer = coded ? export_mpeg4_put(args, time, from, &data) : sink_encoded(args, from, &data);
            size = data;
        }
        if ((answer == REDDO2D_READ) && chunked && (coded || (time == 0u)))
        {
            // the bytes of a frame of 16384 by 16384 pixels fit an unsigned int
            answer = (EMBED_CALL(formats_avi.frame, AviCfg, .encoding = sink_avi_code(sink->settings),
                                 .bytes = (unsigned int)data, .out = args->out, .room = args->room,
                                 .size_out = &size) == AVI_WRITTEN)
                         ? REDDO2D_READ
                         : REDDO2D_TOO_LARGE;
        }
        // as above, the bytes of a frame fit
        sink->sizes[sink->put + time] = (unsigned int)data;
        answer = (answer == REDDO2D_READ) ? export_sink_grown(sink, args->out, size) : answer;
        answer =
            ((answer == REDDO2D_READ) && (sink->track != EMBED_NULL)) ? sink_sound_put(sink, sink->put + time) : answer;
    }
    return answer;
}

// The frame of an animated PNG put, with the head of the file before the first one
static unsigned int sink_apng_put(const Reddo2dExportSinkCfg *args)
{
    Reddo2dExportSink *const sink = args->sink;
    unsigned long long bytes = 0ULL;
    unsigned int answer = sink_encoded(args, APNG_FRAME_BEFORE, &bytes);
    unsigned long long from = 0ULL;
    unsigned long long size = 0ULL;
    if ((answer == REDDO2D_READ) && (sink->put == 0u))
    {
        unsigned char head[APNG_HEAD_BYTES];
        answer =
            (EMBED_CALL(formats_apng.head, ApngCfg, .frames = sink->frames, .forever = sink->settings->forever != 0u,
                        .png = args->out + APNG_FRAME_BEFORE, .png_bytes = bytes, .out = head,
                        .room = EMBED_SIZEOF(head), .size_out = &size) == APNG_WRITTEN)
                ? export_sink_grown(sink, head, size)
                : REDDO2D_RANGE;
    }
    const unsigned int delay = sink_delay(sink, args->times, SINK_APNG_PARTS, APNG_DELAY_MAX);
    if (answer == REDDO2D_READ)
    {
        answer =
            (EMBED_CALL(formats_apng.frame, ApngCfg, .frame = sink->put, .delay = delay, .png_bytes = bytes,
                        .out = args->out, .room = args->room, .from_out = &from, .size_out = &size) == APNG_WRITTEN)
                ? export_sink_grown(sink, args->out + from, size)
                : REDDO2D_RANGE;
    }
    return answer;
}

// The frame of an animated WebP put
static unsigned int sink_awebp_put(const Reddo2dExportSinkCfg *args)
{
    Reddo2dExportSink *const sink = args->sink;
    unsigned long long size = 0ULL;
    sink_straightened(args->raster);
    const unsigned int delay = sink_delay(sink, args->times, SINK_APNG_PARTS, WEBP_DELAY_MAX);
    const unsigned int answer = sink_webp_answer(EMBED_CALL(
        formats_webp.frame, WebpCfg, .width = args->raster->width, .height = args->raster->height,
        .raster = args->raster, .effort = sink_effort(sink->settings), .lossy = sink->settings->lossless == 0u,
        .quality = sink_whole(sink->settings->quality, 0u, WEBP_QUALITY_MOST), .delay = delay, .out = args->out,
        .room = args->room, .size_out = &size, .owner = args->owner));
    return (answer == REDDO2D_READ) ? export_sink_grown(sink, args->out, size) : answer;
}

// the head of an animated WebP put over its room, which has the bytes of all the frames
static unsigned int sink_awebp_closed(const Reddo2dExportSink *sink)
{
    const Reddo2dExportSettings *const settings = sink->settings;
    unsigned char head[WEBP_HEAD_BYTES];
    unsigned long long size = 0ULL;
    const int clear = (settings->has_background == 0u) || (ALPHA_OF(settings->background) != 255u);
    const unsigned int answer = sink_webp_answer(
        EMBED_CALL(formats_webp.head, WebpCfg, .width = sink->width, .height = sink->height,
                   .forever = settings->forever != 0u, .alpha = clear, .bytes = sink->at - WEBP_HEAD_BYTES, .out = head,
                   .room = EMBED_SIZEOF(head), .size_out = &size));
    return ((answer == REDDO2D_READ) && !platform_file_written_at(sink->path, 0ULL, head, size)) ? REDDO2D_UNWRITTEN
                                                                                                 : answer;
}

// The layer of a PSD put, or its merged image
static unsigned int sink_psd_put(const Reddo2dExportSinkCfg *args)
{
    Reddo2dExportSink *const sink = args->sink;
    unsigned int sizes[PSD_CHANNELS] = {0u, 0u, 0u, 0u};
    unsigned long long size = 0ULL;
    PsdCfg psd = {.width = sink->width,
                  .height = sink->height,
                  .layers = sink->frames,
                  .names = sink->names,
                  .encoding = sink_layered(sink->settings),
                  .level = sink_level(sink->settings),
                  .layer = sink->put,
                  .name = args->name,
                  .blend = args->blend,
                  .shown = (args->hidden == 0u) ? 1u : 0u,
                  .sizes = sizes,
                  .raster = args->raster,
                  .out = args->out,
                  .room = args->room,
                  .size_out = &size};
    const unsigned long long merged = formats_psd.merged_bound(&psd);
    sink_straightened(args->raster);
    unsigned int answer = REDDO2D_READ;
    if (sink->merged == 0ULL)
    {
        answer = sink_psd_answer(formats_psd.merged(&psd));
        sink->merged = size;
    }
    if ((answer != REDDO2D_READ) || (args->merged != 0u))
    {
        return answer;
    }
    // the channels go first, as the record holds their bytes
    unsigned char *const record = args->out + merged;
    psd.out = record + PSD_RECORD_BYTES;
    psd.room = args->room - merged - PSD_RECORD_BYTES;
    answer = (sink->put < sink->frames) ? sink_psd_answer(formats_psd.layer(&psd)) : REDDO2D_RANGE;
    answer = (answer == REDDO2D_READ) ? export_sink_grown(sink, psd.out, size) : answer;
    sink->channels += size;
    psd.out = record;
    psd.room = PSD_RECORD_BYTES;
    answer = (answer == REDDO2D_READ) ? sink_psd_answer(formats_psd.record(&psd)) : answer;
    answer = ((answer == REDDO2D_READ) && !platform_file_written_at(sink->path, formats_psd.place(&psd), record, size))
                 ? REDDO2D_UNWRITTEN
                 : answer;
    sink->put += 1u;
    return answer;
}

// the end of a PSD, its merged image and its head
static unsigned int sink_psd_closed(const Reddo2dExportSinkCfg *args)
{
    Reddo2dExportSink *const sink = args->sink;
    unsigned char end[SINK_HEAD_BYTES];
    unsigned long long size = 0ULL;
    PsdCfg psd = {.width = sink->width,
                  .height = sink->height,
                  .layers = sink->frames,
                  .names = sink->names,
                  .bytes = sink->channels,
                  .out = end,
                  .room = EMBED_SIZEOF(end),
                  .size_out = &size};
    unsigned int answer = sink_psd_answer(formats_psd.end(&psd));
    answer = (answer == REDDO2D_READ) ? export_sink_grown(sink, end, size) : answer;
    answer = (answer == REDDO2D_READ) ? export_sink_grown(sink, args->out, sink->merged) : answer;
    answer = (answer == REDDO2D_READ) ? sink_psd_answer(formats_psd.head(&psd)) : answer;
    return ((answer == REDDO2D_READ) && !platform_file_written_at(sink->path, 0ULL, end, size)) ? REDDO2D_UNWRITTEN
                                                                                                : answer;
}

unsigned int reddo2d_export_sink_put(const Reddo2dExportSinkCfg *args)
{
    Reddo2dExportSink *const sink = args->sink;
    const unsigned int format = sink->settings->format;
    unsigned long long size = 0ULL;
    unsigned int answer = REDDO2D_READ;
    if (format == REDDO2D_FORMAT_GIF)
    {
        const unsigned int delay = sink_delay(sink, args->times, SINK_GIF_PARTS, GIF_DELAY_MAX);
        const unsigned int written = sink_gif_put(args, delay, EMBED_NULL, &size);
        answer = (written == GIF_WRITTEN)   ? export_sink_grown(sink, args->out, size)
                 : (written == GIF_NO_CELL) ? REDDO2D_NO_CELL
                                            : REDDO2D_RANGE;
        sink->put += 1u;
        return answer;
    }
    if (format == REDDO2D_FORMAT_APNG)
    {
        // the frames of an APNG stay as long as their delay, and each counts once
        answer = sink_apng_put(args);
        sink->put += 1u;
        return answer;
    }
    if (format == REDDO2D_FORMAT_AWEBP)
    {
        answer = sink_awebp_put(args);
        sink->put += 1u;
        return answer;
    }
    if (format == REDDO2D_FORMAT_WEBM)
    {
        if (sink_coded(sink->settings))
        {
            sink_grounded(args->raster);
        }
        else
        {
            sink_straightened(args->raster);
        }
        answer = export_webm_put(args);
        sink->put += args->times;
        return answer;
    }
    if (format == REDDO2D_FORMAT_MP4)
    {
        sink_grounded(args->raster);
        answer = export_mp4_put(args);
        sink->put += args->times;
        return answer;
    }
    if ((format == REDDO2D_FORMAT_AVI) || (format == REDDO2D_FORMAT_MOV))
    {
        answer = sink_video_put(args);
        sink->put += args->times;
        return answer;
    }
    if (format == REDDO2D_FORMAT_PSD)
    {
        return sink_psd_put(args);
    }
    answer = sink_encoded(args, 0u, &size);
    sink->put += 1u;
    return (answer == REDDO2D_READ) ? export_sink_grown(sink, args->out, size) : answer;
}

unsigned int reddo2d_export_sink_measured(const Reddo2dExportSinkCfg *args)
{
    const Reddo2dExportSettings *const settings = args->settings_read;
    Raster *const raster = args->raster;
    Reddo2dExportSink sink = {.settings = settings, .width = raster->width, .height = raster->height, .frames = 1u};
    Reddo2dExportSinkCfg frame = *args;
    frame.sink = &sink;
    // the colors that a reader makes go over those of the frame, where its encoder gives them
    frame.shown = raster;
    if (settings->format == REDDO2D_FORMAT_GIF)
    {
        const unsigned int written = sink_gif_put(&frame, 1u, raster, args->size_out);
        return (written == GIF_WRITTEN) ? REDDO2D_READ : ((written == GIF_NO_CELL) ? REDDO2D_NO_CELL : REDDO2D_RANGE);
    }
    if (sink_coded(settings) || sink_mpeg4(settings))
    {
        // the frame is opaque with the loss of its colors, and most frames of a video take about an eighth of a whole
        // one
        sink_grounded(raster);
        const unsigned int coded = sink_mpeg4(settings) ? export_mpeg4_shown(&frame) : export_coded_shown(&frame);
        *args->size_out = (*args->size_out / 8ULL) + 1ULL;
        return coded;
    }
    // both sides of a raster widen to a size
    const embed_word pixels = (embed_word)raster->width * raster->height;
    unsigned int answer = REDDO2D_READ;
    if (settings->format == REDDO2D_FORMAT_PSD)
    {
        sink_straightened(raster);
        unsigned int sizes[PSD_CHANNELS] = {0u, 0u, 0u, 0u};
        answer = sink_psd_answer(EMBED_CALL(formats_psd.layer, PsdCfg, .width = raster->width, .height = raster->height,
                                            .layers = 1u, .encoding = sink_layered(settings),
                                            .level = sink_level(settings), .sizes = sizes, .raster = raster,
                                            .out = args->out, .room = args->room, .size_out = args->size_out));
    }
    else
    {
        answer = sink_encoded(&frame, 0u, args->size_out);
    }
    if ((answer == REDDO2D_READ) && sink_jpeg(settings))
    {
        // a JPEG has no alpha, and the loss of its colors shows
        const unsigned int read = EMBED_CALL(formats_jpeg.read, JpegCfg, .bytes = args->out, .size = *args->size_out,
                                             .raster = raster, .capacity = pixels, .width_max = raster->width,
                                             .height_max = raster->height, .owner = args->owner);
        return (read == JPEG_READ) ? REDDO2D_READ : ((read == JPEG_NO_CELL) ? REDDO2D_NO_CELL : REDDO2D_RANGE);
    }
    const int video = settings->format == REDDO2D_FORMAT_WEBM;
    if ((answer == REDDO2D_READ) && (video || (sink_webp(settings) && (settings->lossless == 0u))))
    {
        // the colors with their loss come back straight, with the alpha as it was
        const unsigned int read =
            EMBED_CALL(formats_webp.read, WebpCfg, .file = args->out, .file_bytes = *args->size_out, .picture = raster,
                       .capacity = pixels, .owner = args->owner);
        answer = sink_webp_answer(read);
        // most frames of a video have only what changed, and take about an eighth of a whole one
        *args->size_out = video ? ((*args->size_out / 8ULL) + 1ULL) : *args->size_out;
    }
    for (embed_word at = 0u; at < pixels; at += 1u)
    {
        raster->pixels[at] = raster_premultiplied(raster->pixels[at]);
    }
    return answer;
}

// the index and the head of an AVI, or the description and the head of a MOV, put in a cell of the owner
static unsigned int sink_video_closed(const Reddo2dExportSinkCfg *args)
{
    Reddo2dExportSink *const sink = args->sink;
    const Reddo2dExportSettings *const settings = sink->settings;
    const int chunked = settings->format == REDDO2D_FORMAT_AVI;
    const int sound = sink->track != EMBED_NULL;
    const unsigned int *const sounds = sound ? sink->sounds : EMBED_NULL;
    // the bytes of the end, and its bytes for each frame
    const unsigned long long whole_bytes = chunked ? AVI_CHUNK_BYTES : (sound ? MOV_SOUND_END_BYTES : MOV_END_BYTES);
    const unsigned long long each =
        chunked ? (AVI_INDEX_BYTES * (sound ? 2u : 1u)) : (sound ? MOV_SOUND_SIZE_BYTES : MOV_SIZE_BYTES);
    const Reddo2dExportMpeg4 *const mpeg4 = sink->mpeg4;
    const unsigned int keys_count = (mpeg4 != EMBED_NULL) ? mpeg4->keys_count : 0u;
    // the list of the key frames, and the setup of their video
    const unsigned long long coded =
        (keys_count != 0u) ? (MOV_KEYS_BYTES + MOV_SETUP_BYTES + ((unsigned long long)keys_count * MOV_KEY_BYTES))
                           : 0ULL;
    const unsigned long long room = whole_bytes + (each * sink->put) + coded;
    // an export has a bound on its frames, and 32 bytes for each fit a size
    unsigned char *const end = g_platform_guard->temporary_buf_alloc((embed_word)room, args->owner);
    if (end == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    unsigned char head[SINK_HEAD_BYTES];
    unsigned long long end_size = 0ULL;
    unsigned long long head_size = 0ULL;
    const unsigned int rate = export_sink_rate(settings);
    int whole = 0;
    if (chunked)
    {
        AviCfg avi = {.width = sink->width,
                      .height = sink->height,
                      .rate = rate,
                      .encoding = sink_avi_code(settings),
                      .keys = (keys_count != 0u) ? mpeg4->keys : EMBED_NULL,
                      .keys_count = keys_count,
                      .frames = sink->put,
                      .sizes = sink->sizes,
                      .sounds = sounds,
                      .sound_rate = REDDO2D_EXPORT_SOUND_RATE,
                      .sound_kind = sink_ac3(sink) ? AVI_SOUND_AC3 : AVI_SOUND_PCM,
                      // a byte has 8 bits, and the rate counts thousands of them
                      .sound_second = EXPORT_AC3_KBITS * 125u,
                      .out = end,
                      .room = room,
                      .size_out = &end_size};
        whole = formats_avi.end(&avi) == AVI_WRITTEN;
        avi.out = head;
        avi.room = EMBED_SIZEOF(head);
        avi.size_out = &head_size;
        whole = whole && (formats_avi.head(&avi) == AVI_WRITTEN);
    }
    else
    {
        MovCfg mov = {.width = sink->width,
                      .height = sink->height,
                      .rate = rate,
                      .encoding = (settings->encoding == REDDO2D_ENCODING_RAW)    ? MOV_RAW
                                  : (settings->encoding == REDDO2D_ENCODING_JPEG) ? MOV_JPEG
                                  : sink_prores(settings)                         ? MOV_PRORES
                                  : sink_mpeg4(settings)                          ? MOV_MPEG4
                                                                                  : MOV_PNG,
                      .keys = (keys_count != 0u) ? mpeg4->keys : EMBED_NULL,
                      .keys_count = keys_count,
                      .setup = (keys_count != 0u) ? mpeg4->setup : EMBED_NULL,
                      .setup_bytes = (keys_count != 0u) ? mpeg4->setup_bytes : 0u,
                      .forever = settings->forever != 0u,
                      .frames = sink->put,
                      .sizes = sink->sizes,
                      .sounds = sounds,
                      .sound_rate = REDDO2D_EXPORT_SOUND_RATE,
                      .out = end,
                      .room = room,
                      .size_out = &end_size};
        whole = formats_mov.end(&mov) == MOV_WRITTEN;
        mov.out = head;
        mov.room = EMBED_SIZEOF(head);
        mov.size_out = &head_size;
        whole = whole && (formats_mov.head(&mov) == MOV_WRITTEN);
    }
    unsigned int answer = whole ? export_sink_grown(sink, end, end_size) : REDDO2D_TOO_LARGE;
    answer = ((answer == REDDO2D_READ) && !platform_file_written_at(sink->path, 0ULL, head, head_size))
                 ? REDDO2D_UNWRITTEN
                 : answer;
    g_platform_guard->buf_release(end, args->owner);
    return answer;
}

void reddo2d_export_sink_ended(const Reddo2dExportSinkCfg *args)
{
    if (args->sink->webm != EMBED_NULL)
    {
        g_platform_guard->buf_release(args->sink->webm, args->owner);
        args->sink->webm = EMBED_NULL;
    }
    if (args->sink->mp4 != EMBED_NULL)
    {
        g_platform_guard->buf_release(args->sink->mp4, args->owner);
        args->sink->mp4 = EMBED_NULL;
    }
    if (args->sink->mpeg4 != EMBED_NULL)
    {
        g_platform_guard->buf_release(args->sink->mpeg4, args->owner);
        args->sink->mpeg4 = EMBED_NULL;
    }
    if (args->sink->ac3 != EMBED_NULL)
    {
        g_platform_guard->buf_release(args->sink->ac3, args->owner);
        args->sink->ac3 = EMBED_NULL;
    }
}

unsigned int reddo2d_export_sink_closed(const Reddo2dExportSinkCfg *args)
{
    Reddo2dExportSink *const sink = args->sink;
    const unsigned int format = sink->settings->format;
    unsigned char end[APNG_END_BYTES];
    unsigned long long size = 0ULL;
    if ((format == REDDO2D_FORMAT_AVI) || (format == REDDO2D_FORMAT_MOV))
    {
        const unsigned int answer = sink_video_closed(args);
        reddo2d_export_sink_ended(args);
        return answer;
    }
    if ((format == REDDO2D_FORMAT_WEBM) || (format == REDDO2D_FORMAT_MP4))
    {
        const unsigned int answer =
            (format == REDDO2D_FORMAT_WEBM) ? export_webm_closed(args) : export_mp4_closed(args);
        reddo2d_export_sink_ended(args);
        return answer;
    }
    if (format == REDDO2D_FORMAT_PSD)
    {
        return sink_psd_closed(args);
    }
    if (format == REDDO2D_FORMAT_AWEBP)
    {
        return sink_awebp_closed(sink);
    }
    if (format == REDDO2D_FORMAT_GIF)
    {
        (void)EMBED_CALL(formats_gif.end, GifCfg, .out = end, .room = EMBED_SIZEOF(end), .size_out = &size);
    }
    else if (format == REDDO2D_FORMAT_APNG)
    {
        (void)EMBED_CALL(formats_apng.end, ApngCfg, .out = end, .room = EMBED_SIZEOF(end), .size_out = &size);
    }
    return (size != 0ULL) ? export_sink_grown(sink, end, size) : REDDO2D_READ;
}

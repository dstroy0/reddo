// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// export_webm.c: the WebM file of an export. The colors go through one video of VP8. An alpha goes through a second one
// at a better quality. The colors can go through a video of AV1 too, which has no alpha. The sound of each frame goes
// through a stream of Vorbis.
//
// A cluster begins at each key frame, and there is a key frame each five seconds. The bytes of a cluster go into its
// head when the next one begins. The head of the file goes into its place at the close (webm.h)
#include "export_sink_internal.h"

#include "formats/av1/av1.h"
#include "formats/ogg/vorbis_write.h"
#include "formats/vp8/vp8.h"
#include "formats/webm/webm.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform_pool.h"

// the milliseconds between two key frames at least, and the most time of a cluster with no key frame
#define WEBM_KEY_TIME 5000ULL
#define WEBM_LONG_TIME 30000ULL
#define WEBM_SECOND 1000ULL
// the quality of the sound
#define WEBM_SOUND_QUALITY 6u
// the cells inside the cell of a file start at multiples of this
#define WEBM_ALIGNED 16ULL

// The writers of a WebM file. `color` and `alpha` are the two videos, and `sound` the stream, each EMBED_NULL where the
// file has none. `coded` has the setup of a video of AV1, whose `coded_bytes` are 0 for VP8.
//
// `cluster` is the place of the open cluster in the file, and `start` its time. `last` is the time of the last frame,
// and `key` that of the last key frame. `sounded` is the time of the next packet of sound. `cues` has the `cues_count`
// key frames so far
struct Reddo2dExportWebm
{
    void *color;
    void *alpha;
    void *sound;
    unsigned long long head;
    unsigned long long cluster;
    unsigned long long start;
    unsigned long long last;
    unsigned long long key;
    unsigned long long sounded;
    WebmCue *cues;
    unsigned int cues_count;
    unsigned int setup_bytes;
    unsigned int coded_bytes;
    unsigned char coded[AV1_SETUP];
    unsigned char setup[VORBIS_WRITE_HEAD + 1024u];
    unsigned char packet[WEBM_SOUND_BEFORE + VORBIS_WRITE_PACKET];
};

// `bytes` up to a place where a cell can start
static unsigned long long webm_aligned(unsigned long long bytes)
{
    return (bytes + WEBM_ALIGNED - 1ULL) & ~(WEBM_ALIGNED - 1ULL);
}

// the time of the frame `frame` of `sink` in milliseconds
static unsigned long long webm_time(const Reddo2dExportSink *sink, unsigned long long frame)
{
    const unsigned long long rate = export_sink_rate(sink->settings);
    return ((frame * WEBM_SECOND) + (rate / 2ULL)) / rate;
}

unsigned long long export_webm_room(unsigned int width, unsigned int height)
{
    const unsigned long long frame = EMBED_CALL(formats_vp8.bound, Vp8Cfg, .width = width, .height = height);
    const unsigned long long coded = EMBED_CALL(formats_av1.bound, Av1Cfg, .width = width, .height = height);
    const unsigned long long both = 2ULL * frame;
    // a side that VP8 refuses is one that a WebM file refuses too
    return (frame == 0ULL)
               ? 0ULL
               : (((both > coded) ? both : coded) + WEBM_FRAME_BEFORE + WEBM_ALPHA_BEFORE + WEBM_FRAME_AFTER);
}

// the Quality of `settings`, from 0 to 100
static unsigned int webm_quality(const Reddo2dExportSettings *settings)
{
    const double given = (settings->quality < 0.0) ? 0.0 : settings->quality;
    return (given < (double)VP8_QUALITY_MOST) ? (unsigned int)(given + 0.5) : VP8_QUALITY_MOST;
}

// the Compression of `settings` as an effort, from 0 to 6
static unsigned int webm_effort(const Reddo2dExportSettings *settings)
{
    const double effort = (settings->compression < 0.0) ? 0.0 : settings->compression;
    return (effort < (double)VP8_EFFORT_MOST) ? (unsigned int)(effort + 0.5) : VP8_EFFORT_MOST;
}
_Static_assert((AV1_QUALITY_MOST == VP8_QUALITY_MOST) && (AV1_EFFORT_MOST == VP8_EFFORT_MOST),
               "export_webm.c: both encodings must take the same Quality and Compression");

// a video of AV1 of the sides of `sink` begun in `cell`: 1 where it begins
static int webm_coded_begun(const Reddo2dExportSink *sink, void *cell)
{
    return EMBED_CALL(formats_av1.video_begun, Av1Cfg, .video = cell, .width = sink->width, .height = sink->height,
                      .rate = export_sink_rate(sink->settings), .quality = webm_quality(sink->settings),
                      .effort = webm_effort(sink->settings)) == AV1_WRITTEN;
}

unsigned int export_webm_shown(const Reddo2dExportSinkCfg *args)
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
        webm_coded_begun(args->sink, cell) &&
        (EMBED_CALL(formats_av1.video_frame, Av1Cfg, .video = cell, .raster = raster, .shown = raster, .key = 1u,
                    .out = args->out, .room = args->room, .size_out = args->size_out) == AV1_WRITTEN);
    g_platform_guard->buf_release(cell, args->owner);
    return put ? REDDO2D_READ : REDDO2D_RANGE;
}

// the head of the file of `sink`, whose size is `file_bytes` with the cues at `cues_place`, into its place
static unsigned int webm_head_put(const Reddo2dExportSink *sink, unsigned long long file_bytes,
                                  unsigned long long cues_place, const CellOwner *owner)
{
    const struct Reddo2dExportWebm *const webm = sink->webm;
    unsigned char *const head = g_platform_guard->temporary_buf_alloc((embed_word)webm->head, owner);
    if (head == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    unsigned long long size = 0ULL;
    const int sounds = webm->sound != EMBED_NULL;
    int whole = EMBED_CALL(formats_webm.head, WebmCfg, .width = sink->width, .height = sink->height,
                           .alpha = (webm->alpha != EMBED_NULL) ? 1u : 0u, .time = webm_time(sink, sink->put),
                           .file_bytes = file_bytes, .cues_place = cues_place,
                           .sound_rate = sounds ? REDDO2D_EXPORT_SOUND_RATE : 0u, .channels = AUDIO_CHANNELS,
                           .setup = webm->setup, .setup_bytes = webm->setup_bytes, .coded = webm->coded,
                           .coded_bytes = webm->coded_bytes, .out = head, .room = webm->head,
                           .size_out = &size) == WEBM_WRITTEN;
    whole = whole && platform_file_written_at(sink->path, 0ULL, head, size);
    g_platform_guard->buf_release(head, owner);
    return whole ? REDDO2D_READ : REDDO2D_UNWRITTEN;
}

// the stream of sound begun, with its head packets as the file has them
static int webm_sound_begun(struct Reddo2dExportWebm *webm)
{
    unsigned int packets[3] = {0u, 0u, 0u};
    unsigned long long size = 0ULL;
    // the packets go into the room of a packet first
    const int begun =
        EMBED_CALL(formats_vorbis_write.begun, VorbisWriteCfg, .cell = webm->sound, .rate = REDDO2D_EXPORT_SOUND_RATE,
                   .channels = AUDIO_CHANNELS, .quality = WEBM_SOUND_QUALITY, .packets = packets, .out = webm->packet,
                   .room = VORBIS_WRITE_HEAD, .size_out = &size) == VORBIS_WRITTEN;
    const int joined =
        begun && (EMBED_CALL(formats_webm.setup, WebmCfg, .setup = webm->packet, .packets = packets, .out = webm->setup,
                             .room = EMBED_SIZEOF(webm->setup), .size_out = &size) == WEBM_WRITTEN);
    // the head packets fit the room of the setup
    webm->setup_bytes = joined ? (unsigned int)size : 0u;
    return joined;
}

unsigned int export_webm_opened(const Reddo2dExportSinkCfg *args)
{
    Reddo2dExportSink *const sink = args->sink;
    const Reddo2dExportSettings *const settings = sink->settings;
    const int coded = settings->encoding == REDDO2D_ENCODING_AV1;
    // a video of AV1 has no alpha
    const int clear = !coded && ((settings->has_background == 0u) || (ALPHA_OF(settings->background) != 255u));
    const Vp8Cfg sides = {.width = sink->width, .height = sink->height};
    const unsigned long long video =
        webm_aligned(coded ? EMBED_CALL(formats_av1.video_bytes, Av1Cfg, .width = sink->width, .height = sink->height)
                           : formats_vp8.video_bytes(&sides));
    const unsigned long long sound =
        (sink->track != EMBED_NULL)
            ? webm_aligned(EMBED_CALL(formats_vorbis_write.bytes, VorbisWriteCfg, .channels = AUDIO_CHANNELS))
            : 0ULL;
    if ((video == 0ULL) || (formats_vp8.video_bytes(&sides) == 0ULL))
    {
        return REDDO2D_RANGE;
    }
    const unsigned long long state = webm_aligned(EMBED_SIZEOF(struct Reddo2dExportWebm));
    const unsigned long long cues = ((unsigned long long)sink->frames + 1ULL) * EMBED_SIZEOF(WebmCue);
    // a side is at most 16383 and the frames are 2^20 at most, and thus the bytes fit a size
    const embed_word whole = (embed_word)(state + webm_aligned(cues) + (video * (clear ? 2ULL : 1ULL)) + sound);
    unsigned char *const cell = g_platform_guard->temporary_buf_alloc(whole, args->owner);
    if (cell == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    // the cell starts at a multiple of the widest type, and each part of it does so too
    struct Reddo2dExportWebm *const webm = (struct Reddo2dExportWebm *)(void *)cell;
    *webm = (struct Reddo2dExportWebm){.cues = (WebmCue *)(void *)(cell + state)};
    sink->webm = webm;
    unsigned char *const videos = cell + state + webm_aligned(cues);
    webm->color = videos;
    webm->alpha = clear ? (videos + video) : EMBED_NULL;
    webm->sound = (sound != 0ULL) ? (videos + (video * (clear ? 2ULL : 1ULL))) : EMBED_NULL;
    // the quality of the alpha is half of the way to the best one
    const unsigned int quality = webm_quality(settings);
    Vp8Cfg begun = {.video = webm->color,
                    .width = sink->width,
                    .height = sink->height,
                    .quality = quality,
                    .effort = webm_effort(settings)};
    int begins = coded ? webm_coded_begun(sink, webm->color) : (formats_vp8.video_begun(&begun) == VP8_WRITTEN);
    begun.video = webm->alpha;
    begun.quality = (quality + VP8_QUALITY_MOST) / 2u;
    begins = begins && (!clear || (formats_vp8.video_begun(&begun) == VP8_WRITTEN));
    begins = begins && ((webm->sound == EMBED_NULL) || webm_sound_begun(webm));
    unsigned long long setup = 0ULL;
    begins = begins && (!coded || (EMBED_CALL(formats_av1.setup, Av1Cfg, .video = webm->color, .out = webm->coded,
                                              .room = AV1_SETUP, .size_out = &setup) == AV1_WRITTEN));
    // the setup is at most AV1_SETUP bytes
    webm->coded_bytes = (unsigned int)setup;
    if (!begins)
    {
        return REDDO2D_RANGE;
    }
    const WebmCfg head = {.width = sink->width,
                          .height = sink->height,
                          .alpha = clear ? 1u : 0u,
                          .sound_rate = (webm->sound != EMBED_NULL) ? REDDO2D_EXPORT_SOUND_RATE : 0u,
                          .channels = AUDIO_CHANNELS,
                          .setup_bytes = webm->setup_bytes,
                          .coded = webm->coded,
                          .coded_bytes = webm->coded_bytes};
    webm->head = formats_webm.head_bytes(&head);
    // the bytes of the packet are zeros of a new cell or a head packet, and the head goes over them at the close
    return (webm->head <= EMBED_SIZEOF(webm->packet)) ? export_sink_grown(sink, webm->packet, webm->head)
                                                      : REDDO2D_TOO_LARGE;
}

// the bytes of the open cluster of `sink` put into its head, where one is open
static unsigned int webm_cluster_ended(const Reddo2dExportSink *sink)
{
    const struct Reddo2dExportWebm *const webm = sink->webm;
    if (webm->cluster == 0ULL)
    {
        return REDDO2D_READ;
    }
    unsigned char head[WEBM_CLUSTER_BYTES];
    unsigned long long size = 0ULL;
    (void)EMBED_CALL(formats_webm.cluster, WebmCfg, .time = webm->start,
                     .bytes = sink->at - webm->cluster - WEBM_CLUSTER_BYTES, .out = head, .room = EMBED_SIZEOF(head),
                     .size_out = &size);
    return platform_file_written_at(sink->path, webm->cluster, head, size) ? REDDO2D_READ : REDDO2D_UNWRITTEN;
}

// A new cluster for a part at `time`, where `begins` is 1 or the open one gets too long. It starts at the next sound
// where that lies before the part
static unsigned int webm_cluster_begun(Reddo2dExportSink *sink, unsigned long long time, int begins)
{
    struct Reddo2dExportWebm *const webm = sink->webm;
    if (!begins && ((time - webm->start) <= WEBM_LONG_TIME))
    {
        return REDDO2D_READ;
    }
    const unsigned int answer = webm_cluster_ended(sink);
    webm->cluster = sink->at;
    webm->start = ((webm->sound != EMBED_NULL) && (webm->sounded < time)) ? webm->sounded : time;
    static const unsigned char s_room[WEBM_CLUSTER_BYTES] = {0u};
    return (answer == REDDO2D_READ) ? export_sink_grown(sink, s_room, WEBM_CLUSTER_BYTES) : answer;
}

// the packets of sound that are ready put into the file. `ends` is 1 where no more sound comes
static unsigned int webm_packets_put(Reddo2dExportSink *sink, int ends)
{
    struct Reddo2dExportWebm *const webm = sink->webm;
    unsigned int answer = REDDO2D_READ;
    unsigned int packed = VORBIS_WRITTEN;
    while ((answer == REDDO2D_READ) && (packed == VORBIS_WRITTEN))
    {
        unsigned long long first = 0ULL;
        unsigned long long size = 0ULL;
        packed = EMBED_CALL(formats_vorbis_write.packet, VorbisWriteCfg, .cell = webm->sound, .ends = ends,
                            .time_out = &first, .out = webm->packet + WEBM_SOUND_BEFORE, .room = VORBIS_WRITE_PACKET,
                            .size_out = &size);
        webm->sounded = ((first * WEBM_SECOND) + (REDDO2D_EXPORT_SOUND_RATE / 2u)) / REDDO2D_EXPORT_SOUND_RATE;
        if (packed != VORBIS_WRITTEN)
        {
            answer = (packed == VORBIS_WAITS) ? answer : REDDO2D_RANGE;
            continue;
        }
        answer = webm_cluster_begun(sink, webm->sounded, 0);
        const int put =
            EMBED_CALL(formats_webm.sound, WebmCfg, .bytes = size, .time = webm->sounded - webm->start,
                       .out = webm->packet, .room = EMBED_SIZEOF(webm->packet), .size_out = &size) == WEBM_WRITTEN;
        answer =
            (answer != REDDO2D_READ) ? answer : (put ? export_sink_grown(sink, webm->packet, size) : REDDO2D_RANGE);
    }
    return answer;
}

// the sound of the frame `frame` of `sink` put into its stream, with the packets that are ready after it
static unsigned int webm_sound_put(Reddo2dExportSink *sink, unsigned int frame)
{
    // the samples lie at a multiple of their size
    embed_i16 *const samples = (embed_i16 *)(void *)sink->sound_room;
    const unsigned int count = export_sink_mixed(sink, frame, samples);
    unsigned int answer = REDDO2D_READ;
    for (unsigned int from = 0u; (answer == REDDO2D_READ) && (from < count); from += VORBIS_WRITE_RUN)
    {
        const unsigned int run = ((count - from) < VORBIS_WRITE_RUN) ? (count - from) : VORBIS_WRITE_RUN;
        const int put =
            EMBED_CALL(formats_vorbis_write.put, VorbisWriteCfg, .cell = sink->webm->sound,
                       .samples = &samples[(embed_word)from * AUDIO_CHANNELS], .count = run) == VORBIS_WRITTEN;
        answer = put ? webm_packets_put(sink, 0) : REDDO2D_RANGE;
    }
    return answer;
}

// The frame of the bytes `sizes` put into the file at the time `now`, with its alpha and its sound. The frame is in the
// room of `args` already
static unsigned int webm_frame_put(const Reddo2dExportSinkCfg *args, unsigned long long now, int key,
                                   const unsigned long long *sizes)
{
    Reddo2dExportSink *const sink = args->sink;
    struct Reddo2dExportWebm *const webm = sink->webm;
    unsigned int answer = webm_cluster_begun(sink, now, key);
    if (key)
    {
        webm->cues[webm->cues_count] = (WebmCue){.time = now, .place = webm->cluster};
        webm->cues_count += 1u;
        webm->key = now;
    }
    unsigned long long size = 0ULL;
    // a key frame comes each five seconds, and thus the frame before lies less than that back
    const int put =
        EMBED_CALL(formats_webm.frame, WebmCfg, .bytes = sizes[0], .alpha_bytes = sizes[1], .key = key ? 1u : 0u,
                   .time = now - webm->start, .gone = key ? 0u : (unsigned int)(now - webm->last),
                   .lasts = webm_time(sink, (unsigned long long)sink->put + args->times) - now, .out = args->out,
                   .room = args->room, .size_out = &size) == WEBM_WRITTEN;
    webm->last = now;
    answer = (answer != REDDO2D_READ) ? answer : (put ? export_sink_grown(sink, args->out, size) : REDDO2D_RANGE);
    for (unsigned int time = 0u; (answer == REDDO2D_READ) && (webm->sound != EMBED_NULL) && (time < args->times);
         time += 1u)
    {
        answer = webm_sound_put(sink, sink->put + time);
    }
    return answer;
}

unsigned int export_webm_put(const Reddo2dExportSinkCfg *args)
{
    Reddo2dExportSink *const sink = args->sink;
    struct Reddo2dExportWebm *const webm = sink->webm;
    const unsigned long long now = webm_time(sink, sink->put);
    const int key = (webm->cues_count == 0u) || ((now - webm->key) >= WEBM_KEY_TIME);
    unsigned long long sizes[2] = {0ULL, 0ULL};
    // the colors first, and the alpha after them. The frame of the colors leaves each alpha as it is
    Vp8Cfg frame = {.video = webm->color,
                    .raster = args->raster,
                    .key = key ? 1u : 0u,
                    .out = args->out + WEBM_FRAME_BEFORE,
                    .room = args->room - WEBM_FRAME_BEFORE,
                    .size_out = &sizes[0],
                    .owner = args->owner};
    if (webm->coded_bytes != 0u)
    {
        const int whole = EMBED_CALL(formats_av1.video_frame, Av1Cfg, .video = webm->color, .raster = args->raster,
                                     .key = key ? 1u : 0u, .out = args->out + WEBM_FRAME_BEFORE,
                                     .room = args->room - WEBM_FRAME_BEFORE, .size_out = &sizes[0]) == AV1_WRITTEN;
        return whole ? webm_frame_put(args, now, key, sizes) : REDDO2D_RANGE;
    }
    unsigned int written = formats_vp8.video_frame(&frame);
    if ((written == VP8_WRITTEN) && (webm->alpha != EMBED_NULL))
    {
        const unsigned long long before = WEBM_FRAME_BEFORE + sizes[0] + WEBM_ALPHA_BEFORE;
        frame.video = webm->alpha;
        frame.mask = 1u;
        frame.out = args->out + before;
        frame.room = args->room - before;
        frame.size_out = &sizes[1];
        written = formats_vp8.video_frame(&frame);
    }
    if (written != VP8_WRITTEN)
    {
        return REDDO2D_RANGE;
    }
    return webm_frame_put(args, now, key, sizes);
}

unsigned int export_webm_closed(const Reddo2dExportSinkCfg *args)
{
    Reddo2dExportSink *const sink = args->sink;
    struct Reddo2dExportWebm *const webm = sink->webm;
    unsigned int answer = (webm->sound != EMBED_NULL) ? webm_packets_put(sink, 1) : REDDO2D_READ;
    answer = (answer == REDDO2D_READ) ? webm_cluster_ended(sink) : answer;
    const unsigned long long place = sink->at;
    const unsigned long long room = WEBM_CUES_BYTES + ((unsigned long long)webm->cues_count * WEBM_CUE_BYTES);
    // the cues are at most one for each frame, and their bytes fit a size
    unsigned char *const cues =
        (answer == REDDO2D_READ) ? g_platform_guard->temporary_buf_alloc((embed_word)room, args->owner) : EMBED_NULL;
    if (cues == EMBED_NULL)
    {
        return (answer == REDDO2D_READ) ? REDDO2D_NO_CELL : answer;
    }
    unsigned long long size = 0ULL;
    const int put = EMBED_CALL(formats_webm.cues, WebmCfg, .cues = webm->cues, .count = webm->cues_count, .out = cues,
                               .room = room, .size_out = &size) == WEBM_WRITTEN;
    answer = put ? export_sink_grown(sink, cues, size) : REDDO2D_RANGE;
    g_platform_guard->buf_release(cues, args->owner);
    return (answer == REDDO2D_READ) ? webm_head_put(sink, sink->at, place, args->owner) : answer;
}

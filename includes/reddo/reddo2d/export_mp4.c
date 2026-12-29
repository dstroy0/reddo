// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// export_mp4.c: the MP4 file of an export. Its frames go through one video of AV1, and its sound through FLAC, which
// loses nothing.
//
// The file starts with the room of its head. The frames follow, and each packet of sound goes after the frame that
// fills it. The head goes into its place at the close, with the size and the place of each of them (mp4.h)
#include "export_sink_internal.h"

#include "formats/av1/av1.h"
#include "formats/flac/flac.h"
#include "formats/mp4/mp4.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform_pool.h"

// the seconds between two key frames at least
#define MP4_KEY_SECONDS 5u
// the parts of the cell of a file start at multiples of this
#define MP4_ALIGNED 16ULL

// The writers of an MP4 file. `color` is the video, and `flac` the work of a packet of sound, EMBED_NULL where the file
// has none.
//
// `head` counts the bytes of the room of the head. `sizes`, `places` and `lasts` have the `frames` frames so far, and
// `keys` the numbers of the `keys_count` key frames. `key` is the time of the last one, in frames of the export.
// `packet_sizes` and `packet_places` have the `packets` packets. `pending` has the `waits` samples of the next one, and
// `samples` counts those of the packets before it
struct Reddo2dExportMp4
{
    void *color;
    void *flac;
    unsigned long long head;
    unsigned int *sizes;
    unsigned long long *places;
    unsigned int *lasts;
    unsigned int *keys;
    unsigned int *packet_sizes;
    unsigned long long *packet_places;
    unsigned long long samples;
    unsigned int frames;
    unsigned int keys_count;
    unsigned int key;
    unsigned int packets;
    unsigned int waits;
    unsigned int coded_bytes;
    unsigned char coded[AV1_SETUP];
    unsigned char packet[FLAC_FRAME];
    embed_i16 pending[FLAC_BLOCK * AUDIO_CHANNELS];
};

// `bytes` up to a place where a part of the cell can start
static unsigned long long mp4_aligned(unsigned long long bytes)
{
    return (bytes + MP4_ALIGNED - 1ULL) & ~(MP4_ALIGNED - 1ULL);
}

// the counts of the file of `sink`, each at its most, for the bytes of its head
static Mp4Cfg mp4_counts(const Reddo2dExportSink *sink)
{
    const Reddo2dExportSinkCfg all = {.settings_read = sink->settings, .count = sink->frames};
    const unsigned long long samples = (sink->track != EMBED_NULL) ? reddo2d_export_sink.samples(&all) : 0ULL;
    return (Mp4Cfg){.width = sink->width,
                    .height = sink->height,
                    .rate = export_sink_rate(sink->settings),
                    .frames = sink->frames,
                    .keys_count = (sink->frames / (MP4_KEY_SECONDS * export_sink_rate(sink->settings))) + 1u,
                    .setup_bytes = AV1_SETUP,
                    // the frames are 2^20 at most, and the packets are far fewer than 2^32
                    .packets = (unsigned int)((samples + FLAC_BLOCK - 1ULL) / FLAC_BLOCK),
                    .sound_setup_bytes = FLAC_SETUP};
}

unsigned int export_mp4_opened(const Reddo2dExportSinkCfg *args)
{
    Reddo2dExportSink *const sink = args->sink;
    const Mp4Cfg most = mp4_counts(sink);
    const unsigned long long video =
        EMBED_CALL(formats_av1.video_bytes, Av1Cfg, .width = sink->width, .height = sink->height);
    if ((video == 0ULL) || (sink->frames == 0u))
    {
        return REDDO2D_RANGE;
    }
    // the parts of the cell: the work, the video, that of the sound, and the tables, those of 64 bits first
    const unsigned long long state = mp4_aligned(EMBED_SIZEOF(struct Reddo2dExportMp4));
    const unsigned long long sound = (most.packets != 0u) ? mp4_aligned(FLAC_CELL) : 0ULL;
    const unsigned long long wide = ((unsigned long long)most.frames + most.packets) * EMBED_SIZEOF(unsigned long long);
    const unsigned long long narrow =
        ((2ULL * most.frames) + most.keys_count + most.packets) * EMBED_SIZEOF(unsigned int);
    // a side is at most 16384 and the frames are 2^20 at most, and thus the bytes fit a size
    const embed_word whole = (embed_word)(state + mp4_aligned(video) + sound + wide + narrow);
    unsigned char *const cell = g_platform_guard->temporary_buf_alloc(whole, args->owner);
    if (cell == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    // the cell starts at a multiple of the widest type, and each part of it does so too
    struct Reddo2dExportMp4 *const mp4 = (struct Reddo2dExportMp4 *)(void *)cell;
    *mp4 = (struct Reddo2dExportMp4){.color = cell + state, .head = formats_mp4.head_bytes(&most)};
    sink->mp4 = mp4;
    unsigned char *const after = cell + state + mp4_aligned(video);
    mp4->flac = (sound != 0ULL) ? after : EMBED_NULL;
    mp4->places = (unsigned long long *)(void *)(after + sound);
    mp4->packet_places = mp4->places + most.frames;
    mp4->sizes = (unsigned int *)(void *)(after + sound + wide);
    mp4->lasts = mp4->sizes + most.frames;
    mp4->keys = mp4->lasts + most.frames;
    mp4->packet_sizes = mp4->keys + most.keys_count;
    unsigned long long setup = 0ULL;
    const int begins = export_coded_begun(sink, mp4->color) &&
                       (EMBED_CALL(formats_av1.setup, Av1Cfg, .video = mp4->color, .out = mp4->coded, .room = AV1_SETUP,
                                   .size_out = &setup) == AV1_WRITTEN);
    if (!begins)
    {
        return REDDO2D_RANGE;
    }
    // the setup is at most AV1_SETUP bytes
    mp4->coded_bytes = (unsigned int)setup;
    // the file begins with a part of the room, and the first frame goes after all of it
    const unsigned int answer = export_sink_grown(sink, mp4->packet, MP4_ALIGNED);
    sink->at = mp4->head;
    return answer;
}

// the samples that wait put into the file as the next packet
static unsigned int mp4_packet_put(Reddo2dExportSink *sink)
{
    struct Reddo2dExportMp4 *const mp4 = sink->mp4;
    unsigned long long size = 0ULL;
    const int put = EMBED_CALL(formats_flac.frame, FlacCfg, .rate = REDDO2D_EXPORT_SOUND_RATE, .samples = mp4->pending,
                               .count = mp4->waits, .frame = mp4->packets, .cell = mp4->flac, .out = mp4->packet,
                               .room = EMBED_SIZEOF(mp4->packet), .size_out = &size) == FLAC_WRITTEN;
    if (!put)
    {
        return REDDO2D_RANGE;
    }
    // a packet is at most FLAC_FRAME bytes
    mp4->packet_sizes[mp4->packets] = (unsigned int)size;
    mp4->packet_places[mp4->packets] = sink->at;
    mp4->packets += 1u;
    mp4->samples += mp4->waits;
    mp4->waits = 0u;
    return export_sink_grown(sink, mp4->packet, size);
}

// the sound of the frame `frame` of `sink` put behind the samples that wait, with the packets that it fills
static unsigned int mp4_sound_put(Reddo2dExportSink *sink, unsigned int frame)
{
    struct Reddo2dExportMp4 *const mp4 = sink->mp4;
    // the samples lie at a multiple of their size
    embed_i16 *const samples = (embed_i16 *)(void *)sink->sound_room;
    const unsigned int count = export_sink_mixed(sink, frame, samples);
    unsigned int answer = REDDO2D_READ;
    for (unsigned int from = 0u; (answer == REDDO2D_READ) && (from < count);)
    {
        const unsigned int room = FLAC_BLOCK - mp4->waits;
        const unsigned int run = ((count - from) < room) ? (count - from) : room;
        // both products are the places of samples in rooms that hold them
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &mp4->pending[(embed_word)mp4->waits * AUDIO_CHANNELS],
                   .src = &samples[(embed_word)from * AUDIO_CHANNELS],
                   .bytes = (embed_word)run * AUDIO_CHANNELS * EMBED_SIZEOF(embed_i16));
        mp4->waits += run;
        from += run;
        answer = (mp4->waits == FLAC_BLOCK) ? mp4_packet_put(sink) : answer;
    }
    return answer;
}

unsigned int export_mp4_put(const Reddo2dExportSinkCfg *args)
{
    Reddo2dExportSink *const sink = args->sink;
    struct Reddo2dExportMp4 *const mp4 = sink->mp4;
    const int key =
        (mp4->keys_count == 0u) || ((sink->put - mp4->key) >= (MP4_KEY_SECONDS * export_sink_rate(sink->settings)));
    unsigned long long size = 0ULL;
    if (EMBED_CALL(formats_av1.video_frame, Av1Cfg, .video = mp4->color, .raster = args->raster, .key = key ? 1u : 0u,
                   .out = args->out, .room = args->room, .size_out = &size) != AV1_WRITTEN)
    {
        return REDDO2D_RANGE;
    }
    if (key)
    {
        mp4->keys[mp4->keys_count] = mp4->frames;
        mp4->keys_count += 1u;
        mp4->key = sink->put;
    }
    // the bytes of a frame of 16384 by 16384 pixels fit an unsigned int
    mp4->sizes[mp4->frames] = (unsigned int)size;
    mp4->places[mp4->frames] = sink->at;
    mp4->lasts[mp4->frames] = args->times;
    mp4->frames += 1u;
    unsigned int answer = export_sink_grown(sink, args->out, size);
    for (unsigned int time = 0u; (answer == REDDO2D_READ) && (mp4->flac != EMBED_NULL) && (time < args->times);
         time += 1u)
    {
        answer = mp4_sound_put(sink, sink->put + time);
    }
    return answer;
}

unsigned int export_mp4_closed(const Reddo2dExportSinkCfg *args)
{
    const Reddo2dExportSink *const sink = args->sink;
    struct Reddo2dExportMp4 *const mp4 = sink->mp4;
    unsigned int answer = (mp4->waits != 0u) ? mp4_packet_put(args->sink) : REDDO2D_READ;
    // the tables of the frames are far below 4 GiB
    unsigned char *const head = (answer == REDDO2D_READ)
                                    ? g_platform_guard->temporary_buf_alloc((embed_word)mp4->head, args->owner)
                                    : EMBED_NULL;
    if (head == EMBED_NULL)
    {
        return (answer == REDDO2D_READ) ? REDDO2D_NO_CELL : answer;
    }
    unsigned char sound[FLAC_SETUP] = {0u};
    unsigned long long size = 0ULL;
    const int sounds = mp4->packets != 0u;
    const int formed =
        !sounds || (EMBED_CALL(formats_flac.setup, FlacCfg, .rate = REDDO2D_EXPORT_SOUND_RATE, .total = mp4->samples,
                               .out = sound, .room = EMBED_SIZEOF(sound), .size_out = &size) == FLAC_WRITTEN);
    const int put =
        formed &&
        (EMBED_CALL(formats_mp4.head, Mp4Cfg, .width = sink->width, .height = sink->height,
                    .rate = export_sink_rate(sink->settings), .frames = mp4->frames, .sizes = mp4->sizes,
                    .places = mp4->places, .lasts = mp4->lasts, .keys = mp4->keys, .keys_count = mp4->keys_count,
                    .setup = mp4->coded, .setup_bytes = mp4->coded_bytes, .packets = mp4->packets,
                    .packet_sizes = mp4->packet_sizes, .packet_places = mp4->packet_places,
                    .packet_samples = FLAC_BLOCK, .samples = mp4->samples, .sound_rate = REDDO2D_EXPORT_SOUND_RATE,
                    .channels = AUDIO_CHANNELS, .sound_setup = sound, .sound_setup_bytes = FLAC_SETUP,
                    .head = mp4->head, .bytes = sink->at - mp4->head, .out = head, .room = mp4->head,
                    .size_out = &size) == MP4_WRITTEN);
    answer = !put ? REDDO2D_RANGE
                  : (platform_file_written_at(sink->path, 0ULL, head, size) ? REDDO2D_READ : REDDO2D_UNWRITTEN);
    g_platform_guard->buf_release(head, args->owner);
    return answer;
}

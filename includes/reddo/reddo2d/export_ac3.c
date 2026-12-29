// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// export_ac3.c: the sound of an AVI as AC-3 (ac3.h). A frame of AC-3 has 1536 samples, and a frame of the video has its
// own count. The samples of a frame of the video thus wait until they fill one of AC-3. The chunk of the sound has the
// frames that the samples fill, and at a high rate some frames of the video have no chunk
#include "export_sink_internal.h"

#include "formats/avi/avi.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform_pool.h"

// The places in a cell that a part of it can start at. Then the most frames of AC-3 in a chunk. A second of samples
// fills some, one can wait before them, and the end can take two
#define AC3_CELL_ALIGNED 16ULL
#define AC3_CHUNK_FRAMES ((REDDO2D_EXPORT_SOUND_RATE / AC3_SAMPLES) + 4u)

// The sound in work. `stream` is that of the writer. `pending` has the `waits` samples of the next frame, and `chunk`
// the frames of AC-3 of one frame of the video after the head of their chunk
struct Reddo2dExportAc3
{
    void *stream;
    unsigned int waits;
    unsigned int bytes;
    embed_i16 pending[AC3_SAMPLES * AUDIO_CHANNELS];
    unsigned char chunk[AVI_CHUNK_BYTES + (AC3_CHUNK_FRAMES * AC3_FRAME)];
};

unsigned int export_ac3_opened(const Reddo2dExportSinkCfg *args)
{
    const unsigned long long state =
        (EMBED_SIZEOF(struct Reddo2dExportAc3) + AC3_CELL_ALIGNED - 1ULL) & ~(AC3_CELL_ALIGNED - 1ULL);
    Ac3Cfg stream = {.rate = REDDO2D_EXPORT_SOUND_RATE, .kbits = EXPORT_AC3_KBITS};
    // a stream has less than 2^20 bytes, and the sum fits a size
    unsigned char *const cell =
        g_platform_guard->temporary_buf_alloc((embed_word)(state + formats_ac3.bytes(&stream)), args->owner);
    if (cell == EMBED_NULL)
    {
        return REDDO2D_NO_CELL;
    }
    // the cell starts at a multiple of the widest type, and each part of it does so too
    struct Reddo2dExportAc3 *const ac3 = (struct Reddo2dExportAc3 *)(void *)cell;
    ac3->stream = cell + state;
    ac3->waits = 0u;
    ac3->bytes = 0u;
    args->sink->ac3 = ac3;
    stream.cell = ac3->stream;
    return (formats_ac3.begun(&stream) == AC3_WRITTEN) ? REDDO2D_READ : REDDO2D_RANGE;
}

// the samples that wait put into the chunk as the next frame of AC-3: 1 where it fits
static int ac3_frame_put(struct Reddo2dExportAc3 *ac3)
{
    unsigned long long size = 0ULL;
    const unsigned int at = AVI_CHUNK_BYTES + ac3->bytes;
    const int put =
        EMBED_CALL(formats_ac3.frame, Ac3Cfg, .cell = ac3->stream, .samples = ac3->pending, .count = ac3->waits,
                   .out = &ac3->chunk[at], .room = EMBED_SIZEOF(ac3->chunk) - at, .size_out = &size) == AC3_WRITTEN;
    // a frame is at most AC3_FRAME bytes
    ac3->bytes += (unsigned int)size;
    ac3->waits = 0u;
    return put;
}

unsigned int export_ac3_put(Reddo2dExportSink *sink, unsigned int frame)
{
    struct Reddo2dExportAc3 *const ac3 = sink->ac3;
    // the samples lie at a multiple of their size
    embed_i16 *const samples = (embed_i16 *)(void *)sink->sound_room;
    const unsigned int count = export_sink_mixed(sink, frame, samples);
    int whole = 1;
    ac3->bytes = 0u;
    for (unsigned int from = 0u; whole && (from < count);)
    {
        const unsigned int room = AC3_SAMPLES - ac3->waits;
        const unsigned int run = ((count - from) < room) ? (count - from) : room;
        // both products are the places of samples in rooms that hold them
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &ac3->pending[(embed_word)ac3->waits * AUDIO_CHANNELS],
                   .src = &samples[(embed_word)from * AUDIO_CHANNELS],
                   .bytes = (embed_word)run * AUDIO_CHANNELS * EMBED_SIZEOF(embed_i16));
        ac3->waits += run;
        from += run;
        whole = (ac3->waits < AC3_SAMPLES) || ac3_frame_put(ac3);
    }
    if ((frame + 1u) == sink->frames)
    {
        // a reader gives the last samples AC3_DELAY late, and the end can take a frame of silence for them
        const int late = (ac3->waits + AC3_DELAY) > AC3_SAMPLES;
        whole = whole && ac3_frame_put(ac3) && (!late || ac3_frame_put(ac3));
    }
    sink->sounds[frame] = ac3->bytes;
    if (!whole)
    {
        return REDDO2D_RANGE;
    }
    if (ac3->bytes == 0u)
    {
        return REDDO2D_READ;
    }
    unsigned long long size = 0ULL;
    const unsigned int put = EMBED_CALL(formats_avi.frame, AviCfg, .bytes = ac3->bytes, .sound = 1, .out = ac3->chunk,
                                        .room = EMBED_SIZEOF(ac3->chunk), .size_out = &size);
    return (put == AVI_WRITTEN) ? export_sink_grown(sink, ac3->chunk, size) : REDDO2D_TOO_LARGE;
}

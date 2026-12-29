// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// export_sink_internal.h: what export_sink.c shares with the formats that have a source of their own (export_webm.c,
// export_mp4.c, export_mpeg4.c, export_ac3.c, export_coded.c)
#ifndef REDDO2D_EXPORT_SINK_INTERNAL_H
#define REDDO2D_EXPORT_SINK_INTERNAL_H
#include "export_sink.h"
#include "formats/ac3/ac3.h"
#include "formats/mpeg4/mpeg4.h"

// the `bytes` bytes at `data` put at the end of the file of `sink`. The answer is REDDO2D_READ or REDDO2D_UNWRITTEN
unsigned int export_sink_grown(Reddo2dExportSink *sink, const unsigned char *data, unsigned long long bytes);
// The sound of the frame `frame` of the video `sink` from its track into `samples`, which has room for a second. The
// answer is the count of the samples of each channel
unsigned int export_sink_mixed(const Reddo2dExportSink *sink, unsigned int frame, embed_i16 *samples);
// the frames in a second of a video of `settings`
unsigned int export_sink_rate(const Reddo2dExportSettings *settings);

// the most bytes of a frame of `width` by `height` with all that a WebM file puts round it, or 0
unsigned long long export_webm_room(unsigned int width, unsigned int height);
// The file of `sink` begun as a WebM. Its writers take a cell from the owner of `args`, and the close gives it back
unsigned int export_webm_opened(const Reddo2dExportSinkCfg *args);
// the raster of `args`, whose colors are straight, put as the next frame, with the sound of its times
unsigned int export_webm_put(const Reddo2dExportSinkCfg *args);
// the rest of the sound, the cues and the head
unsigned int export_webm_closed(const Reddo2dExportSinkCfg *args);

// the file of `sink` begun as an MP4, whose writers take a cell as those of a WebM do
unsigned int export_mp4_opened(const Reddo2dExportSinkCfg *args);
// the raster of `args`, which is opaque, put as the next frame, with the sound of its times
unsigned int export_mp4_put(const Reddo2dExportSinkCfg *args);
// the rest of the sound and the head
unsigned int export_mp4_closed(const Reddo2dExportSinkCfg *args);

// The video of an AVI or a MOV whose frames are MPEG-4. It has its cell and the setup of the file. `keys` has the
// numbers of its `keys_count` key frames, and `key` is the last one of them
typedef struct Reddo2dExportMpeg4
{
    void *video;
    unsigned int *keys;
    unsigned int keys_count;
    unsigned int key;
    unsigned int setup_bytes;
    unsigned char setup[MPEG4_SETUP];
} Reddo2dExportMpeg4;
// The video of `sink` begun, in a cell of the owner of `args`. The sides of the file become even
unsigned int export_mpeg4_opened(const Reddo2dExportSinkCfg *args);
// The raster of `args`, which is opaque, as the next frame at the byte `from` of the room of `args`. `time` counts the
// times that the frame shows already, and each of them after the first takes a few bytes
unsigned int export_mpeg4_put(const Reddo2dExportSinkCfg *args, unsigned int time, unsigned int from,
                              unsigned long long *size);
// the raster of `args` as a key frame, as export_coded_shown does it
unsigned int export_mpeg4_shown(const Reddo2dExportSinkCfg *args);

// The thousands of bits in a second of the AC-3 of an AVI. The sound of `sink` begins in a cell of the owner of `args`
#define EXPORT_AC3_KBITS 192u
unsigned int export_ac3_opened(const Reddo2dExportSinkCfg *args);
// The sound of the frame `frame` of `sink` put into the file as one chunk, or as none where its samples fill no frame
// of AC-3. The bytes go to the `sounds` of `sink`
unsigned int export_ac3_put(Reddo2dExportSink *sink, unsigned int frame);

// The Quality of `settings` for a video, from 0 to 100, and its Compression as an effort from 0 to 6
unsigned int export_coded_quality(const Reddo2dExportSettings *settings);
unsigned int export_coded_effort(const Reddo2dExportSettings *settings);
// a video of AV1 of the sides of `sink` begun in `cell`: 1 where it begins
int export_coded_begun(const Reddo2dExportSink *sink, void *cell);
// The raster of `args`, which is opaque, as the key frame of a video of AV1 of the settings. The raster gets the colors
// that a reader shows for it, and `size_out` the bytes of the frame
unsigned int export_coded_shown(const Reddo2dExportSinkCfg *args);

#endif

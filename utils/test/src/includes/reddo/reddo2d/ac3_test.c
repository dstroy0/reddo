// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// ac3_test.c: the check of sound as AC-3. Each sound goes through the writer. Each of its frames has the size that its
// rate gives, and the same sound gives the same bytes.
//
// Each stream goes to ac3/ alone and as the sound of an AVI, with its samples in a file beside it. `harness.py reddo2d
// ac3` reads the streams again and compares them. The last number of a name is the least decibels between the sound and
// its error there
#include "../../../check/check.h"
#include "base/arith/arith.h"
#include "formats/ac3/ac3.h"
#include "formats/avi/avi.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"

#define CHANNELS 2u
#define SOUND_SAMPLES 20000u
// the most frames of a sound, with the one that its delay takes
#define SOUND_FRAMES (((SOUND_SAMPLES + AC3_DELAY) / AC3_SAMPLES) + 1u)
#define CELL_BYTES (2u * 1024u * 1024u)
#define CIRCLE 6.283185307179586
// The video beside the sound: its sides, its frames in a second, and its frames. The last one has no sound
#define VIDEO_SIDE 16u
#define VIDEO_RATE 30u
#define VIDEO_FRAMES (SOUND_FRAMES + 1u)
#define VIDEO_PIXELS (VIDEO_SIDE * VIDEO_SIDE)
#define VIDEO_FRAME ((VIDEO_PIXELS * 4u) + AVI_CHUNK_BYTES)
#define VIDEO_FILE (4096u + (VIDEO_FRAMES * (VIDEO_FRAME + AC3_FRAME + 64u)))

// a sound: its name, its samples, its rates, and the least decibels that the harness takes
typedef struct
{
    const char *name;
    int (*value)(unsigned int at, unsigned int channel, unsigned int rate);
    unsigned int rate;
    unsigned int kbits;
    unsigned int least;
} Sound;

static short s_samples[SOUND_SAMPLES * CHANNELS];
static EMBED_ALIGN(MMGR_ALIGN_BYTES) unsigned char s_cell[CELL_BYTES];
static unsigned char s_stream[SOUND_FRAMES * AC3_FRAME];
static unsigned char s_again[SOUND_FRAMES * AC3_FRAME];
static unsigned int s_sizes[VIDEO_FRAMES];
static unsigned int s_sounds[VIDEO_FRAMES];
static Color s_pixels[VIDEO_PIXELS];
static unsigned char s_file[VIDEO_FILE];
static char s_root[PATH_MAX_LEN];

// a number that looks like chance, from its place alone
static unsigned int chance(unsigned int at)
{
    unsigned int value = (at * 2654435769u) + 12345u;
    value ^= value >> 15u;
    value *= 2246822519u;
    value ^= value >> 13u;
    return value;
}

// a tone of `hertz` with the greatest sample `most`
static int tone(unsigned int at, unsigned int rate, double hertz, double most)
{
    // the sample is at most 32767
    return (int)(most * arith_sin(CIRCLE * hertz * (double)at / (double)rate));
}

static int quiet(unsigned int at, unsigned int channel, unsigned int rate)
{
    (void)at;
    (void)channel;
    (void)rate;
    return 0;
}

static int one_tone(unsigned int at, unsigned int channel, unsigned int rate)
{
    (void)channel;
    return tone(at, rate, 440.0, 20000.0);
}

static int two_tones(unsigned int at, unsigned int channel, unsigned int rate)
{
    return tone(at, rate, (channel == 0u) ? 440.0 : 3100.0, 12000.0) + tone(at, rate, 1250.0, 6000.0);
}

static int noise(unsigned int at, unsigned int channel, unsigned int rate)
{
    (void)rate;
    // the rest is below 40000
    return (int)(chance((at * CHANNELS) + channel) % 40000u) - 20000;
}

// a sharp start each 4000 samples, with a tone that falls after it
static int clicks(unsigned int at, unsigned int channel, unsigned int rate)
{
    const unsigned int since = (at + 900u) % 4000u;
    const double most = 26000.0 * (double)arith_exp_f32(-(float)since / 400.0f);
    return tone(since, rate, (channel == 0u) ? 900.0 : 1400.0, most);
}

// a full square wave, which has the greatest samples
static int full(unsigned int at, unsigned int channel, unsigned int rate)
{
    (void)rate;
    return (((at / 50u) + channel) % 2u) ? 32767 : -32768;
}

// Noise under a tone, both of which fall to silence. The mantissas of its frames thus go from all of the room to none
static int fades(unsigned int at, unsigned int channel, unsigned int rate)
{
    const double by = (double)arith_exp_f32(-(float)at / 1800.0f);
    // the noise is below 3000 on both sides
    const double rough = (double)((int)(chance((at * CHANNELS) + channel) % 6000u) - 3000);
    return tone(at, rate, 700.0, 20000.0 * by) + (int)(rough * by);
}

static void samples_made(const Sound *sound)
{
    for (unsigned int at = 0u; at < (SOUND_SAMPLES * CHANNELS); at += 1u)
    {
        // each sound stays inside 16 bits
        s_samples[at] = (short)sound->value(at / CHANNELS, at % CHANNELS, sound->rate);
    }
}

// the sound as a stream into `out`, whose bytes are the answer, or 0 for a refusal
static unsigned long long stream_made(const Sound *sound, unsigned char *out)
{
    if (EMBED_CALL(formats_ac3.begun, Ac3Cfg, .rate = sound->rate, .kbits = sound->kbits, .cell = s_cell) !=
        AC3_WRITTEN)
    {
        return 0ULL;
    }
    unsigned long long bytes = 0ULL;
    for (unsigned int frame = 0u; frame < SOUND_FRAMES; frame += 1u)
    {
        const unsigned int from = frame * AC3_SAMPLES;
        const unsigned int left = (from < SOUND_SAMPLES) ? (SOUND_SAMPLES - from) : 0u;
        unsigned long long size = 0ULL;
        if (EMBED_CALL(formats_ac3.frame, Ac3Cfg, .samples = &s_samples[(left != 0u) ? (from * CHANNELS) : 0u],
                       .count = (left < AC3_SAMPLES) ? left : AC3_SAMPLES, .cell = s_cell, .out = &out[bytes],
                       .room = AC3_FRAME, .size_out = &size) != AC3_WRITTEN)
        {
            return 0ULL;
        }
        // a frame has AC3_FRAME bytes at most
        s_sounds[frame] = (unsigned int)size;
        bytes += size;
    }
    return bytes;
}

// the file of the sound with the ending `ending` put
static void file_put(const Sound *sound, const char *ending, const void *data, unsigned long long bytes)
{
    char path[PATH_MAX_LEN];
    VerbaLinea line = mmgr_line_over(path, EMBED_SIZEOF(path));
    mmgr_line_put(&line, s_root);
    mmgr_line_put(&line, "/");
    mmgr_line_put(&line, sound->name);
    mmgr_line_put(&line, "_");
    mmgr_line_decimal(&line, sound->rate, 1u);
    mmgr_line_put(&line, "_");
    mmgr_line_decimal(&line, sound->kbits, 1u);
    mmgr_line_put(&line, "_");
    mmgr_line_decimal(&line, sound->least, 1u);
    mmgr_line_put(&line, ending);
    check_that((mmgr_line_finish(&line) != 0u) && platform_file_written(path, data, bytes), "a sound goes to its file");
}

// the frames of the stream at s_stream as the sound of an AVI, whose bytes are the answer, or 0 for a refusal
static unsigned long long video_made(const Sound *sound)
{
    const Raster raster = {.pixels = s_pixels, .width = VIDEO_SIDE, .height = VIDEO_SIDE};
    unsigned long long size = 0ULL;
    unsigned long long at = AVI_HEAD_BYTES + AVI_AC3_HEAD_BYTES;
    unsigned long long from = 0ULL;
    AviCfg avi = {.width = VIDEO_SIDE,
                  .height = VIDEO_SIDE,
                  .rate = VIDEO_RATE,
                  .encoding = AVI_RAW,
                  .frames = VIDEO_FRAMES,
                  .sizes = s_sizes,
                  .sounds = s_sounds,
                  .sound_rate = sound->rate,
                  .sound_kind = AVI_SOUND_AC3,
                  .sound_second = sound->kbits * 125u,
                  .raster = &raster,
                  .size_out = &size};
    int whole = 1;
    for (unsigned int frame = 0u; frame < VIDEO_FRAMES; frame += 1u)
    {
        avi.sound = 0;
        avi.out = &s_file[at];
        avi.room = VIDEO_FILE - at;
        whole = whole && (formats_avi.raw(&avi) == AVI_WRITTEN);
        // a frame of the video has 1024 bytes
        s_sizes[frame] = (unsigned int)size;
        avi.bytes = s_sizes[frame];
        whole = whole && (formats_avi.frame(&avi) == AVI_WRITTEN);
        at += size;
        if (frame < SOUND_FRAMES)
        {
            avi.sound = 1;
            avi.bytes = s_sounds[frame];
            avi.out = &s_file[at];
            avi.room = VIDEO_FILE - at;
            EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &s_file[at + AVI_CHUNK_BYTES], .src = &s_stream[from],
                       .bytes = s_sounds[frame]);
            whole = whole && (formats_avi.frame(&avi) == AVI_WRITTEN);
            at += size;
            from += s_sounds[frame];
        }
    }
    avi.out = &s_file[at];
    avi.room = VIDEO_FILE - at;
    whole = whole && (formats_avi.end(&avi) == AVI_WRITTEN);
    at += size;
    avi.out = s_file;
    avi.room = VIDEO_FILE;
    whole = whole && (formats_avi.head(&avi) == AVI_WRITTEN);
    check_that(size == (AVI_HEAD_BYTES + AVI_AC3_HEAD_BYTES), "the head has the bytes that the header gives");
    return whole ? at : 0ULL;
}

static void sound_checked(const Sound *sound)
{
    samples_made(sound);
    const unsigned long long bytes = stream_made(sound, s_stream);
    check_that(bytes != 0ULL, sound->name);
    // the words of all frames, whose rests add to a whole one now and then
    const unsigned long long words = ((unsigned long long)SOUND_FRAMES * sound->kbits * 96000ULL) / sound->rate;
    check_that(bytes == (2ULL * words), "the frames have the bytes of their rate");
    const unsigned long long again = stream_made(sound, s_again);
    check_that((again == bytes) &&
                   (EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_stream, .other = s_again, .bytes = bytes) == 0),
               "the same sound gives the same bytes");
    file_put(sound, ".ac3", s_stream, bytes);
    file_put(sound, ".pcm", s_samples, EMBED_SIZEOF(s_samples));
    const unsigned long long video = video_made(sound);
    check_that(video != 0ULL, "the stream goes into an AVI");
    file_put(sound, ".avi", s_file, video);
}

static void refusals_checked(void)
{
    unsigned long long size = 77ULL;
    check_that(EMBED_CALL(formats_ac3.begun, Ac3Cfg, .rate = 22050u, .kbits = 192u, .cell = s_cell) == AC3_RANGE,
               "a rate of samples that the standard lacks is a refusal");
    check_that(EMBED_CALL(formats_ac3.begun, Ac3Cfg, .rate = 48000u, .kbits = 200u, .cell = s_cell) == AC3_RANGE,
               "a bit rate that the standard lacks is a refusal");
    check_that(EMBED_CALL(formats_ac3.begun, Ac3Cfg, .rate = 48000u, .kbits = 32u, .cell = s_cell) == AC3_RANGE,
               "a bit rate too low for two channels is a refusal");
    check_that(EMBED_CALL(formats_ac3.begun, Ac3Cfg, .rate = 48000u, .kbits = 192u, .cell = s_cell) == AC3_WRITTEN,
               "a stream begins");
    check_that(EMBED_CALL(formats_ac3.frame, Ac3Cfg, .samples = s_samples, .count = AC3_SAMPLES + 1u, .cell = s_cell,
                          .out = s_stream, .room = AC3_FRAME, .size_out = &size) == AC3_RANGE,
               "a frame with too many samples is a refusal");
    check_that(EMBED_CALL(formats_ac3.frame, Ac3Cfg, .samples = s_samples, .count = AC3_SAMPLES, .cell = s_cell,
                          .out = s_stream, .room = AC3_FRAME - 1u, .size_out = &size) == AC3_LARGE,
               "a frame with too little room is a refusal");
    check_that(size == 77ULL, "a refusal gives no count");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    static const Sound s_sounds[] = {
        {"quiet", quiet, 44100u, 192u, 90u},   {"quiet", quiet, 48000u, 640u, 90u},
        {"quiet", quiet, 32000u, 640u, 90u},   {"one", one_tone, 44100u, 192u, 30u},
        {"two", two_tones, 48000u, 192u, 30u}, {"two", two_tones, 32000u, 96u, 20u},
        {"two", two_tones, 44100u, 640u, 50u}, {"noise", noise, 44100u, 192u, 3u},
        {"noise", noise, 44100u, 96u, 1u},     {"noise", noise, 48000u, 640u, 15u},
        {"clicks", clicks, 44100u, 192u, 25u}, {"clicks", clicks, 44100u, 96u, 15u},
        {"full", full, 44100u, 192u, 10u},     {"full", full, 44100u, 448u, 20u},
        {"fades", fades, 44100u, 192u, 10u},   {"fades", fades, 48000u, 448u, 20u},
        {"fades", fades, 32000u, 640u, 20u},
    };
    (void)pool_made(POOL_BYTES);
    check_folder("ac3", s_root);
    check_that(EMBED_CALL(formats_ac3.bytes, Ac3Cfg, .rate = 0u) <= CELL_BYTES, "the cell of a stream has room here");
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_sounds) / EMBED_SIZEOF(s_sounds[0])); at += 1u)
    {
        sound_checked(&s_sounds[at]);
    }
    refusals_checked();
    return check_ended();
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// webm_test.c: the check of the Vorbis writer and of the WebM file. Sounds of each kind go through the writer, and the
// Vorbis reader gives them back near what they were, with each sample at its place. A sharp sound has no noise before
// it.
//
// Then a WebM file takes a video with an alpha and a sound. `harness.py reddo2d webm` reads the file and the sounds
// with ffmpeg, and compares them with the files that the check puts beside them
#include "../../../check/check.h"
#include "base/arith/arith.h"
#include "formats/ogg/vorbis_internal.h"
#include "formats/ogg/vorbis_write.h"
#include "formats/vp8/vp8.h"
#include "formats/webm/webm.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"

#define SOUND_RATE 44100u
#define SOUND_COUNT 66150u
#define SOUND_TAU 6.283185307179586
#define VIDEO_WIDTH 90u
#define VIDEO_HEIGHT 70u
#define VIDEO_PIXELS (VIDEO_WIDTH * VIDEO_HEIGHT)
#define VIDEO_FRAMES 45u
#define VIDEO_RATE 30u
#define VIDEO_KEYS 20u
#define FILE_BYTES (4u * 1024u * 1024u)

static embed_i16 s_given[SOUND_COUNT * 2u];
static float s_back[2][SOUND_COUNT + 4096u];
static unsigned char s_head[VORBIS_WRITE_HEAD];
static unsigned char s_packet[VORBIS_WRITE_PACKET];
static unsigned char s_file[FILE_BYTES];
static unsigned long long s_at;
static char s_root[PATH_MAX_LEN];
static unsigned int s_random = 1u;

// a number from -1 to 1
static double random_unit(void)
{
    s_random = (s_random * 1664525u) + 1013904223u;
    return ((double)(s_random >> 8u) / 8388608.0) - 1.0;
}

// `value` as a sample
static embed_i16 sample_of(double value)
{
    // the bounds keep it a short
    return (embed_i16)arith_round(arith_clamp(value, -1.0, 1.0) * 32767.0);
}

// three tones, whose places differ in the two channels
static void chord_made(void)
{
    for (unsigned int at = 0u; at < SOUND_COUNT; at += 1u)
    {
        const double time = SOUND_TAU * (double)at / (double)SOUND_RATE;
        s_given[2u * at] = sample_of((0.3 * arith_sin(440.0 * time)) + (0.1 * arith_sin(1320.0 * time)));
        s_given[(2u * at) + 1u] = sample_of((0.3 * arith_sin(440.0 * time)) + (0.1 * arith_sin(554.37 * time)));
    }
}

// noise that fades again and again, with silence before each one, as steps and hits have it
static void hits_made(void)
{
    for (unsigned int at = 0u; at < SOUND_COUNT; at += 1u)
    {
        const unsigned int own = at % 13000u;
        const double fade = (own < 5000u) ? 0.0 : arith_exp(-(double)(own - 5000u) / 1500.0);
        const double value = 0.7 * fade * random_unit();
        s_given[2u * at] = sample_of(value);
        s_given[(2u * at) + 1u] = sample_of(0.5 * value);
    }
}

// a tone that goes from low to high in one channel, and noise at the level of a full sound in the other
static void sweep_made(void)
{
    for (unsigned int at = 0u; at < SOUND_COUNT; at += 1u)
    {
        const double time = (double)at / (double)SOUND_RATE;
        s_given[2u * at] = sample_of(0.8 * arith_sin(SOUND_TAU * ((100.0 * time) + (3000.0 * time * time))));
        s_given[(2u * at) + 1u] = sample_of(0.9 * random_unit());
    }
}

static void silence_made(void)
{
    EMBED_CALL(memor.set, MemoriaCfg, .dst = s_given, .val = 0, .bytes = EMBED_SIZEOF(s_given));
}

static void file_put(const char *name, const void *bytes, unsigned long long size)
{
    char path[PATH_MAX_LEN];
    VerbaLinea line = mmgr_line_over(path, EMBED_SIZEOF(path));
    mmgr_line_put(&line, s_root);
    mmgr_line_put(&line, "/");
    mmgr_line_put(&line, name);
    check_that((mmgr_line_finish(&line) != 0u) && platform_file_written(path, bytes, size), "a file goes to its place");
}

// A sound of the check: its name, its samples, its channels and its quality. `below` is the least distance of the error
// below the sound in decibels. `bits` is the most bits of a second in thousands
typedef struct
{
    const char *name;
    void (*made)(void);
    unsigned int channels;
    unsigned int quality;
    double below;
    unsigned int bits;
} Sound;

// the samples of the packet at `s_packet` through the reader, put after the `count` ones before
static unsigned int packet_read(const VorbisSetup *setup, VorbisWork *work, unsigned int bytes, unsigned int count)
{
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &s_packet[bytes], .val = 0, .bytes = VORBIS_PAST);
    VorbisBits bits = {.text = s_packet, .end = (unsigned long long)bytes * 8ULL};
    VorbisHead head;
    check_that(vorbis_head_read(setup, &bits, &head) != 0, "a packet of the writer has a block");
    const unsigned int ended = vorbis_block_read(setup, work, &bits, &head);
    for (unsigned int channel = 0u; channel < setup->channels; channel += 1u)
    {
        const unsigned int room = (EMBED_SIZEOF(s_back[0]) / EMBED_SIZEOF(float)) - count;
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &s_back[channel][count], .src = work->lines[channel],
                   .bytes = (embed_word)((ended < room) ? ended : room) * EMBED_SIZEOF(float));
    }
    return count + ended;
}

static void sound_checked(const Sound *sound)
{
    sound->made();
    const embed_word bytes = (embed_word)EMBED_CALL(formats_vorbis_write.bytes, VorbisWriteCfg, .channels = 2u);
    void *const cell = g_platform_guard->temporary_buf_alloc(bytes, g_view_owner);
    unsigned char *const room = g_platform_guard->temporary_buf_alloc(
        EMBED_SIZEOF(VorbisSetup) + EMBED_SIZEOF(VorbisWork) + 131072u, g_view_owner);
    unsigned int packets[3] = {0u, 0u, 0u};
    unsigned long long size = 0ULL;
    check_that((cell != EMBED_NULL) && (room != EMBED_NULL) &&
                   (EMBED_CALL(formats_vorbis_write.begun, VorbisWriteCfg, .cell = cell, .rate = SOUND_RATE,
                               .channels = sound->channels, .quality = sound->quality, .packets = packets,
                               .out = s_head, .room = EMBED_SIZEOF(s_head), .size_out = &size) == VORBIS_WRITTEN),
               "a stream begins");
    VorbisSetup *const setup = (VorbisSetup *)(void *)room;
    VorbisWork *const work = (VorbisWork *)(void *)(room + EMBED_SIZEOF(VorbisSetup));
    const unsigned char *const third = s_head + packets[0] + packets[1];
    EMBED_CALL(memor.set, MemoriaCfg, .dst = room, .val = 0,
               .bytes = EMBED_SIZEOF(VorbisSetup) + EMBED_SIZEOF(VorbisWork));
    check_that((vorbis_begun(s_head, packets[0], setup) == OGG_READ) &&
                   (vorbis_setup_read(third, packets[2], setup) == OGG_READ) && (setup->tables <= 131072u) &&
                   (vorbis_tables_made(third, packets[2], setup, work + 1) == OGG_READ),
               "the reader takes the head packets of the writer");
    vorbis_work_begun(setup, work);
    unsigned long long whole = 0ULL;
    unsigned int count = 0u;
    int placed = 1;
    for (unsigned int from = 0u; from <= SOUND_COUNT;)
    {
        // runs of samples with an odd size
        const unsigned int run = ((SOUND_COUNT - from) < 1471u) ? (SOUND_COUNT - from) : 1471u;
        embed_i16 mono[1471];
        for (unsigned int at = 0u; at < run; at += 1u)
        {
            mono[at] = s_given[2u * (from + at)];
        }
        const unsigned int put =
            EMBED_CALL(formats_vorbis_write.put, VorbisWriteCfg, .cell = cell,
                       .samples = (sound->channels == 1u) ? mono : &s_given[2u * from], .count = run);
        check_that(put == VORBIS_WRITTEN, "a run of samples fits the stream");
        from += run;
        const int ends = run < 1471u;
        unsigned long long time = 0ULL;
        while (EMBED_CALL(formats_vorbis_write.packet, VorbisWriteCfg, .cell = cell, .ends = ends, .time_out = &time,
                          .out = s_packet, .room = EMBED_SIZEOF(s_packet) - VORBIS_PAST,
                          .size_out = &size) == VORBIS_WRITTEN)
        {
            placed = placed && (time == count);
            whole += size;
            count = packet_read(setup, work, (unsigned int)size, count);
        }
        if (ends)
        {
            break;
        }
    }
    check_that(placed && (count >= SOUND_COUNT), "each packet says the first sample that it ends");
    double sums[2] = {0.0, 0.0};
    double early = 0.0;
    for (unsigned int at = 0u; at < SOUND_COUNT; at += 1u)
    {
        for (unsigned int channel = 0u; channel < sound->channels; channel += 1u)
        {
            const double was = (double)s_given[(2u * at) + channel] / 32768.0;
            const double apart = (double)s_back[channel][at] - was;
            sums[0] += was * was;
            sums[1] += apart * apart;
            // the 1200 samples of silence that end 300 before a hit
            const unsigned int own = at % 13000u;
            const double size = arith_abs((double)s_back[channel][at]);
            early = ((sound->made == hits_made) && (own >= 3500u) && (own < 4700u) && (size > early)) ? size : early;
        }
    }
    g_platform_guard->buf_release(room, g_view_owner);
    g_platform_guard->buf_release(cell, g_view_owner);
    const double below = (sums[0] == 0.0) ? 0.0 : (10.0 * arith_log10(sums[0] / arith_max(sums[1], 1.0e-12)));
    // each number is far inside an unsigned int
    const unsigned int bits = (unsigned int)(whole * 8ULL * SOUND_RATE / SOUND_COUNT / 1000ULL);
    char text[160];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, "  ");
    mmgr_line_put(&line, sound->name);
    mmgr_line_put(&line, ": error ");
    mmgr_line_decimal(&line, (unsigned int)arith_max(below, 0.0), 1u);
    mmgr_line_put(&line, " dB below, ");
    mmgr_line_decimal(&line, bits, 1u);
    mmgr_line_put(&line, " kbit/s, head ");
    mmgr_line_decimal(&line, packets[2], 1u);
    mmgr_line_ch(&line, 10);
    platform_terminal_write(0, text, mmgr_line_finish(&line));
    check_that(below >= sound->below, "a sound comes back near what it was");
    check_that(bits <= sound->bits, "a sound takes few bits");
    check_that(early < 0.001, "no noise comes before a sharp sound");
}

// the bytes at `bytes` put after those of the file
static void grown(const void *bytes, unsigned long long size)
{
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &s_file[s_at], .src = bytes, .bytes = (embed_word)size);
    s_at += size;
}

// a square with a slope of colors that goes round, half clear at its edge
static void square_drawn(Color *pixels, unsigned int frame)
{
    const double middle_x = 45.0 + (22.0 * arith_sin(0.14 * frame));
    const double middle_y = 35.0 + (14.0 * arith_cos(0.14 * frame));
    for (unsigned int at = 0u; at < VIDEO_PIXELS; at += 1u)
    {
        const double x = arith_abs((double)(at % VIDEO_WIDTH) - middle_x);
        const double y = arith_abs((double)(at / VIDEO_WIDTH) - middle_y);
        const double edge = arith_clamp((18.0 - arith_max(x, y)) / 4.0, 0.0, 1.0);
        // each channel is inside a byte
        const unsigned int alpha = (unsigned int)(edge * 255.0);
        const unsigned int green = (unsigned int)arith_min(x * 12.0, 255.0);
        pixels[at] = (alpha == 0u) ? 0u : RGBA(220u, green, 40u, alpha);
    }
}

// one stream of VP8 in the cell `cell`, whose next frame goes to `out`
static unsigned long long frame_made(void *cell, const Raster *raster, unsigned int key, unsigned int mask,
                                     unsigned char *out)
{
    unsigned long long size = 0ULL;
    check_that(EMBED_CALL(formats_vp8.video_frame, Vp8Cfg, .video = cell, .raster = raster, .key = key, .mask = mask,
                          .out = out, .room = VIDEO_PIXELS * 4u, .size_out = &size,
                          .owner = g_view_owner) == VP8_WRITTEN,
               "a frame of the file is there");
    return size;
}

static void file_checked(void)
{
    static Color s_pixels[VIDEO_PIXELS];
    static unsigned char s_room[VIDEO_PIXELS * 10u];
    static unsigned char s_setup[VORBIS_WRITE_HEAD];
    static unsigned char s_alphas[VIDEO_PIXELS * VIDEO_FRAMES];
    chord_made();
    const embed_word video =
        (embed_word)EMBED_CALL(formats_vp8.video_bytes, Vp8Cfg, .width = VIDEO_WIDTH, .height = VIDEO_HEIGHT);
    void *const color = g_platform_guard->temporary_buf_alloc(video, g_view_owner);
    void *const alpha = g_platform_guard->temporary_buf_alloc(video, g_view_owner);
    void *const sound = g_platform_guard->temporary_buf_alloc(
        (embed_word)EMBED_CALL(formats_vorbis_write.bytes, VorbisWriteCfg, .channels = 2u), g_view_owner);
    Vp8Cfg begun = {.video = color, .width = VIDEO_WIDTH, .height = VIDEO_HEIGHT, .quality = 85u, .effort = 4u};
    check_that(formats_vp8.video_begun(&begun) == VP8_WRITTEN, "the colors begin");
    begun.video = alpha;
    begun.quality = 92u;
    check_that(formats_vp8.video_begun(&begun) == VP8_WRITTEN, "the alpha begins");
    unsigned int packets[3];
    unsigned long long size = 0ULL;
    check_that(EMBED_CALL(formats_vorbis_write.begun, VorbisWriteCfg, .cell = sound, .rate = SOUND_RATE, .channels = 2u,
                          .quality = 6u, .packets = packets, .out = s_head, .room = EMBED_SIZEOF(s_head),
                          .size_out = &size) == VORBIS_WRITTEN,
               "the sound begins");
    check_that(EMBED_CALL(formats_webm.setup, WebmCfg, .setup = s_head, .packets = packets, .out = s_setup,
                          .room = EMBED_SIZEOF(s_setup), .size_out = &size) == WEBM_WRITTEN,
               "the head packets join");
    WebmCfg head = {.width = VIDEO_WIDTH,
                    .height = VIDEO_HEIGHT,
                    .alpha = 1u,
                    .sound_rate = SOUND_RATE,
                    .channels = 2u,
                    .setup = s_setup,
                    .setup_bytes = (unsigned int)size,
                    .out = s_file,
                    .room = FILE_BYTES,
                    .size_out = &size};
    const unsigned long long before = formats_webm.head_bytes(&head);
    s_at = before;
    WebmCue cues[8];
    unsigned int count = 0u;
    unsigned long long cluster = 0ULL;
    unsigned long long start = 0ULL;
    unsigned long long sounded = 0ULL;
    for (unsigned int frame = 0u; frame < VIDEO_FRAMES; frame += 1u)
    {
        const unsigned int key = ((frame % VIDEO_KEYS) == 0u) ? 1u : 0u;
        const unsigned int now = ((frame * 1000u) + (VIDEO_RATE / 2u)) / VIDEO_RATE;
        const unsigned int last = (frame != 0u) ? ((((frame - 1u) * 1000u) + (VIDEO_RATE / 2u)) / VIDEO_RATE) : 0u;
        if (key != 0u)
        {
            cues[count] = (WebmCue){.time = now, .place = s_at};
            cluster = s_at;
            // the next sound can lie before the key frame
            start = (sounded < now) ? sounded : now;
            count += 1u;
            s_at += WEBM_CLUSTER_BYTES;
        }
        square_drawn(s_pixels, frame);
        for (unsigned int at = 0u; at < VIDEO_PIXELS; at += 1u)
        {
            s_alphas[(frame * VIDEO_PIXELS) + at] = (unsigned char)ALPHA_OF(s_pixels[at]);
        }
        const Raster raster = {.width = VIDEO_WIDTH, .height = VIDEO_HEIGHT, .pixels = s_pixels};
        const unsigned long long mask = frame_made(alpha, &raster, key, 1u, s_room);
        // the alpha goes to its place after the colors, whose count of bytes it needs
        static unsigned char s_mask[VIDEO_PIXELS * 4u];
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_mask, .src = s_room, .bytes = (embed_word)mask);
        const unsigned long long colors = frame_made(color, &raster, key, 0u, &s_room[WEBM_FRAME_BEFORE]);
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &s_room[WEBM_FRAME_BEFORE + colors + WEBM_ALPHA_BEFORE], .src = s_mask,
                   .bytes = (embed_word)mask);
        check_that(EMBED_CALL(formats_webm.frame, WebmCfg, .bytes = colors, .alpha_bytes = mask, .key = key,
                              .time = now - start, .gone = now - last,
                              .lasts = (frame == (VIDEO_FRAMES - 1u)) ? 33u : 0u, .out = s_room,
                              .room = EMBED_SIZEOF(s_room), .size_out = &size) == WEBM_WRITTEN,
                   "a frame goes into its cluster");
        grown(s_room, size);
        // the sound of the frame
        const unsigned int samples = SOUND_RATE / VIDEO_RATE;
        check_that(EMBED_CALL(formats_vorbis_write.put, VorbisWriteCfg, .cell = sound,
                              .samples = &s_given[2u * frame * samples], .count = samples) == VORBIS_WRITTEN,
                   "the sound of a frame fits");
        unsigned long long time = 0ULL;
        while (EMBED_CALL(formats_vorbis_write.packet, VorbisWriteCfg, .cell = sound,
                          .ends = frame == (VIDEO_FRAMES - 1u), .time_out = &time, .out = &s_room[WEBM_SOUND_BEFORE],
                          .room = VORBIS_WRITE_PACKET, .size_out = &size) == VORBIS_WRITTEN)
        {
            const unsigned long long at = ((time * 1000ULL) + (SOUND_RATE / 2u)) / SOUND_RATE;
            check_that(EMBED_CALL(formats_webm.sound, WebmCfg, .bytes = size, .time = at - start, .out = s_room,
                                  .room = EMBED_SIZEOF(s_room), .size_out = &size) == WEBM_WRITTEN,
                       "a sound goes into its cluster");
            grown(s_room, size);
        }
        sounded = ((time * 1000ULL) + (SOUND_RATE / 2u)) / SOUND_RATE;
        check_that(EMBED_CALL(formats_webm.cluster, WebmCfg, .time = start,
                              .bytes = s_at - cluster - WEBM_CLUSTER_BYTES, .out = &s_file[cluster],
                              .room = WEBM_CLUSTER_BYTES, .size_out = &size) == WEBM_WRITTEN,
                   "a cluster has its bytes");
    }
    head.cues_place = s_at;
    check_that(EMBED_CALL(formats_webm.cues, WebmCfg, .cues = cues, .count = count, .out = &s_file[s_at],
                          .room = FILE_BYTES - s_at, .size_out = &size) == WEBM_WRITTEN,
               "the cues follow the last cluster");
    check_that(size == (WEBM_CUES_BYTES + ((unsigned long long)count * WEBM_CUE_BYTES)), "the cues have their size");
    s_at += size;
    head.file_bytes = s_at;
    head.time = (VIDEO_FRAMES * 1000u) / VIDEO_RATE;
    check_that((formats_webm.head(&head) == WEBM_WRITTEN) && (size == before), "the head has the same size at the end");
    file_put("square.webm", s_file, s_at);
    file_put("square.alpha", s_alphas, EMBED_SIZEOF(s_alphas));
    file_put("square.pcm", s_given, (unsigned long long)VIDEO_FRAMES * (SOUND_RATE / VIDEO_RATE) * 4ULL);
    g_platform_guard->buf_release(sound, g_view_owner);
    g_platform_guard->buf_release(alpha, g_view_owner);
    g_platform_guard->buf_release(color, g_view_owner);
}

int program_main(int word_count, char **words)
{
    static const Sound s_sounds[] = {
        {"chord", chord_made, 2u, 6u, 25.0, 60u},        {"hits", hits_made, 2u, 6u, 5.0, 150u},
        {"hits_mono", hits_made, 1u, 3u, 4.0, 70u},      {"sweep", sweep_made, 2u, 6u, 9.0, 300u},
        {"sweep_best", sweep_made, 2u, 10u, 13.0, 430u}, {"silence", silence_made, 2u, 6u, 0.0, 2u}};
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_folder("webm", s_root);
    const embed_word before = mmgr_owner_in_use(g_view_owner);
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_sounds) / EMBED_SIZEOF(s_sounds[0])); at += 1u)
    {
        sound_checked(&s_sounds[at]);
    }
    file_checked();
    check_that(mmgr_owner_in_use(g_view_owner) == before, "each cell goes back");
    return check_ended();
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// av1_test.c: the check of a video of AV1. Scenes that move, turn, fade and change at once go through the writer. The
// frame that the writer keeps for the next one is near the raster, and a scene that stays takes few bytes.
//
// Each scene goes to av1/ as an IVF file, with the planes that the writer has in a file beside it. A decoder must make
// the same planes, byte for byte. `harness.py reddo2d av1` compares them with those of two decoders.
//
// With six words after its name, the program writes one clip. The words are the file of its raw pixels, its width, its
// height, its frames in a second, a quality and an effort. The harness makes such pixels of any video
#include "../../../check/check.h"
#include "base/arith/arith.h"
#include "endian/endian.h"
#include "formats/av1/av1.h"
#include "formats/av1/av1_write.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"
#include "text/parsers/line_read.h"

#define SCENE_WIDTH 278u
#define SCENE_HEIGHT 155u
#define SCENE_PIXELS (SCENE_WIDTH * SCENE_HEIGHT)
#define SCENE_FRAMES 36u
#define SCENE_KEYS 15u
#define SCENE_FILE (SCENE_FRAMES * ((SCENE_PIXELS * 4u) + 16384u))
// the head of an IVF file, and that of each frame with the mark of a new time before it
#define IVF_HEAD 32u
#define IVF_FRAME 12u
#define IVF_MARK 2u
#define PIXEL_BYTES 4ULL

// A scene: its name, its raster, its size and its settings. `apart` is the most mean square of its luma. `bytes` is the
// most bytes that a frame after a key frame takes at the mean
typedef struct
{
    const char *name;
    void (*drawn)(Color *pixels, unsigned int width, unsigned int height, unsigned int frame);
    unsigned int width;
    unsigned int height;
    unsigned int quality;
    unsigned int effort;
    double apart;
    unsigned int bytes;
} Scene;

static Color s_pixels[SCENE_PIXELS];
static unsigned char s_file[SCENE_FILE];
static unsigned char s_planes[SCENE_FRAMES * SCENE_PIXELS * 2u];
static char s_root[PATH_MAX_LEN];

// `value` from 0 to 1 as a byte
static unsigned int unit_byte(double value)
{
    const double kept = arith_min(arith_max(value, 0.0), 1.0);
    // the value is 0 to 255
    return (unsigned int)((kept * 255.0) + 0.5);
}

// a smooth picture with no end, at `x`, `y` in pixels
static Color picture_at(double x, double y)
{
    const double red = 0.5 + (0.3 * arith_sin(x * 0.21)) + (0.2 * arith_sin(y * 0.17));
    const double green = 0.5 + (0.3 * arith_sin((x + y) * 0.13)) + (0.15 * arith_sin((x - (2.0 * y)) * 0.29));
    const double blue = 0.5 + (0.4 * arith_sin((x * 0.07) + 1.0) * arith_sin(y * 0.11));
    return RGBA(unit_byte(red), unit_byte(green), unit_byte(blue), 255u);
}

// a picture that goes across the frame by 3.25 and 1.5 pixels in a frame
static void pan_drawn(Color *pixels, unsigned int width, unsigned int height, unsigned int frame)
{
    for (unsigned int at = 0u; at < (width * height); at += 1u)
    {
        pixels[at] = picture_at((double)(at % width) + (3.25 * frame), (double)(at / width) - (1.5 * frame));
    }
}

// a disc with a pattern that turns and goes out over the right edge, on a clear ground
static void disc_drawn(Color *pixels, unsigned int width, unsigned int height, unsigned int frame)
{
    const double middle_x = 60.0 + (7.3 * frame);
    const double middle_y = 70.0 + (20.0 * arith_sin(0.3 * frame));
    const double angle = 0.09 * frame;
    const double sine = arith_sin(angle);
    const double cosine = arith_sin(angle + 1.5707963267948966);
    for (unsigned int at = 0u; at < (width * height); at += 1u)
    {
        const double x = (double)(at % width) - middle_x;
        const double y = (double)(at / width) - middle_y;
        const double edge = 40.0 - arith_hypot(x, y);
        const Color color = picture_at((x * cosine) + (y * sine), (y * cosine) - (x * sine));
        pixels[at] = (edge <= 0.0) ? 0u : ((color & 0xffffffu) | (unit_byte(edge) << 24u));
    }
}

// a picture that fades to black, whose left half stays
static void fade_drawn(Color *pixels, unsigned int width, unsigned int height, unsigned int frame)
{
    const double level = 1.0 - ((double)frame / (double)SCENE_FRAMES);
    for (unsigned int at = 0u; at < (width * height); at += 1u)
    {
        const unsigned int x = at % width;
        const Color color = picture_at((double)x, (double)(at / width));
        const double by = (x < (width / 2u)) ? 1.0 : level;
        pixels[at] = RGBA(unit_byte(by * RED_OF(color) / 255.0), unit_byte(by * GREEN_OF(color) / 255.0),
                          unit_byte(by * BLUE_OF(color) / 255.0), 255u);
    }
}

// squares of colors that a frame draws anew, with the ones of the frame before in one half
static void noise_drawn(Color *pixels, unsigned int width, unsigned int height, unsigned int frame)
{
    for (unsigned int at = 0u; at < (width * height); at += 1u)
    {
        const unsigned int square = (((at / width) / 5u) * 97u) + ((at % width) / 7u);
        const unsigned int turn = ((at % width) < (width / 2u)) ? (frame / 2u) : frame;
        unsigned int value = (square + (turn * 7919u) + 1u) * 2654435761u;
        value ^= value >> 15u;
        pixels[at] = 0xff000000u | ((value * 2246822519u) >> 8u);
    }
}

// a picture that does not change
static void still_drawn(Color *pixels, unsigned int width, unsigned int height, unsigned int frame)
{
    (void)frame;
    pan_drawn(pixels, width, height, 0u);
}

// the planes of the last frame of `work` put at `out`, without the pixels past the frame. The answer is their bytes
static unsigned long long planes_kept(const Av1Work *work, unsigned char *out)
{
    unsigned long long at = 0ULL;
    for (unsigned int plane = 0u; plane < AV1_PLANES; plane += 1u)
    {
        const unsigned int width = (plane == 0u) ? work->width : ((work->width + 1u) / 2u);
        const unsigned int height = (plane == 0u) ? work->height : ((work->height + 1u) / 2u);
        for (unsigned int y = 0u; y < height; y += 1u)
        {
            EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &out[at],
                       .src = work->last[plane].pixels + ((unsigned long long)y * work->last[plane].stride),
                       .bytes = width);
            at += width;
        }
    }
    return at;
}

// the mean of the squares of the luma of the last frame less that of its raster
static double luma_apart(const Av1Work *work)
{
    double sum = 0.0;
    for (unsigned int at = 0u; at < (work->width * work->height); at += 1u)
    {
        const unsigned int x = at % work->width;
        const unsigned int y = at / work->width;
        const double apart = (double)work->from[0].pixels[((unsigned long long)y * work->from[0].stride) + x] -
                             (double)work->last[0].pixels[((unsigned long long)y * work->last[0].stride) + x];
        sum += apart * apart;
    }
    return sum / ((double)work->width * work->height);
}

static void file_put(const char *name, const char *end, const void *bytes, unsigned long long size)
{
    char path[PATH_MAX_LEN];
    VerbaLinea line = mmgr_line_over(path, EMBED_SIZEOF(path));
    mmgr_line_put(&line, s_root);
    mmgr_line_put(&line, "/");
    mmgr_line_put(&line, name);
    mmgr_line_put(&line, end);
    check_that((mmgr_line_finish(&line) != 0u) && platform_file_written(path, bytes, size), "a scene goes to its file");
}

static void little_put(unsigned char *at, unsigned int value, unsigned int width)
{
    (void)EMBED_CALL(parva_extremitas.wr, EndianCfg, .dst = at, .val = value, .width = width);
}

// the head of an IVF file of `frames` frames at `out`
static void ivf_head_put(unsigned char *out, unsigned int width, unsigned int height, unsigned int rate,
                         unsigned int frames)
{
    EMBED_CALL(memor.set, MemoriaCfg, .dst = out, .val = 0, .bytes = IVF_HEAD);
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = out, .src = "DKIF", .bytes = 4u);
    little_put(&out[6], IVF_HEAD, MMGR_ENDIAN_16);
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &out[8], .src = "AV01", .bytes = 4u);
    little_put(&out[12], width, MMGR_ENDIAN_16);
    little_put(&out[14], height, MMGR_ENDIAN_16);
    little_put(&out[16], rate, MMGR_ENDIAN_32);
    little_put(&out[20], 1u, MMGR_ENDIAN_32);
    little_put(&out[24], frames, MMGR_ENDIAN_32);
}

// The raster put as the frame `frame` of the video in `cell`, with its head, into `out` of `room` bytes. The answer is
// the bytes, 0 for a refusal
static unsigned long long ivf_frame_put(void *cell, const Raster *raster, unsigned int frame, unsigned int key,
                                        unsigned char *out, unsigned long long room)
{
    unsigned long long size = 0ULL;
    if (EMBED_CALL(formats_av1.video_frame, Av1Cfg, .video = cell, .raster = raster, .key = key,
                   .out = &out[IVF_FRAME + IVF_MARK], .room = room - IVF_FRAME - IVF_MARK,
                   .size_out = &size) != AV1_WRITTEN)
    {
        return 0ULL;
    }
    // a frame is far below 4 GiB
    little_put(out, (unsigned int)size + IVF_MARK, MMGR_ENDIAN_32);
    little_put(&out[4], frame, MMGR_ENDIAN_32);
    little_put(&out[8], 0u, MMGR_ENDIAN_32);
    // the mark of a new time, which a WebM file does not have
    out[IVF_FRAME] = 0x12u;
    out[IVF_FRAME + 1u] = 0u;
    return IVF_FRAME + IVF_MARK + size;
}

static void scene_checked(const Scene *scene)
{
    unsigned long long bytes =
        EMBED_CALL(formats_av1.video_bytes, Av1Cfg, .width = scene->width, .height = scene->height);
    void *const cell = g_platform_guard->temporary_buf_alloc((embed_word)bytes, g_view_owner);
    check_that(
        (bytes != 0ULL) && (cell != EMBED_NULL) &&
            (EMBED_CALL(formats_av1.video_begun, Av1Cfg, .video = cell, .width = scene->width, .height = scene->height,
                        .rate = 30u, .quality = scene->quality, .effort = scene->effort) == AV1_WRITTEN),
        "a video begins");
    const Av1Work *const work = (const Av1Work *)cell;
    ivf_head_put(s_file, scene->width, scene->height, 30u, SCENE_FRAMES);
    unsigned long long at = IVF_HEAD;
    unsigned long long planes = 0ULL;
    unsigned long long after = 0ULL;
    double apart = 0.0;
    int whole = 1;
    const Raster raster = {.width = scene->width, .height = scene->height, .pixels = s_pixels};
    for (unsigned int frame = 0u; whole && (frame < SCENE_FRAMES); frame += 1u)
    {
        const unsigned int key = ((frame % SCENE_KEYS) == 0u) ? 1u : 0u;
        scene->drawn(s_pixels, scene->width, scene->height, frame);
        const unsigned long long size = ivf_frame_put(cell, &raster, frame, key, &s_file[at], SCENE_FILE - at);
        whole = size != 0ULL;
        at += size;
        after += (key == 0u) ? size : 0ULL;
        planes += planes_kept(work, &s_planes[planes]);
        const double now = luma_apart(work);
        apart = (now > apart) ? now : apart;
    }
    g_platform_guard->buf_release(cell, g_view_owner);
    check_that(whole, scene->name);
    file_put(scene->name, ".ivf", s_file, at);
    file_put(scene->name, ".yuv", s_planes, planes);
    // the frames that are not a key frame
    const unsigned int others = SCENE_FRAMES - ((SCENE_FRAMES + SCENE_KEYS - 1u) / SCENE_KEYS);
    char text[160];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, "  ");
    mmgr_line_put(&line, scene->name);
    mmgr_line_put(&line, ": mean square ");
    // both numbers are far inside an unsigned int
    mmgr_line_decimal(&line, (unsigned int)(apart + 0.5), 1u);
    mmgr_line_put(&line, ", bytes of a frame ");
    mmgr_line_decimal(&line, (unsigned int)(after / others), 1u);
    mmgr_line_ch(&line, 10);
    platform_terminal_write(0, text, mmgr_line_finish(&line));
    check_that(apart <= scene->apart, "each frame of a video is near its raster");
    check_that((after / others) <= scene->bytes, "a frame after another takes only what changed");
}

// The frames of `scene` through a video begun with `cores` processors, at `out` one after another. The answer is their
// bytes, 0 for a refusal
static unsigned long long frames_put(const Scene *scene, unsigned int cores, unsigned char *out)
{
    platform_processors_limited(cores);
    const Av1Cfg sides = {.width = scene->width, .height = scene->height};
    void *const cell = g_platform_guard->temporary_buf_alloc((embed_word)formats_av1.video_bytes(&sides), g_view_owner);
    int whole = (cell != EMBED_NULL) && (EMBED_CALL(formats_av1.video_begun, Av1Cfg, .video = cell,
                                                    .width = scene->width, .height = scene->height, .rate = 30u,
                                                    .quality = scene->quality, .effort = scene->effort) == AV1_WRITTEN);
    const Raster raster = {.width = scene->width, .height = scene->height, .pixels = s_pixels};
    unsigned long long at = 0ULL;
    for (unsigned int frame = 0u; whole && (frame < 4u); frame += 1u)
    {
        scene->drawn(s_pixels, scene->width, scene->height, frame);
        const unsigned long long size = ivf_frame_put(cell, &raster, frame, 0u, &out[at], (SCENE_FILE / 2u) - at);
        whole = size != 0ULL;
        at += size;
    }
    g_platform_guard->buf_release(cell, g_view_owner);
    platform_processors_limited(0u);
    return whole ? at : 0ULL;
}

// a file has the same bytes on each machine, whatever the count of its processors
static void cores_checked(const Scene *scene)
{
    unsigned char *const other = &s_file[SCENE_FILE / 2u];
    const unsigned long long one = frames_put(scene, 1u, s_file);
    const unsigned long long many = frames_put(scene, 0u, other);
    check_that((one != 0ULL) && (one == many) &&
                   (EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_file, .other = other, .bytes = (embed_word)one) == 0),
               "one processor and several write the same bytes");
}

// the number that the word `word` says, or 0 where it is none
static unsigned int number_of(const char *word)
{
    const char *at = word;
    unsigned long long value = 0ULL;
    // the numbers of a clip are far below 2^32
    return (line_number(&at, 0, &value) != 0) ? (unsigned int)value : 0u;
}

// The clip whose raw pixels are the file `words[1]`, written beside it as an IVF file with the planes of the writer.
// The answer is 0 where each frame went
static int clip_written(char **words)
{
    const unsigned int width = number_of(words[2]);
    const unsigned int height = number_of(words[3]);
    const unsigned int rate = number_of(words[4]);
    const unsigned long long frame_bytes = (unsigned long long)width * height * PIXEL_BYTES;
    const Av1Cfg sides = {.width = width, .height = height};
    const unsigned long long room = formats_av1.bound(&sides) + IVF_FRAME + IVF_MARK;
    unsigned long long bytes = 0ULL;
    void *const cell = g_platform_guard->temporary_buf_alloc((embed_word)formats_av1.video_bytes(&sides), g_view_owner);
    Color *const pixels = g_platform_guard->temporary_buf_alloc((embed_word)frame_bytes, g_view_owner);
    unsigned char *const out = g_platform_guard->temporary_buf_alloc((embed_word)room, g_view_owner);
    if ((frame_bytes == 0ULL) || (cell == EMBED_NULL) || (pixels == EMBED_NULL) || (out == EMBED_NULL) ||
        !platform_file_size(words[1], &bytes))
    {
        return 1;
    }
    char paths[2][PATH_MAX_LEN];
    static const char *const s_ends[2] = {".ivf", ".yuv"};
    long long files[2];
    for (unsigned int at = 0u; at < 2u; at += 1u)
    {
        VerbaLinea line = mmgr_line_over(paths[at], EMBED_SIZEOF(paths[at]));
        mmgr_line_put(&line, words[1]);
        mmgr_line_put(&line, s_ends[at]);
        files[at] = (mmgr_line_finish(&line) != 0u) ? platform_file_made(paths[at]) : -1LL;
    }
    // a clip has far fewer than 2^32 frames
    const unsigned int frames = (unsigned int)(bytes / frame_bytes);
    int whole =
        (files[0] >= 0LL) && (files[1] >= 0LL) &&
        (EMBED_CALL(formats_av1.video_begun, Av1Cfg, .video = cell, .width = width, .height = height, .rate = rate,
                    .quality = number_of(words[5]), .effort = number_of(words[6])) == AV1_WRITTEN);
    ivf_head_put(out, width, height, rate, frames);
    whole = whole && platform_file_put(files[0], out, IVF_HEAD);
    unsigned long long spent = 0ULL;
    const Raster raster = {.width = width, .height = height, .pixels = pixels};
    for (unsigned int frame = 0u; whole && (frame < frames); frame += 1u)
    {
        unsigned long long got = 0ULL;
        whole = platform_file_read_at(words[1], frame * frame_bytes, pixels, frame_bytes, &got) && (got == frame_bytes);
        const unsigned long long start = platform_clock_ns();
        // a key frame each five seconds, as in an export
        const unsigned int key = ((frame % ((rate != 0u) ? (rate * 5u) : 1u)) == 0u) ? 1u : 0u;
        const unsigned long long size = whole ? ivf_frame_put(cell, &raster, frame, key, out, room) : 0ULL;
        spent += platform_clock_ns() - start;
        whole = (size != 0ULL) && platform_file_put(files[0], out, size);
        whole = whole && platform_file_put(files[1], out, planes_kept((const Av1Work *)cell, out));
    }
    whole = platform_file_closed(files[0]) && platform_file_closed(files[1]) && whole;
    char text[80];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    // the milliseconds of a clip fit an unsigned int
    mmgr_line_decimal(&line, (unsigned int)(spent / 1000000ULL), 1u);
    mmgr_line_put(&line, " ms");
    mmgr_line_ch(&line, 10);
    platform_terminal_write(0, text, mmgr_line_finish(&line));
    g_platform_guard->buf_release(out, g_view_owner);
    g_platform_guard->buf_release(pixels, g_view_owner);
    g_platform_guard->buf_release(cell, g_view_owner);
    return whole ? 0 : 1;
}

int program_main(int word_count, char **words)
{
    static const Scene s_scenes[] = {{"pan", pan_drawn, SCENE_WIDTH, SCENE_HEIGHT, 75u, 4u, 20.0, 1500u},
                                     {"pan_low", pan_drawn, SCENE_WIDTH, SCENE_HEIGHT, 5u, 4u, 200.0, 800u},
                                     {"pan_fast", pan_drawn, 97u, 50u, 60u, 0u, 40.0, 800u},
                                     {"disc", disc_drawn, SCENE_WIDTH, SCENE_HEIGHT, 75u, 4u, 20.0, 1500u},
                                     {"disc_full", disc_drawn, SCENE_WIDTH, SCENE_HEIGHT, 100u, 6u, 4.0, 9000u},
                                     {"fade", fade_drawn, SCENE_WIDTH, SCENE_HEIGHT, 75u, 3u, 20.0, 3000u},
                                     {"noise", noise_drawn, SCENE_WIDTH, SCENE_HEIGHT, 40u, 5u, 400.0, 30000u},
                                     {"still", still_drawn, SCENE_WIDTH, SCENE_HEIGHT, 75u, 4u, 20.0, 60u},
                                     {"dot", pan_drawn, 1u, 1u, 75u, 4u, 400.0, 60u}};
    (void)pool_made(POOL_BYTES);
    if (word_count == 7)
    {
        return clip_written(words);
    }
    check_folder("av1", s_root);
    const embed_word before = mmgr_owner_in_use(g_view_owner);
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_scenes) / EMBED_SIZEOF(s_scenes[0])); at += 1u)
    {
        scene_checked(&s_scenes[at]);
    }
    cores_checked(&s_scenes[0]);
    check_that(mmgr_owner_in_use(g_view_owner) == before, "each cell of a video goes back");
    check_that(EMBED_CALL(formats_av1.video_bytes, Av1Cfg, .width = 0u, .height = 4u) == 0ULL,
               "a video with no side is a refusal");
    return check_ended();
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// vp8_video_test.c: the check of a video of VP8. Scenes that move, turn, fade and change at once go through the writer.
// The frame that the writer keeps for the next one is near the raster, and a scene that stays takes few bytes.
//
// Each scene goes to vp8_video/ as an IVF file, with the planes that the writer has in a file beside it. A decoder must
// make the same planes, byte for byte. `harness.py reddo2d vp8` compares them with those of ffmpeg
#include "../../../check/check.h"
#include "base/arith/arith.h"
#include "endian/endian.h"
#include "formats/vp8/vp8.h"
#include "formats/vp8/vp8_write.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"

#define SCENE_WIDTH 278u
#define SCENE_HEIGHT 155u
#define SCENE_PIXELS (SCENE_WIDTH * SCENE_HEIGHT)
#define SCENE_FRAMES 36u
#define SCENE_KEYS 15u
#define SCENE_FILE (SCENE_FRAMES * SCENE_PIXELS * 4u)
// the head of an IVF file, and that of each frame
#define IVF_HEAD 32u
#define IVF_FRAME 12u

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
    unsigned int mask;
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

// the planes of the last frame of `work` put after the ones before, without the pixels past the frame
static unsigned long long planes_kept(const Vp8Work *work, unsigned long long at)
{
    for (unsigned int plane = 0u; plane < 3u; plane += 1u)
    {
        const unsigned int width = (plane == 0u) ? work->width : ((work->width + 1u) / 2u);
        const unsigned int height = (plane == 0u) ? work->height : ((work->height + 1u) / 2u);
        for (unsigned int y = 0u; y < height; y += 1u)
        {
            EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &s_planes[at],
                       .src = work->last[plane].pixels + ((unsigned long long)y * work->last[plane].stride),
                       .bytes = width);
            at += width;
        }
    }
    return at;
}

// the sum of the squares of the luma of the last frame less that of its raster
static double luma_apart(const Vp8Work *work)
{
    double sum = 0.0;
    for (unsigned int index = 0u; index < (work->across * work->down); index += 1u)
    {
        const unsigned int x = (index % work->across) * VP8_MACRO;
        const unsigned int y = (index / work->across) * VP8_MACRO;
        if (work->clear[index] == 0u)
        {
            sum += vp8_error(work->before[0].pixels + ((unsigned long long)y * work->before[0].stride) + x,
                             work->before[0].stride,
                             work->last[0].pixels + ((unsigned long long)y * work->last[0].stride) + x,
                             work->last[0].stride, VP8_MACRO);
        }
    }
    return sum / ((double)(work->across * work->down) * VP8_MACRO * VP8_MACRO);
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

static void scene_checked(const Scene *scene)
{
    unsigned long long bytes =
        EMBED_CALL(formats_vp8.video_bytes, Vp8Cfg, .width = scene->width, .height = scene->height);
    void *const cell = g_platform_guard->temporary_buf_alloc((embed_word)bytes, g_view_owner);
    check_that(
        (bytes != 0ULL) && (cell != EMBED_NULL) &&
            (EMBED_CALL(formats_vp8.video_begun, Vp8Cfg, .video = cell, .width = scene->width, .height = scene->height,
                        .quality = scene->quality, .effort = scene->effort) == VP8_WRITTEN),
        "a video begins");
    const Vp8Work *const work = (const Vp8Work *)cell;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = s_file, .val = 0, .bytes = IVF_HEAD);
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_file, .src = "DKIF", .bytes = 4u);
    little_put(&s_file[6], IVF_HEAD, MMGR_ENDIAN_16);
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &s_file[8], .src = "VP80", .bytes = 4u);
    little_put(&s_file[12], scene->width, MMGR_ENDIAN_16);
    little_put(&s_file[14], scene->height, MMGR_ENDIAN_16);
    little_put(&s_file[16], 30u, MMGR_ENDIAN_32);
    little_put(&s_file[20], 1u, MMGR_ENDIAN_32);
    little_put(&s_file[24], SCENE_FRAMES, MMGR_ENDIAN_32);
    unsigned long long at = IVF_HEAD;
    unsigned long long planes = 0ULL;
    unsigned long long after = 0ULL;
    double apart = 0.0;
    int whole = 1;
    const Raster raster = {.width = scene->width, .height = scene->height, .pixels = s_pixels};
    for (unsigned int frame = 0u; whole && (frame < SCENE_FRAMES); frame += 1u)
    {
        const unsigned int key = ((frame % SCENE_KEYS) == 0u) ? 1u : 0u;
        unsigned long long size = 0ULL;
        scene->drawn(s_pixels, scene->width, scene->height, frame);
        whole = EMBED_CALL(formats_vp8.video_frame, Vp8Cfg, .video = cell, .raster = &raster, .key = key,
                           .mask = scene->mask, .out = &s_file[at + IVF_FRAME], .room = SCENE_FILE - at - IVF_FRAME,
                           .size_out = &size, .owner = g_view_owner) == VP8_WRITTEN;
        // a frame is far below 4 GiB
        little_put(&s_file[at], (unsigned int)size, MMGR_ENDIAN_32);
        little_put(&s_file[at + 4u], frame, MMGR_ENDIAN_32);
        little_put(&s_file[at + 8u], 0u, MMGR_ENDIAN_32);
        at += IVF_FRAME + size;
        after += (key == 0u) ? size : 0ULL;
        planes = planes_kept(work, planes);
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

int program_main(int word_count, char **words)
{
    static const Scene s_scenes[] = {{"pan", pan_drawn, SCENE_WIDTH, SCENE_HEIGHT, 75u, 4u, 0u, 20.0, 1500u},
                                     {"pan_low", pan_drawn, SCENE_WIDTH, SCENE_HEIGHT, 5u, 4u, 0u, 200.0, 800u},
                                     {"pan_fast", pan_drawn, 97u, 50u, 60u, 0u, 0u, 40.0, 800u},
                                     {"disc", disc_drawn, SCENE_WIDTH, SCENE_HEIGHT, 75u, 4u, 0u, 20.0, 1500u},
                                     {"disc_alpha", disc_drawn, SCENE_WIDTH, SCENE_HEIGHT, 90u, 4u, 1u, 20.0, 600u},
                                     {"disc_full", disc_drawn, SCENE_WIDTH, SCENE_HEIGHT, 100u, 6u, 0u, 4.0, 9000u},
                                     {"fade", fade_drawn, SCENE_WIDTH, SCENE_HEIGHT, 75u, 3u, 0u, 20.0, 3000u},
                                     {"noise", noise_drawn, SCENE_WIDTH, SCENE_HEIGHT, 40u, 5u, 0u, 400.0, 30000u},
                                     {"still", still_drawn, SCENE_WIDTH, SCENE_HEIGHT, 75u, 4u, 0u, 20.0, 60u},
                                     {"dot", pan_drawn, 1u, 1u, 75u, 4u, 0u, 400.0, 60u}};
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_folder("vp8_video", s_root);
    const embed_word before = mmgr_owner_in_use(g_view_owner);
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_scenes) / EMBED_SIZEOF(s_scenes[0])); at += 1u)
    {
        scene_checked(&s_scenes[at]);
    }
    check_that(mmgr_owner_in_use(g_view_owner) == before, "each cell of a video goes back");
    check_that(EMBED_CALL(formats_vp8.video_bytes, Vp8Cfg, .width = 0u, .height = 4u) == 0ULL,
               "a video with no side is a refusal");
    return check_ended();
}

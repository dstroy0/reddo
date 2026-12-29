// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// mpeg4_test.c: the check of a video of MPEG-4 Visual. The scenes of video_scenes.h go through the writer. The frame
// that the writer keeps for the next one is near the raster, and a scene that stays takes few bytes.
//
// Each scene goes to mpeg4/ as an AVI and as a MOV, with the planes that the writer has in a file beside them. A reader
// must make about the same planes. `harness.py reddo2d mpeg4` compares them with those of the reader of the system
#include "../../../check/check.h"
#include "formats/avi/avi.h"
#include "formats/mov/mov.h"
#include "formats/mpeg4/mpeg4.h"
#include "formats/mpeg4/mpeg4_internal.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"
#include "video_scenes.h"

#define SCENE_RATE 30u
// the frames that a scene holds at its end
#define SCENE_HELD 3u
#define SCENE_ALL (SCENE_FRAMES + SCENE_HELD)
#define SCENE_FILE (SCENE_ALL * SCENE_PIXELS * 6u)
// the room of the head and of the end of a file
#define FILE_ENDS 8192u

// A scene: its name, its raster, its sides and its quality. `apart` is the most mean square of its luma. `bytes` is the
// most bytes that a frame after a key frame takes at the mean
typedef struct
{
    const char *name;
    void (*drawn)(Color *pixels, unsigned int width, unsigned int height, unsigned int frame);
    unsigned int width;
    unsigned int height;
    unsigned int quality;
    double apart;
    unsigned int bytes;
} Scene;

static Color s_pixels[SCENE_PIXELS];
static Color s_shown[SCENE_PIXELS];
static unsigned char s_data[SCENE_FILE];
static unsigned char s_file[SCENE_FILE + (2u * FILE_ENDS)];
static unsigned char s_planes[SCENE_ALL * (SCENE_PIXELS + SCENE_WIDTH) * 2u];
static char s_root[PATH_MAX_LEN];

// the planes of the last frame of `work` put at `out`, without the pixels past the frame. The answer is their bytes
static unsigned long long planes_kept(const Mpeg4Work *work, unsigned char *out)
{
    unsigned long long at = 0ULL;
    for (unsigned int plane = 0u; plane < MPEG4_PLANES; plane += 1u)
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
static double luma_apart(const Mpeg4Work *work)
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

// the frames of `scene`, whose data is at s_data, written as an AVI
static void avi_put(const Scene *scene, const unsigned int *sizes, const unsigned int *keys, unsigned int keys_count)
{
    unsigned long long size = 0ULL;
    AviCfg avi = {.width = MPEG4_EVEN(scene->width),
                  .height = MPEG4_EVEN(scene->height),
                  .rate = SCENE_RATE,
                  .encoding = AVI_MPEG4,
                  .keys = keys,
                  .keys_count = keys_count,
                  .frames = SCENE_ALL,
                  .sizes = sizes,
                  .out = s_file,
                  .room = EMBED_SIZEOF(s_file),
                  .size_out = &size};
    int whole = formats_avi.head(&avi) == AVI_WRITTEN;
    unsigned long long at = size;
    unsigned long long from = 0ULL;
    for (unsigned int frame = 0u; whole && (frame < SCENE_ALL); frame += 1u)
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &s_file[at + AVI_CHUNK_BYTES], .src = &s_data[from],
                   .bytes = sizes[frame]);
        avi.bytes = sizes[frame];
        avi.out = &s_file[at];
        avi.room = EMBED_SIZEOF(s_file) - at;
        whole = formats_avi.frame(&avi) == AVI_WRITTEN;
        at += size;
        from += sizes[frame];
    }
    avi.out = &s_file[at];
    avi.room = EMBED_SIZEOF(s_file) - at;
    check_that(whole && (formats_avi.end(&avi) == AVI_WRITTEN), "the frames go into an AVI");
    file_put(scene->name, ".avi", s_file, at + size);
}

// the same frames written as a MOV
static void mov_put(const Scene *scene, const unsigned int *sizes, const unsigned int *keys, unsigned int keys_count,
                    const unsigned char *setup, unsigned int setup_bytes)
{
    unsigned long long size = 0ULL;
    MovCfg mov = {.width = MPEG4_EVEN(scene->width),
                  .height = MPEG4_EVEN(scene->height),
                  .rate = SCENE_RATE,
                  .encoding = MOV_MPEG4,
                  .keys = keys,
                  .keys_count = keys_count,
                  .setup = setup,
                  .setup_bytes = setup_bytes,
                  .frames = SCENE_ALL,
                  .sizes = sizes,
                  .out = s_file,
                  .room = EMBED_SIZEOF(s_file),
                  .size_out = &size};
    int whole = formats_mov.head(&mov) == MOV_WRITTEN;
    unsigned long long at = size;
    for (unsigned int frame = 0u; frame < SCENE_ALL; frame += 1u)
    {
        at += sizes[frame];
    }
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &s_file[size], .src = s_data, .bytes = (embed_word)(at - size));
    mov.out = &s_file[at];
    mov.room = EMBED_SIZEOF(s_file) - at;
    whole = whole && (formats_mov.end(&mov) == MOV_WRITTEN);
    check_that(whole, "the frames go into a MOV");
    file_put(scene->name, ".mov", s_file, at + size);
}

static void scene_checked(const Scene *scene)
{
    const Mpeg4Cfg sides = {.width = scene->width, .height = scene->height};
    const unsigned long long bytes = formats_mpeg4.video_bytes(&sides);
    void *const cell = g_platform_guard->temporary_buf_alloc((embed_word)bytes, g_view_owner);
    const unsigned long long room = formats_mpeg4.bound(&sides);
    unsigned char *const out = g_platform_guard->temporary_buf_alloc((embed_word)room, g_view_owner);
    check_that(
        (bytes != 0ULL) && (cell != EMBED_NULL) && (out != EMBED_NULL) &&
            (EMBED_CALL(formats_mpeg4.video_begun, Mpeg4Cfg, .video = cell, .width = scene->width,
                        .height = scene->height, .rate = SCENE_RATE, .quality = scene->quality) == MPEG4_WRITTEN),
        "a video begins");
    const Mpeg4Work *const work = (const Mpeg4Work *)cell;
    unsigned char setup[MPEG4_SETUP];
    unsigned long long setup_bytes = 0ULL;
    check_that(EMBED_CALL(formats_mpeg4.setup, Mpeg4Cfg, .video = cell, .out = setup, .room = EMBED_SIZEOF(setup),
                          .size_out = &setup_bytes) == MPEG4_WRITTEN,
               "a video has its setup");
    unsigned int sizes[SCENE_ALL];
    unsigned int keys[SCENE_ALL];
    unsigned int keys_count = 0u;
    unsigned long long at = 0ULL;
    unsigned long long planes = 0ULL;
    unsigned long long after = 0ULL;
    double apart = 0.0;
    int whole = 1;
    const Raster raster = {.width = scene->width, .height = scene->height, .pixels = s_pixels};
    const Raster shown = {.width = scene->width, .height = scene->height, .pixels = s_shown};
    for (unsigned int frame = 0u; whole && (frame < SCENE_ALL); frame += 1u)
    {
        const int held = frame >= SCENE_FRAMES;
        const unsigned int key = (!held && ((frame % SCENE_KEYS) == 0u)) ? 1u : 0u;
        unsigned long long size = 0ULL;
        const Mpeg4Cfg now = {
            .video = cell, .raster = &raster, .shown = &shown, .key = key, .out = out, .room = room, .size_out = &size};
        if (!held)
        {
            scene->drawn(s_pixels, scene->width, scene->height, frame);
        }
        whole = (held ? formats_mpeg4.video_held(&now) : formats_mpeg4.video_frame(&now)) == MPEG4_WRITTEN;
        whole = whole && ((at + size) <= SCENE_FILE);
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &s_data[at], .src = out, .bytes = whole ? (embed_word)size : 0u);
        at += size;
        // a frame of a scene is far below 4 GiB
        sizes[frame] = (unsigned int)size;
        keys[keys_count] = frame;
        keys_count += key;
        after += (!held && (key == 0u)) ? size : 0ULL;
        planes += planes_kept(work, &s_planes[planes]);
        const double off = luma_apart(work);
        apart = (off > apart) ? off : apart;
    }
    check_that(whole, scene->name);
    g_platform_guard->buf_release(out, g_view_owner);
    g_platform_guard->buf_release(cell, g_view_owner);
    file_put(scene->name, ".yuv", s_planes, planes);
    avi_put(scene, sizes, keys, keys_count);
    // the setup is at most MPEG4_SETUP bytes
    mov_put(scene, sizes, keys, keys_count, setup, (unsigned int)setup_bytes);
    // the frames that are not a key frame
    const unsigned int others = SCENE_FRAMES - keys_count;
    char text[160];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, "  ");
    mmgr_line_put(&line, scene->name);
    mmgr_line_put(&line, ": mean square ");
    // both numbers are far inside an unsigned int
    mmgr_line_decimal(&line, (unsigned int)(apart + 0.5), 1u);
    mmgr_line_put(&line, ", bytes of a key frame ");
    mmgr_line_decimal(&line, sizes[0], 1u);
    mmgr_line_put(&line, ", of another ");
    mmgr_line_decimal(&line, (unsigned int)(after / others), 1u);
    mmgr_line_ch(&line, 10);
    platform_terminal_write(0, text, mmgr_line_finish(&line));
    check_that(apart <= scene->apart, "each frame of a video is near its raster");
    check_that((after / others) <= scene->bytes, "a frame after another takes only what changed");
    check_that(sizes[SCENE_FRAMES] <= (((scene->width + 15u) / 16u) * ((scene->height + 15u) / 16u) / 8u) + 16u,
               "a frame that holds takes a bit for each macroblock");
}

// The first frames of `scene` through a video begun with `cores` processors, at `out` one after another. The answer is
// their bytes, 0 for a refusal
static unsigned long long frames_put(const Scene *scene, unsigned int cores, unsigned char *out)
{
    platform_processors_limited(cores);
    const Mpeg4Cfg sides = {.width = scene->width, .height = scene->height};
    void *const cell =
        g_platform_guard->temporary_buf_alloc((embed_word)formats_mpeg4.video_bytes(&sides), g_view_owner);
    int whole = (cell != EMBED_NULL) &&
                (EMBED_CALL(formats_mpeg4.video_begun, Mpeg4Cfg, .video = cell, .width = scene->width,
                            .height = scene->height, .rate = SCENE_RATE, .quality = scene->quality) == MPEG4_WRITTEN);
    const Raster raster = {.width = scene->width, .height = scene->height, .pixels = s_pixels};
    unsigned long long at = 0ULL;
    for (unsigned int frame = 0u; whole && (frame < 4u); frame += 1u)
    {
        unsigned long long size = 0ULL;
        scene->drawn(s_pixels, scene->width, scene->height, frame);
        whole = EMBED_CALL(formats_mpeg4.video_frame, Mpeg4Cfg, .video = cell, .raster = &raster, .out = &out[at],
                           .room = (SCENE_FILE / 2u) - at, .size_out = &size) == MPEG4_WRITTEN;
        at += size;
    }
    g_platform_guard->buf_release(cell, g_view_owner);
    platform_processors_limited(0u);
    return whole ? at : 0ULL;
}

// a file has the same bytes on each machine, whatever the count of its processors
static void cores_checked(const Scene *scene)
{
    unsigned char *const other = &s_data[SCENE_FILE / 2u];
    const unsigned long long one = frames_put(scene, 1u, s_data);
    const unsigned long long many = frames_put(scene, 0u, other);
    check_that((one != 0ULL) && (one == many) &&
                   (EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_data, .other = other, .bytes = (embed_word)one) == 0),
               "one processor and several write the same bytes");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    static const Scene s_scenes[] = {{"even", pan_drawn, 256u, 144u, 75u, 40.0, 4000u},
                                     {"even_low", pan_drawn, 240u, 136u, 10u, 200.0, 4000u},
                                     {"pan", pan_drawn, SCENE_WIDTH, SCENE_HEIGHT, 75u, 40.0, 4000u},
                                     {"pan_low", pan_drawn, SCENE_WIDTH, SCENE_HEIGHT, 5u, 200.0, 1500u},
                                     {"pan_fast", pan_drawn, 97u, 50u, 60u, 80.0, 1200u},
                                     {"disc", disc_drawn, SCENE_WIDTH, SCENE_HEIGHT, 75u, 40.0, 3000u},
                                     {"disc_full", disc_drawn, SCENE_WIDTH, SCENE_HEIGHT, 100u, 3.0, 12000u},
                                     {"fade", fade_drawn, SCENE_WIDTH, SCENE_HEIGHT, 75u, 30.0, 4000u},
                                     {"noise", noise_drawn, SCENE_WIDTH, SCENE_HEIGHT, 40u, 300.0, 40000u},
                                     {"still", still_drawn, SCENE_WIDTH, SCENE_HEIGHT, 75u, 30.0, 400u},
                                     {"dot", pan_drawn, 1u, 1u, 75u, 400.0, 60u}};
    (void)pool_made(POOL_BYTES);
    check_folder("mpeg4", s_root);
    const embed_word before = mmgr_owner_in_use(g_view_owner);
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_scenes) / EMBED_SIZEOF(s_scenes[0])); at += 1u)
    {
        scene_checked(&s_scenes[at]);
    }
    cores_checked(&s_scenes[0]);
    check_that(mmgr_owner_in_use(g_view_owner) == before, "each cell of a video goes back");
    check_that(EMBED_CALL(formats_mpeg4.video_bytes, Mpeg4Cfg, .width = 0u, .height = 4u) == 0ULL,
               "a video with no side is a refusal");
    return check_ended();
}

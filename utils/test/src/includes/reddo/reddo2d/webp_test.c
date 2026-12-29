// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// webp_test.c: the check of the WebP writer. Images of each kind go to files at each effort. They have one pixel, few
// colors, 256 colors, a ramp with an alpha, noise, or a picture of the manual. The pixels of each image go beside its
// file, and `harness.py reddo2d webp` compares the two through libwebp
#include "../../../check/check.h"
#include "formats/png/png.h"
#include "formats/webp/webp.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"

#define CHECK_SIDE 1600u
#define CHECK_ROOM (9u * CHECK_SIDE * CHECK_SIDE)

static char s_root[PATH_MAX_LEN];
static Color s_pixels[CHECK_SIDE * CHECK_SIDE];
static unsigned char s_file[CHECK_ROOM];
static Raster s_raster = {.pixels = s_pixels};
static unsigned int s_random = 1u;

// the path of the file `name` in the folder of the check, with `effort` and `end` after the name
static void path_of(const char *name, unsigned int effort, const char *end, char *path)
{
    VerbaLinea line = mmgr_line_over(path, PATH_MAX_LEN);
    mmgr_line_put(&line, s_root);
    mmgr_line_ch(&line, '/');
    mmgr_line_put(&line, name);
    mmgr_line_ch(&line, '_');
    mmgr_line_decimal(&line, effort, 1u);
    mmgr_line_put(&line, end);
    (void)mmgr_line_finish(&line);
}

// the raster of the check written in the lossy form at some qualities and efforts
static void lossy_checked(const char *name)
{
    static const unsigned int s_settings[][2] = {{0u, 4u},  {50u, 4u}, {75u, 0u}, {75u, 4u},
                                                 {75u, 6u}, {90u, 4u}, {100u, 4u}};
    char path[PATH_MAX_LEN];
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_settings) / EMBED_SIZEOF(s_settings[0])); at += 1u)
    {
        unsigned long long size = 0ULL;
        WebpCfg webp = {.width = s_raster.width,
                        .height = s_raster.height,
                        .raster = &s_raster,
                        .effort = s_settings[at][1],
                        .lossy = 1,
                        .quality = s_settings[at][0],
                        .out = s_file,
                        .size_out = &size,
                        .owner = g_view_owner};
        webp.room = formats_webp.bound(&webp);
        check_that((webp.room != 0ULL) && (webp.room <= CHECK_ROOM), name);
        check_that(formats_webp.written(&webp) == WEBP_WRITTEN, name);
        path_of(name, (1000u * s_settings[at][0]) + s_settings[at][1], ".lossy.webp", path);
        check_that(platform_file_written(path, s_file, size), name);
    }
}

// the raster of the check written at each effort, with its pixels beside each file
static void image_checked(const char *name)
{
    char path[PATH_MAX_LEN];
    for (unsigned int effort = 0u; effort <= WEBP_EFFORT_MOST; effort += 1u)
    {
        unsigned long long size = 0ULL;
        WebpCfg webp = {.width = s_raster.width,
                        .height = s_raster.height,
                        .raster = &s_raster,
                        .effort = effort,
                        .out = s_file,
                        .size_out = &size,
                        .owner = g_view_owner};
        webp.room = formats_webp.bound(&webp);
        check_that((webp.room != 0ULL) && (webp.room <= CHECK_ROOM), name);
        check_that(formats_webp.written(&webp) == WEBP_WRITTEN, name);
        path_of(name, effort, ".webp", path);
        check_that(platform_file_written(path, s_file, size), name);
    }
    path_of(name, 0u, ".raw", path);
    check_that(platform_file_written(path, s_pixels,
                                     (unsigned long long)s_raster.width * s_raster.height * EMBED_SIZEOF(Color)),
               name);
    lossy_checked(name);
}

// the next number of a row that looks like noise
static unsigned int noise(void)
{
    s_random = (s_random * 1664525u) + 1013904223u;
    return s_random >> 8u;
}

// a raster of `width` by `height` of `colors` colors in blocks, or of noise where `colors` is 0
static void image_made(unsigned int width, unsigned int height, unsigned int colors)
{
    s_raster.width = width;
    s_raster.height = height;
    for (unsigned int y = 0u; y < height; y += 1u)
    {
        for (unsigned int x = 0u; x < width; x += 1u)
        {
            const unsigned int place = (((x / 3u) * 7u) + ((y / 5u) * 11u)) % ((colors == 0u) ? 1u : colors);
            s_pixels[(y * width) + x] =
                (colors == 0u) ? ((noise() << 16u) ^ noise()) : (0xff000000u | (place * 0x00030507u));
        }
    }
}

// a ramp of `width` by `height` whose alpha grows down
static void ramp_made(unsigned int width, unsigned int height)
{
    s_raster.width = width;
    s_raster.height = height;
    for (unsigned int y = 0u; y < height; y += 1u)
    {
        for (unsigned int x = 0u; x < width; x += 1u)
        {
            s_pixels[(y * width) + x] = RGBA((x * 255u) / width, y & 255u, (x + y) & 255u, (y * 255u) / height);
        }
    }
}

// the picture `relative` of the tree read into the raster
static int picture_read(const char *relative)
{
    char path[PATH_MAX_LEN];
    VerbaLinea line = mmgr_line_over(path, PATH_MAX_LEN);
    mmgr_line_put(&line, s_root);
    mmgr_line_put(&line, "/../../../");
    mmgr_line_put(&line, relative);
    (void)mmgr_line_finish(&line);
    unsigned long long size = 0ULL;
    return platform_file_read(path, s_file, CHECK_ROOM, &size) &&
           (EMBED_CALL(formats_png.read, PngCfg, .bytes = s_file, .size = size, .raster = &s_raster,
                       .capacity = CHECK_SIDE * CHECK_SIDE, .width_max = CHECK_SIDE, .height_max = CHECK_SIDE,
                       .owner = g_view_owner) == PNG_READ);
}

int program_main(int word_count, char **words)
{
    static const unsigned int s_sizes[][3] = {{1u, 1u, 1u},       {2u, 1u, 2u},    {1u, 9u, 3u},    {33u, 17u, 2u},
                                              {35u, 20u, 4u},     {40u, 31u, 16u}, {61u, 50u, 17u}, {300u, 200u, 256u},
                                              {300u, 200u, 400u}, {5u, 3u, 0u},    {100u, 80u, 0u}};
    static const char *const s_names[] = {"one",  "pair", "column", "two",  "four", "sixteen",
                                          "more", "full", "over",   "dust", "noise"};
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_folder("webp", s_root);
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_names) / EMBED_SIZEOF(s_names[0])); at += 1u)
    {
        image_made(s_sizes[at][0], s_sizes[at][1], s_sizes[at][2]);
        image_checked(s_names[at]);
    }
    ramp_made(257u, 140u);
    image_checked("ramp");
    check_that(picture_read("docs/images/game_lights.png"), "a picture of few colors reads");
    image_checked("lights");
    check_that(picture_read("docs/images/color_pane.png"), "a picture of many colors reads");
    image_checked("pane");
    return check_ended();
}

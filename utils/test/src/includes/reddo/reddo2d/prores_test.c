// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// prores_test.c: the check of the ProRes writer. Pictures of each kind and of odd sides go through it. The colors that
// a reader makes of a frame are near those that went in, and the alpha is the same.
//
// Each picture goes to prores/ as a QuickTime file of one frame, with the pixels that a reader makes beside it.
// `harness.py reddo2d prores` compares them with those of ffmpeg
#include "../../../check/check.h"
#include "base/arith/arith.h"
#include "formats/mov/mov.h"
#include "formats/prores/prores.h"
#include "platform/platform.h"
#include "platform/platform_pool.h"

#define CHECK_SIDE 400u
#define CHECK_PIXELS (CHECK_SIDE * CHECK_SIDE)
#define CHECK_FILE (CHECK_PIXELS * 9u)

static Color s_pixels[CHECK_PIXELS];
static Color s_shown[CHECK_PIXELS];
static unsigned char s_file[CHECK_FILE];
static char s_root[PATH_MAX_LEN];

// a picture: its name, its sides, its quality, what draws it, and the most mean square of its colors
typedef struct
{
    const char *name;
    unsigned int width;
    unsigned int height;
    unsigned int quality;
    Color (*drawn)(double x, double y);
    double apart;
} Picture;

static unsigned int unit_byte(double value)
{
    // the value is 0 to 255
    return (unsigned int)((arith_clamp(value, 0.0, 1.0) * 255.0) + 0.5);
}

static Color slope_drawn(double x, double y)
{
    return RGBA(unit_byte(x / 200.0), unit_byte(y / 150.0), unit_byte(0.5 + (0.5 * arith_sin((x + y) * 0.05))), 255u);
}

// a disc with a soft edge on a clear ground
static Color disc_drawn(double x, double y)
{
    const double edge = (40.0 - arith_hypot(x - 60.0, y - 50.0)) / 6.0;
    const Color color = slope_drawn(x, y);
    return (edge <= 0.0) ? 0u : ((color & 0xffffffu) | (unit_byte(edge) << 24u));
}

static Color noise_drawn(double x, double y)
{
    // both places are whole and small
    unsigned int value = (((unsigned int)y * 1013u) + (unsigned int)x + 1u) * 2654435761u;
    value ^= value >> 15u;
    value *= 2246822519u;
    return value ^ (value >> 13u);
}

static void file_put(const char *name, const char *end, const void *bytes, unsigned long long size)
{
    char path[PATH_MAX_LEN];
    VerbaLinea line = mmgr_line_over(path, EMBED_SIZEOF(path));
    mmgr_line_put(&line, s_root);
    mmgr_line_put(&line, "/");
    mmgr_line_put(&line, name);
    mmgr_line_put(&line, end);
    check_that((mmgr_line_finish(&line) != 0u) && platform_file_written(path, bytes, size), "a frame goes to its file");
}

// the frame of `size` bytes at MOV_HEAD_BYTES of the file as a QuickTime file of one frame
static void movie_put(const Picture *picture, unsigned long long size)
{
    // a frame of the check is far below 4 GiB
    const unsigned int sizes[1] = {(unsigned int)size};
    unsigned long long end = 0ULL;
    MovCfg mov = {.width = picture->width,
                  .height = picture->height,
                  .rate = 30u,
                  .encoding = MOV_PRORES,
                  .frames = 1u,
                  .sizes = sizes,
                  .out = s_file + MOV_HEAD_BYTES + size,
                  .room = CHECK_FILE - MOV_HEAD_BYTES - size,
                  .size_out = &end};
    check_that(formats_mov.end(&mov) == MOV_WRITTEN, "the file has its end");
    unsigned long long head = 0ULL;
    mov.out = s_file;
    mov.room = MOV_HEAD_BYTES;
    mov.size_out = &head;
    check_that((formats_mov.head(&mov) == MOV_WRITTEN) && (head == MOV_HEAD_BYTES), "the file has its head");
    file_put(picture->name, ".mov", s_file, MOV_HEAD_BYTES + size + end);
}

static void picture_checked(const Picture *picture)
{
    const unsigned int count = picture->width * picture->height;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        s_pixels[at] = picture->drawn((double)(at % picture->width), (double)(at / picture->width));
    }
    const Raster raster = {.width = picture->width, .height = picture->height, .pixels = s_pixels};
    const Raster shown = {.width = picture->width, .height = picture->height, .pixels = s_shown};
    unsigned long long size = 0ULL;
    const unsigned long long bound =
        EMBED_CALL(formats_prores.bound, ProresCfg, .width = picture->width, .height = picture->height);
    check_that((bound != 0ULL) && (bound <= (CHECK_FILE - MOV_HEAD_BYTES)) &&
                   (EMBED_CALL(formats_prores.frame, ProresCfg, .raster = &raster, .shown = &shown,
                               .quality = picture->quality, .out = s_file + MOV_HEAD_BYTES, .room = bound,
                               .size_out = &size, .owner = g_view_owner) == PRORES_WRITTEN),
               picture->name);
    double sum = 0.0;
    int alphas = 1;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        const Color one = s_pixels[at];
        const Color other = s_shown[at];
        alphas = alphas && (ALPHA_OF(one) == ALPHA_OF(other));
        const double apart[3] = {(double)RED_OF(one) - (double)RED_OF(other),
                                 (double)GREEN_OF(one) - (double)GREEN_OF(other),
                                 (double)BLUE_OF(one) - (double)BLUE_OF(other)};
        sum += (ALPHA_OF(one) == 0u) ? 0.0
                                     : (((apart[0] * apart[0]) + (apart[1] * apart[1]) + (apart[2] * apart[2])) / 3.0);
    }
    sum /= (double)count;
    char text[160];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, "  ");
    mmgr_line_put(&line, picture->name);
    mmgr_line_put(&line, ": mean square in hundredths ");
    // both numbers are far inside an unsigned int
    mmgr_line_decimal(&line, (unsigned int)((sum * 100.0) + 0.5), 1u);
    mmgr_line_put(&line, ", bytes ");
    mmgr_line_decimal(&line, (unsigned int)size, 1u);
    mmgr_line_ch(&line, 10);
    platform_terminal_write(0, text, mmgr_line_finish(&line));
    check_that(alphas, "a frame has each alpha as it was");
    check_that(sum <= picture->apart, "a frame has its colors near those that went in");
    file_put(picture->name, ".raw", s_shown, (unsigned long long)count * EMBED_SIZEOF(Color));
    movie_put(picture, size);
}

int program_main(int word_count, char **words)
{
    static const Picture s_pictures[] = {
        {"slope", 317u, 201u, 90u, slope_drawn, 1.0},     {"slope_best", 317u, 201u, 100u, slope_drawn, 0.5},
        {"slope_low", 317u, 201u, 1u, slope_drawn, 60.0}, {"disc", 128u, 128u, 90u, disc_drawn, 1.0},
        {"noise", 129u, 47u, 100u, noise_drawn, 1.0},     {"noise_low", 129u, 47u, 30u, noise_drawn, 400.0},
        {"dot", 1u, 1u, 90u, slope_drawn, 4.0},           {"bar", 16u, 17u, 80u, slope_drawn, 6.0}};
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_folder("prores", s_root);
    const embed_word before = mmgr_owner_in_use(g_view_owner);
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_pictures) / EMBED_SIZEOF(s_pictures[0])); at += 1u)
    {
        picture_checked(&s_pictures[at]);
    }
    unsigned long long size = 7ULL;
    const Raster raster = {.width = 40u, .height = 40u, .pixels = s_pixels};
    check_that((EMBED_CALL(formats_prores.frame, ProresCfg, .raster = &raster, .quality = 90u, .out = s_file,
                           .room = 200ULL, .size_out = &size, .owner = g_view_owner) == PRORES_LARGE) &&
                   (size == 7ULL) &&
                   (EMBED_CALL(formats_prores.frame, ProresCfg, .raster = &raster, .quality = 101u, .out = s_file,
                               .room = CHECK_FILE, .size_out = &size, .owner = g_view_owner) == PRORES_RANGE) &&
                   (EMBED_CALL(formats_prores.bound, ProresCfg, .width = 0u, .height = 9u) == 0ULL),
               "a room too small, a quality past the best and a side of 0 are refusals");
    check_that(mmgr_owner_in_use(g_view_owner) == before, "each cell of a frame goes back");
    return check_ended();
}

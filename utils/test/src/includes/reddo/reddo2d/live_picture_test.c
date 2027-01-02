// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// live_picture_test.c: the check that a large image on a mesh looks the same live as in baked frames. Two games show
// one mesh of nine vertices on two bones, with a picture of 160 pixels a side. The skeleton of the first game also has
// a dot, and thus it plays live. The second one has images alone, and it plays its baked frames.
//
// Each game draws at the scales 1 and 3. The check counts the pixels that differ past a small step. It writes the two
// pictures of each scale next to the games, where a person can look at them
#include "../../../../../../includes/reddo/reddo2d/answer.h"
#include "../../../../../../includes/reddo/reddo2d/png_write.h"
#include "../../../../../../includes/reddo/reddo2d/runner.h"
#include "../../../check/check.h"
#include "platform/platform.h"

// the side of the picture, and the sides of the view
#define LOOK_SIDE 160u
#define LOOK_WIDTH 240u
#define LOOK_HEIGHT 200u
#define LOOK_SCALE 3u
// the most step of a channel between two pixels that count as the same
#define LOOK_STEP 3

static Reddo2dRunner s_runner;
static Color s_picture[LOOK_SIDE * LOOK_SIDE];
static Color s_kept[LOOK_WIDTH * LOOK_HEIGHT * LOOK_SCALE * LOOK_SCALE];
static unsigned char s_png[8u << 20u];
static char s_folder[PATH_MAX_LEN];

static const char s_bones[] = "x -120\ny -100\nsize 240 200\nfps 2\nimages art\n"
                              "bone root rotation 7\nbone root.top x 3 y -10 rotation 24\n"
                              "slot root.body attachment look\n";
static const char s_mesh[] = "skin default\n"
                             "attachment root.body.look mesh path rings width 160 height 160\n"
                             "uvs 0 0 0.5 0 1 0 0 0.5 0.5 0.5 1 0.5 0 1 0.5 1 1 1\n"
                             "triangles 0 1 3 3 1 4 1 2 4 4 2 5 3 4 6 6 4 7 4 5 7 7 5 8\n"
                             "vertices 1 root.top -70 -62 1\nvertices 1 root.top 0 -68 1\n"
                             "vertices 1 root.top 66 -60 1\n"
                             "vertices 2 root -71 -4 0.5 root.top -70 6 0.5\n"
                             "vertices 2 root 2 0 0.5 root.top 0 9 0.5\n"
                             "vertices 2 root 72 5 0.5 root.top 70 8 0.5\n"
                             "vertices 1 root -68 70 1\nvertices 1 root 0 74 1\nvertices 1 root 70 68 1\nend\n";
// the dot lies far outside the view
static const char s_dot[] = "attachment root.dot.dot region\ndot 400 0 color ff0000ff stroke 2\nend\n";

// the file `name` of the folder of the check written with the texts at `parts`, whose last one is EMBED_NULL
static void text_written(const char *name, const char *const *parts)
{
    char path[PATH_MAX_LEN];
    VerbaLinea line = mmgr_line_over(path, EMBED_SIZEOF(path));
    mmgr_line_put(&line, s_folder);
    mmgr_line_put(&line, name);
    (void)mmgr_line_finish(&line);
    char text[4096];
    VerbaLinea body = mmgr_line_over(text, EMBED_SIZEOF(text));
    for (unsigned int at = 0u; parts[at] != EMBED_NULL; at += 1u)
    {
        mmgr_line_put(&body, parts[at]);
    }
    const embed_word length = mmgr_line_finish(&body);
    check_that((length != 0u) && platform_file_written(path, text, length), name);
}

// the raster `raster` written as the PNG file `name` of the folder of the check
static void raster_written(const char *name, const Raster *raster)
{
    char path[PATH_MAX_LEN];
    VerbaLinea line = mmgr_line_over(path, EMBED_SIZEOF(path));
    mmgr_line_put(&line, s_folder);
    mmgr_line_put(&line, name);
    (void)mmgr_line_finish(&line);
    unsigned long long size = 0ULL;
    const unsigned int answer = EMBED_CALL(reddo2d_png.written, Reddo2dPngCfg, .width = raster->width,
                                           .height = raster->height, .raster = raster, .out = s_png,
                                           .room = EMBED_SIZEOF(s_png), .size_out = &size, .owner = g_view_owner);
    check_that((answer == REDDO2D_READ) && platform_file_written(path, s_png, size), name);
}

// The picture: a disc of rings and lines of ink on a ramp of colors. Its rim goes clear over a few pixels
static void picture_made(void)
{
    for (unsigned int y = 0u; y < LOOK_SIDE; y += 1u)
    {
        for (unsigned int x = 0u; x < LOOK_SIDE; x += 1u)
        {
            // each place is a small whole number
            const float across = (float)x - 79.5f;
            const float down = (float)y - 79.5f;
            const float way = arith_root_f32((across * across) + (down * down));
            const float rim = arith_min_f32(arith_max_f32((78.0f - way) / 6.0f, 0.0f), 1.0f);
            const int ink = (((unsigned int)way % 16u) < 2u) || ((x % 23u) == 0u) || (((x + y) % 31u) == 0u);
            const Color color = ink ? 0x00101018u : (((x + 90u) << 16u) | ((y + 60u) << 8u) | 0x40u);
            s_picture[(y * LOOK_SIDE) + x] = ((Color)(rim * 255.0f) << 24u) | color;
        }
    }
}

// the game `path` begun at the whole scale `scale`, and its first picture drawn: 1, or 0 where it does not begin
static int game_drawn(const char *path, unsigned int scale)
{
    const char *refused = "";
    unsigned int line = 0u;
    char full[PATH_MAX_LEN];
    VerbaLinea name = mmgr_line_over(full, EMBED_SIZEOF(full));
    mmgr_line_put(&name, s_folder);
    mmgr_line_put(&name, path);
    (void)mmgr_line_finish(&name);
    const unsigned int answer =
        EMBED_CALL(reddo2d_runner.begun, Reddo2dRunnerCfg, .runner = &s_runner, .path = full, .owner = g_view_owner,
                   .width = LOOK_WIDTH * scale, .height = LOOK_HEIGHT * scale, .width_max = 1280u, .height_max = 720u,
                   .path_out = &refused, .line_out = &line);
    check_that(answer == REDDO2D_READ, EMBED_CALL(reddo2d_answer.reason, Reddo2dAnswerCfg, .answer = answer));
    if (answer != REDDO2D_READ)
    {
        return 0;
    }
    CompositorRect box = {0, 0, 0, 0};
    CompositorRect made = {0, 0, 0, 0};
    EMBED_CALL(reddo2d_runner.held, Reddo2dRunnerCfg, .runner = &s_runner);
    (void)EMBED_CALL(reddo2d_runner.stepped, Reddo2dRunnerCfg, .runner = &s_runner);
    // a side of the view is below 32768 pixels
    EMBED_CALL(reddo2d_runner.drawn, Reddo2dRunnerCfg, .runner = &s_runner,
               .clip = {0, 0, (int)s_runner.view.width, (int)s_runner.view.height}, .box_out = &box, .made_out = &made);
    return (s_runner.shown->width == (LOOK_WIDTH * scale)) && (s_runner.shown->height == (LOOK_HEIGHT * scale));
}

// the greatest step between two channels of the pixels `one` and `other`
static int pixel_step(Color one, Color other)
{
    int most = 0;
    for (unsigned int shift = 0u; shift < 24u; shift += 8u)
    {
        const int step = (int)((one >> shift) & 0xffu) - (int)((other >> shift) & 0xffu);
        const int size = (step < 0) ? -step : step;
        most = (size > most) ? size : most;
    }
    return most;
}

// The two games drawn at the scale `scale`, and the pixels of the second one that differ from those of the first. The
// two pictures go to the files `live` and `baked`
static void looks_compared(unsigned int scale, const char *live, const char *baked)
{
    const embed_word pixels = (embed_word)LOOK_WIDTH * LOOK_HEIGHT * scale * scale;
    const int first = game_drawn("/live.game", scale);
    check_that(first && (s_runner.play.lives[0].counts.pictures == 1u), "the skeleton with a dot plays live");
    if (!first)
    {
        return;
    }
    raster_written(live, s_runner.shown);
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_kept, .src = s_runner.shown->pixels,
               .bytes = pixels * EMBED_SIZEOF(Color));
    EMBED_CALL(reddo2d_runner.ended, Reddo2dRunnerCfg, .runner = &s_runner);
    const int second = game_drawn("/baked.game", scale);
    check_that(second && (s_runner.play.lives[0].frames == 0u), "the skeleton of images alone plays its baked frames");
    if (!second)
    {
        return;
    }
    raster_written(baked, s_runner.shown);
    unsigned int shown = 0u;
    unsigned int apart = 0u;
    int most = 0;
    for (embed_word at = 0u; at < pixels; at += 1u)
    {
        const Color other = s_runner.shown->pixels[at];
        const int step = pixel_step(s_kept[at], other);
        shown += (pixel_step(other, s_runner.shown->pixels[0]) > LOOK_STEP) ? 1u : 0u;
        apart += (step > LOOK_STEP) ? 1u : 0u;
        most = (step > most) ? step : most;
    }
    EMBED_CALL(reddo2d_runner.ended, Reddo2dRunnerCfg, .runner = &s_runner);
    char text[160];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, "at the scale ");
    mmgr_line_decimal(&line, scale, 1u);
    mmgr_line_put(&line, " the two look the same: ");
    mmgr_line_decimal(&line, apart, 1u);
    mmgr_line_put(&line, " of ");
    mmgr_line_decimal(&line, shown, 1u);
    mmgr_line_put(&line, " pixels differ, by ");
    mmgr_line_decimal_signed(&line, most);
    mmgr_line_put(&line, " at most");
    (void)mmgr_line_finish(&line);
    // the two draws round a place apart, and a pixel on the edge of a triangle can then go the other way
    check_that((shown > (pixels / 4u)) && ((apart * 200u) < shown), text);
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_folder("live_picture", s_folder);
    char art[PATH_MAX_LEN];
    check_folder("live_picture/art", art);
    picture_made();
    raster_written("/art/rings.png", &(Raster){.width = LOOK_SIDE, .height = LOOK_SIDE, .pixels = s_picture});
    text_written("/live.skeleton",
                 (const char *const[]){"skeleton look\n", s_bones, "slot root.dot attachment dot\n", s_mesh, s_dot,
                                       "end\nanimation still\ntime 0\nend\n", EMBED_NULL});
    text_written("/baked.skeleton", (const char *const[]){"skeleton look\n", s_bones, s_mesh,
                                                          "end\nanimation still\ntime 0\nend\n", EMBED_NULL});
    text_written("/live.game", (const char *const[]){
                                   "game look\nview 240 200\natlas look live.skeleton\n",
                                   "object hero sprite_index look.look.still\ninstance hero 120 100\n", EMBED_NULL});
    text_written("/baked.game", (const char *const[]){
                                    "game look\nview 240 200\natlas look baked.skeleton\n",
                                    "object hero sprite_index look.look.still\ninstance hero 120 100\n", EMBED_NULL});
    looks_compared(1u, "/live_1.png", "/baked_1.png");
    looks_compared(LOOK_SCALE, "/live_3.png", "/baked_3.png");
    return check_ended();
}

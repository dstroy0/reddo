// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// dialog_look_test.c: the check of the look of the windows of a dialog. The page of the game has three sprites of 8 by
// 8 pixels: a red ring of 2 pixels, a green square and a yellow square. Each case plays a game with one text and reads
// the pixels of its window.
//
// The ring is the frame of the window, and it keeps the width of its sides. The green square is the ground, which
// stretches or repeats. The yellow square is a face, and the text goes at its right. It is also the mark of a text that
// waits. The sizes of the statement move the window, and its colors fill a window with no sprite
#include "../../../../../../includes/reddo/reddo2d/png_write.h"
#include "../../../../../../includes/reddo/reddo2d/runner_internal.h"
#include "../../../check/check.h"
#include "platform/platform.h"

#define SHOT_WIDTH 192u
#define SHOT_HEIGHT 128u
#define SHOT_RED 0xffff0000u
#define SHOT_GREEN 0xff00ff00u
#define SHOT_YELLOW 0xffffff00u

static char s_root[PATH_MAX_LEN];
static Reddo2dRunner s_runner;
static unsigned char s_bytes[1u << 20u];
static Color s_pixels[SHOT_WIDTH * SHOT_HEIGHT];
static Raster s_frame = {.width = SHOT_WIDTH, .height = SHOT_HEIGHT, .pixels = s_pixels};
static unsigned int s_line;

// the path `relative` of the folder of the check into `path`
static void path_of(const char *relative, char *path)
{
    VerbaLinea line = mmgr_line_over(path, PATH_MAX_LEN);
    mmgr_line_put(&line, s_root);
    mmgr_line_put(&line, "/");
    mmgr_line_put(&line, relative);
    (void)mmgr_line_finish(&line);
}

// the text `text` written to the file `relative` of the folder of the check
static void text_written(const char *relative, const char *text)
{
    char path[PATH_MAX_LEN];
    path_of(relative, path);
    (void)platform_file_written(path, text, EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = 4096u));
}

// The page of the sprites, its atlas and the font of the game. 1, or 0 where the font does not read
static int art_written(void)
{
    static Color pixels[24u * 8u];
    for (unsigned int at = 0u; at < (24u * 8u); at += 1u)
    {
        const unsigned int x = at % 24u;
        const unsigned int y = at / 24u;
        const int ring = (x < 2u) || (x > 5u) || (y < 2u) || (y > 5u);
        pixels[at] = (x < 8u) ? (ring ? SHOT_RED : 0u) : ((x < 16u) ? SHOT_GREEN : SHOT_YELLOW);
    }
    const Raster raster = {24u, 8u, pixels, EMBED_NULL, 0ULL, 0ULL, {0, 0, 0, 0}};
    unsigned long long size = 0ULL;
    (void)EMBED_CALL(reddo2d_png_written, Reddo2dPngCfg, .width = 24u, .height = 8u, .raster = &raster, .out = s_bytes,
                     .room = EMBED_SIZEOF(s_bytes), .size_out = &size, .owner = g_view_owner);
    char path[PATH_MAX_LEN];
    path_of("a.png", path);
    (void)platform_file_written(path, s_bytes, size);
    text_written("a.atlas", "a.png\nsize: 24, 8\nring\n  bounds: 0, 0, 8, 8\nleaf\n  bounds: 8, 0, 8, 8\n"
                            "face\n  bounds: 16, 0, 8, 8\n");
    const int read =
        platform_file_read("../../examples/reddo2d/latin.pen", (char *)s_bytes, EMBED_SIZEOF(s_bytes), &size);
    path_of("latin.pen", path);
    return read && platform_file_written(path, s_bytes, size);
}

// The game with the line `look` and the steps `talk` of its cutscene, played 40 steps and shown at the scale 2. The
// answer is that of the begin of the runner
static unsigned int played(const char *look, const char *talk)
{
    static char text[4096];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, "game look\nview 96 64\natlas a a.atlas\nfont latin.pen 8\n");
    mmgr_line_put(&line, look);
    mmgr_line_put(&line, "cutscene talk\n");
    mmgr_line_put(&line, talk);
    mmgr_line_put(&line, "end\ncreate cutscene.start(talk)\n");
    (void)mmgr_line_finish(&line);
    text_written("look.game", text);
    char path[PATH_MAX_LEN];
    path_of("look.game", path);
    const char *refused = "";
    const unsigned int answer =
        EMBED_CALL(reddo2d_runner.begun, Reddo2dRunnerCfg, .runner = &s_runner, .path = path, .owner = g_view_owner,
                   .width = SHOT_WIDTH, .height = SHOT_HEIGHT, .window_width = SHOT_WIDTH, .window_height = SHOT_HEIGHT,
                   .width_max = SHOT_WIDTH, .height_max = SHOT_HEIGHT, .path_out = &refused, .line_out = &s_line);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    EMBED_CALL(reddo2d_runner.held, Reddo2dRunnerCfg, .runner = &s_runner);
    for (unsigned int step = 0u; step < 40u; step += 1u)
    {
        (void)EMBED_CALL(reddo2d_runner.stepped, Reddo2dRunnerCfg, .runner = &s_runner);
    }
    const CompositorRect clip = {0, 0, (embed_i32)SHOT_WIDTH, (embed_i32)SHOT_HEIGHT};
    CompositorRect texts = {0, 0, 0, 0};
    CompositorRect made = {0, 0, 0, 0};
    EMBED_CALL(reddo2d_runner.drawn, Reddo2dRunnerCfg, .runner = &s_runner, .left = 0, .top = 0, .clip = clip,
               .whole = 1u, .box_out = &texts, .made_out = &made);
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_pixels, .src = s_runner.shown->pixels, .bytes = EMBED_SIZEOF(s_pixels));
    (void)EMBED_CALL(reddo2d_scene.shown, Reddo2dSceneCfg, .scene = &s_runner.play.scene, .owner = g_view_owner,
                     .compositor = &s_runner.compositor, .raster = &s_frame, .clip = clip);
    EMBED_CALL(reddo2d_runner.ended, Reddo2dRunnerCfg, .runner = &s_runner);
    return answer;
}

// the pixel at the pixel `x`, `y` of the view
static Color shot(unsigned int x, unsigned int y)
{
    return s_pixels[((y * 2u) * SHOT_WIDTH) + (x * 2u)];
}

// The windows of these looks have 2 lines of 10 pixels, a margin of 4 and a padding of 4. Thus a window at the foot
// goes from 4, 32 to 92, 60
#define LOOK "dialog lines 2 margin 4 padding 4 "

static void windows_checked(void)
{
    check_that((played(LOOK "frame a.ring frame_border 2 back a.leaf\n", "text \".\"\n") == REDDO2D_READ) &&
                   (shot(4u, 32u) == SHOT_RED) && (shot(5u, 46u) == SHOT_RED) && (shot(6u, 46u) == SHOT_GREEN) &&
                   (shot(91u, 59u) == SHOT_RED) && (shot(89u, 57u) == SHOT_GREEN) && (shot(60u, 33u) == SHOT_RED) &&
                   (shot(60u, 34u) == SHOT_GREEN) && (shot(3u, 46u) == 0xff000000u) && (shot(92u, 46u) == 0xff000000u),
               "the sides of a frame keep their width, and the ground stretches inside");
    check_that((played(LOOK "tile a.ring\n", "text \".\"\n") == REDDO2D_READ) && (shot(20u, 48u) == SHOT_RED) &&
                   (shot(28u, 48u) == SHOT_RED) && (shot(84u, 56u) == SHOT_RED) && (shot(23u, 51u) == 0xff000000u),
               "a tile repeats at its own size");
    check_that((played(LOOK "ground_color 0000ffff edge_color ff0000ff\n", "text \".\"\n") == REDDO2D_READ) &&
                   (shot(4u, 40u) == SHOT_RED) && (shot(5u, 40u) == 0xff0000ffu) && (shot(60u, 50u) == 0xff0000ffu),
               "the colors of a look fill a window with no sprite");
    check_that((played(LOOK "back a.leaf back_margin 3 back_alpha 128\n", "text \".\"\n") == REDDO2D_READ) &&
                   (shot(60u, 36u) == 0xff008000u) && (shot(60u, 34u) == 0xff000000u),
               "the ground keeps off the edge, and it has an opacity");
    check_that((played("", "text \".\"\n") == REDDO2D_READ) && (shot(6u, 40u) == 0xffd8e0f0u) &&
                   (shot(5u, 40u) == 0xff000000u),
               "a game with no such line has the look of reddo");
}

static void parts_checked(void)
{
    check_that((played(LOOK "ground_color 000000ff\n", "text \"MMMM\" face a.face\n") == REDDO2D_READ) &&
                   (shot(8u, 36u) == SHOT_YELLOW) && (shot(15u, 43u) == SHOT_YELLOW) &&
                   (shot(16u, 40u) != SHOT_YELLOW) && (shot(8u, 44u) == 0xff000000u),
               "a face stands at the left of its text");
    unsigned int letters = 0u;
    for (unsigned int x = 20u; x < 60u; x += 1u)
    {
        letters += (shot(x, 41u) == 0xffffffffu) ? 1u : 0u;
    }
    check_that((letters != 0u) && (shot(18u, 41u) != 0xffffffffu), "and the text begins at the right of it");
    check_that((played(LOOK "pause a.face text_color 00ffffff\n", "text \"MMMM\"\n") == REDDO2D_READ) &&
                   (shot(44u, 52u) == SHOT_YELLOW) && (shot(51u, 59u) == SHOT_YELLOW) &&
                   (shot(43u, 52u) != SHOT_YELLOW),
               "the mark of a text that waits stands at the middle of the foot");
    check_that((played(LOOK "cursor a.ring cursor_border 2\n",
                       "menu position left\nchoice \"A\"\nwait(1)\nchoice \"B\"\nwait(1)\nend\n") == REDDO2D_READ) &&
                   (shot(6u, 22u) == SHOT_RED),
               "the cursor of a menu is a frame round its choice");
}

static void refusals_checked(void)
{
    check_that((played(LOOK "frame a.none\n", "text \".\"\n") == REDDO2D_NAME_UNKNOWN) && (s_line == 5u) &&
                   (played("", "text \".\" face a.none\n") == REDDO2D_NAME_UNKNOWN) && (s_line == 6u),
               "a sprite that no atlas holds is a refusal at its line");
    check_that((played("dialog lines 0\n", "text \".\"\n") == REDDO2D_RANGE) &&
                   (played("dialog margin 300\n", "text \".\"\n") == REDDO2D_RANGE) &&
                   (played("dialog ring a.ring\n", "text \".\"\n") == REDDO2D_UNKNOWN) &&
                   (played("dialog margin 3\ndialog margin 4\n", "text \".\"\n") == REDDO2D_TWICE) &&
                   (played("", "menu face a.face\nchoice \"A\"\nend\n") == REDDO2D_UNKNOWN),
               "so are a size past its range, a key that is not there and a second line");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_folder("dialog_look_tree", s_root);
    check_that(art_written(), "the files of the game are there");
    windows_checked();
    parts_checked();
    refusals_checked();
    return check_ended();
}

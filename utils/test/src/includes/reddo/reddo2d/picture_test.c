// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// picture_test.c: the check of the pictures over the room and of the weather. Each case writes a game with its rules
// and plays some steps of it at the scale 2. Then it reads the pixels of the picture of the runner. The image of the
// game has 4 by 4 pixels. Its left half has the color red, and its right half has green.
//
// A picture stands at its place with its origin, its scale, its turn, its opacity, its blend and its tint. The tint of
// the screen goes under it, and the fade goes over it. A frame that takes the changes alone has the pixels of a frame
// made whole. The drops of a weather are the same in the same step
#include "../../../../../../includes/reddo/reddo2d/png_write.h"
#include "../../../../../../includes/reddo/reddo2d/runner_internal.h"
#include "../../../check/check.h"
#include "platform/platform.h"

#define SHOT_WIDTH 64u
#define SHOT_HEIGHT 36u
#define SHOT_RED 0xffff0000u
#define SHOT_GREEN 0xff00ff00u
#define SHOT_CLEAR 0xff000000u

static char s_root[PATH_MAX_LEN];
static Reddo2dRunner s_runner;
static unsigned char s_png[4096];
static Color s_kept[SHOT_WIDTH * SHOT_HEIGHT];
static unsigned int s_answer;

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

// the image of the game and its atlas
static void art_written(void)
{
    Color pixels[16];
    for (unsigned int at = 0u; at < 16u; at += 1u)
    {
        pixels[at] = ((at % 4u) < 2u) ? SHOT_RED : SHOT_GREEN;
    }
    const Raster raster = {4u, 4u, pixels, EMBED_NULL, 0ULL, 0ULL, {0, 0, 0, 0}};
    unsigned long long size = 0ULL;
    (void)EMBED_CALL(reddo2d_png_written, Reddo2dPngCfg, .width = 4u, .height = 4u, .raster = &raster, .out = s_png,
                     .room = EMBED_SIZEOF(s_png), .size_out = &size, .owner = g_view_owner);
    char path[PATH_MAX_LEN];
    path_of("a.png", path);
    (void)platform_file_written(path, s_png, size);
    text_written("a.atlas", "a.png\nsize: 4, 4\nflag\n  bounds: 0, 0, 4, 4\n  pivot: 4, 4\n");
}

static void stepped(unsigned int steps)
{
    for (unsigned int at = 0u; at < steps; at += 1u)
    {
        (void)EMBED_CALL(reddo2d_runner.stepped, Reddo2dRunnerCfg, .runner = &s_runner);
    }
}

// the picture of the runner drawn, whole where `whole` is 1. 1 where a pixel can differ
static int drawn(unsigned int whole)
{
    CompositorRect texts = {0, 0, 0, 0};
    CompositorRect made = {0, 0, 0, 0};
    EMBED_CALL(reddo2d_runner.drawn, Reddo2dRunnerCfg, .runner = &s_runner, .left = 0, .top = 0,
               .clip = {0, 0, (embed_i32)SHOT_WIDTH, (embed_i32)SHOT_HEIGHT}, .whole = whole, .box_out = &texts,
               .made_out = &made);
    return (made.width > 0) && (made.height > 0);
}

// The game with the rules `rules` played `steps` steps and drawn. 1, or 0 for a refusal, whose answer is s_answer
static int played(const char *rules, unsigned int steps)
{
    static char text[4096];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&line, "game shots\nview 32 18\nspeed 60\natlas a a.atlas\nobject hero sprite_index a.flag\n");
    mmgr_line_put(&line, rules);
    (void)mmgr_line_finish(&line);
    text_written("shots.game", text);
    char path[PATH_MAX_LEN];
    path_of("shots.game", path);
    const char *refused = "";
    unsigned int at = 0u;
    s_answer =
        EMBED_CALL(reddo2d_runner.begun, Reddo2dRunnerCfg, .runner = &s_runner, .path = path, .owner = g_view_owner,
                   .width = SHOT_WIDTH, .height = SHOT_HEIGHT, .window_width = SHOT_WIDTH, .window_height = SHOT_HEIGHT,
                   .width_max = SHOT_WIDTH, .height_max = SHOT_HEIGHT, .path_out = &refused, .line_out = &at);
    if (s_answer != REDDO2D_READ)
    {
        return 0;
    }
    EMBED_CALL(reddo2d_runner.held, Reddo2dRunnerCfg, .runner = &s_runner);
    stepped(steps);
    (void)drawn(1u);
    return 1;
}

static void ended(void)
{
    EMBED_CALL(reddo2d_runner.ended, Reddo2dRunnerCfg, .runner = &s_runner);
}

// the pixel of the picture at the pixel `x`, `y` of the view
static Color shot(unsigned int x, unsigned int y)
{
    return s_runner.picture.pixels[((unsigned long long)(y * 2u) * s_runner.picture.width) + (x * 2u)];
}

// the answer of a game with the one rule `rule`
static unsigned int answer_of(const char *rule)
{
    if (played(rule, 0u))
    {
        ended();
    }
    return s_answer;
}

static void grammar_checked(void)
{
    check_that((answer_of("create picture.0.show(a.flag 0 0)\n") == REDDO2D_RANGE) &&
                   (answer_of("create picture.1001.show(a.flag 0 0)\n") == REDDO2D_RANGE) &&
                   (answer_of("create picture.1000.show(a.flag 0 0)\n") == REDDO2D_READ) &&
                   (answer_of("create picture.one.erase\n") == REDDO2D_NUMBER),
               "a picture has a number from 1 to 1000");
    check_that((answer_of("create picture.1.move(s 3 4 0.5 ease_in)\n") == REDDO2D_READ) &&
                   (answer_of("create picture.1.move(px 3 4)\n") == REDDO2D_READ) &&
                   (answer_of("create picture.1.move(s 3 4)\n") == REDDO2D_UNKNOWN) &&
                   (answer_of("create picture.1.move(3 4 ease_in)\n") == REDDO2D_UNKNOWN) &&
                   (answer_of("create picture.1.move(3)\n") == REDDO2D_WORD_COUNT) &&
                   (answer_of("create picture.1.fade(2)\n") == REDDO2D_RANGE) &&
                   (answer_of("create picture.1.blend(soft)\n") == REDDO2D_UNKNOWN) &&
                   (answer_of("create picture.1.turn(deg 2)\n") == REDDO2D_READ) &&
                   (answer_of("create picture.1.turn(2 30)\n") == REDDO2D_WORD_COUNT) &&
                   (answer_of("create picture.1.erase(1)\n") == REDDO2D_WORD_COUNT),
               "a unit of a time and an ease need a time, and each value has its range");
    check_that((answer_of("create screen.weather(none)\n") == REDDO2D_READ) &&
                   (answer_of("create screen.weather(none 30)\n") == REDDO2D_READ) &&
                   (answer_of("create screen.weather(s rain 5 2)\n") == REDDO2D_READ) &&
                   (answer_of("create screen.weather(rain)\n") == REDDO2D_WORD_COUNT) &&
                   (answer_of("create screen.weather(rain 10)\n") == REDDO2D_RANGE) &&
                   (answer_of("create screen.weather(hail 5)\n") == REDDO2D_UNKNOWN),
               "a weather has a power from 1 to 9, and none has none");
}

static void places_checked(void)
{
    check_that(played("create picture.1.show(a.flag 4 3)\n", 0u) && (shot(4u, 3u) == SHOT_RED) &&
                   (shot(7u, 6u) == SHOT_GREEN) && (shot(3u, 3u) == SHOT_CLEAR) && (shot(8u, 3u) == SHOT_CLEAR) &&
                   (shot(4u, 7u) == SHOT_CLEAR),
               "a picture has its top left at its place");
    ended();
    check_that(played("create picture.1.show(a.flag -2 16)\n", 0u) && (shot(0u, 16u) == SHOT_GREEN) &&
                   (shot(2u, 17u) == SHOT_CLEAR),
               "a picture past the side of the view shows its part inside");
    ended();
    check_that(played("create picture.1.show(a.flag 16 9)\ncreate picture.1.origin(center)\n"
                      "create picture.1.scale(2 2)\n",
                      0u) &&
                   (shot(12u, 5u) == SHOT_RED) && (shot(19u, 12u) == SHOT_GREEN) && (shot(11u, 9u) == SHOT_CLEAR) &&
                   (shot(20u, 9u) == SHOT_CLEAR),
               "the origin is the middle, and a scale goes about it");
    ended();
    check_that(played("create picture.1.show(a.flag 16 9)\ncreate picture.1.origin(sprite)\n", 0u) &&
                   (shot(12u, 5u) == SHOT_RED) && (shot(15u, 8u) == SHOT_GREEN) && (shot(16u, 9u) == SHOT_CLEAR),
               "the origin of the sprite is its pivot");
    ended();
    check_that(
        played("global across 6\nglobal down 2\ncreate picture.1.show(a.flag global.across global.down)\n", 0u) &&
            (shot(6u, 2u) == SHOT_RED) && (shot(5u, 2u) == SHOT_CLEAR),
        "a variable gives the place");
    ended();
    check_that(played("create picture.1.show(a.flag 16 9)\ncreate picture.1.origin(center)\n"
                      "create picture.1.scale(2 2)\ncreate picture.1.turn(90)\n",
                      1u) &&
                   (shot(13u, 11u) == SHOT_RED) && (shot(18u, 11u) == SHOT_RED) && (shot(13u, 6u) == SHOT_GREEN) &&
                   (shot(18u, 6u) == SHOT_GREEN),
               "a turn of 90 degrees against the clock brings the left side down");
    ended();
}

static void colors_checked(void)
{
    check_that(played("create picture.1.show(a.flag 4 3)\ncreate picture.1.fade(0.5)\n", 0u) &&
                   (shot(4u, 3u) == 0xff800000u),
               "half of the opacity gives half of the color over black");
    ended();
    check_that(played("create picture.1.show(a.flag 4 3)\ncreate picture.2.show(a.flag 6 3)\n"
                      "create picture.2.blend(additive)\n",
                      0u) &&
                   (shot(6u, 3u) == 0xffffff00u) && (shot(8u, 3u) == SHOT_GREEN),
               "an additive picture adds to the one under it");
    ended();
    check_that(played("create picture.2.show(a.flag 4 3)\ncreate picture.1.show(a.flag 6 3)\n", 0u) &&
                   (shot(6u, 3u) == SHOT_GREEN),
               "the greater number goes over the smaller one");
    ended();
    check_that(played("create picture.1.show(a.flag 4 3)\ncreate picture.1.tint(0 0 0 255)\n", 0u) &&
                   (shot(4u, 3u) == 0xff808080u) &&
                   played("create picture.1.show(a.flag 4 3)\n"
                          "create picture.1.tint(-55 40 0 0)\n",
                          0u) &&
                   (shot(4u, 3u) == 0xffc82800u),
               "the tint of a picture changes its colors");
    ended();
    check_that(played("instance hero 4 4\ncreate picture.1.show(a.flag 10 0)\ncreate screen.tint(0 0 255 0)\n", 0u) &&
                   (shot(0u, 0u) == 0xffff00ffu) && (shot(10u, 0u) == SHOT_RED),
               "the tint of the screen goes under a picture");
    ended();
    check_that(played("create picture.1.show(a.flag 4 3)\ncreate screen.fade_out(0)\n", 0u) &&
                   (shot(4u, 3u) == SHOT_CLEAR),
               "the fade of the screen covers it");
    ended();
}

static void changes_checked(void)
{
    check_that(played("create picture.1.show(a.flag 0 0)\ncreate picture.1.move(20 10 10)\n", 5u) &&
                   (shot(10u, 5u) == SHOT_RED) && (shot(9u, 5u) == SHOT_CLEAR),
               "a move is at half of its way at half of its steps");
    stepped(10u);
    check_that(drawn(0u) && (shot(20u, 10u) == SHOT_RED) && (shot(10u, 5u) == SHOT_CLEAR),
               "it ends at its end, and nothing stays where it was");
    check_that(!drawn(0u), "a picture that stands makes nothing again");
    stepped(1u);
    check_that(!drawn(0u), "a step with no change makes nothing either");
    ended();
    check_that(played("create picture.1.show(a.flag 0 0)\ncreate picture.1.move(16 0 4 ease_in)\n", 2u) &&
                   (s_runner.world.picture[0].value[REDDO2D_PICTURE_X] == REDDO2D_FIXED(4)) &&
                   played("create picture.1.show(a.flag 0 0)\ncreate picture.1.move(16 0 4 ease_out)\n", 2u) &&
                   (s_runner.world.picture[0].value[REDDO2D_PICTURE_X] == REDDO2D_FIXED(12)) &&
                   played("create picture.1.show(a.flag 0 0)\ncreate picture.1.move(16 0 4 ease_in_out)\n", 1u) &&
                   (s_runner.world.picture[0].value[REDDO2D_PICTURE_X] == REDDO2D_FIXED(2)),
               "the eases slow the start, the end, or both");
    ended();
    check_that(played("instance hero 30 4\nstep hero.x.add(-1)\ncreate picture.1.show(a.flag 10 0)\n"
                      "create picture.1.fade(0.5)\ncreate picture.1.scale(3 2)\ncreate screen.tint(0 40 0 90)\n"
                      "alarm.0.hero picture.1.erase\ncreate.hero self.alarm.0.set(20)\n",
                      0u),
               "a game with a thing that moves under a picture begins");
    int same = 1;
    for (unsigned int step = 0u; step < 30u; step += 1u)
    {
        stepped(1u);
        (void)drawn(0u);
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_kept, .src = s_runner.picture.pixels, .bytes = EMBED_SIZEOF(s_kept));
        (void)drawn(1u);
        same = same && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_kept, .other = s_runner.picture.pixels,
                                   .bytes = EMBED_SIZEOF(s_kept)) == 0);
    }
    check_that(same && (s_runner.world.picture[0].sprite == REDDO2D_NONE),
               "a frame of the changes alone has the pixels of a whole one, and an erase takes the picture away");
    ended();
}

// the count of the pixels of the picture that are not `color`
static unsigned int others_of(Color color)
{
    unsigned int count = 0u;
    for (unsigned int at = 0u; at < (SHOT_WIDTH * SHOT_HEIGHT); at += 1u)
    {
        count += (s_runner.picture.pixels[at] != color) ? 1u : 0u;
    }
    return count;
}

static void weathers_checked(void)
{
    static const char *const kinds[3] = {"create screen.weather(rain 9)\n", "create screen.weather(storm 9)\n",
                                         "create screen.weather(snow 9)\n"};
    // the dark over a black room: 54 of 255 is 54 of 256 parts, of a gray of 80
    const Color dark = 0xff111111u;
    int falls = 1;
    int again = 1;
    for (unsigned int kind = 0u; kind < 3u; kind += 1u)
    {
        falls = falls && played(kinds[kind], 50u);
        const unsigned int drops = others_of(dark);
        falls = falls && (drops > 20u) && (drops < (SHOT_WIDTH * SHOT_HEIGHT));
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_kept, .src = s_runner.picture.pixels, .bytes = EMBED_SIZEOF(s_kept));
        stepped(1u);
        (void)drawn(0u);
        again = again && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_kept, .other = s_runner.picture.pixels,
                                     .bytes = EMBED_SIZEOF(s_kept)) != 0);
        EMBED_CALL(reddo2d_runner.rewound, Reddo2dRunnerCfg, .runner = &s_runner);
        stepped(50u);
        (void)drawn(0u);
        again = again && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_kept, .other = s_runner.picture.pixels,
                                     .bytes = EMBED_SIZEOF(s_kept)) == 0);
        ended();
    }
    check_that(falls, "each weather darkens the room and lets its drops fall");
    check_that(again, "the drops move in a step, and a play again has them at the same places");
    check_that(played("create screen.weather(rain 8)\ncreate.hero self.alarm.0.set(1)\nalarm.0.hero "
                      "screen.weather(none 10)\ninstance hero 90 90\n",
                      6u) &&
                   (s_runner.world.screen.weather == REDDO2D_WEATHER_RAIN) &&
                   (s_runner.world.screen.weather_power > REDDO2D_FIXED(3)) &&
                   (s_runner.world.screen.weather_power < REDDO2D_FIXED(5)),
               "a weather goes away in its steps");
    stepped(6u);
    check_that(drawn(0u) && (s_runner.world.screen.weather == REDDO2D_WEATHER_NONE) && (others_of(SHOT_CLEAR) == 0u),
               "and the room is clear again");
    ended();
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_folder("picture_tree", s_root);
    art_written();
    grammar_checked();
    places_checked();
    colors_checked();
    changes_checked();
    weathers_checked();
    return check_ended();
}

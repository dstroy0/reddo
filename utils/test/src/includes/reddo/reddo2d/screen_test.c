// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// screen_test.c: the check of the fade, the tint, the flash and the shake of the whole screen. Each goes to its end in
// its steps, and a shake comes to rest in the middle. The look of a screen changes the pixels of a box alone.
// The check works their numbers out from the formula in the head of runner_screen.c
#include "../../../../../../includes/reddo/reddo2d/runner_internal.h"
#include "../../../check/check.h"
#include "platform/platform.h"

static double s_cell[1u << 15u];
static Reddo2dGame s_game;
static Reddo2dWorld s_world;

// the length of a terminated text of the check, a few thousand bytes at most
static unsigned int length_of(const char *text)
{
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = 1u << 16u);
}

// the answer of a game whose one rule is `action` at the start
static unsigned int read_of(const char *action)
{
    static char text[1024];
    Reddo2dGameCounts counts;
    unsigned int line = 0u;
    VerbaLinea out = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&out, "game g\nspeed 60\ncreate ");
    mmgr_line_put(&out, action);
    mmgr_line_put(&out, "\n");
    if ((mmgr_line_finish(&out) == 0u) ||
        (EMBED_CALL(reddo2d_game.counted, Reddo2dGameCfg, .text = text, .length = length_of(text),
                    .counts_out = &counts) != REDDO2D_READ) ||
        (EMBED_CALL(reddo2d_game.bytes, Reddo2dGameCfg, .counts = &counts) > EMBED_SIZEOF(s_cell)))
    {
        return REDDO2D_NO_CELL;
    }
    EMBED_CALL(reddo2d_game.laid, Reddo2dGameCfg, .counts = &counts, .cell = s_cell, .game = &s_game);
    return EMBED_CALL(reddo2d_game.read, Reddo2dGameCfg, .text = text, .length = length_of(text), .game = &s_game,
                      .owner = g_view_owner, .line_out = &line);
}

// the world of the game with the rule `action` after `steps` steps: 1, or 0 for a refusal
static int stepped(const char *action, unsigned int steps)
{
    const int begun =
        (read_of(action) == REDDO2D_READ) &&
        (EMBED_CALL(reddo2d_world.begun, Reddo2dWorldCfg, .world = &s_world, .game = &s_game) == REDDO2D_READ);
    for (unsigned int at = 0u; begun && (at < steps); at += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    }
    return begun;
}

// whether `value` in 16.16 is `whole`, or nearer to it than a hundredth
static int is_near(embed_i32 value, int whole)
{
    const embed_i32 apart = value - REDDO2D_FIXED(whole);
    return (apart < 655) && (apart > -655);
}

static void grammar_checked(void)
{
    check_that((read_of("screen.fade_out(10)") == REDDO2D_READ) && (s_game.screened == 1u) &&
                   (s_game.rules[0].action.value[0] == 10) && (read_of("screen.fade_in") == REDDO2D_READ) &&
                   (s_game.rules[0].action.value[0] == 24) && (read_of("screen.fade_in(s 0.5)") == REDDO2D_READ) &&
                   (s_game.rules[0].action.value[0] == 30) && (read_of("screen.fade_in(ms 100)") == REDDO2D_READ) &&
                   (s_game.rules[0].action.value[0] == 6),
               "a fade takes steps, seconds or milliseconds, and 24 steps with no time");
    check_that((read_of("screen.tint(-68 -68 0 68 30)") == REDDO2D_READ) &&
                   (read_of("screen.tint(0 0 0 0)") == REDDO2D_READ) &&
                   (read_of("screen.flash(ffffffaa 20)") == REDDO2D_READ) &&
                   (read_of("screen.shake(5 5 s 1)") != REDDO2D_READ) &&
                   (read_of("screen.shake(s 5 5 1)") == REDDO2D_READ) && (s_game.rules[0].action.value[0] == 60),
               "the unit of a time stands before the values");
    check_that((read_of("screen.tint(0 0 0 -1)") == REDDO2D_RANGE) &&
                   (read_of("screen.tint(256 0 0 0)") == REDDO2D_RANGE) &&
                   (read_of("screen.tint(0 0 0)") == REDDO2D_WORD_COUNT) &&
                   (read_of("screen.shake(0 5 10)") == REDDO2D_RANGE) &&
                   (read_of("screen.shake(5 5)") == REDDO2D_WORD_COUNT) &&
                   (read_of("screen.flash(white 20)") == REDDO2D_NUMBER) &&
                   (read_of("screen.fade_out(px 3)") == REDDO2D_UNKNOWN) &&
                   (read_of("screen.fade_out(-1)") == REDDO2D_RANGE) && (read_of("game.end") == REDDO2D_READ) &&
                   (s_game.screened == 0u),
               "a value past its range, a count of values and a unit of no time are refusals");
}

static void changes_checked(void)
{
    check_that(stepped("screen.fade_out(10)", 5u) && is_near(s_world.screen.brightness, 127) == 0 &&
                   (s_world.screen.brightness < REDDO2D_FIXED(128)) && (s_world.screen.brightness > REDDO2D_FIXED(127)),
               "a fade is half done at half of its steps");
    check_that(stepped("screen.fade_out(10)", 10u) && (s_world.screen.brightness == 0) &&
                   (s_world.screen.brightness_left == 0) && stepped("screen.fade_out(0)", 0u) &&
                   (s_world.screen.brightness == 0),
               "a fade ends at its end, and one of 0 steps is done at once");
    check_that(stepped("screen.tint(-100 50 0 200 10)", 5u) && is_near(s_world.screen.tone[0], -50) &&
                   is_near(s_world.screen.tone[1], 25) && is_near(s_world.screen.tone[3], 100) &&
                   stepped("screen.tint(-100 50 0 200 10)", 12u) && (s_world.screen.tone[0] == REDDO2D_FIXED(-100)) &&
                   (s_world.screen.tone[3] == REDDO2D_FIXED(200)),
               "the parts of a tint go to their ends together, and they stay there");
    check_that(stepped("screen.flash(ff8000c8 8)", 4u) && is_near(s_world.screen.flash, 100) &&
                   (s_world.screen.flash_color == 0xff8000u) && stepped("screen.flash(ff8000c8 8)", 8u) &&
                   (s_world.screen.flash == 0),
               "a flash goes out in its steps");
    embed_i32 most = 0;
    embed_i32 least = 0;
    (void)stepped("screen.shake(5 5 40)", 0u);
    for (unsigned int at = 0u; at < 40u; at += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
        most = (s_world.screen.shake > most) ? s_world.screen.shake : most;
        least = (s_world.screen.shake < least) ? s_world.screen.shake : least;
    }
    // it turns at the first step past two times its power, and a step is 2.5 pixels
    check_that(is_near(most, 12) == 0 && (most == (REDDO2D_FIXED(25) / 2)) && (least == -most),
               "a shake swings to both sides past two times its power");
    for (unsigned int at = 0u; at < 20u; at += 1u)
    {
        (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_world);
    }
    check_that(s_world.screen.shake == 0, "a shake rests in the middle after its steps");
}

static void looks_checked(void)
{
    static Color pixels[12];
    Raster raster = {.width = 4u, .height = 3u, .pixels = pixels};
    const Color color = 0xffc86432u;
    (void)stepped("screen.fade_in", 0u);
    Reddo2dLook look = runner_look(&s_world.screen);
    check_that(runner_look_plain(&look), "a screen with no change leaves each pixel as it is");
    for (unsigned int at = 0u; at < 12u; at += 1u)
    {
        pixels[at] = color;
    }
    runner_look_put(&raster, (CompositorRect){0, 0, 4, 3}, &look);
    check_that(pixels[5] == color, "the look of such a screen gives the same pixel");
    (void)stepped("screen.tint(0 0 0 255)", 0u);
    look = runner_look(&s_world.screen);
    runner_look_put(&raster, (CompositorRect){1, 1, 2, 1}, &look);
    // the middle of 200 and 50 is 125
    check_that((pixels[5] == 0xff7d7d7du) && (pixels[6] == 0xff7d7d7du) && (pixels[4] == color) &&
                   (pixels[7] == color) && (pixels[1] == color) && (pixels[9] == color),
               "a gray of 255 gives the lightness alone, inside the box alone");
    (void)stepped("screen.tint(100 -60 0 0)", 0u);
    look = runner_look(&s_world.screen);
    runner_look_put(&raster, (CompositorRect){0, 0, 1, 1}, &look);
    check_that(pixels[0] == 0xffff2832u, "the parts of a tint add to the channels, from 0 to 255");
    (void)stepped("screen.fade_out(2)", 1u);
    look = runner_look(&s_world.screen);
    runner_look_put(&raster, (CompositorRect){1, 0, 1, 1}, &look);
    check_that(pixels[1] == 0xff643219u, "half of the brightness gives half of each channel");
    s_world.screen =
        (Reddo2dScreen){.brightness = REDDO2D_FIXED(255), .flash_color = 0xffffffu, .flash = REDDO2D_FIXED(255)};
    look = runner_look(&s_world.screen);
    runner_look_put(&raster, (CompositorRect){2, 0, 1, 1}, &look);
    s_world.screen.brightness = 0;
    look = runner_look(&s_world.screen);
    runner_look_put(&raster, (CompositorRect){3, 0, 1, 1}, &look);
    check_that((pixels[2] == 0xffffffffu) && (pixels[3] == 0xff000000u),
               "a whole flash covers the picture, and a dark screen covers the flash");
}

// A box of eight pixels goes through a vector, and one of a single pixel through the scalar. Both give the same pixels
// for looks and pixels of chance
static void paths_checked(void)
{
    static Color wide[64];
    static Color single[64];
    Raster one = {.width = 64u, .height = 1u, .pixels = wide};
    Raster other = {.width = 64u, .height = 1u, .pixels = single};
    embed_u32 chance = 2463534242u;
    int same = 1;
    for (unsigned int turn = 0u; turn < 2000u; turn += 1u)
    {
        embed_u32 next[8];
        for (unsigned int at = 0u; at < 72u; at += 1u)
        {
            chance ^= chance << 13u;
            chance ^= chance >> 17u;
            chance ^= chance << 5u;
            if (at < 64u)
            {
                wide[at] = chance;
                single[at] = chance;
            }
            else
            {
                next[at - 64u] = chance;
            }
        }
        // each number below is from 0 to 510
        const Reddo2dScreen screen = {
            .brightness = REDDO2D_FIXED((int)(next[0] % 256u)),
            .tone = {REDDO2D_FIXED((int)(next[1] % 511u) - 255), REDDO2D_FIXED((int)(next[2] % 511u) - 255),
                     REDDO2D_FIXED((int)(next[3] % 511u) - 255), REDDO2D_FIXED((int)(next[4] % 256u))},
            .flash_color = next[5] & 0xffffffu,
            .flash = REDDO2D_FIXED((int)(next[6] % 256u))};
        const Reddo2dLook look = runner_look(&screen);
        runner_look_put(&one, (CompositorRect){0, 0, 64, 1}, &look);
        for (embed_i32 at = 0; at < 64; at += 1)
        {
            runner_look_put(&other, (CompositorRect){at, 0, 1, 1}, &look);
        }
        same =
            same && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = wide, .other = single, .bytes = EMBED_SIZEOF(wide)) == 0);
    }
    check_that(same, "eight pixels at a time give the pixels that one at a time gives");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    grammar_checked();
    changes_checked();
    looks_checked();
    paths_checked();
    return check_ended();
}

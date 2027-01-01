// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// runner_placed_test.c: the check of a view whose tiles draw straight into the frame of a window. The demo plays two
// times with the same keys. The first play draws into the view of the runner. It then copies the changed box into a
// frame, with the texts over it. The second play gives the frame to the draw.
//
// After each step the two frames must have the same pixels. The bands of the frame round the view must keep their color
#include "../../../../../../includes/reddo/reddo2d/answer.h"
#include "../../../../../../includes/reddo/reddo2d/runner.h"
#include "../../../check/check.h"
#include "platform/platform.h"

// the path of the demo from the folder that the check runs in, build/reddo2d_test
#define PLACED_PATH "../../examples/reddo2d/demo.game"

// the steps of a play, and the scale of its view
#define PLACED_STEPS 420u
#define PLACED_SCALE 2u

// the frame: a view of 640 by 360 pixels, with bands of 20 and 12 pixels at the left and the top. The rows are wider
// than the window, as those of a frame with a pitch are
#define PLACED_WIDTH 704u
#define PLACED_HEIGHT 384u
#define PLACED_LEFT 20
#define PLACED_TOP 12
#define PLACED_BAND 0xff123456u

// the start and the factor of a FNV-1a hash of 64 bits
#define PLACED_START 0xcbf29ce484222325ULL
#define PLACED_FACTOR 0x100000001b3ULL

// A key of the play: the step that it goes down or up at, its name, and 1 where it goes down
typedef struct
{
    unsigned int step;
    const char *name;
    unsigned int down;
} PlacedKey;

// the start of the fight with its texts, then walks and blows, whose sparks and words come and go
static const PlacedKey s_keys[] = {{1u, "Enter", 1u},  {2u, "Enter", 0u},  {10u, "D", 1u},  {90u, "D", 0u},
                                   {100u, "G", 1u},    {101u, "G", 0u},    {150u, "R", 1u}, {151u, "R", 0u},
                                   {220u, "Left", 1u}, {260u, "Left", 0u}, {270u, "K", 1u}, {271u, "K", 0u},
                                   {330u, "W", 1u},    {338u, "H", 1u},    {339u, "H", 0u}, {340u, "W", 0u}};

static Reddo2dRunner s_runner;
static Color s_pixels[PLACED_WIDTH * PLACED_HEIGHT];
static Raster s_frame = {.width = PLACED_WIDTH, .height = PLACED_HEIGHT, .pixels = s_pixels};
static unsigned long long s_hashes[PLACED_STEPS];

// the hash of each pixel of the frame
static unsigned long long frame_hashed(void)
{
    unsigned long long hash = PLACED_START;
    for (unsigned int at = 0u; at < (PLACED_WIDTH * PLACED_HEIGHT); at += 1u)
    {
        hash = (hash ^ s_pixels[at]) * PLACED_FACTOR;
    }
    return hash;
}

// The view of the runner drawn and put into the frame. Where `placed` is 1, the draw writes into the frame itself. Else
// the changed box of the view goes into it row by row, and the texts draw inside that box. The answer is 1 where the
// view has the size of the check
static int frame_drawn(int placed, unsigned int whole)
{
    const Raster *const view = s_runner.shown;
    const CompositorRect clip = {PLACED_LEFT, PLACED_TOP, (embed_i32)view->width, (embed_i32)view->height};
    CompositorRect texts = {0, 0, 0, 0};
    CompositorRect made = {0, 0, 0, 0};
    EMBED_CALL(reddo2d_runner.drawn, Reddo2dRunnerCfg, .runner = &s_runner, .left = PLACED_LEFT, .top = PLACED_TOP,
               .clip = clip, .whole = whole, .raster = placed ? &s_frame : EMBED_NULL, .box_out = &texts,
               .made_out = &made);
    if (!placed)
    {
        const CompositorRect box =
            (whole != 0u) ? (CompositorRect){0, 0, (embed_i32)view->width, (embed_i32)view->height} : made;
        for (embed_i32 row = box.y; row < (box.y + box.height); row += 1)
        {
            // the box lies inside the view and the view inside the frame, and no place is negative
            EMBED_CALL(memor.cpy, MemoriaCfg,
                       .dst = s_pixels + ((embed_word)(row + PLACED_TOP) * PLACED_WIDTH) + PLACED_LEFT + box.x,
                       .src = view->pixels + ((embed_word)row * view->width) + box.x,
                       .bytes = (embed_word)box.width * EMBED_SIZEOF(Color));
        }
        (void)EMBED_CALL(reddo2d_scene.shown, Reddo2dSceneCfg, .scene = &s_runner.play.scene, .owner = s_runner.owner,
                         .compositor = &s_runner.compositor, .raster = &s_frame,
                         .clip = {box.x + PLACED_LEFT, box.y + PLACED_TOP, box.width, box.height});
    }
    return (view->width == 640u) && (view->height == 360u) && (s_runner.fit.pictured == 0u);
}

// The play of the check. The first one keeps the hash of each frame, and the second one counts the frames that have
// another hash. The answer is that count, or PLACED_STEPS where the play does not begin
static unsigned int played(int placed)
{
    const char *path = EMBED_NULL;
    unsigned int line = 0u;
    const unsigned int answer =
        EMBED_CALL(reddo2d_runner.begun, Reddo2dRunnerCfg, .runner = &s_runner, .path = PLACED_PATH,
                   .owner = g_view_owner, .width = 640u, .height = 360u, .window_width = 640u, .window_height = 360u,
                   .width_max = 1280u, .height_max = 720u, .path_out = &path, .line_out = &line, .chance = 1u);
    check_that(answer == REDDO2D_READ, "the demo begins");
    if (answer != REDDO2D_READ)
    {
        return PLACED_STEPS;
    }
    EMBED_CALL(reddo2d_runner.held, Reddo2dRunnerCfg, .runner = &s_runner);
    for (unsigned int at = 0u; at < (PLACED_WIDTH * PLACED_HEIGHT); at += 1u)
    {
        s_pixels[at] = PLACED_BAND;
    }
    unsigned int next = 0u;
    unsigned int apart = 0u;
    int sized = 1;
    for (unsigned int step = 0u; step < PLACED_STEPS; step += 1u)
    {
        while ((next < (EMBED_SIZEOF(s_keys) / EMBED_SIZEOF(s_keys[0]))) && (s_keys[next].step == step))
        {
            const Input input = {.type = (s_keys[next].down != 0u) ? INPUT_KEY_PRESSED : INPUT_KEY_RELEASED,
                                 .name = s_keys[next].name};
            EMBED_CALL(reddo2d_runner.input, Reddo2dRunnerCfg, .runner = &s_runner, .input = &input);
            next += 1u;
        }
        (void)EMBED_CALL(reddo2d_runner.stepped, Reddo2dRunnerCfg, .runner = &s_runner);
        sized = sized && frame_drawn(placed, (step == 0u) ? 1u : 0u);
        const unsigned long long hash = frame_hashed();
        apart += (placed && (hash != s_hashes[step])) ? 1u : 0u;
        s_hashes[step] = placed ? s_hashes[step] : hash;
    }
    check_that(sized, "the view has the size of the check, and no picture of its own");
    unsigned int banded = 0u;
    for (unsigned int row = 0u; row < PLACED_HEIGHT; row += 1u)
    {
        banded += (s_pixels[row * PLACED_WIDTH] == PLACED_BAND) ? 1u : 0u;
        banded += (s_pixels[(row * PLACED_WIDTH) + PLACED_WIDTH - 1u] == PLACED_BAND) ? 1u : 0u;
    }
    check_that(banded == (2u * PLACED_HEIGHT), "the draw writes no pixel of the bands");
    EMBED_CALL(reddo2d_runner.ended, Reddo2dRunnerCfg, .runner = &s_runner);
    return apart;
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    (void)played(0);
    check_that(played(1) == 0u, "the tiles that draw straight into a frame give the pixels of the copy");
    return check_ended();
}

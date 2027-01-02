// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_frame.c: the frames of the game compositor, on the thread of the window. An input of the window goes to the
// world, and a record also puts it into the replay. A wake steps the world for the whole steps of the time since the
// last wake, at most REDDO2D_RUNNER_STEPS_CAP. Then the runner draws the scene between the last two steps and composes
// the view.
//
// The view is at the pixels of the window, and the crop of the game can open it past its sides (runner.h). The box of
// its dirty tiles goes into the frame, and the texts draw over it. The system shows that box. A wake after a save
// begins the game again first, and a wake while the files refuse does nothing.
//
// A play again is a line of steps as wide as the window. A drag goes to the step under the pointer, the arrows go one
// step, and Space stops the play or lets it go on. A step before this one begins the world again, and gives it the same
// inputs up to that step. Thus each step is the step of the play, bit for bit
#include "game_compositor.h"

#include "../../includes/reddo/window/key.h"
#include "../../includes/reddo/window/pace.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "graphics/frame_buffer/framebuffer.h"
#include "memoria_operor/memoria_operor.h"

// the most time that one wake steps toward the step of a drag, so that the window answers in a long play
#define GAME_SEEK_NS 12000000ULL

// the bar of the steps of a play again that a reader has hold of. These are its height in pixels, the color of its
// line and the color of its steps so far
#define GAME_BAR 4u
#define GAME_BAR_LINE 0xff505050u
#define GAME_BAR_STEPS 0xffe0e0e0u

void game_input_applied(void *context, const Input *input)
{
    GameCompositor *const game = (GameCompositor *)context;
    EMBED_CALL(reddo2d_runner.input, Reddo2dRunnerCfg, .runner = &game->runner, .input = input);
}

// 1 where the input `input` presses the key `key`
static int game_key_is(const Input *input, unsigned int key)
{
    return (input->type == INPUT_KEY_PRESSED) && reddo_key_is(input->name, key);
}

// The reader takes hold of the play again of `game`. It pauses, on its way to the step `step`, at most the one after
// its last
static void game_seek(GameCompositor *game, unsigned long long step)
{
    const unsigned long long end = game->replay.last + 1ULL;
    game->held = 1u;
    game->paused = 1u;
    game->sought = (step < end) ? step : end;
}

// an input of the window in a play again: the drag to a step, the arrows and Space
static void game_replay_input(GameCompositor *game, const Input *input)
{
    const int pressed = input->type == INPUT_DOWN;
    const int let_go = (input->type == INPUT_UP) || (input->type == INPUT_BLUR);
    game->dragged = pressed ? 1u : (let_go ? 0u : game->dragged);
    if ((pressed || (input->type == INPUT_MOVED)) && (game->dragged != 0u) && (game->client_width != 0u))
    {
        const unsigned long long width = game->client_width;
        // a drag past a side of the window stays at that end of the play. A place that is not below 0 fits its count
        const unsigned long long x = (input->x > 0) ? (unsigned long long)input->x : 0ULL;
        game_seek(game, ((x + 1ULL) >= width) ? ~0ULL : ((x * (game->replay.last + 1ULL)) / width));
    }
    const unsigned long long here = (game->paused != 0u) ? game->sought : game->runner.steps;
    if (game_key_is(input, REDDO_KEY_PLAY_BACK))
    {
        game_seek(game, (here != 0ULL) ? (here - 1ULL) : 0ULL);
    }
    if (game_key_is(input, REDDO_KEY_PLAY_FORWARD))
    {
        game_seek(game, here + 1ULL);
    }
    if (game_key_is(input, REDDO_KEY_PLAY_PAUSE) && (input->repeat == 0u))
    {
        const unsigned int goes_on = game->paused;
        // a play at its end goes on from its start
        const int over = (here > game->replay.last) || (game->runner.world.ended != 0u);
        game_seek(game, ((goes_on != 0u) && over) ? 0ULL : here);
        game->paused = (goes_on != 0u) ? 0u : 1u;
    }
}

// an input of the window: to the world and to the record. A play again takes the inputs of its world from its file
static void game_input(const EachInputCfg *args)
{
    GameCompositor *const game = (GameCompositor *)args->context;
    if (game->replay_mode == GAME_REPLAY_PLAY)
    {
        game_replay_input(game, args->input);
        return;
    }
    if (game->replay_mode == GAME_REPLAY_RECORD)
    {
        EMBED_CALL(reddo2d_replay.input_put, Reddo2dReplayCfg, .replay = &game->replay, .step = game->runner.steps,
                   .input = args->input);
    }
    game_input_applied(game, args->input);
}

// The digest of the step `step` put into the record, or checked against the play again. The answer is 1 where the
// game goes on, or 0 where the digest differs
static unsigned int game_digest_kept(GameCompositor *game, unsigned long long step)
{
    unsigned char digest[REDDO2D_DIGEST_BYTES];
    EMBED_CALL(reddo2d_world.digest, Reddo2dWorldCfg, .world_read = &game->runner.world, .digest_out = digest);
    if (game->replay_mode == GAME_REPLAY_RECORD)
    {
        EMBED_CALL(reddo2d_replay.digest_put, Reddo2dReplayCfg, .replay = &game->replay, .step = step,
                   .digest = digest);
        return 1u;
    }
    const unsigned int same =
        EMBED_CALL(reddo2d_replay.checked, Reddo2dReplayCfg, .replay = &game->replay, .step = step, .digest = digest);
    game->differs = (same == 0u) ? 1u : game->differs;
    game->differs_step = (same == 0u) ? step : game->differs_step;
    return same;
}

// One step of the world, with the inputs of the play again before it and the digest after it. The answer is 1 where
// the game goes on, else 0
static unsigned int game_stepped(GameCompositor *game)
{
    const unsigned long long step = game->runner.steps;
    if (game->replay_mode == GAME_REPLAY_PLAY)
    {
        (void)EMBED_CALL(reddo2d_replay.given, Reddo2dReplayCfg, .replay = &game->replay, .step = step,
                         .input_put = game_input_applied, .context = game);
    }
    const unsigned int ended = EMBED_CALL(reddo2d_runner.stepped, Reddo2dRunnerCfg, .runner = &game->runner);
    const unsigned int going = (game->replay_mode == GAME_REPLAY_NONE) ? 1u : game_digest_kept(game, step);
    const int past = (game->replay_mode == GAME_REPLAY_PLAY) && (game->runner.steps > game->replay.last);
    return ((ended == 0u) && (going != 0u) && !past) ? 1u : 0u;
}

// The paused play again of `game` taken toward its step `sought`, with no sound, for GAME_SEEK_NS at most. The answer
// is 1 where the world is at that step, else 0, and the next wake goes on
static int game_sought(GameCompositor *game)
{
    Reddo2dRunner *const runner = &game->runner;
    if (game->sought < runner->steps)
    {
        EMBED_CALL(reddo2d_runner.rewound, Reddo2dRunnerCfg, .runner = runner);
        EMBED_CALL(reddo2d_replay.rewound, Reddo2dReplayCfg, .replay = &game->replay);
        game->whole = 1u;
    }
    const unsigned long long from = platform_clock_ns();
    runner->quiet = 1u;
    while ((runner->steps < game->sought) && ((platform_clock_ns() - from) < GAME_SEEK_NS))
    {
        game->whole = 1u;
        // a game that ends before the last step of its record has no step after it
        game->sought = (game_stepped(game) == 0u) ? runner->steps : game->sought;
    }
    runner->quiet = 0u;
    return runner->steps >= game->sought;
}

// The steps of `game` that its clock gives. A play again that a reader has hold of waits at its last
// step, and another one ends there. The
// answer is 1 where the scene can draw, or 0 on the way to the step of a drag
static int game_advanced(GameCompositor *game)
{
    const int seeks = (game->held != 0u) && ((game->paused != 0u) || (game->sought < game->runner.steps));
    if (seeks && !game_sought(game))
    {
        return 0;
    }
    const unsigned int steps = EMBED_CALL(reddo2d_runner.due, Reddo2dRunnerCfg, .runner = &game->runner);
    if (game->paused != 0u)
    {
        // the time of the wait gives no step as the play goes on, and the scene stands still
        game->runner.clock.remaining = 0.0F;
        game->ended = game->differs;
        return 1;
    }
    for (unsigned int step = 0u; (step < steps) && (game->ended == 0u) && (game->paused == 0u); step += 1u)
    {
        const unsigned int over = (game_stepped(game) == 0u) ? 1u : 0u;
        const int stays = (game->held != 0u) && (game->differs == 0u);
        game->paused = stays ? over : 0u;
        game->ended = stays ? 0u : over;
        // the bar of the steps moves with each step
        game->whole = (game->held != 0u) ? 1u : game->whole;
    }
    game->sought = game->runner.steps;
    return 1;
}

// the bar of the steps of a play again that a reader has hold of, over the foot of the frame
static void game_bar_drawn(GameCompositor *game)
{
    Raster *const frame = &game->frame;
    const unsigned int width = game->client_width;
    const unsigned long long done = (game->runner.steps * width) / (game->replay.last + 1ULL);
    // the sides of a frame are far inside an int
    const int top = (int)(frame->height - GAME_BAR);
    EMBED_CALL(raster_rect_color.fill, RasterRectColorCfg, .raster = frame, .rect = {0, top, (int)width, (int)GAME_BAR},
               .color = GAME_BAR_LINE);
    EMBED_CALL(raster_rect_color.fill, RasterRectColorCfg, .raster = frame, .rect = {0, top, (int)done, (int)GAME_BAR},
               .color = GAME_BAR_STEPS);
}

// 1 where the view of `game` fills its window: with Stretch Fill, and in a window that is smaller than the view
static int game_fills(const GameCompositor *game)
{
    unsigned int across = 0u;
    unsigned int down = 0u;
    game_window(game, &across, &down);
    return (game->runner.play.game.crop_frame == REDDO2D_CROP_STRETCH_FILL) ||
           (across < game->runner.play.game.view_width) || (down < game->runner.play.game.view_height);
}

// 1 where the view of `game` and its texts have the whole scale `scale` and the fit of a window of `width` by `height`
static int game_fitted(const GameCompositor *game, unsigned int scale, unsigned int width, unsigned int height)
{
    Reddo2dFit fit;
    EMBED_CALL(reddo2d_runner.fitted, Reddo2dRunnerCfg, .game_read = &game->runner.play.game, .scale = scale,
               .window_width = width, .window_height = height, .fit_out = &fit);
    return (scale == game->runner.play.scene.text_scale) &&
           (EMBED_CALL(memor.cmp, MemoriaCfg, .src = &fit, .other = &game->runner.fit, .bytes = EMBED_SIZEOF(fit)) ==
            0);
}

// The texts of `game` drawn over `raster` inside `clip`
static void game_texts_shown(GameCompositor *game, Raster *raster, CompositorRect clip)
{
    (void)EMBED_CALL(reddo2d_scene.shown, Reddo2dSceneCfg, .scene = &game->runner.play.scene,
                     .owner = game->runner.owner, .compositor = &game->runner.compositor, .raster = raster,
                     .clip = clip);
}

// The box `made` of the picture of `game` put into the frame, with the texts over it. The picture stands at `clip` of
// the frame. Where the view fills the window, the texts draw into the picture, and thus they stretch with it. A `whole`
// that is 1 puts all of the picture and its bands into the frame. The answer is the rectangle of the frame that changed
static Rect game_framed(GameCompositor *game, CompositorRect clip, CompositorRect made, int whole)
{
    Raster *const frame = &game->frame;
    if (game->runner.fit.pictured == 0u)
    {
        // the tiles and the texts are in the frame already
        return (Rect){made.x, made.y, made.width, made.height};
    }
    if (game_fills(game))
    {
        game_texts_shown(game, &game->runner.picture, made);
        return EMBED_CALL(reddo2d_runner.stretched, Reddo2dRunnerCfg, .runner_read = &game->runner, .raster = frame,
                          .clip = made, .whole = whole ? 1u : 0u);
    }
    Rect written = {0, 0, 0, 0};
    const Rect part = {made.x, made.y, made.width, made.height};
    (void)EMBED_CALL(raster_scale.scaled, RasterScaledCfg, .target = frame, .source = game->runner.shown,
                     .clear = GAME_CLEAR, .part = whole ? EMBED_NULL : &part, .written_out = &written);
    game_texts_shown(game, frame, whole ? clip : (CompositorRect){written.x, written.y, written.width, written.height});
    return written;
}

// The frame of `game` at the size of its client, before a draw. Where the view is the picture itself, its tiles draw
// straight into the frame. The rows of the frame then have the pitch that the device of the graphics reads. Any other
// picture goes into a frame as wide as the client. A `whole` that is 1 first puts the color of the bands into each
// pixel
static void game_frame_fitted(GameCompositor *game, int whole)
{
    Raster *const frame = &game->frame;
    const int placed = game->runner.fit.pictured == 0u;
    frame->width = placed ? EMBED_CALL(frame_buffer_raster_width.pitch, RasterWidthCfg, .width = game->client_width)
                          : game->client_width;
    frame->height = game->client_height;
    if (placed && whole)
    {
        EMBED_CALL(raster_rect_color.fill, RasterRectColorCfg, .raster = frame,
                   // the sides of a frame are far inside an int
                   .rect = {0, 0, (int)frame->width, (int)frame->height}, .color = GAME_CLEAR);
    }
}

// The view composed and shown in the frame, with the texts over it. The texts lay first, and a change of their glyphs
// marks the box of the old and the new texts dirty. Only the dirty tiles of the view compose, and only their box
// goes into the frame. The texts draw inside that box, and the system shows its rows alone. A start, or a change of
// the size of the window, makes and shows the whole frame.
//
// A window smaller than the view shows the view at the scale 1 made smaller. A window with no size shows nothing new
static void game_shown(GameCompositor *game)
{
    Raster *const frame = &game->frame;
    const unsigned int width = game->runner.play.game.view_width;
    const unsigned int height = game->runner.play.game.view_height;
    unsigned int across = 0u;
    unsigned int down = 0u;
    game_window(game, &across, &down);
    const int fills = game_fills(game);
    if ((across == 0u) || (down == 0u))
    {
        return;
    }
    const unsigned int scale = EMBED_CALL(reddo2d_runner.scale, Reddo2dRunnerCfg, .runner_read = &game->runner,
                                          .width = across, .height = down);
    if (!game_fitted(game, scale, across, down))
    {
        game_rescaled(game, scale);
        game->whole = 1u;
    }
    if (game->refused != 0u)
    {
        return;
    }
    const Raster *const view = game->runner.shown;
    // The sides of a frame and a view are far inside an int. The texts of a view that fills its window lay in the
    // picture itself
    const CompositorRect clip = {fills ? 0 : (embed_i32)((game->client_width - view->width) / 2u),
                                 fills ? 0 : (embed_i32)((game->client_height - view->height) / 2u),
                                 (embed_i32)view->width, (embed_i32)view->height};
    // the texts stand in the view of the game, which is in the middle of the picture
    const embed_i32 left = clip.x + (embed_i32)((view->width - (width * scale)) / 2u);
    const embed_i32 top = clip.y + (embed_i32)((view->height - (height * scale)) / 2u);
    const int whole = game->whole != 0u;
    game_frame_fitted(game, whole);
    CompositorRect texts = {0, 0, 0, 0};
    CompositorRect made = {0, 0, 0, 0};
    EMBED_CALL(reddo2d_runner.drawn, Reddo2dRunnerCfg, .runner = &game->runner, .left = left, .top = top, .clip = clip,
               .raster = frame, .whole = whole ? 1u : 0u, .box_out = &texts, .made_out = &made);
    if (!whole && ((made.width <= 0) || (made.height <= 0)))
    {
        return;
    }
    const unsigned long long drawn = (game->timed != EMBED_NULL) ? platform_clock_ns() : 0ULL;
    const Rect written = game_framed(game, clip, made, whole);
    if (whole && (game->held != 0u))
    {
        game_bar_drawn(game);
    }
    const unsigned long long framed = (game->timed != EMBED_NULL) ? platform_clock_ns() : 0ULL;
    if (whole)
    {
        EMBED_CALL(system_raster.present, SystemRasterCfg, .system = game->system, .raster = frame);
    }
    else
    {
        EMBED_CALL(system_raster.present_part, SystemRasterCfg, .system = game->system, .raster = frame,
                   .part = written);
    }
    if (game->timed != EMBED_NULL)
    {
        // the sides of a frame are far inside an int
        game->timed->part = whole ? (Rect){0, 0, (int)frame->width, (int)frame->height} : written;
        game->timed->framed = framed - drawn;
        game->timed->presented = platform_clock_ns() - framed;
    }
    game->whole = 0u;
    if (game->marked == 0u)
    {
        game->marked = 1u;
        game_icon_given(game);
    }
}

// the system asks the window to close: the game ends
static void game_closing(void *context)
{
    GameCompositor *const game = (GameCompositor *)context;
    game->ended = 1u;
    EMBED_CALL(system_table.close, SystemCfg, .system = game->system);
}

// The commands of the door first. Then the steps of the time since the last wake, and the scene drawn between the last
// two and the frame presented
static void game_woken(void *context)
{
    GameCompositor *const game = (GameCompositor *)context;
    // the wait goes out ahead of the work, and a refresh during the work then wakes the window right after it
    reddo_pace_given(REDDO_PACER_REFRESH);
    game_door_taken();
    if ((game->leaves != 0u) && (game->ended == 0u))
    {
        game_closing(game);
        return;
    }
    if ((game->ended == 0u) && (EMBED_ATOMIC_EXCHANGE_32(&game->changed, 0u) != 0u))
    {
        game_restarted(game);
    }
    if ((game->ended != 0u) || (game->refused != 0u))
    {
        return;
    }
    const unsigned long long steps = game->runner.steps;
    game->timed = game_times_next(game);
    const int draws = game_advanced(game);
    if (game->ended != 0u)
    {
        EMBED_CALL(system_table.close, SystemCfg, .system = game->system);
        return;
    }
    if (draws)
    {
        game_shown(game);
    }
    if (game->timed != EMBED_NULL)
    {
        game->timed->steps = game->runner.steps - steps;
        game->timed->total = platform_clock_ns() - game->timed->at;
        game->times_count += 1u;
        game->timed = EMBED_NULL;
    }
}

// the client sized: the frame takes the size, within the pixels of its cell
static void game_sized(const EachWidthHeightScaleCfg *args)
{
    GameCompositor *const game = (GameCompositor *)args->context;
    const unsigned int pitch = EMBED_CALL(frame_buffer_raster_width.pitch, RasterWidthCfg, .width = args->width);
    const int fits = ((unsigned long long)pitch * args->height) <= game->frame_pixels;
    game->client_width = fits ? args->width : 0u;
    game->client_height = fits ? args->height : 0u;
    game->whole = 1u;
}

// the whole client takes the input of the game, and none of it moves or sizes the window
static unsigned int game_hit(const EachInputCfg *args)
{
    (void)args;
    return HIT_CLIENT;
}

// the window off the screen or back on it: the next wake after it comes back shows the whole frame
static void game_displayed(const CallbackCfgEachDisplayedCfg *args)
{
    GameCompositor *const game = (GameCompositor *)args->context;
    game->whole = args->displayed ? 1u : game->whole;
}

// a change of the motion or the scheme of the system: a game has its own motion and its own colors
static void game_motion(void *context)
{
    (void)context;
}

static const SystemEvents s_events = {
    .sized = game_sized,
    .input = game_input,
    .woken = game_woken,
    .closing = game_closing,
    .hit = game_hit,
    .displayed = game_displayed,
    .motion = game_motion,
};

const SystemEvents *game_events(void)
{
    return &s_events;
}

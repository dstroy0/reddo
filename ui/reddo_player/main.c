// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// main.c: the entry of the game compositor. Its words are the path of a .game or of a pack, then `--record <file>` or
// `--replay <file>`, and `--speed <steps>` for the steps of each second. `--profile <file>` writes the times of each
// frame, and `--door` opens the door of the window (game_door.c). It makes the play and begins the world, then takes
// the cells of the view and its compositor. It takes the cell of the frame once, at the size of the largest monitor.
// Then it opens the window at the largest whole scale of the view that fits three quarters of that monitor, and runs
// it.
//
// A save under the folder of the game gives back the cells of the play and takes them again. The frame and
// the window stay. As the window closes, it writes the record and gives each cell back.
//
// A program that `reddo package` made has its pack behind it, or in the file `<program>.pack` beside it. It plays the
// game of that pack, and its words are the options alone (game_pack.h)
#include "../../includes/reddo/icon/reddo_icon.h"
#include "../../includes/reddo/reddo2d/answer.h"
#include "../../includes/reddo/reddo2d/game_internal.h"
#include "../../includes/reddo/reddo2d/game_pack.h"
#include "../../includes/reddo/reddo2d/play_internal.h"
#include "../../includes/reddo/window/pace.h"
#include "base/arith/arith.h"
#include "base/pool/pool.h"
#include "base/system_calls/query_calls.h"
#include "base/system_calls/system_calls.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "game_compositor.h"
#include "program/command_line/saved_setting.h"
#include "text/messages/messages.h"
#include "window/block.h"
#include "window/pages.h"

// The pool of the game compositor, the regions of the temporary tier among them. The frames of a skeleton bake at the
// scale of the window, and thus they take the square of the scale times their pixels. A game on a large monitor needs
// more than the pool of the command line. The bake of a large skeleton of Spine gives 2 GiB of pages. The system
// gives a page only where the game writes it
#define GAME_POOL_BYTES (3ULL << 30u)

static GameCompositor s_game;

// the pool at GAME_POOL_BYTES, or at the budget of the setting of the window where that budget is larger
unsigned long long program_pool_bytes(int count, char **words)
{
    (void)count;
    (void)words;
    const unsigned long long budget = pool_budget_bytes();
    return ((budget > GAME_POOL_BYTES) ? budget : GAME_POOL_BYTES) - (unsigned long long)MMGR_CARCER_REGION_AREA;
}

// the message `args` with a line end, written to the standard output
static void game_said(const MessageCfg *args)
{
    char text[REDDO2D_MAP_PATH_BYTES + ERR_MSG_MAX_LEN];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    MessageCfg message = *args;
    message.out = &line;
    command_line_message_put(&message);
    mmgr_line_ch(&line, '\n');
    const embed_word length = mmgr_line_finish(&line);
    EMBED_CALL(query_errors_internal.terminal_write, QueryErrorsCtx, .errors = 0, .text = text, .length = length);
}

// The refusal `answer` said, at the file `path` and its line `line`, 0 for none. A refusal of a `.game` file takes the
// reason of a game. The answer is 1, the exit of a refusal
static int game_refused(const char *path, unsigned int line, unsigned int answer)
{
    const char *const dot =
        EMBED_CALL(cellul.chr_last, CatenaFinitaCfg, .src = path, .cap = REDDO2D_MAP_PATH_BYTES, .byte = '.');
    const unsigned int game =
        ((dot != EMBED_NULL) && EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = dot, .other = ".game", .cap = 6u)) ? 1u
                                                                                                                 : 0u;
    const char *const reason = EMBED_CALL(reddo2d_answer.reason, Reddo2dAnswerCfg, .answer = answer, .game = game);
    game_said(&(MessageCfg){.id = (line != 0u) ? "player.refusal-line" : "player.refusal",
                            .names = (const char *const[]){"file", "reason"},
                            .values = (const char *const[]){path, reason},
                            .count = 2u,
                            .number_names = (const char *const[]){"line"},
                            .numbers = (const unsigned long long[]){line},
                            .number_count = 1u});
    return 1;
}

// The steps of each second of `game` read from the word `word`, a whole number from 1 to 240 as the `speed` of a game.
// The answer is 1, or 0 where the word does not read
static int game_speed_read(GameCompositor *game, const char *word)
{
    double number = 0.0;
    const int read = (statement_number(game_word(word), &number) == REDDO2D_READ) && (number >= 1.0) &&
                     (number <= 240.0) && (number == arith_floor(number));
    // a whole number from 1 to 240 lies inside 32 bits
    game->speed = read ? (unsigned int)number : 0u;
    return read;
}

// The pack in the file at `path` opened, and its game made that of `game`. The answer is that of the open
static unsigned int game_pack_opened(GameCompositor *game, const char *path)
{
    // the program plays one game
    static char s_path[REDDO2D_MAP_PATH_BYTES];
    const unsigned int answer = EMBED_CALL(reddo2d_game_pack.opened, Reddo2dGamePackCfg, .path = path,
                                           .path_out = s_path, .path_room = REDDO2D_MAP_PATH_BYTES);
    game->packed = (answer == REDDO2D_READ) ? 1u : 0u;
    // the path of a pack that does not open can lie in the memory of the caller, and thus it does not stay here
    game->game_file = (answer == REDDO2D_READ) ? s_path : EMBED_NULL;
    return answer;
}

// The pack of this program opened: the one behind it, else the one beside it. 1, or 0 for a program with none
static int game_own_pack_opened(GameCompositor *game)
{
    char path[PATH_MAX_LEN] = "";
    const embed_word length = platform_program_path(path, PATH_MAX_LEN);
    if ((length == 0u) || (game_pack_opened(game, path) == REDDO2D_READ))
    {
        return length != 0u;
    }
    VerbaLinea line = {path, EMBED_SIZEOF(path), length};
    mmgr_line_put(&line, REDDO2D_PACK_END);
    return (mmgr_line_finish(&line) != 0u) && (game_pack_opened(game, path) == REDDO2D_READ);
}

// whether `path` ends with the end of a pack
static int game_pack_named(const char *path)
{
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = path, .cap = PATH_MAX_LEN);
    const embed_word end = EMBED_SIZEOF(REDDO2D_PACK_END) - 1u;
    return (length > end) && EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = path + length - end,
                                        .other = REDDO2D_PACK_END, .cap = end + 1u);
}

// The options of the program from the word `first` on read into `game`. The answer is 1, or 0 where they do not read
static int game_words_read(GameCompositor *game, int word_count, char **words, int first)
{
    int read = 1;
    for (int at = first; read && (at < word_count); at += 2)
    {
        if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = words[at], .other = "--gpu", .cap = 16u))
        {
            // the option stands alone, and the next word is an option again
            game->gpu = 1u;
            at -= 1;
            continue;
        }
        if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = words[at], .other = "--door", .cap = 16u))
        {
            game->door = 1u;
            at -= 1;
            continue;
        }
        const int record = EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = words[at], .other = "--record", .cap = 16u);
        const int replay = EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = words[at], .other = "--replay", .cap = 16u);
        const int speed = EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = words[at], .other = "--speed", .cap = 16u);
        const int profile = EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = words[at], .other = "--profile", .cap = 16u);
        if (speed)
        {
            read = (at + 1 < word_count) && (game->speed == 0u) && game_speed_read(game, words[at + 1]);
            continue;
        }
        if (profile)
        {
            read = (at + 1 < word_count) && (game->times_path[0] == '\0');
            VerbaLinea times = mmgr_line_over(game->times_path, REDDO2D_MAP_PATH_BYTES);
            mmgr_line_put(&times, read ? words[at + 1] : "");
            read = read && (mmgr_line_finish(&times) > 0u);
            continue;
        }
        read = (record || replay) && (at + 1 < word_count) && (game->replay_mode == GAME_REPLAY_NONE);
        game->replay_mode = record ? GAME_REPLAY_RECORD : GAME_REPLAY_PLAY;
        VerbaLinea path = mmgr_line_over(game->replay_path, REDDO2D_MAP_PATH_BYTES);
        mmgr_line_put(&path, read ? words[at + 1] : "");
        read = read && (mmgr_line_finish(&path) > 0u);
    }
    return read;
}

void game_window(const GameCompositor *game, unsigned int *width, unsigned int *height)
{
    *width = (game->client_width < game->monitor_width) ? game->client_width : game->monitor_width;
    *height = (game->client_height < game->monitor_height) ? game->client_height : game->monitor_height;
}

// The room of the view of `game` into `width` and `height`. It is the size of its window. Before the window has a
// size, it is three quarters of the largest monitor, which the window opens at
static void game_room(const GameCompositor *game, unsigned int *width, unsigned int *height)
{
    game_window(game, width, height);
    const int sized = game->client_width != 0u;
    *width = sized ? *width : ((game->monitor_width * 3u) / 4u);
    *height = sized ? *height : ((game->monitor_height * 3u) / 4u);
}

// The largest whole scale of the view of `game` in its room, 1 at least
static unsigned int game_scale(const GameCompositor *game)
{
    unsigned int width = 0u;
    unsigned int height = 0u;
    game_room(game, &width, &height);
    return EMBED_CALL(reddo2d_runner.scale, Reddo2dRunnerCfg, .runner_read = &game->runner, .width = width,
                      .height = height);
}

// the start of the numbers of chance of a new play, from the clock. It is odd, and thus it is never 0
static unsigned int game_chance(void)
{
    // the low 32 bits of the clock change the most
    return (unsigned int)(platform_clock_ns() & 0xffffffffULL) | 1u;
}

// The runner of `game` begun from its files, and the replay read or begun. The answer is REDDO2D_READ, or a refusal
// with its file in `path_out` and its line in `line_out`, 0 for none. A refusal gives back each cell that the call took
static unsigned int game_begun(GameCompositor *game, const char **path_out, unsigned int *line_out)
{
    unsigned int width = 0u;
    unsigned int height = 0u;
    game_room(game, &width, &height);
    unsigned int window_width = 0u;
    unsigned int window_height = 0u;
    game_window(game, &window_width, &window_height);
    unsigned int answer =
        EMBED_CALL(reddo2d_runner.begun, Reddo2dRunnerCfg, .runner = &game->runner, .path = game->game_file,
                   .owner = g_game_owner, .width = width, .height = height, .window_width = window_width,
                   .window_height = window_height, .width_max = game->monitor_width, .height_max = game->monitor_height,
                   .path_out = path_out, .line_out = line_out, .chance = game_chance());
    const Reddo2dGame *const read = &game->runner.play.game;
    if ((answer == REDDO2D_READ) && (game->replay_mode == GAME_REPLAY_PLAY))
    {
        *path_out = game->replay_path;
        answer = EMBED_CALL(reddo2d_replay.read, Reddo2dReplayCfg, .replay = &game->replay, .game_read = read,
                            .path = game->replay_path, .owner = g_game_owner, .line_out = line_out);
        if (answer != REDDO2D_READ)
        {
            EMBED_CALL(reddo2d_runner.ended, Reddo2dRunnerCfg, .runner = &game->runner);
        }
        else
        {
            // the create events of the world can take a number of chance, and thus the world begins with that of the
            // record
            game->runner.chance = game->replay.chance;
            EMBED_CALL(reddo2d_runner.rewound, Reddo2dRunnerCfg, .runner = &game->runner);
        }
    }
    if ((answer == REDDO2D_READ) && (game->replay_mode == GAME_REPLAY_RECORD))
    {
        // a record of a game with no number of chance does not tell of one
        const Reddo2dWorld *const world = &game->runner.world;
        EMBED_CALL(reddo2d_replay.begun, Reddo2dReplayCfg, .replay = &game->replay, .game_read = read,
                   .owner = g_game_owner, .chance = ((world->walks | world->chances) != 0u) ? game->runner.chance : 0u);
    }
    game->whole = 1u;
    return answer;
}

// The window of the game opened at the largest whole scale of the view that fits three quarters of the largest
// monitor, at its middle. The answer is 1, or 0 where the system opens no window
static int game_window_opened(GameCompositor *game)
{
    const unsigned int monitor_width = game->monitor_width;
    const unsigned int monitor_height = game->monitor_height;
    const unsigned int width = game->runner.play.game.view_width;
    const unsigned int height = game->runner.play.game.view_height;
    const unsigned int scale = game_scale(game);
    // a window at three quarters of a monitor at most has sides far below the range of an int
    const WindowPosition place = {(int)((monitor_width - (width * scale)) / 2u),
                                  (int)((monitor_height - (height * scale)) / 2u), width * scale, height * scale, 0};
    char reason[256];
    VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    game->system =
        EMBED_CALL(system_position_title.open, SystemPositionTitleCfg, .place = &place,
                   .title = game->runner.play.game.name, .events = game_events(), .context = game, .err_msg = &why);
    if (game->system == EMBED_NULL)
    {
        (void)mmgr_line_finish(&why);
        game_said(&(MessageCfg){.id = "player.no-window",
                                .names = (const char *const[]){"reason"},
                                .values = (const char *const[]){reason},
                                .count = 1u});
        return 0;
    }
    EMBED_CALL(system_table.act, SystemCfg, .system = game->system, .act = ACT_DECORATED);
    (void)EMBED_CALL(system_gamepads.pads, SystemPadsCfg, .system = game->system, .on = 1, .owner = g_game_owner);
    return 1;
}

void game_icon_given(const GameCompositor *game)
{
    Raster title;
    Raster taskbar;
    if (EMBED_CALL(path_icon.window, PathIconCfg, .icon = &s_reddo_icon, .title = &title, .taskbar = &taskbar,
                   .owner = g_game_owner))
    {
        EMBED_CALL(system_title_icon.icon, SystemTitleIconCfg, .system = game->system, .title_icon = &title,
                   .taskbar_icon = &taskbar);
        g_platform_guard->buf_release(title.pixels, g_game_owner);
    }
}

// The door of `game` opened where `--door` asks for it. The answer is 1, or 0 for a door that does not open
static int game_door_asked(GameCompositor *game)
{
    char reason[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    if ((game->door == 0u) || game_door_opened(game, &why))
    {
        return 1;
    }
    (void)mmgr_line_finish(&why);
    game_said(&(MessageCfg){.id = "player.no-door",
                            .names = (const char *const[]){"reason"},
                            .values = (const char *const[]){reason},
                            .count = 1u});
    return 0;
}

// The clock of the steps of `game` begun at the speed of `--speed`, else at the speed of its game, with no step yet.
// Its sound begins too. A step does the same work at each speed. A slow clock shows the same steps
static void game_started(GameCompositor *game)
{
    EMBED_CALL(reddo2d_runner.started, Reddo2dRunnerCfg, .runner = &game->runner, .speed = game->speed);
}

// the call of the watch of the folder of the game at a save, on the thread of the watch
static void game_files_changed(void)
{
    (void)EMBED_ATOMIC_EXCHANGE_32(&s_game.changed, 1u);
}

// The window run until it closes, with the pacer beside it. A watch of the folder of the game runs beside it too,
// except in a play again and for a game from a pack. The work after the loop is game_left
static void game_run(GameCompositor *game)
{
    game_started(game);
    char folder[REDDO2D_MAP_PATH_BYTES];
    game->watched =
        (game->replay_mode != GAME_REPLAY_PLAY) && (game->packed == 0u) &&
        (play_beside(folder, game->runner.play.game_path, ".") == REDDO2D_READ) &&
        EMBED_CALL(folder_watch_internal.start, FolderWatchCtx, .folder = folder, .changed = game_files_changed);
    if (reddo_pacer_begun(game->system))
    {
        reddo_pace_given(REDDO_PACER_REFRESH);
    }
    game->running = 1u;
    EMBED_CALL(system_table.run, SystemCfg, .system = game->system);
}

// the run of `game` given back: the text of its record, then the cells of its play
static void game_run_given(GameCompositor *game)
{
    if (game->replay_mode == GAME_REPLAY_RECORD)
    {
        platform_text_ended(&game->replay.text);
    }
    EMBED_CALL(reddo2d_runner.ended, Reddo2dRunnerCfg, .runner = &game->runner);
}

void game_restarted(GameCompositor *game)
{
    if (game->refused == 0u)
    {
        game_run_given(game);
    }
    const char *path = EMBED_NULL;
    unsigned int line = 0u;
    const unsigned int answer = game_begun(game, &path, &line);
    game->refused = (answer != REDDO2D_READ) ? (unsigned int)game_refused(path, line, answer) : 0u;
    if (game->refused == 0u)
    {
        game_started(game);
    }
}

void game_rescaled(GameCompositor *game, unsigned int scale)
{
    const Reddo2dPlay *const play = &game->runner.play;
    unsigned int width = 0u;
    unsigned int height = 0u;
    game_window(game, &width, &height);
    const unsigned int answer = EMBED_CALL(reddo2d_runner.rescaled, Reddo2dRunnerCfg, .runner = &game->runner,
                                           .scale = scale, .window_width = width, .window_height = height,
                                           .width_max = game->monitor_width, .height_max = game->monitor_height);
    game->refused = (answer != REDDO2D_READ) ? (unsigned int)game_refused(play->path, play->line, answer) : 0u;
    if ((game->refused != 0u) && (game->replay_mode == GAME_REPLAY_RECORD))
    {
        platform_text_ended(&game->replay.text);
    }
}

// the end of a record or of a play again said, and the record written to its file. The answer is the exit of the
// program
static int game_replay_ended(GameCompositor *game)
{
    if ((game->replay_mode == GAME_REPLAY_RECORD) && (game->refused != 0u))
    {
        // the files of the game refuse, and the record of their run holds nothing to write
        return 1;
    }
    if (game->replay_mode == GAME_REPLAY_RECORD)
    {
        const unsigned int answer =
            EMBED_CALL(reddo2d_replay.written, Reddo2dReplayCfg, .replay = &game->replay, .path = game->replay_path);
        return (answer == REDDO2D_READ) ? 0 : game_refused(game->replay_path, 0u, answer);
    }
    if (game->replay_mode == GAME_REPLAY_PLAY)
    {
        const unsigned long long steps = (game->differs != 0u) ? game->differs_step : game->runner.steps;
        const char *const whole = (game->replay.digests == 0u) ? "player.digest-none" : "player.digest-same";
        game_said(&(MessageCfg){.id = (game->differs != 0u) ? "player.digest-differs" : whole,
                                .number_names = (const char *const[]){"steps"},
                                .numbers = &steps,
                                .number_count = 1u});
        EMBED_CALL(reddo2d_replay.ended, Reddo2dReplayCfg, .replay = &game->replay, .owner = g_game_owner);
        return (game->differs != 0u) ? 1 : 0;
    }
    return 0;
}

// The work after the loop of the window of `game`. The door, the pacer, the watch and the window end. Then the record
// and the times go to their files. The answer is the exit of the program
static int game_left(GameCompositor *game)
{
    game->running = 0u;
    game_door_closed();
    reddo_pacer_ended();
    if (game->watched != 0u)
    {
        folder_watch_stop();
    }
    EMBED_CALL(system_table.free, SystemCfg, .system = game->system);
    const int exit = game_replay_ended(game);
    return game_times_written(game) ? exit : game_refused(game->times_path, 0u, REDDO2D_UNWRITTEN);
}

// The same work for a system whose loop never comes back, as on iOS. The close of the platform calls it
static void game_left_at_close(void)
{
    if (s_game.running != 0u)
    {
        (void)game_left(&s_game);
    }
}

// The pages of the frame of `game` taken at the size of the largest monitor, or given back. The device of the graphics
// opens its heap over them, and it takes them from the start of a span that the system reserved. The answer of the take
// is 1, or 0 where the system has no pages
static int game_frame_taken(GameCompositor *game)
{
    const BlockPages *const pages = window_block_pages();
    const unsigned int pitch =
        EMBED_CALL(frame_buffer_raster_width.pitch, RasterWidthCfg, .width = game->monitor_width);
    game->frame_pixels = (unsigned long long)pitch * game->monitor_height;
    const unsigned long long bytes =
        ((game->frame_pixels * EMBED_SIZEOF(Color)) + BLOCK_POSITION - 1ULL) & ~(BLOCK_POSITION - 1ULL);
    void *const span = pages->reserve(bytes);
    if (span == EMBED_NULL)
    {
        return 0;
    }
    if (!pages->commit(span, bytes))
    {
        pages->free(span, bytes);
        return 0;
    }
    // Explicit cast reads the pages of the system as the pixels of the frame
    game->frame = (Raster){.pixels = (Color *)span};
    game->frame_span = span;
    game->frame_bytes = bytes;
    if (game->gpu != 0u)
    {
        // a raster with its pages is one that the device of the graphics reads
        game->frame.pages = span;
        game->frame.pages_bytes = bytes;
    }
    return 1;
}

static void game_frame_given(GameCompositor *game)
{
    if (game->frame_span != EMBED_NULL)
    {
        window_block_pages()->free(game->frame_span, game->frame_bytes);
        game->frame_span = EMBED_NULL;
        game->frame = (Raster){.width = 0u, .height = 0u};
    }
}

// The game begun from its files and run in its window, with the frame at the largest monitor. The answer is the exit
// of the program. The cells of the game go back before it
static int game_played(GameCompositor *game)
{
    EMBED_CALL(system_width.display_max, SystemWidthCfg, .width = &game->monitor_width,
               .height = &game->monitor_height);
    const char *path = EMBED_NULL;
    unsigned int line = 0u;
    const unsigned int answer = game_begun(game, &path, &line);
    if (answer != REDDO2D_READ)
    {
        return game_refused(path, line, answer);
    }
    int exit = 1;
    if (!game_frame_taken(game))
    {
        exit = game_refused(game->runner.play.game_path, 0u, REDDO2D_NO_CELL);
    }
    else if (!game_times_begun(game))
    {
        exit = game_refused(game->times_path, 0u, REDDO2D_NO_CELL);
    }
    else if (game_window_opened(game))
    {
        // a door that does not open stops no game
        (void)game_door_asked(game);
        (void)platform_at_close(game_left_at_close);
        game_run(game);
        exit = game_left(game);
    }
    game_frame_given(game);
    if (game->refused == 0u)
    {
        EMBED_CALL(reddo2d_runner.ended, Reddo2dRunnerCfg, .runner = &game->runner);
    }
    return exit;
}

int program_main(int word_count, char **words)
{
    GameCompositor *const game = &s_game;
    (void)pool_made(POOL_BYTES);
    char why[ERR_MSG_MAX_LEN];
    VerbaLinea err_msg = mmgr_line_over(why, EMBED_SIZEOF(why));
    // a list that does not read leaves the messages in English, and the game plays
    (void)saved_setting_language(&(SavedSettingCfg){.err_msg = &err_msg});
    const int own = game_own_pack_opened(game);
    if ((!own && (word_count < 2)) || !game_words_read(game, word_count, words, own ? 1 : 2))
    {
        game_said(&(MessageCfg){.id = "player.usage"});
        reddo2d_game_pack.closed();
        return 2;
    }
    game->game_file = own ? game->game_file : words[1];
    const unsigned int opened = (!own && game_pack_named(words[1])) ? game_pack_opened(game, words[1]) : REDDO2D_READ;
    const int exit = (opened == REDDO2D_READ) ? game_played(game) : game_refused(words[1], 0u, REDDO2D_UNREAD);
    reddo2d_game_pack.closed();
    return exit;
}

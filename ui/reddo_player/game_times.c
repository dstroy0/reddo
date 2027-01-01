// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_times.c: the times of each frame of a game, for `--profile <file>`. A wake of the window fills one record, and
// the records lie in one cell that the game takes at its start. The end of the game writes them as a table, with a
// line for each frame and a tab between two numbers.
//
// The first columns are the start of the wake and its steps. Then come the sides of the box that changed in the window.
// Each other column is a time of a part of the frame in nanoseconds
#include "game_compositor.h"

#include "platform/platform.h"

// the most frames of a profile: 18 minutes at 60 frames in a second. The frames after them give no record
#define GAME_TIMES_FRAMES 65536u

// the most bytes of the table, 256 for each frame
#define GAME_TIMES_BYTES (GAME_TIMES_FRAMES * 256ULL)

// the times that the runner gives, by their places in its profile. Then the parts of its draw
static const unsigned int s_runner_times[] = {REDDO2D_PROFILE_PHYSICS, REDDO2D_PROFILE_GATHER};
#define GAME_RUNNER_TIMES ((unsigned int)(EMBED_SIZEOF(s_runner_times) / EMBED_SIZEOF(s_runner_times[0])))

#define GAME_TIMES_HEAD                                                                                                \
    "at\tsteps\twidth\theight\tphysics\tgather\ttexts\tcompose\tpicture\tframed\tpresent\ttotal\ttiles\tcommands\n"

int game_times_begun(GameCompositor *game)
{
    game->times_count = 0u;
    // the records last as long as the game, through each frame: the persistent tier
    game->times = (game->times_path[0] == '\0') ? EMBED_NULL
                                                : (GameTimes *)g_platform_guard->persistent_buf_alloc(
                                                      GAME_TIMES_FRAMES * EMBED_SIZEOF(GameTimes), g_game_owner);
    return (game->times != EMBED_NULL) || (game->times_path[0] == '\0');
}

GameTimes *game_times_next(GameCompositor *game)
{
    if ((game->times == EMBED_NULL) || (game->times_count >= GAME_TIMES_FRAMES))
    {
        game->runner.profile = EMBED_NULL;
        return EMBED_NULL;
    }
    GameTimes *const times = &game->times[game->times_count];
    *times = (GameTimes){.at = platform_clock_ns()};
    game->runner.profile = &times->runner;
    return times;
}

int game_times_written(GameCompositor *game)
{
    if (game->times == EMBED_NULL)
    {
        return 1;
    }
    PlatformText text;
    platform_text_begun(&text, GAME_TIMES_BYTES, platform_owner_place(g_game_owner), PLATFORM_TIER_MOVABLE);
    VerbaLinea *const line = &text.line;
    mmgr_line_put(line, GAME_TIMES_HEAD);
    for (unsigned int at = 0u; at < game->times_count; at += 1u)
    {
        const GameTimes *const times = &game->times[at];
        // the sides of the box of a frame are not negative
        const unsigned long long first[4] = {times->at - game->times[0].at, times->steps,
                                             (unsigned long long)times->part.width,
                                             (unsigned long long)times->part.height};
        for (unsigned int column = 0u; column < 4u; column += 1u)
        {
            mmgr_line_decimal(line, first[column], 1u);
            mmgr_line_ch(line, '\t');
        }
        for (unsigned int column = 0u; column < GAME_RUNNER_TIMES; column += 1u)
        {
            mmgr_line_decimal(line, times->runner.ns[s_runner_times[column]], 1u);
            mmgr_line_ch(line, '\t');
        }
        for (unsigned int column = 0u; column < REDDO2D_PROFILE_DRAWS; column += 1u)
        {
            mmgr_line_decimal(line, times->runner.draw[column], 1u);
            mmgr_line_ch(line, '\t');
        }
        const unsigned long long last[3] = {times->framed, times->presented, times->total};
        for (unsigned int column = 0u; column < 3u; column += 1u)
        {
            mmgr_line_decimal(line, last[column], 1u);
            mmgr_line_ch(line, '\t');
        }
        mmgr_line_decimal(line, times->runner.tiles, 1u);
        mmgr_line_ch(line, '\t');
        mmgr_line_decimal(line, times->runner.count[REDDO2D_PROFILE_COMMANDS], 1u);
        mmgr_line_ch(line, '\n');
    }
    const char *const bytes = platform_text_bytes(&text);
    const int written =
        (bytes != EMBED_NULL) && platform_file_written(game->times_path, bytes, platform_text_size(&text));
    platform_text_ended(&text);
    g_platform_guard->buf_release(game->times, g_game_owner);
    game->times = EMBED_NULL;
    return written;
}

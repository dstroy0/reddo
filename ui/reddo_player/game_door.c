// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_door.c: the door of the player, which `--door` opens. Another program gives the game its keys there and reads
// its state. The shape copies the door of the music studio (ui/reddo_music/studio_window.c).
//
// The commands are the rows of commands.json that start with `player-`. A thread of the door puts each one on a queue
// and wakes the window. The window then runs them on its own thread, before the steps of its frame
#include "base/system_calls/query_calls.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "game_compositor.h"
#include "program/machine/reach.h"

// the bytes of the word of a command, and of the numbers of the state
#define DOOR_WORD_BYTES 32u
#define DOOR_STATE_BYTES 128u

// The game behind the door, EMBED_NULL for a door that is not open. Then the text of the state, and whether the door
// owes it as an answer
typedef struct
{
    GameCompositor *game;
    char state[DOOR_STATE_BYTES];
    int told;
} GameDoor;

static GameDoor s_door;

static int door_same(const char *one, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = one, .other = other, .cap = DOOR_WORD_BYTES) ? 1 : 0;
}

// The key of the second word pressed or let go, as the first word says. 1, or 0 where the words do not read. The input
// takes the way of an input of the window, and thus a record has it too
static int door_key(const char *const *words, unsigned int count)
{
    const int down = (count == 2u) && door_same(words[0], "down");
    const int up = (count == 2u) && door_same(words[0], "up");
    if (!down && !up)
    {
        return 0;
    }
    EMBED_CALL(game_events()->input, EachInputCfg, .context = s_door.game,
               .input = down ? KEY_PRESSED_INPUT(words[1], 0u, 0u) : KEY_RELEASED_INPUT(words[1], 0u));
    return 1;
}

// The state of the game as numbers, for the answer of its command. They are the steps of the world, the sides of the
// client in pixels, and whether the files of the game refuse
static int door_state(void)
{
    const GameCompositor *const game = s_door.game;
    const unsigned long long numbers[] = {game->runner.steps, game->client_width, game->client_height, game->refused};
    VerbaLinea line = mmgr_line_over(s_door.state, EMBED_SIZEOF(s_door.state));
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(numbers) / EMBED_SIZEOF(numbers[0])); at += 1u)
    {
        mmgr_line_put(&line, (at != 0u) ? " " : "");
        mmgr_line_decimal(&line, numbers[at], 1u);
    }
    s_door.told = mmgr_line_finish(&line) != 0u;
    return s_door.told ? REACH_HOLD : 0;
}

static int door_ran(const char *command, const char *const *words, unsigned int count)
{
    if (door_same(command, "player-key"))
    {
        return door_key(words, count);
    }
    if (door_same(command, "player-state"))
    {
        return door_state();
    }
    if (door_same(command, "player-close"))
    {
        s_door.game->leaves = 1u;
        return 1;
    }
    return REACH_NONE;
}

// the window woken where a command comes to the door. A thread of the door calls it
static void door_woken(void)
{
    EMBED_CALL(system_table.wake, SystemCfg, .system = s_door.game->system);
}

int game_door_opened(GameCompositor *game, VerbaLinea *why)
{
    s_door.game = game;
    char root[PATH_MAX_LEN] = "";
    // the door finds a window by the whole path of its folder
    (void)EMBED_CALL(query_capacity_path_internal.path_full, QueryCapacityPathCtx, .path = ".", .full = root,
                     .capacity = EMBED_SIZEOF(root));
    if (!reach_open(&(ReachCfg){.root = root, .woken = door_woken, .err_msg = why}))
    {
        s_door.game = EMBED_NULL;
        return 0;
    }
    return 1;
}

void game_door_taken(void)
{
    if (s_door.game == EMBED_NULL)
    {
        return;
    }
    (void)reach_take(&(ReachCfg){.run = door_ran});
    if (s_door.told)
    {
        s_door.told = 0;
        reach_held_answer(&(ReachCfg){.done = 1, .text = s_door.state});
    }
}

void game_door_closed(void)
{
    if (s_door.game != EMBED_NULL)
    {
        reach_forget();
        reach_close();
        s_door.game = EMBED_NULL;
    }
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_walk.c: the actions of an instance that walks from cell to cell. They are `move(<direction> [<object>] [<cells>]
// [skip])`, `turn(<direction> [<object>])`, `jump(<across> <down>)` and `interact`. The directions `toward` and `away`
// take the object whose first instance they mean
#include "cellularum_laboro/cellularum_laboro.h"
#include "game_internal.h"

// the words of the directions, in the order of REDDO2D_WAY_*
static const char *const s_ways[] = {"down",    "left",     "right",   "up",       "down_left", "down_right",
                                     "up_left", "up_right", "forward", "backward", "random",    "toward",
                                     "away",    "right_90", "left_90", "either_90"};
static const StatementWords s_way_words = {s_ways, (unsigned int)(EMBED_SIZEOF(s_ways) / EMBED_SIZEOF(s_ways[0]))};
_Static_assert((EMBED_SIZEOF(s_ways) / EMBED_SIZEOF(s_ways[0])) == (REDDO2D_WAY_EITHER_90 + 1u),
               "each direction must have its word");

// the cells of one order, and those of a jump on each axis, at most
#define WALK_CELLS 32767.0
#define WALK_JUMP 100.0

unsigned int game_facing_read(StatementWord word, double *number)
{
    unsigned int code = 0u;
    const unsigned int answer = statement_code(word, &s_way_words, &code);
    *number = (double)code;
    return ((answer == REDDO2D_READ) && (code < REDDO2D_FACINGS)) ? REDDO2D_READ : REDDO2D_UNKNOWN;
}

// the cells across and down of a jump into `action`. The answer is REDDO2D_READ, or a refusal
static unsigned int walk_jump_read(const Reddo2dChain *chain, Reddo2dAction *action)
{
    unsigned int answer = (chain->arguments == 2u) ? REDDO2D_READ : REDDO2D_WORD_COUNT;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < 2u); at += 1u)
    {
        double number = 0.0;
        answer = EMBED_CALL(reddo2d_chain.number, Reddo2dChainCfg, .chain_read = chain, .argument = at,
                            .low = -WALK_JUMP, .high = WALK_JUMP, .value_out = &number);
        // a jump of 100 cells at most holds in an int, and it goes to a whole cell
        action->box[at] = (embed_i32)number;
        answer = ((answer == REDDO2D_READ) && ((double)action->box[at] != number)) ? REDDO2D_NUMBER : answer;
    }
    return answer;
}

unsigned int game_walk_read(const Reddo2dGame *game, const Reddo2dChain *chain, Reddo2dAction *action)
{
    action->second_object = REDDO2D_NONE;
    if (chain->unit != REDDO2D_UNIT_NONE)
    {
        return REDDO2D_UNKNOWN;
    }
    if (action->verb == REDDO2D_VERB_INTERACT)
    {
        return (chain->arguments == 0u) ? REDDO2D_READ : REDDO2D_WORD_COUNT;
    }
    if (action->verb == REDDO2D_VERB_JUMP)
    {
        return walk_jump_read(chain, action);
    }
    unsigned int way = 0u;
    unsigned int answer = (chain->arguments != 0u) ? statement_code(game_word(chain->argument[0]), &s_way_words, &way)
                                                   : REDDO2D_WORD_COUNT;
    const int moves = action->verb == REDDO2D_VERB_MOVE;
    const int aimed = (way == REDDO2D_WAY_TOWARD) || (way == REDDO2D_WAY_AWAY);
    // a move has no quarter of a turn, and a turn goes to one of the four sides
    const int fits = moves ? (way < REDDO2D_WAY_RIGHT_90) : ((way < REDDO2D_FACINGS) || (way > REDDO2D_WAY_FORWARD));
    answer = ((answer == REDDO2D_READ) && !fits) ? REDDO2D_UNKNOWN : answer;
    unsigned int at = 1u;
    if ((answer == REDDO2D_READ) && aimed)
    {
        action->second_object =
            (chain->arguments > 1u) ? game_named(game, chain->argument[1], REDDO2D_GAME_OBJECT) : REDDO2D_NONE;
        answer = (action->second_object != REDDO2D_NONE)
                     ? REDDO2D_READ
                     : ((chain->arguments > 1u) ? REDDO2D_NAME_UNKNOWN : REDDO2D_WORD_COUNT);
        at = 2u;
    }
    // a direction is a small whole number
    action->box[0] = (embed_i32)way;
    action->box[1] = 1;
    action->box[2] = 0;
    const unsigned int last = chain->arguments;
    const int skips = moves && (last > at) && statement_word_is(game_word(chain->argument[last - 1u]), "skip");
    const unsigned int end = skips ? (last - 1u) : last;
    action->box[2] = skips ? 1 : 0;
    if ((answer == REDDO2D_READ) && moves && (end > at))
    {
        unsigned int cells = 0u;
        answer = game_whole(game_word(chain->argument[at]), 1.0, WALK_CELLS, &cells);
        // the cells are 32767 at most
        action->box[1] = (embed_i32)cells;
        at += 1u;
    }
    return ((answer == REDDO2D_READ) && (end != at)) ? REDDO2D_WORD_COUNT : answer;
}

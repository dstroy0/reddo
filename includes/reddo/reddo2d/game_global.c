// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_global.c: the global variables of a game, as GameMaker has them under `global`. A `global` gives a name and the
// value at the start of the game. The variable is of no instance, and it stays as the game goes to another room. The
// walk reads each of them, and then one sort puts them in the order of their names. A rule finds one by a binary
// search
#include "base/arith/arith.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "game_internal.h"
#include "memoria_operor/memoria_operor.h"

// the front of a value that names a global variable
static const char s_global_front[] = "global.";

// the number `number` into `value` in 47.16. The answer is REDDO2D_READ, or REDDO2D_RANGE
static unsigned int global_wide(double number, embed_i64 *value)
{
    if ((number < -REDDO2D_GLOBAL_MOST) || (number > REDDO2D_GLOBAL_MOST))
    {
        return REDDO2D_RANGE;
    }
    // a number of 31 bits times 65536 lies inside 64 bits
    *value = (embed_i64)arith_round_whole(number * 65536.0);
    return REDDO2D_READ;
}

unsigned int game_global_read(GameRead *read, const StatementWord *words, unsigned int count)
{
    Reddo2dGame *const game = read->game;
    if (count != 3u)
    {
        return REDDO2D_WORD_COUNT;
    }
    if (game->count.globals == game->room.globals)
    {
        return REDDO2D_TABLE_FULL;
    }
    double number = 0.0;
    Reddo2dGlobal *const global = &game->globals[game->count.globals];
    unsigned int answer = statement_number(words[2], &number);
    answer = (answer == REDDO2D_READ) ? global_wide(number, &global->value) : answer;
    answer = (answer == REDDO2D_READ) ? statement_name_set(global->name, words[1]) : answer;
    // the name is one link of a chain
    const int dotted =
        (answer == REDDO2D_READ) && EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = words[1].text,
                                               .cap = words[1].length, .other = ".", .other_len = 1u, .other_cap = 2u);
    global->line = read->line;
    game->count.globals += (answer == REDDO2D_READ) ? 1u : 0u;
    return dotted ? REDDO2D_UNKNOWN : answer;
}

// the order of two global variables by the bytes of their names
static int global_order(const void *left, const void *right)
{
    // a compare gives its sign alone, which an int holds
    return (int)EMBED_CALL(memor.cmp, MemoriaCfg, .src = ((const Reddo2dGlobal *)left)->name,
                           .other = ((const Reddo2dGlobal *)right)->name, .bytes = REDDO2D_CHAIN_BYTES);
}

unsigned int game_globals_sorted(Reddo2dGame *game, const CellOwner *owner, unsigned int *line_out)
{
    const unsigned int twice =
        statement_sorted(game->globals, game->count.globals, EMBED_SIZEOF(Reddo2dGlobal), global_order, owner);
    if (twice == 0u)
    {
        return REDDO2D_READ;
    }
    const unsigned int one = (twice != REDDO2D_NONE) ? game->globals[twice - 1u].line : 0u;
    const unsigned int other = (twice != REDDO2D_NONE) ? game->globals[twice].line : 0u;
    *line_out = (one > other) ? one : other;
    return (twice != REDDO2D_NONE) ? REDDO2D_TWICE : REDDO2D_NO_CELL;
}

unsigned int game_global_found(const Reddo2dGame *game, const char *name)
{
    unsigned int low = 0u;
    unsigned int high = game->count.globals;
    while (low < high)
    {
        const unsigned int middle = low + ((high - low) / 2u);
        // a compare gives its sign alone, which an int holds
        const int order = (int)EMBED_CALL(memor.cmp, MemoriaCfg, .src = game->globals[middle].name, .other = name,
                                          .bytes = REDDO2D_CHAIN_BYTES);
        if (order == 0)
        {
            return middle;
        }
        low = (order < 0) ? (middle + 1u) : low;
        high = (order < 0) ? high : middle;
    }
    return REDDO2D_NONE;
}

unsigned int game_global_sourced(const Reddo2dGame *game, const char *word, Reddo2dAction *action)
{
    if (!EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = word, .cap = REDDO2D_CHAIN_BYTES, .other = s_global_front))
    {
        return REDDO2D_NONE;
    }
    // the name of the variable goes into a name of its own, whole, as the search compares whole names
    const embed_word skip = EMBED_SIZEOF(s_global_front) - 1u;
    char name[REDDO2D_CHAIN_BYTES] = {0};
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = name, .src = word + skip, .bytes = REDDO2D_CHAIN_BYTES - skip);
    action->source = REDDO2D_SOURCE_GLOBAL;
    action->source_object = game_global_found(game, name);
    action->source_variable = 0u;
    return (action->source_object != REDDO2D_NONE) ? REDDO2D_READ : REDDO2D_NAME_UNKNOWN;
}

unsigned int game_global_action_read(const Reddo2dGame *game, const Reddo2dRule *rule, const Reddo2dChain *chain,
                                     Reddo2dAction *action)
{
    action->object = game_global_found(game, chain->star);
    action->variable = REDDO2D_NONE;
    if (action->object == REDDO2D_NONE)
    {
        return REDDO2D_NAME_UNKNOWN;
    }
    if ((action->verb == REDDO2D_VERB_RANDOM) || (action->verb == REDDO2D_VERB_FLOOR))
    {
        return game_chance_read(chain, REDDO2D_GLOBAL_MOST, action);
    }
    if ((chain->arguments != 1u) || (chain->unit != REDDO2D_UNIT_NONE))
    {
        return (chain->arguments != 1u) ? REDDO2D_WORD_COUNT : REDDO2D_UNKNOWN;
    }
    const unsigned int sourced = game_source_read(game, rule, chain->argument[0], action);
    if (sourced != REDDO2D_NONE)
    {
        return sourced;
    }
    double number = 0.0;
    unsigned int answer = statement_truth(game_word(chain->argument[0]), &number);
    answer = (answer == REDDO2D_READ)
                 ? answer
                 : EMBED_CALL(reddo2d_chain.number, Reddo2dChainCfg, .chain_read = chain, .argument = 0u,
                              .low = -REDDO2D_GLOBAL_MOST, .high = REDDO2D_GLOBAL_MOST, .value_out = &number);
    return (answer == REDDO2D_READ) ? global_wide(number, &action->wide) : answer;
}

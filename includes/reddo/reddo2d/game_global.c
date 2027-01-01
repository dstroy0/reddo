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
    Reddo2dGlobal *const global = &game->globals[game->count.globals];
    unsigned int answer = game_number_read(game, words[2], read->line, &global->value);
    // the name is one link of a chain
    answer = (answer == REDDO2D_READ) ? game_plain_name_set(global->name, words[1]) : answer;
    global->line = read->line;
    game->count.globals += (answer == REDDO2D_READ) ? 1u : 0u;
    return answer;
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
    // the front of a value that names a global variable
    const char *const front = game_word_at(GAME_WORDS_FRONT, GAME_TARGETS - 1u);
    if (!EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = word, .cap = REDDO2D_CHAIN_BYTES, .other = front))
    {
        return REDDO2D_NONE;
    }
    action->source_variable = 0u;
    return game_reference_read(game, game_word(word + game_word(front).length), &action->source, &action->source_object,
                               action->source_element);
}

unsigned int game_global_action_read(const Reddo2dGame *game, const Reddo2dRule *rule, const Reddo2dChain *chain,
                                     Reddo2dAction *action)
{
    action->variable = REDDO2D_NONE;
    if (REDDO2D_VERB_OF_ARRAY(action->verb))
    {
        action->target = REDDO2D_TARGET_ARRAY;
        action->object = game_array_found(game, game_word(chain->star));
        // a pointer array keeps its structs
        if ((action->object == REDDO2D_NONE) || (game->arrays[action->object].properties != 0u))
        {
            return (action->object == REDDO2D_NONE) ? REDDO2D_NAME_UNKNOWN : REDDO2D_UNKNOWN;
        }
        if (action->verb == REDDO2D_VERB_CLEAR)
        {
            return (chain->arguments == 0u) ? REDDO2D_READ : REDDO2D_WORD_COUNT;
        }
    }
    else
    {
        unsigned int source = REDDO2D_SOURCE_GLOBAL;
        const unsigned int named =
            game_reference_read(game, game_word(chain->star), &source, &action->object, action->element);
        if (named != REDDO2D_READ)
        {
            return named;
        }
        action->target = (source == REDDO2D_SOURCE_ELEMENT)  ? REDDO2D_TARGET_ELEMENT
                         : (source == REDDO2D_SOURCE_LENGTH) ? REDDO2D_TARGET_LENGTH
                                                             : REDDO2D_TARGET_GLOBAL;
        // the count of an array is a condition alone
        if ((action->target == REDDO2D_TARGET_LENGTH) && !REDDO2D_VERB_ASKS(action->verb))
        {
            return REDDO2D_UNKNOWN;
        }
    }
    if ((action->verb == REDDO2D_VERB_RANDOM) || (action->verb == REDDO2D_VERB_FLOOR))
    {
        return game_chance_read(chain, REDDO2D_CHANCE_MOST, action);
    }
    if ((chain->arguments != 1u) || (chain->unit != REDDO2D_UNIT_NONE))
    {
        return (chain->arguments != 1u) ? REDDO2D_WORD_COUNT : REDDO2D_UNKNOWN;
    }
    if ((chain->quoted & 1u) != 0u)
    {
        // a text goes into a variable and into an array, and it is the same as another one or it is not
        const int fits = (action->verb == REDDO2D_VERB_SET) || (action->verb == REDDO2D_VERB_EQUAL) ||
                         (action->verb == REDDO2D_VERB_NOT_EQUAL) || REDDO2D_VERB_OF_ARRAY(action->verb);
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = action->name, .src = chain->argument[0], .bytes = REDDO2D_CHAIN_BYTES);
        action->source = REDDO2D_SOURCE_NUMBER;
        action->wide = (Reddo2dNumber){.kind = REDDO2D_NUMBER_TEXT};
        return (fits && (action->target != REDDO2D_TARGET_LENGTH)) ? REDDO2D_READ : REDDO2D_UNKNOWN;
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
                              .low = -ARITH_F64_MAX, .high = ARITH_F64_MAX, .value_out = &number);
    action->wide = reddo2d_number_of(number);
    return answer;
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_picture.c: the actions of a picture over the room, `picture.<number>.<verb>(...)`. A picture shows a sprite at a
// place of the view. Its place, its scale, its opacity and its tint go to new values over a time, each by itself. An
// ease can slow the start or the end of such a change
#include "cellularum_laboro/cellularum_laboro.h"
#include "game_internal.h"
#include "memoria_operor/memoria_operor.h"

// the most steps of a change, and the most of a part of a tint
#define PICTURE_STEPS 32767.0
#define PICTURE_TONE 255.0

// the words of the eases, of the origins and of the blends, each in the order of its codes
static const char *const s_eases[] = {"linear", "ease_in", "ease_out", "ease_in_out"};
static const StatementWords s_ease_words = {s_eases, 4u};
static const char *const s_origins[] = {"top_left", "center", "sprite"};
static const StatementWords s_origin_words = {s_origins, 3u};
static const char *const s_blends[] = {"normal", "additive", "multiply", "screen"};
static const StatementWords s_blend_words = {s_blends, 4u};

// The word `at` of `chain` as a number from `low` to `high` in 16.16 into `out`. The answer is REDDO2D_READ, or a
// refusal
static unsigned int picture_number(const Reddo2dChain *chain, unsigned int at, double low, double high, embed_i32 *out)
{
    double number = 0.0;
    const unsigned int answer = statement_number(game_word(chain->argument[at]), &number);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    return ((number < low) || (number > high)) ? REDDO2D_RANGE : statement_fixed(number, out);
}

// The place from the words `first` and the one after it into `action`. Each is a number, or a variable as a source
// gives it. The answer is REDDO2D_READ, or a refusal
static unsigned int picture_place(const Reddo2dGame *game, const Reddo2dRule *rule, const Reddo2dChain *chain,
                                  unsigned int first, Reddo2dAction *action)
{
    Reddo2dAction second = {0};
    const unsigned int answers[2] = {game_source_read(game, rule, chain->argument[first], action),
                                     game_source_read(game, rule, chain->argument[first + 1u], &second)};
    action->second_source = second.source;
    action->second_object = second.source_object;
    action->second_variable = second.source_variable;
    unsigned int answer = REDDO2D_READ;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < 2u); at += 1u)
    {
        // REDDO2D_NONE is a word that names no variable
        answer = (answers[at] == REDDO2D_NONE)
                     ? picture_number(chain, first + at, -32768.0, 32767.0, &action->value[at])
                     : answers[at];
    }
    return answer;
}

// The time and the ease of a change, from the word `at` of `chain` to its last one, into `action`. A line can have
// neither. The answer is REDDO2D_READ, or a refusal
static unsigned int picture_change(const Reddo2dGame *game, const Reddo2dChain *chain, unsigned int at,
                                   Reddo2dAction *action)
{
    const unsigned int count = chain->arguments;
    unsigned int answer = REDDO2D_READ;
    const int eased = (count > at) && (statement_code(game_word(chain->argument[count - 1u]), &s_ease_words,
                                                      &action->ease) == REDDO2D_READ);
    const unsigned int end = eased ? (count - 1u) : count;
    const int clocked = (chain->unit == REDDO2D_UNIT_S) || (chain->unit == REDDO2D_UNIT_MS);
    action->steps = 0;
    if (end == (at + 1u))
    {
        double number = 0.0;
        answer = statement_number(game_word(chain->argument[at]), &number);
        const double second = (double)game->speed;
        const double rate =
            (chain->unit == REDDO2D_UNIT_S) ? second : ((chain->unit == REDDO2D_UNIT_MS) ? (second / 1000.0) : 1.0);
        const double steps = (number * rate) + 0.5;
        const int fits = (number >= 0.0) && (steps <= PICTURE_STEPS);
        // the steps are 32767 at most
        action->steps = fits ? (embed_i32)steps : 0;
        return ((answer == REDDO2D_READ) && !fits) ? REDDO2D_RANGE : answer;
    }
    // a unit of a time and an ease need a time
    return (end != at) ? REDDO2D_WORD_COUNT : ((clocked || eased) ? REDDO2D_UNKNOWN : REDDO2D_READ);
}

// the values of the picture action of the kind `kind` before its time, from `chain` into `action`
static unsigned int picture_values(const Reddo2dGame *game, const Reddo2dRule *rule, const Reddo2dChain *chain,
                                   unsigned int kind, Reddo2dAction *action)
{
    unsigned int answer = REDDO2D_READ;
    unsigned int code = 0u;
    switch (kind)
    {
    case REDDO2D_PICTURE_SHOW:
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = action->name, .src = chain->argument[0], .bytes = REDDO2D_CHAIN_BYTES);
        return picture_place(game, rule, chain, 1u, action);
    case REDDO2D_PICTURE_MOVE:
        return picture_place(game, rule, chain, 0u, action);
    case REDDO2D_PICTURE_SCALE:
        answer = picture_number(chain, 0u, -256.0, 256.0, &action->value[0]);
        return (answer == REDDO2D_READ) ? picture_number(chain, 1u, -256.0, 256.0, &action->value[1]) : answer;
    case REDDO2D_PICTURE_FADE:
        return picture_number(chain, 0u, 0.0, 1.0, &action->value[0]);
    case REDDO2D_PICTURE_TURN:
        return picture_number(chain, 0u, -360.0, 360.0, &action->value[0]);
    case REDDO2D_PICTURE_TINT:
        for (unsigned int part = 0u; (answer == REDDO2D_READ) && (part < 4u); part += 1u)
        {
            // the gray takes no number below 0
            answer = picture_number(chain, part, (part == 3u) ? 0.0 : -PICTURE_TONE, PICTURE_TONE, &action->box[part]);
        }
        return answer;
    case REDDO2D_PICTURE_BLEND:
    case REDDO2D_PICTURE_ORIGIN:
        answer = statement_code(game_word(chain->argument[0]),
                                (kind == REDDO2D_PICTURE_BLEND) ? &s_blend_words : &s_origin_words, &code);
        // a code is below 4
        action->value[0] = (embed_i32)code;
        return answer;
    default:
        return REDDO2D_READ;
    }
}

unsigned int game_picture_read(const Reddo2dGame *game, const Reddo2dRule *rule, const Reddo2dChain *chain,
                               Reddo2dAction *action)
{
    // the count of the values of each kind, in the order of REDDO2D_PICTURE_*
    static const unsigned int counts[REDDO2D_PICTURE_KINDS] = {1u, 0u, 1u, 2u, 1u, 2u, 3u, 4u, 1u};
    const unsigned int kind = action->place;
    const unsigned int values = counts[kind];
    const int changes = (kind == REDDO2D_PICTURE_MOVE) || (kind == REDDO2D_PICTURE_SCALE) ||
                        (kind == REDDO2D_PICTURE_FADE) || (kind == REDDO2D_PICTURE_TINT);
    const unsigned int unit = chain->unit;
    const int fits =
        (unit == REDDO2D_UNIT_NONE) || (changes && ((unit == REDDO2D_UNIT_S) || (unit == REDDO2D_UNIT_MS))) ||
        ((unit == REDDO2D_UNIT_PX) && ((kind == REDDO2D_PICTURE_SHOW) || (kind == REDDO2D_PICTURE_MOVE))) ||
        ((unit == REDDO2D_UNIT_DEG) && (kind == REDDO2D_PICTURE_TURN));
    unsigned int number = 0u;
    unsigned int answer = game_whole(game_word(chain->star), 1.0, (double)REDDO2D_PICTURES, &number);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    // the pictures count from 1, and their places from 0
    action->object = number - 1u;
    if ((chain->arguments < values) || (!changes && (chain->arguments != values)))
    {
        return REDDO2D_WORD_COUNT;
    }
    answer = fits ? picture_values(game, rule, chain, kind, action) : REDDO2D_UNKNOWN;
    return ((answer == REDDO2D_READ) && changes) ? picture_change(game, chain, values, action) : answer;
}

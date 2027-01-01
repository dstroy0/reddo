// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_screen.c: the actions of the whole screen. They are `screen.fade_out(<time>)`, `screen.fade_in(<time>)`,
// `screen.tint(<red> <green> <blue> <gray> [<time>])`, `screen.flash(<color> <time>)`,
// `screen.shake(<power> <speed> <time>)` and `screen.weather(<kind> [<power>] [<time>])`. A time is a count of steps,
// and `s` or `ms` before the values gives its unit
#include "game_internal.h"

// the steps of a fade with no time
#define SCREEN_FADE 24

// the most of a part of a tint, of the power or the speed of a shake, and of the steps of a change
#define SCREEN_TONE 255.0
#define SCREEN_SHAKE 9.0
#define SCREEN_STEPS 32767.0

// the words of the weather, in the order of REDDO2D_WEATHER_*
static const char *const s_weathers[] = {"none", "rain", "storm", "snow"};
static const StatementWords s_weather_words = {s_weathers, 4u};

// The time in the value `at` of `chain` into `action`, as whole steps of the game. The answer is REDDO2D_READ, or a
// refusal
static unsigned int screen_time_read(const Reddo2dGame *game, const Reddo2dChain *chain, unsigned int at,
                                     Reddo2dAction *action)
{
    double number = 0.0;
    const unsigned int answer = statement_number(game_word(chain->argument[at]), &number);
    const double second = (double)game->speed;
    const double rate =
        (chain->unit == REDDO2D_UNIT_S) ? second : ((chain->unit == REDDO2D_UNIT_MS) ? (second / 1000.0) : 1.0);
    const double steps = (number * rate) + 0.5;
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    if ((number < 0.0) || (steps > SCREEN_STEPS))
    {
        return REDDO2D_RANGE;
    }
    // the steps are 32767 at most
    action->value[0] = (embed_i32)steps;
    return REDDO2D_READ;
}

// The `count` whole numbers of `chain` from `low` to `high` into the box of `action`. The answer is REDDO2D_READ, or a
// refusal
static unsigned int screen_wholes_read(const Reddo2dChain *chain, unsigned int count, double low, double high,
                                       Reddo2dAction *action)
{
    unsigned int answer = REDDO2D_READ;
    for (unsigned int at = 0u; (answer == REDDO2D_READ) && (at < count); at += 1u)
    {
        double number = 0.0;
        answer = statement_number(game_word(chain->argument[at]), &number);
        answer = ((answer == REDDO2D_READ) && ((number < low) || (number > high))) ? REDDO2D_RANGE : answer;
        // a number of the range holds in an int
        action->box[at] = (answer == REDDO2D_READ) ? (embed_i32)number : 0;
        answer = ((answer == REDDO2D_READ) && ((double)action->box[at] != number)) ? REDDO2D_NUMBER : answer;
    }
    return answer;
}

unsigned int game_screen_read(const Reddo2dGame *game, const Reddo2dChain *chain, Reddo2dAction *action)
{
    // the values of each action before its time, in the order of REDDO2D_SCREEN_*
    static const unsigned int before[REDDO2D_SCREENS] = {0u, 0u, 1u, 2u, 4u, 2u};
    const unsigned int kind = action->place;
    const int weathers = kind == REDDO2D_SCREEN_WEATHER;
    // a weather of the kind `none` has no power
    const int clears = weathers && (chain->arguments != 0u) && statement_word_is(game_word(chain->argument[0]), "none");
    const unsigned int values = clears ? 1u : before[kind];
    const int fades = (kind == REDDO2D_SCREEN_FADE_IN) || (kind == REDDO2D_SCREEN_FADE_OUT);
    const int timed = chain->arguments == (values + 1u);
    const int bare = (chain->arguments == values) && (fades || weathers || (kind == REDDO2D_SCREEN_TINT));
    const int clocked = (chain->unit == REDDO2D_UNIT_S) || (chain->unit == REDDO2D_UNIT_MS);
    if (!timed && !bare)
    {
        return REDDO2D_WORD_COUNT;
    }
    if ((chain->unit != REDDO2D_UNIT_NONE) && (!clocked || !timed))
    {
        return REDDO2D_UNKNOWN;
    }
    unsigned int answer = REDDO2D_READ;
    if (kind == REDDO2D_SCREEN_FLASH)
    {
        double color = 0.0;
        answer = statement_color(game_word(chain->argument[0]), 8u, &color);
        // a color has 32 bits
        action->wide = reddo2d_number_whole((embed_i64)color);
    }
    else if (weathers)
    {
        unsigned int code = 0u;
        unsigned int power = 0u;
        answer = statement_code(game_word(chain->argument[0]), &s_weather_words, &code);
        answer = ((answer == REDDO2D_READ) && !clears)
                     ? game_whole(game_word(chain->argument[1]), 1.0, SCREEN_SHAKE, &power)
                     : answer;
        // a kind is below 4, and a power below 10
        action->box[0] = (embed_i32)code;
        action->box[1] = (embed_i32)power;
    }
    else if (kind == REDDO2D_SCREEN_TINT)
    {
        answer = screen_wholes_read(chain, values, -SCREEN_TONE, SCREEN_TONE, action);
        answer = ((answer == REDDO2D_READ) && (action->box[3] < 0)) ? REDDO2D_RANGE : answer;
    }
    else
    {
        answer = screen_wholes_read(chain, values, 1.0, SCREEN_SHAKE, action);
    }
    action->value[0] = fades ? SCREEN_FADE : 0;
    return ((answer == REDDO2D_READ) && timed) ? screen_time_read(game, chain, values, action) : answer;
}

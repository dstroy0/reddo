// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_sound.c: the actions of the sounds of a game. `audio_play_sound` plays a sound once. The music, the ambience and
// the jingle each have a deck of the mixer, which plays one sound at a time. The music and the ambience go round, and
// the music waits while a jingle plays.
//
// A play has the values `<sound> [<volume> [<pitch> [<balance> [<time>]]]]`, and the time is that of its fade
#include "game_internal.h"

// the most steps of a fade, and the least and the most pitch
#define SOUND_STEPS 32767.0
#define SOUND_PITCH_LEAST 0.0625
#define SOUND_PITCH_MOST 16.0

// The time in the word `at` of `chain` into `action`, as whole steps of the game. The answer is REDDO2D_READ, or a
// refusal
static unsigned int sound_time(const Reddo2dGame *game, const Reddo2dChain *chain, unsigned int at,
                               Reddo2dAction *action)
{
    double number = 0.0;
    const unsigned int answer = statement_number(game_word(chain->argument[at]), &number);
    const double second = (double)game->speed;
    const double rate =
        (chain->unit == REDDO2D_UNIT_S) ? second : ((chain->unit == REDDO2D_UNIT_MS) ? (second / 1000.0) : 1.0);
    const double steps = (number * rate) + 0.5;
    const int fits = (number >= 0.0) && (steps <= SOUND_STEPS);
    // the steps are 32767 at most
    action->steps = ((answer == REDDO2D_READ) && fits) ? (embed_i32)steps : 0;
    return ((answer == REDDO2D_READ) && !fits) ? REDDO2D_RANGE : answer;
}

// The word `at` of `chain` as a number from `low` to `high` into the value `value` of `action`. The answer is
// REDDO2D_READ, or a refusal
static unsigned int sound_value(const Reddo2dChain *chain, unsigned int at, double low, double high, unsigned int value,
                                Reddo2dAction *action)
{
    double number = 0.0;
    const unsigned int answer = statement_number(game_word(chain->argument[at]), &number);
    if (answer != REDDO2D_READ)
    {
        return answer;
    }
    return ((number < low) || (number > high)) ? REDDO2D_RANGE : statement_fixed(number, &action->box[value]);
}

unsigned int game_sound_read(const Reddo2dGame *game, const Reddo2dChain *chain, Reddo2dAction *action)
{
    const unsigned int count = chain->arguments;
    const int plays = (action->verb == REDDO2D_VERB_AUDIO_PLAY_SOUND) || (action->place == REDDO2D_AUDIO_PLAY);
    const int once = action->verb == REDDO2D_VERB_AUDIO_PLAY_SOUND;
    const int turns = !once && (action->place == REDDO2D_AUDIO_VOLUME);
    const int keeps = !once && (action->place == REDDO2D_AUDIO_KEEP);
    // the words before the time of an action, and the least words of it
    const unsigned int before = plays ? 4u : (turns ? 1u : 0u);
    const unsigned int least = (plays || turns) ? 1u : 0u;
    const unsigned int most = (once || keeps) ? before : (before + 1u);
    const int timed = (count == (before + 1u)) && (most > before);
    const int clocked = (chain->unit == REDDO2D_UNIT_S) || (chain->unit == REDDO2D_UNIT_MS);
    action->box[REDDO2D_AUDIO_VALUE_VOLUME] = REDDO2D_FIXED(1);
    action->box[REDDO2D_AUDIO_VALUE_PITCH] = REDDO2D_FIXED(1);
    action->box[REDDO2D_AUDIO_VALUE_BALANCE] = 0;
    action->steps = 0;
    if ((count < least) || (count > most))
    {
        return REDDO2D_WORD_COUNT;
    }
    if ((chain->unit != REDDO2D_UNIT_NONE) && (!clocked || !timed))
    {
        return REDDO2D_UNKNOWN;
    }
    unsigned int answer = REDDO2D_READ;
    if (plays)
    {
        action->object = game_named(game, chain->argument[0], REDDO2D_GAME_SOUND);
        answer = (action->object != REDDO2D_NONE) ? REDDO2D_READ : REDDO2D_NAME_UNKNOWN;
    }
    const unsigned int first = plays ? 1u : 0u;
    if ((answer == REDDO2D_READ) && (plays || turns) && (count > first))
    {
        answer = sound_value(chain, first, 0.0, 1.0, REDDO2D_AUDIO_VALUE_VOLUME, action);
    }
    if ((answer == REDDO2D_READ) && plays && (count > 2u))
    {
        answer = sound_value(chain, 2u, SOUND_PITCH_LEAST, SOUND_PITCH_MOST, REDDO2D_AUDIO_VALUE_PITCH, action);
    }
    if ((answer == REDDO2D_READ) && plays && (count > 3u))
    {
        answer = sound_value(chain, 3u, -1.0, 1.0, REDDO2D_AUDIO_VALUE_BALANCE, action);
    }
    return ((answer == REDDO2D_READ) && timed) ? sound_time(game, chain, before, action) : answer;
}

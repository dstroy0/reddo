// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_profile.c: the calls of game_profile.h, with the steps that only they take
#include "game_profile.h"
#include "../../../includes/reddo/reddo2d/answer.h"
#include "../../../includes/reddo/reddo2d/game.h"
#include "../../../includes/reddo/reddo2d/play.h"
#include "../../../includes/reddo/reddo2d/runner.h"
#include "../../../includes/reddo/reddo2d/statement.h"
#include "../../../includes/reddo/reddo2d/transform.h"
#include "../../../includes/reddo/reddo2d/world.h"
#include "../console.h"
#include "../reddo_text.h"
#include "base/arith/arith.h"
#include "base/system_calls/command_line_base.h"
#include "base/system_calls/command_line_base_calls.h"
#include "base/system_calls/query_internal.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "embed_dispatch_layout.h"
#include "embed_types.h"
#include "graphics/compositor/compositor.h"
#include "graphics/compositor/compositor_internal.h"
#include "memoria_operor/memoria_operor.h"
#include "program/command_line/commands.h"
#include "text/messages/messages.h"
#include "text/text.h"
#include "verba_scribo/verba_linea.h"
#include "verba_scribo/verba_scribo.h"
#include "window/image.h"
#include "window/input_event.h"

// the nanoseconds of the last digit of a time, a hundredth of a millisecond, and the count of them in a millisecond
#define GAME_PROFILE_DIGIT_NS 10000ULL

#define GAME_PROFILE_DIGITS 100ULL

// the least part of the chart that a typical frame fills before the chart takes a new top, as one over this count
#define GAME_PROFILE_LEAST_SHARE 6ULL

// `value` of the row `row` as text into the GAME_PROFILE_NUMBER_BYTES of `text`: a time in milliseconds, or a count
void game_profile_number(unsigned int row, unsigned long long value, char *text)
{
    VerbaLinea line = mmgr_line_over(text, GAME_PROFILE_NUMBER_BYTES);
    if (row < REDDO2D_PROFILE_TIMES)
    {
        const unsigned long long digits = value / GAME_PROFILE_DIGIT_NS;
        mmgr_line_decimal(&line, digits / GAME_PROFILE_DIGITS, 1u);
        mmgr_line_ch(&line, '.');
        mmgr_line_decimal(&line, digits % GAME_PROFILE_DIGITS, 2u);
    }
    else
    {
        mmgr_line_decimal(&line, value, 1u);
    }
    (void)mmgr_line_finish(&line);
}

unsigned long long game_profile_value(const GameProfileRing *ring, unsigned int row, unsigned int at)
{
    const unsigned int place = (ring->next + REDDO_GAME_EDITOR_SAMPLES - ring->count + at) % REDDO_GAME_EDITOR_SAMPLES;
    const Reddo2dProfile *const frame = &ring->frame[place];
    return (row < REDDO2D_PROFILE_TIMES) ? frame->ns[row] : frame->count[row - REDDO2D_PROFILE_TIMES];
}

unsigned long long game_profile_most(const GameProfileRing *ring, unsigned int row)
{
    unsigned long long most = 0ULL;
    for (unsigned int at = 0u; at < ring->count; at += 1u)
    {
        const unsigned long long value = game_profile_value(ring, row, at);
        most = (value > most) ? value : most;
    }
    return most;
}

unsigned long long game_profile_typical(const GameProfileRing *ring, unsigned int row)
{
    unsigned long long sorted[REDDO_GAME_EDITOR_SAMPLES] = {0ULL};
    for (unsigned int at = 0u; at < ring->count; at += 1u)
    {
        const unsigned long long value = game_profile_value(ring, row, at);
        unsigned int place = at;
        while ((place > 0u) && (sorted[place - 1u] > value))
        {
            sorted[place] = sorted[place - 1u];
            place -= 1u;
        }
        sorted[place] = value;
    }
    const unsigned long long middle = sorted[ring->count / 2u];
    // a step that most frames skip has a middle of 0, and its few frames are then the typical ones
    return (middle != 0ULL) ? middle : game_profile_most(ring, row);
}

unsigned long long game_profile_top(unsigned long long held, unsigned long long typical)
{
    const int stands = ((typical * 4ULL) <= (held * 3ULL)) && ((typical * GAME_PROFILE_LEAST_SHARE) >= held);
    return stands ? held : (typical * 2ULL);
}

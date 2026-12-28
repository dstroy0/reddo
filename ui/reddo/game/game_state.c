// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_state.c: the calls of game_state.h, with the steps that only they take
#include "game_state.h"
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

// the bytes of a line of a row: its word, its states and its identity, each with a blank or a line end after it
#define STATE_ROW_BYTES 32ULL

// the bytes of the other lines together, whose numbers are 35 at most
#define STATE_HEAD_BYTES 2048ULL

// the hex digits of an identity of 64 bits at most
#define STATE_DIGITS 16u

unsigned long long game_state_room(const ReddoSceneStateCfg *args)
{
    (void)args;
    return STATE_HEAD_BYTES +
           ((unsigned long long)EMBED_CALL(reddo_game_tree.states, ReddoGameTreeCfg, .at = 0u) * STATE_ROW_BYTES);
}

// a blank and the number `value` onto `out`
void game_state_put(VerbaLinea *out, double value)
{
    mmgr_line_put(out, " ");
    statement_value_put(out, value);
}

// the line of Grid and Snap onto `out`: its switches but that of the panel, and its values
void game_state_snap_put(VerbaLinea *out)
{
    ReddoSceneSnap snap;
    EMBED_CALL(reddo_scene_snap.read, ReddoSceneSnapCfg, .snap_out = &snap);
    mmgr_line_put(out, STATE_SNAP);
    for (unsigned int at = 0u; at < REDDO_SNAP_OPEN; at += 1u)
    {
        game_state_put(out, (double)snap.on[at]);
    }
    for (unsigned int at = 0u; at < REDDO_SNAP_VALUES; at += 1u)
    {
        game_state_put(out, snap.value[at]);
    }
    mmgr_line_put(out, "\n");
}

// The `count` numbers after the first word of `words` into `value`. 1, or 0 where the line has another count or a word
// that is no number
int game_state_numbers(const StatementWord *words, unsigned int words_count, double *value, unsigned int count)
{
    int reads = words_count == (count + 1u);
    for (unsigned int at = 0u; reads && (at < count); at += 1u)
    {
        reads = statement_number(words[at + 1u], &value[at]) == REDDO2D_READ;
    }
    return reads;
}

// the switches and the values of Grid and Snap put back
void game_state_snap_read(const double *value)
{
    ReddoSceneSnap snap;
    EMBED_CALL(reddo_scene_snap.read, ReddoSceneSnapCfg, .snap_out = &snap);
    for (unsigned int at = 0u; at < REDDO_SNAP_OPEN; at += 1u)
    {
        if ((value[at] > 0.0) != (snap.on[at] != 0))
        {
            EMBED_CALL(reddo_scene_snap.switched, ReddoSceneSnapCfg, .at = at);
        }
    }
    for (unsigned int at = 0u; at < REDDO_SNAP_VALUES; at += 1u)
    {
        EMBED_CALL(reddo_scene_snap.valued, ReddoSceneSnapCfg, .at = at, .value = value[REDDO_SNAP_OPEN + at]);
    }
}

// the tool, and Center and Global, put back
void game_state_tool_read(const double *value)
{
    if ((value[0] >= 0.0) && (value[0] < (double)REDDO_SCENE_TOOLS))
    {
        // the number is one of the six tools, as tested
        EMBED_CALL(reddo_scene_tool.used, ReddoSceneToolCfg, .tool = (unsigned int)value[0]);
    }
    if ((value[1] > 0.0) != (EMBED_CALL(reddo_scene_tool.centered, ReddoSceneToolCfg, .tool = 0u) != 0))
    {
        EMBED_CALL(reddo_scene_tool.centering, ReddoSceneToolCfg, .tool = 0u);
    }
    if ((value[2] > 0.0) != (EMBED_CALL(reddo_scene_tool.global, ReddoSceneToolCfg, .tool = 0u) != 0))
    {
        EMBED_CALL(reddo_scene_tool.globalizing, ReddoSceneToolCfg, .tool = 0u);
    }
}

// The line of a row into `state`. 1, or 0 where its states or its identity do not read
int game_state_row_read(StatementLine line, ReddoGameTreeState *state)
{
    StatementWord words[REDDO2D_WORDS];
    unsigned int count = 0u;
    double bits = 0.0;
    if ((statement_words_split(line.text, line.length, words, &count) != REDDO2D_READ) || (count != 3u) ||
        (statement_number(words[1], &bits) != REDDO2D_READ) || (bits < 0.0) ||
        (bits > (double)REDDO_GAME_TREE_STATE_BITS) || (words[2].length > STATE_DIGITS))
    {
        return 0;
    }
    unsigned long long end = 0ULL;
    // the number of the states is a few bits, as tested
    *state = (ReddoGameTreeState){.id = EMBED_CALL(text_at_size.hex, TextAtSizeCfg, .text = words[2].text, .at = 0ULL,
                                                   .size = words[2].length, .end = &end),
                                  .bits = (unsigned int)bits};
    return end == words[2].length;
}

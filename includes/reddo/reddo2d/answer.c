// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// answer.c: the reasons of the answers, a static table of their messages in the order of the codes
#include "answer.h"

#include "text/messages/messages.h"

// the reason of each answer, at the place of its code
static const char *const s_reasons[] = {
    "reddo2d.answer.read",         "reddo2d.answer.no-cell",     "reddo2d.answer.too-large",
    "reddo2d.answer.not-text",     "reddo2d.answer.no-head",     "reddo2d.answer.unknown",
    "reddo2d.answer.word-count",   "reddo2d.answer.number",      "reddo2d.answer.range",
    "reddo2d.answer.text-long",    "reddo2d.answer.twice",       "reddo2d.answer.name-unknown",
    "reddo2d.answer.block",        "reddo2d.answer.budget",      "reddo2d.answer.table-full",
    "reddo2d.answer.markup",       "reddo2d.answer.unwritten",   "reddo2d.answer.unread",
    "reddo2d.answer.sound-format", "reddo2d.answer.stopped",     "reddo2d.answer.web-missing",
    "reddo2d.answer.no-image",     "reddo2d.answer.frame-large",
};

_Static_assert((EMBED_SIZEOF(s_reasons) / EMBED_SIZEOF(s_reasons[0])) == (REDDO2D_FRAME_LARGE + 1u),
               "each answer of reddo2d.h must have its reason");

// The reason of each answer of the read of a game, as the answers table of game_format.md gives it. EMBED_NULL is an
// answer that the table does not hold, which takes its reason from the first table
static const char *const s_game_reasons[] = {
    "reddo2d.answer.game.read",
    "reddo2d.answer.game.no-cell",
    "reddo2d.answer.game.too-large",
    "reddo2d.answer.game.not-text",
    "reddo2d.answer.game.no-head",
    "reddo2d.answer.game.unknown",
    "reddo2d.answer.game.word-count",
    "reddo2d.answer.game.number",
    "reddo2d.answer.game.range",
    "reddo2d.answer.game.text-long",
    "reddo2d.answer.game.twice",
    "reddo2d.answer.game.name-unknown",
    "reddo2d.answer.game.block",
    EMBED_NULL,
    "reddo2d.answer.game.table-full",
    EMBED_NULL,
    EMBED_NULL,
    "reddo2d.answer.game.unread",
    EMBED_NULL,
    EMBED_NULL,
    EMBED_NULL,
    EMBED_NULL,
    EMBED_NULL,
};

_Static_assert((EMBED_SIZEOF(s_game_reasons) / EMBED_SIZEOF(s_game_reasons[0])) == (REDDO2D_FRAME_LARGE + 1u),
               "each answer of reddo2d.h must have its place in the reasons of a game");

const char *reddo2d_answer_reason(const Reddo2dAnswerCfg *args)
{
    const unsigned int count = (unsigned int)(EMBED_SIZEOF(s_reasons) / EMBED_SIZEOF(s_reasons[0]));
    const unsigned int answer = (args->answer < count) ? args->answer : REDDO2D_UNKNOWN;
    const char *const game = (args->game != 0u) ? s_game_reasons[answer] : EMBED_NULL;
    return command_line_message((game != EMBED_NULL) ? game : s_reasons[answer]);
}

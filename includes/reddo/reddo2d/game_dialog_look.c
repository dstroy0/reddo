// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// game_dialog_look.c: the statement `dialog`, which gives the windows of the dialogs of a game their look. Its keys
// name the sprites of a window, its colors and its sizes in pixels of the view. A game with no such line, and a line
// with no such key, have the looks of the tables here
#include "game_internal.h"
#include "memoria_operor/memoria_operor.h"

// The places of the values of the keys. The colors come first, in the order of REDDO2D_DIALOG_COLOR_*, and then the
// sizes, in the order of REDDO2D_DIALOG_SIZE_*
#define LOOK_SIZE(size_) (REDDO2D_DIALOG_COLORS + (size_))
#define LOOK_VALUES (REDDO2D_DIALOG_COLORS + REDDO2D_DIALOG_SIZES)

// the values at `number` put into `look`. The ruleset has the limits of each size
static void look_put(Reddo2dDialogLook *look, const double *number)
{
    for (unsigned int color = 0u; color < REDDO2D_DIALOG_COLORS; color += 1u)
    {
        // a color has 32 bits, and its alpha goes from its low byte to its high one
        const embed_u32 read = (embed_u32)number[color];
        look->color[color] = (read >> 8u) | (read << 24u);
    }
    for (unsigned int size = 0u; size < REDDO2D_DIALOG_SIZES; size += 1u)
    {
        // a size is 256 at most, and it goes down to a whole pixel
        look->size[size] = (embed_i32)number[LOOK_SIZE(size)];
    }
}

void game_dialog_look_begun(Reddo2dGame *game)
{
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &game->dialog, .val = 0, .bytes = EMBED_SIZEOF(game->dialog));
    look_put(&game->dialog, game_record(GAME_STATEMENT_DIALOG)->defaults);
}

unsigned int game_dialog_look_read(GameRead *read, const StatementWord *words, unsigned int count)
{
    Reddo2dDialogLook *const look = &read->game->dialog;
    if (look->line != 0u)
    {
        return REDDO2D_TWICE;
    }
    look->line = read->line;
    const RulesRecord *const ruled = game_record(GAME_STATEMENT_DIALOG);
    double number[LOOK_VALUES];
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = number, .src = ruled->defaults, .bytes = EMBED_SIZEOF(number));
    unsigned int text[REDDO2D_DIALOG_SPRITES * 2u] = {0u};
    unsigned int given = 0u;
    StatementRecord record = statement_record(ruled->keys, ruled->count, number, &given);
    record.text = text;
    record.limits = ruled->limits;
    unsigned int answer = statement_keys_read(read->text, EMBED_NULL, words + 1u, count - 1u, &record);
    for (unsigned int sprite = 0u; (answer == REDDO2D_READ) && (sprite < REDDO2D_DIALOG_SPRITES); sprite += 1u)
    {
        const StatementWord name = {read->text + text[sprite * 2u], text[(sprite * 2u) + 1u]};
        answer = (name.length != 0u) ? statement_name_set(look->sprite[sprite], name) : REDDO2D_READ;
    }
    if (answer == REDDO2D_READ)
    {
        look_put(look, number);
    }
    return answer;
}

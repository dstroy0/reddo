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

static const StatementKey s_look_keys[] = {
    {"back", REDDO2D_DIALOG_BACK, STATEMENT_TEXT, 0u},
    {"tile", REDDO2D_DIALOG_TILE, STATEMENT_TEXT, 0u},
    {"frame", REDDO2D_DIALOG_FRAME, STATEMENT_TEXT, 0u},
    {"cursor", REDDO2D_DIALOG_CURSOR, STATEMENT_TEXT, 0u},
    {"pause", REDDO2D_DIALOG_PAUSE, STATEMENT_TEXT, 0u},
    {"ground_color", REDDO2D_DIALOG_COLOR_GROUND, STATEMENT_COLOR, 0u},
    {"edge_color", REDDO2D_DIALOG_COLOR_EDGE, STATEMENT_COLOR, 0u},
    {"dim_color", REDDO2D_DIALOG_COLOR_DIM, STATEMENT_COLOR, 0u},
    {"cursor_color", REDDO2D_DIALOG_COLOR_CURSOR, STATEMENT_COLOR, 0u},
    {"text_color", REDDO2D_DIALOG_COLOR_TEXT, STATEMENT_COLOR, 0u},
    {"lines", LOOK_SIZE(REDDO2D_DIALOG_SIZE_LINES), STATEMENT_NUMBER, 0u},
    {"margin", LOOK_SIZE(REDDO2D_DIALOG_SIZE_MARGIN), STATEMENT_NUMBER, 0u},
    {"padding", LOOK_SIZE(REDDO2D_DIALOG_SIZE_PADDING), STATEMENT_NUMBER, 0u},
    {"frame_border", LOOK_SIZE(REDDO2D_DIALOG_SIZE_FRAME), STATEMENT_NUMBER, 0u},
    {"cursor_border", LOOK_SIZE(REDDO2D_DIALOG_SIZE_CURSOR), STATEMENT_NUMBER, 0u},
    {"back_margin", LOOK_SIZE(REDDO2D_DIALOG_SIZE_BACK), STATEMENT_NUMBER, 0u},
    {"back_alpha", LOOK_SIZE(REDDO2D_DIALOG_SIZE_ALPHA), STATEMENT_NUMBER, 0u},
};

// the colors as rrggbbaa, and then the sizes
static const double s_look_defaults[LOOK_VALUES] = {(double)0x101a30e0u,
                                                    (double)0xd8e0f0ffu,
                                                    (double)0x000000a0u,
                                                    (double)0xffffff50u,
                                                    (double)0xffffffffu,
                                                    4.0,
                                                    6.0,
                                                    7.0,
                                                    8.0,
                                                    4.0,
                                                    0.0,
                                                    255.0};

// the most of each size, in the order of REDDO2D_DIALOG_SIZE_*
static const double s_look_most[REDDO2D_DIALOG_SIZES] = {32.0, 256.0, 256.0, 256.0, 256.0, 256.0, 255.0};

const StatementKey *game_dialog_look_keys(unsigned int *count)
{
    *count = (unsigned int)(EMBED_SIZEOF(s_look_keys) / EMBED_SIZEOF(s_look_keys[0]));
    return s_look_keys;
}

// the values at `number` put into `look`. The answer is REDDO2D_READ, or REDDO2D_RANGE for a size past its range
static unsigned int look_put(Reddo2dDialogLook *look, const double *number)
{
    for (unsigned int color = 0u; color < REDDO2D_DIALOG_COLORS; color += 1u)
    {
        // a color has 32 bits, and its alpha goes from its low byte to its high one
        const embed_u32 read = (embed_u32)number[color];
        look->color[color] = (read >> 8u) | (read << 24u);
    }
    for (unsigned int size = 0u; size < REDDO2D_DIALOG_SIZES; size += 1u)
    {
        const double given = number[LOOK_SIZE(size)];
        const double least = (size == REDDO2D_DIALOG_SIZE_LINES) ? 1.0 : 0.0;
        if ((given < least) || (given > s_look_most[size]))
        {
            return REDDO2D_RANGE;
        }
        // a size is 256 at most, and it goes down to a whole pixel
        look->size[size] = (embed_i32)given;
    }
    return REDDO2D_READ;
}

void game_dialog_look_begun(Reddo2dGame *game)
{
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &game->dialog, .val = 0, .bytes = EMBED_SIZEOF(game->dialog));
    // each size of the table is inside its range
    (void)look_put(&game->dialog, s_look_defaults);
}

unsigned int game_dialog_look_read(GameRead *read, const StatementWord *words, unsigned int count)
{
    Reddo2dDialogLook *const look = &read->game->dialog;
    if (look->line != 0u)
    {
        return REDDO2D_TWICE;
    }
    look->line = read->line;
    double number[LOOK_VALUES];
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = number, .src = s_look_defaults, .bytes = EMBED_SIZEOF(number));
    unsigned int text[REDDO2D_DIALOG_SPRITES * 2u] = {0u};
    unsigned int given = 0u;
    StatementRecord record = statement_record(STATEMENT_KEYS(s_look_keys), number, &given);
    record.text = text;
    unsigned int answer = statement_keys_read(read->text, EMBED_NULL, words + 1u, count - 1u, &record);
    for (unsigned int sprite = 0u; (answer == REDDO2D_READ) && (sprite < REDDO2D_DIALOG_SPRITES); sprite += 1u)
    {
        const StatementWord name = {read->text + text[sprite * 2u], text[(sprite * 2u) + 1u]};
        answer = (name.length != 0u) ? statement_name_set(look->sprite[sprite], name) : REDDO2D_READ;
    }
    return (answer == REDDO2D_READ) ? look_put(look, number) : answer;
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// consoleview.c: the tabs of the foot, and the rows of the Project and of the Console (consoleview.h). The rows copy
// those of the inspector of the game view (gameview_inspector.c)
#include "consoleview.h"
#include "../console.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "gameview.h"
#include "gameview_inspector.h"
#include "projectview.h"
#include "text/messages/messages.h"

// the width of the count of a row and of Clear, in unscaled pixels
#define CONSOLEVIEW_COUNT 48
#define CONSOLEVIEW_CLEAR 56
// the bytes of the word of the button at most
#define CONSOLEVIEW_WORD_BYTES 64u

static const char s_clear[] = "reddo.console.clear";

// The rows under the last row on show, as the wheel moved them. At 0 a new row comes on show
static unsigned int s_under;

// 1 where the Console is on show in the foot of `laid`
static int consoleview_shown(const ReddoViewPanels *laid)
{
    return (laid->foot_on == REDDO_FOOT_CONSOLE) && (laid->body[REDDO_PANEL_FOOT].height > 0);
}

// The work in the body of the foot, with 1 into `shown` where the Project is on show there
static WorkCfg consoleview_inside(const WorkCfg *args, const ReddoViewPanels *laid, int *shown)
{
    WorkCfg inside = *args;
    inside.rect = laid->body[REDDO_PANEL_FOOT];
    *shown = (laid->foot_on == REDDO_FOOT_PROJECT) && (inside.rect.height > 0);
    return inside;
}

// the whole rows that the foot holds
static unsigned int consoleview_held(const WorkCfg *args, const ReddoViewPanels *laid)
{
    // the height of a body is not negative, and the height of a row is 2 at least
    return (unsigned int)(laid->body[REDDO_PANEL_FOOT].height / gameview_row_height(args));
}

// the most rows that can stand under the last row on show
static unsigned int consoleview_most(const WorkCfg *args, const ReddoViewPanels *laid)
{
    const unsigned int rows = EMBED_CALL(reddo_console.rows, ReddoConsoleCfg, .at = 0u);
    const unsigned int held = consoleview_held(args, laid);
    return (rows > held) ? (rows - held) : 0u;
}

// the first row on show
static unsigned int consoleview_first(const WorkCfg *args, const ReddoViewPanels *laid)
{
    const unsigned int most = consoleview_most(args, laid);
    return most - ((s_under < most) ? s_under : most);
}

// the place of Clear, at the right of the row of the tabs
static Rect consoleview_clear(const WorkCfg *args, const ReddoViewPanels *laid)
{
    const Rect head = laid->head[REDDO_PANEL_FOOT];
    const int wide = gameview_scaled(args, CONSOLEVIEW_CLEAR);
    return (Rect){head.x + head.width - wide, head.y, wide, head.height};
}

// The row at `line`: its text at the left. The count stands at the right where the text came more than one time
static void consoleview_row_draw(const WorkCfg *args, Rect line, const ReddoConsoleRow *row)
{
    const int pad = gameview_scaled(args, REDDO_GAMEVIEW_PAD);
    const int wide = gameview_scaled(args, CONSOLEVIEW_COUNT);
    const Rect text = {line.x + pad, line.y, line.width - (2 * pad) - wide, line.height};
    gameview_text_draw(args, text, row->text, row->length, args->palette->text, args->rect);
    if (row->times < 2u)
    {
        return;
    }
    char count[16];
    VerbaLinea times = mmgr_line_over(count, EMBED_SIZEOF(count));
    mmgr_line_decimal(&times, row->times, 1u);
    const embed_word length = mmgr_line_finish(&times);
    gameview_text_draw(args, (Rect){text.x + text.width + pad, line.y, wide, line.height}, count, length,
                       args->palette->status_quiet, args->rect);
}

void reddo_consoleview_draw(const WorkCfg *args, const ReddoViewPanels *laid)
{
    int project = 0;
    WorkCfg inside = consoleview_inside(args, laid, &project);
    if (project)
    {
        reddo_projectview_draw(&inside);
        return;
    }
    if (!consoleview_shown(laid))
    {
        return;
    }
    gameview_text_draw(
        args, consoleview_clear(args, laid), command_line_message(s_clear),
        EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = command_line_message(s_clear), .cap = CONSOLEVIEW_WORD_BYTES),
        args->palette->text_2, laid->head[REDDO_PANEL_FOOT]);
    const int height = gameview_row_height(args);
    Rect line = {inside.rect.x, inside.rect.y, inside.rect.width, height};
    const ReddoConsoleRow *row = EMBED_NULL;
    for (unsigned int at = consoleview_first(args, laid);
         (line.y < inside.rect.y + inside.rect.height) &&
         EMBED_CALL(reddo_console.row, ReddoConsoleCfg, .at = at, .row_out = &row);
         at += 1u)
    {
        consoleview_row_draw(&inside, line, row);
        line.y += height;
    }
}

int reddo_consoleview_hit(const WorkCfg *args, const ReddoViewPanels *laid)
{
    for (unsigned int tab = 0u; tab < REDDO_FOOTS; tab += 1u)
    {
        if (EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg, .rect = laid->foot[tab], .x = args->x,
                       .y = args->y))
        {
            *args->index_out = REDDO_CONSOLEVIEW_TABS + tab;
            return 1;
        }
    }
    int project = 0;
    const WorkCfg inside = consoleview_inside(args, laid, &project);
    if (project)
    {
        return reddo_projectview_hit(&inside);
    }
    if (!consoleview_shown(laid))
    {
        return 0;
    }
    const int cleared = EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg, .rect = consoleview_clear(args, laid),
                                   .x = args->x, .y = args->y);
    const int rowed = EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg, .rect = laid->body[REDDO_PANEL_FOOT],
                                 .x = args->x, .y = args->y);
    if (!cleared && !rowed)
    {
        return 0;
    }
    *args->index_out = cleared ? REDDO_CONSOLEVIEW_CLEAR : REDDO_CONSOLEVIEW_ROWS;
    return 1;
}

int reddo_consoleview_pressed(const WorkCfg *args)
{
    if ((args->index >= REDDO_PROJECTVIEW_ROWS) && (args->index < REDDO_PANEL_SPACES))
    {
        reddo_projectview_pressed(args);
        return 1;
    }
    if ((args->index < REDDO_CONSOLEVIEW_TABS) || (args->index > REDDO_CONSOLEVIEW_ROWS))
    {
        return 0;
    }
    if (args->index < REDDO_CONSOLEVIEW_CLEAR)
    {
        EMBED_CALL(reddo_view_panels.footed, ReddoViewPanelsCfg, .at = args->index - REDDO_CONSOLEVIEW_TABS);
    }
    else if (args->index == REDDO_CONSOLEVIEW_CLEAR)
    {
        EMBED_CALL(reddo_console.cleared, ReddoConsoleCfg, .at = 0u);
        s_under = 0u;
    }
    return 1;
}

int reddo_consoleview_wheel(const WorkCfg *args, const ReddoViewPanels *laid)
{
    int project = 0;
    const WorkCfg inside = consoleview_inside(args, laid, &project);
    if ((!project && !consoleview_shown(laid)) ||
        !EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg, .rect = laid->body[REDDO_PANEL_FOOT], .x = args->x,
                    .y = args->y))
    {
        return 0;
    }
    if (project)
    {
        reddo_projectview_wheel(&inside);
        return 1;
    }
    const long long most = (long long)consoleview_most(args, laid);
    const long long had = most - (long long)consoleview_first(args, laid);
    const long long asked = had - (long long)args->rows;
    // the rows under lie from 0 to `most`, inside an unsigned int
    s_under = (unsigned int)((asked < 0LL) ? 0LL : ((asked > most) ? most : asked));
    return 1;
}

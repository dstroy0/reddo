// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_menus.c: the menu bar of reddo and its open menus
#include "game/game_camera.h"
#include "reddo_parts.h"

// The menu bar of reddo, on the thread of the window. It is the menu bar of tab (ui/gui/src/menubar.h) over
// the catalog of reddo (commands.json), with the titles of the Unity editor. The calls stand in the order of tab
// (window.c in ui/gui/src).
//
// A press on a title opens its menu, and a press on a row runs its command. A press on neither closes each open menu.
// A right press on the Hierarchy opens the menu of the row at the pointer, as in the Unity editor.
//
// Alt with the first letter of a title opens its menu, and the arrows, Enter and Escape work in an open menu. A row
// that is of no use to the file on show does nothing and shows faded

// the open menus placed under their titles or beside their rows, and a frame owed
static void menus_placed(Reddo *reddo)
{
    EMBED_CALL(window_menubar_bar.menus_layout, WindowMenubarBarCfg, .menubar = &reddo->menubar,
               .frame = &reddo->frame);
    reddo->owed = 1;
}

// each open menu closed, and a frame owed where one was open
static void menus_shut(Reddo *reddo)
{
    if (menus_levels() != 0u)
    {
        menus_close(&(MenusCfg){.level = 0u});
        reddo->owed = 1;
    }
}

// The command of the row `chosen` run. A row that reddo fills has the whole path of its file as its words. The words of
// a row of the catalog are the help of its command, and the command then asks for its own
static void menus_chosen_run(Reddo *reddo, const CommandLineItem *chosen)
{
    // the texts of a row stand until the next read of a row, and the command can read one
    char path[PATH_MAX_LEN];
    VerbaLinea line = mmgr_line_over(path, EMBED_SIZEOF(path));
    mmgr_line_put(&line, chosen->args);
    (void)mmgr_line_finish(&line);
    const char *const words[1u] = {path};
    const int given = EMBED_CALL(path_internal.top, CommandLinePathCtx, .path = path) != 0ULL;
    (void)EMBED_CALL(reddo_command_run, ReddoCfg, .reddo = reddo, .text = chosen->command,
                     .words = given ? words : EMBED_NULL, .count = given ? 1u : 0u, .asking = 1);
}

int reddo_item_disabled(const CommandLineItem *item)
{
    // the skeleton view takes the commands of its hotkeys
    const int barred = reddo_hotkey_barred(reddo_state(), item->command);
    if (barred != REACH_NONE)
    {
        return barred;
    }
    const int packages = EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = item->command, .other = REDDO_COMMAND_PACKAGE,
                                    .cap = LABEL_MAX_LEN);
    return !EMBED_CALL(reddo_command_named, ReddoReadCfg, .text = item->command) || (packages && reddo_state()->game) ||
           EMBED_CALL(reddo_toolbar_off, ReddoReadCfg, .reddo = reddo_state(), .text = item->command) ||
           EMBED_CALL(reddo_game_selection.barred, ReddoGameEditorCfg, .name = item->command);
}

void reddo_menus_closed(const ReddoCfg *args)
{
    menus_shut(args->reddo);
}

int reddo_menus_pressed(const ReddoCfg *args)
{
    Reddo *const reddo = args->reddo;
    unsigned int level = 0u;
    unsigned int index = 0u;
    const unsigned int hit = reddo_menus_hit(reddo, args->input, &level, &index);
    if (hit == WINDOW_HIT_NONE)
    {
        menus_shut(reddo);
        return 0;
    }
    if (args->input->button != BUTTON_LEFT)
    {
        return 1;
    }
    if (hit == WINDOW_HIT_MENU_TITLE)
    {
        menus_title_press(&(MenusCfg){.at = index});
        menus_placed(reddo);
        return 1;
    }
    CommandLineItem chosen;
    const int chose =
        (level < menus_levels()) && menus_row_press(&(MenusCfg){.level = level, .at = index, .chosen = &chosen});
    menus_placed(reddo);
    if (chose)
    {
        menus_chosen_run(reddo, &chosen);
    }
    return 1;
}

void reddo_menus_popped(const ReddoCfg *args)
{
    Reddo *const reddo = args->reddo;
    const Input *const input = args->input;
    const unsigned int index = EMBED_CALL(window_work.hit, WorkCfg, .work_read = &reddo->work, .frame = &reddo->frame,
                                          .x = input->x, .y = input->y);
    if (EMBED_CALL(window_work.menu, WorkCfg, .work_read = &reddo->work, .frame = &reddo->frame, .index = index,
                   .x = input->x, .y = input->y))
    {
        menus_own_open(&(MenusCfg){
            .rows = EMBED_NULL, .count = menus_own_count(), .place = MENU_PLACE_POINT, .x = input->x, .y = input->y});
        menus_placed(reddo);
    }
}

// the place of the title that the pointer is on, empty for none
static Rect menus_title_pointed(const Reddo *reddo)
{
    const int at = reddo->menubar.pointed;
    return (at < 0) ? (Rect){0, 0, 0, 0} : reddo->menubar.title[at].rect;
}

void reddo_menus_moved(const ReddoCfg *args)
{
    Reddo *const reddo = args->reddo;
    const Rect left = menus_title_pointed(reddo);
    if (EMBED_CALL(window_menubar_glyphs_frame_x.move, WindowMenubarGlyphsFrameXCfg, .menubar = &reddo->menubar,
                   .frame = &reddo->frame, .x = args->input->x, .y = args->input->y))
    {
        reddo_box_hovered(reddo, left);
        reddo_box_hovered(reddo, menus_title_pointed(reddo));
    }
    unsigned int level = 0u;
    unsigned int index = 0u;
    const unsigned int hit = reddo_menus_hit(reddo, args->input, &level, &index);
    // a frame costs the whole window, and a move that stays on its title or its row changes nothing
    int changed = 0;
    if (hit == WINDOW_HIT_MENU_TITLE)
    {
        const int open = menus_open_title();
        menus_title_move(&(MenusCfg){.at = index});
        changed = menus_open_title() != open;
    }
    else if (hit == WINDOW_HIT_MENU_ROW)
    {
        const int pointed = menus_level_pointed(&(MenusCfg){.level = level});
        menus_row_move(&(MenusCfg){.level = level, .at = index});
        changed = menus_level_pointed(&(MenusCfg){.level = level}) != pointed;
    }
    if (changed)
    {
        menus_placed(reddo);
    }
}

int reddo_menus_wheeled(const ReddoCfg *args)
{
    Reddo *const reddo = args->reddo;
    const Input *const input = args->input;
    if (EMBED_CALL(window_menubar_glyphs_frame_x.wheel, WindowMenubarGlyphsFrameXCfg, .menubar = &reddo->menubar,
                   .frame = &reddo->frame, .x = input->x, .y = input->y, .rows = input->rows))
    {
        reddo->owed = 1;
        return 1;
    }
    menus_shut(reddo);
    return 0;
}

int reddo_menus_keyed(const ReddoCfg *args)
{
    Reddo *const reddo = args->reddo;
    CommandLineItem chosen;
    int chose = 0;
    if (!command_line_menus_key(&(MenusCfg){.name = args->text, .chosen = &chosen, .chose = &chose}))
    {
        return 0;
    }
    menus_placed(reddo);
    if (chose)
    {
        menus_chosen_run(reddo, &chosen);
    }
    return 1;
}

void reddo_menus_ticked(const ReddoCfg *args)
{
    if (menus_rest())
    {
        menus_placed(args->reddo);
    }
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_menus.c: the menu bar of the studio, over the menus of the catalog (program/command_line/commands.h). A row
// runs its command as a key of the row does. A row with too few words asks for them in the prompt
#include "pixel_window.h"
#include "program/command_line/commands.h"

// the open menus placed under their titles or beside their rows, and a frame owed
static void menus_placed(PixelWindow *window)
{
    EMBED_CALL(window_menubar_bar.menus_layout, WindowMenubarBarCfg, .menubar = &window->menubar,
               .frame = &window->frame);
    window->owed = 1;
}

static unsigned int menus_hit(const PixelWindow *window, const Input *input, unsigned int *level, unsigned int *index)
{
    return EMBED_CALL(window_menubar_x.hit, WindowMenubarXCfg, .menubar_read = &window->menubar,
                      .scale = window->frame.scale, .x = input->x, .y = input->y, .level = level, .index = index);
}

// the command of the row run. The texts of the row last until the next read of a row, and the command can read one
static void menus_chosen_run(const CommandLineItem *chosen)
{
    char name[LABEL_MAX_LEN];
    pixel_name_put(name, LABEL_MAX_LEN, chosen->command);
    (void)pixel_window_command(name, EMBED_NULL, 0u, 1);
}

static int row_disabled(const CommandLineItem *item)
{
    // a hidden row has a key of the view, and no command runs by it
    return item->hidden || pixel_command_disabled(pixel_window()->studio, item->command);
}

static int row_checked(const CommandLineItem *item)
{
    return pixel_checked(pixel_window()->studio, item->command);
}

void pixel_menus_begun(PixelWindow *window)
{
    EMBED_CALL(window_menubar.init, WindowMenubarCfg, .menubar = &window->menubar);
    menus_answers(&(MenusOpenCfg){.disabled = row_disabled, .checked = row_checked});
}

void pixel_menus_laid(PixelWindow *window)
{
    const WindowMenubar *const menubar = &window->menubar;
    const unsigned int titles = menu_titles();
    const int folded = menubar->folded_from < titles;
    menus_bar(&(MenusCfg){.displayed = folded ? menubar->folded_from : titles, .folded = folded});
}

void pixel_menus_closed(PixelWindow *window)
{
    if (menus_levels() != 0u)
    {
        menus_close(&(MenusCfg){.level = 0u});
        window->owed = 1;
    }
}

int pixel_menus_pressed(PixelWindow *window, const Input *input)
{
    unsigned int level = 0u;
    unsigned int index = 0u;
    const unsigned int hit = menus_hit(window, input, &level, &index);
    if (hit == WINDOW_HIT_NONE)
    {
        pixel_menus_closed(window);
        return 0;
    }
    if (input->button != BUTTON_LEFT)
    {
        return 1;
    }
    if (hit == WINDOW_HIT_MENU_TITLE)
    {
        menus_title_press(&(MenusCfg){.at = index});
        menus_placed(window);
        return 1;
    }
    CommandLineItem chosen;
    const int chose =
        (level < menus_levels()) && menus_row_press(&(MenusCfg){.level = level, .at = index, .chosen = &chosen});
    menus_placed(window);
    if (chose)
    {
        menus_chosen_run(&chosen);
    }
    return 1;
}

int pixel_menus_wheeled(PixelWindow *window, const Input *input)
{
    if (EMBED_CALL(window_menubar_glyphs_frame_x.wheel, WindowMenubarGlyphsFrameXCfg, .menubar = &window->menubar,
                   .frame = &window->frame, .x = input->x, .y = input->y, .rows = input->rows))
    {
        window->owed = 1;
        return 1;
    }
    pixel_menus_closed(window);
    return 0;
}

int pixel_menus_keyed(PixelWindow *window, const char *name)
{
    CommandLineItem chosen;
    int chose = 0;
    // Alt with a letter opens a title of the bar only where it is not the key of a command, as Alt+C is
    if ((menus_levels() == 0u) && menus_keyed(&(MenusCfg){.name = name, .item = &chosen}))
    {
        return 0;
    }
    if (!command_line_menus_key(&(MenusCfg){.name = name, .chosen = &chosen, .chose = &chose}))
    {
        return 0;
    }
    menus_placed(window);
    if (chose)
    {
        menus_chosen_run(&chosen);
    }
    return 1;
}

void pixel_menus_moved(PixelWindow *window, const Input *input)
{
    int changed = EMBED_CALL(window_menubar_glyphs_frame_x.move, WindowMenubarGlyphsFrameXCfg,
                             .menubar = &window->menubar, .frame = &window->frame, .x = input->x, .y = input->y);
    unsigned int level = 0u;
    unsigned int index = 0u;
    const unsigned int hit = menus_hit(window, input, &level, &index);
    // a move that stays on its title or its row changes nothing, and a frame costs the whole window
    int placed = 0;
    if (hit == WINDOW_HIT_MENU_TITLE)
    {
        const int open = menus_open_title();
        menus_title_move(&(MenusCfg){.at = index});
        placed = menus_open_title() != open;
    }
    else if (hit == WINDOW_HIT_MENU_ROW)
    {
        const int pointed = menus_level_pointed(&(MenusCfg){.level = level});
        menus_row_move(&(MenusCfg){.level = level, .at = index});
        placed = menus_level_pointed(&(MenusCfg){.level = level}) != pointed;
    }
    if (placed)
    {
        menus_placed(window);
    }
    window->owed = changed || window->owed;
}

void pixel_menus_ticked(PixelWindow *window)
{
    if (menus_rest())
    {
        menus_placed(window);
    }
}

int pixel_menus_hold(const PixelWindow *window, const Input *input)
{
    unsigned int level = 0u;
    unsigned int index = 0u;
    return menus_hit(window, input, &level, &index) != WINDOW_HIT_NONE;
}

unsigned int pixel_menus_clients(const PixelWindow *window, Rect *rects)
{
    const WindowMenubar *const menubar = &window->menubar;
    unsigned int clients = 0u;
    for (unsigned int at = 0u; at < menubar->titles; at += 1u)
    {
        rects[clients] = menubar->title[at].rect;
        clients += 1u;
    }
    const unsigned int levels = menus_levels();
    for (unsigned int level = 0u; (level < levels) && (level < MENUBAR_MENU_LEVELS); level += 1u)
    {
        rects[clients] = menubar->menu_rect[level];
        clients += 1u;
    }
    return clients;
}

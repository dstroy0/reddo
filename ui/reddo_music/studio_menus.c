// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// studio_menus.c: the inputs of the window given to its menu bar and to the menus of the catalog (studio.h). A row
// that a person chose runs its command by the name
#include "studio.h"

#include "window/hits.h"

static int row_off(const CommandLineItem *item)
{
    return studio_command_off(item->command);
}

static int row_checked(const CommandLineItem *item)
{
    return studio_command_lit(item->command);
}

// the open menus placed under their titles or beside their rows, and a frame owed
static void menus_placed(void)
{
    StudioWindow *const window = studio_window();
    EMBED_CALL(window_menubar_bar.menus_layout, WindowMenubarBarCfg, .menubar = &window->menubar,
               .frame = &window->frame);
    window->owed = 1;
}

static unsigned int menus_hit(const Input *input, unsigned int *level, unsigned int *index)
{
    const StudioWindow *const window = studio_window();
    return EMBED_CALL(window_menubar_x.hit, WindowMenubarXCfg, .menubar_read = &window->menubar,
                      .scale = window->frame.scale, .x = input->x, .y = input->y, .level = level, .index = index);
}

// The texts of a row last until the next read of a row, and the command can read one. Thus the name is a copy
static void row_ran(const CommandLineItem *chosen)
{
    char name[LABEL_MAX_LEN];
    VerbaLinea line = mmgr_line_over(name, EMBED_SIZEOF(name));
    mmgr_line_put(&line, chosen->command);
    (void)mmgr_line_finish(&line);
    (void)studio_command_ran(name, EMBED_NULL, 0u, 1);
    studio_window()->owed = 1;
}

void studio_menus_begun(void)
{
    EMBED_CALL(window_menubar.init, WindowMenubarCfg, .menubar = &studio_window()->menubar);
    menus_answers(&(MenusOpenCfg){.disabled = row_off, .checked = row_checked});
}

void studio_menus_laid(void)
{
    const WindowMenubar *const menubar = &studio_window()->menubar;
    const unsigned int titles = menu_titles();
    const int folded = menubar->folded_from < titles;
    menus_bar(&(MenusCfg){.displayed = folded ? menubar->folded_from : titles, .folded = folded});
}

void studio_menus_shut(void)
{
    if (menus_levels() != 0u)
    {
        menus_close(&(MenusCfg){.level = 0u});
        studio_window()->owed = 1;
    }
}

void studio_menus_ticked(void)
{
    if (menus_rest())
    {
        menus_placed();
    }
}

unsigned int studio_menus_clients(Rect *rects_out)
{
    const WindowMenubar *const menubar = &studio_window()->menubar;
    unsigned int clients = 0u;
    for (unsigned int at = 0u; at < menubar->titles; at += 1u)
    {
        rects_out[clients] = menubar->title[at].rect;
        clients += 1u;
    }
    for (unsigned int level = 0u; (level < menus_levels()) && (level < MENUBAR_MENU_LEVELS); level += 1u)
    {
        rects_out[clients] = menubar->menu_rect[level];
        clients += 1u;
    }
    return clients;
}

int studio_menus_holds(const Input *input)
{
    unsigned int level = 0u;
    unsigned int index = 0u;
    return menus_hit(input, &level, &index) != WINDOW_HIT_NONE;
}

int studio_menus_pressed(const Input *input)
{
    unsigned int level = 0u;
    unsigned int index = 0u;
    const unsigned int hit = menus_hit(input, &level, &index);
    if (hit == WINDOW_HIT_NONE)
    {
        studio_menus_shut();
        return 0;
    }
    if (input->button != BUTTON_LEFT)
    {
        return 1;
    }
    if (hit == WINDOW_HIT_MENU_TITLE)
    {
        menus_title_press(&(MenusCfg){.at = index});
        menus_placed();
        return 1;
    }
    CommandLineItem chosen;
    const int chose =
        (level < menus_levels()) && menus_row_press(&(MenusCfg){.level = level, .at = index, .chosen = &chosen});
    menus_placed();
    if (chose)
    {
        row_ran(&chosen);
    }
    return 1;
}

int studio_menus_wheeled(const Input *input)
{
    StudioWindow *const window = studio_window();
    if (EMBED_CALL(window_menubar_glyphs_frame_x.wheel, WindowMenubarGlyphsFrameXCfg, .menubar = &window->menubar,
                   .frame = &window->frame, .x = input->x, .y = input->y, .rows = input->rows))
    {
        window->owed = 1;
        return 1;
    }
    studio_menus_shut();
    return 0;
}

int studio_menus_keyed(const char *name)
{
    CommandLineItem chosen;
    int chose = 0;
    // Alt with a letter opens a title of the bar only where it is not the key of a command
    if ((menus_levels() == 0u) && menus_keyed(&(MenusCfg){.name = name, .item = &chosen}))
    {
        row_ran(&chosen);
        return 1;
    }
    if (!command_line_menus_key(&(MenusCfg){.name = name, .chosen = &chosen, .chose = &chose}))
    {
        return 0;
    }
    menus_placed();
    if (chose)
    {
        row_ran(&chosen);
    }
    return 1;
}

void studio_menus_moved(const Input *input)
{
    StudioWindow *const window = studio_window();
    window->owed = EMBED_CALL(window_menubar_glyphs_frame_x.move, WindowMenubarGlyphsFrameXCfg,
                              .menubar = &window->menubar, .frame = &window->frame, .x = input->x, .y = input->y) ||
                   window->owed;
    unsigned int level = 0u;
    unsigned int index = 0u;
    const unsigned int hit = menus_hit(input, &level, &index);
    // a move that stays on its title or its row changes nothing, and a frame costs the whole window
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
        menus_placed();
    }
}

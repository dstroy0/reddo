// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_bar.c: the calls of reddo_bar.h, with the steps that only they take
#include "reddo_bar.h"
#include "base/pool/pool.h"
#include "base/system_calls/command_line_base.h"
#include "base/system_calls/query_calls.h"
#include "base/system_calls/system_calls.h"
#include "console.h"
#include "game/game_editor.h"
#include "graphics/raster/raster.h"
#include "program/command_line/commands.h"
#include "program/machine/reach.h"
#include "program/machine/report.h"
#include "reddo.h"
#include "reddo_pace.h"
#include "reddo_settings.h"
#include "reddo_started.h"
#include "reddo_text.h"
#include "sheets/sheets.h"
#include "skeleton/skeleton_editor.h"
#include "skeleton/skeleton_editor_keys.h"
#include "text/messages/messages.h"
#include "text/text.h"
#include "view/gameview.h"
#include "view/gameview_play.h"
#include "view/projectview.h"
#include "view/skeletonview.h"
#include "view/viewpanels.h"
#include "window/bar_mark.h"
#include "window/block.h"
#include "window/chrome.h"
#include "window/controls.h"
#include "window/faces.h"
#include "window/frame.h"
#include "window/glyphs.h"
#include "window/hits.h"
#include "window/icons.h"
#include "window/input_event.h"
#include "window/lights.h"
#include "window/menubar.h"
#include "window/pages.h"
#include "window/palette.h"
#include "window/pointer.h"
#include "window/preferences_view.h"
#include "window/statusbar.h"
#include "window/system.h"
#include "window/tip.h"
#include "window/window_ground.h"
#include "window/work.h"

// a command that puts a panel on show: its command, whether the panel is one of the middle, and the place of the panel
typedef struct
{
    const char *command;
    int middle;
    unsigned int at;
} ChromePanel;

static const ChromePanel s_panels[] = {
    {REDDO_COMMAND_CONSOLE, 0, REDDO_FOOT_CONSOLE},
    {REDDO_COMMAND_PROJECT, 0, REDDO_FOOT_PROJECT},
    {REDDO_COMMAND_SCENE, 1, REDDO_MIDDLE_SCENE},
    {REDDO_COMMAND_GAME, 1, REDDO_MIDDLE_GAME},
};

#define CHROME_PANELS ((unsigned int)(EMBED_SIZEOF(s_panels) / EMBED_SIZEOF(s_panels[0])))

// the buttons of the toolbar, in the order of TOOLBAR_*
static const ToolbarButton s_buttons[TOOLBAR_BUTTONS] = {
    {"reddo-play", "menu.edit.reddo-play", "play"},
    {"reddo-pause", "menu.edit.reddo-pause", "pause"},
    {"reddo-step", "menu.edit.reddo-step", "last"},
};

const ToolbarButton *reddo_toolbar_entry(unsigned int at)
{
    return &s_buttons[at];
}

// the command of each floating pane in the menu Window, in the order of REDDO_SKELETON_PANE_*
static const char *const s_pane_commands[REDDO_SKELETON_PANES] = {
    "reddo-preview",  "reddo-weights",    "reddo-mesh-tools",    "reddo-animations",     "reddo-skins",
    "reddo-playback", "reddo-slot-color", "reddo-ghosting",      "reddo-metrics",        "reddo-outline",
    "reddo-timeline", "reddo-export",     "reddo-pack-settings", "reddo-texture-packer", "reddo-texture-unpacker",
    "reddo-audio",    "reddo-problems",   "import-psd"};

// The tools of the strip at their places. Each opens no menu and has no side pane. The label of a tool is the label of
// its command in the menus, and a press runs that command
static const Tool s_skeleton_tools[REDDO_TOOLS] = {
    {"reddo.setup", "structure", "menu.window.reddo-setup", "reddo-setup", TOOL_TOP, 0, 0},
    {"reddo.animate", "sim", "menu.window.reddo-animate", "reddo-animate", TOOL_TOP, 0, 0},
    {"reddo.dopesheet", "pipeline", "menu.window.reddo-dopesheet", "reddo-dopesheet", TOOL_TOP, 0, 0},
    {"reddo.graph", "profile", "menu.window.reddo-graph", "reddo-graph", TOOL_TOP, 0, 0},
    {"reddo.play", "play", "menu.edit.reddo-play", "reddo-play", TOOL_TOP, 0, 0},
    {"reddo.preview", "view", "menu.window.reddo-preview", "reddo-preview", TOOL_TOP, 0, 0},
    {"reddo.weights", "transform", "menu.window.reddo-weights", "reddo-weights", TOOL_TOP, 0, 0},
    {"reddo.preferences", "gear", "menu.edit.reddo-preferences", REDDO_COMMAND_PREFERENCES, TOOL_FOOTER, 0, 0},
};

static const Tool s_game_tools[REDDO_GAME_TOOLS] = {
    {"reddo.batching", "stage", "menu.window.reddo-batching", "reddo-batching", TOOL_TOP, 0, 0},
    {"reddo.profiler", "profile", "menu.window.reddo-profiler", "reddo-profiler", TOOL_TOP, 0, 0},
    {"reddo.preferences", "gear", "menu.edit.reddo-preferences", REDDO_COMMAND_PREFERENCES, TOOL_FOOTER, 0, 0},
};

static const ReddoToolSet s_skeleton_set = {s_skeleton_tools, REDDO_TOOLS};

static const ReddoToolSet s_game_set = {s_game_tools, REDDO_GAME_TOOLS};

static unsigned int tools_place(const ReddoToolSet *set, const char *text);
// 1 where `text` is the command of a tool of the other kind of file alone, and else 0
static int reddo_tool_foreign(const ReddoReadCfg *args);

// the panel of the command `name` put on show. 1, or 0 where `name` is no such command
int reddo_chrome_panel_run(const char *name)
{
    unsigned int at = 0u;
    while ((at < CHROME_PANELS) &&
           !EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = name, .other = s_panels[at].command, .cap = LABEL_MAX_LEN))
    {
        at += 1u;
    }
    if (at == CHROME_PANELS)
    {
        return 0;
    }
    if (s_panels[at].middle)
    {
        EMBED_CALL(reddo_view_panels.middled, ReddoViewPanelsCfg, .at = s_panels[at].at);
        EMBED_CALL(gameview_play.focused, GameviewPlayCfg, .on = s_panels[at].at == REDDO_MIDDLE_GAME);
    }
    else
    {
        EMBED_CALL(reddo_view_panels.footed, ReddoViewPanelsCfg, .at = s_panels[at].at);
    }
    return 1;
}

// the pane whose command is `text`, REDDO_SKELETON_PANES where no pane has it
unsigned int reddo_panes_place(const char *text)
{
    unsigned int at = 0u;
    while ((at < REDDO_SKELETON_PANES) &&
           !EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = s_pane_commands[at], .other = text, .cap = LABEL_MAX_LEN))
    {
        at += 1u;
    }
    return at;
}

// What the place x, y is on, one of CLI_HIT_*. The level of the menu goes into `level`, and the place of the title or
// of the row into `index`
unsigned int reddo_menus_hit(const Reddo *reddo, const Input *input, unsigned int *level, unsigned int *index)
{
    return EMBED_CALL(window_menubar_x.hit, WindowMenubarXCfg, .menubar_read = &reddo->menubar,
                      .scale = reddo->frame.scale, .x = input->x, .y = input->y, .level = level, .index = index);
}

void reddo_menus_laid(const ReddoReadCfg *args)
{
    const WindowMenubar *const menubar = &args->reddo->menubar;
    const unsigned int titles = menu_titles();
    const int folded = menubar->folded_from < titles;
    menus_bar(&(MenusCfg){.displayed = folded ? menubar->folded_from : titles, .folded = folded});
}

unsigned int reddo_menus_clients(const ReddoReadCfg *args)
{
    const WindowMenubar *const menubar = &args->reddo->menubar;
    unsigned int clients = 0u;
    for (unsigned int at = 0u; at < menubar->titles; at += 1u)
    {
        args->rects_out[clients] = menubar->title[at].rect;
        clients += 1u;
    }
    const unsigned int levels = menus_levels();
    for (unsigned int level = 0u; (level < levels) && (level < MENUBAR_MENU_LEVELS); level += 1u)
    {
        args->rects_out[clients] = menubar->menu_rect[level];
        clients += 1u;
    }
    return clients;
}

int reddo_menus_holds(const ReddoReadCfg *args)
{
    unsigned int level = 0u;
    unsigned int index = 0u;
    return reddo_menus_hit(args->reddo, args->input, &level, &index) != WINDOW_HIT_NONE;
}

// the place of the button whose command is `command`, TOOLBAR_BUTTONS where none has it
unsigned int reddo_toolbar_place(const char *command)
{
    unsigned int at = 0u;
    while ((at < TOOLBAR_BUTTONS) && !EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = s_buttons[at].command,
                                                 .other = command, .cap = LABEL_MAX_LEN))
    {
        at += 1u;
    }
    return at;
}

// the rectangle of the button `at`. The three stand side by side at the middle of the window
Rect reddo_toolbar_button(const WindowFrame *frame, unsigned int at)
{
    const int side =
        EMBED_CALL(window_frame_pixels.scale, FramePixelsCfg, .pixels = REDDO_TOOLBAR_BUTTON, .scale = frame->scale);
    const int gap =
        EMBED_CALL(window_frame_pixels.scale, FramePixelsCfg, .pixels = REDDO_TOOLBAR_GAP, .scale = frame->scale);
    const int buttons = (int)TOOLBAR_BUTTONS;
    const int start = ((int)frame->width - (buttons * side) - ((buttons - 1) * gap)) / 2;
    // a place among the buttons is far inside what an int represents
    return (Rect){start + ((int)at * (side + gap)), frame->tool_row.y + ((frame->tool_row.height - side) / 2), side,
                  side};
}

// 1 where the button `at` is on: the play, or the pause
int reddo_toolbar_lit(const Reddo *reddo, unsigned int at)
{
    if (reddo->game)
    {
        return ((at == TOOLBAR_PLAY) && EMBED_CALL(reddo_game_play.playing, ReddoGameEditorCfg, .key = EMBED_NULL)) ||
               ((at == TOOLBAR_PAUSE) && EMBED_CALL(reddo_game_play.pausing, ReddoGameEditorCfg, .key = EMBED_NULL));
    }
    const int paused = reddo->paused_way != 0;
    return ((at == TOOLBAR_PLAY) && (paused || (reddo->shown.playing != 0))) || ((at == TOOLBAR_PAUSE) && paused);
}

int reddo_toolbar_off(const ReddoReadCfg *args)
{
    const Reddo *const reddo = args->reddo;
    const unsigned int at = reddo_toolbar_place(args->text);
    if (at == TOOLBAR_BUTTONS)
    {
        const int gamed = EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = args->text, .other = REDDO_COMMAND_GAME,
                                     .cap = LABEL_MAX_LEN);
        const int repeats = EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = args->text,
                                       .other = REDDO_COMMAND_EXPORT_AGAIN, .cap = LABEL_MAX_LEN);
        return (gamed && !reddo->game) || reddo_tool_foreign(args) ||
               (reddo->game && (repeats || (reddo_panes_place(args->text) < REDDO_SKELETON_PANES)));
    }
    if (reddo->game)
    {
        // the pause of a game goes on before its play too, and the play then begins with the pause
        return (at == TOOLBAR_STEP) && !reddo_toolbar_lit(reddo, TOOLBAR_PLAY);
    }
    const int animate = reddo->shown.mode == REDDO_SKELETON_EDITOR_ANIMATE;
    return ((at == TOOLBAR_PAUSE) && !reddo_toolbar_lit(reddo, TOOLBAR_PLAY)) || ((at == TOOLBAR_STEP) && !animate);
}

// the button at the place of `input`, TOOLBAR_BUTTONS where none is
unsigned int reddo_toolbar_hit(const Reddo *reddo, const Input *input)
{
    unsigned int at = 0u;
    while ((at < TOOLBAR_BUTTONS) &&
           !EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg, .rect = reddo_toolbar_button(&reddo->frame, at),
                       .x = input->x, .y = input->y))
    {
        at += 1u;
    }
    return at;
}

int reddo_toolbar_holds(const ReddoReadCfg *args)
{
    return reddo_toolbar_hit(args->reddo, args->input) < TOOLBAR_BUTTONS;
}

const char *reddo_toolbar_tip(const ReddoReadCfg *args)
{
    const unsigned int at = reddo_toolbar_hit(args->reddo, args->input);
    if (at == TOOLBAR_BUTTONS)
    {
        return EMBED_NULL;
    }
    *args->rects_out = reddo_toolbar_button(&args->reddo->frame, at);
    *args->command_out = s_buttons[at].command;
    return command_line_message(s_buttons[at].label);
}

const ReddoToolSet *reddo_tool_set(const ReddoReadCfg *args)
{
    return args->reddo->game ? &s_game_set : &s_skeleton_set;
}

// the place in `set` of the tool whose command is `text`, the count of `set` where no tool has it
static unsigned int tools_place(const ReddoToolSet *set, const char *text)
{
    unsigned int at = 0u;
    while ((at < set->count) &&
           !EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = set->tools[at].command, .other = text, .cap = LABEL_MAX_LEN))
    {
        at += 1u;
    }
    return at;
}

unsigned int reddo_tool_of(const ReddoReadCfg *args)
{
    return tools_place(reddo_tool_set(args), args->text);
}

static int reddo_tool_foreign(const ReddoReadCfg *args)
{
    const ReddoToolSet *const own = reddo_tool_set(args);
    const ReddoToolSet *const other = (own == &s_game_set) ? &s_skeleton_set : &s_game_set;
    return (tools_place(own, args->text) == own->count) && (tools_place(other, args->text) != other->count);
}

// the tool `at` of the strip of a skeleton used. The editor works on the view that it shows
void reddo_tools_skeleton_used(unsigned int at)
{
    if ((at == REDDO_TOOL_SETUP) || (at == REDDO_TOOL_ANIMATE))
    {
        EMBED_CALL(reddo_skeleton_editor.moded, ReddoSkeletonEditorCfg,
                   .mode = (at == REDDO_TOOL_SETUP) ? REDDO_SKELETON_EDITOR_SETUP : REDDO_SKELETON_EDITOR_ANIMATE);
    }
    else if ((at == REDDO_TOOL_DOPESHEET) || (at == REDDO_TOOL_GRAPH))
    {
        // the Animation panel shows in animate mode alone
        EMBED_CALL(reddo_skeleton_editor.moded, ReddoSkeletonEditorCfg, .mode = REDDO_SKELETON_EDITOR_ANIMATE);
        EMBED_CALL(reddo_view_panels.footed, ReddoViewPanelsCfg, .at = REDDO_FOOT_ANIMATION);
        EMBED_CALL(reddo_skeleton_graph.tabbed, ReddoSkeletonEditorCfg,
                   .at = (at == REDDO_TOOL_DOPESHEET) ? REDDO_SKELETON_EDITOR_DOPESHEET : REDDO_SKELETON_EDITOR_GRAPH);
    }
}

// the place of a window whose side is `size`, in the middle of the side `over` that starts at `from`
int reddo_middle_of(int from, unsigned int over, unsigned int size)
{
    // a window's sides are far inside what an int represents
    return from + (((int)over - (int)size) / 2);
}

ReddoTipPlace reddo_tip_place(const Reddo *reddo, int x, int y)
{
    static const char *const s_control_labels[WINDOW_CONTROLS] = {"window.minimize", "window.maximize", "window.close"};
    const ReddoToolSet *const set = EMBED_CALL(reddo_tool_set, ReddoReadCfg, .reddo = reddo);
    ReddoTipPlace place = {EMBED_NULL, EMBED_NULL, {x, y, 1, 1}, 0};
    unsigned int at = 0u;
    const unsigned int control = EMBED_CALL(window_controls.hit, ControlsCfg, .frame = &reddo->frame, .x = x, .y = y);
    if (EMBED_CALL(side_menu_frame.hit, SideMenuFrameCfg, .side_menu_read = &reddo->chrome.side_menu,
                   .frame = &reddo->frame, .x = x, .y = y, .at_pointer = &at) &&
        (at < set->count))
    {
        CommandLineItem item;
        place.label = command_line_message(set->tools[at].label);
        place.keys = menus_named(&(MenusCfg){.name = set->tools[at].command, .item = &item}) ? item.keys : "";
        place.anchor = EMBED_CALL(window_side_menu.button, SideMenuCfg, .side_menu_read = &reddo->chrome.side_menu,
                                  .frame = &reddo->frame, .at = at);
        place.beside = 1;
    }
    else if (control < WINDOW_CONTROLS)
    {
        place.label = command_line_message(s_control_labels[control]);
        place.anchor = EMBED_CALL(window_controls.rect, ControlsCfg, .frame = &reddo->frame, .which = control);
    }
    else if (EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg,
                        .rect = EMBED_CALL(window_bar_mark.rect, BarMarkCfg, .frame = &reddo->frame), .x = x, .y = y))
    {
        place.label = "reddo";
        place.anchor = EMBED_CALL(window_bar_mark.rect, BarMarkCfg, .frame = &reddo->frame);
    }
    else
    {
        const char *command = EMBED_NULL;
        Rect button = {0, 0, 0, 0};
        const Input pointed = {.type = INPUT_MOVED, .x = x, .y = y};
        CommandLineItem item;
        place.label = EMBED_CALL(reddo_toolbar_tip, ReddoReadCfg, .reddo = reddo, .input = &pointed,
                                 .rects_out = &place.anchor, .command_out = &command);
        place.keys = ((command != EMBED_NULL) && menus_named(&(MenusCfg){.name = command, .item = &item})) ? item.keys
                                                                                                           : EMBED_NULL;
        // a button of the skeleton view shows the name of its command, and its keys where it has any
        const int viewed = (place.label == EMBED_NULL) && (reddo->work.open == reddo_skeletonview_work_table());
        command = viewed ? reddo_skeletonview_command(&(WorkCfg){.work_read = &reddo->work,
                                                                 .frame = &reddo->frame,
                                                                 .rect = reddo->frame.editor,
                                                                 .table = reddo->work.open,
                                                                 .x = x,
                                                                 .y = y},
                                                      &button)
                         : EMBED_NULL;
        if ((command != EMBED_NULL) && menus_named(&(MenusCfg){.name = command, .item = &item}))
        {
            place.label = item.label;
            place.keys = item.keys;
            place.anchor = button;
        }
    }
    return place;
}

ReddoToolsLit reddo_tools_lit_of(const Reddo *reddo)
{
    const ReddoSkeletonEditorShown *const shown = &reddo->shown;
    const int preferring = reddo->preferences_view.preferences.displayed;
    if (reddo->game)
    {
        const int batching = EMBED_CALL(reddo_game_editor.batching, ReddoGameEditorCfg, .key = EMBED_NULL);
        const int profiling = EMBED_CALL(reddo_game_editor.profiling, ReddoGameEditorCfg, .key = EMBED_NULL);
        return (ReddoToolsLit){SIDE_MENU_NONE, SIDE_MENU_NONE, SIDE_MENU_NONE,
                               (batching ? (1u << REDDO_GAME_TOOL_BATCHING) : 0u) |
                                   (profiling ? (1u << REDDO_GAME_TOOL_PROFILER) : 0u) |
                                   (preferring ? (1u << REDDO_GAME_TOOL_PREFERENCES) : 0u)};
    }
    const ReddoSkeletonPane *const panes = shown->panes.pane;
    return (ReddoToolsLit){(shown->mode == REDDO_SKELETON_EDITOR_SETUP) ? (int)REDDO_TOOL_SETUP
                                                                        : (int)REDDO_TOOL_ANIMATE,
                           (shown->mode != REDDO_SKELETON_EDITOR_ANIMATE) ? SIDE_MENU_NONE
                           : (shown->tab == REDDO_SKELETON_EDITOR_GRAPH)  ? (int)REDDO_TOOL_GRAPH
                                                                          : (int)REDDO_TOOL_DOPESHEET,
                           (shown->playing != 0) ? (int)REDDO_TOOL_PLAY : SIDE_MENU_NONE,
                           ((panes[REDDO_SKELETON_PANE_PREVIEW].open != 0) ? (1u << REDDO_TOOL_PREVIEW) : 0u) |
                               ((panes[REDDO_SKELETON_PANE_WEIGHTS].open != 0) ? (1u << REDDO_TOOL_WEIGHTS) : 0u) |
                               (preferring ? (1u << REDDO_TOOL_PREFERENCES) : 0u)};
}

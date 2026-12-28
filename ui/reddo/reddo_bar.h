// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_bar.h: the calls of reddo.c that keep no state. Each call reads its values from its arguments
// alone. The state machine is in reddo.c.
#ifndef UI_REDDO_REDDO_BAR_H
#define UI_REDDO_REDDO_BAR_H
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
#include "text/messages/messages.h"
#include "text/text.h"
#include "view/gameview.h"
#include "view/gameview_play.h"
#include "view/projectview.h"
#include "view/skeletonview.h"
#include "view/viewpanels.h"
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

// a button of the toolbar, the gap after it and its icon, in the pixels of the page
#define REDDO_TOOLBAR_BUTTON 26
#define REDDO_TOOLBAR_GAP 4
#define REDDO_TOOLBAR_ICON 16

// the buttons, from the left
#define TOOLBAR_PLAY 0u

#define TOOLBAR_PAUSE 1u

#define TOOLBAR_STEP 2u

#define TOOLBAR_BUTTONS 3u

// a button: its command, the message of its label, and its icon
typedef struct
{
    const char *command;
    const char *label;
    const char *icon;
} ToolbarButton;

// the button of the toolbar at `at`, TOOLBAR_PLAY to TOOLBAR_STEP
const ToolbarButton *reddo_toolbar_entry(unsigned int at);

// the panel of the command `name` put on show. 1, or 0 where `name` is no such command
int reddo_chrome_panel_run(const char *name);

// the pane whose command is `text`, REDDO_SKELETON_PANES where no pane has it
unsigned int reddo_panes_place(const char *text);

// What the place x, y is on, one of CLI_HIT_*. The level of the menu goes into `level`, and the place of the title or
// of the row into `index`
unsigned int reddo_menus_hit(const Reddo *reddo, const Input *input, unsigned int *level, unsigned int *index);

// the count of the titles that the bar shows given to the menus, after the titles took their places
void reddo_menus_laid(const ReddoReadCfg *args);

// The rectangles of the titles and of the open menus into `rects_out`, sized for REDDO_HIT_CLIENTS. The caption gives
// way to them. The answer is their count
unsigned int reddo_menus_clients(const ReddoReadCfg *args);

// 1 where the place of `input` is on a title or on an open menu, and else 0
int reddo_menus_holds(const ReddoReadCfg *args);

// the place of the button whose command is `command`, TOOLBAR_BUTTONS where none has it
unsigned int reddo_toolbar_place(const char *command);

// the rectangle of the button `at`. The three stand side by side at the middle of the window
Rect reddo_toolbar_button(const WindowFrame *frame, unsigned int at);

// 1 where the button `at` is on: the play, or the pause
int reddo_toolbar_lit(const Reddo *reddo, unsigned int at);

// 1 where the command `text` is of no use now, and else 0. Step needs a game that plays, or the animate mode of a
// skeleton. Pause needs the play of a skeleton. No command of the other type of file is of use
int reddo_toolbar_off(const ReddoReadCfg *args);

// the button at the place of `input`, TOOLBAR_BUTTONS where none is
unsigned int reddo_toolbar_hit(const Reddo *reddo, const Input *input);

// 1 where the place of `input` is on a button of the toolbar, and else 0
int reddo_toolbar_holds(const ReddoReadCfg *args);

// The label of the button at the place of `input`, with its rectangle in `rects_out` and its command in `command_out`.
// EMBED_NULL where no button is there
const char *reddo_toolbar_tip(const ReddoReadCfg *args);

// The tools of the strip: those of the game editor where the file of `reddo` is a .game, and else those of the skeleton
// editor
const ReddoToolSet *reddo_tool_set(const ReddoReadCfg *args);

// the place among the tools of `reddo` of the tool whose command is `text`, their count where no tool has it
unsigned int reddo_tool_of(const ReddoReadCfg *args);

// the tool `at` of the strip of a skeleton used. The editor works on the view that it shows
void reddo_tools_skeleton_used(unsigned int at);

// The tip of a place in the window. This is its label, its keys and the rectangle that it stands by. `beside` is 1
// where the tip stands beside a tool of the strip. The label is EMBED_NULL where the place has no tip
typedef struct
{
    const char *label;
    const char *keys;
    Rect anchor;
    int beside;
} ReddoTipPlace;

// the tip of the place x, y of the window of `reddo`
ReddoTipPlace reddo_tip_place(const Reddo *reddo, int x, int y);

// The tools of the strip that show as on. These are the tool of the mode, the tool of the view at the foot and the
// tool at the right. Each is SIDE_MENU_NONE where none is on. Then one bit for each floating window that is open
typedef struct
{
    int displayed;
    int foot;
    int right;
    unsigned int window_lit;
} ReddoToolsLit;

// the tools of the strip of `reddo` that show as on, from what the editor shows
ReddoToolsLit reddo_tools_lit_of(const Reddo *reddo);

// the place of a window whose side is `size`, in the middle of the side `over` that starts at `from`
int reddo_middle_of(int from, unsigned int over, unsigned int size);

#endif

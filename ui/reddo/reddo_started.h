// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_started.h: the calls of reddo.c that keep no state. Each call reads its values from its arguments
// alone. The state machine is in reddo.c.
#ifndef UI_REDDO_REDDO_STARTED_H
#define UI_REDDO_REDDO_STARTED_H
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

// The message `id` said with the end of a line
void reddo_message_said(const char *id);
// The usage of reddo said. The words of its command line come from the catalog of the commands. Each has what it takes,
// and what it does on the line after
void reddo_usage_said(void);

// 1 where a menu of the bar or a popup menu has a row whose command is `text`, and else 0. A setting of Preferences is
// no command
int reddo_command_named(const ReddoReadCfg *args);

// 1 where the path `path` ends in `end`, after a name of its own
int reddo_path_ends(const char *path, const char *end);

// Reddo started on the file `relative` of the tree `root`, beside this reddo, and let go. 1, or 0 where it does not
// start
int reddo_import_started(const char *root, const char *relative);

// Tab started on the tree `root` with the command `command` of its File menu on the path `path`, and let go. It is the
// program beside this reddo, or else the first one on the PATH. 1, or 0 where it does not start
int reddo_tab_started(const char *root, const char *command, const char *path);

#endif

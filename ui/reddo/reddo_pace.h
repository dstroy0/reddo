// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_pace.h: the calls of reddo.c that keep no state. Each call reads its values from its arguments
// alone. The state machine is in reddo.c.
#ifndef UI_REDDO_REDDO_PACE_H
#define UI_REDDO_REDDO_PACE_H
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

// The word of the pacer for a wake at each refresh: the chrome moves or an animation plays. A word past it is a wait
// of its value less REDDO_PACER_DELAYED milliseconds. The longest wait is REDDO_PACER_LONGEST_MS, and the window then
// reads its deadlines again
#define REDDO_PACER_REFRESH 1u

#define REDDO_PACER_DELAYED 2u

// 1 where a rest of the pointer shows a tip: Tooltips of the settings of Spine is on
int reddo_tips_rest(void);

// 1 where a frame is due at `now_ns`, with `most` frames a second at most. With 0 for `most` each frame is due
int reddo_rate_due(const ReddoRate *rate, unsigned int most, unsigned long long now_ns);

// The frame of `now_ns` counted. While `playing` is 1, each half second gives the frames a second, and else there are
// none
void reddo_rate_drawn(ReddoRate *rate, int playing, unsigned long long now_ns);

// the word of the pacer for the next wake: each refresh, a wait to the next deadline, or still
embed_atomic_word_value reddo_chrome_paced(const ReddoReadCfg *args);

#endif

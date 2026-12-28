// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_pace.c: the calls of reddo_pace.h, with the steps that only they take
#include "reddo_pace.h"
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
#include "skeleton/skeleton_editor_keys.h"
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
#include "window/window_hands.h"
#include "window/work.h"

#define REDDO_PACER_LONGEST_MS 1000ULL

// the time of the next frame of Preferences, 0 where none is due
static unsigned long long reddo_preferences_deadline_ms(const ReddoReadCfg *args);

// 1 where a rest of the pointer shows a tip: Tooltips of the settings of Spine is on
int reddo_tips_rest(void)
{
    return EMBED_CALL(reddo_skeleton_sheet.setting, ReddoSkeletonEditorCfg, .at = REDDO_SKELETON_SETTING_TOOLTIPS);
}

static unsigned long long reddo_preferences_deadline_ms(const ReddoReadCfg *args)
{
    const WindowPreferencesView *const view = &args->reddo->preferences_view;
    if (!view->preferences.displayed)
    {
        return 0ULL;
    }
    const unsigned long long now_ms = clock_milliseconds();
    return (view->preferences.buttons_moving || view->pending)
               ? (now_ms + 1ULL)
               : EMBED_CALL(window_preferences_view.deadline_ms, WindowPreferencesViewCfg);
}

#define REDDO_RATE_SECOND_NS 1000000000ULL
// the time that a count of the frames of a play takes
#define REDDO_RATE_COUNT_NS (REDDO_RATE_SECOND_NS / 2ULL)
// A refresh comes a little early or late. A frame is thus due an eighth of its period before its time, and 2
// milliseconds at most
#define REDDO_RATE_EARLY 8ULL
#define REDDO_RATE_EARLY_NS 2000000ULL

int reddo_rate_due(const ReddoRate *rate, unsigned int most, unsigned long long now_ns)
{
    if ((most == 0u) || (rate->drawn_ns == 0ULL))
    {
        return 1;
    }
    const unsigned long long period_ns = REDDO_RATE_SECOND_NS / most;
    const unsigned long long share_ns = period_ns / REDDO_RATE_EARLY;
    const unsigned long long early_ns = (share_ns < REDDO_RATE_EARLY_NS) ? share_ns : REDDO_RATE_EARLY_NS;
    return (now_ns - rate->drawn_ns) >= (period_ns - early_ns);
}

void reddo_rate_drawn(ReddoRate *rate, int playing, unsigned long long now_ns)
{
    rate->drawn_ns = now_ns;
    if (!playing || (rate->from_ns == 0ULL))
    {
        rate->from_ns = playing ? now_ns : 0ULL;
        rate->frames = 0ULL;
        rate->shown = 0u;
        return;
    }
    rate->frames += 1ULL;
    const unsigned long long spent_ns = now_ns - rate->from_ns;
    if (spent_ns >= REDDO_RATE_COUNT_NS)
    {
        // a display draws some hundreds of frames a second at most, far inside 32 bits
        rate->shown = (unsigned int)(((rate->frames * REDDO_RATE_SECOND_NS) + (spent_ns / 2ULL)) / spent_ns);
        rate->from_ns = now_ns;
        rate->frames = 0ULL;
    }
}

embed_atomic_word_value reddo_chrome_paced(const ReddoReadCfg *args)
{
    const Reddo *const reddo = args->reddo;
    const unsigned long long playing =
        EMBED_CALL(reddo_skeleton_editor.deadline_ms, ReddoSkeletonEditorCfg, .key = EMBED_NULL);
    const int moving = reddo->game && EMBED_CALL(reddo_game_editor.moving, ReddoGameEditorCfg, .key = EMBED_NULL);
    if (reddo->chrome.autohide_moving || reddo->chrome.buttons_moving || (playing != 0ULL) || moving ||
        reddo->rate_waits || reddo_skeletonview_drag_waits() || reddo_skeletonview_slides_move())
    {
        return REDDO_PACER_REFRESH;
    }
    const unsigned long long now_ms = clock_milliseconds();
    unsigned long long deadlines[WINDOW_CHROME_WAKES];
    EMBED_CALL(window_chrome.deadlines, WindowChromeCfg, .chrome_read = &reddo->chrome, .buttons_more_read = EMBED_NULL,
               .deadlines_out = deadlines, .time_ms = now_ms);
    // the end of the rest of a tip is a deadline beside those of the chrome
    unsigned long long next_ms = reddo_tips_rest() ? EMBED_CALL(window_tip_read.deadline_ms, TipCfg) : 0ULL;
    // the next backup of the text
    const unsigned long long backup_ms = reddo->backup.due_ms;
    next_ms = ((backup_ms != 0ULL) && ((next_ms == 0ULL) || (backup_ms < next_ms))) ? backup_ms : next_ms;
    // the next frame of Preferences, while its window is open
    const unsigned long long preferences_ms = reddo_preferences_deadline_ms(args);
    next_ms =
        ((preferences_ms != 0ULL) && ((next_ms == 0ULL) || (preferences_ms < next_ms))) ? preferences_ms : next_ms;
    // the end of the rest on a row of a menu
    const unsigned long long rest_ms = menus_rest_due();
    next_ms = ((rest_ms != 0ULL) && ((next_ms == 0ULL) || (rest_ms < next_ms))) ? rest_ms : next_ms;
    // the next step of a glide of the pointer that the door drives
    const unsigned long long glide_ms = window_hands.due_ms();
    next_ms = ((glide_ms != 0ULL) && ((next_ms == 0ULL) || (glide_ms < next_ms))) ? glide_ms : next_ms;
    for (unsigned int at = 0u; at < WINDOW_CHROME_WAKES; at += 1u)
    {
        if ((deadlines[at] != 0ULL) && ((next_ms == 0ULL) || (deadlines[at] < next_ms)))
        {
            next_ms = deadlines[at];
        }
    }
    if (next_ms == 0ULL)
    {
        return REDDO_PACER_STILL;
    }
    // a deadline that passed waits the least, 1 millisecond
    const unsigned long long wait_ms = (next_ms > now_ms) ? (next_ms - now_ms) : 1ULL;
    return (embed_atomic_word_value)(((wait_ms < REDDO_PACER_LONGEST_MS) ? wait_ms : REDDO_PACER_LONGEST_MS) +
                                     REDDO_PACER_DELAYED);
}

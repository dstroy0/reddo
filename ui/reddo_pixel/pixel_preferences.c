// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_preferences.c: Preferences of the pixel studio, the window that reddo has too (preferences_view.h). Its rows
// come from the menu of settings in the catalog of the studio. Its settings are in the folder that the studio shares
// with reddo. Keyboard Shortcuts is a section of it.
//
// An event of that window changes the record and wakes the window of the studio. The frame of the studio opens it,
// draws it and closes it. Thus no event of the window of Preferences closes that window. The system moves the focus
// while it opens or closes a window, and so it can call the studio inside that call. The frame of such a call leaves
// Preferences alone (preferences_turning)
#include "pixel_window.h"

#include "base/system_calls/system_calls.h"
#include "text/messages/messages.h"

// the border of a window that has the focus, on a system where the program draws it, as that of the studio
#define BORDER_ACTIVE FORMATS_RGB(0x6bu, 0x69u, 0xd6u)

// the window of a call of Preferences
static PixelWindow *window_of(const WindowPreferencesViewCfg *args)
{
    // Explicit cast reads the context as the state that pixel_preferences_begun gave
    return (PixelWindow *)args->view->context;
}

static void preferences_laid(const WindowPreferencesViewCfg *args)
{
    PixelWindow *const window = window_of(args);
    WindowPreferencesView *const view = args->view;
    EMBED_CALL(palette_own_bar_percent.opacity_layout, PaletteOwnBarPercentCfg, .own = &window->palette_own,
               .bar_percent = view->values.bar_percent, .editor_percent = view->values.editor_percent);
    EMBED_CALL(window_chrome.motion, WindowChromeCfg, .chrome = &window->chrome, .frame = &window->frame,
               .palette = window->palette, .menubar = &window->menubar, .time_ms = clock_milliseconds());
    EMBED_CALL(window_preferences_view.paused, WindowPreferencesViewCfg,
               .on = !view->preferences.displayed || window->chrome.lattice_frozen);
    view->pending = 1;
    if ((window->frame.width != 0u) && args->on)
    {
        (void)pixel_chrome_sized(window, window->frame.width, window->frame.height, window->system_scale);
        EMBED_CALL(window_preferences_view.layout, WindowPreferencesViewCfg, .view = view);
    }
    window->owed = 1;
}

// the setting `key` taken. One of reddo alone changes nothing here
static void preferences_applied(const WindowPreferencesViewCfg *args)
{
    if (EMBED_CALL(window_preferences_view.setting_apply, WindowPreferencesViewCfg, .view = args->view,
                   .key = args->key, .value = args->value))
    {
        EMBED_CALL(preferences_laid, WindowPreferencesViewCfg, .view = args->view, .on = 0);
    }
}

static int preferences_ran(const WindowPreferencesViewCfg *args)
{
    return pixel_window_command(args->name, args->words, args->count, 1) == 1;
}

static const WindowPreferencesProgram s_program = {
    .applied = preferences_applied,
    .run = preferences_ran,
    .layout = preferences_laid,
    .command = "preferences",
};

int pixel_preferences_begun(PixelWindow *window)
{
    WindowPreferencesView *const view = &window->preferences;
    view->palette_own = &window->palette_own;
    view->chrome = &window->chrome;
    view->program = &s_program;
    view->context = window;
    if (!EMBED_CALL(window_preferences_view.begin, WindowPreferencesViewCfg, .view = view))
    {
        return 0;
    }
    char folder[PATH_MAX_LEN];
    const int homed = EMBED_CALL(folder_internal.home_folder, FolderCtx, .folder_out = folder);
    StateEntries entries = {0};
    if (homed)
    {
        entries = state_entries_alloc(&(StateEntriesCfg){.folder = folder, .owner = PIXEL_OWNER});
    }
    EMBED_CALL(window_preferences_view.settings_read, WindowPreferencesViewCfg, .view = view,
               .entries = homed ? &entries : EMBED_NULL);
    if (homed)
    {
        state_entries_release(&(StateEntriesCfg){.entries = &entries});
    }
    EMBED_CALL(preferences_laid, WindowPreferencesViewCfg, .view = view, .on = 1);
    return 1;
}

// ---- the window of Preferences ----

// the studio woken, whose frame draws Preferences or closes it
static void studio_told(const PixelWindow *window)
{
    EMBED_CALL(system_table.wake, SystemCfg, .system = window->system);
}

static void preferences_sized(const EachWidthHeightScaleCfg *args)
{
    // Explicit cast reads the context as the state that the open gave
    PixelWindow *const window = (PixelWindow *)args->context;
    EMBED_CALL(window_preferences_view.resize, WindowPreferencesViewCfg, .view = &window->preferences,
               .width = args->width, .height = args->height, .system_scale = args->scale);
    reddo_kept_lost(&window->preferences_kept);
    studio_told(window);
}

static void preferences_input(const EachInputCfg *args)
{
    // Explicit cast reads the context as the state that the open gave
    PixelWindow *const window = (PixelWindow *)args->context;
    EMBED_CALL(window_preferences_view.input, WindowPreferencesViewCfg, .view = &window->preferences,
               .input = args->input);
    pixel_pointer_sent(window);
    studio_told(window);
}

static void preferences_closing(void *context)
{
    // Explicit cast reads the context as the state that the open gave
    PixelWindow *const window = (PixelWindow *)context;
    if (window->preferences.preferences.displayed)
    {
        EMBED_CALL(window_preferences_view.toggle, WindowPreferencesViewCfg, .view = &window->preferences);
    }
    studio_told(window);
}

static unsigned int preferences_hit(const EachInputCfg *args)
{
    // Explicit cast reads the context as the state that the open gave
    PixelWindow *const window = (PixelWindow *)args->context;
    return EMBED_CALL(window_preferences_view.hit, WindowPreferencesViewCfg, .view = &window->preferences,
                      .input = args->input);
}

static void preferences_displayed(const CallbackCfgEachDisplayedCfg *args)
{
    // Explicit cast reads the context as the state that the open gave
    PixelWindow *const window = (PixelWindow *)args->context;
    window->preferences.pending = 1;
    studio_told(window);
}

// a wake and a change of the wish for less motion go to the window of the studio
static void preferences_nothing(void *context)
{
    (void)context;
}

// the start of a side of `size` in the middle of the side `over` from `from`
static int middle_of(int from, unsigned int over, unsigned int size)
{
    // the sides of a window are far inside an int
    return from + (((int)over - (int)size) / 2);
}

// The window opened in the middle of the studio. It has the size that its rows want, no taller than the studio. Where
// the system refuses it, the studio says the reason and Preferences closes
static void preferences_opened(PixelWindow *window)
{
    static const SystemEvents s_events = {.sized = preferences_sized,
                                          .input = preferences_input,
                                          .woken = preferences_nothing,
                                          .closing = preferences_closing,
                                          .hit = preferences_hit,
                                          .displayed = preferences_displayed,
                                          .motion = preferences_nothing};
    WindowPreferencesView *const view = &window->preferences;
    WindowPosition over;
    EMBED_CALL(window_system_position.place, SystemPositionCfg, .system_read = window->system, .position_out = &over);
    unsigned int width = 0u;
    unsigned int wanted = 0u;
    EMBED_CALL(window_preferences_view.want, WindowPreferencesViewCfg, .view = view,
               .system_scale = window->system_scale, .width_out = &width, .height_out = &wanted);
    const unsigned int height = (wanted < over.height) ? wanted : over.height;
    const WindowPosition place = {middle_of(over.x, over.width, width), middle_of(over.y, over.height, height), width,
                                  height, 0};
    VerbaLinea why = mmgr_line_over(window->said, EMBED_SIZEOF(window->said));
    window->preferences_turning = 1;
    window->preferences_system = EMBED_CALL(
        system_position_title.owner_open, SystemPositionTitleCfg, .owner = window->system, .place = &place,
        .title = command_line_message("menu.preferences"), .events = &s_events, .context = window, .err_msg = &why);
    window->preferences_turning = 0;
    (void)mmgr_line_finish(&why);
    if (window->preferences_system == EMBED_NULL)
    {
        window->said_failed = 1;
        window->owed = 1;
        EMBED_CALL(window_preferences_view.toggle, WindowPreferencesViewCfg, .view = view);
        return;
    }
    EMBED_CALL(window_preferences_view.resize, WindowPreferencesViewCfg, .view = view, .width = width, .height = height,
               .system_scale = EMBED_CALL(window_system_position.scale, SystemPositionCfg,
                                          .system_read = window->preferences_system));
}

// the window closed where it is open, and its rasters given back
static void preferences_closed(PixelWindow *window)
{
    if (window->preferences_system == EMBED_NULL)
    {
        return;
    }
    window->preferences_turning = 1;
    // the next pointer goes over the window of the studio
    window->pointer_sent = EMBED_NULL;
    EMBED_CALL(system_table.close, SystemCfg, .system = window->preferences_system);
    EMBED_CALL(system_table.free, SystemCfg, .system = window->preferences_system);
    window->preferences_system = EMBED_NULL;
    window->preferences_turning = 0;
    // the next window of Preferences has none of these pixels
    reddo_kept_released(&window->preferences_kept);
    EMBED_CALL(window_preferences_view.given, WindowPreferencesViewCfg, .view = &window->preferences);
    window->owed = 1;
}

void pixel_preferences_toggled(PixelWindow *window)
{
    WindowPreferencesView *const view = &window->preferences;
    EMBED_CALL(window_preferences_view.toggle, WindowPreferencesViewCfg, .view = view);
    // the rows show the settings as they are, which another program can write
    char folder[PATH_MAX_LEN];
    if (view->preferences.displayed && EMBED_CALL(folder_internal.home_folder, FolderCtx, .folder_out = folder))
    {
        StateEntries fresh = state_entries_alloc(&(StateEntriesCfg){.folder = folder, .owner = PIXEL_OWNER});
        EMBED_CALL(window_preferences_view.rows_read, WindowPreferencesViewCfg, .view = view, .entries = &fresh);
        state_entries_release(&(StateEntriesCfg){.entries = &fresh});
    }
    window->owed = 1;
}

void pixel_preferences_keys(PixelWindow *window)
{
    WindowPreferences *const preferences = &window->preferences.preferences;
    if (!preferences->displayed)
    {
        pixel_preferences_toggled(window);
    }
    preferences->section = WINDOW_PREFERENCES_SHORTCUTS;
    window_preferences_shown(&(WindowPreferencesSizeCfg){.preferences = preferences});
    window->preferences.pending = 1;
    window->owed = 1;
}

void pixel_preferences_framed(PixelWindow *window)
{
    WindowPreferencesView *const view = &window->preferences;
    if (window->preferences_turning)
    {
        return;
    }
    if (!view->preferences.displayed)
    {
        preferences_closed(window);
        return;
    }
    if (window->preferences_system == EMBED_NULL)
    {
        preferences_opened(window);
    }
    if (window->preferences_system == EMBED_NULL)
    {
        return;
    }
    EMBED_CALL(window_preferences_view.shown, WindowPreferencesViewCfg, .view = view);
    EMBED_CALL(window_preferences_view.tick, WindowPreferencesViewCfg, .view = view);
    const Raster *const raster = EMBED_CALL(window_preferences_view.raster, WindowPreferencesViewCfg);
    if (view->pending && (raster->pixels != EMBED_NULL))
    {
        EMBED_CALL(window_preferences_view.draw, WindowPreferencesViewCfg, .view = view);
        // the sides of a raster are far inside an int
        reddo_raster_sent(&(ReddoSentCfg){.system = window->preferences_system,
                                          .raster = raster,
                                          .kept = &window->preferences_kept,
                                          .part = {0, 0, (int)raster->width, (int)raster->height},
                                          .border_active = BORDER_ACTIVE,
                                          .border_inactive = window->palette->line});
    }
}

unsigned long long pixel_preferences_due(const PixelWindow *window)
{
    const WindowPreferencesView *const view = &window->preferences;
    if (!view->preferences.displayed)
    {
        return 0ULL;
    }
    return (view->preferences.buttons_moving || view->pending)
               ? (clock_milliseconds() + 1ULL)
               : EMBED_CALL(window_preferences_view.deadline_ms, WindowPreferencesViewCfg);
}

void pixel_preferences_ended(PixelWindow *window)
{
    // a window that did not come up to its chrome has no Preferences
    if (window->preferences.program != EMBED_NULL)
    {
        preferences_closed(window);
        EMBED_CALL(window_preferences_view.end, WindowPreferencesViewCfg, .view = &window->preferences);
    }
}

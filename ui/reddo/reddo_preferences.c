// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_preferences.c: Preferences of reddo, its window and the settings that it applies
#include "reddo_parts.h"
#include "skeleton/skeleton_audio.h"
#include "skeleton/skeleton_editor_keys.h"

// Preferences of reddo, the window that tab opens (ui/gui/src/preferences_view.c). Its rows come from
// the menu of settings in the catalog of reddo, and its settings are those of reddo's folder. The settings under
// `spine` are the view settings of the skeleton editor.
//
// The window of Preferences is on the thread of the window of reddo. An event of that window changes the record and
// wakes the main window. The frame of the main window opens it, draws it and closes it. Thus no event of the window of
// Preferences closes that window.
//
// The system moves the focus while it opens or closes a window, and so it can call the main window inside that call.
// The frame of such a call leaves Preferences alone (preferences_turning)

// the view settings that reddo's folder has, a bit for each that is on
static unsigned int s_spine_on = REDDO_SKELETON_SETTINGS_FIRST;

// The keys of the sizes of the panels in reddo's folder, in the order of REDDO_PANEL_*, and the size of each that the
// folder has
static const char *const s_panel_keys[REDDO_PANEL_SIZED] = {"reddo.hierarchy-width", "reddo.inspector-width",
                                                            "reddo.animation-height"};
static int s_panel_sizes[REDDO_PANEL_SIZED] = {REDDO_PANEL_HIERARCHY_WIDTH, REDDO_PANEL_INSPECTOR_WIDTH,
                                               REDDO_PANEL_FOOT_HEIGHT};

// the size of a panel taken from the setting `key`. 1 where the key names a panel, or 0
static int reddo_panel_applied(const char *key, const char *value)
{
    unsigned int at = 0u;
    while ((at < REDDO_PANEL_SIZED) &&
           !EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = key, .other = s_panel_keys[at], .cap = LABEL_MAX_LEN))
    {
        at += 1u;
    }
    if (at == REDDO_PANEL_SIZED)
    {
        return 0;
    }
    const unsigned long long size = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = value, .cap = 8ULL);
    unsigned long long end = 0ULL;
    const unsigned long long number =
        EMBED_CALL(text_at_size.number, TextAtSizeCfg, .text = value, .at = 0ULL, .size = size, .end = &end);
    if ((size != 0ULL) && (size <= 5ULL) && (end == size))
    {
        // no more than five digits, far inside what an int represents
        EMBED_CALL(reddo_view_panels.size_set, ReddoViewPanelsCfg, .at = at, .size = (int)number);
        s_panel_sizes[at] = EMBED_CALL(reddo_view_panels.size, ReddoViewPanelsCfg, .at = at);
    }
    return 1;
}

void reddo_preferences_panels_saved(void)
{
    for (unsigned int at = 0u; at < REDDO_PANEL_SIZED; at += 1u)
    {
        const int size = EMBED_CALL(reddo_view_panels.size, ReddoViewPanelsCfg, .at = at);
        if (size == s_panel_sizes[at])
        {
            continue;
        }
        char text[16];
        VerbaLinea value = {text, EMBED_SIZEOF(text), 0ULL};
        // a size is at least the least side of a panel, and so not negative
        mmgr_line_decimal(&value, (unsigned long long)size, 1u);
        (void)mmgr_line_finish(&value);
        s_panel_sizes[at] = size;
        EMBED_CALL(window_preferences_view.setting_save, WindowPreferencesViewCfg, .key = s_panel_keys[at],
                   .value = text);
    }
}

#define REDDO_PLAY_STATES 3u
static const char *const s_play_keys[REDDO_PLAY_STATES] = {"reddo.play-mode", "reddo.mute-audio",
                                                           "reddo.unity-shortcuts"};
static const char *const s_play_values[REDDO_PLAY_STATES][REDDO_GAMEVIEW_PLAYS] = {
    {"focused", "maximized", "unfocused"}, {"false", "true", EMBED_NULL}, {"false", "true", EMBED_NULL}};
static unsigned int s_play_states[REDDO_PLAY_STATES];

// The state of the play taken from the setting `key`. A value that the state does not have changes nothing. 1 where the
// key names a state, or 0
static int reddo_play_applied(const char *key, const char *value)
{
    unsigned int at = 0u;
    while ((at < REDDO_PLAY_STATES) &&
           !EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = key, .other = s_play_keys[at], .cap = LABEL_MAX_LEN))
    {
        at += 1u;
    }
    if (at == REDDO_PLAY_STATES)
    {
        return 0;
    }
    for (unsigned int number = 0u; (number < REDDO_GAMEVIEW_PLAYS) && (s_play_values[at][number] != EMBED_NULL);
         number += 1u)
    {
        if (!EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = value, .other = s_play_values[at][number],
                        .cap = LABEL_MAX_LEN))
        {
            continue;
        }
        s_play_states[at] = number;
        if (at == REDDO_PLAY_MODE)
        {
            EMBED_CALL(gameview_play.moded, GameviewPlayCfg, .at = number);
        }
        else if (at == REDDO_PLAY_MUTE)
        {
            EMBED_CALL(reddo_game_play.muted, ReddoGameEditorCfg, .on = number != 0u);
        }
        else
        {
            EMBED_CALL(gameview_play.shortcuts, GameviewPlayCfg, .on = number != 0u);
        }
    }
    return 1;
}

// The keys of the sound of the skeleton editor in reddo's folder. They are the volume in percent, the mute and the id
// of the output, empty for the default one. Then what the folder has of each
#define AUDIO_KEY_VOLUME "reddo.audio-volume"
#define AUDIO_KEY_MUTE "reddo.audio-mute"
#define AUDIO_KEY_DEVICE "reddo.audio-device"
typedef struct
{
    unsigned int volume;
    unsigned int muted;
    char output[AUDIO_OUTPUT_BYTES];
} ReddoAudioSaved;
static ReddoAudioSaved s_audio_saved = {.volume = REDDO_SKELETON_AUDIO_VOLUME_MOST};

// the sound of the skeleton editor as it is now
static ReddoAudioSaved reddo_audio_now(void)
{
    ReddoSkeletonAudioShown shown;
    EMBED_CALL(reddo_skeleton_audio.view, ReddoSkeletonAudioCfg, .shown_out = &shown);
    ReddoAudioSaved now = {.volume = shown.volume, .muted = shown.muted};
    (void)EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = now.output, .src = shown.output, .cap = AUDIO_OUTPUT_BYTES);
    return now;
}

// The sound of the skeleton editor taken from the setting `key`. 1 where the key names a part of it, or 0
static int reddo_audio_applied(const char *key, const char *value)
{
    const ReddoAudioSaved now = reddo_audio_now();
    const int device =
        EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = key, .other = AUDIO_KEY_DEVICE, .cap = LABEL_MAX_LEN);
    const int volume =
        EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = key, .other = AUDIO_KEY_VOLUME, .cap = LABEL_MAX_LEN);
    const int mute = EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = key, .other = AUDIO_KEY_MUTE, .cap = LABEL_MAX_LEN);
    if (device)
    {
        EMBED_CALL(reddo_skeleton_audio.named, ReddoSkeletonAudioCfg, .output = value);
    }
    if (volume || mute)
    {
        unsigned int percent = now.volume;
        if (volume)
        {
            EMBED_CALL(window_preferences_view_percent_read, WindowPreferencesViewCfg, .value = value,
                       .percent_out = &percent);
        }
        const int muted = EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = value, .other = "true", .cap = LABEL_MAX_LEN);
        EMBED_CALL(reddo_skeleton_audio.loudness, ReddoSkeletonAudioCfg, .volume = percent,
                   .muted = mute ? (unsigned int)(muted != 0) : now.muted);
    }
    s_audio_saved = reddo_audio_now();
    return device || volume || mute;
}

// each part of the sound of the skeleton editor that changed saved in reddo's folder
static void reddo_audio_kept(void)
{
    const ReddoAudioSaved now = reddo_audio_now();
    if (now.volume != s_audio_saved.volume)
    {
        char number[16];
        VerbaLinea line = mmgr_line_over(number, EMBED_SIZEOF(number));
        mmgr_line_decimal(&line, now.volume, 1u);
        (void)mmgr_line_finish(&line);
        EMBED_CALL(window_preferences_view.setting_save, WindowPreferencesViewCfg, .key = AUDIO_KEY_VOLUME,
                   .value = number);
    }
    if (now.muted != s_audio_saved.muted)
    {
        EMBED_CALL(window_preferences_view.setting_save, WindowPreferencesViewCfg, .key = AUDIO_KEY_MUTE,
                   .value = (now.muted != 0u) ? "true" : "false");
    }
    if (!EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = now.output, .other = s_audio_saved.output,
                    .cap = AUDIO_OUTPUT_BYTES))
    {
        EMBED_CALL(window_preferences_view.setting_save, WindowPreferencesViewCfg, .key = AUDIO_KEY_DEVICE,
                   .value = now.output);
    }
    s_audio_saved = now;
}

// The number of the skeleton editor taken from the setting `key`. 1 where the key names one, or 0
static int reddo_number_applied(const char *key, const char *value)
{
    const unsigned int at = reddo_spine_number(key);
    if (at == REDDO_SKELETON_SIZES)
    {
        return 0;
    }
    unsigned int word = 0u;
    if (reddo_spine_choice(at, value, &word))
    {
        EMBED_CALL(reddo_skeleton_size.put, ReddoSkeletonSizeCfg, .at = at, .value = word);
        return 1;
    }
    const unsigned long long size = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = value, .cap = 8ULL);
    unsigned long long end = 0ULL;
    const unsigned long long number =
        EMBED_CALL(text_at_size.number, TextAtSizeCfg, .text = value, .at = 0ULL, .size = size, .end = &end);
    if ((size != 0ULL) && (size <= 5ULL) && (end == size))
    {
        // no more than five digits, far inside an unsigned int
        EMBED_CALL(reddo_skeleton_size.put, ReddoSkeletonSizeCfg, .at = at, .value = (unsigned int)number);
    }
    return 1;
}

// The color of the background taken from the setting `key`. 1 where the key names one, or 0
static int reddo_ground_applied(const char *key, const char *value)
{
    const unsigned int at = reddo_spine_ground(key);
    if (at == REDDO_SKELETON_GROUNDS)
    {
        return 0;
    }
    const unsigned long long size = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = value, .cap = 16ULL);
    (void)EMBED_CALL(reddo_skeleton_ground.put, ReddoSkeletonGroundCfg, .at = at, .text = value, .length = size);
    return 1;
}

void reddo_preferences_play_saved(void)
{
    for (unsigned int at = 0u; at < REDDO_PLAY_STATES; at += 1u)
    {
        const unsigned int number = reddo_play_state(at);
        if (number != s_play_states[at])
        {
            s_play_states[at] = number;
            EMBED_CALL(window_preferences_view.setting_save, WindowPreferencesViewCfg, .key = s_play_keys[at],
                       .value = s_play_values[at][number]);
        }
    }
    reddo_audio_kept();
    // a button of the skeleton editor can turn a view setting too, as Auto scroll does
    const unsigned int on = reddo_spine_states();
    for (unsigned int at = 0u; at < REDDO_SKELETON_SETTINGS; at += 1u)
    {
        if ((((on ^ s_spine_on) >> at) & 1u) != 0u)
        {
            EMBED_CALL(window_preferences_view.setting_save, WindowPreferencesViewCfg, .key = reddo_spine_key(at),
                       .value = (((on >> at) & 1u) != 0u) ? "true" : "false");
        }
    }
    s_spine_on = on;
}

// the reddo of a call of Preferences
EMBED_INLINE Reddo *reddo_of_preferences(const WindowPreferencesViewCfg *args)
{
    // Explicit cast reads the context as the state that reddo_preferences_begun gave
    return (Reddo *)args->view->context;
}

// The opacities, less motion and the lattice taken from the settings. Where `on` is 1, a zoom or a color changed, and
// the frame lays out again. The shape copies window_settings_layout of tab (ui/gui/src/window.c)
static void reddo_preferences_layout(const WindowPreferencesViewCfg *args)
{
    Reddo *const reddo = reddo_of_preferences(args);
    WindowPreferencesView *const view = args->view;
    EMBED_CALL(palette_own_bar_percent.opacity_layout, PaletteOwnBarPercentCfg, .own = &reddo->palette_own,
               .bar_percent = view->values.bar_percent, .editor_percent = view->values.editor_percent);
    EMBED_CALL(window_chrome.motion, WindowChromeCfg, .chrome = &reddo->chrome, .frame = &reddo->frame,
               .palette = reddo->palette, .menubar = &reddo->menubar, .time_ms = clock_milliseconds());
    EMBED_CALL(window_preferences_view.paused, WindowPreferencesViewCfg,
               .on = !view->preferences.displayed || reddo->chrome.lattice_frozen);
    view->pending = 1;
    if ((reddo->frame.width != 0u) && args->on)
    {
        (void)EMBED_CALL(reddo_chrome_sized, ReddoCfg, .reddo = reddo, .width = reddo->frame.width,
                         .height = reddo->frame.height, .scale = reddo->system_scale);
        EMBED_CALL(window_preferences_view.layout, WindowPreferencesViewCfg, .view = view);
    }
    reddo->owed = 1;
}

// The setting `key` taken: one that each program takes, or a view setting of the skeleton editor. A game shows no
// skeleton, and the setting then waits in reddo's folder for the next skeleton
static void reddo_preferences_applied(const WindowPreferencesViewCfg *args)
{
    Reddo *const reddo = reddo_of_preferences(args);
    if (EMBED_CALL(window_preferences_view.setting_apply, WindowPreferencesViewCfg, .view = args->view,
                   .key = args->key, .value = args->value))
    {
        EMBED_CALL(reddo_preferences_layout, WindowPreferencesViewCfg, .view = args->view, .on = 0);
        return;
    }
    if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = args->key, .other = REDDO_KEY_ANIMATIONS, .cap = LABEL_MAX_LEN))
    {
        reddo->chrome.motion_saved =
            !EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = args->value, .other = "true", .cap = LABEL_MAX_LEN);
        EMBED_CALL(reddo_preferences_layout, WindowPreferencesViewCfg, .view = args->view, .on = 0);
        return;
    }
    if (reddo_audio_applied(args->key, args->value) || reddo_panel_applied(args->key, args->value) ||
        reddo_play_applied(args->key, args->value) || reddo_number_applied(args->key, args->value) ||
        reddo_ground_applied(args->key, args->value))
    {
        reddo->owed = 1;
        return;
    }
    const unsigned int at = reddo_spine_setting(args->key);
    if ((at < REDDO_SKELETON_SETTINGS) && !reddo->game)
    {
        EMBED_CALL(
            reddo_skeleton_sheet.setting_set, ReddoSkeletonEditorCfg, .at = at,
            .on = EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = args->value, .other = "true", .cap = LABEL_MAX_LEN));
        s_spine_on = reddo_spine_states();
        reddo->owed = 1;
    }
}

static int reddo_preferences_run(const WindowPreferencesViewCfg *args)
{
    return EMBED_CALL(reddo_command_run, ReddoCfg, .reddo = reddo_of_preferences(args), .text = args->name,
                      .words = args->words, .count = args->count) == 1;
}

static const WindowPreferencesProgram s_reddo_program = {
    .applied = reddo_preferences_applied,
    .run = reddo_preferences_run,
    .layout = reddo_preferences_layout,
    .switched = reddo_preferences_switched,
    .ranged = reddo_preferences_ranged,
    .command = REDDO_COMMAND_PREFERENCES,
};

int reddo_preferences_begun(const ReddoCfg *args)
{
    Reddo *const reddo = args->reddo;
    WindowPreferencesView *const view = &reddo->preferences_view;
    view->palette_own = &reddo->palette_own;
    view->chrome = &reddo->chrome;
    view->program = &s_reddo_program;
    view->context = reddo;
    return EMBED_CALL(window_preferences_view.begin, WindowPreferencesViewCfg, .view = view);
}

void reddo_preferences_read(const ReddoCfg *args)
{
    WindowPreferencesView *const view = &args->reddo->preferences_view;
    char folder[PATH_MAX_LEN];
    if (EMBED_CALL(folder_internal.home_folder, FolderCtx, .folder_out = folder))
    {
        StateEntries entries = state_entries_alloc(&(StateEntriesCfg){.folder = folder, .owner = g_view_owner});
        EMBED_CALL(window_preferences_view.settings_read, WindowPreferencesViewCfg, .view = view, .entries = &entries);
        state_entries_release(&(StateEntriesCfg){.entries = &entries});
    }
    else
    {
        EMBED_CALL(window_preferences_view.settings_read, WindowPreferencesViewCfg, .view = view);
    }
    EMBED_CALL(reddo_preferences_layout, WindowPreferencesViewCfg, .view = view, .on = 1);
}

// the main window woken, whose frame draws Preferences or closes it
static void reddo_preferences_told(Reddo *reddo)
{
    EMBED_CALL(system_table.wake, SystemCfg, .system = reddo->system);
}

static void reddo_preferences_sized(const EachWidthHeightScaleCfg *args)
{
    // Explicit cast reads the context as the state that the open gave
    Reddo *const reddo = (Reddo *)args->context;
    EMBED_CALL(window_preferences_view.resize, WindowPreferencesViewCfg, .view = &reddo->preferences_view,
               .width = args->width, .height = args->height, .system_scale = args->scale);
    reddo_kept_lost(&reddo->preferences_kept);
    reddo_preferences_told(reddo);
}

static void reddo_preferences_input(const EachInputCfg *args)
{
    // Explicit cast reads the context as the state that the open gave
    Reddo *const reddo = (Reddo *)args->context;
    EMBED_CALL(window_preferences_view.input, WindowPreferencesViewCfg, .view = &reddo->preferences_view,
               .input = args->input);
    // the outline of the main window follows the focus
    reddo->owed = (args->input->type == INPUT_FOCUS) || reddo->owed;
    EMBED_CALL(reddo_pointer_sent, ReddoCfg, .reddo = reddo);
    reddo_preferences_told(reddo);
}

static void reddo_preferences_closing(void *context)
{
    // Explicit cast reads the context as the state that the open gave
    Reddo *const reddo = (Reddo *)context;
    if (reddo->preferences_view.preferences.displayed)
    {
        EMBED_CALL(window_preferences_view.toggle, WindowPreferencesViewCfg, .view = &reddo->preferences_view);
    }
    reddo_preferences_told(reddo);
}

static unsigned int reddo_preferences_hit(const EachInputCfg *args)
{
    // Explicit cast reads the context as the state that the open gave
    Reddo *const reddo = (Reddo *)args->context;
    return EMBED_CALL(window_preferences_view.hit, WindowPreferencesViewCfg, .view = &reddo->preferences_view,
                      .input = args->input);
}

static void reddo_preferences_displayed(const CallbackCfgEachDisplayedCfg *args)
{
    // Explicit cast reads the context as the state that the open gave
    Reddo *const reddo = (Reddo *)args->context;
    reddo->preferences_view.pending = 1;
    reddo_preferences_told(reddo);
}

// The window of Preferences opened in the middle of the main window. It has the size that its rows want, no taller than
// the main window. The shape copies main_preferences_open of tab (ui/gui/src/main.c). Where the system refuses it,
// reddo says the reason and Preferences closes
static void reddo_preferences_opened(Reddo *reddo)
{
    static const SystemEvents s_events = {.sized = reddo_preferences_sized,
                                          .input = reddo_preferences_input,
                                          .woken = reddo_preferences_nothing,
                                          .closing = reddo_preferences_closing,
                                          .hit = reddo_preferences_hit,
                                          .displayed = reddo_preferences_displayed,
                                          .motion = reddo_preferences_nothing};
    WindowPreferencesView *const view = &reddo->preferences_view;
    WindowPosition over;
    EMBED_CALL(window_system_position.place, SystemPositionCfg, .system_read = reddo->system, .position_out = &over);
    unsigned int width = 0u;
    unsigned int wanted = 0u;
    EMBED_CALL(window_preferences_view.want, WindowPreferencesViewCfg, .view = view,
               .system_scale = reddo->system_scale, .width_out = &width, .height_out = &wanted);
    const unsigned int height = (wanted < over.height) ? wanted : over.height;
    const WindowPosition place = {reddo_middle_of(over.x, over.width, width),
                                  reddo_middle_of(over.y, over.height, height), width, height, 0};
    char reason[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    reddo->preferences_turning = 1;
    reddo->preferences_system = EMBED_CALL(
        system_position_title.owner_open, SystemPositionTitleCfg, .owner = reddo->system, .place = &place,
        .title = command_line_message("menu.preferences"), .events = &s_events, .context = reddo, .err_msg = &why);
    reddo->preferences_turning = 0;
    if (reddo->preferences_system == EMBED_NULL)
    {
        (void)mmgr_line_finish(&why);
        (void)EMBED_CALL(reddo_refused, ReddoCfg, .reddo = reddo, .text = reason);
        EMBED_CALL(window_preferences_view.toggle, WindowPreferencesViewCfg, .view = view);
        return;
    }
    EMBED_CALL(window_preferences_view.resize, WindowPreferencesViewCfg, .view = view, .width = width, .height = height,
               .system_scale = EMBED_CALL(window_system_position.scale, SystemPositionCfg,
                                          .system_read = reddo->preferences_system));
}

// the window of Preferences closed where it is open, and its rasters given back
static void reddo_preferences_closed(Reddo *reddo)
{
    if (reddo->preferences_system != EMBED_NULL)
    {
        reddo->preferences_turning = 1;
        EMBED_CALL(system_table.close, SystemCfg, .system = reddo->preferences_system);
        EMBED_CALL(system_table.free, SystemCfg, .system = reddo->preferences_system);
        reddo->preferences_system = EMBED_NULL;
        reddo->preferences_turning = 0;
        // the next window of Preferences has none of these pixels
        reddo_kept_released(&reddo->preferences_kept);
        EMBED_CALL(window_preferences_view.given, WindowPreferencesViewCfg, .view = &reddo->preferences_view);
        // the main window has the focus again, and its outline is lit
        reddo->owed = 1;
    }
}

void reddo_preferences_toggled(const ReddoCfg *args)
{
    WindowPreferencesView *const view = &args->reddo->preferences_view;
    EMBED_CALL(window_preferences_view.toggle, WindowPreferencesViewCfg, .view = view);
    // Preferences opened lists its rows from the settings as they are, which another program can write
    char folder[PATH_MAX_LEN];
    if (view->preferences.displayed && EMBED_CALL(folder_internal.home_folder, FolderCtx, .folder_out = folder))
    {
        StateEntries fresh = state_entries_alloc(&(StateEntriesCfg){.folder = folder, .owner = g_view_owner});
        EMBED_CALL(window_preferences_view.rows_read, WindowPreferencesViewCfg, .view = view, .entries = &fresh);
        state_entries_release(&(StateEntriesCfg){.entries = &fresh});
    }
    args->reddo->owed = 1;
}

void reddo_preferences_framed(const ReddoCfg *args)
{
    Reddo *const reddo = args->reddo;
    WindowPreferencesView *const view = &reddo->preferences_view;
    if (reddo->preferences_turning)
    {
        return;
    }
    if (!view->preferences.displayed)
    {
        reddo_preferences_closed(reddo);
        return;
    }
    if (reddo->preferences_system == EMBED_NULL)
    {
        reddo_preferences_opened(reddo);
    }
    if (reddo->preferences_system == EMBED_NULL)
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
        reddo_raster_sent(&(ReddoSentCfg){.system = reddo->preferences_system,
                                          .raster = raster,
                                          .kept = &reddo->preferences_kept,
                                          .part = {0, 0, (int)raster->width, (int)raster->height},
                                          .border_active = REDDO_BORDER_ACTIVE,
                                          .border_inactive = reddo->palette->line});
    }
}

void reddo_preferences_ended(const ReddoCfg *args)
{
    reddo_preferences_closed(args->reddo);
    EMBED_CALL(window_preferences_view.end, WindowPreferencesViewCfg, .view = &args->reddo->preferences_view);
}

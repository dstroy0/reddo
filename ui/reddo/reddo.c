// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo.c: the program reddo. Its one word is the path of a .skeleton or a .game from the top of the tree. Its settings
// name the top of the tree and the width of the window of tab. It opens a view of the file, and the skeleton editor or
// the game editor on that view. The state of the program is one static record of this file, and each part below steps
// it.
//
// It reads the catalog of the commands first. It takes the block and the glyphs at the size of the largest monitor, and
// begins the chrome. It opens the window at the width of tab on that monitor, opens its door on the tree, and runs
// the window until it closes. As the window closes, it closes the door and gives each part back. The shape copies the
// game compositor (ui/reddo_player/main.c)
#include "reddo.h"
#include "../../includes/reddo/icon/reddo_icon.h"
#include "base/job_ring/job_ring.h"
#include "base/job_ring/job_workers.h"
#include "base/pool/pool.h"
#include "base/system_calls/command_line_base.h"
#include "base/system_calls/query_calls.h"
#include "base/system_calls/system_calls.h"
#include "base/ticket_order/ticket_order.h"
#include "console.h"
#include "game/game_camera.h"
#include "game/game_editor.h"
#include "game/game_scene.h"
#include "graphics/raster/raster.h"
#include "program/command_line/commands.h"
#include "program/machine/reach.h"
#include "program/machine/report.h"
#include "reddo_bar.h"
#include "reddo_icons.h"
#include "reddo_mark.h"
#include "reddo_pace.h"
#include "reddo_parts.h"
#include "reddo_project.h"
#include "reddo_settings.h"
#include "reddo_started.h"
#include "reddo_text.h"
#include "sheets/sheets.h"
#include "skeleton/skeleton_editor.h"
#include "skeleton/skeleton_editor_keys.h"
#include "skeleton/skeleton_editor_pane.h"
#include "skeleton/skeleton_editor_tree.h"
#include "skeleton/skeleton_ground.h"
#include "skeleton/skeleton_size.h"
#include "skeleton/skeleton_text.h"
#include "text/messages/messages.h"
#include "text/text.h"
#include "view/gameview.h"
#include "view/gameview_play.h"
#include "view/gameview_tree.h"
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
#include "window/path_icon.h"
#include "window/pointer.h"
#include "window/preferences_view.h"
#include "window/statusbar.h"
#include "window/system.h"
#include "window/tip.h"
#include "window/window_ground.h"
#include "window/work.h"

// the color that reddo adds to the palette: that of its mark in the bar, on the rung of 88 of the ladder
static const TokenColor s_mark_color = {"reddo.mark", FORMATS_RGB(0xdcu, 0xddu, 0xecu)};

// The folder at `path` opened in the file manager of the system. 1, or 0 with the reason on `said`
static int reddo_export_opened(const char *path, VerbaLinea *said);

// The frame of the window: the baker asked for the sheet where the text changed, the editor stepped, and the chrome
// ticked. Where the window owes a frame, the chrome and the view drawn and the raster shown. Then the pacer told the
// next deadline
static void reddo_framed(const ReddoCfg *args);
// The chrome begun with the tools of reddo, its mark home in the bar and the claim's switch on. The frame holds one
// view, with no tools in the bar. The paint of the lattice wakes the window. 1, or 0 where the lattice has no place
static int reddo_chrome_begun(const ReddoCfg *args);
// the chrome let go and the rasters given back
static void reddo_chrome_ended(const ReddoCfg *args);
// The press `input` where the chrome takes it: the top band, a control, the caption, a border and the strip's tools.
// A tool of the strip runs its command of the menus. 1 where the chrome took the press
static int reddo_chrome_pressed(const ReddoCfg *args);
// The release `input`: the beads spring back, and a control pressed and let go over itself acts
static void reddo_chrome_released(const ReddoCfg *args);
// A move of the pointer to the place of `input`, or the pointer gone from the window where `input` is EMBED_NULL. The
// tip follows the tool, the control or the mark that the pointer is on, as the tip of tab does (ui/gui/src/window.c).
// The window then owes a frame where the chrome moved or a tip went
static void reddo_chrome_moved(const ReddoCfg *args);
// the tip gone, as a press or a key takes it. The window owes a frame where a tip showed
static void reddo_chrome_tip_cleared(const ReddoCfg *args);
// The chrome's tick. The window owes a frame where the chrome moved, the lattice painted or the rest of a tip ended
static void reddo_chrome_ticked(const ReddoCfg *args);
// the base of the frame under the view, then the corners of the panes
static void reddo_chrome_ground(const ReddoCfg *args);
// The parts over the view: the outline, and the strip with the tools of the editor's state lit. Then the bar, the
// controls, the status bar, and the mark. Last the tip, over every part
static void reddo_chrome_parts(const ReddoCfg *args);
// where the place of `input` is on the window, one of HIT_*
static unsigned int reddo_chrome_hit(const ReddoCfg *args);
// The pointer of reddo put at the place of `input`, or off the window where `input` is EMBED_NULL. Its shape is that of
// the chrome on a side or a control, the hand on a tool of the strip, and else the arrow. 1 where the pointer changed
static int reddo_chrome_pointed(const ReddoCfg *args);
// A press of the right button at the place of `input`: to the view, which can take it and hold it. Where the view
// passes it, the menu of the view opens there
static void reddo_right_pressed(const ReddoCfg *args);
// The release of a button at the place of `input`. The release of the button that holds the view ends the hold, and
// the release of another button does nothing. After a hold of the right button, a menu of the view opens there
static void reddo_released(const ReddoCfg *args);

// The state of the Scene of the game put back from reddo's folder, once the editor shows the game. Each frame calls it
static void reddo_scene_begun(const ReddoCfg *args);
// the backup of the text of the view, where its time came
static void reddo_backup_framed(Reddo *reddo);
// the skeleton editor put in animate mode where the command line asked for it, once its first sheet is there
static void reddo_animate_begun(Reddo *reddo);
// the state of the Scene saved in reddo's folder, before the editor closes the game
static void reddo_scene_ended(const ReddoCfg *args);

// the one reddo of the program
static Reddo s_reddo;

Reddo *reddo_state(void)
{
    return &s_reddo;
}

// the events of the window of reddo
static const SystemEvents s_reddo_events;

// The options of a run of reddo, as Spine has them
#define REDDO_WORD_ANIMATE "--animate-mode"
#define REDDO_WORD_UNASKED "--no-save-prompt"

// The words of the command line read into `reddo`: the path of one file, and the options before it or after it. 1, or 0
// for another option, for a second path and for no path
static int reddo_options_read(Reddo *reddo, int word_count, char **words)
{
    reddo->relative = EMBED_NULL;
    int reads = 1;
    for (int at = 1; at < word_count; at += 1)
    {
        const char *const word = words[at];
        const int animates = EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = word, .other = REDDO_WORD_ANIMATE,
                                        .cap = EMBED_SIZEOF(REDDO_WORD_ANIMATE)) != 0;
        const int unasked = EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = word, .other = REDDO_WORD_UNASKED,
                                       .cap = EMBED_SIZEOF(REDDO_WORD_UNASKED)) != 0;
        const int path = !animates && !unasked && (word[0] != '-');
        reddo->animate_waits |= animates;
        reddo->close_unasked |= unasked;
        reads &= animates || unasked || (path && (reddo->relative == EMBED_NULL));
        reddo->relative = path ? word : reddo->relative;
    }
    return reads && (reddo->relative != EMBED_NULL);
}

// The words and the settings of reddo read into `reddo`. They are the path of the file, its options, the top of the
// tree, and the width of the window of tab. The whole path of the file goes into the state too. A person who starts
// reddo gives no setting, and the top is then the folder that reddo starts in. 1, or 0 where the path or the top does
// not read
static int reddo_words_read(Reddo *reddo, int word_count, char **words)
{
    const int read = reddo_options_read(reddo, word_count, words);
    // the whole path of the top, as each program writes it. The door finds a window by that path
    char named[PATH_MAX_LEN];
    const char *const top = reddo_setting_read(REDDO_SETTING_ROOT, named, EMBED_SIZEOF(named)) ? named : ".";
    if (!read || !EMBED_CALL(query_capacity_path_internal.path_full, QueryCapacityPathCtx, .path = top,
                             .full = reddo->root, .capacity = EMBED_SIZEOF(reddo->root)))
    {
        return 0;
    }
    // the width of tab is a number of pixels below the largest monitor, and a width that does not read gives none
    char width[32];
    const unsigned long long width_size =
        reddo_setting_read(REDDO_SETTING_WIDTH, width, EMBED_SIZEOF(width))
            ? EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = width, .cap = EMBED_SIZEOF(width))
            : 0ULL;
    unsigned long long width_end = 0ULL;
    const unsigned long long pixels = (width_size != 0ULL)
                                          ? EMBED_CALL(text_at_size.number, TextAtSizeCfg, .text = width, .at = 0ULL,
                                                       .size = width_size, .end = &width_end)
                                          : 0ULL;
    // a width that fits 32 bits narrows whole into an unsigned int
    reddo->tab_width = ((width_end == width_size) && (pixels <= 0xffffffffULL)) ? (unsigned int)pixels : 0u;
    // a path that ends in `.game` after a name of its own is a game, as reddo_bake.c names one
    const embed_word length = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = reddo->relative, .cap = PATH_MAX_LEN);
    reddo->game = (length > 5u) && EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = reddo->relative + length - 5u,
                                              .other = ".game", .cap = PATH_MAX_LEN);
    EMBED_CALL(root_internal.full, JupyterRootCtx, .root = reddo->root, .relative = reddo->relative,
               .joined = reddo->path);
    return 1;
}

// the window woken where a command comes to the door. The thread of the door calls it
static void reddo_door_woken(void)
{
    EMBED_CALL(system_table.wake, SystemCfg, .system = s_reddo.system);
}

// The door of reddo opened for the tree, as tab opens its own (ui/cli/src/command_line/command_line_window.c). 1, or 0
// with the reason said
static int reddo_door_opened(Reddo *reddo)
{
    char reason[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    reddo->door = reach_open(&(ReachCfg){.root = reddo->root, .woken = reddo_door_woken, .err_msg = &why});
    if (!reddo->door)
    {
        (void)mmgr_line_finish(&why);
        return EMBED_CALL(reddo_refused, ReddoCfg, .reddo = reddo, .text = reason) == 0;
    }
    return 1;
}

// the file of the door taken away and the door closed, where it opened
static void reddo_door_closed(Reddo *reddo)
{
    if (reddo->door)
    {
        reach_forget();
        reach_close();
        reddo->door = 0;
    }
}

// The catalog of the commands read, as tab reads it, for the commands of the strip and the keys. 1, or 0 with the
// reason said
static int reddo_commands_read(Reddo *reddo)
{
    char reason[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    if (!EMBED_CALL(command_line_commands.read, CommandsCfg, .err_msg = &why))
    {
        (void)mmgr_line_finish(&why);
        return EMBED_CALL(reddo_refused, ReddoCfg, .reddo = reddo, .text = reason) == 0;
    }
    return 1;
}

// The view of the file opened, its key read, and the skeleton editor opened on it. 1, or 0 with the reason said
static int reddo_view_opened(Reddo *reddo)
{
    char reason[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    reddo->viewed = EMBED_CALL(reddo_text.opened, ReddoTextCfg, .root = reddo->root, .path = reddo->relative,
                               .key_out = reddo->view_key, .err_msg = &why);
    if (!reddo->viewed)
    {
        (void)mmgr_line_finish(&why);
        return EMBED_CALL(reddo_refused, ReddoCfg, .reddo = reddo,
                          .text = (reason[0] != '\0') ? reason : command_line_message("reddo.view-not-open")) == 0;
    }
    const int opened = reddo->game
                           ? EMBED_CALL(reddo_game_editor.opened, ReddoGameEditorCfg, .key = reddo->view_key)
                           : EMBED_CALL(reddo_skeleton_editor.opened, ReddoSkeletonEditorCfg, .key = reddo->view_key);
    if (!opened)
    {
        return EMBED_CALL(reddo_refused, ReddoCfg, .reddo = reddo,
                          .text = command_line_message("reddo.editor-not-open")) == 0;
    }
    EMBED_CALL(reddo_projectview_begun, WorkCfg, .root = reddo->root, .text = reddo->relative);
    reddo_recent_put(reddo->path);
    return 1;
}

// The parts of the window taken at the size of the largest monitor: the block, the glyphs, the icons and the colors.
// Then the chrome begun, and the settings of reddo's folder read. The rasters come at the first size. 1, or 0 with the
// reason said
static int reddo_parts_taken(Reddo *reddo)
{
    EMBED_CALL(system_width.display_max, SystemWidthCfg, .width = &reddo->monitor_width,
               .height = &reddo->monitor_height);
    if (!EMBED_CALL(window_block_size.init, BlockSizeCfg, .pages = window_block_pages(), .width = reddo->monitor_width,
                    .height = reddo->monitor_height))
    {
        return EMBED_CALL(reddo_refused, ReddoCfg, .reddo = reddo,
                          .text = command_line_message("reddo.block-not-there")) == 0;
    }
    char reason[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    if (!EMBED_CALL(window_glyphs.init, GlyphsCfg, .faces = window_glyph_faces(), .err_msg = &why))
    {
        (void)mmgr_line_finish(&why);
        return EMBED_CALL(reddo_refused, ReddoCfg, .reddo = reddo, .text = reason) == 0;
    }
    EMBED_CALL(window_icons.init, IconsCfg, .shapes = reddo_icons, .shapes_count = REDDO_ICONS_COUNT);
    EMBED_CALL(palette_program.colors, PaletteProgramCfg, .colors = &s_mark_color, .count = 1u);
    EMBED_CALL(palette_scheme.own_init, PaletteCfg, .own = &reddo->palette_own, .scheme = SCHEME_DARK);
    reddo->palette = &reddo->palette_own.colors;
    if (!EMBED_CALL(reddo_chrome_begun, ReddoCfg, .reddo = reddo))
    {
        return EMBED_CALL(reddo_refused, ReddoCfg, .reddo = reddo,
                          .text = command_line_message("reddo.lattice-no-place")) == 0;
    }
    EMBED_CALL(reddo_preferences_read, ReddoCfg, .reddo = reddo);
    return 1;
}

// The window opened at the width of the window of tab and three quarters of the height of the largest monitor, at
// its middle. A width wider than the monitor is the width of the monitor. Where tab gave no width, the window takes
// three quarters of the width of the monitor. Its title is the name of the file, and the skeleton view opens in its
// frame. 1, or 0 with the reason said
static int reddo_window_opened(Reddo *reddo)
{
    const unsigned int tab = (reddo->tab_width < reddo->monitor_width) ? reddo->tab_width : reddo->monitor_width;
    const unsigned int width = (tab != 0u) ? tab : ((reddo->monitor_width * 3u) / 4u);
    const unsigned int height = (reddo->monitor_height * 3u) / 4u;
    // a window inside a monitor has sides far below the range of an int
    const WindowPosition place = {(int)((reddo->monitor_width - width) / 2u),
                                  (int)((reddo->monitor_height - height) / 2u), width, height, 0};
    const unsigned long long size = EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = reddo->path, .cap = PATH_MAX_LEN);
    const unsigned long long name = EMBED_CALL(text_at_size_classes.back_any, TextAtSizeClassesCfg, .text = reddo->path,
                                               .at = size, .size = size, .set = "/\\");
    char reason[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    reddo->title = reddo->path + name;
    reddo->system = EMBED_CALL(system_position_title.open, SystemPositionTitleCfg, .place = &place,
                               .title = reddo->title, .events = &s_reddo_events, .context = reddo, .err_msg = &why);
    if (reddo->system == EMBED_NULL)
    {
        (void)mmgr_line_finish(&why);
        return EMBED_CALL(reddo_refused, ReddoCfg, .reddo = reddo, .text = reason) == 0;
    }
    // the system's wish for less motion, as the window opens
    reddo->chrome.motion_system =
        EMBED_CALL(window_system_position.motion_reduce, SystemPositionCfg, .system_read = reddo->system);
    EMBED_CALL(window_chrome.motion, WindowChromeCfg, .chrome = &reddo->chrome, .frame = &reddo->frame,
               .palette = reddo->palette, .menubar = &reddo->menubar, .time_ms = clock_milliseconds());
    // The view lays its parts out as it opens, and the bars of its parts need a scale over 0. Windows gives the size
    // while the window opens. The other systems give it with the first events, after this function
    if ((reddo->frame.scale == 0) &&
        !EMBED_CALL(reddo_chrome_sized, ReddoCfg, .reddo = reddo, .width = width, .height = height,
                    .scale = EMBED_CALL(window_system_position.scale, SystemPositionCfg, .system_read = reddo->system)))
    {
        return EMBED_CALL(reddo_refused, ReddoCfg, .reddo = reddo,
                          .text = command_line_message("reddo.block-not-there")) == 0;
    }
    EMBED_CALL(window_work.init, WorkCfg, .work = &reddo->work);
    EMBED_CALL(window_work.open, WorkCfg, .work = &reddo->work,
               .table = reddo->game ? reddo_gameview_work_table() : reddo_skeletonview_work_table(),
               .frame = &reddo->frame);
    return 1;
}

// The icons of reddo given to the system, which copies both. The window goes on without them where the pool has no
// cell.
//
// The window has its first frame before this call. Windows makes the button of the taskbar as the window opens, and it
// takes no icon from a window that is not in sight yet
static void reddo_icon_given(const Reddo *reddo)
{
    Raster title;
    Raster taskbar;
    if (EMBED_CALL(path_icon.window, PathIconCfg, .icon = &s_reddo_icon, .title = &title, .taskbar = &taskbar,
                   .owner = g_reddo_owner))
    {
        EMBED_CALL(system_title_icon.icon, SystemTitleIconCfg, .system = reddo->system, .title_icon = &title,
                   .taskbar_icon = &taskbar);
        g_platform_guard->buf_release(title.pixels, g_reddo_owner);
    }
}

// The window run until it closes, with the pacer and the baker beside it. Both stop after the window. A skeleton needs
// the baker, and a game has no sheet. A watch of the folder of the skeleton runs too, for its art. 1, or 0 with the
// reason said where the system starts no baker
static int reddo_run(Reddo *reddo)
{
    if (!reddo->game && !reddo_baker_begun())
    {
        char reason[ERR_MSG_MAX_LEN];
        VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
        command_line_message_put(&(MessageCfg){.id = "reddo.no-baker", .out = &why});
        (void)mmgr_line_finish(&why);
        return EMBED_CALL(reddo_refused, ReddoCfg, .reddo = reddo, .text = reason) == 0;
    }
    char folder[PATH_MAX_LEN];
    const int watched =
        !reddo->game &&
        EMBED_CALL(path_out_type_internal.path_parent, PathOutTypeCtx, .path = reddo->path, .out = folder) &&
        EMBED_CALL(folder_watch_internal.start, FolderWatchCtx, .folder = folder, .changed = reddo_art_changed);
    if (!reddo->game)
    {
        EMBED_CALL(reddo_skeleton_exporter.begun, ReddoSkeletonExporterCfg, .path = reddo->path,
                   .woken = reddo_export_woken, .opened = reddo_export_opened, .imported = reddo_import_chosen);
    }
    // with no worker, the window draws its frames at the inputs alone
    (void)reddo_pacer_begun();
    // The first frame, as tab draws it before its run (ui/gui/src/main.c). The size of the window came before the view
    // opened, and that frame did not draw. No wake comes before an input
    EMBED_CALL(reddo_framed, ReddoCfg, .reddo = reddo);
    reddo_icon_given(reddo);
    EMBED_CALL(system_table.run, SystemCfg, .system = reddo->system);
    if (watched)
    {
        folder_watch_stop();
    }
    EMBED_CALL(embed_atomic_word_table.store, EmbedAtomicWordStoreCfg, .word = &reddo->ended, .value = 1u);
    reddo_pacer_ended();
    EMBED_CALL(embed_atomic_word_table.store, EmbedAtomicWordStoreCfg, .word = &reddo->baked,
               .value = REDDO_BAKER_ENDED);
    reddo_baker_ended();
    // an export that runs writes its files whole
    EMBED_CALL(reddo_skeleton_exporter.ended, ReddoSkeletonExporterCfg, .at = 0u);
    return 1;
}

// Each part given back that the start took, in the opposite order
static void reddo_given(Reddo *reddo)
{
    // no paint of the lattice wakes the window from here on
    EMBED_CALL(embed_atomic_word_table.store, EmbedAtomicWordStoreCfg, .word = &reddo->ended, .value = 1u);
    EMBED_CALL(reddo_chrome_ended, ReddoCfg, .reddo = reddo);
    EMBED_CALL(reddo_unsaved_ended, ReddoCfg, .reddo = reddo);
    if (reddo->system != EMBED_NULL)
    {
        if (reddo->work.open != EMBED_NULL)
        {
            EMBED_CALL(window_work.close, WorkCfg, .work = &reddo->work, .frame = &reddo->frame);
        }
        // the surface of the pointer closes before the window that it is over
        EMBED_CALL(window_system_pointer.close, SystemPointerCfg, .shown = 0);
        EMBED_CALL(system_table.free, SystemCfg, .system = reddo->system);
    }
    reddo_projectview_ended();
    if (reddo->viewed)
    {
        if (reddo->game)
        {
            EMBED_CALL(reddo_scene_ended, ReddoCfg, .reddo = reddo);
            EMBED_CALL(reddo_game_editor.closed, ReddoGameEditorCfg, .key = reddo->view_key);
        }
        else
        {
            EMBED_CALL(reddo_skeleton_editor.closed, ReddoSkeletonEditorCfg, .key = reddo->view_key);
        }
        EMBED_CALL(reddo_text.closed, ReddoTextCfg, .key = reddo->view_key);
    }
    EMBED_CALL(window_glyphs.free, GlyphsCfg);
    EMBED_CALL(window_block_size.free, BlockSizeCfg);
}

int reddo_ran(const ReddoWordsCfg *args)
{
    Reddo *const reddo = &s_reddo;
    if (!reddo_words_read(reddo, args->count, args->words))
    {
        reddo_usage_said();
        return 2;
    }
    int exit = 1;
    if (reddo_commands_read(reddo) && reddo_view_opened(reddo) && reddo_parts_taken(reddo) &&
        reddo_window_opened(reddo) && reddo_door_opened(reddo))
    {
        exit = reddo_run(reddo) ? 0 : 1;
    }
    reddo_door_closed(reddo);
    reddo_given(reddo);
    return exit;
}

// The frames of reddo, on the thread of the window. The menus take an input first, and then
// the chrome. An input that the chrome does not take goes to the skeleton view as the floated view of
// tab routes it (ui/gui/src/window.c). A key that the view passes runs its command of the catalog of reddo.
//
// Each frame runs the commands of the door, and asks the baker for the sheet where the text or the art changed. The
// baker bakes on its worker, and the editor shows the last sheet until the new one is there. Then the frame
// steps the editor and ticks the chrome. Where the window owes a frame, it draws the base, the view, and the chrome's
// parts over them, in the order of tab (ui/gui/src/window.c). Then the window of Preferences follows. Last it
// tells the pacer the next wake

// the time and the distance of a double press, those of the main window of tab
#define REDDO_DOUBLE_CLICK_MS 500ULL
#define REDDO_CLICK_ADJACENT 4

// the window woken at the end of a task of the Export pane, on its worker. No wake comes where reddo ends first
void reddo_export_woken(void)
{
    if (EMBED_CALL(embed_atomic_word_table.load, EmbedAtomicWordLoadCfg, .word = &s_reddo.ended) == 0u)
    {
        EMBED_CALL(system_table.wake, SystemCfg, .system = s_reddo.system);
    }
}

static int reddo_export_opened(const char *path, VerbaLinea *said)
{
    // the file manager reads the separator of the system alone
    char own[PATH_MAX_LEN];
    const char separator = system_facts()->path_separator;
    const embed_word length =
        EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = own, .src = path, .cap = EMBED_SIZEOF(own));
    for (embed_word at = 0u; at < length; at += 1u)
    {
        at += EMBED_CALL(cellul.span_not, CatenaFinitaCfg, .src = own + at, .cap = length - at, .other = "/");
        own[at] = (at < length) ? separator : '\0';
    }
    return EMBED_CALL(path_err_msg_name_internal.home_reveal, PathErrMsgNameCtx, .path = own, .err_msg = said);
}

// The end of a task of the Export pane taken, and its refusal said. The end of a draw of its preview goes first
static void reddo_export_ticked(Reddo *reddo)
{
    if (EMBED_CALL(reddo_skeleton_export_preview.ticked, ReddoSkeletonExportPreviewCfg, .at = 0u))
    {
        reddo->owed = 1;
    }
    if (!EMBED_CALL(reddo_skeleton_exporter.ticked, ReddoSkeletonExporterCfg, .at = 0u))
    {
        return;
    }
    reddo->owed = 1;
    (void)EMBED_CALL(reddo_skeleton_files.browsed, ReddoSkeletonEditorCfg, .key = reddo->view_key);
    ReddoSkeletonExporterShown shown;
    EMBED_CALL(reddo_skeleton_exporter.shown, ReddoSkeletonExporterCfg, .shown_out = &shown);
    if (shown.refusal[0] != '\0')
    {
        (void)EMBED_CALL(reddo_refused, ReddoCfg, .reddo = reddo, .text = shown.refusal);
    }
}

// the memory of `kept` given back
static void reddo_kept_released(ReddoKept *kept)
{
    if (kept->pixels != EMBED_NULL)
    {
        g_platform_guard->buf_release(kept->pixels, g_reddo_owner);
    }
    *kept = (ReddoKept){.room = 0ULL};
}

// The kept parts left, as another draw changes the window past them. The next step of a play sends its parts whole
static void reddo_kept_left(Reddo *reddo)
{
    for (unsigned int at = 0u; at < REDDO_PLAYED_PARTS; at += 1u)
    {
        reddo->kept[at].part = (Rect){0, 0, 0, 0};
    }
}

// what the skeleton editor shows read into `reddo`, and the frame of the view counted at its time
static void reddo_view_counted(Reddo *reddo)
{
    if (!reddo->game)
    {
        EMBED_CALL(reddo_skeleton_editor.view, ReddoSkeletonEditorCfg, .key = EMBED_NULL, .shown_out = &reddo->shown);
    }
    reddo_rate_drawn(&reddo->rate,
                     reddo->game ? EMBED_CALL(reddo_game_editor.moving, ReddoGameEditorCfg, .key = EMBED_NULL)
                                 : reddo->shown.playing,
                     platform_clock_ns());
}

// The frame drawn: the base, the view where the large name is not there, and the chrome's parts and the mark over them.
// Then the raster shown with the borders of the window
static void reddo_drawn(Reddo *reddo)
{
    reddo->owed = 0;
    reddo->stepped = 0;
    reddo->played = 0;
    reddo->hovered = (Rect){0, 0, 0, 0};
    reddo_kept_left(reddo);
    reddo_view_counted(reddo);
    EMBED_CALL(reddo_chrome_ground, ReddoCfg, .reddo = reddo);
    EMBED_CALL(window_work.draw, WorkCfg, .work_read = &reddo->work, .frame = &reddo->frame, .raster = reddo->raster,
               .palette = reddo->palette);
    EMBED_CALL(reddo_chrome_parts, ReddoCfg, .reddo = reddo);
    EMBED_CALL(system_raster.present, SystemRasterCfg, .system = reddo->system, .raster = reddo->raster,
               .border_active = REDDO_BORDER_ACTIVE, .border_inactive = reddo->palette->line);
}

// The step of the lattice drawn: only the parts of the window where the lattice shows. The view keeps its pixels,
// because the panels cover the lattice (viewpanels.h). The result is 0 where the window needs a whole frame. A menu or
// a tip that is open blends with what is under it, and the chrome can need a whole frame too (window/chrome.h)
static int reddo_stepped_drawn(Reddo *reddo)
{
    Rect parts[WINDOW_CHROME_GROUND_PARTS];
    if ((menus_levels() != 0u) || EMBED_CALL(window_tip_read.state, TipCfg)->displayed)
    {
        return 0;
    }
    const unsigned int count =
        EMBED_CALL(window_chrome_ground_table.step, WindowChromeCfg, .chrome = &reddo->chrome,
                   .frame_read = &reddo->frame, .palette = reddo->palette, .raster = reddo->raster, .parts_out = parts);
    if (count == 0u)
    {
        return 0;
    }
    reddo->stepped = 0;
    reddo_kept_left(reddo);
    // the frames a second in the title count the frames of the view alone, and Editor frame rate limits each frame
    reddo->rate.drawn_ns = platform_clock_ns();
    EMBED_CALL(reddo_chrome_parts, ReddoCfg, .reddo = reddo);
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        EMBED_CALL(system_raster.present_part, SystemRasterCfg, .system = reddo->system, .raster = reddo->raster,
                   .part = parts[at], .border_active = REDDO_BORDER_ACTIVE, .border_inactive = reddo->palette->line);
    }
    return 1;
}

// 1 where the place `part` of the work holds a pixel of one of its round corners, which the chrome draws over the view
static int reddo_part_cornered(const Reddo *reddo, Rect part)
{
    const Rect work = reddo->frame.editor;
    const int radius = (int)reddo->frame.radius;
    const int across = (part.x < (work.x + radius)) || ((part.x + part.width) > (work.x + work.width - radius));
    const int down = (part.y < (work.y + radius)) || ((part.y + part.height) > (work.y + work.height - radius));
    return across && down;
}

// the runs of rows of a part that a frame sends at most, and the rows with no change between two runs at least
#define REDDO_CHANGED_RUNS 8u
#define REDDO_CHANGED_GAP 16
_Static_assert(REDDO_GAMEVIEW_PARTS <= REDDO_PLAYED_PARTS, "the parts of the game fit");

// 1 where the `count` pixels of `row` are those of `kept`
static int reddo_pixels_same(const Color *row, const Color *kept, int count)
{
    // a count of the pixels of a row is not negative
    return memor.cmp(&(MemoriaCfg){
               .src = row, .other = kept, .bytes = (unsigned long long)(unsigned int)count * EMBED_SIZEOF(Color)}) == 0;
}

// The sides of `box` moved out to the pixels that differ between `row` and `kept`, `width` pixels each. A box with no
// width takes the first pixel and the last one. The two rows differ in one pixel at least. Most rows differ inside the
// box alone, and one compare of each side then tells that
static void reddo_row_widened(const Color *row, const Color *kept, int width, Rect *box)
{
    const int bare = box->width == 0;
    const int end = box->x + box->width;
    int left = box->x;
    if (bare || !reddo_pixels_same(row, kept, box->x))
    {
        left = 0;
        while (row[left] == kept[left])
        {
            left += 1;
        }
    }
    int right = end;
    if (bare || !reddo_pixels_same(&row[end], &kept[end], width - end))
    {
        right = width;
        while (row[right - 1] == kept[right - 1])
        {
            right -= 1;
        }
    }
    box->x = left;
    box->width = right - left;
}

// The boxes of the pixels of `part` that differ from `kept`, its pixels before the draw, into `runs`. The answer is
// their count. The last box takes each row past the most runs
static unsigned int reddo_part_changed(const Raster *raster, Rect part, const Color *kept,
                                       Rect runs[REDDO_CHANGED_RUNS])
{
    unsigned int count = 0u;
    // the part is inside the raster, and thus its place and its sides are not negative
    const unsigned long long width = (unsigned long long)part.width;
    for (int line = 0; line < part.height; line += 1)
    {
        const Color *const row =
            &raster->pixels[((unsigned long long)(part.y + line) * raster->width) + (unsigned int)part.x];
        const Color *const before = &kept[(unsigned long long)line * width];
        if (reddo_pixels_same(row, before, part.width))
        {
            continue;
        }
        const int apart =
            (count == 0u) || ((line - (runs[count - 1u].y + runs[count - 1u].height)) >= REDDO_CHANGED_GAP);
        if (apart && (count < REDDO_CHANGED_RUNS))
        {
            runs[count] = (Rect){0, line, 0, 0};
            count += 1u;
        }
        Rect *const run = &runs[count - 1u];
        run->height = (line + 1) - run->y;
        reddo_row_widened(row, before, part.width, run);
    }
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        runs[at].x += part.x;
        runs[at].y += part.y;
    }
    return count;
}

// The pixels of the part `part` of `raster` put into `kept` in the boxes `runs`, `count` of them
static void reddo_part_kept(const Raster *raster, ReddoKept *kept, const Rect *runs, unsigned int count)
{
    const Rect part = kept->part;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        const Rect run = runs[at];
        for (int line = run.y; line < (run.y + run.height); line += 1)
        {
            // a box is inside its part, and the part is inside the raster
            memor.cpy(
                &(MemoriaCfg){.dst = &kept->pixels[((unsigned long long)(line - part.y) * (unsigned int)part.width) +
                                                   (unsigned int)(run.x - part.x)],
                              .src = &raster->pixels[((unsigned long long)line * raster->width) + (unsigned int)run.x],
                              .bytes = (unsigned long long)(unsigned int)run.width * EMBED_SIZEOF(Color)});
        }
    }
}

// The boxes of the part `part` to send, into `runs`, and the pixels of the part kept for the next frame. The answer is
// the count of the boxes. The whole part goes where `kept` has another part, or where it gets no memory
static unsigned int reddo_part_runs(const Raster *raster, ReddoKept *kept, Rect part, Rect runs[REDDO_CHANGED_RUNS])
{
    const Rect old = kept->part;
    if ((old.x == part.x) && (old.y == part.y) && (old.width == part.width) && (old.height == part.height))
    {
        const unsigned int count = reddo_part_changed(raster, part, kept->pixels, runs);
        reddo_part_kept(raster, kept, runs, count);
        return count;
    }
    runs[0] = part;
    // a part has sides above 0
    const unsigned long long pixels = (unsigned long long)(unsigned int)part.width * (unsigned int)part.height;
    if (pixels > kept->room)
    {
        reddo_kept_released(kept);
        // the pixels last from frame to frame, past this call: the persistent tier
        kept->pixels =
            (Color *)g_platform_guard->persistent_buf_alloc((embed_word)(pixels * EMBED_SIZEOF(Color)), g_reddo_owner);
        kept->room = (kept->pixels != EMBED_NULL) ? pixels : 0ULL;
    }
    kept->part = (kept->pixels != EMBED_NULL) ? part : (Rect){0, 0, 0, 0};
    reddo_part_kept(raster, kept, runs, (kept->pixels != EMBED_NULL) ? 1u : 0u);
    return 1u;
}

// The part `part` of the window drawn into the raster. A part inside the work takes the view alone, which covers the
// ground. The chrome goes over the round corners of the work, and any part past the work
// takes its ground too
static void reddo_part_painted(Reddo *reddo, Rect part)
{
    Raster *const raster = reddo->raster;
    const Rect within = EMBED_CALL(raster_one.rect_intersect, RasterOneCfg, .one = part, .other = reddo->frame.editor);
    const int inside = (within.width == part.width) && (within.height == part.height);
    raster->clip = part;
    if (!inside)
    {
        EMBED_CALL(reddo_chrome_ground, ReddoCfg, .reddo = reddo);
    }
    EMBED_CALL(window_work.draw, WorkCfg, .work_read = &reddo->work, .frame = &reddo->frame, .raster = raster,
               .palette = reddo->palette);
    if (!inside || reddo_part_cornered(reddo, part))
    {
        EMBED_CALL(reddo_chrome_parts, ReddoCfg, .reddo = reddo);
    }
    raster->clip = (Rect){0, 0, 0, 0};
}

// the part `part` of the window drawn, and its pixels that changed since `kept` sent
static void reddo_part_drawn(Reddo *reddo, ReddoKept *kept, Rect part)
{
    const Raster *const raster = reddo->raster;
    reddo_part_painted(reddo, part);
    Rect runs[REDDO_CHANGED_RUNS];
    const unsigned int count = reddo_part_runs(raster, kept, part, runs);
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        EMBED_CALL(system_raster.present_part, SystemRasterCfg, .system = reddo->system, .raster = raster,
                   .part = runs[at], .border_active = REDDO_BORDER_ACTIVE, .border_inactive = reddo->palette->line);
    }
}

// The step of a play drawn: only the parts of the window that it changes. The game gives its own (view/gameview.h). A
// skeleton changes its view, and the frame on show in the status bar. The result is 0 where the window needs a whole
// frame. A menu or a tip that is open can stand over those parts
static int reddo_played_drawn(Reddo *reddo)
{
    Rect parts[REDDO_PLAYED_PARTS] = {reddo->frame.editor, reddo->frame.status};
    if ((menus_levels() != 0u) || EMBED_CALL(window_tip_read.state, TipCfg)->displayed)
    {
        return 0;
    }
    const unsigned int count = reddo->game ? gameview_parts(&(WorkCfg){.work_read = &reddo->work,
                                                                       .frame = &reddo->frame,
                                                                       .raster = reddo->raster,
                                                                       .palette = reddo->palette,
                                                                       .rect = reddo->frame.editor},
                                                            parts)
                                           : REDDO_PLAYED_PARTS;
    if (count == REDDO_GAMEVIEW_WHOLE)
    {
        return 0;
    }
    reddo->played = 0;
    const unsigned int rate = reddo->rate.shown;
    reddo_view_counted(reddo);
    // the title shows the count of the frames, and the title is no part of the view
    reddo->owed = (rate != reddo->rate.shown) && EMBED_CALL(reddo_skeleton_sheet.setting, ReddoSkeletonEditorCfg,
                                                            .at = REDDO_SKELETON_SETTING_SHOW_FPS);
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        reddo_part_drawn(reddo, &reddo->kept[at], parts[at]);
    }
    return 1;
}

// the box of the rows that the pointer left and entered, with the box of the row `row` in it
static void reddo_row_hovered(Reddo *reddo, unsigned int row)
{
    const Rect line = gameview_row_box(
        &(WorkCfg){.work_read = &reddo->work, .frame = &reddo->frame, .rect = reddo->frame.editor}, row);
    if (line.height == 0)
    {
        return;
    }
    // each row has the sides of the Hierarchy, and thus the box grows up and down alone
    const Rect box = reddo->hovered;
    const int top = ((box.height == 0) || (line.y < box.y)) ? line.y : box.y;
    const int foot = ((box.height == 0) || ((line.y + line.height) > (box.y + box.height))) ? (line.y + line.height)
                                                                                            : (box.y + box.height);
    reddo->hovered = (Rect){line.x, top, line.width, foot - top};
}

// The rows of the Hierarchy that the pointer left and entered drawn and sent. The result is 0 where the window needs a
// whole frame, as a menu or a tip that is open can stand over the rows
static int reddo_hovered_drawn(Reddo *reddo)
{
    if ((menus_levels() != 0u) || EMBED_CALL(window_tip_read.state, TipCfg)->displayed)
    {
        return 0;
    }
    const Rect box = reddo->hovered;
    reddo->hovered = (Rect){0, 0, 0, 0};
    reddo_part_painted(reddo, box);
    EMBED_CALL(system_raster.present_part, SystemRasterCfg, .system = reddo->system, .raster = reddo->raster,
               .part = box, .border_active = REDDO_BORDER_ACTIVE, .border_inactive = reddo->palette->line);
    return 1;
}

// A command of the door run on the window thread, as the strip and the keys run it. The window then owes a frame
static int reddo_door_run(const char *command, const char *const *words, unsigned int count)
{
    const int ran =
        EMBED_CALL(reddo_command_run, ReddoCfg, .reddo = &s_reddo, .text = command, .words = words, .count = count);
    s_reddo.owed = 1;
    return ran;
}

static void reddo_framed(const ReddoCfg *args)
{
    Reddo *const reddo = args->reddo;
    if (reddo->work.open == EMBED_NULL)
    {
        return;
    }
    // Each input draws a frame, and a command must not run between two inputs of the command before it. The frame of
    // the last input takes the commands that wait
    if (!reddo_drive_waits())
    {
        (void)reach_take(&(ReachCfg){.run = reddo_door_run});
    }
    reddo_import_ticked(args);
    reddo->owed = reddo_text_refreshed() || reddo->owed;
    reddo_backup_framed(reddo);
    if (reddo->game)
    {
        // the game editor reads the game again where its texts changed, and bakes no sheet
        const int step =
            EMBED_CALL(reddo_game_editor.step, ReddoGameEditorCfg, .key = reddo->view_key, .path = reddo->path);
        reddo->owed = (step == REDDO_GAME_EDITOR_READ) || reddo->owed;
        reddo->played = (step == REDDO_GAME_EDITOR_MOVED) || reddo->played;
        reddo_scene_begun(args);
    }
    else
    {
        reddo_sheet_baked(reddo);
        reddo_export_ticked(reddo);
        EMBED_CALL(reddo_skeleton_editor.shown, ReddoSkeletonEditorCfg, .key = reddo->view_key, .root = EMBED_NULL,
                   .path = reddo->path);
        const int step = EMBED_CALL(reddo_skeleton_editor.step, ReddoSkeletonEditorCfg, .key = reddo->view_key,
                                    .now_ms = clock_milliseconds());
        reddo->owed = (step == REDDO_SKELETON_EDITOR_READ) || reddo->owed;
        reddo->played = (step == REDDO_SKELETON_EDITOR_MOVED) || reddo->played;
        reddo_animate_begun(reddo);
        reddo->owed = reddo_skeletonview_slides_stepped(clock_milliseconds()) || reddo->owed;
        // a drag in the tree goes on while its pointer stands still
        int x = 0;
        int y = 0;
        if ((reddo->held == REDDO_HELD_LEFT) && reddo_skeletonview_drag_due(&x, &y))
        {
            (void)EMBED_CALL(window_work.moved, WorkCfg, .work = &reddo->work, .frame = &reddo->frame, .x = x, .y = y);
            reddo->owed = 1;
        }
    }
    EMBED_CALL(reddo_chrome_ticked, ReddoCfg, .reddo = reddo);
    const int hovered = reddo->hovered.height != 0;
    const int drawable = (reddo->owed || reddo->stepped || reddo->played || hovered) && (reddo->frame.width != 0u) &&
                         (reddo->raster != EMBED_NULL) && (reddo->raster->pixels != EMBED_NULL);
    const int due = reddo_rate_due(
        &reddo->rate, EMBED_CALL(reddo_skeleton_size.value, ReddoSkeletonSizeCfg, .at = REDDO_SKELETON_SIZE_RATE),
        platform_clock_ns());
    // a frame before its time at Editor frame rate stays owed, and the pacer wakes the window at each refresh for it
    reddo->rate_waits = drawable && !due;
    if (drawable && due &&
        (reddo->owed || (hovered && !reddo_hovered_drawn(reddo)) || (reddo->played && !reddo_played_drawn(reddo)) ||
         (reddo->stepped && !reddo_stepped_drawn(reddo))))
    {
        reddo_drawn(reddo);
    }
    reddo_preferences_framed(args);
    EMBED_CALL(reddo_pace_told, ReddoCfg, .reddo = reddo);
    if (reddo_unsaved_framed(args))
    {
        EMBED_CALL(system_table.close, SystemCfg, .system = reddo->system);
    }
}

static void reddo_animate_begun(Reddo *reddo)
{
    if (reddo->animate_waits == 0)
    {
        return;
    }
    EMBED_CALL(reddo_skeleton_editor.view, ReddoSkeletonEditorCfg, .key = EMBED_NULL, .shown_out = &reddo->shown);
    // the first bake gives the animations, and the first of them is then the active one
    if ((reddo->shown.head != EMBED_NULL) && (reddo->shown.head->puts != 0ULL))
    {
        EMBED_CALL(reddo_skeleton_editor.moded, ReddoSkeletonEditorCfg, .mode = REDDO_SKELETON_EDITOR_ANIMATE);
        reddo->animate_waits = 0;
        reddo->owed = 1;
    }
}

// The window closed where the view closed. The answer is 1 where it closes
static int reddo_closed(Reddo *reddo)
{
    if (EMBED_CALL(window_work.is_open, WorkCfg, .work_read = &reddo->work))
    {
        return 0;
    }
    EMBED_CALL(system_table.close, SystemCfg, .system = reddo->system);
    return 1;
}

// The presses in a row counted at the press `input`. A press of the button of the last one counts up within the time of
// a double press and near its place. Each other press counts 1. The count copies the one of tab
// (ui/gui/src/window_internal.h)
static void reddo_clicks_counted(Reddo *reddo, const Input *input)
{
    const unsigned long long now_ms = clock_milliseconds();
    const int adjacent = ((input->x - reddo->clicked_x) <= REDDO_CLICK_ADJACENT) &&
                         ((reddo->clicked_x - input->x) <= REDDO_CLICK_ADJACENT) &&
                         ((input->y - reddo->clicked_y) <= REDDO_CLICK_ADJACENT) &&
                         ((reddo->clicked_y - input->y) <= REDDO_CLICK_ADJACENT);
    const int again = adjacent && (input->button == reddo->clicked_button);
    reddo->clicks = ((now_ms <= reddo->double_click_deadline_ms) && again) ? (reddo->clicks + 1u) : 1u;
    reddo->clicked_button = input->button;
    reddo->double_click_deadline_ms = now_ms + REDDO_DOUBLE_CLICK_MS;
    reddo->clicked_x = input->x;
    reddo->clicked_y = input->y;
}

static void reddo_right_pressed(const ReddoCfg *args)
{
    Reddo *const reddo = args->reddo;
    const Input *const input = args->input;
    const unsigned int index = EMBED_CALL(window_work.hit, WorkCfg, .work_read = &reddo->work, .frame = &reddo->frame,
                                          .x = input->x, .y = input->y);
    const unsigned int answer =
        EMBED_CALL(window_work.right_press, WorkCfg, .work = &reddo->work, .frame = &reddo->frame, .index = index,
                   .x = input->x, .y = input->y, .mods = input->mods, .clicks = 1u);
    reddo->held = (answer != WORK_PASSED) ? REDDO_HELD_RIGHT : REDDO_HELD_NONE;
    if (answer == WORK_PASSED)
    {
        reddo_menus_popped(args);
    }
}

// A press of the right or the middle button, where the view takes it, holds the view until the release of it. A press
// of the left button on the view holds it until the release. Each move while it holds goes to the view
static void reddo_pressed(Reddo *reddo, const Input *input)
{
    const unsigned int index = EMBED_CALL(window_work.hit, WorkCfg, .work_read = &reddo->work, .frame = &reddo->frame,
                                          .x = input->x, .y = input->y);
    // a right press in a drag of the left button goes to the view, and the left button keeps its hold
    if ((reddo->held == REDDO_HELD_LEFT) && (input->button == BUTTON_RIGHT) && !reddo->game &&
        reddo_skeletonview_drag_held())
    {
        (void)EMBED_CALL(window_work.right_press, WorkCfg, .work = &reddo->work, .frame = &reddo->frame, .index = index,
                         .x = input->x, .y = input->y, .mods = input->mods, .clicks = 1u);
        return;
    }
    if (reddo->held != REDDO_HELD_NONE)
    {
        return;
    }
    if (input->button == BUTTON_RIGHT)
    {
        EMBED_CALL(reddo_right_pressed, ReddoCfg, .reddo = reddo, .input = input);
        return;
    }
    if (input->button == BUTTON_MIDDLE)
    {
        reddo_clicks_counted(reddo, input);
        const unsigned int answer =
            EMBED_CALL(window_work.middle_press, WorkCfg, .work = &reddo->work, .frame = &reddo->frame, .index = index,
                       .x = input->x, .y = input->y, .mods = input->mods, .clicks = reddo->clicks);
        reddo->held = (answer != WORK_PASSED) ? REDDO_HELD_MIDDLE : REDDO_HELD_NONE;
        return;
    }
    if ((input->button != BUTTON_LEFT) || (index == WORK_OUTSIDE))
    {
        return;
    }
    reddo_clicks_counted(reddo, input);
    (void)EMBED_CALL(window_work.press, WorkCfg, .work = &reddo->work, .frame = &reddo->frame, .index = index,
                     .x = input->x, .y = input->y, .mods = input->mods, .clicks = reddo->clicks);
    reddo->held = REDDO_HELD_LEFT;
}

static void reddo_released(const ReddoCfg *args)
{
    Reddo *const reddo = args->reddo;
    const Input *const input = args->input;
    const unsigned int other = (input->button == BUTTON_RIGHT) ? REDDO_HELD_RIGHT : REDDO_HELD_MIDDLE;
    const unsigned int held = (input->button == BUTTON_LEFT) ? REDDO_HELD_LEFT : other;
    if (reddo->held != held)
    {
        return;
    }
    EMBED_CALL(window_work.released, WorkCfg, .work = &reddo->work, .frame = &reddo->frame, .x = input->x,
               .y = input->y);
    reddo_preferences_panels_saved();
    reddo_preferences_play_saved();
    reddo->held = REDDO_HELD_NONE;
    if (input->button == BUTTON_RIGHT)
    {
        reddo_menus_popped(args);
    }
}

// A key that the view passes runs the command of its item in the catalog of reddo, as the keys of tab do
// (window.c)
static void reddo_key_passed(Reddo *reddo, const char *name)
{
    CommandLineItem item;
    if (menus_keyed(&(MenusCfg){.name = name, .item = &item}))
    {
        (void)EMBED_CALL(reddo_command_run, ReddoCfg, .reddo = reddo, .text = item.command, .asking = 1);
    }
}

void reddo_pointer_sent(const ReddoCfg *args)
{
    Reddo *const reddo = args->reddo;
    // the pointer is over one window at a time: that of the unsaved changes or Preferences while its own shows, and
    // else the main window
    System *asking = EMBED_NULL;
    Pointer *const asked = reddo_unsaved_pointed(&asking);
    const int preferring = (reddo->preferences_system != EMBED_NULL) && reddo->preferences_view.pointer.shown;
    Pointer *const under = preferring ? &reddo->preferences_view.pointer : &reddo->pointer;
    Pointer *const pointer = (asked != EMBED_NULL) ? asked : under;
    System *const below = preferring ? reddo->preferences_system : reddo->system;
    System *const system = (asked != EMBED_NULL) ? asking : below;
    const int behind = preferring ? reddo->preferences_view.preferences.scale : reddo->frame.scale;
    const int scale = (asked != EMBED_NULL) ? reddo->system_scale : behind;
    const Rect part = EMBED_CALL(window_pointer_read.rect, PointerReadCfg, .pointer_read = pointer, .scale = scale);
    const int shown = pointer->shown && (part.width > 0) && (part.height > 0);
    if (!shown)
    {
        if (reddo->pointer_shown_sent)
        {
            EMBED_CALL(window_system_pointer.put, SystemPointerCfg, .at = 0u, .system_read = system, .shown = 0);
            reddo->pointer_shown_sent = 0;
        }
        return;
    }
    // The picture bakes the sheet where the scale or a pointer color changed. Then the count of bakes tells a new
    // picture from the one on the surface
    const Color *const picture = EMBED_CALL(pointer_raster.picture, PointerRasterCfg, .pointer = pointer,
                                            .palette = reddo->palette, .scale = scale);
    const int pictured = (reddo->pointer_sent == pointer) && (reddo->pointer_shape_sent == pointer->shape) &&
                         (reddo->pointer_bakes_sent == pointer->sheet.bakes) && (reddo->pointer_scale_sent == scale);
    // a picture's sides are a few dozen pixels, not negative
    EMBED_CALL(window_system_pointer.put, SystemPointerCfg, .at = 0u, .system_read = system,
               .picture = pictured ? EMBED_NULL : picture, .width = (unsigned int)part.width,
               .height = (unsigned int)part.height, .x = part.x, .y = part.y, .shown = 1);
    reddo->pointer_sent = pointer;
    reddo->pointer_shape_sent = pointer->shape;
    reddo->pointer_bakes_sent = pointer->sheet.bakes;
    reddo->pointer_scale_sent = scale;
    reddo->pointer_shown_sent = 1;
}

// Whether `input` is a move that draws no frame of its own. With no button down, the view and the chrome say where a
// move changes a part of the picture. A frame of the whole window takes longer than a mouse takes between two moves. An
// open menu lights its rows, and thus each move there draws
static int reddo_move_quiet(const Reddo *reddo, const Input *input)
{
    return (input->type == INPUT_MOVED) && (reddo->held == REDDO_HELD_NONE) && (menus_levels() == 0u) &&
           !reddo_unsaved_displayed();
}

// An input of the window: to the chrome, then to the skeleton view where the chrome does not take it. Then the frame
// drawn again, where the window owes one. A move goes to the chrome and to the view that holds the pointer. A press or
// a key takes the tip away
static void reddo_input(const EachInputCfg *args)
{
    // Explicit cast reads the context as the state that the open gave
    Reddo *const reddo = (Reddo *)args->context;
    const Input *const input = args->input;
    // The system can give the focus while it makes the window, before reddo has the window and its view. A leave of the
    // system does not take away a pointer that the door drives
    if ((reddo->system == EMBED_NULL) || ((input->type == INPUT_LEFT) && window_hands.state()->own))
    {
        return;
    }
    if (reddo_unsaved_displayed() && ((input->type == INPUT_DOWN) || (input->type == INPUT_WHEEL) ||
                                      (input->type == INPUT_KEY) || (input->type == INPUT_TEXT)))
    {
        if (input->type == INPUT_KEY)
        {
            EMBED_CALL(reddo_unsaved_keyed, ReddoCfg, .reddo = reddo, .text = input->name);
        }
        EMBED_CALL(reddo_framed, ReddoCfg, .reddo = reddo);
        return;
    }
    reddo->owed = !reddo_move_quiet(reddo, input) || reddo->owed;
    // the pointer follows each move, press, release and wheel, and goes off the window as the pointer leaves
    if ((input->type == INPUT_MOVED) || (input->type == INPUT_DOWN) || (input->type == INPUT_UP) ||
        (input->type == INPUT_WHEEL) || (input->type == INPUT_LEFT))
    {
        (void)EMBED_CALL(reddo_chrome_pointed, ReddoCfg, .reddo = reddo,
                         .input = (input->type == INPUT_LEFT) ? EMBED_NULL : input);
        EMBED_CALL(reddo_pointer_sent, ReddoCfg, .reddo = reddo);
    }
    // F1 shows the tip with no rest, as in Spine. A press or another key takes the tip away, as in tab
    // (ui/gui/src/window.c)
    const int asks = (input->type == INPUT_KEY) && (EMBED_CALL(window_tip_read.state, TipCfg)->label != EMBED_NULL) &&
                     EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = input->name, .other = "F1", .cap = 8ULL);
    if (asks)
    {
        (void)EMBED_CALL(tip_time.tick, TipCfg, .at_once = 1, .time_ms = clock_milliseconds());
    }
    else if ((input->type == INPUT_DOWN) || (input->type == INPUT_KEY))
    {
        EMBED_CALL(reddo_chrome_tip_cleared, ReddoCfg, .reddo = reddo);
    }
    if (input->type == INPUT_DOWN)
    {
        const int taken = (reddo->held == REDDO_HELD_NONE) &&
                          (EMBED_CALL(reddo_menus_pressed, ReddoCfg, .reddo = reddo, .input = input) ||
                           EMBED_CALL(reddo_chrome_pressed, ReddoCfg, .reddo = reddo, .input = input));
        if (!taken)
        {
            reddo_pressed(reddo, input);
        }
    }
    else if (input->type == INPUT_UP)
    {
        EMBED_CALL(reddo_chrome_released, ReddoCfg, .reddo = reddo, .input = input);
        EMBED_CALL(reddo_released, ReddoCfg, .reddo = reddo, .input = input);
    }
    else if (input->type == INPUT_MOVED)
    {
        EMBED_CALL(reddo_chrome_moved, ReddoCfg, .reddo = reddo, .input = input);
        if (reddo->held != REDDO_HELD_NONE)
        {
            (void)EMBED_CALL(window_work.moved, WorkCfg, .work = &reddo->work, .frame = &reddo->frame, .x = input->x,
                             .y = input->y, .mods = input->mods);
        }
        else
        {
            EMBED_CALL(reddo_menus_moved, ReddoCfg, .reddo = reddo, .input = input);
            const unsigned int row = gameview_tree_row_pointed();
            EMBED_CALL(window_work.pointed, WorkCfg, .work = &reddo->work, .frame = &reddo->frame, .x = input->x,
                       .y = input->y, .mods = input->mods);
            // the game editor lights a row of the Hierarchy alone
            if (reddo->game && (gameview_tree_row_pointed() != row))
            {
                reddo_row_hovered(reddo, row);
                reddo_row_hovered(reddo, gameview_tree_row_pointed());
            }
            reddo->owed = (!reddo->game && reddo_skeletonview_changed(&reddo->shown)) || reddo->owed;
        }
    }
    else if (input->type == INPUT_LEFT)
    {
        EMBED_CALL(reddo_chrome_moved, ReddoCfg, .reddo = reddo, .input = EMBED_NULL);
        // a place off the window is on no part of the view
        EMBED_CALL(window_work.pointed, WorkCfg, .work = &reddo->work, .frame = &reddo->frame, .x = -1, .y = -1);
    }
    else if (input->type == INPUT_WHEEL)
    {
        if (!EMBED_CALL(reddo_menus_wheeled, ReddoCfg, .reddo = reddo, .input = input))
        {
            (void)EMBED_CALL(window_work.wheel, WorkCfg, .work = &reddo->work, .frame = &reddo->frame, .x = input->x,
                             .y = input->y, .rows = input->rows, .mods = input->mods);
        }
    }
    else if (input->type == INPUT_KEY)
    {
        reddo->text_taken = 0;
        const int answer =
            EMBED_CALL(reddo_menus_keyed, ReddoCfg, .reddo = reddo, .text = input->name) ||
            EMBED_CALL(reddo_hotkey_keyed, ReddoCfg, .reddo = reddo, .text = input->name) ||
            EMBED_CALL(window_work.key, WorkCfg, .work = &reddo->work, .frame = &reddo->frame, .name = input->name);
        if (answer == 0)
        {
            reddo_key_passed(reddo, input->name);
        }
    }
    else if (input->type == INPUT_TEXT)
    {
        // the text of a key that an open menu takes is not a text of the view
        const int taken = reddo->text_taken;
        reddo->text_taken = 0;
        if ((menus_levels() == 0u) && !taken)
        {
            (void)EMBED_CALL(window_work.text, WorkCfg, .work = &reddo->work, .frame = &reddo->frame,
                             .text = input->text, .length = input->size);
        }
    }
    else if (input->type == INPUT_FOCUS)
    {
        // the focus is on the main window, and not on Preferences
        reddo->preferences_view.preferences.focused = 0;
        // another program can change the files, and so the Project lists its folders again, as the Unity editor does
        EMBED_CALL(reddo_project.stale, ReddoProjectCfg, .open = 0);
        reddo->preferences_view.pending = 1;
    }
    else if (!reddo->game || (menus_levels() != 0u) ||
             !EMBED_CALL(gameview_play.given, GameviewPlayCfg, .input = input))
    {
        // the next press in the viewport reads the keys that are down, and Alt alone can change the frame before it
        if (!reddo_skeletonview_camera_given(input))
        {
            return;
        }
    }
    if (!reddo_closed(reddo))
    {
        EMBED_CALL(reddo_framed, ReddoCfg, .reddo = reddo);
    }
}

// A wake from the reader or the pacer. The window closes where the link ended, else reddo draws the frame. The frame
// takes the commands of the door, and the inputs that they gave go to the window after it. An input can close the
// window
static void reddo_woken(void *context)
{
    Reddo *const reddo = (Reddo *)context;
    if (reddo_closed(reddo))
    {
        return;
    }
    EMBED_CALL(reddo_framed, ReddoCfg, .reddo = reddo);
    window_hands.glide();
    Input driven;
    while (EMBED_CALL(window_work.is_open, WorkCfg, .work_read = &reddo->work) && reddo_drive_next(&driven))
    {
        reddo_input(&(EachInputCfg){.context = reddo, .input = &driven});
    }
    EMBED_CALL(reddo_pace_told, ReddoCfg, .reddo = reddo);
}

// The client sized: the rasters, the chrome and the frame take the size, in the order of tab (ui/gui/src/window.c). A
// size that they do not take keeps the size that the window has. Then the frame drawn
static void reddo_sized(const EachWidthHeightScaleCfg *args)
{
    // Explicit cast reads the context as the state that the open gave
    Reddo *const reddo = (Reddo *)args->context;
    (void)EMBED_CALL(reddo_chrome_sized, ReddoCfg, .reddo = reddo, .width = args->width, .height = args->height,
                     .scale = args->scale);
    // the window has no picture at its new size, and thus the next frame waits for no rate
    reddo->rate.drawn_ns = 0ULL;
    // a new scale bakes the pointer again at that scale
    EMBED_CALL(reddo_pointer_sent, ReddoCfg, .reddo = reddo);
    EMBED_CALL(reddo_framed, ReddoCfg, .reddo = reddo);
}

// The system asks the window to close. A file with unsaved changes asks the question of Spine first (reddo_unsaved.c),
// and else reddo ends
static void reddo_closing(void *context)
{
    // Explicit cast reads the context as the state that the open gave
    Reddo *const reddo = (Reddo *)context;
    if (EMBED_CALL(reddo_unsaved_asked, ReddoCfg, .reddo = reddo))
    {
        EMBED_CALL(reddo_framed, ReddoCfg, .reddo = reddo);
        return;
    }
    EMBED_CALL(system_table.close, SystemCfg, .system = reddo->system);
}

// The place of the pointer on the window: the sizes, the controls, the caption and the client, as the chrome lays them.
// The system asks on the thread of the window
static unsigned int reddo_hit(const EachInputCfg *args)
{
    // Explicit cast reads the context as the state that the open gave
    return EMBED_CALL(reddo_chrome_hit, ReddoCfg, .reddo = (Reddo *)args->context, .input = args->input);
}

// the window gone off the screen or back on it: the lattice's clock stands still while it is off
static void reddo_displayed(const CallbackCfgEachDisplayedCfg *args)
{
    // Explicit cast reads the context as the state that the open gave
    Reddo *const reddo = (Reddo *)args->context;
    EMBED_CALL(window_chrome.shown, WindowChromeCfg, .chrome = &reddo->chrome, .on = args->displayed,
               .time_ms = clock_milliseconds());
    reddo->owed = 1;
    EMBED_CALL(reddo_framed, ReddoCfg, .reddo = reddo);
}

// a change of the system's wish for less motion: the claim, the mark and the lattice take it
static void reddo_motion(void *context)
{
    // Explicit cast reads the context as the state that the open gave
    Reddo *const reddo = (Reddo *)context;
    reddo->chrome.motion_system =
        EMBED_CALL(window_system_position.motion_reduce, SystemPositionCfg, .system_read = reddo->system);
    EMBED_CALL(window_chrome.motion, WindowChromeCfg, .chrome = &reddo->chrome, .frame = &reddo->frame,
               .palette = reddo->palette, .menubar = &reddo->menubar, .time_ms = clock_milliseconds());
    reddo->owed = 1;
    EMBED_CALL(reddo_framed, ReddoCfg, .reddo = reddo);
}

static const SystemEvents s_reddo_events = {
    .sized = reddo_sized,
    .input = reddo_input,
    .woken = reddo_woken,
    .closing = reddo_closing,
    .hit = reddo_hit,
    .displayed = reddo_displayed,
    .motion = reddo_motion,
};

// The chrome of reddo, on the thread of the window. Reddo holds one WindowChrome, as tab does, and makes the
// calls of tab in the order of tab (ui/gui/src/window.c and thread.c). The frame holds
// one view alone, with no tools in the bar. The bar, the strip and the status bar always show, as in the Unity editor.
// The menu bar stands in the bar, and the toolbar in the row under it.
//
// The strip holds the tools of the editor of the file. Each tool runs its command of the menus, as a key
// or the door runs it.
//
// A rest on a tool shows the label of its command in a tip at the right of the tool. A rest on a control or on the mark
// shows its name in a tip over it. The status bar shows the active animation and its frame.
// The last row of the Console shows at its left, and a press on it shows the Console

// The items of the status bar, from the right: the frame on show, then the active animation
#define REDDO_ITEM_FRAME 0u
#define REDDO_ITEM_ANIMATION 1u
#define REDDO_ITEMS 2u

// the commands of the menu of reddo that step the undo of the view
#define REDDO_COMMAND_UNDO "undo"
#define REDDO_COMMAND_REDO "redo"
// the command that opens the folder of the backups
#define REDDO_COMMAND_BACKUPS "reddo-backups"

static const WindowStatusItem s_reddo_items[REDDO_ITEMS] = {
    {"reddo.frame", WINDOW_STATUS_ITEM_HOST},
    {"reddo.animation", WINDOW_STATUS_ITEM_HOST},
};

// The end of a paint of the lattice wakes the window, until reddo ends. The grounds' thread calls it
static void reddo_ground_painted(void)
{
    if (EMBED_CALL(embed_atomic_word_table.load, EmbedAtomicWordLoadCfg, .word = &s_reddo.ended) == 0u)
    {
        EMBED_CALL(system_table.wake, SystemCfg, .system = s_reddo.system);
    }
}

// The text of the item `item`: the active animation's name, or its frame on show and its count of frames. An item is
// empty in setup mode and where no animation is active
static void reddo_item_text(const WindowStatusbarCfg *args)
{
    const ReddoSkeletonEditorShown *const shown = &s_reddo.shown;
    VerbaLinea line = mmgr_line_over(args->text, args->size);
    if ((shown->mode == REDDO_SKELETON_EDITOR_ANIMATE) && (shown->span != EMBED_NULL))
    {
        if (args->item == REDDO_ITEM_ANIMATION)
        {
            // the bar has one color, and it shows the name with no color tags
            SkeletonviewNameRuns runs;
            reddo_skeletonview_name_read(
                shown->span->name,
                EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = shown->span->name, .cap = REDDO2D_CHAIN_BYTES),
                s_reddo.palette->text, &runs);
            for (unsigned int at = 0u; at < runs.count; at += 1u)
            {
                (void)mmgr_line_put_n(&line, runs.run[at].text, runs.run[at].length);
            }
        }
        else
        {
            mmgr_line_decimal(&line, shown->at, 1u);
            mmgr_line_ch(&line, '/');
            mmgr_line_decimal(&line, shown->span->frames, 1u);
        }
    }
    (void)mmgr_line_finish(&line);
}

// the tools whose panes the strip shows, as reddo_tools_lit gives them
static SidePanes s_reddo_panes;

static int reddo_chrome_begun(const ReddoCfg *args)
{
    Reddo *const reddo = args->reddo;
    const ReddoToolSet *const set = EMBED_CALL(reddo_tool_set, ReddoReadCfg, .reddo = args->reddo);
    window_hands.begin();
    // the lights placed over the largest monitor, once: a size of the window moves no light
    EMBED_CALL(lights_table.display, LightsCfg, .width = reddo->monitor_width, .height = reddo->monitor_height);
    reddo->raster = EMBED_CALL(frame_buffer_framebuffer.raster, FramebufferCfg, .at = 0u);
    if (!EMBED_CALL(window_chrome.begin, WindowChromeCfg, .chrome = &reddo->chrome, .tools = set->tools,
                    .tools_count = set->count, .panes = &s_reddo_panes, .time_ms = clock_milliseconds()))
    {
        return 0;
    }
    // each tool docks where its window is, as the settings of tab start
    for (unsigned int at = 0u; at < set->count; at += 1u)
    {
        EMBED_CALL(window_side_menu.dock_set, SideMenuCfg, .side_menu = &reddo->chrome.side_menu, .at = at,
                   .dock = TOOL_DOCK_OWN);
    }
    // the claim takes no edge: the bar, the strip and the status bar stay, as in the Unity editor
    reddo->chrome.autohide_wanted = 0;
    reddo->chrome.strip_edge = 0;
    reddo->frame.single_view = 1;
    // the row of the toolbar stands under the titles from the first size on
    reddo->frame.tool_row_shown = 1;
    EMBED_CALL(reddo_toolbar_moved, ReddoCfg, .reddo = reddo);
    reddo->frame.top_menu_tools_count = 0u;
    EMBED_CALL(window_menubar.init, WindowMenubarCfg, .menubar = &reddo->menubar);
    EMBED_CALL(window_tip.init, TipCfg);
    EMBED_CALL(window_pointer.init, PointerCfg, .pointer = &reddo->pointer);
    // no shape is POINTER_SHAPES. Thus the first send carries the picture
    reddo->pointer_shape_sent = POINTER_SHAPES;
    reddo->pointer_shown_sent = 0;
    reddo->pointer_sent = EMBED_NULL;
    window_ground_waking(reddo_ground_painted);
    menus_answers(&(MenusOpenCfg){.disabled = reddo_item_disabled, .fill = reddo_recent_filled});
    return reddo_preferences_begun(args);
}

static void reddo_chrome_ended(const ReddoCfg *args)
{
    Reddo *const reddo = args->reddo;
    // no paint wakes the window as the chrome lets its rasters go
    window_ground_waking(EMBED_NULL);
    reddo_preferences_ended(args);
    EMBED_CALL(window_chrome.end, WindowChromeCfg, .chrome = &reddo->chrome, .time_ms = clock_milliseconds());
    for (unsigned int at = 0u; at < REDDO_PLAYED_PARTS; at += 1u)
    {
        reddo_kept_released(&reddo->kept[at]);
    }
    EMBED_CALL(framebuffer_rings.free, FramebufferRingsCfg);
    reddo->raster = EMBED_NULL;
}

int reddo_chrome_sized(const ReddoCfg *args)
{
    Reddo *const reddo = args->reddo;
    const int system_scale = (args->scale > 0) ? args->scale : SCALE_ONE;
    // the frame takes the scale of the system times the zoom of Preferences
    const int scale = EMBED_CALL(window_preferences_view.scale, WindowPreferencesViewCfg,
                                 .view_read = &reddo->preferences_view, .system_scale = system_scale);
    // Every take of the size comes first, and nothing of the window changes before them. A size past the capacity of
    // the rasters, or a take that the block refuses, keeps the size that the window has
    if (!EMBED_CALL(frame_buffer_framebuffer.ready, FramebufferCfg) &&
        !EMBED_CALL(block_framebuffer.init, BlockFramebufferCfg, .width = args->width, .height = args->height))
    {
        return 0;
    }
    if (!EMBED_CALL(frame_buffer_framebuffer.fits, FramebufferCfg, .width = args->width, .height = args->height))
    {
        return 0;
    }
    if (!EMBED_CALL(window_chrome.taken, WindowChromeCfg, .chrome = &reddo->chrome, .width = args->width,
                    .height = args->height))
    {
        return 0;
    }
    EMBED_CALL(reddo_menus_closed, ReddoCfg, .reddo = reddo);
    reddo->system_scale = system_scale;
    (void)EMBED_CALL(block_framebuffer.fit, BlockFramebufferCfg, .width = args->width, .height = args->height);
    (void)EMBED_CALL(
        window_chrome.resized, WindowChromeCfg, .chrome = &reddo->chrome, .frame = &reddo->frame,
        .ground = EMBED_CALL(frame_buffer_framebuffer.raster, FramebufferCfg, .at = FRAMEBUFFER_BACKGROUND),
        .ground_next = EMBED_CALL(frame_buffer_framebuffer.raster, FramebufferCfg, .at = FRAMEBUFFER_BACKGROUND_NEXT),
        .palette = reddo->palette, .menubar = &reddo->menubar, .width = args->width, .height = args->height,
        .scale = scale, .time_ms = clock_milliseconds());
    // the claim follows its switch, which is off
    (void)EMBED_CALL(window_chrome.claim, WindowChromeCfg, .chrome = &reddo->chrome, .frame = &reddo->frame,
                     .palette = reddo->palette, .menubar = &reddo->menubar, .on = 1, .time_ms = clock_milliseconds());
    EMBED_CALL(reddo_menus_laid, ReddoReadCfg, .reddo = reddo);
    reddo->owed = 1;
    return 1;
}

static unsigned int reddo_chrome_hit(const ReddoCfg *args)
{
    const Reddo *const reddo = args->reddo;
    Rect client[REDDO_HIT_CLIENTS];
    ViewHits hits = {.client = client,
                     .clients =
                         EMBED_CALL(reddo_menus_clients, ReddoReadCfg, .reddo = args->reddo, .rects_out = client)};
    // the row of the toolbar is the client's too, as in tab
    client[hits.clients] = reddo->frame.tool_row;
    hits.clients += 1u;
    const unsigned long long now_ms = clock_milliseconds();
    EMBED_CALL(window_chrome.hits, WindowChromeCfg, .chrome_read = &reddo->chrome, .frame_read = &reddo->frame,
               .hits = &hits, .mark = EMBED_CALL(window_bar_mark.rect, BarMarkCfg, .frame = &reddo->frame),
               .time_ms = now_ms);
    return EMBED_CALL(window_chrome.hit_of, WindowChromeCfg, .hits_read = &hits, .x = args->input->x,
                      .y = args->input->y);
}

// What the status bar shows: the name of the file, the last row of the Console and the items of reddo
static WindowStatus reddo_status(const Reddo *reddo)
{
    const ReddoConsoleRow *row = EMBED_NULL;
    const unsigned int last = EMBED_CALL(reddo_console.last, ReddoConsoleCfg, .at = 0u);
    const int filled = EMBED_CALL(reddo_console.row, ReddoConsoleCfg, .at = last, .row_out = &row);
    return (WindowStatus){.path = reddo->relative,
                          .indent_tabs = -1,
                          .notice = filled ? row->text : EMBED_NULL,
                          .notice_failed = filled && (row->type == REDDO_CONSOLE_ERROR),
                          .notice_alone = 1,
                          .items = s_reddo_items,
                          .items_count = REDDO_ITEMS,
                          .item_text = reddo_item_text};
}

// 1 where the place of `input` is on the row of the Console in the status bar
static int reddo_status_noticed(Reddo *reddo, const Input *input)
{
    const WindowStatus status = reddo_status(reddo);
    return EMBED_CALL(window_statusbar_x.hit, WindowStatusbarXCfg, .status = &status, .frame = &reddo->frame,
                      .x = input->x, .y = input->y) == WINDOW_HIT_STATUS_NOTICE;
}

// The shape of the pointer over the view: a resize shape on a space between two panels and through its drag. A pane of
// the view that covers the space keeps the arrow
static unsigned int reddo_panel_shape(Reddo *reddo, const Input *input)
{
    const unsigned int shape = EMBED_CALL(reddo_view_panels.pointed, ReddoViewPanelsCfg, .x = input->x, .y = input->y);
    if ((shape == POINTER_ARROW) || (reddo->held != REDDO_HELD_NONE))
    {
        return shape;
    }
    const unsigned int index = EMBED_CALL(window_work.hit, WorkCfg, .work_read = &reddo->work, .frame = &reddo->frame,
                                          .x = input->x, .y = input->y);
    return ((index >= REDDO_PANEL_SPACES) && (index < REDDO_PANEL_SPACES + REDDO_PANEL_SIZED)) ? shape : POINTER_ARROW;
}

static int reddo_chrome_pointed(const ReddoCfg *args)
{
    Reddo *const reddo = args->reddo;
    const Input *const input = args->input;
    if (input == EMBED_NULL)
    {
        return EMBED_CALL(pointer_place_table.place, PointerPlaceCfg, .pointer = &reddo->pointer, .x = reddo->pointer.x,
                          .y = reddo->pointer.y, .shape = reddo->pointer.shape, .shown = 0);
    }
    // over an open menu and over a title the pointer is the arrow, whatever is under the menu
    if (EMBED_CALL(reddo_menus_holds, ReddoReadCfg, .reddo = reddo, .input = input))
    {
        return EMBED_CALL(pointer_place_table.place, PointerPlaceCfg, .pointer = &reddo->pointer, .x = input->x,
                          .y = input->y, .shape = POINTER_ARROW, .shown = 1);
    }
    if (EMBED_CALL(reddo_toolbar_holds, ReddoReadCfg, .reddo = args->reddo, .input = args->input))
    {
        return EMBED_CALL(pointer_place_table.place, PointerPlaceCfg, .pointer = &reddo->pointer, .x = input->x,
                          .y = input->y, .shape = POINTER_HAND, .shown = 1);
    }
    unsigned int shape = EMBED_CALL(window_chrome.pointer_shape, WindowChromeCfg, .hit = reddo_chrome_hit(args));
    unsigned int at = 0u;
    if (shape == POINTER_SHAPES)
    {
        shape = EMBED_CALL(side_menu_frame.hit, SideMenuFrameCfg, .side_menu_read = &reddo->chrome.side_menu,
                           .frame = &reddo->frame, .x = input->x, .y = input->y, .at_pointer = &at) ||
                        reddo_status_noticed(reddo, input)
                    ? POINTER_HAND
                    : reddo_panel_shape(reddo, input);
    }
    return EMBED_CALL(pointer_place_table.place, PointerPlaceCfg, .pointer = &reddo->pointer, .x = input->x,
                      .y = input->y, .shape = shape, .shown = 1);
}

static int reddo_chrome_pressed(const ReddoCfg *args)
{
    Reddo *const reddo = args->reddo;
    const Input *const input = args->input;
    // a press in the top band while the claim keeps the bar away shows the bar at once
    if (EMBED_CALL(window_chrome.top_band, WindowChromeCfg, .chrome = &reddo->chrome, .frame = &reddo->frame,
                   .palette = reddo->palette, .menubar = &reddo->menubar, .x = input->x, .y = input->y,
                   .time_ms = clock_milliseconds()))
    {
        reddo->owed = 1;
        return 1;
    }
    if (reddo_toolbar_pressed(args))
    {
        reddo->owed = 1;
        return 1;
    }
    const unsigned int hit = reddo_chrome_hit(args);
    // the control's bead flattens with the press, and the system acts on it at the release
    (void)EMBED_CALL(window_chrome.press, WindowChromeCfg, .chrome = &reddo->chrome, .frame_read = &reddo->frame,
                     .hit = hit, .x = input->x, .y = input->y, .time_ms = clock_milliseconds());
    if (hit != HIT_CLIENT)
    {
        reddo->owed = 1;
        return 1;
    }
    // a press on the row of the Console shows the Console, as in the Unity editor
    if ((input->button == BUTTON_LEFT) && reddo_status_noticed(reddo, input))
    {
        return EMBED_CALL(reddo_command_run, ReddoCfg, .reddo = reddo, .text = REDDO_COMMAND_CONSOLE);
    }
    unsigned int at = 0u;
    if ((input->button != BUTTON_LEFT) ||
        !EMBED_CALL(side_menu_frame.hit, SideMenuFrameCfg, .side_menu_read = &reddo->chrome.side_menu,
                    .frame = &reddo->frame, .x = input->x, .y = input->y, .at_pointer = &at))
    {
        return 0;
    }
    // the tools are fewer than an int counts
    EMBED_CALL(window_chrome.tool_press, WindowChromeCfg, .chrome = &reddo->chrome, .frame_read = &reddo->frame,
               .at = (int)at, .time_ms = clock_milliseconds());
    const ReddoToolSet *const set = EMBED_CALL(reddo_tool_set, ReddoReadCfg, .reddo = args->reddo);
    if (at < set->count)
    {
        (void)EMBED_CALL(reddo_command_run, ReddoCfg, .reddo = reddo, .text = set->tools[at].command);
    }
    reddo->owed = 1;
    return 1;
}

// The undo or the redo that `name` names, sent to the view as a key, as the keys of tab send it (window.c). 1, or
// 0 with the reason said
static int reddo_view_stepped(Reddo *reddo, const char *name)
{
    char reason[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    if (!EMBED_CALL(skeleton_text_stepped, ReddoTextCfg, .key = reddo->view_key, .name = name, .err_msg = &why))
    {
        (void)mmgr_line_finish(&why);
        return EMBED_CALL(reddo_refused, ReddoCfg, .reddo = reddo, .text = reason) == 0;
    }
    return 1;
}

// the refusal of a backup said, where `written` is 0
static void reddo_backup_told(Reddo *reddo, int written)
{
    if (!written)
    {
        (void)EMBED_CALL(reddo_refused, ReddoCfg, .reddo = reddo,
                         .text = command_line_message("reddo.backup-not-written"));
    }
}

static void reddo_backup_framed(Reddo *reddo)
{
    reddo_backup_told(reddo, EMBED_CALL(reddo_backup.ticked, ReddoBackupCfg, .backup = &reddo->backup,
                                        .key = reddo->view_key, .path = reddo->path, .now_ms = clock_milliseconds(),
                                        .minutes = EMBED_CALL(reddo_skeleton_size.value, ReddoSkeletonSizeCfg,
                                                              .at = REDDO_SKELETON_SIZE_BACKUP)));
}

// The folder of the backups opened in the file manager of the system, made where it is not there. 1, or 0 with the
// reason said
static int reddo_backups_opened(Reddo *reddo)
{
    char folder[PATH_MAX_LEN];
    char reason[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    if (!EMBED_CALL(reddo_backup.folder, ReddoBackupCfg, .folder_out = folder) || !platform_folders_made(folder, 0755u))
    {
        reddo_backup_told(reddo, 0);
        return 0;
    }
    if (!reddo_export_opened(folder, &why))
    {
        (void)mmgr_line_finish(&why);
        return EMBED_CALL(reddo_refused, ReddoCfg, .reddo = reddo, .text = reason) == 0;
    }
    return 1;
}

// The view written to its file, as tab saves a tab (window.c). A backup of the file goes first, and the save goes on
// where that backup fails. 1, or 0 with the reason said
static int reddo_view_saved(Reddo *reddo)
{
    reddo_backup_told(reddo, EMBED_CALL(reddo_backup.copied, ReddoBackupCfg, .path = reddo->path));
    char reason[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    if (!EMBED_CALL(reddo_text.saved, ReddoTextCfg, .key = reddo->view_key, .err_msg = &why))
    {
        (void)mmgr_line_finish(&why);
        return EMBED_CALL(reddo_refused, ReddoCfg, .reddo = reddo, .text = reason) == 0;
    }
    return 1;
}

int reddo_command_run(const ReddoCfg *args)
{
    Reddo *const reddo = args->reddo;
    const char *const name = args->text;
    if (!EMBED_CALL(reddo_command_named, ReddoReadCfg, .text = name))
    {
        return REACH_NONE;
    }
    reddo->owed = 1;
    const int undo =
        EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = name, .other = REDDO_COMMAND_UNDO, .cap = LABEL_MAX_LEN);
    if (undo || EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = name, .other = REDDO_COMMAND_REDO, .cap = LABEL_MAX_LEN))
    {
        return reddo_view_stepped(reddo, name);
    }
    if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = name, .other = REDDO_COMMAND_SAVE, .cap = LABEL_MAX_LEN))
    {
        return reddo_view_saved(reddo);
    }
    if (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = name, .other = REDDO_COMMAND_BACKUPS, .cap = LABEL_MAX_LEN))
    {
        return reddo_backups_opened(reddo);
    }
    const int filed = reddo_files_run(args);
    if (filed != REACH_NONE)
    {
        return filed;
    }
    const int driven = reddo_drive_run(args);
    if (driven != REACH_NONE)
    {
        return driven;
    }
    const int hotkeyed = reddo_hotkey_run(args);
    if (hotkeyed != REACH_NONE)
    {
        return hotkeyed;
    }
    if (reddo_chrome_panel_run(name) || reddo_toolbar_run(args) ||
        EMBED_CALL(reddo_game_camera.commanded, ReddoGameEditorCfg, .name = name))
    {
        return 1;
    }
    const int created = EMBED_CALL(reddo_game_selection.created, ReddoGameEditorCfg, .name = name);
    if (created != REDDO_GAME_EDITOR_PASSED)
    {
        return created == REDDO_GAME_EDITOR_WRITTEN;
    }
    const int helped = reddo_help_run(args);
    if (helped != REACH_NONE)
    {
        return helped;
    }
    const unsigned int pane = reddo_panes_place(name);
    // Import PSD with the paths of its files imports them, and with none it opens its pane
    if ((pane < REDDO_SKELETON_PANES) && !reddo->game && (args->count == 0u))
    {
        EMBED_CALL(reddo_skeleton_panes.turned, ReddoSkeletonEditorCfg, .at = pane);
        return 1;
    }
    if (!reddo->game &&
        EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = name, .other = REDDO_COMMAND_EXPORT_AGAIN, .cap = LABEL_MAX_LEN))
    {
        return EMBED_CALL(reddo_skeleton_exports.ran, ReddoSkeletonEditorCfg, .key = reddo->view_key, .on = 1);
    }
    const unsigned int at = EMBED_CALL(reddo_tool_of, ReddoReadCfg, .reddo = args->reddo, .text = args->text);
    if (at == EMBED_CALL(reddo_tool_set, ReddoReadCfg, .reddo = args->reddo)->count)
    {
        return reddo_import_run(args);
    }
    EMBED_CALL(reddo_tool_used, ReddoCfg, .reddo = reddo, .at = at);
    return 1;
}

static void reddo_chrome_released(const ReddoCfg *args)
{
    Reddo *const reddo = args->reddo;
    const Input *const input = args->input;
    const unsigned int pressed = reddo->chrome.pressed;
    if (input->button != BUTTON_RIGHT)
    {
        reddo->chrome.pressed = HIT_CLIENT;
    }
    // a bead that a press flattened springs back
    EMBED_CALL(window_chrome.release, WindowChromeCfg, .chrome = &reddo->chrome, .frame_read = &reddo->frame,
               .buttons_more = EMBED_NULL, .time_ms = clock_milliseconds());
    reddo->owed = 1;
    // a control pressed and let go over itself acts, as the view of tab acts (ui/gui/src/thread.c)
    if ((input->button == BUTTON_RIGHT) || (pressed == HIT_CLIENT) || (reddo_chrome_hit(args) != pressed))
    {
        return;
    }
    const unsigned int act =
        (pressed == HIT_MINIMIZE) ? ACT_MINIMIZE : ((pressed == HIT_MAXIMIZE) ? ACT_MAXIMIZE : ACT_CLOSE);
    EMBED_CALL(system_table.act, SystemCfg, .system = reddo->system, .act = act);
}

static void reddo_chrome_tip_cleared(const ReddoCfg *args)
{
    Reddo *const reddo = args->reddo;
    reddo->owed =
        EMBED_CALL(tip_pointer.point, TipPointCfg, .label = EMBED_NULL, .time_ms = clock_milliseconds()) || reddo->owed;
}

// The tip for the pointer at x, y, as the tips of tab are (ui/gui/src/window.c). A tool of the strip shows the
// label and the keys of its command at the right of its button. A control shows its name over it, and the mark in the
// bar shows the name of the program over it. No tip shows elsewhere
static void reddo_tip_pointed(Reddo *reddo, int x, int y)
{
    const unsigned long long now_ms = clock_milliseconds();
    const ReddoTipPlace place = reddo_tip_place(reddo, x, y);
    reddo->owed = EMBED_CALL(tip_pointer.point, TipPointCfg, .label = place.label, .keys = place.keys,
                             .anchor = place.anchor, .beside = place.beside, .time_ms = now_ms) ||
                  reddo->owed;
}

static void reddo_chrome_moved(const ReddoCfg *args)
{
    Reddo *const reddo = args->reddo;
    reddo_toolbar_moved(args);
    if (args->input == EMBED_NULL)
    {
        EMBED_CALL(reddo_chrome_tip_cleared, ReddoCfg, .reddo = reddo);
        EMBED_CALL(window_chrome.leave, WindowChromeCfg, .chrome = &reddo->chrome, .frame_read = &reddo->frame,
                   .time_ms = clock_milliseconds());
        reddo->owed = 1;
        return;
    }
    const unsigned long long now_ms = clock_milliseconds();
    const Rect mark = EMBED_CALL(window_bar_mark.rect, BarMarkCfg, .frame = &reddo->frame);
    const unsigned int bits =
        EMBED_CALL(window_chrome.move, WindowChromeCfg, .chrome = &reddo->chrome, .frame = &reddo->frame,
                   .palette = reddo->palette, .menubar = &reddo->menubar, .menu_open = menus_levels() > 0u,
                   .mark = mark, .x = args->input->x, .y = args->input->y, .time_ms = now_ms);
    // a change of a side changes the picture too
    reddo->owed = (bits != 0u) || reddo->owed;
    // a menu that is open, or a title, has no tip
    if ((menus_levels() != 0u) || EMBED_CALL(reddo_menus_holds, ReddoReadCfg, .reddo = reddo, .input = args->input))
    {
        EMBED_CALL(reddo_chrome_tip_cleared, ReddoCfg, .reddo = reddo);
        return;
    }
    reddo_tip_pointed(reddo, args->input->x, args->input->y);
}

static void reddo_chrome_ticked(const ReddoCfg *args)
{
    Reddo *const reddo = args->reddo;
    if (reddo->frame.width == 0u)
    {
        return;
    }
    reddo_menus_ticked(args);
    // the paint of the lattice that ended, shown
    reddo->stepped =
        EMBED_CALL(window_chrome_ground_table.shown, WindowChromeCfg, .chrome = &reddo->chrome) || reddo->stepped;
    const unsigned int bits =
        EMBED_CALL(window_chrome.tick, WindowChromeCfg, .chrome = &reddo->chrome, .frame = &reddo->frame,
                   .palette = reddo->palette, .menubar = &reddo->menubar, .buttons_more_read = EMBED_NULL,
                   .menu_open = menus_levels() > 0u, .time_ms = clock_milliseconds());
    reddo->owed = ((bits & WINDOW_CHROME_OWED) != 0u) || reddo->owed;
    // with Tooltips off, F1 alone shows the tip
    reddo->owed =
        (reddo_tips_rest() && EMBED_CALL(tip_time.tick, TipCfg, .time_ms = clock_milliseconds())) || reddo->owed;
}

static void reddo_chrome_ground(const ReddoCfg *args)
{
    Reddo *const reddo = args->reddo;
    const unsigned long long now_ms = clock_milliseconds();
    // the panels of both editors fill the whole place of the view, and they cover the lattice where their colors do
    const int covers = (ALPHA_OF(reddo->palette->well) == 255u) && (ALPHA_OF(reddo->palette->surface) == 255u);
    reddo->chrome.covered = covers ? reddo->frame.editor : (Rect){0, 0, 0, 0};
    (void)EMBED_CALL(window_chrome.ground, WindowChromeCfg, .chrome = &reddo->chrome, .frame_read = &reddo->frame,
                     .palette = reddo->palette, .raster = reddo->raster, .time_ms = now_ms);
    EMBED_CALL(window_chrome.panes, WindowChromeCfg, .chrome = &reddo->chrome, .frame_read = &reddo->frame,
               .palette = reddo->palette, .raster = reddo->raster, .time_ms = now_ms);
}

// The title of the bar: the name of the file. With Show FPS on, a play adds the frames a second of the window, in the
// `capacity` bytes of `text`
static const char *reddo_titled(const Reddo *reddo, char *text, embed_word capacity)
{
    if ((reddo->rate.shown == 0u) ||
        !EMBED_CALL(reddo_skeleton_sheet.setting, ReddoSkeletonEditorCfg, .at = REDDO_SKELETON_SETTING_SHOW_FPS))
    {
        return reddo->title;
    }
    VerbaLinea line = mmgr_line_over(text, capacity);
    command_line_message_put(&(MessageCfg){.id = "reddo.title-fps",
                                           .out = &line,
                                           .names = (const char *const[]){"file"},
                                           .values = (const char *const[]){reddo->title},
                                           .count = 1u,
                                           .number_names = (const char *const[]){"count"},
                                           .numbers = (const unsigned long long[]){reddo->rate.shown},
                                           .number_count = 1u});
    return (mmgr_line_finish(&line) != 0ULL) ? text : reddo->title;
}

static void reddo_chrome_parts(const ReddoCfg *args)
{
    Reddo *const reddo = args->reddo;
    char titled[PATH_MAX_LEN];
    reddo_tools_lit(args);
    const WindowStatus status = reddo_status(reddo);
    const unsigned long long now_ms = clock_milliseconds();
    EMBED_CALL(
        window_chrome.parts, WindowChromeCfg, .chrome = &reddo->chrome, .frame_read = &reddo->frame,
        .palette = reddo->palette, .raster = reddo->raster, .title = reddo_titled(reddo, titled, EMBED_SIZEOF(titled)),
        .top_tools = EMBED_NULL, .marked = TOP_MENU_TOOL_NONE,
        .focused = !(reddo->preferences_view.preferences.displayed && reddo->preferences_view.preferences.focused),
        .status = &status, .time_ms = now_ms);
    EMBED_CALL(window_menubar_glyphs_frame.titles_draw, WindowMenubarGlyphsFrameCfg, .menubar_read = &reddo->menubar,
               .raster = reddo->raster, .palette = reddo->palette, .frame = &reddo->frame);
    reddo_toolbar_drawn(args);
    EMBED_CALL(reddo_mark.draw, ReddoMarkCfg, .frame = &reddo->frame, .raster = reddo->raster,
               .color = reddo->palette->program[0]);
    // the open menus go over every part, and the tip over them
    EMBED_CALL(window_menubar_glyphs_frame.menus_draw, WindowMenubarGlyphsFrameCfg, .menubar_read = &reddo->menubar,
               .raster = reddo->raster, .palette = reddo->palette, .frame = &reddo->frame);
    // the frame's size is pixels, well inside an int
    EMBED_CALL(tip_raster.draw, TipRasterCfg, .raster = reddo->raster, .palette = reddo->palette,
               .bounds = (Rect){0, 0, (int)reddo->frame.width, (int)reddo->frame.height}, .scale = reddo->frame.scale);
}

#define REDDO_PLAY_SHORTCUTS 2u

// The state of the Scene of each game in reddo's folder (game/game_editor.h). It has a key for each file of
// a game, as the bookmarks have one for each tree (ui/cli/src/editor/bookmarks.c). The first frame that shows the game
// puts the state back, and the end of reddo saves it

static void reddo_scene_begun(const ReddoCfg *args)
{
    Reddo *const reddo = args->reddo;
    // an empty text puts nothing back, and tells whether the editor shows its game
    if (!reddo->game || reddo->scene_begun ||
        !EMBED_CALL(reddo_scene_state.read, ReddoSceneStateCfg, .text = "", .length = 0u))
    {
        return;
    }
    reddo->scene_begun = 1;
    char folder[PATH_MAX_LEN];
    char key[PATH_MAX_LEN + EMBED_SIZEOF(SCENE_KEY)];
    if (reddo_scene_keyed(reddo, key, EMBED_SIZEOF(key), folder))
    {
        reddo_scene_put(folder, key);
        reddo->owed = 1;
    }
}

static void reddo_scene_ended(const ReddoCfg *args)
{
    char reason[ERR_MSG_MAX_LEN];
    if (!reddo_scene_saved(args->reddo, reason, EMBED_SIZEOF(reason)))
    {
        (void)EMBED_CALL(reddo_refused, ReddoCfg, .reddo = args->reddo, .text = reason);
    }
}

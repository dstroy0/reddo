// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_test.c: the chrome of reddo (ui/reddo/reddo.c) on a skeleton of a tree of its own. The script gui_test.sh
// compiles the sources of reddo with this check, without main.c, and the check holds the state that main.c defines. No
// system window opens, and the check calls the chrome of reddo as the events of its window call it.
//
// The chrome begins with one view and no tools in the bar, and the strip holds the seven tools of reddo. The bar, the
// strip and the status bar stay on the window while the pointer is in the view. The sides and the corners are borders,
// and the middle is the client.
//
// Each control is its own hit. A press on Close holds Close, and a release off it lets the press go. A rest on a
// control shows its name over it, and a rest on the eye shows the name of the program. Each tool of the strip sets the
// mode, the view at the foot or the play, and the strip lights the tools of that state. Preview and Preferences each
// open and close their window, and the strip lights the tool of each open window.
//
// Play, Pause and Step stand at the middle of the toolbar. Pause holds the animation, and Step moves it by one frame.
//
// The menu bar has the titles of the Unity editor. A press on a title opens its menu, a press on a row runs its
// command, and a press off the menus closes them. In animate mode the status bar shows the animation and its frame at
// its right
#include "../../../../../includes/reddo/icon/reddo_icons.h"
#include "../../../../../ui/reddo/console.h"
#include "../../../../../ui/reddo/game/game_editor.h"
#include "../../../../../ui/reddo/reddo.c"
#include "../../../../../ui/reddo/skeleton/skeleton_editor_keys.h"
#include "../../../../../ui/reddo/skeleton/skeleton_editor_mesh.h"
#include "../../../../../ui/reddo/skeleton/skeleton_editor_pane.h"
#include "../../../../../ui/reddo/view/gameview_play.h"
#include "../../check/check.h"
#include "../../check/test_clock.h"
#include "program/machine/reach.h"
#include "window/bar_mark.h"
#include "window/claim.h"
#include "window/controls.h"
#include "window/faces.h"
#include "window/pages.h"

// the size of the client of the check, and its middle
#define REDDO_TEST_WIDTH 1440u
#define REDDO_TEST_HEIGHT 920u
#define REDDO_TEST_MIDDLE_X 720
#define REDDO_TEST_MIDDLE_Y 460

// The rows of the status bar that the check keeps. The bar at the scale of 100 is far below them
#define REDDO_TEST_STATUS_ROWS 64u

// the right half of the rows of the status bar, as the first of two frames drew them
static Color s_status[REDDO_TEST_STATUS_ROWS * REDDO_TEST_WIDTH];

static char s_root[PATH_MAX_LEN];

// A square of eight units on a frame of sixteen, with a bone of four units from its middle. The animation turn turns
// the bone a half turn in a second, at two frames a second
static const char s_square[] = "skeleton dot\n"
                               "x -8\n"
                               "y -8\n"
                               "size 16 16\n"
                               "fps 2\n"
                               "bone root length 4\n"
                               "slot root.body attachment square\n"
                               "skin default\n"
                               "attachment root.body.square region\n"
                               "rect -4 -4 8 8 color ff0000ff\n"
                               "end\n"
                               "end\n"
                               "animation turn\n"
                               "time 0\n"
                               "root.rotate(deg 0)\n"
                               "time 1\n"
                               "root.rotate(deg 180)\n"
                               "end\n";

// Reddo says a text only where a command or a file refuses. No case of the check refuses, and thus a text is a failure
void reddo_said(const ReddoCfg *args)
{
    check_that(0, args->text);
}

// 1 while a case of the check refuses
static int s_refuses;

// A refusal is a failure where no case of the check refuses. The answer is 1, as main.c gives it
int reddo_refused(const ReddoCfg *args)
{
    if (s_refuses == 0)
    {
        check_that(0, args->text);
    }
    return 1;
}

// the clock moved on by `ms`, and the chrome ticked at that time
static void reddo_waited(Reddo *reddo, unsigned long long ms)
{
    test_clock_set(test_clock_given() + ms);
    EMBED_CALL(reddo_chrome_ticked, ReddoCfg, .reddo = reddo);
}

// The pointer moved to x, y and kept there for a rest. Then the part that the rest brings slides out, and the part
// that goes slides away first
static void reddo_rested(Reddo *reddo, int x, int y)
{
    EMBED_CALL(reddo_chrome_moved, ReddoCfg, .reddo = reddo, .input = MOVED_INPUT(x, y));
    reddo_waited(reddo, AUTOHIDE_HIDE_DELAY_MS + 1ULL);
    reddo_waited(reddo, AUTOHIDE_ANIMATION_MS + 1ULL);
    reddo_waited(reddo, AUTOHIDE_ANIMATION_MS + 1ULL);
}

// the middle of the rectangle `rect`
static Input reddo_middle(Rect rect)
{
    return (Input){.type = INPUT_DOWN, .x = rect.x + (rect.width / 2), .y = rect.y + (rect.height / 2)};
}

// what the place x, y is on the window, as the system asks reddo
static unsigned int reddo_hit_at(Reddo *reddo, int x, int y)
{
    return s_reddo_events.hit(&(EachInputCfg){.context = reddo, .input = MOVED_INPUT(x, y)});
}

// The editor shown on the view and stepped, as each frame of reddo does. Then what the editor shows read into the
// state, as reddo reads it before it draws
static void reddo_viewed(Reddo *reddo)
{
    EMBED_CALL(reddo_skeleton_editor.shown, ReddoSkeletonEditorCfg, .key = reddo->view_key, .root = EMBED_NULL,
               .path = reddo->path);
    (void)EMBED_CALL(reddo_skeleton_editor.step, ReddoSkeletonEditorCfg, .key = reddo->view_key,
                     .now_ms = clock_milliseconds());
    EMBED_CALL(reddo_skeleton_editor.view, ReddoSkeletonEditorCfg, .key = EMBED_NULL, .shown_out = &reddo->shown);
}

// the base and the chrome's parts drawn, as reddo draws a frame
static void reddo_drawn_here(Reddo *reddo)
{
    reddo_viewed(reddo);
    EMBED_CALL(reddo_chrome_ground, ReddoCfg, .reddo = reddo);
    EMBED_CALL(reddo_chrome_parts, ReddoCfg, .reddo = reddo);
}

// the tool `at` of the strip pressed and let go at its middle, with the pointer on it first
static int reddo_tool_pressed(Reddo *reddo, unsigned int at)
{
    const Rect button = EMBED_CALL(window_side_menu.button, SideMenuCfg, .side_menu_read = &reddo->chrome.side_menu,
                                   .at = at, .frame = &reddo->frame);
    const Input press = reddo_middle(button);
    EMBED_CALL(reddo_chrome_moved, ReddoCfg, .reddo = reddo, .input = MOVED_INPUT(press.x, press.y));
    const int taken = EMBED_CALL(reddo_chrome_pressed, ReddoCfg, .reddo = reddo, .input = &press);
    EMBED_CALL(reddo_chrome_released, ReddoCfg, .reddo = reddo, .input = UP_INPUT(press.x, press.y));
    reddo_waited(reddo, 20ULL);
    reddo_viewed(reddo);
    return taken;
}

// The right half of each row of the status bar kept, or compared with what the check kept. 1 where each row is the same
static int reddo_status_same(const Reddo *reddo, int keep)
{
    const Rect status = reddo->frame.status;
    const Raster *const raster = reddo->raster;
    const unsigned int half = (unsigned int)status.width / 2u;
    int same = 1;
    for (unsigned int row = 0u; (row < (unsigned int)status.height) && (row < REDDO_TEST_STATUS_ROWS); row += 1u)
    {
        const Color *const from =
            &raster->pixels[(((unsigned int)status.y + row) * raster->width) + (unsigned int)status.x + half];
        Color *const kept = &s_status[row * REDDO_TEST_WIDTH];
        if (keep)
        {
            memor.cpy(&(MemoriaCfg){.dst = kept, .src = from, .bytes = half * EMBED_SIZEOF(Color)});
        }
        else
        {
            same = same &&
                   (memor.cmp(&(MemoriaCfg){.src = kept, .other = from, .bytes = half * EMBED_SIZEOF(Color)}) == 0);
        }
    }
    return same;
}

// the file of the skeleton written into the tree, its view opened, and the editor opened on the view
static int reddo_skeleton_opened(Reddo *reddo)
{
    check_folder("reddo_tree", s_root);
    char skel[PATH_MAX_LEN];
    EMBED_CALL(root_internal.full, JupyterRootCtx, .root = s_root, .relative = "skel", .joined = skel);
    (void)EMBED_CALL(query_folder_context_internal.folder_init, QueryFolderContextCtx, .folder = skel);
    memor.cpy(&(MemoriaCfg){.dst = reddo->root, .src = s_root, .bytes = EMBED_SIZEOF(s_root)});
    reddo->relative = "skel/dot.skeleton";
    reddo->title = "dot.skeleton";
    EMBED_CALL(root_internal.full, JupyterRootCtx, .root = reddo->root, .relative = reddo->relative,
               .joined = reddo->path);
    check_that(EMBED_CALL(query_path_bytes_size_internal.file_write, QueryPathBytesSizeCtx, .path = reddo->path,
                          .bytes = s_square, .size = EMBED_SIZEOF(s_square) - 1u),
               "the skeleton is written");
    char why_text[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(why_text, EMBED_SIZEOF(why_text));
    reddo->viewed = EMBED_CALL(reddo_text.opened, ReddoTextCfg, .root = reddo->root, .path = reddo->relative,
                               .key_out = reddo->view_key, .err_msg = &why);
    if (!reddo->viewed || !EMBED_CALL(reddo_skeleton_editor.opened, ReddoSkeletonEditorCfg, .key = reddo->view_key))
    {
        check_that(0, "the view of the skeleton opens in the skeleton editor");
        return 0;
    }
    EMBED_CALL(reddo_sheets.baked, CliServersSheetsCfg, .root = reddo->root, .path = reddo->path, .text = s_square,
               .size = EMBED_SIZEOF(s_square) - 1u, .run = 1ULL);
    return 1;
}

// the hits of the edges, the middle, and each control while the controls show
static void reddo_hits_checked(Reddo *reddo)
{
    check_that(reddo_hit_at(reddo, 0, REDDO_TEST_MIDDLE_Y) == HIT_LEFT, "the left side is a border");
    check_that(reddo_hit_at(reddo, (int)REDDO_TEST_WIDTH - 1, (int)REDDO_TEST_HEIGHT - 1) == HIT_BOTTOM_RIGHT,
               "the bottom right corner is a border");
    check_that(reddo_hit_at(reddo, REDDO_TEST_MIDDLE_X, 0) == HIT_TOP, "the top side is a border");
    check_that(reddo_hit_at(reddo, REDDO_TEST_MIDDLE_X, REDDO_TEST_MIDDLE_Y) == HIT_CLIENT, "the middle is the client");
    reddo_rested(reddo, (int)REDDO_TEST_WIDTH - 10, 8);
    static const unsigned int s_hits[WINDOW_CONTROLS] = {HIT_MINIMIZE, HIT_MAXIMIZE, HIT_CLOSE};
    for (unsigned int which = 0u; which < WINDOW_CONTROLS; which += 1u)
    {
        const Rect control = EMBED_CALL(window_controls.rect, ControlsCfg, .frame = &reddo->frame, .which = which);
        const Input middle = reddo_middle(control);
        check_that((control.width > 0) && (control.x >= 0) && ((control.x + control.width) <= (int)REDDO_TEST_WIDTH) &&
                       (control.y >= 0) && (control.y < (int)(REDDO_TEST_HEIGHT / 4u)),
                   "each control stands in the top right of the window");
        check_that(reddo_hit_at(reddo, middle.x, middle.y) == s_hits[which], "each control is its own hit");
    }
    const Input close =
        reddo_middle(EMBED_CALL(window_controls.rect, ControlsCfg, .frame = &reddo->frame, .which = CONTROL_CLOSE));
    check_that(EMBED_CALL(reddo_chrome_pressed, ReddoCfg, .reddo = reddo, .input = &close) &&
                   (reddo->chrome.pressed == HIT_CLOSE),
               "a press on Close is the chrome's, and holds Close");
    EMBED_CALL(reddo_chrome_released, ReddoCfg, .reddo = reddo,
               .input = UP_INPUT(REDDO_TEST_MIDDLE_X, REDDO_TEST_MIDDLE_Y));
    check_that(reddo->chrome.pressed == HIT_CLIENT, "a release off Close lets the press go");
    reddo_rested(reddo, REDDO_TEST_MIDDLE_X, REDDO_TEST_MIDDLE_Y);
}

// 1 where the pointer of reddo is on the window in `shape` at x, y, after a move there
static int reddo_pointer_at(Reddo *reddo, int x, int y, unsigned int shape)
{
    (void)EMBED_CALL(reddo_chrome_pointed, ReddoCfg, .reddo = reddo, .input = MOVED_INPUT(x, y));
    return reddo->pointer.shown && (reddo->pointer.shape == shape) && (reddo->pointer.x == x) &&
           (reddo->pointer.y == y);
}

// The pointer that reddo draws, as the pointer of tab is. It is the arrow over the view, and the arrow both ways on a
// side. It is the hand on a control and on a tool of the strip. It goes off the window as the pointer leaves
static void reddo_pointer_checked(Reddo *reddo)
{
    check_that(reddo_pointer_at(reddo, REDDO_TEST_MIDDLE_X, REDDO_TEST_MIDDLE_Y, POINTER_ARROW),
               "over the view the pointer is the arrow");
    check_that(reddo_pointer_at(reddo, 0, REDDO_TEST_MIDDLE_Y, POINTER_RESIZE_EW),
               "on the left side the pointer is the arrow both ways");
    check_that(reddo_pointer_at(reddo, REDDO_TEST_MIDDLE_X, 0, POINTER_RESIZE_NS),
               "on the top side the pointer is the arrow up and down");
    reddo_rested(reddo, (int)REDDO_TEST_WIDTH - 10, 8);
    const Input close =
        reddo_middle(EMBED_CALL(window_controls.rect, ControlsCfg, .frame = &reddo->frame, .which = CONTROL_CLOSE));
    check_that(reddo_pointer_at(reddo, close.x, close.y, POINTER_HAND), "on Close the pointer is the hand");
    reddo_rested(reddo, 10, REDDO_TEST_MIDDLE_Y);
    const Rect tool = EMBED_CALL(window_side_menu.button, SideMenuCfg, .side_menu_read = &reddo->chrome.side_menu,
                                 .at = REDDO_TOOL_PLAY, .frame = &reddo->frame);
    const Input play = reddo_middle(tool);
    check_that((tool.width > 0) && reddo_pointer_at(reddo, play.x, play.y, POINTER_HAND),
               "on a tool of the strip the pointer is the hand");
    (void)EMBED_CALL(reddo_chrome_pointed, ReddoCfg, .reddo = reddo, .input = EMBED_NULL);
    check_that(!reddo->pointer.shown, "the pointer goes off the window as it leaves");
    reddo_rested(reddo, REDDO_TEST_MIDDLE_X, REDDO_TEST_MIDDLE_Y);
}

// 1 where the tip shows the label `label` over the rectangle `anchor`, after a rest on that rectangle
static int reddo_tip_shows(Reddo *reddo, const char *label, Rect anchor)
{
    const Tip *const tip = EMBED_CALL(window_tip_read.state, TipCfg);
    const Input middle = reddo_middle(anchor);
    EMBED_CALL(reddo_chrome_moved, ReddoCfg, .reddo = reddo, .input = MOVED_INPUT(middle.x, middle.y));
    reddo_waited(reddo, TIP_REST_MS + 1ULL);
    return tip->displayed && (tip->label != EMBED_NULL) &&
           EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = tip->label, .other = label, .cap = LABEL_MAX_LEN) &&
           (tip->anchor.x == anchor.x) && (tip->anchor.y == anchor.y) && (tip->anchor.width == anchor.width) &&
           (tip->anchor.height == anchor.height);
}

// The mark drawn on the square `square` of the frame, which is black before it. The foot of the prism has the color of
// the mark, and a corner of the square and its hollow stay black
static void reddo_mark_checked(Reddo *reddo, Rect square)
{
    Raster *const raster = reddo->raster;
    const Color color = FORMATS_RGB(255u, 255u, 255u);
    const Rect clip = raster->clip;
    raster->clip = (Rect){0, 0, 0, 0};
    for (int row = 0; row < square.height; row += 1)
    {
        for (int column = 0; column < square.width; column += 1)
        {
            raster->pixels[((embed_word)(square.y + row) * raster->width) + (embed_word)(square.x + column)] =
                0xff000000u;
        }
    }
    EMBED_CALL(reddo_mark.draw, ReddoMarkCfg, .frame = &reddo->frame, .raster = reddo->raster, .color = color);
    raster->clip = clip;
    // the places are shares of the side: the foot at 13 of 16 down its middle, and the hollow over it at 11 of 16
    const embed_word middle = (embed_word)(square.x + (square.width / 2));
    const Color foot = raster->pixels[((embed_word)(square.y + ((square.height * 13) / 16)) * raster->width) + middle];
    const Color hollow =
        raster->pixels[((embed_word)(square.y + ((square.height * 11) / 16)) * raster->width) + middle];
    const Color corner = raster->pixels[((embed_word)square.y * raster->width) + (embed_word)square.x];
    check_that((square.width > 0) && ((foot & 0xffu) > 0x80u) && (hollow == 0xff000000u) && (corner == 0xff000000u),
               "the mark is the prism of the icon of reddo");
}

// The tips of the controls and of the eye. Each control shows its name over it, as the controls of tab do. The eye in
// the bar shows the name of the program over it, as the eye of tab does
static void reddo_tips_checked(Reddo *reddo)
{
    const Tip *const tip = EMBED_CALL(window_tip_read.state, TipCfg);
    static const char *const s_labels[WINDOW_CONTROLS] = {"window.minimize", "window.maximize", "window.close"};
    reddo_rested(reddo, (int)REDDO_TEST_WIDTH - 10, 8);
    for (unsigned int which = 0u; which < WINDOW_CONTROLS; which += 1u)
    {
        const Rect control = EMBED_CALL(window_controls.rect, ControlsCfg, .frame = &reddo->frame, .which = which);
        check_that(reddo_tip_shows(reddo, command_line_message(s_labels[which]), control),
                   "a rest on a control shows its name over it");
    }
    reddo_rested(reddo, REDDO_TEST_MIDDLE_X, 8);
    const Rect mark = EMBED_CALL(window_bar_mark.rect, BarMarkCfg, .frame = &reddo->frame);
    check_that(reddo_tip_shows(reddo, "reddo", mark), "a rest on the mark shows the name of the program over it");
    reddo_mark_checked(reddo, mark);
    reddo_rested(reddo, REDDO_TEST_MIDDLE_X, REDDO_TEST_MIDDLE_Y);
    check_that(!tip->displayed, "off the bar, the tip goes");
}

// The last row of the Console shows in the status bar, where the pointer is a hand. A press on it shows the Console at
// the foot. With no row, no place of the bar is a hand
static void reddo_console_checked(Reddo *reddo)
{
    static const char s_row[] = "room/bad.game:3: a check row";
    const Rect bar = reddo->frame.status;
    const int y = bar.y + (bar.height / 2);
    int found[2] = {0, 0};
    for (unsigned int filled = 0u; filled < 2u; filled += 1u)
    {
        EMBED_CALL(reddo_console.cleared, ReddoConsoleCfg, .at = 0u);
        EMBED_CALL(reddo_console.put, ReddoConsoleCfg, .text = s_row,
                   .length = (filled != 0u) ? EMBED_SIZEOF(s_row) - 1u : 0u);
        reddo_drawn_here(reddo);
        for (int x = bar.x; (x < bar.x + bar.width) && (found[filled] == 0); x += 8)
        {
            (void)EMBED_CALL(reddo_chrome_pointed, ReddoCfg, .reddo = reddo, .input = MOVED_INPUT(x, y));
            found[filled] = (reddo->pointer.shape == POINTER_HAND) ? x : 0;
        }
    }
    check_that((found[0] == 0) && (found[1] != 0), "the last row of the Console shows in the status bar");
    EMBED_CALL(reddo_view_panels.footed, ReddoViewPanelsCfg, .at = REDDO_FOOT_ANIMATION);
    const Input press = {.type = INPUT_DOWN, .x = found[1], .y = y};
    const int taken = EMBED_CALL(reddo_chrome_pressed, ReddoCfg, .reddo = reddo, .input = &press);
    EMBED_CALL(reddo_chrome_released, ReddoCfg, .reddo = reddo, .input = UP_INPUT(press.x, press.y));
    const WorkCfg work = {.frame = &reddo->frame, .rect = reddo->frame.editor};
    ReddoViewPanels laid;
    EMBED_CALL(reddo_view_panels.laid, ReddoViewPanelsCfg, .work = &work, .laid_out = &laid,
               .shows = REDDO_SKELETONVIEW_PANELS(REDDO_SKELETON_EDITOR_ANIMATE));
    check_that(taken && (laid.foot_on == REDDO_FOOT_CONSOLE), "a press on the row shows the Console at the foot");
    EMBED_CALL(reddo_view_panels.footed, ReddoViewPanelsCfg, .at = REDDO_FOOT_ANIMATION);
    EMBED_CALL(reddo_console.cleared, ReddoConsoleCfg, .at = 0u);
}

// About puts its row into the Console and shows it. Keyboard Shortcuts opens Preferences at its shortcuts, and a second
// one keeps Preferences open. Each command of the Help menu has its name in the menus
static void reddo_help_checked(Reddo *reddo)
{
    static const char *const s_names[] = {"reddo-keys", "report-issue", "show-release-notes", "about"};
    for (unsigned int at = 0u; at < (EMBED_SIZEOF(s_names) / EMBED_SIZEOF(s_names[0])); at += 1u)
    {
        check_that(EMBED_CALL(reddo_command_named, ReddoReadCfg, .text = s_names[at]), s_names[at]);
    }
    EMBED_CALL(reddo_console.cleared, ReddoConsoleCfg, .at = 0u);
    const ReddoConsoleRow *row = EMBED_NULL;
    const int shown = EMBED_CALL(reddo_command_run, ReddoCfg, .reddo = reddo, .text = "about");
    check_that(
        (shown == 1) && EMBED_CALL(reddo_console.row, ReddoConsoleCfg, .at = 0u, .row_out = &row) &&
            (row->type == REDDO_CONSOLE_LOG) &&
            cellul.eq(&(CatenaFinitaCfg){.src = row->text, .other = "reddo " VERSION, .cap = REDDO_CONSOLE_BYTES}),
        "About puts the version of reddo into the Console");
    const WindowPreferences *const preferences = &reddo->preferences_view.preferences;
    const int first = EMBED_CALL(reddo_command_run, ReddoCfg, .reddo = reddo, .text = "reddo-keys");
    check_that((first == 1) && preferences->displayed && (preferences->section == WINDOW_PREFERENCES_SHORTCUTS),
               "Keyboard Shortcuts opens Preferences at its shortcuts");
    const int second = EMBED_CALL(reddo_command_run, ReddoCfg, .reddo = reddo, .text = "reddo-keys");
    check_that((second == 1) && preferences->displayed, "a second Keyboard Shortcuts keeps Preferences open");
    reddo_preferences_toggled(&(ReddoCfg){.reddo = reddo});
    EMBED_CALL(reddo_view_panels.footed, ReddoViewPanelsCfg, .at = REDDO_FOOT_ANIMATION);
    EMBED_CALL(reddo_console.cleared, ReddoConsoleCfg, .at = 0u);
}

// A file for tab goes to the other windows of the tree alone. The window of this process has a door here that nobody
// answers. A request that tries a door with no answer takes its file away, and thus the file of this process stays
static void reddo_tab_checked(Reddo *reddo)
{
    char reason[ERR_MSG_MAX_LEN];
    char home[PATH_MAX_LEN];
    char path[PATH_MAX_LEN];
    VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    const int stored = EMBED_CALL(machine_reach.store, ReachCfg, .root = reddo->root, .address = "none", .key = "none",
                                  .err_msg = &why) &&
                       EMBED_CALL(folder_internal.home_folder, FolderCtx, .folder_out = home);
    s_refuses = 1;
    const int opened = EMBED_CALL(reddo_file_opened, ReddoCfg, .reddo = reddo, .text = "notes.txt");
    s_refuses = 0;
    VerbaLinea file = mmgr_line_over(path, EMBED_SIZEOF(path));
    mmgr_line_put(&file, home);
    mmgr_line_put(&file, "/windows/");
    mmgr_line_decimal(&file, process_own(), 1u);
    mmgr_line_put(&file, ".window");
    (void)mmgr_line_finish(&file);
    check_that(stored && !opened && EMBED_CALL(query_path_seconds_internal.is_file, QueryPathSecondsCtx, .path = path),
               "a file for tab with no tab open is a refusal, and reddo does not ask its own door");
    reach_forget();
}

// The path of the program tab beside this check into `path`, sized for PATH_MAX_LEN, and `end` after it
static void reddo_tab_path(char *path, const char *end)
{
    (void)EMBED_CALL(path_capacity_internal.program_own, PathCapacityCtx, .path_out = path,
                     .capacity_bytes = PATH_MAX_LEN);
    VerbaLinea line = mmgr_line_over(path, PATH_MAX_LEN);
    line.at = EMBED_CALL(text_at_size_classes.back_any, TextAtSizeClassesCfg, .text = path,
                         .at = cellul.len(&(CatenaFinitaCfg){.src = path, .cap = PATH_MAX_LEN}), .set = "/\\");
    mmgr_line_put(&line, "tab");
    mmgr_line_put(&line, system_facts()->program_end);
    mmgr_line_put(&line, end);
    (void)mmgr_line_finish(&line);
}

// This program under the name tab writes the words of its start into a file beside it, each with a line end. The file
// takes its last name after the last byte is in it. 1 where the program has that name, else 0
static int reddo_tab_ran(void)
{
    char own[PATH_MAX_LEN] = {'\0'};
    char path[PATH_MAX_LEN];
    char part[PATH_MAX_LEN];
    char text[PATH_MAX_LEN];
    const char *words[8u];
    (void)EMBED_CALL(path_capacity_internal.program_own, PathCapacityCtx, .path_out = own,
                     .capacity_bytes = EMBED_SIZEOF(own));
    reddo_tab_path(path, "");
    if (!EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = own, .other = path, .cap = PATH_MAX_LEN))
    {
        return 0;
    }
    const unsigned int count = EMBED_CALL(capacity_count_internal.arguments, CapacityCountCtx, .count_i32 = 0,
                                          .supplied = EMBED_NULL, .words_read = words, .capacity_u32 = 8u);
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        mmgr_line_put(&line, words[at]);
        mmgr_line_ch(&line, '\n');
    }
    reddo_tab_path(path, ".words");
    reddo_tab_path(part, ".part");
    (void)platform_file_written(part, text, line.at);
    (void)EMBED_CALL(query_from_internal.file_rename, QueryFromCtx, .from = part, .to = path);
    return 1;
}

// The words that the program tab started with into `text`, sized for PATH_MAX_LEN. The call waits for them, 20 seconds
// at most, and `text` is empty where none came
static void reddo_tab_words(char *text)
{
    char path[PATH_MAX_LEN];
    unsigned long long got = 0ULL;
    reddo_tab_path(path, ".words");
    for (unsigned int turn = 0u;
         (turn < 1000u) && !EMBED_CALL(query_path_seconds_internal.is_file, QueryPathSecondsCtx, .path = path);
         turn += 1u)
    {
        platform_paused(20u);
    }
    text[platform_file_read(path, text, PATH_MAX_LEN - 1u, &got) ? got : 0ULL] = '\0';
    (void)EMBED_CALL(query_path_seconds_internal.remove, QueryPathSecondsCtx, .path = path);
}

// With no window of tab open on the tree, a file starts the program tab beside reddo with the command of its File menu.
// A copy of this check stands there for tab
static void reddo_tab_start_checked(Reddo *reddo)
{
    char own[PATH_MAX_LEN] = {'\0'};
    char path[PATH_MAX_LEN];
    char words[PATH_MAX_LEN];
    (void)EMBED_CALL(path_capacity_internal.program_own, PathCapacityCtx, .path_out = own,
                     .capacity_bytes = EMBED_SIZEOF(own));
    reddo_tab_path(path, ".words");
    (void)EMBED_CALL(query_path_seconds_internal.remove, QueryPathSecondsCtx, .path = path);
    reddo_tab_path(path, "");
    // a copy of a file is no program on Linux and macOS until it takes the mode of the first one
    unsigned int mode = 0u;
    check_that(EMBED_CALL(query_from_internal.file_copy, QueryFromCtx, .from = own, .to = path) &&
                   platform_file_mode(own, &mode) && platform_file_mode_set(path, mode),
               "a copy of the check stands for the program tab");
    const int opened = EMBED_CALL(reddo_file_opened, ReddoCfg, .reddo = reddo, .text = "notes.txt");
    reddo_tab_words(words);
    check_that(opened && EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = words, .other = "file\nopen-file\nnotes.txt\n",
                                    .cap = PATH_MAX_LEN),
               "a file for tab with no tab open starts tab, which opens the file");
    const int mounted = EMBED_CALL(reddo_mount_opened, ReddoCfg, .reddo = reddo, .text = "C:/out/notes.md");
    reddo_tab_words(words);
    check_that(mounted && EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = words,
                                     .other = "file\nadd-file\nC:/out/notes.md\n", .cap = PATH_MAX_LEN),
               "a file outside the tree with no tab open starts tab, which adds the file");
    // the copy ends soon after it wrote its words, and a program that runs keeps its file
    for (unsigned int turn = 0u;
         (turn < 1000u) && !EMBED_CALL(query_path_seconds_internal.remove, QueryPathSecondsCtx, .path = path);
         turn += 1u)
    {
        platform_paused(20u);
    }
}

// the strip brought at the left edge, and each of its tools pressed
static void reddo_strip_checked(Reddo *reddo)
{
    reddo_rested(reddo, 10, REDDO_TEST_MIDDLE_Y);
    const Rect strip = reddo->frame.side_menu;
    check_that((strip.width > 0) && (strip.x >= 0) && ((strip.x + strip.width) < (int)(REDDO_TEST_WIDTH / 4u)),
               "the strip stands at the left of the window");
    check_that(reddo_tool_pressed(reddo, REDDO_TOOL_ANIMATE) && (reddo->shown.mode == REDDO_SKELETON_EDITOR_ANIMATE),
               "Animate puts the editor in animate mode");
    check_that(reddo_tool_pressed(reddo, REDDO_TOOL_GRAPH) && (reddo->shown.tab == REDDO_SKELETON_EDITOR_GRAPH),
               "Graph puts the Graph at the foot");
    reddo_drawn_here(reddo);
    check_that((reddo->chrome.side_menu.panes->displayed == (int)REDDO_TOOL_ANIMATE) &&
                   (reddo->chrome.side_menu.panes->foot == (int)REDDO_TOOL_GRAPH),
               "the strip lights the tool of the mode and the tool of the view at the foot");
    check_that(reddo_tool_pressed(reddo, REDDO_TOOL_DOPESHEET) && (reddo->shown.tab == REDDO_SKELETON_EDITOR_DOPESHEET),
               "Dopesheet puts the Dopesheet at the foot");
    check_that(reddo_tool_pressed(reddo, REDDO_TOOL_PLAY) && (reddo->shown.playing != 0), "Play plays the animation");
    reddo_drawn_here(reddo);
    check_that(reddo->chrome.side_menu.panes->right == (int)REDDO_TOOL_PLAY,
               "the strip lights Play while the animation plays");
    check_that(reddo_tool_pressed(reddo, REDDO_TOOL_PLAY) && (reddo->shown.playing == 0), "Play again stops the play");
    check_that(reddo_tool_pressed(reddo, REDDO_TOOL_SETUP) && (reddo->shown.mode == REDDO_SKELETON_EDITOR_SETUP),
               "Setup puts the editor in setup mode");
    reddo_drawn_here(reddo);
    check_that((reddo->chrome.side_menu.panes->displayed == (int)REDDO_TOOL_SETUP) &&
                   (reddo->chrome.side_menu.panes->foot == SIDE_MENU_NONE),
               "in setup mode the strip lights Setup and no view at the foot");
    const unsigned int preview = 1u << REDDO_TOOL_PREVIEW;
    const unsigned int preferences = 1u << REDDO_TOOL_PREFERENCES;
    check_that(reddo_tool_pressed(reddo, REDDO_TOOL_PREVIEW) &&
                   (reddo->shown.panes.pane[REDDO_SKELETON_PANE_PREVIEW].open != 0),
               "Preview opens the Preview");
    reddo_drawn_here(reddo);
    check_that(reddo->chrome.side_menu.window_lit == preview, "the strip lights Preview while the Preview is open");
    check_that(reddo_tool_pressed(reddo, REDDO_TOOL_PREFERENCES) && reddo->preferences_view.preferences.displayed,
               "Preferences opens the Preferences");
    reddo_drawn_here(reddo);
    check_that(reddo->chrome.side_menu.window_lit == (preview | preferences),
               "the strip lights Preview and Preferences while both are open");
    check_that(reddo_tool_pressed(reddo, REDDO_TOOL_PREVIEW) &&
                   (reddo->shown.panes.pane[REDDO_SKELETON_PANE_PREVIEW].open == 0),
               "Preview again closes the Preview");
    check_that(reddo_tool_pressed(reddo, REDDO_TOOL_PREFERENCES) && !reddo->preferences_view.preferences.displayed,
               "Preferences again closes the Preferences");
    reddo_drawn_here(reddo);
    check_that(reddo->chrome.side_menu.window_lit == 0u, "the strip lights no window where none is open");
}

// the status bar brought at the foot, with its text in setup mode and in animate mode
static void reddo_status_checked(Reddo *reddo)
{
    reddo_rested(reddo, REDDO_TEST_MIDDLE_X, (int)REDDO_TEST_HEIGHT - 12);
    const Rect status = reddo->frame.status;
    check_that((status.height > 0) && (status.height <= (int)REDDO_TEST_STATUS_ROWS) &&
                   (status.y > (int)(REDDO_TEST_HEIGHT / 2u)) && ((status.y + status.height) <= (int)REDDO_TEST_HEIGHT),
               "the status bar stands at the foot of the window");
    reddo_drawn_here(reddo);
    (void)reddo_status_same(reddo, 1);
    EMBED_CALL(reddo_skeleton_editor.moded, ReddoSkeletonEditorCfg, .mode = REDDO_SKELETON_EDITOR_ANIMATE);
    reddo_drawn_here(reddo);
    check_that((reddo->shown.span != EMBED_NULL) &&
                   EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = reddo->shown.span->name, .other = "turn",
                              .cap = REDDO2D_CHAIN_BYTES),
               "animate mode shows the animation turn");
    check_that(!reddo_status_same(reddo, 0),
               "animate mode writes the animation and its frame at the right of the status bar");
    EMBED_CALL(reddo_skeleton_editor.moded, ReddoSkeletonEditorCfg, .mode = REDDO_SKELETON_EDITOR_SETUP);
    reddo_drawn_here(reddo);
    check_that(reddo_status_same(reddo, 0), "setup mode leaves the right of the status bar as it was");
    reddo_rested(reddo, REDDO_TEST_MIDDLE_X, REDDO_TEST_MIDDLE_Y);
}

// 1 where `text` and `other` are the same text of a menu
static int reddo_words_same(const char *text, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = text, .other = other, .cap = LABEL_MAX_LEN);
}

// the title of the bar whose text is `text` pressed at its middle: 1 where the menus took the press
static int reddo_title_pressed(Reddo *reddo, const char *text)
{
    for (unsigned int at = 0u; at < reddo->menubar.titles; at += 1u)
    {
        if (reddo_words_same(
                menu_title_text(&(MenusCfg){.menu = menu_title_menu(&(MenusCfg){.at = reddo->menubar.title[at].menu})}),
                text))
        {
            const Input press = reddo_middle(reddo->menubar.title[at].rect);
            return EMBED_CALL(reddo_menus_pressed, ReddoCfg, .reddo = reddo, .input = &press);
        }
    }
    return 0;
}

// The place of the row of the open menu whose command is `command` into `place`, found down the menu a pixel at a time.
// 1, or 0 where the menu has no such row
static int reddo_row_found(const Reddo *reddo, const char *command, Input *place)
{
    const Rect menu = reddo->menubar.menu_rect[0];
    for (int y = menu.y; y < (menu.y + menu.height); y += 1)
    {
        unsigned int level = 0u;
        unsigned int index = 0u;
        CommandLineItem item;
        *place = (Input){.type = INPUT_DOWN, .x = menu.x + (menu.width / 2), .y = y};
        if ((EMBED_CALL(window_menubar_x.hit, WindowMenubarXCfg, .menubar_read = &reddo->menubar,
                        .scale = reddo->frame.scale, .x = place->x, .y = y, .level = &level,
                        .index = &index) == WINDOW_HIT_MENU_ROW) &&
            menus_row(&(MenusCfg){.level = level, .at = index, .item = &item}) &&
            reddo_words_same(item.command, command))
        {
            return 1;
        }
    }
    return 0;
}

// The menus of the bar. Each title is the client's, and not the caption's. The press of a title opens its menu over the
// view, and the press of a row runs its command and closes the menu. A row of the other kind of file does nothing
// the count of the rows of the recent projects, with the last one into `item`
static unsigned int reddo_recent_rows(unsigned int at, CommandLineItem *item)
{
    menus_own_begin();
    reddo_recent_filled("recent-projects");
    (void)menus_own_read(&(MenusCfg){.at = at, .item = item});
    return menus_own_count();
}

// 1 where a move of the pointer to the place of `at` makes the window owe a frame
static int reddo_moved_owes(Reddo *reddo, Input at)
{
    at.type = INPUT_MOVED;
    reddo->owed = 0;
    EMBED_CALL(reddo_menus_moved, ReddoCfg, .reddo = reddo, .input = &at);
    const int owed = reddo->owed;
    reddo->owed = 1;
    return owed;
}

// The recent projects: the newest is first, a project comes one time, and one that is not there has no row
static void reddo_recent_checked(const Reddo *reddo)
{
    CommandLineItem item;
    char other[PATH_MAX_LEN];
    char full[PATH_MAX_LEN];
    EMBED_CALL(root_internal.full, JupyterRootCtx, .root = reddo->root, .relative = "skel/second.skeleton",
               .joined = other);
    check_that(platform_file_written(other, s_square, EMBED_SIZEOF(s_square) - 1u) &&
                   EMBED_CALL(query_capacity_path_internal.path_full, QueryCapacityPathCtx, .path = other, .full = full,
                              .capacity = EMBED_SIZEOF(full)),
               "a second project is there");
    reddo_recent_put(reddo->path);
    reddo_recent_put(other);
    reddo_recent_put(reddo->path);
    reddo_recent_put(other);
    check_that(
        (reddo_recent_rows(0u, &item) == 2u) &&
            EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = item.args, .other = full, .cap = PATH_MAX_LEN) &&
            EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = item.command, .other = "open-project", .cap = LABEL_MAX_LEN),
        "the last project that opened is first, and each project has one row");
    check_that(platform_file_removed(other) && (reddo_recent_rows(0u, &item) == 1u),
               "a project that is not there has no row");
    menus_own_begin();
    reddo_recent_filled("others");
    check_that(menus_own_count() == 0u, "reddo fills no other list");
}

static void reddo_menus_checked(Reddo *reddo)
{
    unsigned int menu = 0u;
    check_that(command_line_menu_by_name(&(CommandsWordCfg){.word_text = "reddo", .menu_pointer = &menu}),
               "the menu reddo takes each command of the command line, and the bar does not show it");
    static const char *const s_titles[] = {"File", "Edit", "Assets", "GameObject", "Component", "Window", "Help"};
    const unsigned int count = (unsigned int)(EMBED_SIZEOF(s_titles) / EMBED_SIZEOF(s_titles[0]));
    int named = (menu_titles() == count) && (reddo->menubar.titles == count);
    for (unsigned int at = 0u; named && (at < count); at += 1u)
    {
        const Input middle = reddo_middle(reddo->menubar.title[at].rect);
        named = reddo_words_same(menu_title_text(&(MenusCfg){.menu = menu_title_menu(&(MenusCfg){.at = at})}),
                                 s_titles[at]) &&
                (reddo_hit_at(reddo, middle.x, middle.y) == HIT_CLIENT);
    }
    check_that(named, "the bar shows the titles of the Unity editor, and each title is the client's");
    Input row;
    check_that(reddo_title_pressed(reddo, "Window") && (menus_levels() == 1u) &&
                   reddo_row_found(reddo, "reddo-graph", &row) && (reddo_hit_at(reddo, row.x, row.y) == HIT_CLIENT),
               "a press on Window opens its menu, and the menu has Graph");
    reddo_drawn_here(reddo);
    check_that(EMBED_CALL(reddo_menus_pressed, ReddoCfg, .reddo = reddo, .input = &row) && (menus_levels() == 0u),
               "a press on Graph closes the menu");
    reddo_viewed(reddo);
    check_that((reddo->shown.mode == REDDO_SKELETON_EDITOR_ANIMATE) &&
                   (reddo->shown.tab == REDDO_SKELETON_EDITOR_GRAPH),
               "Graph of the menu puts the Graph at the foot");
    check_that(reddo_title_pressed(reddo, "Window") && reddo_row_found(reddo, "reddo-profiler", &row) &&
                   EMBED_CALL(reddo_menus_pressed, ReddoCfg, .reddo = reddo, .input = &row) && (menus_levels() == 1u),
               "for a skeleton, the row of the 2D Profiler cannot be chosen");
    check_that(EMBED_CALL(reddo_game_selection.barred, ReddoGameEditorCfg, .name = "create-empty") &&
                   (EMBED_CALL(reddo_command_run, ReddoCfg, .reddo = reddo, .text = "create-empty") == 0),
               "for a skeleton, Create Empty has no use");
    const Input off = {.type = INPUT_DOWN, .x = REDDO_TEST_MIDDLE_X, .y = REDDO_TEST_MIDDLE_Y};
    (void)EMBED_CALL(reddo_menus_pressed, ReddoCfg, .reddo = reddo, .input = &off);
    check_that(menus_levels() == 0u, "a press off the menus closes them");
    check_that(EMBED_CALL(reddo_menus_keyed, ReddoCfg, .reddo = reddo, .text = "Alt+e") && (menus_levels() == 1u) &&
                   reddo_row_found(reddo, "undo", &row),
               "Alt with the first letter of Edit opens Edit");
    check_that(reddo_row_found(reddo, "reddo-preferences", &row) && reddo_moved_owes(reddo, row) &&
                   !reddo_moved_owes(reddo, row),
               "a move onto a row draws a frame, and a move that stays on the row draws none");
    const Input other = reddo_middle(reddo->menubar.title[0].rect);
    check_that(reddo_moved_owes(reddo, other) && (menus_open_title() == 0) && !reddo_moved_owes(reddo, other),
               "a move onto another title opens its menu, and a move that stays there draws no frame");
    check_that(EMBED_CALL(reddo_menus_keyed, ReddoCfg, .reddo = reddo, .text = "Escape") && (menus_levels() == 0u),
               "Escape closes the menu");
    EMBED_CALL(reddo_skeleton_editor.moded, ReddoSkeletonEditorCfg, .mode = REDDO_SKELETON_EDITOR_SETUP);
    reddo_viewed(reddo);
}

// The place of the button of the toolbar whose command is `command` into `place`, found along the row a pixel at a
// time. 1, or 0 where the toolbar has no such button
static int reddo_button_found(Reddo *reddo, const char *command, Input *place)
{
    const Rect row = reddo->frame.tool_row;
    for (int x = row.x; x < (row.x + row.width); x += 1)
    {
        Rect button;
        const char *found = "";
        *place = (Input){.type = INPUT_DOWN, .x = x, .y = row.y + (row.height / 2)};
        if ((EMBED_CALL(reddo_toolbar_tip, ReddoReadCfg, .reddo = reddo, .input = place, .rects_out = &button,
                        .command_out = &found) != EMBED_NULL) &&
            reddo_words_same(found, command))
        {
            *place = reddo_middle(button);
            return 1;
        }
    }
    return 0;
}

// the button of the toolbar whose command is `command` pressed, and the state of the editor read. 1 where it took it
static int reddo_button_pressed(Reddo *reddo, const char *command)
{
    Input place;
    const int taken = reddo_button_found(reddo, command, &place) &&
                      EMBED_CALL(reddo_chrome_pressed, ReddoCfg, .reddo = reddo, .input = &place);
    reddo_drawn_here(reddo);
    return taken;
}

// Play, Pause and Step of the toolbar, for a skeleton of two frames
static void reddo_toolbar_checked(Reddo *reddo)
{
    Input play;
    Input pause;
    Input step;
    check_that(reddo_button_found(reddo, "reddo-play", &play) && reddo_button_found(reddo, "reddo-pause", &pause) &&
                   reddo_button_found(reddo, "reddo-step", &step) && (play.x < pause.x) && (pause.x < step.x) &&
                   (pause.x >= (REDDO_TEST_MIDDLE_X - 1)) && (pause.x <= (REDDO_TEST_MIDDLE_X + 1)) &&
                   (pause.y > (reddo->frame.top_menu.y + reddo->frame.top_menu.height)) &&
                   (pause.y < reddo->frame.editor.y),
               "Play, Pause and Step stand at the middle of the row under the titles");
    check_that((reddo_hit_at(reddo, play.x, play.y) == HIT_CLIENT) &&
                   reddo_pointer_at(reddo, play.x, play.y, POINTER_HAND),
               "a button of the toolbar is the client's, and the pointer on it is the hand");
    check_that(reddo_tip_shows(reddo, command_line_message("menu.edit.reddo-pause"),
                               (Rect){pause.x - 13, pause.y - 13, 26, 26}),
               "a rest on Pause shows its name");
    check_that(reddo_button_pressed(reddo, "reddo-pause") && reddo_button_pressed(reddo, "reddo-step") &&
                   (reddo->shown.playing == 0) && (reddo->paused_way == 0),
               "with no play, Pause and Step do nothing");
    check_that(reddo_button_pressed(reddo, "reddo-play") && (reddo->shown.mode == REDDO_SKELETON_EDITOR_ANIMATE) &&
                   (reddo->shown.playing == 1),
               "Play plays the animation from the setup mode too");
    check_that(reddo_button_pressed(reddo, "reddo-pause") && (reddo->shown.playing == 0) && (reddo->paused_way == 1),
               "Pause holds the animation");
    const unsigned int at = reddo->shown.at;
    check_that(reddo_button_pressed(reddo, "reddo-step") && (reddo->shown.at != at) && (reddo->paused_way == 1),
               "Step moves the animation by one frame, and the pause stays on");
    check_that(reddo_button_pressed(reddo, "reddo-pause") && (reddo->shown.playing == 1) && (reddo->paused_way == 0),
               "Pause again lets the animation go on");
    check_that(reddo_button_pressed(reddo, "reddo-play") && (reddo->shown.playing == 0) && (reddo->paused_way == 0),
               "Play again ends the play");
    EMBED_CALL(reddo_skeleton_editor.moded, ReddoSkeletonEditorCfg, .mode = REDDO_SKELETON_EDITOR_SETUP);
    reddo_drawn_here(reddo);
}

// the row of Preferences whose key is `key`, and the count of the rows where none is
static unsigned int reddo_row_of(const Reddo *reddo, const char *key)
{
    const WindowPreferenceValues *const values = &reddo->preferences_view.values;
    unsigned int at = 0u;
    while ((at < values->rows) && !EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = values->row[at].key, .other = key,
                                              .cap = WINDOW_PREFERENCES_TEXT))
    {
        at += 1u;
    }
    return at;
}

// 1 where the row `key` of Preferences is there with the value `value`
static int reddo_row_at(const Reddo *reddo, const char *key, const char *value)
{
    const unsigned int at = reddo_row_of(reddo, key);
    return (at < reddo->preferences_view.values.rows) &&
           EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = reddo->preferences_view.values.row[at].value, .other = value,
                      .cap = WINDOW_PREFERENCES_TEXT);
}

// the setting `at` that is a number, as the editor has it
static unsigned int reddo_number_now(unsigned int at)
{
    return EMBED_CALL(reddo_skeleton_size.value, ReddoSkeletonSizeCfg, .at = at);
}

// the count of the backups heard, and the name of the last one
typedef struct
{
    unsigned int count;
    char name[PATH_MAX_LEN];
} TestBackups;

static void reddo_backup_heard(void *context, const char *name, int folder)
{
    // Explicit cast reads the context as the backups that the check gave
    TestBackups *const backups = (TestBackups *)context;
    if (!folder)
    {
        backups->count += 1u;
        (void)EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = backups->name, .src = name, .cap = PATH_MAX_LEN);
    }
}

// the line that the check of the backups puts before the text of the check
static const char s_line[] = "; a line\n";

// 1 where the folder of the backups holds one copy of the file of reddo. It has the first `front` bytes of s_line and
// then the text of the check. That copy then goes
static int reddo_backup_alone(embed_word front)
{
    static char s_text[EMBED_SIZEOF(s_square) + EMBED_SIZEOF(s_line) + 8u];
    TestBackups backups = {0};
    char folder[PATH_MAX_LEN];
    char path[PATH_MAX_LEN];
    unsigned long long got = 0ULL;
    if (!EMBED_CALL(reddo_backup.folder, ReddoBackupCfg, .folder_out = folder) ||
        !platform_folder_listed(folder, reddo_backup_heard, &backups) || (backups.count != 1u))
    {
        return 0;
    }
    EMBED_CALL(root_internal.full, JupyterRootCtx, .root = folder, .relative = backups.name, .joined = path);
    return EMBED_CALL(cellul.starts, CatenaFinitaCfg, .src = backups.name, .other = "dot-20", .cap = PATH_MAX_LEN) &&
           EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = backups.name, .cap = PATH_MAX_LEN, .other = ".skeleton",
                      .other_len = 9u) &&
           platform_file_read(path, s_text, EMBED_SIZEOF(s_text), &got) &&
           (got == (front + EMBED_SIZEOF(s_square) - 1u)) &&
           (memor.cmp(&(MemoriaCfg){.src = s_text, .other = s_line, .bytes = front}) == 0) &&
           (memor.cmp(&(MemoriaCfg){.src = s_text + front, .other = s_square, .bytes = EMBED_SIZEOF(s_square) - 1u}) ==
            0) &&
           platform_file_removed(path);
}

static int reddo_backup_at(Reddo *reddo, unsigned long long now_ms, unsigned int minutes)
{
    return EMBED_CALL(reddo_backup.ticked, ReddoBackupCfg, .backup = &reddo->backup, .key = reddo->view_key,
                      .path = reddo->path, .now_ms = now_ms, .minutes = minutes);
}

// The backups in the folder of the check: one before a save, and one after the minutes of Automatic backup
static void reddo_backup_checked(Reddo *reddo)
{
    check_that(reddo_number_now(REDDO_SKELETON_SIZE_BACKUP) == 15u, "Automatic backup starts at 15 minutes");
    check_that(EMBED_CALL(reddo_backup.copied, ReddoBackupCfg, .path = reddo->path) && reddo_backup_alone(0u),
               "a copy of the file goes into the folder of the backups before a save");
    check_that(reddo_backup_at(reddo, 1000ULL, 15u) && (reddo->backup.due_ms == 0ULL),
               "a text with no change has no backup");
    const embed_word front = EMBED_SIZEOF(s_line) - 1u;
    check_that(EMBED_CALL(reddo_text.replaced, ReddoTextCfg, .key = reddo->view_key, .text = s_line, .length = front),
               "the text takes a line");
    check_that(reddo_backup_at(reddo, 1000ULL, 0u) && (reddo->backup.due_ms == 0ULL),
               "0 minutes turn Automatic backup off");
    check_that(reddo_backup_at(reddo, 1000ULL, 15u) && (reddo->backup.due_ms == 901000ULL) &&
                   reddo_backup_at(reddo, 900999ULL, 15u) && !reddo_backup_alone(front),
               "a text with a change waits the minutes of Automatic backup");
    check_that(reddo_backup_at(reddo, 901000ULL, 15u) && (reddo->backup.due_ms == 0ULL) && reddo_backup_alone(front),
               "after those minutes the text goes into the folder of the backups");
    check_that(reddo_backup_at(reddo, 901001ULL, 15u) && (reddo->backup.due_ms == 0ULL),
               "a text that has its backup waits for its next change");
    char why_text[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(why_text, EMBED_SIZEOF(why_text));
    check_that(EMBED_CALL(reddo_text.stepped, ReddoTextCfg, .key = reddo->view_key, .name = "undo", .err_msg = &why) &&
                   !EMBED_CALL(reddo_text.modified, ReddoTextCfg, .key = reddo->view_key),
               "one undo gives the text of the file again");
}

// a press of the key `name` in the skeleton view, as reddo gives it to the hotkeys. The answer of the hotkeys
static int reddo_hotkey_pressed(Reddo *reddo, const char *name)
{
    reddo->text_taken = 0;
    const int done = EMBED_CALL(reddo_hotkey_keyed, ReddoCfg, .reddo = reddo, .text = name);
    reddo_viewed(reddo);
    return done;
}

// the command `name` run as a hotkey, and then the view read again
static int reddo_hotkey_done(Reddo *reddo, const char *name)
{
    const int done = EMBED_CALL(reddo_hotkey_run, ReddoCfg, .reddo = reddo, .text = name);
    reddo_viewed(reddo);
    return done == 1;
}

// The hotkeys of the Weights tool. Overlay picks the tool the first time, and the two steps move the strength of a
// brush, and the weight of Direct
static void reddo_weights_hotkeys_checked(Reddo *reddo)
{
    const float begun = reddo->shown.weights.sliders[REDDO_SKELETON_WEIGHTS_STRENGTH];
    check_that(reddo_hotkey_done(reddo, "weights-strength-down") &&
                   (reddo->shown.weights.sliders[REDDO_SKELETON_WEIGHTS_STRENGTH] == begun),
               "the strength stays while another tool is on");
    check_that(reddo_hotkey_done(reddo, "weights-overlay") && (reddo->shown.tool == REDDO_SKELETON_TOOL_WEIGHTS) &&
                   ((reddo->shown.weights.checks & REDDO_SKELETON_WEIGHTS_OVERLAY) != 0u),
               "Weights Overlay picks the Weights tool with its overlay");
    check_that(reddo_hotkey_done(reddo, "weights-overlay") && (reddo->shown.tool == REDDO_SKELETON_TOOL_WEIGHTS) &&
                   ((reddo->shown.weights.checks & REDDO_SKELETON_WEIGHTS_OVERLAY) == 0u),
               "a second Weights Overlay turns the overlay off");
    EMBED_CALL(reddo_skeleton_weights.moded, ReddoSkeletonEditorCfg, .at = REDDO_SKELETON_WEIGHTS_ADD);
    (void)reddo_hotkey_done(reddo, "weights-strength-down");
    (void)reddo_hotkey_done(reddo, "weights-strength-down");
    (void)reddo_hotkey_done(reddo, "weights-strength-up");
    const float strength = reddo->shown.weights.sliders[REDDO_SKELETON_WEIGHTS_STRENGTH];
    check_that((strength < (begun - 0.005f)) && (strength > (begun - 0.015f)) && (reddo->shown.weights.slider == 0u),
               "a step changes the strength by a hundredth and holds no slider");
    EMBED_CALL(reddo_skeleton_weights.moded, ReddoSkeletonEditorCfg, .at = REDDO_SKELETON_WEIGHTS_DIRECT);
}

// 1 where a button of the skeleton view has the command `command`, and its tip has the label `label` and the keys
// `keys`
static int reddo_button_tipped(Reddo *reddo, const char *command, const char *label, const char *keys)
{
    const Rect view = reddo->frame.editor;
    for (int y = view.y; y < (view.y + view.height); y += 6)
    {
        for (int x = view.x; x < (view.x + view.width); x += 6)
        {
            Rect button = {0, 0, 0, 0};
            const char *const found = reddo_skeletonview_command(
                &(WorkCfg){.work_read = &reddo->work, .frame = &reddo->frame, .rect = view, .x = x, .y = y}, &button);
            if ((found != EMBED_NULL) &&
                EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = found, .other = command, .cap = LABEL_MAX_LEN))
            {
                const ReddoTipPlace tip = reddo_tip_place(reddo, x, y);
                return (tip.label != EMBED_NULL) && (tip.keys != EMBED_NULL) && (tip.anchor.x == button.x) &&
                       EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = tip.label, .other = label, .cap = LABEL_MAX_LEN) &&
                       EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = tip.keys, .other = keys, .cap = LABEL_MAX_LEN);
            }
        }
    }
    return 0;
}

// the command of a format, which opens the Export dialog with its settings
static void reddo_export_hotkeys_checked(Reddo *reddo)
{
    ReddoSkeletonExporterShown exporter;
    EMBED_CALL(reddo_skeleton_exporter.begun, ReddoSkeletonExporterCfg, .path = "skel/dot.skeleton");
    const int opened = reddo_hotkey_done(reddo, "export-gif");
    EMBED_CALL(reddo_skeleton_exporter.shown, ReddoSkeletonExporterCfg, .shown_out = &exporter);
    check_that(opened && (exporter.settings->format == REDDO2D_FORMAT_GIF) &&
                   reddo->shown.panes.pane[REDDO_SKELETON_PANE_EXPORT].open,
               "Export GIF opens the Export dialog with that format");
    check_that(reddo_hotkey_done(reddo, "export-json") && reddo->shown.panes.pane[REDDO_SKELETON_PANE_EXPORT].open,
               "the command of another format leaves the dialog open");
    EMBED_CALL(reddo_skeleton_panes.turned, ReddoSkeletonEditorCfg, .at = REDDO_SKELETON_PANE_EXPORT);
}

// The hotkeys of the skeleton view: their first keys, a key that a person gives, and a command with no key at first
static void reddo_hotkeys_checked(Reddo *reddo)
{
    const WorkTable *const none = reddo->work.open;
    reddo->work.open = reddo_skeletonview_work_table();
    reddo_viewed(reddo);
    check_that(reddo_hotkey_pressed(reddo, "V") && reddo->text_taken && (reddo->shown.tool == REDDO2D_TOOL_TRANSLATE),
               "V picks Translate, and the view does not take its text again");
    check_that(!reddo_hotkey_pressed(reddo, "Q") && !reddo->text_taken, "a key with no hotkey goes on to the view");
    check_that(!reddo_hotkey_pressed(reddo, "Shift+C") && reddo->text_taken,
               "Shift with the letter of a hotkey goes on, and its text picks no tool");
    commands_keys_own(&(MenusCfg){.command = "rotate-tool", .keys = "R"});
    check_that(reddo_hotkey_pressed(reddo, "C") && reddo->text_taken && (reddo->shown.tool == REDDO2D_TOOL_TRANSLATE),
               "the first key of a hotkey does nothing after a person gives it another key");
    check_that(reddo_hotkey_pressed(reddo, "R") && (reddo->shown.tool == REDDO2D_TOOL_ROTATE),
               "the key that a person gives runs the hotkey");
    commands_keys_own(&(MenusCfg){.command = "rotate-tool", .keys = "C"});
    commands_keys_own(&(MenusCfg){.command = "simulate", .keys = "Ctrl+M"});
    check_that(reddo_hotkey_pressed(reddo, "Mod+M") && !reddo->text_taken && reddo_hotkey_pressed(reddo, "Mod+M"),
               "Simulate takes a key, and a second press turns it back");
    check_that((EMBED_CALL(reddo_hotkey_run, ReddoCfg, .reddo = reddo, .text = "scale-tool") == 1) &&
                   (EMBED_CALL(reddo_hotkey_run, ReddoCfg, .reddo = reddo, .text = "save") == REACH_NONE) &&
                   (reddo_hotkey_barred(reddo, "copy") == 0),
               "the menus and the door run a hotkey by its command, and Copy is one for a skeleton");
    reddo_viewed(reddo);
    const int scaled = reddo->shown.tool == REDDO2D_TOOL_SCALE;
    check_that(reddo_button_tipped(reddo, "scale-tool", "Scale", "X") &&
                   reddo_button_tipped(reddo, "weights-tool", "Weights", "G"),
               "the tip of a tool has the name of its command and its key");
    check_that(reddo_button_tipped(reddo, "reddo-animate", "Animate", ""),
               "the tip of a command with no key has its name");
    reddo_weights_hotkeys_checked(reddo);
    reddo_export_hotkeys_checked(reddo);
    reddo->work.open = reddo_gameview_work_table();
    check_that(scaled && !reddo_hotkey_pressed(reddo, "C") && (reddo_hotkey_barred(reddo, "rotate-tool") == 1) &&
                   (reddo_hotkey_barred(reddo, "copy") == REACH_NONE),
               "a game has no hotkey of the skeleton view, and keeps its own Copy");
    reddo->work.open = none;
}

// the frame on show after a press of the key `name`
static unsigned int reddo_frame_after(Reddo *reddo, const char *name)
{
    return reddo_hotkey_pressed(reddo, name) ? reddo->shown.at : REDDO2D_NONE;
}

// The hotkeys of animate mode on the animation turn, which has keys at the frames 0 and 2. In setup mode F is Frame
// Selected, and the others do nothing
static void reddo_animate_hotkeys_checked(Reddo *reddo)
{
    const WorkTable *const none = reddo->work.open;
    reddo->work.open = reddo_skeletonview_work_table();
    reddo_viewed(reddo);
    check_that(!reddo_hotkey_pressed(reddo, "D") && (reddo->shown.playing == 0) &&
                   (reddo_hotkey_barred(reddo, "play-forward") == 1) &&
                   (reddo_hotkey_barred(reddo, "filter-ik") == 1) &&
                   (reddo_hotkey_barred(reddo, "frame-selected") == 0),
               "setup mode has no hotkey of the playback");
    EMBED_CALL(reddo_skeleton_editor.moded, ReddoSkeletonEditorCfg, .mode = REDDO_SKELETON_EDITOR_ANIMATE);
    reddo_viewed(reddo);
    check_that((reddo_frame_after(reddo, "Q") == 0u) && (reddo_frame_after(reddo, "R") == 1u) &&
                   (reddo_frame_after(reddo, "F") == 0u),
               "R goes to the next frame and F to the frame before");
    check_that((reddo_frame_after(reddo, "W") == 2u) && (reddo_frame_after(reddo, "W") == 2u) &&
                   (reddo_frame_after(reddo, "S") == 0u) && (reddo_frame_after(reddo, "E") == 2u),
               "W goes to the next key, S to the key before and E to the last key");
    check_that((reddo_frame_after(reddo, "Shift+R") == 12u) && (reddo_frame_after(reddo, "Shift+F") == 2u) &&
                   (reddo_frame_after(reddo, "Shift+F") == 0u),
               "Shift with R and with F jumps ten frames, and no lower than the first");
    const int looped = reddo->shown.loop;
    check_that(reddo_hotkey_pressed(reddo, "Mod+R") && (reddo->shown.loop != looped) &&
                   reddo_hotkey_pressed(reddo, "Mod+R") && (reddo->shown.loop == looped),
               "Ctrl with R turns the loop");
    const int forward = reddo_hotkey_pressed(reddo, "D") ? reddo->shown.playing : 0;
    const int stopped = reddo_hotkey_pressed(reddo, "D") && (reddo->shown.playing == 0);
    const int backward = reddo_hotkey_pressed(reddo, "A") ? reddo->shown.playing : 0;
    check_that((forward > 0) && stopped && (backward < 0) && reddo_hotkey_pressed(reddo, "A") &&
                   (reddo->shown.playing == 0),
               "D plays forward and stops, and A plays backward and stops");
    const unsigned int whole = reddo->shown.filter;
    commands_keys_own(&(MenusCfg){.command = "filter-scale-x", .keys = "Ctrl+M"});
    const int left = reddo_hotkey_pressed(reddo, "Mod+M") && reddo->shown.filtering &&
                     (reddo->shown.filter == (whole & ~EMBED_CALL(reddo_skeleton_filter.bits, ReddoSkeletonEditorCfg,
                                                                  .at = REDDO_SKELETON_FILTER_SCALE_X)));
    check_that(left && reddo_hotkey_pressed(reddo, "Mod+M") && (reddo->shown.filter == whole),
               "the hotkey of a filter takes it out, and a second press puts it back");
    commands_keys_own(&(MenusCfg){.command = "filter-scale-x", .keys = ""});
    EMBED_CALL(reddo_skeleton_filter.turned, ReddoSkeletonEditorCfg, .key = EMBED_NULL);
    EMBED_CALL(reddo_skeleton_editor.moded, ReddoSkeletonEditorCfg, .mode = REDDO_SKELETON_EDITOR_SETUP);
    reddo_viewed(reddo);
    reddo->work.open = none;
}

// the bytes of a text put into the number at the context
static void reddo_bytes_taken(const EachTextLengthCfg *args)
{
    // Explicit cast reads the context as the number that reddo_text_bytes gives
    *(unsigned long long *)args->context = args->length;
}

// the bytes of the text of the view
static unsigned long long reddo_text_bytes(const Reddo *reddo)
{
    unsigned long long size = 0ULL;
    (void)EMBED_CALL(reddo_text.whole, ReddoTextCfg, .key = reddo->view_key, .each = reddo_bytes_taken,
                     .context = &size);
    return size;
}

// The bone root of the text selected, as a press on its row selects it. The answer is its row
static unsigned int reddo_root_selected(Reddo *reddo)
{
    unsigned int row = 0u;
    while ((row < reddo->shown.rows) && (reddo->shown.tree[row].kind != REDDO2D_TREE_BONE))
    {
        row += 1u;
    }
    EMBED_CALL(reddo_skeleton_editor.tree_picked, ReddoSkeletonEditorCfg, .at = row);
    (void)EMBED_CALL(reddo_text.placed, ReddoTextCfg, .key = reddo->view_key,
                     .from = {reddo->shown.tree[row].line - 1ULL, 0ULL});
    reddo_viewed(reddo);
    return row;
}

// H turns the visibility of the selected bone. L keys the picked tool on it at the frame on show, and Ctrl with L keys
// each transform, both as one step of undo
static void reddo_bone_hotkeys_checked(Reddo *reddo)
{
    const WorkTable *const none = reddo->work.open;
    reddo->work.open = reddo_skeletonview_work_table();
    reddo_viewed(reddo);
    const unsigned int row = reddo_root_selected(reddo);
    const int shows = reddo->shown.tree[row].viewport == REDDO_SKELETON_TREE_DOT_ON;
    const int hides =
        reddo_hotkey_pressed(reddo, "H") && (reddo->shown.tree[row].viewport == REDDO_SKELETON_TREE_DOT_OFF);
    check_that(shows && hides && reddo_hotkey_pressed(reddo, "H") &&
                   (reddo->shown.tree[row].viewport == REDDO_SKELETON_TREE_DOT_ON),
               "H hides the selected bone, and shows it again");
    EMBED_CALL(reddo_skeleton_editor.moded, ReddoSkeletonEditorCfg, .mode = REDDO_SKELETON_EDITOR_ANIMATE);
    reddo_viewed(reddo);
    (void)reddo_root_selected(reddo);
    (void)reddo_hotkey_pressed(reddo, "C");
    (void)reddo_frame_after(reddo, "Q");
    (void)reddo_frame_after(reddo, "R");
    const unsigned long long bare = reddo_text_bytes(reddo);
    const unsigned int keys = reddo->shown.key_count;
    (void)reddo_hotkey_pressed(reddo, "L");
    const unsigned long long one = reddo_text_bytes(reddo);
    char why_text[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(why_text, EMBED_SIZEOF(why_text));
    const int undone =
        EMBED_CALL(reddo_text.stepped, ReddoTextCfg, .key = reddo->view_key, .name = "undo", .err_msg = &why);
    check_that((keys != 0u) && (one > bare) && undone && (reddo_text_bytes(reddo) == bare),
               "L keys the picked tool of the selected bone, and one undo takes the key back");
    reddo_viewed(reddo);
    (void)reddo_hotkey_pressed(reddo, "Mod+L");
    const unsigned long long four = reddo_text_bytes(reddo);
    const int again =
        EMBED_CALL(reddo_text.stepped, ReddoTextCfg, .key = reddo->view_key, .name = "undo", .err_msg = &why);
    check_that((four > one) && again && (reddo_text_bytes(reddo) == bare) &&
                   !EMBED_CALL(reddo_text.modified, ReddoTextCfg, .key = reddo->view_key),
               "Ctrl with L keys each transform of the bone, and one undo takes all of them back");
    EMBED_CALL(reddo_skeleton_editor.moded, ReddoSkeletonEditorCfg, .mode = REDDO_SKELETON_EDITOR_SETUP);
    reddo_viewed(reddo);
    reddo->work.open = none;
}

// Editor frame rate with a frame each 8 milliseconds, and Show FPS in the title of a play. The times are in
// nanoseconds, far past 0
static void reddo_rate_checked(Reddo *reddo)
{
    const unsigned long long ms = 1000000ULL;
    const unsigned long long begun = 1000ULL * ms;
    ReddoRate rate = {0};
    check_that(reddo_number_now(REDDO_SKELETON_SIZE_RATE) == 0u,
               "Editor frame rate starts at each refresh of the display");
    check_that(reddo_rate_due(&rate, 30u, begun), "the first frame is due at once");
    reddo_rate_drawn(&rate, 0, begun);
    check_that(
        reddo_rate_due(&rate, 0u, begun) && !reddo_rate_due(&rate, 30u, begun + (17ULL * ms)) &&
            reddo_rate_due(&rate, 30u, begun + (33ULL * ms)) && !reddo_rate_due(&rate, 60u, begun + (8ULL * ms)) &&
            reddo_rate_due(&rate, 60u, begun + (16ULL * ms)) && !reddo_rate_due(&rate, 15u, begun + (60ULL * ms)) &&
            reddo_rate_due(&rate, 15u, begun + (66ULL * ms)),
        "the frames of 15, 30 and 60 a second wait for their refresh, and at 0 each frame draws");
    for (unsigned long long at = 0ULL; at <= 63ULL; at += 1ULL)
    {
        reddo_rate_drawn(&rate, 1, begun + (at * 8ULL * ms));
    }
    check_that(rate.shown == 125u, "a play with a frame each 8 milliseconds has 125 frames a second");
    char text[PATH_MAX_LEN];
    reddo->rate = rate;
    check_that(reddo_titled(reddo, text, EMBED_SIZEOF(text)) == reddo->title,
               "with Show FPS off, the title is the name of the file");
    EMBED_CALL(reddo_skeleton_sheet.setting_set, ReddoSkeletonEditorCfg, .at = REDDO_SKELETON_SETTING_SHOW_FPS,
               .on = 1);
    const char *const title = reddo_titled(reddo, text, EMBED_SIZEOF(text));
    check_that((title == text) && EMBED_CALL(cellul.has, CatenaFinitaCfg, .src = text, .cap = EMBED_SIZEOF(text),
                                             .other = " - 125 FPS", .other_len = 10u),
               "with Show FPS on, the title of a play has its frames a second");
    reddo_rate_drawn(&reddo->rate, 0, begun + (600ULL * ms));
    check_that(reddo_titled(reddo, text, EMBED_SIZEOF(text)) == reddo->title,
               "with no play the title has no frames a second");
    EMBED_CALL(reddo_skeleton_sheet.setting_set, ReddoSkeletonEditorCfg, .at = REDDO_SKELETON_SETTING_SHOW_FPS,
               .on = 0);
    reddo->rate = (ReddoRate){0};
}

// The settings read from a folder of the check. Each view setting shows the state that the editor starts with, and a
// step of its row changes the editor and the folder. A zoom changes the scale of the frame. A second read of the
// folder gives the same settings, for a game too
static int reddo_file_is(const Reddo *reddo, const char *text, embed_word length)
{
    static char s_read[EMBED_SIZEOF(s_square) + EMBED_SIZEOF(s_line) + 8u];
    unsigned long long got = 0ULL;
    return platform_file_read(reddo->path, s_read, EMBED_SIZEOF(s_read), &got) && (got >= length) &&
           (memor.cmp(&(MemoriaCfg){.src = s_read, .other = text, .bytes = length}) == 0);
}

// The question before a close: a text with a change asks, Cancel changes nothing, and Save and continue writes the file
static void reddo_unsaved_checked(Reddo *reddo)
{
    check_that(!EMBED_CALL(reddo_unsaved_asked, ReddoCfg, .reddo = reddo) && !reddo_unsaved_displayed(),
               "a file with no change closes with no question");
    check_that(EMBED_CALL(reddo_text.replaced, ReddoTextCfg, .key = reddo->view_key, .text = s_line,
                          .length = EMBED_SIZEOF(s_line) - 1u) &&
                   EMBED_CALL(reddo_unsaved_asked, ReddoCfg, .reddo = reddo) && reddo_unsaved_displayed(),
               "a file with a change asks before the window closes");
    EMBED_CALL(reddo_unsaved_keyed, ReddoCfg, .reddo = reddo, .text = "Escape");
    check_that(!reddo_unsaved_displayed() && !EMBED_CALL(reddo_unsaved_framed, ReddoCfg, .reddo = reddo) &&
                   reddo_file_is(reddo, s_square, EMBED_SIZEOF(s_square) - 1u) &&
                   EMBED_CALL(reddo_text.modified, ReddoTextCfg, .key = reddo->view_key),
               "Escape leaves the window open, with the change as it was");
    (void)EMBED_CALL(reddo_unsaved_asked, ReddoCfg, .reddo = reddo);
    EMBED_CALL(reddo_unsaved_keyed, ReddoCfg, .reddo = reddo, .text = "Shift+Tab");
    EMBED_CALL(reddo_unsaved_keyed, ReddoCfg, .reddo = reddo, .text = "Enter");
    check_that(EMBED_CALL(reddo_unsaved_framed, ReddoCfg, .reddo = reddo) &&
                   reddo_file_is(reddo, s_square, EMBED_SIZEOF(s_square) - 1u),
               "Continue without saving closes the window and leaves the file");
    (void)EMBED_CALL(reddo_unsaved_asked, ReddoCfg, .reddo = reddo);
    EMBED_CALL(reddo_unsaved_keyed, ReddoCfg, .reddo = reddo, .text = "Enter");
    check_that(EMBED_CALL(reddo_unsaved_framed, ReddoCfg, .reddo = reddo) &&
                   reddo_file_is(reddo, s_line, EMBED_SIZEOF(s_line) - 1u) &&
                   !EMBED_CALL(reddo_text.modified, ReddoTextCfg, .key = reddo->view_key),
               "Enter saves the file and closes the window");
    char why_text[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(why_text, EMBED_SIZEOF(why_text));
    check_that(EMBED_CALL(reddo_text.stepped, ReddoTextCfg, .key = reddo->view_key, .name = "undo", .err_msg = &why) &&
                   EMBED_CALL(reddo_text.saved, ReddoTextCfg, .key = reddo->view_key, .err_msg = &why),
               "the text goes back");
}

// The question before a close where another program wrote the file. The first save refuses, and the change must stay
static void reddo_unsaved_refused_checked(Reddo *reddo)
{
    static const char s_apart[] = "skeleton apart\nsize 8 8\nbone root\n";
    check_that(EMBED_CALL(reddo_text.replaced, ReddoTextCfg, .key = reddo->view_key, .text = s_line,
                          .length = EMBED_SIZEOF(s_line) - 1u) &&
                   platform_file_written(reddo->path, s_apart, EMBED_SIZEOF(s_apart) - 1u) &&
                   EMBED_CALL(reddo_unsaved_asked, ReddoCfg, .reddo = reddo),
               "a file that another program wrote asks too");
    EMBED_CALL(reddo_unsaved_keyed, ReddoCfg, .reddo = reddo, .text = "Escape");
    (void)EMBED_CALL(reddo_unsaved_framed, ReddoCfg, .reddo = reddo);
    reddo->close_unasked = 1;
    check_that(!EMBED_CALL(reddo_unsaved_asked, ReddoCfg, .reddo = reddo) && !reddo_unsaved_displayed(),
               "with --no-save-prompt, a close asks nothing about unsaved changes");
    reddo->close_unasked = 0;
    (void)EMBED_CALL(reddo_unsaved_asked, ReddoCfg, .reddo = reddo);
    s_refuses = 1;
    EMBED_CALL(reddo_unsaved_keyed, ReddoCfg, .reddo = reddo, .text = "Enter");
    check_that(!EMBED_CALL(reddo_unsaved_framed, ReddoCfg, .reddo = reddo) && !reddo_unsaved_displayed() &&
                   reddo_file_is(reddo, s_apart, EMBED_SIZEOF(s_apart) - 1u) &&
                   EMBED_CALL(reddo_text.modified, ReddoTextCfg, .key = reddo->view_key),
               "a save that refuses leaves the window open, with the change and the file as they were");
    s_refuses = 0;
    (void)EMBED_CALL(reddo_unsaved_asked, ReddoCfg, .reddo = reddo);
    EMBED_CALL(reddo_unsaved_keyed, ReddoCfg, .reddo = reddo, .text = "Enter");
    check_that(EMBED_CALL(reddo_unsaved_framed, ReddoCfg, .reddo = reddo) &&
                   reddo_file_is(reddo, s_line, EMBED_SIZEOF(s_line) - 1u),
               "the next save writes over the file and closes the window");
    char why_text[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(why_text, EMBED_SIZEOF(why_text));
    check_that(EMBED_CALL(reddo_text.stepped, ReddoTextCfg, .key = reddo->view_key, .name = "undo", .err_msg = &why) &&
                   EMBED_CALL(reddo_text.saved, ReddoTextCfg, .key = reddo->view_key, .err_msg = &why) &&
                   reddo_file_is(reddo, s_square, EMBED_SIZEOF(s_square) - 1u),
               "the undo after it gives the text before");
}

static void reddo_preferences_checked(Reddo *reddo)
{
    char home_before[PATH_MAX_LEN] = {0};
    (void)EMBED_CALL(query_name_value_internal.environment_read, QueryNameValueCtx, .name = "REDDO_HOME",
                     .value_out = home_before, .capacity = EMBED_SIZEOF(home_before));
    char home[PATH_MAX_LEN];
    check_folder("reddo_home", home);
    (void)EMBED_CALL(query_name_internal.environment_set, QueryNameCtx, .name = "REDDO_HOME", .value = home);
    reddo_backup_checked(reddo);
    WindowPreferencesView *const view = &reddo->preferences_view;
    EMBED_CALL(reddo_preferences_read, ReddoCfg, .reddo = reddo);
    reddo_viewed(reddo);
    check_that(reddo_row_at(reddo, "spine.toolbar", "on") && reddo_row_at(reddo, "spine.sync", "off") &&
                   reddo_row_at(reddo, "spine.show-inactive-skin-bones", "off") &&
                   reddo_row_at(reddo, "spine.fewer-ticks", "off") &&
                   reddo_row_at(reddo, "spine.hide-skeleton-names", "off") &&
                   reddo_row_at(reddo, "spine.delete-confirmation", "on") &&
                   reddo_row_at(reddo, "spine.double-click-shortcuts", "on") &&
                   reddo_row_at(reddo, "spine.tooltips", "on") &&
                   reddo->shown.view_settings[REDDO_SKELETON_SETTING_TOOLBAR] &&
                   !reddo->shown.view_settings[REDDO_SKELETON_SETTING_SYNC],
               "with no setting saved, the rows of Preferences show the state that the editor starts with");
    const WindowPreferenceChange sync = {
        .type = WINDOW_PREFERENCE_STEPPED, .at = reddo_row_of(reddo, "spine.sync"), .by = 1, .round = 1};
    EMBED_CALL(window_preferences_view_change, WindowPreferencesViewCfg, .view = view, .change = &sync);
    reddo_viewed(reddo);
    check_that(reddo_row_at(reddo, "spine.sync", "on") && reddo->shown.view_settings[REDDO_SKELETON_SETTING_SYNC],
               "a step of the row Sync turns Sync on in the editor");
    const WindowPreferenceChange whole = {
        .type = WINDOW_PREFERENCE_SLID, .at = reddo_row_of(reddo, "spine.row-height"), .share = 1000u};
    const int first =
        reddo_row_at(reddo, "spine.row-height", "22") && reddo_row_at(reddo, "spine.tree-indentation", "12");
    EMBED_CALL(window_preferences_view_change, WindowPreferencesViewCfg, .view = view, .change = &whole);
    const WindowPreferenceChange less = {
        .type = WINDOW_PREFERENCE_STEPPED, .at = reddo_row_of(reddo, "spine.tree-indentation"), .by = -1};
    EMBED_CALL(window_preferences_view_change, WindowPreferencesViewCfg, .view = view, .change = &less);
    check_that(
        first && reddo_row_at(reddo, "spine.row-height", "32") && reddo_row_at(reddo, "spine.tree-indentation", "11") &&
            (reddo_number_now(REDDO_SKELETON_SIZE_ROW) == 32u) && (reddo_number_now(REDDO_SKELETON_SIZE_INDENT) == 11u),
        "the sliders of Row height and Tree indentation set the numbers of the editor");
    EMBED_CALL(reddo_skeleton_size.put, ReddoSkeletonSizeCfg, .at = REDDO_SKELETON_SIZE_ROW, .value = 22u);
    EMBED_CALL(reddo_preferences_read, ReddoCfg, .reddo = reddo);
    check_that((reddo_number_now(REDDO_SKELETON_SIZE_ROW) == 32u) && reddo_row_at(reddo, "spine.row-height", "32"),
               "a second read of the folder gives Row height back");
    EMBED_CALL(reddo_skeleton_size.put, ReddoSkeletonSizeCfg, .at = REDDO_SKELETON_SIZE_ROW, .value = 22u);
    EMBED_CALL(reddo_skeleton_size.put, ReddoSkeletonSizeCfg, .at = REDDO_SKELETON_SIZE_INDENT, .value = 12u);
    static const char s_device[] = "{0.0.0.00000000}.{b3f8fa53-0004-438e-9003-51a46e139bfc}";
    EMBED_CALL(reddo_skeleton_audio.loudness, ReddoSkeletonAudioCfg, .volume = 40u, .muted = 1u);
    EMBED_CALL(reddo_skeleton_audio.named, ReddoSkeletonAudioCfg, .output = s_device);
    reddo_preferences_play_saved();
    EMBED_CALL(reddo_skeleton_audio.loudness, ReddoSkeletonAudioCfg, .volume = 100u, .muted = 0u);
    EMBED_CALL(reddo_skeleton_audio.named, ReddoSkeletonAudioCfg, .output = "");
    EMBED_CALL(reddo_preferences_read, ReddoCfg, .reddo = reddo);
    ReddoSkeletonAudioShown sound;
    EMBED_CALL(reddo_skeleton_audio.view, ReddoSkeletonAudioCfg, .shown_out = &sound);
    check_that(
        (sound.volume == 40u) && (sound.muted == 1u) &&
            EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = sound.output, .other = s_device, .cap = AUDIO_OUTPUT_BYTES),
        "the folder gives the volume, the mute and the output of the Audio pane back");
    EMBED_CALL(reddo_skeleton_audio.loudness, ReddoSkeletonAudioCfg, .volume = 100u, .muted = 0u);
    EMBED_CALL(reddo_skeleton_audio.named, ReddoSkeletonAudioCfg, .output = "");
    reddo_preferences_play_saved();
    const int moves = reddo_row_at(reddo, "spine.interface-animations", "on") && !reddo->chrome.motion_still;
    const WindowPreferenceChange still = {.type = WINDOW_PREFERENCE_STEPPED,
                                          .at = reddo_row_of(reddo, "spine.interface-animations"),
                                          .by = 1,
                                          .round = 1};
    EMBED_CALL(window_preferences_view_change, WindowPreferencesViewCfg, .view = view, .change = &still);
    const int stays = reddo->chrome.motion_still;
    EMBED_CALL(window_preferences_view_change, WindowPreferencesViewCfg, .view = view, .change = &still);
    check_that(moves && stays && !reddo->chrome.motion_still,
               "with Interface animations off, the chrome moves no part, and on again it moves them");
    const int left = reddo_row_at(reddo, "spine.toolbar-position", "left") &&
                     reddo_row_at(reddo, "spine.toolbar-text-labels", "automatic");
    const WindowPreferenceChange center = {
        .type = WINDOW_PREFERENCE_STEPPED, .at = reddo_row_of(reddo, "spine.toolbar-position"), .by = 1, .round = 1};
    EMBED_CALL(window_preferences_view_change, WindowPreferencesViewCfg, .view = view, .change = &center);
    const WindowPreferenceChange hidden = {.type = WINDOW_PREFERENCE_STEPPED,
                                           .at = reddo_row_of(reddo, "spine.toolbar-text-labels"),
                                           .by = -1,
                                           .round = 1};
    EMBED_CALL(window_preferences_view_change, WindowPreferencesViewCfg, .view = view, .change = &hidden);
    check_that(left && reddo_row_at(reddo, "spine.toolbar-position", "center") &&
                   reddo_row_at(reddo, "spine.toolbar-text-labels", "hidden") &&
                   (reddo_number_now(REDDO_SKELETON_SIZE_TOOLBAR) == 1u) &&
                   (reddo_number_now(REDDO_SKELETON_SIZE_LABELS) == REDDO_SKELETON_LABELS_HIDDEN),
               "a step of a choice takes its next word, and round from the first word to the last");
    EMBED_CALL(reddo_skeleton_size.put, ReddoSkeletonSizeCfg, .at = REDDO_SKELETON_SIZE_TOOLBAR, .value = 0u);
    EMBED_CALL(reddo_preferences_read, ReddoCfg, .reddo = reddo);
    check_that((reddo_number_now(REDDO_SKELETON_SIZE_TOOLBAR) == 1u) &&
                   reddo_row_at(reddo, "spine.toolbar-position", "center"),
               "a second read of the folder gives the choice back");
    EMBED_CALL(reddo_skeleton_size.put, ReddoSkeletonSizeCfg, .at = REDDO_SKELETON_SIZE_TOOLBAR, .value = 0u);
    EMBED_CALL(reddo_skeleton_size.put, ReddoSkeletonSizeCfg, .at = REDDO_SKELETON_SIZE_LABELS, .value = 0u);
    const int scale = reddo->frame.scale;
    EMBED_CALL(window_preferences_view.zoom_stepped, WindowPreferencesViewCfg, .view = view, .by = 1);
    const int zoomed = reddo->frame.scale;
    check_that(zoomed > scale, "a step of the zoom makes the scale of the frame greater");
    EMBED_CALL(reddo_skeleton_sheet.setting_set, ReddoSkeletonEditorCfg, .at = REDDO_SKELETON_SETTING_SYNC, .on = 0);
    EMBED_CALL(reddo_preferences_read, ReddoCfg, .reddo = reddo);
    reddo_viewed(reddo);
    check_that((reddo->frame.scale == zoomed) && reddo_row_at(reddo, "spine.sync", "on") &&
                   reddo->shown.view_settings[REDDO_SKELETON_SETTING_SYNC],
               "a second read of the folder gives the zoom and Sync back");
    EMBED_CALL(gameview_play.moded, GameviewPlayCfg, .at = REDDO_GAMEVIEW_PLAY_MAXIMIZED);
    EMBED_CALL(gameview_play.shortcuts, GameviewPlayCfg, .on = 1);
    EMBED_CALL(reddo_game_play.muted, ReddoGameEditorCfg, .on = 1);
    reddo_preferences_play_saved();
    EMBED_CALL(gameview_play.moded, GameviewPlayCfg, .at = REDDO_GAMEVIEW_PLAY_FOCUSED);
    EMBED_CALL(gameview_play.shortcuts, GameviewPlayCfg, .on = 0);
    EMBED_CALL(reddo_game_play.muted, ReddoGameEditorCfg, .on = 0);
    EMBED_CALL(reddo_preferences_read, ReddoCfg, .reddo = reddo);
    check_that((EMBED_CALL(gameview_play.mode, GameviewPlayCfg, .name = EMBED_NULL) == REDDO_GAMEVIEW_PLAY_MAXIMIZED) &&
                   EMBED_CALL(gameview_play.shortcut, GameviewPlayCfg, .name = EMBED_NULL) &&
                   EMBED_CALL(reddo_game_play.muting, ReddoGameEditorCfg, .key = EMBED_NULL),
               "the folder gives the mode of Play, Unity Shortcuts and Mute Audio back");
    EMBED_CALL(gameview_play.moded, GameviewPlayCfg, .at = REDDO_GAMEVIEW_PLAY_FOCUSED);
    EMBED_CALL(gameview_play.shortcuts, GameviewPlayCfg, .on = 0);
    EMBED_CALL(reddo_game_play.muted, ReddoGameEditorCfg, .on = 0);
    reddo_preferences_play_saved();
    reddo->game = 1;
    reddo_preferences_toggled(&(ReddoCfg){.reddo = reddo});
    reddo_tools_lit(&(ReddoCfg){.reddo = reddo});
    check_that(view->preferences.displayed && reddo_row_at(reddo, "spine.sync", "on") &&
                   (reddo->chrome.side_menu.window_lit == (1u << REDDO_GAME_TOOL_PREFERENCES)),
               "for a game, Preferences opens with the same rows, and the strip lights its gear");
    reddo_preferences_toggled(&(ReddoCfg){.reddo = reddo});
    reddo->game = 0;
    EMBED_CALL(window_preferences_view.zoom_stepped, WindowPreferencesViewCfg, .view = view, .by = 0);
    (void)EMBED_CALL(query_name_internal.environment_set, QueryNameCtx, .name = "REDDO_HOME", .value = home_before);
}

// The top of the tree is its whole path, whichever slashes its setting has. The door finds the window by that path
static void reddo_top_checked(void)
{
    static Reddo read;
    char before[PATH_MAX_LEN];
    char full[PATH_MAX_LEN];
    char slashed[PATH_MAX_LEN];
    char name[] = "a.skeleton";
    char program[] = "reddo";
    char *words[2] = {program, name};
    const int had = reddo_setting_read(REDDO_SETTING_ROOT, before, EMBED_SIZEOF(before));
    const int whole = EMBED_CALL(query_capacity_path_internal.path_full, QueryCapacityPathCtx, .path = ".",
                                 .full = full, .capacity = EMBED_SIZEOF(full));
    VerbaLinea line = mmgr_line_over(slashed, EMBED_SIZEOF(slashed));
    EMBED_CALL(text_set_table.append_replace, TextSetCfg, .out = &line, .text = full, .set = "\\", .with = "/");
    (void)mmgr_line_finish(&line);
    (void)EMBED_CALL(query_name_internal.environment_set, QueryNameCtx, .name = REDDO_SETTING_ROOT, .value = slashed);
    check_that(whole && reddo_words_read(&read, 2, words) &&
                   EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = read.root, .other = full, .cap = PATH_MAX_LEN),
               "the top of the tree with other slashes is the whole path that the programs use");
    char animate[] = "--animate-mode";
    char unasked[] = "--no-save-prompt";
    char other[] = "--wrong";
    char *all[4] = {program, animate, name, unasked};
    char *wrong[3] = {program, name, other};
    char *two[3] = {program, name, name};
    static Reddo opened;
    static Reddo refused;
    check_that((read.animate_waits == 0) && (read.close_unasked == 0) && reddo_words_read(&opened, 4, all) &&
                   (opened.relative == name) && (opened.animate_waits == 1) && (opened.close_unasked == 1),
               "the options of a run stand before the file or after it");
    check_that(!reddo_words_read(&refused, 3, wrong) && !reddo_words_read(&refused, 3, two) &&
                   !reddo_words_read(&refused, 1, words),
               "another option, a second file and no file are a refusal");
    (void)EMBED_CALL(query_name_internal.environment_set, QueryNameCtx, .name = REDDO_SETTING_ROOT,
                     .value = had ? before : "");
}

// the command `name` of the door with its `count` words
static int reddo_door_asked(Reddo *reddo, const char *name, const char *const *words, unsigned int count)
{
    return EMBED_CALL(reddo_command_run, ReddoCfg, .reddo = reddo, .text = name, .words = words, .count = count);
}

// 1 where the next input of the queue is of the type `type` at the place `x`, `y`
static int reddo_driven_is(unsigned int type, int x, int y)
{
    Input next = {0};
    return reddo_drive_next(&next) && (next.type == type) && (next.x == x) && (next.y == y);
}

// The pointer and the keys that the door gives. The words that reddo refuses leave no input, and the inputs of a
// command come in their order
static void reddo_driven_checked(Reddo *reddo)
{
    Input next = {0};
    static const char *const s_place[] = {"300", "200"};
    static const char *const s_click[] = {"click"};
    static const char *const s_off[] = {"off"};
    check_that(!reddo_drive_next(&next), "with no command the queue is empty");
    check_that((reddo_door_asked(reddo, REDDO_COMMAND_POINTER, s_place, 2u) == 1) && window_hands.state()->own &&
                   reddo_driven_is(INPUT_MOVED, 300, 200) && !reddo_drive_next(&next),
               "a place moves the pointer there");
    reddo->pointer.x = 300;
    reddo->pointer.y = 200;
    check_that((reddo_door_asked(reddo, REDDO_COMMAND_POINTER, s_click, 1u) == 1) &&
                   reddo_driven_is(INPUT_DOWN, 300, 200) && reddo_driven_is(INPUT_UP, 300, 200) &&
                   !reddo_drive_next(&next),
               "a click presses and lets go where the pointer is");
    Input graph = {0};
    static const char *const s_tool[] = {"to", "tool", "reddo-play", "--speed", "0"};
    check_that(reddo_button_found(reddo, "reddo-play", &graph) &&
                   (reddo_door_asked(reddo, REDDO_COMMAND_POINTER, s_tool, 5u) == 1) && reddo_drive_next(&next) &&
                   (reddo_toolbar_hit(reddo, &next) == TOOLBAR_PLAY),
               "a tool by its command takes the pointer onto its button");
    while (reddo_drive_next(&next))
    {
    }
    static const char *const s_item[] = {"to", "item", "reddo-graph", "--speed", "0"};
    unsigned int level = 0u;
    unsigned int index = 0u;
    check_that((menus_levels() == 0u) && (reddo_door_asked(reddo, REDDO_COMMAND_POINTER, s_item, 5u) == 1) &&
                   reddo_drive_next(&next) && (reddo_menus_hit(reddo, &next, &level, &index) == WINDOW_HIT_MENU_TITLE),
               "an item by its command takes the pointer onto the title of its menu");
    while (reddo_drive_next(&next))
    {
    }
    check_that(reddo_title_pressed(reddo, "Window") &&
                   (reddo_door_asked(reddo, REDDO_COMMAND_POINTER, s_item, 5u) == 1) && reddo_drive_next(&next) &&
                   (reddo_menus_hit(reddo, &next, &level, &index) == WINDOW_HIT_MENU_ROW) && (level == 0u),
               "with that menu open the item takes the pointer onto its row");
    while (reddo_drive_next(&next))
    {
    }
    EMBED_CALL(reddo_menus_closed, ReddoCfg, .reddo = reddo);
    static const char *const s_missed[] = {"to", "item", "no-such-item"};
    check_that((reddo_door_asked(reddo, REDDO_COMMAND_POINTER, s_missed, 3u) == 0) && !reddo_drive_next(&next),
               "an item that no menu has is a refusal");
    static const char *const s_none[] = {"to", "tool", "no-such-tool"};
    static const char *const s_hand[] = {"--as", "one", "5", "5"};
    static const char *const s_wrong[] = {"5"};
    check_that((reddo_door_asked(reddo, REDDO_COMMAND_POINTER, s_none, 3u) == 0) &&
                   (reddo_door_asked(reddo, REDDO_COMMAND_POINTER, s_hand, 4u) == 0) &&
                   (reddo_door_asked(reddo, REDDO_COMMAND_POINTER, s_wrong, 1u) == 0) && !reddo_drive_next(&next),
               "a tool that is not there, a hand and a place of one number are refusals");
    check_that((reddo_door_asked(reddo, REDDO_COMMAND_POINTER, s_off, 1u) == 1) && !window_hands.state()->own,
               "off gives the pointer back");
    static const char *const s_lines[] = {"key Ctrl+Z", "text a\\\\b"};
    check_that(!reddo_drive_waits() && (reddo_door_asked(reddo, REDDO_COMMAND_INPUT, s_lines, 2u) == 1) &&
                   reddo_drive_waits() && reddo_drive_next(&next) && reddo_drive_waits() && (next.type == INPUT_KEY) &&
                   reddo_words_same(next.name, "Ctrl+Z") && reddo_drive_next(&next) && !reddo_drive_waits() &&
                   (next.type == INPUT_TEXT) && (next.size == 3ULL) && reddo_words_same(next.text, "a\\b") &&
                   !reddo_drive_next(&next),
               "the lines of a macro give a key and a text");
    static const char *const s_other[] = {"key F", "word F"};
    check_that((reddo_door_asked(reddo, REDDO_COMMAND_INPUT, s_other, 2u) == 0) &&
                   (reddo_door_asked(reddo, REDDO_COMMAND_INPUT, EMBED_NULL, 0u) == 0) && !reddo_drive_next(&next),
               "a line of another type refuses each line of its command");
}

// 1 where the whole paths `path` and `other` are the same
static int reddo_paths_same(const char *path, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = path, .other = other, .cap = PATH_MAX_LEN);
}

// The words of the command line read with no setting of the top, and then with one. With none, the top is the folder
// that the check runs in, as a person starts reddo there. With one, the top is the folder that the setting names
static void reddo_root_checked(Reddo *reddo)
{
    static char s_program[] = "reddo";
    static char s_file[] = "skel/dot.skeleton";
    char *words[] = {s_program, s_file};
    char here[PATH_MAX_LEN];
    char named[PATH_MAX_LEN];
    char path[PATH_MAX_LEN];
    check_that(EMBED_CALL(query_capacity_path_internal.path_full, QueryCapacityPathCtx, .path = ".", .full = here,
                          .capacity = EMBED_SIZEOF(here)),
               "the folder of the run has a whole path");
    // an empty setting reads as no setting
    (void)EMBED_CALL(query_name_internal.environment_set, QueryNameCtx, .name = REDDO_SETTING_ROOT, .value = "");
    EMBED_CALL(root_internal.full, JupyterRootCtx, .root = here, .relative = s_file, .joined = path);
    check_that(reddo_words_read(reddo, 2, words) && reddo_paths_same(reddo->root, here) &&
                   reddo_paths_same(reddo->path, path),
               "with no setting of the top, the top is the folder that reddo starts in");
    check_folder("reddo_top", named);
    (void)EMBED_CALL(query_name_internal.environment_set, QueryNameCtx, .name = REDDO_SETTING_ROOT, .value = named);
    check_that(reddo_words_read(reddo, 2, words) && reddo_paths_same(reddo->root, named),
               "a setting of the top names the top");
    (void)EMBED_CALL(query_name_internal.environment_set, QueryNameCtx, .name = REDDO_SETTING_ROOT, .value = "");
    check_that(!reddo_words_read(reddo, 1, words), "no path of a file is a refusal");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    Reddo *const reddo = &s_reddo;
    test_clock_set(10000ULL);
    (void)pool_made(POOL_BYTES);
    if (reddo_tab_ran())
    {
        return 0;
    }
    // no paint of the lattice wakes a window, as the check opens none
    EMBED_CALL(embed_atomic_word_table.store, EmbedAtomicWordStoreCfg, .word = &reddo->ended, .value = 1u);
    reddo->monitor_width = CHECK_MONITOR_WIDTH;
    reddo->monitor_height = CHECK_MONITOR_HEIGHT;
    check_that(EMBED_CALL(window_block_size.init, BlockSizeCfg, .pages = window_block_pages(),
                          .width = reddo->monitor_width, .height = reddo->monitor_height),
               "the block is reserved for the monitor");
    char error_text[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(error_text, EMBED_SIZEOF(error_text));
    // the catalog read first, as main.c reads it: each tool of the strip runs only a command of the catalog
    if (!EMBED_CALL(command_line_commands.read, CommandsCfg, .err_msg = &why) ||
        !EMBED_CALL(window_glyphs.init, GlyphsCfg, .faces = window_glyph_faces(), .err_msg = &why))
    {
        (void)mmgr_line_finish(&why);
        check_that(0, error_text);
        return check_ended();
    }
    EMBED_CALL(window_icons.init, IconsCfg, .shapes = reddo_icons, .shapes_count = REDDO_ICONS_COUNT);
    EMBED_CALL(palette_scheme.own_init, PaletteCfg, .own = &reddo->palette_own, .scheme = SCHEME_DARK);
    reddo->palette = &reddo->palette_own.colors;
    check_that(EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = command_line_message("menu.window.reddo-setup"),
                          .other = "Setup", .cap = LABEL_MAX_LEN) &&
                   EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = command_line_message("window.close"), .other = "Close",
                              .cap = LABEL_MAX_LEN),
               "the messages of reddo and of the library read from one catalog");
    reddo_root_checked(reddo);
    if (!reddo_skeleton_opened(reddo))
    {
        return check_ended();
    }
    check_that(EMBED_CALL(reddo_chrome_begun, ReddoCfg, .reddo = reddo), "the chrome of reddo begins");
    check_that(reddo->frame.single_view && (reddo->frame.top_menu_tools_count == 0u),
               "the frame of reddo holds one view and no tools in the bar");
    check_that(reddo->chrome.side_menu.tools_count == REDDO_TOOLS, "the strip holds the seven tools of reddo");
    check_that(EMBED_CALL(reddo_chrome_sized, ReddoCfg, .reddo = reddo, .width = REDDO_TEST_WIDTH,
                          .height = REDDO_TEST_HEIGHT, .scale = 100),
               "the chrome takes the first size");
    check_that((reddo->frame.width == REDDO_TEST_WIDTH) && (reddo->frame.height == REDDO_TEST_HEIGHT) &&
                   !reddo->chrome.claim.autohidden,
               "the first size makes the claim, and the claim takes no edge");
    // the frame that follows the first size shows the editor on the view, as reddo_sized does
    reddo_viewed(reddo);
    reddo_waited(reddo, AUTOHIDE_ANIMATION_MS + 1ULL);
    reddo_rested(reddo, REDDO_TEST_MIDDLE_X, REDDO_TEST_MIDDLE_Y);
    check_that((reddo->frame.top_menu.height > 0) && (reddo->frame.top_menu.y >= 0) &&
                   (reddo->frame.side_menu.width > 0) && (reddo->frame.side_menu.x >= 0) &&
                   (reddo->frame.status.height > 0) &&
                   ((reddo->frame.status.y + reddo->frame.status.height) <= (int)REDDO_TEST_HEIGHT),
               "with the pointer in the view, the bar, the strip and the status bar stay on the window");
    // the check has no system window, as reddo has none while the system makes it
    reddo->owed = 0;
    const Input focus = {.type = INPUT_FOCUS};
    s_reddo_events.input(&(EachInputCfg){.context = reddo, .input = &focus});
    check_that((reddo->system == EMBED_NULL) && !reddo->owed,
               "a focus that comes before the window is there changes nothing");
    reddo_top_checked();
    reddo_hits_checked(reddo);
    reddo_pointer_checked(reddo);
    reddo_tips_checked(reddo);
    reddo_menus_checked(reddo);
    reddo_recent_checked(reddo);
    reddo_toolbar_checked(reddo);
    reddo_strip_checked(reddo);
    reddo_driven_checked(reddo);
    reddo_console_checked(reddo);
    reddo_help_checked(reddo);
    reddo_tab_checked(reddo);
    reddo_tab_start_checked(reddo);
    reddo_status_checked(reddo);
    reddo_preferences_checked(reddo);
    reddo_rate_checked(reddo);
    reddo_hotkeys_checked(reddo);
    reddo_animate_hotkeys_checked(reddo);
    reddo_bone_hotkeys_checked(reddo);
    reddo_unsaved_checked(reddo);
    reddo_unsaved_refused_checked(reddo);
    EMBED_CALL(reddo_chrome_ended, ReddoCfg, .reddo = reddo);
    EMBED_CALL(reddo_skeleton_editor.closed, ReddoSkeletonEditorCfg, .key = reddo->view_key);
    EMBED_CALL(reddo_text.closed, ReddoTextCfg, .key = reddo->view_key);
    EMBED_CALL(window_glyphs.free, GlyphsCfg);
    EMBED_CALL(window_block_size.free, BlockSizeCfg);
    return check_ended();
}

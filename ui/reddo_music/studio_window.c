// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// studio_window.c: the window of the studio (studio.h), by the calls of the window library in the order of reddo
// (ui/reddo/reddo.c). The chrome of the library has the bar, the strip and the status bar. The studio is a view in the
// work of the library, and its table of calls takes the inputs there (studio_work.c).
//
// Each frame takes the commands of the door, steps the song and ticks the chrome. It draws where the window owes it
#include "studio.h"

#include "../../includes/reddo/window/driven.h"
#include "../../includes/reddo/window/pace.h"
#include "base/arith/arith.h"
#include "base/system_calls/query_calls.h"
#include "base/system_calls/system_calls.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "platform/platform_pool.h"
#include "program/machine/reach.h"
#include "reddo/icon/reddo_icon.h"
#include "reddo/icon/reddo_icons.h"
#include "text/messages/messages.h"
#include "window/bar_mark.h"
#include "window/block.h"
#include "window/controls.h"
#include "window/faces.h"
#include "window/glyphs.h"
#include "window/hits.h"
#include "window/icons.h"
#include "window/lights.h"
#include "window/pages.h"
#include "window/path_icon.h"
#include "window/side_menu.h"
#include "window/tip.h"
#include "window/window_ground.h"
#include "window/window_hands.h"

// the time and the distance of a double press, those of the main window of tab
#define DOUBLE_CLICK_MS 500ULL
#define CLICK_ADJACENT 4
// the rectangles that the caption gives way to: the titles, the open menus and the row under them
#define HIT_CLIENTS (MENUBAR_TITLES + MENUBAR_MENU_LEVELS + 1u)

static StudioWindow s_window;

StudioWindow *studio_window(void)
{
    return &s_window;
}

void studio_said(const char *id, const char *text, int failed)
{
    VerbaLinea line = mmgr_line_over(s_window.said, EMBED_SIZEOF(s_window.said));
    command_line_message_put(&(MessageCfg){.id = id,
                                           .out = &line,
                                           .names = (const char *const[]){"text"},
                                           .values = (const char *const[]){(text != EMBED_NULL) ? text : ""},
                                           .count = 1u});
    (void)mmgr_line_finish(&line);
    s_window.said_failed = failed;
    s_window.owed = 1;
}

// `text` on the errors of the terminal, as the window is not there to say it
static int window_refused(const char *text)
{
    char out[ERR_MSG_MAX_LEN];
    VerbaLinea line = mmgr_line_over(out, EMBED_SIZEOF(out));
    mmgr_line_put(&line, text);
    mmgr_line_ch(&line, '\n');
    const embed_word length = mmgr_line_finish(&line);
    EMBED_CALL(query_errors_internal.terminal_write, QueryErrorsCtx, .errors = 1, .text = out, .length = length);
    return 0;
}

void studio_woken(void)
{
    if ((s_window.system != EMBED_NULL) &&
        (EMBED_CALL(embed_atomic_word_table.load, EmbedAtomicWordLoadCfg, .word = &s_window.ended) == 0u))
    {
        EMBED_CALL(system_table.wake, SystemCfg, .system = s_window.system);
    }
}

void studio_window_closed(void)
{
    s_window.closes = 1;
    studio_woken();
}

// ---- the chrome ----

static unsigned int chrome_hit(const Input *input)
{
    Rect client[HIT_CLIENTS];
    ViewHits hits = {.client = client, .clients = studio_menus_clients(client)};
    client[hits.clients] = s_window.frame.tool_row;
    hits.clients += 1u;
    EMBED_CALL(window_chrome.hits, WindowChromeCfg, .chrome_read = &s_window.chrome, .frame_read = &s_window.frame,
               .hits = &hits, .mark = EMBED_CALL(window_bar_mark.rect, BarMarkCfg, .frame = &s_window.frame),
               .time_ms = clock_milliseconds());
    return EMBED_CALL(window_chrome.hit_of, WindowChromeCfg, .hits_read = &hits, .x = input->x, .y = input->y);
}

// the tool of the strip at the place of `input`: 1 with its place in `at`
static int strip_hit(const Input *input, unsigned int *at)
{
    return EMBED_CALL(side_menu_frame.hit, SideMenuFrameCfg, .side_menu_read = &s_window.chrome.side_menu,
                      .frame = &s_window.frame, .x = input->x, .y = input->y, .at_pointer = at) &&
           (*at < STUDIO_TOOLS);
}

static void tip_cleared(void)
{
    s_window.owed = EMBED_CALL(tip_pointer.point, TipPointCfg, .label = EMBED_NULL, .time_ms = clock_milliseconds()) ||
                    s_window.owed;
}

// the parts laid out for a size and the scale of the system. A size that the block refuses keeps the one before
static int chrome_sized(unsigned int width, unsigned int height, int scale)
{
    if ((!EMBED_CALL(frame_buffer_framebuffer.ready, FramebufferCfg) &&
         !EMBED_CALL(block_framebuffer.init, BlockFramebufferCfg, .width = width, .height = height)) ||
        !EMBED_CALL(frame_buffer_framebuffer.fits, FramebufferCfg, .width = width, .height = height) ||
        !EMBED_CALL(window_chrome.taken, WindowChromeCfg, .chrome = &s_window.chrome, .width = width, .height = height))
    {
        return 0;
    }
    studio_menus_shut();
    (void)EMBED_CALL(block_framebuffer.fit, BlockFramebufferCfg, .width = width, .height = height);
    (void)EMBED_CALL(
        window_chrome.resized, WindowChromeCfg, .chrome = &s_window.chrome, .frame = &s_window.frame,
        .ground = EMBED_CALL(frame_buffer_framebuffer.raster, FramebufferCfg, .at = FRAMEBUFFER_BACKGROUND),
        .ground_next = EMBED_CALL(frame_buffer_framebuffer.raster, FramebufferCfg, .at = FRAMEBUFFER_BACKGROUND_NEXT),
        .palette = s_window.palette, .menubar = &s_window.menubar, .width = width, .height = height,
        .scale = (scale > 0) ? scale : SCALE_ONE, .time_ms = clock_milliseconds());
    (void)EMBED_CALL(window_chrome.claim, WindowChromeCfg, .chrome = &s_window.chrome, .frame = &s_window.frame,
                     .palette = s_window.palette, .menubar = &s_window.menubar, .on = 1,
                     .time_ms = clock_milliseconds());
    studio_menus_laid();
    s_window.owed = 1;
    return 1;
}

void studio_remade(int row)
{
    // a tip has the texts of the catalog before
    tip_cleared();
    s_window.frame.tool_row_shown = row;
    if (s_window.frame.width != 0u)
    {
        (void)chrome_sized(s_window.frame.width, s_window.frame.height, s_window.frame.scale);
    }
}

static void chrome_ticked(void)
{
    if (s_window.frame.width == 0u)
    {
        return;
    }
    const unsigned long long now_ms = clock_milliseconds();
    studio_menus_ticked();
    s_window.owed =
        EMBED_CALL(window_chrome_ground_table.shown, WindowChromeCfg, .chrome = &s_window.chrome) || s_window.owed;
    const unsigned int bits =
        EMBED_CALL(window_chrome.tick, WindowChromeCfg, .chrome = &s_window.chrome, .frame = &s_window.frame,
                   .palette = s_window.palette, .menubar = &s_window.menubar, .buttons_more_read = EMBED_NULL,
                   .menu_open = menus_levels() > 0u, .time_ms = now_ms);
    s_window.owed = ((bits & WINDOW_CHROME_OWED) != 0u) || s_window.owed;
    s_window.owed = EMBED_CALL(tip_time.tick, TipCfg, .time_ms = now_ms) || s_window.owed;
}

// the tools with their part or their layout on show have their light
static void strip_lit(void)
{
    SideMenu *const strip = &s_window.chrome.side_menu;
    strip->panes->collapsed = 0;
    strip->panes->displayed = SIDE_MENU_NONE;
    strip->panes->foot = SIDE_MENU_NONE;
    strip->panes->right = SIDE_MENU_NONE;
    strip->window_lit = 0u;
    for (unsigned int at = 0u; at < STUDIO_TOOLS; at += 1u)
    {
        strip->window_lit |= studio_command_lit(g_studio_tools[at].command) ? (1u << at) : 0u;
    }
}

static const char *title_read(void)
{
    static char s_title[PATH_MAX_LEN + LABEL_MAX_LEN];
    const Studio *const at = studio();
    VerbaLinea line = mmgr_line_over(s_title, EMBED_SIZEOF(s_title));
    const char *const name = command_line_message("music.window.name");
    if (at->path[0] == '\0')
    {
        mmgr_line_put(&line, name);
    }
    else
    {
        command_line_message_put(&(MessageCfg){.id = "music.window.title",
                                               .out = &line,
                                               .names = (const char *const[]){"path", "name"},
                                               .values = (const char *const[]){at->path, name},
                                               .count = 2u});
    }
    (void)mmgr_line_finish(&line);
    return s_title;
}

static void window_drawn(void)
{
    const unsigned long long now_ms = clock_milliseconds();
    s_window.owed = 0;
    s_window.chrome.covered = s_window.frame.editor;
    (void)EMBED_CALL(window_chrome.ground, WindowChromeCfg, .chrome = &s_window.chrome, .frame_read = &s_window.frame,
                     .palette = s_window.palette, .raster = s_window.raster, .time_ms = now_ms);
    EMBED_CALL(window_chrome.panes, WindowChromeCfg, .chrome = &s_window.chrome, .frame_read = &s_window.frame,
               .palette = s_window.palette, .raster = s_window.raster, .time_ms = now_ms);
    strip_lit();
    const WindowStatus status = {.path = "",
                                 .indent_tabs = -1,
                                 .notice = (s_window.said[0] != '\0') ? s_window.said : EMBED_NULL,
                                 .notice_failed = s_window.said_failed,
                                 .notice_alone = 1};
    EMBED_CALL(window_chrome.parts, WindowChromeCfg, .chrome = &s_window.chrome, .frame_read = &s_window.frame,
               .palette = s_window.palette, .raster = s_window.raster, .title = title_read(), .top_tools = EMBED_NULL,
               .marked = TOP_MENU_TOOL_NONE, .focused = 1, .status = &status, .time_ms = now_ms);
    EMBED_CALL(window_menubar_glyphs_frame.titles_draw, WindowMenubarGlyphsFrameCfg, .menubar_read = &s_window.menubar,
               .raster = s_window.raster, .palette = s_window.palette, .frame = &s_window.frame);
    EMBED_CALL(window_work.draw, WorkCfg, .work_read = &s_window.work, .frame = &s_window.frame,
               .raster = s_window.raster, .palette = s_window.palette);
    // the open menus go over every part, and the tip over them
    EMBED_CALL(window_menubar_glyphs_frame.menus_draw, WindowMenubarGlyphsFrameCfg, .menubar_read = &s_window.menubar,
               .raster = s_window.raster, .palette = s_window.palette, .frame = &s_window.frame);
    // the frame's size is pixels, well inside an int
    const Rect whole = {0, 0, (int)s_window.frame.width, (int)s_window.frame.height};
    EMBED_CALL(tip_raster.draw, TipRasterCfg, .raster = s_window.raster, .palette = s_window.palette, .bounds = whole,
               .scale = s_window.frame.scale);
    reddo_raster_sent(&(ReddoSentCfg){.system = s_window.system,
                                      .raster = s_window.raster,
                                      .kept = &s_window.kept,
                                      .part = whole,
                                      .border_active = STUDIO_BORDER_ACTIVE,
                                      .border_inactive = s_window.palette->line});
}

// ---- the frame ----

static int door_run(const char *command, const char *const *words, unsigned int count)
{
    s_window.owed = 1;
    return studio_command_ran(command, words, count, 0);
}

static unsigned long long sooner(unsigned long long one, unsigned long long other)
{
    return ((other != 0ULL) && ((one == 0ULL) || (other < one))) ? other : one;
}

static void window_paced(void)
{
    if (s_window.chrome.autohide_moving || s_window.chrome.buttons_moving)
    {
        reddo_pace_given(REDDO_PACER_REFRESH);
        return;
    }
    const unsigned long long now_ms = clock_milliseconds();
    unsigned long long deadlines[WINDOW_CHROME_WAKES];
    EMBED_CALL(window_chrome.deadlines, WindowChromeCfg, .chrome_read = &s_window.chrome,
               .buttons_more_read = EMBED_NULL, .deadlines_out = deadlines, .time_ms = now_ms);
    unsigned long long next_ms = sooner(EMBED_CALL(window_tip_read.deadline_ms, TipCfg), menus_rest_due());
    next_ms = sooner(next_ms, window_hands.due_ms());
    next_ms = sooner(next_ms, s_window.step_due_ms);
    for (unsigned int at = 0u; at < WINDOW_CHROME_WAKES; at += 1u)
    {
        next_ms = sooner(next_ms, deadlines[at]);
    }
    reddo_pace_given(reddo_pace_until(next_ms, now_ms));
}

static void window_framed(void)
{
    // The frame of the last input of a command takes the commands that wait. A press must land where the pointer goes,
    // and thus they wait for the end of its glide too
    if (!reddo_drive_waits() && (window_hands.due_ms() == 0ULL))
    {
        (void)reach_take(&(ReachCfg){.run = door_run});
    }
    s_window.step_due_ms = studio_stepped(clock_milliseconds());
    chrome_ticked();
    // Windows gives the first size while the window opens, and no window takes a picture then. The frame stays owed
    if (s_window.owed && (s_window.system != EMBED_NULL) && (s_window.frame.width != 0u) &&
        (s_window.raster != EMBED_NULL) && (s_window.raster->pixels != EMBED_NULL))
    {
        window_drawn();
    }
    studio_piano_framed();
    // the keyboard closes before the window that it is over
    if (s_window.closes && (s_window.system != EMBED_NULL) && studio_piano_ended())
    {
        s_window.closes = 0;
        EMBED_CALL(system_table.close, SystemCfg, .system = s_window.system);
        return;
    }
    window_paced();
}

// ---- the pointer ----

static void pointer_placed(const Input *input)
{
    Pointer *const pointer = &s_window.pointer;
    const int off = input->type == INPUT_LEFT;
    unsigned int shape = pointer->shape;
    // a drag keeps the shape that it began with
    if (!off && (studio()->held == STUDIO_NONE))
    {
        unsigned int at = 0u;
        shape = studio_menus_holds(input)
                    ? POINTER_ARROW
                    : EMBED_CALL(window_chrome.pointer_shape, WindowChromeCfg, .hit = chrome_hit(input));
        shape = (shape == POINTER_SHAPES) ? (strip_hit(input, &at) ? POINTER_HAND : studio_shape(input->x, input->y))
                                          : shape;
    }
    (void)EMBED_CALL(pointer_place_table.place, PointerPlaceCfg, .pointer = pointer, .x = off ? pointer->x : input->x,
                     .y = off ? pointer->y : input->y, .shape = shape, .shown = !off);
}

void studio_pointer_sent(void)
{
    const System *floating = EMBED_NULL;
    Pointer *const over = studio_piano_pointed(&floating);
    Pointer *const pointer = (over != EMBED_NULL) ? over : &s_window.pointer;
    const System *const system = (over != EMBED_NULL) ? floating : s_window.system;
    const int scale = s_window.frame.scale;
    const Rect part = EMBED_CALL(window_pointer_read.rect, PointerReadCfg, .pointer_read = pointer, .scale = scale);
    if (!pointer->shown || (part.width <= 0) || (part.height <= 0))
    {
        if (s_window.shown_sent)
        {
            EMBED_CALL(window_system_pointer.put, SystemPointerCfg, .at = 0u, .system_read = system, .shown = 0);
            s_window.shown_sent = 0;
        }
        return;
    }
    const Color *const picture = EMBED_CALL(pointer_raster.picture, PointerRasterCfg, .pointer = pointer,
                                            .palette = s_window.palette, .scale = scale);
    const int pictured = s_window.shown_sent && (s_window.pointer_sent == pointer) &&
                         (s_window.shape_sent == pointer->shape) && (s_window.bakes_sent == pointer->sheet.bakes) &&
                         (s_window.scale_sent == scale);
    // the sides of a picture are a few dozen pixels
    EMBED_CALL(window_system_pointer.put, SystemPointerCfg, .at = 0u, .system_read = system,
               .picture = pictured ? EMBED_NULL : picture, .width = (unsigned int)part.width,
               .height = (unsigned int)part.height, .x = part.x, .y = part.y, .shown = 1);
    s_window.pointer_sent = pointer;
    s_window.shape_sent = pointer->shape;
    s_window.bakes_sent = pointer->sheet.bakes;
    s_window.scale_sent = scale;
    s_window.shown_sent = 1;
}

// the tip of a tool of the strip: the label of its command with its keys
static void tip_pointed(const Input *input)
{
    unsigned int at = 0u;
    CommandLineItem item;
    if ((menus_levels() != 0u) || !strip_hit(input, &at) ||
        !menus_named(&(MenusCfg){.name = g_studio_tools[at].command, .item = &item}))
    {
        tip_cleared();
        return;
    }
    const Rect anchor = EMBED_CALL(window_side_menu.button, SideMenuCfg, .side_menu_read = &s_window.chrome.side_menu,
                                   .frame = &s_window.frame, .at = at);
    s_window.owed = EMBED_CALL(tip_pointer.point, TipPointCfg, .label = item.label, .keys = item.keys, .anchor = anchor,
                               .beside = 1, .time_ms = clock_milliseconds()) ||
                    s_window.owed;
}

static void chrome_moved(const Input *input)
{
    const Rect mark = EMBED_CALL(window_bar_mark.rect, BarMarkCfg, .frame = &s_window.frame);
    const unsigned int bits =
        EMBED_CALL(window_chrome.move, WindowChromeCfg, .chrome = &s_window.chrome, .frame = &s_window.frame,
                   .palette = s_window.palette, .menubar = &s_window.menubar, .menu_open = menus_levels() > 0u,
                   .mark = mark, .x = input->x, .y = input->y, .time_ms = clock_milliseconds());
    s_window.owed = (bits != 0u) || s_window.owed;
    tip_pointed(input);
    studio_menus_moved(input);
}

// a press where the chrome takes it: a control, the caption, a border, or a tool of the strip
static int chrome_pressed(const Input *input)
{
    const unsigned int hit = chrome_hit(input);
    (void)EMBED_CALL(window_chrome.press, WindowChromeCfg, .chrome = &s_window.chrome, .frame_read = &s_window.frame,
                     .hit = hit, .x = input->x, .y = input->y, .time_ms = clock_milliseconds());
    unsigned int at = 0u;
    if (hit != HIT_CLIENT)
    {
        return 1;
    }
    if ((input->button != BUTTON_LEFT) || !strip_hit(input, &at))
    {
        return 0;
    }
    // the tools are fewer than an int counts
    EMBED_CALL(window_chrome.tool_press, WindowChromeCfg, .chrome = &s_window.chrome, .frame_read = &s_window.frame,
               .at = (int)at, .time_ms = clock_milliseconds());
    (void)studio_command_ran(g_studio_tools[at].command, EMBED_NULL, 0u, 1);
    return 1;
}

static void chrome_released(const Input *input)
{
    const unsigned int pressed = s_window.chrome.pressed;
    s_window.chrome.pressed = (input->button != BUTTON_RIGHT) ? HIT_CLIENT : pressed;
    EMBED_CALL(window_chrome.release, WindowChromeCfg, .chrome = &s_window.chrome, .frame_read = &s_window.frame,
               .buttons_more = EMBED_NULL, .time_ms = clock_milliseconds());
    // a control pressed and let go over itself acts
    if ((input->button != BUTTON_RIGHT) && (pressed != HIT_CLIENT) && (chrome_hit(input) == pressed))
    {
        const unsigned int act =
            (pressed == HIT_MINIMIZE) ? ACT_MINIMIZE : ((pressed == HIT_MAXIMIZE) ? ACT_MAXIMIZE : ACT_CLOSE);
        EMBED_CALL(system_table.act, SystemCfg, .system = s_window.system, .act = act);
    }
}

// ---- the inputs ----

// the presses in a row, as those of reddo count
static void clicks_counted(const Input *input)
{
    const unsigned long long now_ms = clock_milliseconds();
    const int across = input->x - s_window.clicked_x;
    const int down = input->y - s_window.clicked_y;
    const int adjacent = (across <= CLICK_ADJACENT) && (across >= -CLICK_ADJACENT) && (down <= CLICK_ADJACENT) &&
                         (down >= -CLICK_ADJACENT);
    const int again = adjacent && (input->button == s_window.clicked_button) && (now_ms <= s_window.click_deadline_ms);
    s_window.clicks = again ? (s_window.clicks + 1u) : 1u;
    s_window.clicked_button = input->button;
    s_window.clicked_x = input->x;
    s_window.clicked_y = input->y;
    s_window.click_deadline_ms = now_ms + DOUBLE_CLICK_MS;
}

// a press that neither a menu nor the chrome takes goes to the view of the studio
static void view_pressed(const Input *input)
{
    const unsigned int index = EMBED_CALL(window_work.hit, WorkCfg, .work_read = &s_window.work,
                                          .frame = &s_window.frame, .x = input->x, .y = input->y);
    if (input->button == BUTTON_LEFT)
    {
        // the toolbar has a row of its own over the work, and its buttons are spots of the view too
        const int row = index == WORK_OUTSIDE;
        (void)EMBED_CALL(window_work.press, WorkCfg, .work = &s_window.work, .frame = &s_window.frame,
                         .index = row ? studio_spot_index(input->x, input->y) : index, .x = input->x, .y = input->y,
                         .mods = input->mods, .clicks = s_window.clicks);
    }
}

// A key goes to an open menu first, then to the keys that play notes, and then to the command that has it
static void key_given(const Input *input)
{
    tip_cleared();
    if ((menus_levels() != 0u) && studio_menus_keyed(input->name))
    {
        return;
    }
    if (EMBED_CALL(window_work.key, WorkCfg, .work = &s_window.work, .frame = &s_window.frame, .name = input->name) ==
        (int)WORK_PASSED)
    {
        (void)studio_menus_keyed(input->name);
    }
}

void studio_input(const Input *input)
{
    // The system can give the focus while it makes the window. A leave of the system does not take away a pointer that
    // the door drives
    if ((s_window.system == EMBED_NULL) || ((input->type == INPUT_LEFT) && window_hands.state()->own))
    {
        return;
    }
    const int held = studio()->held != STUDIO_NONE;
    if (input->type <= INPUT_WHEEL)
    {
        pointer_placed(input);
        studio_pointer_sent();
    }
    switch (input->type)
    {
    case INPUT_DOWN:
        tip_cleared();
        clicks_counted(input);
        if (held || !(studio_menus_pressed(input) || chrome_pressed(input)))
        {
            view_pressed(input);
        }
        s_window.owed = 1;
        break;
    case INPUT_UP:
        chrome_released(input);
        EMBED_CALL(window_work.released, WorkCfg, .work = &s_window.work, .frame = &s_window.frame, .x = input->x,
                   .y = input->y);
        s_window.owed = 1;
        break;
    case INPUT_MOVED:
        if (held)
        {
            (void)EMBED_CALL(window_work.moved, WorkCfg, .work = &s_window.work, .frame = &s_window.frame,
                             .x = input->x, .y = input->y, .mods = input->mods);
            break;
        }
        chrome_moved(input);
        break;
    case INPUT_LEFT:
        tip_cleared();
        EMBED_CALL(window_chrome.leave, WindowChromeCfg, .chrome = &s_window.chrome, .frame_read = &s_window.frame,
                   .time_ms = clock_milliseconds());
        s_window.owed = 1;
        break;
    case INPUT_WHEEL:
        if (!studio_menus_wheeled(input))
        {
            (void)EMBED_CALL(window_work.wheel, WorkCfg, .work = &s_window.work, .frame = &s_window.frame,
                             .x = input->x, .y = input->y, .rows = input->rows, .mods = input->mods);
        }
        break;
    case INPUT_KEY:
        key_given(input);
        break;
    default:
        studio_key_held(input);
        break;
    }
    window_framed();
}

static void event_input(const EachInputCfg *args)
{
    studio_input(args->input);
}

static void event_woken(void *context)
{
    (void)context;
    window_framed();
    window_hands.glide();
    Input driven;
    while (reddo_drive_next(&driven))
    {
        if (studio_piano_driven(&driven))
        {
            // the pointer of this window shows the place over the keyboard too
            pointer_placed(&driven);
            studio_pointer_sent();
            window_framed();
        }
        else
        {
            studio_input(&driven);
        }
    }
    window_paced();
}

static void event_sized(const EachWidthHeightScaleCfg *args)
{
    (void)chrome_sized(args->width, args->height, args->scale);
    // the window has no picture at its new size
    reddo_kept_lost(&s_window.kept);
    studio_pointer_sent();
    window_framed();
}

static void event_closing(void *context)
{
    (void)context;
    if (studio_leaves())
    {
        studio_window_closed();
    }
    s_window.owed = 1;
}

static unsigned int event_hit(const EachInputCfg *args)
{
    return chrome_hit(args->input);
}

static void event_displayed(const CallbackCfgEachDisplayedCfg *args)
{
    EMBED_CALL(window_chrome.shown, WindowChromeCfg, .chrome = &s_window.chrome, .on = args->displayed,
               .time_ms = clock_milliseconds());
    s_window.owed = 1;
    window_framed();
}

static void motion_read(void)
{
    s_window.chrome.motion_system =
        EMBED_CALL(window_system_position.motion_reduce, SystemPositionCfg, .system_read = s_window.system);
    EMBED_CALL(window_chrome.motion, WindowChromeCfg, .chrome = &s_window.chrome, .frame = &s_window.frame,
               .palette = s_window.palette, .menubar = &s_window.menubar, .time_ms = clock_milliseconds());
    s_window.owed = 1;
}

static void event_motion(void *context)
{
    (void)context;
    motion_read();
    window_framed();
}

// ---- the open and the close ----

static const SystemEvents s_events = {
    .sized = event_sized,
    .input = event_input,
    .woken = event_woken,
    .closing = event_closing,
    .hit = event_hit,
    .displayed = event_displayed,
    .motion = event_motion,
};

static int chrome_begun(void)
{
    window_hands.begin();
    EMBED_CALL(lights_table.display, LightsCfg, .width = s_window.monitor_width, .height = s_window.monitor_height);
    s_window.raster = EMBED_CALL(frame_buffer_framebuffer.raster, FramebufferCfg, .at = 0u);
    if (!EMBED_CALL(window_chrome.begin, WindowChromeCfg, .chrome = &s_window.chrome, .tools = g_studio_tools,
                    .tools_count = STUDIO_TOOLS, .panes = &s_window.panes, .time_ms = clock_milliseconds()))
    {
        return 0;
    }
    for (unsigned int at = 0u; at < STUDIO_TOOLS; at += 1u)
    {
        EMBED_CALL(window_side_menu.dock_set, SideMenuCfg, .side_menu = &s_window.chrome.side_menu, .at = at,
                   .dock = TOOL_DOCK_OWN);
    }
    // the bar, the strip and the status bar stay on show
    s_window.chrome.autohide_wanted = 0;
    s_window.chrome.strip_edge = 0;
    s_window.frame.single_view = 1;
    s_window.frame.tool_row_shown = studio()->layout.row;
    s_window.frame.top_menu_tools_count = 0u;
    studio_menus_begun();
    EMBED_CALL(window_tip.init, TipCfg);
    EMBED_CALL(window_pointer.init, PointerCfg, .pointer = &s_window.pointer);
    // no shape is POINTER_SHAPES. Thus the first send carries the picture
    s_window.shape_sent = POINTER_SHAPES;
    window_ground_waking(studio_woken);
    return 1;
}

static int parts_taken(void)
{
    EMBED_CALL(system_width.display_max, SystemWidthCfg, .width = &s_window.monitor_width,
               .height = &s_window.monitor_height);
    if (!EMBED_CALL(window_block_size.init, BlockSizeCfg, .pages = window_block_pages(),
                    .width = s_window.monitor_width, .height = s_window.monitor_height))
    {
        return window_refused(command_line_message("window.block-not-there"));
    }
    char reason[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    if (!EMBED_CALL(window_glyphs.init, GlyphsCfg, .faces = window_glyph_faces(), .err_msg = &why))
    {
        (void)mmgr_line_finish(&why);
        return window_refused(reason);
    }
    EMBED_CALL(window_icons.init, IconsCfg, .shapes = reddo_icons, .shapes_count = REDDO_ICONS_COUNT);
    EMBED_CALL(palette_scheme.own_init, PaletteCfg, .own = &s_window.palette_own, .scheme = SCHEME_DARK);
    s_window.palette = &s_window.palette_own.colors;
    return chrome_begun() || window_refused(command_line_message("window.block-not-there"));
}

// the window opened over three quarters of the largest monitor, at its middle, with the view of the studio in its work
static int system_opened(void)
{
    const unsigned int width = (s_window.monitor_width * 3u) / 4u;
    const unsigned int height = (s_window.monitor_height * 3u) / 4u;
    // a window inside a monitor has sides far below the range of an int
    const WindowPosition place = {(int)((s_window.monitor_width - width) / 2u),
                                  (int)((s_window.monitor_height - height) / 2u), width, height, 0};
    char reason[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    EMBED_CALL(window_work.init, WorkCfg, .work = &s_window.work);
    s_window.system = EMBED_CALL(system_position_title.open, SystemPositionTitleCfg, .place = &place,
                                 .title = command_line_message("music.window.name"), .events = &s_events,
                                 .context = &s_window, .err_msg = &why);
    if (s_window.system == EMBED_NULL)
    {
        (void)mmgr_line_finish(&why);
        return window_refused(reason);
    }
    motion_read();
    // Windows gives the size while the window opens. The other systems give it with the first events
    if ((s_window.frame.scale == 0) &&
        !chrome_sized(width, height,
                      EMBED_CALL(window_system_position.scale, SystemPositionCfg, .system_read = s_window.system)))
    {
        return window_refused(command_line_message("window.block-not-there"));
    }
    EMBED_CALL(window_work.open, WorkCfg, .work = &s_window.work, .table = studio_work_table(),
               .frame = &s_window.frame);
    return 1;
}

static int door_opened(void)
{
    char root[PATH_MAX_LEN] = "";
    char reason[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    // the door finds a window by the whole path of its folder
    (void)EMBED_CALL(query_capacity_path_internal.path_full, QueryCapacityPathCtx, .path = ".", .full = root,
                     .capacity = EMBED_SIZEOF(root));
    s_window.door = reach_open(&(ReachCfg){.root = root, .woken = studio_woken, .err_msg = &why});
    if (!s_window.door)
    {
        (void)mmgr_line_finish(&why);
        return window_refused(reason);
    }
    return 1;
}

// the icons of the program, which the system copies. The window goes on without them where the pool has no cell
static void icon_given(void)
{
    Raster title;
    Raster taskbar;
    if (EMBED_CALL(path_icon.window, PathIconCfg, .icon = &s_reddo_icon, .title = &title, .taskbar = &taskbar,
                   .owner = g_game_owner))
    {
        EMBED_CALL(system_title_icon.icon, SystemTitleIconCfg, .system = s_window.system, .title_icon = &title,
                   .taskbar_icon = &taskbar);
        g_platform_guard->buf_release(title.pixels, g_game_owner);
    }
}

static void window_given(void)
{
    EMBED_CALL(embed_atomic_word_table.store, EmbedAtomicWordStoreCfg, .word = &s_window.ended, .value = 1u);
    if (s_window.door)
    {
        reach_forget();
        reach_close();
    }
    window_ground_waking(EMBED_NULL);
    EMBED_CALL(window_chrome.end, WindowChromeCfg, .chrome = &s_window.chrome, .time_ms = clock_milliseconds());
    reddo_kept_released(&s_window.kept);
    EMBED_CALL(framebuffer_rings.free, FramebufferRingsCfg);
    if (s_window.system != EMBED_NULL)
    {
        (void)studio_piano_ended();
        // the surface of the pointer closes before the window that it is over
        EMBED_CALL(window_system_pointer.close, SystemPointerCfg, .shown = 0);
        EMBED_CALL(system_table.free, SystemCfg, .system = s_window.system);
        s_window.system = EMBED_NULL;
    }
    EMBED_CALL(window_glyphs.free, GlyphsCfg);
    EMBED_CALL(window_block_size.free, BlockSizeCfg);
}

int studio_window_ran(void)
{
    const int opened = studio_view_begun() && parts_taken() && system_opened() && door_opened();
    if (opened)
    {
        (void)reddo_pacer_begun(s_window.system);
        window_framed();
        icon_given();
        EMBED_CALL(system_table.run, SystemCfg, .system = s_window.system);
        reddo_pacer_ended();
    }
    window_given();
    studio_view_ended();
    return opened;
}

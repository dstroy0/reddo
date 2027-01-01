// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// shell.c: the window of a studio (shell.h). It makes the calls of the window toolkit in the order of reddo
// (ui/reddo/reddo.c).
//
// Each frame takes the commands of the door, steps the studio and ticks the chrome. Where the window owes a frame, it
// draws the ground, the room of the studio, and the parts of the chrome over them. Then the window takes the inputs of
// the door, each by the same call as an input of the system
#include "shell.h"

#include "base/arith/arith.h"
#include "base/system_calls/query_calls.h"
#include "base/system_calls/system_calls.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "driven.h"
#include "pace.h"
#include "platform/platform_pool.h"
#include "program/machine/reach.h"
#include "reddo/icon/reddo_icon.h"
#include "reddo/icon/reddo_icons.h"
#include "shell_float.h"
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
#include "window/tip.h"
#include "window/window_ground.h"
#include "window/window_hands.h"

// the time and the distance of a double press, those of the main window of tab
#define DOUBLE_CLICK_MS 500ULL
#define CLICK_ADJACENT 4
// the border of a window that has the focus, on a system where the program draws it, as that of reddo
#define BORDER_ACTIVE FORMATS_RGB(0x6bu, 0x69u, 0xd6u)
// the rectangles that the caption gives way to: the titles, the open menus and the row under them
#define HIT_CLIENTS (MENUBAR_TITLES + MENUBAR_MENU_LEVELS + 1u)
// the side of an icon in pixels of the page
#define ICON_SIDE 14

static ReddoShell s_shell;

ReddoShell *reddo_shell(void)
{
    return &s_shell;
}

int reddo_shell_paged(int pixels)
{
    return EMBED_CALL(window_frame_pixels.scale, FramePixelsCfg, .pixels = pixels, .scale = s_shell.frame.scale);
}

int reddo_shell_holds(Rect rect, int x, int y)
{
    return EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg, .rect = rect, .x = x, .y = y);
}

// ---- the draws ----

Rect reddo_shell_met(Rect one, Rect other)
{
    const int left = (one.x > other.x) ? one.x : other.x;
    const int top = (one.y > other.y) ? one.y : other.y;
    const int right = ((one.x + one.width) < (other.x + other.width)) ? (one.x + one.width) : (other.x + other.width);
    const int foot =
        ((one.y + one.height) < (other.y + other.height)) ? (one.y + one.height) : (other.y + other.height);
    return (Rect){left, top, (right > left) ? (right - left) : 0, (foot > top) ? (foot - top) : 0};
}

void reddo_shell_box(Rect rect, Rect clip, Color color)
{
    const Rect met = reddo_shell_met(rect, clip);
    if ((met.width > 0) && (met.height > 0))
    {
        EMBED_CALL(raster_rect_color.fill, RasterRectColorCfg, .raster = s_shell.raster, .rect = met, .color = color);
    }
}

void reddo_shell_round(Rect rect, int radius, Color color)
{
    if ((rect.width > 0) && (rect.height > 0))
    {
        // no corner's bit rounds all four
        EMBED_CALL(raster_rect_color.round, RasterRectColorCfg, .raster = s_shell.raster, .rect = rect,
                   .radius = (unsigned int)reddo_shell_paged(radius), .color = color, .corners = 0u);
    }
}

static unsigned long long text_length(const char *text)
{
    return EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = PATH_MAX_LEN);
}

int reddo_shell_text_wide(unsigned int size, const char *text)
{
    // a text of the window is far below the range of an int
    return (int)EMBED_CALL(glyphs_face_size.text_width, GlyphsFaceSizeCfg, .face = FACE_HEAD,
                           .size = (unsigned int)reddo_shell_paged((int)size), .text = text,
                           .length = text_length(text)) +
           1;
}

void reddo_shell_text(Rect line, unsigned int size, const char *text, Color color, Rect clip)
{
    const unsigned int pixels = (unsigned int)reddo_shell_paged((int)size);
    const Rect met = reddo_shell_met(line, clip);
    if ((met.width <= 0) || (met.height <= 0))
    {
        return;
    }
    (void)EMBED_CALL(glyphs_face_size.text_draw, GlyphsFaceSizeCfg, .raster = s_shell.raster, .face = FACE_HEAD,
                     .size = pixels, .x_f32 = (float)line.x,
                     .y = EMBED_CALL(glyphs_face.baseline, GlyphsFaceCfg, .face = FACE_HEAD, .size = pixels,
                                     .top = line.y, .pixel_height = line.height),
                     .text = text, .length = text_length(text), .color = color, .clip = met);
}

void reddo_shell_icon(Rect rect, const char *icon, Color color, Rect clip)
{
    const unsigned int side = (unsigned int)reddo_shell_paged(ICON_SIDE);
    const RasterMask *const mask = EMBED_CALL(window_icons.icon, IconsCfg, .name = icon, .size = side,
                                              .stroke = ICON_STROKE * (float)side / ICON_UNITS);
    if (mask != EMBED_NULL)
    {
        // the side of an icon is far inside an int
        EMBED_CALL(raster_xy_color.mask_bits, RasterXYColorCfg, .raster = s_shell.raster, .mask_bits = mask,
                   .x = rect.x + ((rect.width - (int)side) / 2), .y = rect.y + ((rect.height - (int)side) / 2),
                   .color = color, .clip = clip);
    }
}

// ---- what the window says ----

void reddo_shell_said(const char *id, const char *text, int failed)
{
    VerbaLinea line = mmgr_line_over(s_shell.said, EMBED_SIZEOF(s_shell.said));
    mmgr_line_put(&line, command_line_message(id));
    if (text != EMBED_NULL)
    {
        mmgr_line_ch(&line, ' ');
        mmgr_line_put(&line, text);
    }
    (void)mmgr_line_finish(&line);
    s_shell.said_failed = failed;
    s_shell.owed = 1;
}

static int shell_refused(const char *text)
{
    char out[ERR_MSG_MAX_LEN];
    VerbaLinea line = mmgr_line_over(out, EMBED_SIZEOF(out));
    mmgr_line_put(&line, text);
    mmgr_line_ch(&line, '\n');
    const embed_word length = mmgr_line_finish(&line);
    EMBED_CALL(query_errors_internal.terminal_write, QueryErrorsCtx, .errors = 1, .text = out, .length = length);
    return 0;
}

static int command_ran(const char *name, int asking)
{
    // the texts of a row last until the next read of a row, and the command can read one
    char own[LABEL_MAX_LEN];
    (void)EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = own, .src = name, .cap = LABEL_MAX_LEN);
    s_shell.owed = 1;
    return s_shell.hooks->command(own, EMBED_NULL, 0u, asking);
}

// ---- the menus ----

static void menus_placed(void)
{
    EMBED_CALL(window_menubar_bar.menus_layout, WindowMenubarBarCfg, .menubar = &s_shell.menubar,
               .frame = &s_shell.frame);
    s_shell.owed = 1;
}

static unsigned int menus_hit(const Input *input, unsigned int *level, unsigned int *index)
{
    return EMBED_CALL(window_menubar_x.hit, WindowMenubarXCfg, .menubar_read = &s_shell.menubar,
                      .scale = s_shell.frame.scale, .x = input->x, .y = input->y, .level = level, .index = index);
}

static void menus_shut(void)
{
    if (menus_levels() != 0u)
    {
        menus_close(&(MenusCfg){.level = 0u});
        s_shell.owed = 1;
    }
}

static int menus_pressed(const Input *input)
{
    unsigned int level = 0u;
    unsigned int index = 0u;
    const unsigned int hit = menus_hit(input, &level, &index);
    if (hit == WINDOW_HIT_NONE)
    {
        menus_shut();
        return 0;
    }
    if (input->button != BUTTON_LEFT)
    {
        return 1;
    }
    if (hit == WINDOW_HIT_MENU_TITLE)
    {
        menus_title_press(&(MenusCfg){.at = index});
        menus_placed();
        return 1;
    }
    CommandLineItem chosen;
    const int chose =
        (level < menus_levels()) && menus_row_press(&(MenusCfg){.level = level, .at = index, .chosen = &chosen});
    menus_placed();
    if (chose)
    {
        (void)command_ran(chosen.command, 1);
    }
    return 1;
}

static int menus_wheeled(const Input *input)
{
    if (EMBED_CALL(window_menubar_glyphs_frame_x.wheel, WindowMenubarGlyphsFrameXCfg, .menubar = &s_shell.menubar,
                   .frame = &s_shell.frame, .x = input->x, .y = input->y, .rows = input->rows))
    {
        s_shell.owed = 1;
        return 1;
    }
    menus_shut();
    return 0;
}

// a key that the menus take, or that runs the command of the catalog with that key
static int menus_keyed_run(const char *name)
{
    CommandLineItem chosen;
    int chose = 0;
    if ((menus_levels() == 0u) && menus_keyed(&(MenusCfg){.name = name, .item = &chosen}))
    {
        (void)command_ran(chosen.command, 1);
        return 1;
    }
    if (!command_line_menus_key(&(MenusCfg){.name = name, .chosen = &chosen, .chose = &chose}))
    {
        return 0;
    }
    menus_placed();
    if (chose)
    {
        (void)command_ran(chosen.command, 1);
    }
    return 1;
}

static void menus_moved(const Input *input)
{
    const int changed = EMBED_CALL(window_menubar_glyphs_frame_x.move, WindowMenubarGlyphsFrameXCfg,
                                   .menubar = &s_shell.menubar, .frame = &s_shell.frame, .x = input->x, .y = input->y);
    unsigned int level = 0u;
    unsigned int index = 0u;
    const unsigned int hit = menus_hit(input, &level, &index);
    // a move that stays on its title or its row changes nothing, and a frame costs the whole window
    int placed = 0;
    if (hit == WINDOW_HIT_MENU_TITLE)
    {
        const int open = menus_open_title();
        menus_title_move(&(MenusCfg){.at = index});
        placed = menus_open_title() != open;
    }
    else if (hit == WINDOW_HIT_MENU_ROW)
    {
        const int pointed = menus_level_pointed(&(MenusCfg){.level = level});
        menus_row_move(&(MenusCfg){.level = level, .at = index});
        placed = menus_level_pointed(&(MenusCfg){.level = level}) != pointed;
    }
    if (placed)
    {
        menus_placed();
    }
    s_shell.owed = changed || s_shell.owed;
}

// the rectangles of the titles and of the open menus into `rects`, and their count
static unsigned int menus_clients(Rect *rects)
{
    const WindowMenubar *const menubar = &s_shell.menubar;
    unsigned int clients = 0u;
    for (unsigned int at = 0u; at < menubar->titles; at += 1u)
    {
        rects[clients] = menubar->title[at].rect;
        clients += 1u;
    }
    const unsigned int levels = menus_levels();
    for (unsigned int level = 0u; (level < levels) && (level < MENUBAR_MENU_LEVELS); level += 1u)
    {
        rects[clients] = menubar->menu_rect[level];
        clients += 1u;
    }
    return clients;
}

// ---- the chrome ----

static unsigned int chrome_hit(const Input *input)
{
    Rect client[HIT_CLIENTS];
    ViewHits hits = {.client = client, .clients = menus_clients(client)};
    client[hits.clients] = s_shell.frame.tool_row;
    hits.clients += 1u;
    EMBED_CALL(window_chrome.hits, WindowChromeCfg, .chrome_read = &s_shell.chrome, .frame_read = &s_shell.frame,
               .hits = &hits, .mark = EMBED_CALL(window_bar_mark.rect, BarMarkCfg, .frame = &s_shell.frame),
               .time_ms = clock_milliseconds());
    return EMBED_CALL(window_chrome.hit_of, WindowChromeCfg, .hits_read = &hits, .x = input->x, .y = input->y);
}

// the tool of the strip at the place of `input`: 1 with its place in `at`
static int strip_hit(const Input *input, unsigned int *at)
{
    return EMBED_CALL(side_menu_frame.hit, SideMenuFrameCfg, .side_menu_read = &s_shell.chrome.side_menu,
                      .frame = &s_shell.frame, .x = input->x, .y = input->y, .at_pointer = at) &&
           (*at < s_shell.hooks->tools_count);
}

static void tip_cleared(void)
{
    s_shell.owed = EMBED_CALL(tip_pointer.point, TipPointCfg, .label = EMBED_NULL, .time_ms = clock_milliseconds()) ||
                   s_shell.owed;
}

void reddo_shell_woken(void)
{
    if ((s_shell.system != EMBED_NULL) &&
        (EMBED_CALL(embed_atomic_word_table.load, EmbedAtomicWordLoadCfg, .word = &s_shell.ended) == 0u))
    {
        EMBED_CALL(system_table.wake, SystemCfg, .system = s_shell.system);
    }
}

static int chrome_begun(void)
{
    const ReddoShellHooks *const hooks = s_shell.hooks;
    window_hands.begin();
    EMBED_CALL(lights_table.display, LightsCfg, .width = s_shell.monitor_width, .height = s_shell.monitor_height);
    s_shell.raster = EMBED_CALL(frame_buffer_framebuffer.raster, FramebufferCfg, .at = 0u);
    if (!EMBED_CALL(window_chrome.begin, WindowChromeCfg, .chrome = &s_shell.chrome, .tools = hooks->tools,
                    .tools_count = hooks->tools_count, .panes = &s_shell.panes, .time_ms = clock_milliseconds()))
    {
        return 0;
    }
    for (unsigned int at = 0u; at < hooks->tools_count; at += 1u)
    {
        EMBED_CALL(window_side_menu.dock_set, SideMenuCfg, .side_menu = &s_shell.chrome.side_menu, .at = at,
                   .dock = TOOL_DOCK_OWN);
    }
    // the bar, the strip and the status bar stay on show
    s_shell.chrome.autohide_wanted = 0;
    s_shell.chrome.strip_edge = 0;
    s_shell.frame.single_view = 1;
    s_shell.frame.tool_row_shown = 1;
    s_shell.frame.top_menu_tools_count = 0u;
    EMBED_CALL(window_menubar.init, WindowMenubarCfg, .menubar = &s_shell.menubar);
    menus_answers(&(MenusOpenCfg){.disabled = hooks->disabled, .checked = hooks->checked});
    EMBED_CALL(window_tip.init, TipCfg);
    EMBED_CALL(window_pointer.init, PointerCfg, .pointer = &s_shell.pointer);
    // no shape is POINTER_SHAPES. Thus the first send carries the picture
    s_shell.shape_sent = POINTER_SHAPES;
    s_shell.shape = POINTER_ARROW;
    window_ground_waking(reddo_shell_woken);
    return 1;
}

// the parts laid out for a size and the scale of the system. A size that the block refuses keeps the one before
static int chrome_sized(unsigned int width, unsigned int height, int scale)
{
    if ((!EMBED_CALL(frame_buffer_framebuffer.ready, FramebufferCfg) &&
         !EMBED_CALL(block_framebuffer.init, BlockFramebufferCfg, .width = width, .height = height)) ||
        !EMBED_CALL(frame_buffer_framebuffer.fits, FramebufferCfg, .width = width, .height = height) ||
        !EMBED_CALL(window_chrome.taken, WindowChromeCfg, .chrome = &s_shell.chrome, .width = width, .height = height))
    {
        return 0;
    }
    menus_shut();
    (void)EMBED_CALL(block_framebuffer.fit, BlockFramebufferCfg, .width = width, .height = height);
    (void)EMBED_CALL(
        window_chrome.resized, WindowChromeCfg, .chrome = &s_shell.chrome, .frame = &s_shell.frame,
        .ground = EMBED_CALL(frame_buffer_framebuffer.raster, FramebufferCfg, .at = FRAMEBUFFER_BACKGROUND),
        .ground_next = EMBED_CALL(frame_buffer_framebuffer.raster, FramebufferCfg, .at = FRAMEBUFFER_BACKGROUND_NEXT),
        .palette = s_shell.palette, .menubar = &s_shell.menubar, .width = width, .height = height,
        .scale = (scale > 0) ? scale : SCALE_ONE, .time_ms = clock_milliseconds());
    (void)EMBED_CALL(window_chrome.claim, WindowChromeCfg, .chrome = &s_shell.chrome, .frame = &s_shell.frame,
                     .palette = s_shell.palette, .menubar = &s_shell.menubar, .on = 1, .time_ms = clock_milliseconds());
    const unsigned int titles = menu_titles();
    const int folded = s_shell.menubar.folded_from < titles;
    menus_bar(&(MenusCfg){.displayed = folded ? s_shell.menubar.folded_from : titles, .folded = folded});
    s_shell.owed = 1;
    return 1;
}

void reddo_shell_remade(int row)
{
    // a tip has the texts of the catalog before
    tip_cleared();
    s_shell.frame.tool_row_shown = row;
    if (s_shell.frame.width != 0u)
    {
        (void)chrome_sized(s_shell.frame.width, s_shell.frame.height, s_shell.frame.scale);
    }
}

static void chrome_ticked(void)
{
    if (s_shell.frame.width == 0u)
    {
        return;
    }
    const unsigned long long now_ms = clock_milliseconds();
    if (menus_rest())
    {
        menus_placed();
    }
    s_shell.owed =
        EMBED_CALL(window_chrome_ground_table.shown, WindowChromeCfg, .chrome = &s_shell.chrome) || s_shell.owed;
    const unsigned int bits =
        EMBED_CALL(window_chrome.tick, WindowChromeCfg, .chrome = &s_shell.chrome, .frame = &s_shell.frame,
                   .palette = s_shell.palette, .menubar = &s_shell.menubar, .buttons_more_read = EMBED_NULL,
                   .menu_open = menus_levels() > 0u, .time_ms = now_ms);
    s_shell.owed = ((bits & WINDOW_CHROME_OWED) != 0u) || s_shell.owed;
    s_shell.owed = EMBED_CALL(tip_time.tick, TipCfg, .time_ms = now_ms) || s_shell.owed;
}

// the tools that the studio says are on show their light
static void strip_lit(void)
{
    SideMenu *const strip = &s_shell.chrome.side_menu;
    strip->panes->collapsed = 0;
    strip->panes->displayed = SIDE_MENU_NONE;
    strip->panes->foot = SIDE_MENU_NONE;
    strip->panes->right = SIDE_MENU_NONE;
    strip->window_lit = 0u;
    for (unsigned int at = 0u; at < s_shell.hooks->tools_count; at += 1u)
    {
        strip->window_lit |= s_shell.hooks->lit(at) ? (1u << at) : 0u;
    }
}

static void shell_drawn(void)
{
    const unsigned long long now_ms = clock_milliseconds();
    s_shell.owed = 0;
    s_shell.chrome.covered = s_shell.frame.editor;
    (void)EMBED_CALL(window_chrome.ground, WindowChromeCfg, .chrome = &s_shell.chrome, .frame_read = &s_shell.frame,
                     .palette = s_shell.palette, .raster = s_shell.raster, .time_ms = now_ms);
    EMBED_CALL(window_chrome.panes, WindowChromeCfg, .chrome = &s_shell.chrome, .frame_read = &s_shell.frame,
               .palette = s_shell.palette, .raster = s_shell.raster, .time_ms = now_ms);
    strip_lit();
    const WindowStatus status = {.path = "",
                                 .indent_tabs = -1,
                                 .notice = (s_shell.said[0] != '\0') ? s_shell.said : EMBED_NULL,
                                 .notice_failed = s_shell.said_failed,
                                 .notice_alone = 1,
                                 .items = s_shell.hooks->items,
                                 .items_count = s_shell.hooks->items_count,
                                 .item_text = s_shell.hooks->item_text};
    EMBED_CALL(window_chrome.parts, WindowChromeCfg, .chrome = &s_shell.chrome, .frame_read = &s_shell.frame,
               .palette = s_shell.palette, .raster = s_shell.raster, .title = s_shell.hooks->title(),
               .top_tools = EMBED_NULL, .marked = TOP_MENU_TOOL_NONE, .focused = 1, .status = &status,
               .time_ms = now_ms);
    EMBED_CALL(window_menubar_glyphs_frame.titles_draw, WindowMenubarGlyphsFrameCfg, .menubar_read = &s_shell.menubar,
               .raster = s_shell.raster, .palette = s_shell.palette, .frame = &s_shell.frame);
    s_shell.hooks->drawn(&s_shell);
    // the open menus go over every part, and the tip over them
    EMBED_CALL(window_menubar_glyphs_frame.menus_draw, WindowMenubarGlyphsFrameCfg, .menubar_read = &s_shell.menubar,
               .raster = s_shell.raster, .palette = s_shell.palette, .frame = &s_shell.frame);
    // the frame's size is pixels, well inside an int
    const Rect whole = {0, 0, (int)s_shell.frame.width, (int)s_shell.frame.height};
    EMBED_CALL(tip_raster.draw, TipRasterCfg, .raster = s_shell.raster, .palette = s_shell.palette, .bounds = whole,
               .scale = s_shell.frame.scale);
    reddo_raster_sent(&(ReddoSentCfg){.system = s_shell.system,
                                      .raster = s_shell.raster,
                                      .kept = &s_shell.kept,
                                      .part = whole,
                                      .border_active = BORDER_ACTIVE,
                                      .border_inactive = s_shell.palette->line});
}

// ---- the frame ----

static int door_run(const char *command, const char *const *words, unsigned int count)
{
    s_shell.owed = 1;
    return s_shell.hooks->command(command, words, count, 0);
}

static unsigned long long sooner(unsigned long long one, unsigned long long other)
{
    return ((other != 0ULL) && ((one == 0ULL) || (other < one))) ? other : one;
}

static void shell_paced(void)
{
    if (s_shell.chrome.autohide_moving || s_shell.chrome.buttons_moving)
    {
        reddo_pace_given(REDDO_PACER_REFRESH);
        return;
    }
    const unsigned long long now_ms = clock_milliseconds();
    unsigned long long deadlines[WINDOW_CHROME_WAKES];
    EMBED_CALL(window_chrome.deadlines, WindowChromeCfg, .chrome_read = &s_shell.chrome,
               .buttons_more_read = EMBED_NULL, .deadlines_out = deadlines, .time_ms = now_ms);
    unsigned long long next_ms = sooner(EMBED_CALL(window_tip_read.deadline_ms, TipCfg), menus_rest_due());
    next_ms = sooner(next_ms, window_hands.due_ms());
    next_ms = sooner(next_ms, s_shell.step_due_ms);
    for (unsigned int at = 0u; at < WINDOW_CHROME_WAKES; at += 1u)
    {
        next_ms = sooner(next_ms, deadlines[at]);
    }
    reddo_pace_given(reddo_pace_until(next_ms, now_ms));
}

static void shell_framed(void)
{
    // The frame of the last input of a command takes the commands that wait. A press must land where the pointer goes,
    // and thus they wait for the end of its glide too
    if (!reddo_drive_waits() && (window_hands.due_ms() == 0ULL))
    {
        (void)reach_take(&(ReachCfg){.run = door_run});
    }
    s_shell.step_due_ms = s_shell.hooks->stepped(&s_shell, clock_milliseconds());
    chrome_ticked();
    if (s_shell.owed && (s_shell.frame.width != 0u) && (s_shell.raster != EMBED_NULL) &&
        (s_shell.raster->pixels != EMBED_NULL))
    {
        shell_drawn();
    }
    reddo_float_framed();
    // the floating window closes before the one that it is over
    if (s_shell.closes && (s_shell.system != EMBED_NULL) && reddo_float_ended())
    {
        s_shell.closes = 0;
        EMBED_CALL(system_table.close, SystemCfg, .system = s_shell.system);
        return;
    }
    shell_paced();
}

// ---- the pointer ----

static void pointer_placed(const Input *input)
{
    unsigned int shape = s_shell.pointer.shape;
    if ((input->type != INPUT_LEFT) && !s_shell.holds)
    {
        unsigned int level = 0u;
        unsigned int index = 0u;
        unsigned int at = 0u;
        const int menus = menus_hit(input, &level, &index) != WINDOW_HIT_NONE;
        shape =
            menus ? POINTER_ARROW : EMBED_CALL(window_chrome.pointer_shape, WindowChromeCfg, .hit = chrome_hit(input));
        shape = (shape == POINTER_SHAPES) ? (strip_hit(input, &at) ? POINTER_HAND : s_shell.shape) : shape;
    }
    const int off = input->type == INPUT_LEFT;
    (void)EMBED_CALL(pointer_place_table.place, PointerPlaceCfg, .pointer = &s_shell.pointer,
                     .x = off ? s_shell.pointer.x : input->x, .y = off ? s_shell.pointer.y : input->y, .shape = shape,
                     .shown = !off);
}

void reddo_shell_pointer_sent(void)
{
    const System *floating = EMBED_NULL;
    Pointer *const over = reddo_float_pointed(&floating);
    Pointer *const pointer = (over != EMBED_NULL) ? over : &s_shell.pointer;
    const System *const system = (over != EMBED_NULL) ? floating : s_shell.system;
    const int scale = s_shell.frame.scale;
    const Rect part = EMBED_CALL(window_pointer_read.rect, PointerReadCfg, .pointer_read = pointer, .scale = scale);
    if (!pointer->shown || (part.width <= 0) || (part.height <= 0))
    {
        if (s_shell.shown_sent)
        {
            EMBED_CALL(window_system_pointer.put, SystemPointerCfg, .at = 0u, .system_read = system, .shown = 0);
            s_shell.shown_sent = 0;
        }
        return;
    }
    const Color *const picture = EMBED_CALL(pointer_raster.picture, PointerRasterCfg, .pointer = pointer,
                                            .palette = s_shell.palette, .scale = scale);
    const int pictured = s_shell.shown_sent && (s_shell.pointer_sent == pointer) &&
                         (s_shell.shape_sent == pointer->shape) && (s_shell.bakes_sent == pointer->sheet.bakes) &&
                         (s_shell.scale_sent == scale);
    // the sides of a picture are a few dozen pixels
    EMBED_CALL(window_system_pointer.put, SystemPointerCfg, .at = 0u, .system_read = system,
               .picture = pictured ? EMBED_NULL : picture, .width = (unsigned int)part.width,
               .height = (unsigned int)part.height, .x = part.x, .y = part.y, .shown = 1);
    s_shell.pointer_sent = pointer;
    s_shell.shape_sent = pointer->shape;
    s_shell.bakes_sent = pointer->sheet.bakes;
    s_shell.scale_sent = scale;
    s_shell.shown_sent = 1;
}

// the tip of a tool of the strip: the label of its command with its keys
static void tip_pointed(const Input *input)
{
    unsigned int at = 0u;
    CommandLineItem item;
    if ((menus_levels() != 0u) || !strip_hit(input, &at) ||
        !menus_named(&(MenusCfg){.name = s_shell.hooks->tools[at].command, .item = &item}))
    {
        tip_cleared();
        return;
    }
    const Rect anchor = EMBED_CALL(window_side_menu.button, SideMenuCfg, .side_menu_read = &s_shell.chrome.side_menu,
                                   .frame = &s_shell.frame, .at = at);
    s_shell.owed = EMBED_CALL(tip_pointer.point, TipPointCfg, .label = item.label, .keys = item.keys, .anchor = anchor,
                              .beside = 1, .time_ms = clock_milliseconds()) ||
                   s_shell.owed;
}

static void chrome_moved(const Input *input)
{
    const Rect mark = EMBED_CALL(window_bar_mark.rect, BarMarkCfg, .frame = &s_shell.frame);
    const unsigned int bits =
        EMBED_CALL(window_chrome.move, WindowChromeCfg, .chrome = &s_shell.chrome, .frame = &s_shell.frame,
                   .palette = s_shell.palette, .menubar = &s_shell.menubar, .menu_open = menus_levels() > 0u,
                   .mark = mark, .x = input->x, .y = input->y, .time_ms = clock_milliseconds());
    s_shell.owed = (bits != 0u) || s_shell.owed;
    tip_pointed(input);
    menus_moved(input);
}

// a press where the chrome takes it: a control, the caption, a border, or a tool of the strip
static int chrome_pressed(const Input *input)
{
    const unsigned int hit = chrome_hit(input);
    (void)EMBED_CALL(window_chrome.press, WindowChromeCfg, .chrome = &s_shell.chrome, .frame_read = &s_shell.frame,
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
    EMBED_CALL(window_chrome.tool_press, WindowChromeCfg, .chrome = &s_shell.chrome, .frame_read = &s_shell.frame,
               .at = (int)at, .time_ms = clock_milliseconds());
    (void)command_ran(s_shell.hooks->tools[at].command, 1);
    return 1;
}

static void chrome_released(const Input *input)
{
    const unsigned int pressed = s_shell.chrome.pressed;
    s_shell.chrome.pressed = (input->button != BUTTON_RIGHT) ? HIT_CLIENT : pressed;
    EMBED_CALL(window_chrome.release, WindowChromeCfg, .chrome = &s_shell.chrome, .frame_read = &s_shell.frame,
               .buttons_more = EMBED_NULL, .time_ms = clock_milliseconds());
    // a control pressed and let go over itself acts
    if ((input->button != BUTTON_RIGHT) && (pressed != HIT_CLIENT) && (chrome_hit(input) == pressed))
    {
        const unsigned int size = (pressed == HIT_MINIMIZE) ? ACT_MINIMIZE : ACT_MAXIMIZE;
        const int sizes = (pressed == HIT_MINIMIZE) || (pressed == HIT_MAXIMIZE);
        EMBED_CALL(system_table.act, SystemCfg, .system = s_shell.system, .act = sizes ? size : ACT_CLOSE);
    }
}

// ---- the inputs ----

// the presses in a row, as those of reddo count
static void clicks_counted(const Input *input)
{
    const unsigned long long now_ms = clock_milliseconds();
    const int across = input->x - s_shell.clicked_x;
    const int down = input->y - s_shell.clicked_y;
    const int adjacent = (across <= CLICK_ADJACENT) && (across >= -CLICK_ADJACENT) && (down <= CLICK_ADJACENT) &&
                         (down >= -CLICK_ADJACENT);
    const int again = adjacent && (input->button == s_shell.clicked_button) && (now_ms <= s_shell.click_deadline_ms);
    s_shell.clicks = again ? (s_shell.clicks + 1u) : 1u;
    s_shell.clicked_button = input->button;
    s_shell.clicked_x = input->x;
    s_shell.clicked_y = input->y;
    s_shell.click_deadline_ms = now_ms + DOUBLE_CLICK_MS;
}

void reddo_shell_input(const Input *input)
{
    // The system can give the focus while it makes the window. A leave of the system does not take away a pointer that
    // the door drives
    if ((s_shell.system == EMBED_NULL) || ((input->type == INPUT_LEFT) && window_hands.state()->own))
    {
        return;
    }
    if (input->type <= INPUT_WHEEL)
    {
        pointer_placed(input);
        reddo_shell_pointer_sent();
    }
    int own = 0;
    if (input->type == INPUT_DOWN)
    {
        tip_cleared();
        clicks_counted(input);
        own = !s_shell.holds && (menus_pressed(input) || chrome_pressed(input));
        s_shell.owed = 1;
    }
    else if (input->type == INPUT_UP)
    {
        chrome_released(input);
        s_shell.owed = 1;
    }
    else if ((input->type == INPUT_MOVED) && !s_shell.holds)
    {
        chrome_moved(input);
    }
    else if (input->type == INPUT_LEFT)
    {
        tip_cleared();
        EMBED_CALL(window_chrome.leave, WindowChromeCfg, .chrome = &s_shell.chrome, .frame_read = &s_shell.frame,
                   .time_ms = clock_milliseconds());
        s_shell.owed = 1;
    }
    else if (input->type == INPUT_WHEEL)
    {
        own = menus_wheeled(input);
    }
    else if (input->type == INPUT_KEY)
    {
        tip_cleared();
        own = s_shell.hooks->before(&s_shell, input) || menus_keyed_run(input->name);
    }
    if (!own)
    {
        s_shell.hooks->input(&s_shell, input);
    }
    shell_framed();
}

static void event_input(const EachInputCfg *args)
{
    reddo_shell_input(args->input);
}

static void event_woken(void *context)
{
    (void)context;
    shell_framed();
    window_hands.glide();
    Input driven;
    while (reddo_drive_next(&driven))
    {
        if (reddo_float_driven(&driven))
        {
            // the pointer of this window shows the place over the floating one too
            pointer_placed(&driven);
            reddo_shell_pointer_sent();
            shell_framed();
        }
        else
        {
            reddo_shell_input(&driven);
        }
    }
    shell_paced();
}

static void event_sized(const EachWidthHeightScaleCfg *args)
{
    (void)chrome_sized(args->width, args->height, args->scale);
    // the window has no picture at its new size
    reddo_kept_lost(&s_shell.kept);
    reddo_shell_pointer_sent();
    shell_framed();
}

static void event_closing(void *context)
{
    (void)context;
    if ((s_shell.hooks->leaves == EMBED_NULL) || s_shell.hooks->leaves())
    {
        reddo_shell_closed();
    }
    s_shell.owed = 1;
}

static unsigned int event_hit(const EachInputCfg *args)
{
    return chrome_hit(args->input);
}

static void event_displayed(const CallbackCfgEachDisplayedCfg *args)
{
    EMBED_CALL(window_chrome.shown, WindowChromeCfg, .chrome = &s_shell.chrome, .on = args->displayed,
               .time_ms = clock_milliseconds());
    s_shell.owed = 1;
    shell_framed();
}

static void motion_read(void)
{
    s_shell.chrome.motion_system =
        EMBED_CALL(window_system_position.motion_reduce, SystemPositionCfg, .system_read = s_shell.system);
    EMBED_CALL(window_chrome.motion, WindowChromeCfg, .chrome = &s_shell.chrome, .frame = &s_shell.frame,
               .palette = s_shell.palette, .menubar = &s_shell.menubar, .time_ms = clock_milliseconds());
    s_shell.owed = 1;
}

static void event_motion(void *context)
{
    (void)context;
    motion_read();
    shell_framed();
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

void reddo_shell_closed(void)
{
    s_shell.closes = 1;
    reddo_shell_woken();
}

static int parts_taken(void)
{
    EMBED_CALL(system_width.display_max, SystemWidthCfg, .width = &s_shell.monitor_width,
               .height = &s_shell.monitor_height);
    if (!EMBED_CALL(window_block_size.init, BlockSizeCfg, .pages = window_block_pages(), .width = s_shell.monitor_width,
                    .height = s_shell.monitor_height))
    {
        return shell_refused(command_line_message("window.block-not-there"));
    }
    char reason[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    if (!EMBED_CALL(window_glyphs.init, GlyphsCfg, .faces = window_glyph_faces(), .err_msg = &why))
    {
        (void)mmgr_line_finish(&why);
        return shell_refused(reason);
    }
    EMBED_CALL(window_icons.init, IconsCfg, .shapes = reddo_icons, .shapes_count = REDDO_ICONS_COUNT);
    EMBED_CALL(palette_scheme.own_init, PaletteCfg, .own = &s_shell.palette_own, .scheme = SCHEME_DARK);
    s_shell.palette = &s_shell.palette_own.colors;
    return chrome_begun() || shell_refused(command_line_message("window.block-not-there"));
}

// the window opened over three quarters of the largest monitor, at its middle
static int system_opened(void)
{
    const unsigned int width = (s_shell.monitor_width * 3u) / 4u;
    const unsigned int height = (s_shell.monitor_height * 3u) / 4u;
    // a window inside a monitor has sides far below the range of an int
    const WindowPosition place = {(int)((s_shell.monitor_width - width) / 2u),
                                  (int)((s_shell.monitor_height - height) / 2u), width, height, 0};
    char reason[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    s_shell.system = EMBED_CALL(system_position_title.open, SystemPositionTitleCfg, .place = &place,
                                .title = command_line_message(s_shell.hooks->name), .events = &s_events,
                                .context = &s_shell, .err_msg = &why);
    if (s_shell.system == EMBED_NULL)
    {
        (void)mmgr_line_finish(&why);
        return shell_refused(reason);
    }
    motion_read();
    // Windows gives the size while the window opens. The other systems give it with the first events
    return (s_shell.frame.scale != 0) ||
           chrome_sized(width, height,
                        EMBED_CALL(window_system_position.scale, SystemPositionCfg, .system_read = s_shell.system)) ||
           shell_refused(command_line_message("window.block-not-there"));
}

static int door_opened(void)
{
    char root[PATH_MAX_LEN] = "";
    char reason[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    // the door finds a window by the whole path of its folder
    (void)EMBED_CALL(query_capacity_path_internal.path_full, QueryCapacityPathCtx, .path = ".", .full = root,
                     .capacity = EMBED_SIZEOF(root));
    s_shell.door = reach_open(&(ReachCfg){.root = root, .woken = reddo_shell_woken, .err_msg = &why});
    if (!s_shell.door)
    {
        (void)mmgr_line_finish(&why);
        return shell_refused(reason);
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
        EMBED_CALL(system_title_icon.icon, SystemTitleIconCfg, .system = s_shell.system, .title_icon = &title,
                   .taskbar_icon = &taskbar);
        g_platform_guard->buf_release(title.pixels, g_game_owner);
    }
}

static void shell_given(void)
{
    EMBED_CALL(embed_atomic_word_table.store, EmbedAtomicWordStoreCfg, .word = &s_shell.ended, .value = 1u);
    if (s_shell.door)
    {
        reach_forget();
        reach_close();
    }
    window_ground_waking(EMBED_NULL);
    EMBED_CALL(window_chrome.end, WindowChromeCfg, .chrome = &s_shell.chrome, .time_ms = clock_milliseconds());
    reddo_kept_released(&s_shell.kept);
    EMBED_CALL(framebuffer_rings.free, FramebufferRingsCfg);
    if (s_shell.system != EMBED_NULL)
    {
        (void)reddo_float_ended();
        // the surface of the pointer closes before the window that it is over
        EMBED_CALL(window_system_pointer.close, SystemPointerCfg, .shown = 0);
        EMBED_CALL(system_table.free, SystemCfg, .system = s_shell.system);
        s_shell.system = EMBED_NULL;
    }
    EMBED_CALL(window_glyphs.free, GlyphsCfg);
    EMBED_CALL(window_block_size.free, BlockSizeCfg);
}

int reddo_shell_ran(const ReddoShellHooks *hooks)
{
    s_shell.hooks = hooks;
    const int opened = parts_taken() && system_opened() && door_opened();
    if (opened)
    {
        (void)reddo_pacer_begun(s_shell.system);
        shell_framed();
        icon_given();
        EMBED_CALL(system_table.run, SystemCfg, .system = s_shell.system);
        reddo_pacer_ended();
    }
    shell_given();
    return opened;
}

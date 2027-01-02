// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// pixel_window.c: the window of the pixel studio, from its open to its close. It makes the calls of the window toolkit
// in the order of reddo (ui/reddo/reddo.c).
//
// Each frame takes the commands of the door, steps the play and ticks the chrome. Where the window owes a frame, it
// draws the base, the view, and the parts of the chrome over them. After the frame the window takes the inputs of the
// door, and then the next line of a macro that plays. Each is the same call as an input of the system
#include "pixel_window.h"

#include "../../includes/reddo/icon/reddo_icon.h"
#include "../../includes/reddo/icon/reddo_icons.h"
#include "../../includes/reddo/window/key.h"
#include "base/system_calls/query_calls.h"
#include "base/system_calls/system_calls.h"
#include "pixel_macro.h"
#include "platform/platform_pool.h"
#include "program/command_line/commands.h"
#include "program/machine/reach.h"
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
#include "window/statusbar.h"
#include "window/tip.h"
#include "window/window_ground.h"
#include "window/window_hands.h"

// the time and the distance of a double press, those of the main window of tab
#define DOUBLE_CLICK_MS 500ULL
#define CLICK_ADJACENT 4
// the border of a window that has the focus, on a system where the program draws it, as that of reddo
#define BORDER_ACTIVE FORMATS_RGB(0x6bu, 0x69u, 0xd6u)
// the rectangles that the caption gives way to: the titles, the open menus and the row of the options
#define HIT_CLIENTS (MENUBAR_TITLES + MENUBAR_MENU_LEVELS + 1u)
// a line of a macro waits this long for the frame before it
#define MACRO_WAIT_MS 1ULL

static PixelWindow s_window;
static SidePanes s_panes;

PixelWindow *pixel_window(void)
{
    return &s_window;
}

int pixel_paged(const PixelWindow *window, int pixels)
{
    return EMBED_CALL(window_frame_pixels.scale, FramePixelsCfg, .pixels = pixels, .scale = window->frame.scale);
}

int pixel_name_is(const char *name, const char *other)
{
    return EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = name, .other = other, .cap = LABEL_MAX_LEN) != 0;
}

void pixel_window_told(PixelWindow *window)
{
    VerbaLinea line = mmgr_line_over(window->said, EMBED_SIZEOF(window->said));
    (void)pixel_said_put(window->studio, &line);
    (void)mmgr_line_finish(&line);
    window->said_failed = window->studio->failed != 0u;
}

// the properties that the sprite has now as the text of the prompt, for the reader to change
static void properties_put(PixelWindow *window, const PixelSprite *sprite)
{
    VerbaLinea line = mmgr_line_over(window->prompt.text, EMBED_SIZEOF(window->prompt.text));
    mmgr_line_decimal(&line, sprite->ratio_x, 1u);
    mmgr_line_ch(&line, ' ');
    mmgr_line_decimal(&line, sprite->ratio_y, 1u);
    if (sprite->mode == PIXEL_INDEXED)
    {
        mmgr_line_ch(&line, ' ');
        mmgr_line_decimal(&line, sprite->clear, 1u);
    }
    (void)mmgr_line_finish(&line);
    window->prompt.length = pixel_length(window->prompt.text);
}

int pixel_window_command(const char *name, const char *const *words, unsigned int count, int asking)
{
    PixelWindow *const window = &s_window;
    const PixelCommand *const command = pixel_command_at(pixel_command_place(name));
    window->owed = 1;
    window->stale = 1;
    Studio *const studio = window->studio;
    if (asking && (command != EMBED_NULL) && (count < command->least))
    {
        pixel_prompt_opened(window, name);
        if (pixel_name_is(name, "sprite-properties") && (studio_doc(studio) != EMBED_NULL))
        {
            properties_put(window, studio_sprite(studio));
        }
        return 1;
    }
    window->leaving = pixel_name_is(name, "exit") && window->leaving;
    const int ran = pixel_command_run(
        &(PixelCommandCfg){.studio = studio, .name = name, .words = words, .count = count, .asking = asking});
    // a sprite with no file asks for its name
    if (asking && !ran && (studio->said == STUDIO_SAY_PATH_NONE))
    {
        pixel_prompt_opened(window, "save-as");
        return 1;
    }
    // the second press of the key of a loop asks for the name that the tag gets
    if (asking && !ran && (studio->said == STUDIO_SAY_LOOP_SET))
    {
        pixel_prompt_opened(window, "tag-properties");
        VerbaLinea line = mmgr_line_over(window->prompt.text, EMBED_SIZEOF(window->prompt.text));
        mmgr_line_put(&line, command_line_message(PIXEL_LOOP_NAME));
        mmgr_line_put(&line, " ");
        (void)mmgr_line_finish(&line);
        window->prompt.length = pixel_length(window->prompt.text);
        return 1;
    }
    pixel_window_told(window);
    return ran;
}

// ---- the refusals ----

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

// ---- the chrome ----

static unsigned int chrome_hit(const PixelWindow *window, const Input *input)
{
    Rect client[HIT_CLIENTS];
    ViewHits hits = {.client = client, .clients = pixel_menus_clients(window, client)};
    client[hits.clients] = window->frame.tool_row;
    hits.clients += 1u;
    EMBED_CALL(window_chrome.hits, WindowChromeCfg, .chrome_read = &window->chrome, .frame_read = &window->frame,
               .hits = &hits, .mark = EMBED_CALL(window_bar_mark.rect, BarMarkCfg, .frame = &window->frame),
               .time_ms = clock_milliseconds());
    return EMBED_CALL(window_chrome.hit_of, WindowChromeCfg, .hits_read = &hits, .x = input->x, .y = input->y);
}

// the tool of the strip at the place of `input`: 1 with its place in `at`
static int strip_hit(const PixelWindow *window, const Input *input, unsigned int *at)
{
    return EMBED_CALL(side_menu_frame.hit, SideMenuFrameCfg, .side_menu_read = &window->chrome.side_menu,
                      .frame = &window->frame, .x = input->x, .y = input->y, .at_pointer = at);
}

static void tip_cleared(PixelWindow *window)
{
    window->owed = EMBED_CALL(tip_pointer.point, TipPointCfg, .label = EMBED_NULL, .time_ms = clock_milliseconds()) ||
                   window->owed;
}

// the end of a paint of the lattice wakes the window, until the window ends. The thread of the grounds calls it
static void window_woken_by(void)
{
    if (EMBED_CALL(embed_atomic_word_table.load, EmbedAtomicWordLoadCfg, .word = &s_window.ended) == 0u)
    {
        EMBED_CALL(system_table.wake, SystemCfg, .system = s_window.system);
    }
}

static int chrome_begun(PixelWindow *window)
{
    unsigned int count = 0u;
    const Tool *const tools = pixel_strip_tools(&count);
    window_hands.begin();
    EMBED_CALL(lights_table.display, LightsCfg, .width = window->monitor_width, .height = window->monitor_height);
    window->raster = EMBED_CALL(frame_buffer_framebuffer.raster, FramebufferCfg, .at = 0u);
    if (!EMBED_CALL(window_chrome.begin, WindowChromeCfg, .chrome = &window->chrome, .tools = tools,
                    .tools_count = count, .panes = &s_panes, .time_ms = clock_milliseconds()))
    {
        return 0;
    }
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        EMBED_CALL(window_side_menu.dock_set, SideMenuCfg, .side_menu = &window->chrome.side_menu, .at = at,
                   .dock = TOOL_DOCK_OWN);
    }
    // the bar, the strip and the status bar stay on show
    window->chrome.autohide_wanted = 0;
    window->chrome.strip_edge = 0;
    window->frame.single_view = 1;
    window->frame.tool_row_shown = 1;
    window->frame.top_menu_tools_count = 0u;
    pixel_menus_begun(window);
    EMBED_CALL(window_tip.init, TipCfg);
    EMBED_CALL(window_pointer.init, PointerCfg, .pointer = &window->pointer);
    // no shape is POINTER_SHAPES. Thus the first send carries the picture
    window->shape_sent = POINTER_SHAPES;
    window_ground_waking(window_woken_by);
    return pixel_preferences_begun(window);
}

int pixel_chrome_sized(PixelWindow *window, unsigned int width, unsigned int height, int scale)
{
    const int system_scale = (scale > 0) ? scale : SCALE_ONE;
    const int zoomed = EMBED_CALL(window_preferences_view.scale, WindowPreferencesViewCfg,
                                  .view_read = &window->preferences, .system_scale = system_scale);
    // every take of the size comes first, and a take that the block refuses keeps the size that the window has
    if ((!EMBED_CALL(frame_buffer_framebuffer.ready, FramebufferCfg) &&
         !EMBED_CALL(block_framebuffer.init, BlockFramebufferCfg, .width = width, .height = height)) ||
        !EMBED_CALL(frame_buffer_framebuffer.fits, FramebufferCfg, .width = width, .height = height) ||
        !EMBED_CALL(window_chrome.taken, WindowChromeCfg, .chrome = &window->chrome, .width = width, .height = height))
    {
        return 0;
    }
    pixel_menus_closed(window);
    window->system_scale = system_scale;
    (void)EMBED_CALL(block_framebuffer.fit, BlockFramebufferCfg, .width = width, .height = height);
    (void)EMBED_CALL(
        window_chrome.resized, WindowChromeCfg, .chrome = &window->chrome, .frame = &window->frame,
        .ground = EMBED_CALL(frame_buffer_framebuffer.raster, FramebufferCfg, .at = FRAMEBUFFER_BACKGROUND),
        .ground_next = EMBED_CALL(frame_buffer_framebuffer.raster, FramebufferCfg, .at = FRAMEBUFFER_BACKGROUND_NEXT),
        .palette = window->palette, .menubar = &window->menubar, .width = width, .height = height, .scale = zoomed,
        .time_ms = clock_milliseconds());
    (void)EMBED_CALL(window_chrome.claim, WindowChromeCfg, .chrome = &window->chrome, .frame = &window->frame,
                     .palette = window->palette, .menubar = &window->menubar, .on = 1, .time_ms = clock_milliseconds());
    pixel_menus_laid(window);
    window->owed = 1;
    return 1;
}

static void chrome_ticked(PixelWindow *window)
{
    if (window->frame.width == 0u)
    {
        return;
    }
    const unsigned long long now_ms = clock_milliseconds();
    pixel_menus_ticked(window);
    window->owed =
        EMBED_CALL(window_chrome_ground_table.shown, WindowChromeCfg, .chrome = &window->chrome) || window->owed;
    const unsigned int bits =
        EMBED_CALL(window_chrome.tick, WindowChromeCfg, .chrome = &window->chrome, .frame = &window->frame,
                   .palette = window->palette, .menubar = &window->menubar, .buttons_more_read = EMBED_NULL,
                   .menu_open = menus_levels() > 0u, .time_ms = now_ms);
    window->owed = ((bits & WINDOW_CHROME_OWED) != 0u) || window->owed;
    window->owed = EMBED_CALL(tip_time.tick, TipCfg, .time_ms = now_ms) || window->owed;
}

void pixel_doc_named(const StudioDoc *doc, VerbaLinea *line)
{
    if (!studio_changed(doc))
    {
        mmgr_line_put(line, doc->name);
        return;
    }
    command_line_message_put(&(MessageCfg){.id = "studio.name-changed",
                                           .out = line,
                                           .names = (const char *const[]){"name"},
                                           .values = (const char *const[]){doc->name},
                                           .count = 1u});
}

// the title of the bar: the name of the sprite, with a mark where its file does not have the last change
static const char *window_titled(PixelWindow *window)
{
    const StudioDoc *const doc = studio_doc(window->studio);
    VerbaLinea line = mmgr_line_over(window->title, EMBED_SIZEOF(window->title));
    if (doc != EMBED_NULL)
    {
        pixel_doc_named(doc, &line);
    }
    else
    {
        mmgr_line_put(&line, command_line_message("studio.name"));
    }
    (void)mmgr_line_finish(&line);
    return window->title;
}

#define ITEM_SIZE 0u
#define ITEM_PLACE 1u
#define ITEM_FRAME 2u
#define ITEM_ZOOM 3u
#define ITEMS 4u

// the message `id` with the numbers `one` and `other` under the names `names`
static void pair_put(VerbaLinea *line, const char *id, const char *const *names, unsigned int one, unsigned int other)
{
    command_line_message_put(&(MessageCfg){.id = id,
                                           .out = line,
                                           .number_names = names,
                                           .numbers = (const unsigned long long[]){one, other},
                                           .number_count = 2u});
}

static void item_text(const WindowStatusbarCfg *args)
{
    const PixelWindow *const window = &s_window;
    const StudioDoc *const doc = studio_doc(window->studio);
    const PixelSprite *const sprite = studio_sprite(window->studio);
    VerbaLinea line = mmgr_line_over(args->text, args->size);
    if (doc != EMBED_NULL)
    {
        int x = 0;
        int y = 0;
        pixel_canvas_pixel(window, window->pointer.x, window->pointer.y, &x, &y);
        const int inside = (x >= 0) && (y >= 0) && (x < (int)sprite->width) && (y < (int)sprite->height);
        if (args->item == ITEM_SIZE)
        {
            pair_put(&line, "studio.item.size", (const char *const[]){"width", "height"}, sprite->width,
                     sprite->height);
        }
        else if ((args->item == ITEM_PLACE) && inside)
        {
            pair_put(&line, "studio.item.place", (const char *const[]){"x", "y"}, (unsigned int)x, (unsigned int)y);
        }
        else if (args->item == ITEM_FRAME)
        {
            pair_put(&line, "studio.item.frame", (const char *const[]){"frame", "frames"}, doc->frame + 1u,
                     sprite->frames);
        }
        else if (args->item == ITEM_ZOOM)
        {
            // a zoom is over 0 and far below the range of an int
            const unsigned long long percent = (unsigned long long)((doc->zoom * 100.0f) + 0.5f);
            command_line_message_put(&(MessageCfg){.id = "studio.item.zoom",
                                                   .out = &line,
                                                   .number_names = (const char *const[]){"percent"},
                                                   .numbers = &percent,
                                                   .number_count = 1u});
        }
    }
    (void)mmgr_line_finish(&line);
}

static void window_drawn(PixelWindow *window)
{
    static const WindowStatusItem s_items[ITEMS] = {{"studio.item.size", WINDOW_STATUS_ITEM_HOST},
                                                    {"studio.item.place", WINDOW_STATUS_ITEM_HOST},
                                                    {"studio.item.frame", WINDOW_STATUS_ITEM_HOST},
                                                    {"studio.item.zoom", WINDOW_STATUS_ITEM_HOST}};
    const unsigned long long now_ms = clock_milliseconds();
    const StudioDoc *const doc = studio_doc(window->studio);
    window->owed = 0;
    window->spots = 0u;
    window->chrome.covered = window->frame.editor;
    (void)EMBED_CALL(window_chrome.ground, WindowChromeCfg, .chrome = &window->chrome, .frame_read = &window->frame,
                     .palette = window->palette, .raster = window->raster, .time_ms = now_ms);
    EMBED_CALL(window_chrome.panes, WindowChromeCfg, .chrome = &window->chrome, .frame_read = &window->frame,
               .palette = window->palette, .raster = window->raster, .time_ms = now_ms);
    pixel_view_drawn(window);
    pixel_strip_lit(window);
    const WindowStatus status = {.path = (doc != EMBED_NULL) ? doc->path : "",
                                 .indent_tabs = -1,
                                 .notice = (window->said[0] != '\0') ? window->said : EMBED_NULL,
                                 .notice_failed = window->said_failed,
                                 .notice_alone = 1,
                                 .items = s_items,
                                 .items_count = ITEMS,
                                 .item_text = item_text};
    EMBED_CALL(window_chrome.parts, WindowChromeCfg, .chrome = &window->chrome, .frame_read = &window->frame,
               .palette = window->palette, .raster = window->raster, .title = window_titled(window),
               .top_tools = EMBED_NULL, .marked = TOP_MENU_TOOL_NONE,
               .focused = !(window->preferences.preferences.displayed && window->preferences.preferences.focused),
               .status = &status, .time_ms = now_ms);
    EMBED_CALL(window_menubar_glyphs_frame.titles_draw, WindowMenubarGlyphsFrameCfg, .menubar_read = &window->menubar,
               .raster = window->raster, .palette = window->palette, .frame = &window->frame);
    pixel_bar_drawn(window);
    // the open menus go over every part, and the tip over them
    EMBED_CALL(window_menubar_glyphs_frame.menus_draw, WindowMenubarGlyphsFrameCfg, .menubar_read = &window->menubar,
               .raster = window->raster, .palette = window->palette, .frame = &window->frame);
    // the frame's size is pixels, well inside an int
    const Rect whole = {0, 0, (int)window->frame.width, (int)window->frame.height};
    EMBED_CALL(tip_raster.draw, TipRasterCfg, .raster = window->raster, .palette = window->palette, .bounds = whole,
               .scale = window->frame.scale);
    reddo_raster_sent(&(ReddoSentCfg){.system = window->system,
                                      .raster = window->raster,
                                      .kept = &window->kept,
                                      .part = whole,
                                      .border_active = BORDER_ACTIVE,
                                      .border_inactive = window->palette->line});
}

// ---- the frame ----

static int door_run(const char *command, const char *const *words, unsigned int count)
{
    return pixel_window_command(command, words, count, 0);
}

// the play stepped to the frame that shows now. A play that the machine is late for skips no frame
static void play_stepped(PixelWindow *window)
{
    PixelPlay *const play = &window->play;
    const PixelSprite *const sprite = studio_sprite(window->studio);
    const unsigned long long now_ms = clock_milliseconds();
    if (!play->on || (sprite == EMBED_NULL))
    {
        play->on = 0;
        return;
    }
    if (now_ms < play->due_ms)
    {
        return;
    }
    StudioDoc *const doc = studio_doc(window->studio);
    const unsigned int next = studio_frame_next(sprite, doc->frame, play->tag, &play->way);
    doc->frame = (next < sprite->frames) ? next : play->from;
    const unsigned int speed = (window->studio->play_speed != 0u) ? window->studio->play_speed : 100u;
    play->due_ms = now_ms + (((unsigned long long)pixel_duration(sprite, doc->frame) * 100ULL) / speed);
    window->owed = 1;
    window->stale = 1;
}

static unsigned long long sooner(unsigned long long one, unsigned long long other)
{
    return ((other != 0ULL) && ((one == 0ULL) || (other < one))) ? other : one;
}

// the time of the next line of the macro that plays, or 0 with none. A step that hurries has no time to wait for
static unsigned long long macro_due_ms(const PixelWindow *window, unsigned long long now_ms)
{
    if (!pixel_macro_plays())
    {
        return 0ULL;
    }
    const unsigned long long soon_ms = now_ms + MACRO_WAIT_MS;
    return (window->macro_due_ms > soon_ms) ? window->macro_due_ms : soon_ms;
}

static void window_paced(const PixelWindow *window)
{
    if (window->chrome.autohide_moving || window->chrome.buttons_moving)
    {
        reddo_pace_given(REDDO_PACER_REFRESH);
        return;
    }
    const unsigned long long now_ms = clock_milliseconds();
    unsigned long long deadlines[WINDOW_CHROME_WAKES];
    EMBED_CALL(window_chrome.deadlines, WindowChromeCfg, .chrome_read = &window->chrome,
               .buttons_more_read = EMBED_NULL, .deadlines_out = deadlines, .time_ms = now_ms);
    unsigned long long next_ms = sooner(EMBED_CALL(window_tip_read.deadline_ms, TipCfg), menus_rest_due());
    next_ms = sooner(next_ms, window_hands.due_ms());
    next_ms = sooner(next_ms, pixel_preferences_due(window));
    next_ms = sooner(next_ms, window->play.on ? window->play.due_ms : 0ULL);
    next_ms = sooner(next_ms, macro_due_ms(window, now_ms));
    for (unsigned int at = 0u; at < WINDOW_CHROME_WAKES; at += 1u)
    {
        next_ms = sooner(next_ms, deadlines[at]);
    }
    reddo_pace_given(reddo_pace_until(next_ms, now_ms));
}

static void window_framed(PixelWindow *window)
{
    // Each input draws a frame, and a command must not run between two inputs of the command before it. The frame of
    // the last input takes the commands that wait. A press must land where the pointer goes, and thus the commands wait
    // for the end of its glide too
    if (!reddo_drive_waits() && (window_hands.due_ms() == 0ULL) && !pixel_macro_plays())
    {
        (void)reach_take(&(ReachCfg){.run = door_run});
    }
    play_stepped(window);
    chrome_ticked(window);
    // Windows gives the first size while the window opens, and no window takes a picture then. The frame stays owed
    if (window->owed && (window->system != EMBED_NULL) && (window->frame.width != 0u) &&
        (window->raster != EMBED_NULL) && (window->raster->pixels != EMBED_NULL))
    {
        window_drawn(window);
    }
    pixel_preferences_framed(window);
    window_paced(window);
}

// ---- the pointer ----

static void pointer_placed(PixelWindow *window, const Input *input)
{
    unsigned int shape = window->pointer.shape;
    unsigned int at = 0u;
    if ((input->type != INPUT_LEFT) && (window->held == PIXEL_HELD_NONE))
    {
        shape = pixel_menus_hold(window, input)
                    ? POINTER_ARROW
                    : EMBED_CALL(window_chrome.pointer_shape, WindowChromeCfg, .hit = chrome_hit(window, input));
        const PixelSpot *const spot = pixel_view_spot(window, input->x, input->y);
        const int pressed = strip_hit(window, input, &at) || ((spot != EMBED_NULL) && (spot->command != EMBED_NULL));
        const int hand = (spot != EMBED_NULL) && (spot->part == PIXEL_SPOT_CANVAS) &&
                         (window->space || (window->studio->tool == STUDIO_HAND));
        shape = (shape == POINTER_SHAPES) ? ((pressed || hand) ? POINTER_HAND : POINTER_ARROW) : shape;
    }
    const int off = input->type == INPUT_LEFT;
    (void)EMBED_CALL(pointer_place_table.place, PointerPlaceCfg, .pointer = &window->pointer,
                     .x = off ? window->pointer.x : input->x, .y = off ? window->pointer.y : input->y, .shape = shape,
                     .shown = !off);
}

void pixel_pointer_sent(PixelWindow *window)
{
    const int preferring = (window->preferences_system != EMBED_NULL) && window->preferences.pointer.shown;
    Pointer *const pointer = preferring ? &window->preferences.pointer : &window->pointer;
    const System *const system = preferring ? window->preferences_system : window->system;
    const int scale = preferring ? window->preferences.preferences.scale : window->frame.scale;
    const Rect part = EMBED_CALL(window_pointer_read.rect, PointerReadCfg, .pointer_read = pointer, .scale = scale);
    const int shown = pointer->shown && (part.width > 0) && (part.height > 0);
    if (!shown)
    {
        if (window->shown_sent)
        {
            EMBED_CALL(window_system_pointer.put, SystemPointerCfg, .at = 0u, .system_read = system, .shown = 0);
            window->shown_sent = 0;
        }
        return;
    }
    const Color *const picture = EMBED_CALL(pointer_raster.picture, PointerRasterCfg, .pointer = pointer,
                                            .palette = window->palette, .scale = scale);
    const int pictured = (window->pointer_sent == pointer) && (window->shape_sent == pointer->shape) &&
                         (window->bakes_sent == pointer->sheet.bakes) && (window->scale_sent == scale);
    // the sides of a picture are a few dozen pixels
    EMBED_CALL(window_system_pointer.put, SystemPointerCfg, .at = 0u, .system_read = system,
               .picture = pictured ? EMBED_NULL : picture, .width = (unsigned int)part.width,
               .height = (unsigned int)part.height, .x = part.x, .y = part.y, .shown = 1);
    window->pointer_sent = pointer;
    window->shape_sent = pointer->shape;
    window->bakes_sent = pointer->sheet.bakes;
    window->scale_sent = scale;
    window->shown_sent = 1;
}

// the tip of a tool of the strip or of a control of the view: the label of its command with its keys
static void tip_pointed(PixelWindow *window, const Input *input)
{
    unsigned int count = 0u;
    const Tool *const tools = pixel_strip_tools(&count);
    unsigned int at = 0u;
    const int strip = strip_hit(window, input, &at) && (at < count);
    const PixelSpot *const spot = strip ? EMBED_NULL : pixel_view_spot(window, input->x, input->y);
    const char *const command = strip ? tools[at].command : ((spot != EMBED_NULL) ? spot->command : EMBED_NULL);
    CommandLineItem item;
    if ((menus_levels() != 0u) || (command == EMBED_NULL) || !menus_named(&(MenusCfg){.name = command, .item = &item}))
    {
        tip_cleared(window);
        return;
    }
    const Rect anchor = strip
                            ? EMBED_CALL(window_side_menu.button, SideMenuCfg,
                                         .side_menu_read = &window->chrome.side_menu, .frame = &window->frame, .at = at)
                            : spot->rect;
    window->owed = EMBED_CALL(tip_pointer.point, TipPointCfg, .label = item.label, .keys = item.keys, .anchor = anchor,
                              .beside = strip, .time_ms = clock_milliseconds()) ||
                   window->owed;
}

static void chrome_moved(PixelWindow *window, const Input *input)
{
    const Rect mark = EMBED_CALL(window_bar_mark.rect, BarMarkCfg, .frame = &window->frame);
    const unsigned int bits =
        EMBED_CALL(window_chrome.move, WindowChromeCfg, .chrome = &window->chrome, .frame = &window->frame,
                   .palette = window->palette, .menubar = &window->menubar, .menu_open = menus_levels() > 0u,
                   .mark = mark, .x = input->x, .y = input->y, .time_ms = clock_milliseconds());
    window->owed = (bits != 0u) || window->owed;
    tip_pointed(window, input);
}

// a press where the chrome takes it: a control, the caption, a border, or a tool of the strip
static int chrome_pressed(PixelWindow *window, const Input *input)
{
    const unsigned int hit = chrome_hit(window, input);
    (void)EMBED_CALL(window_chrome.press, WindowChromeCfg, .chrome = &window->chrome, .frame_read = &window->frame,
                     .hit = hit, .x = input->x, .y = input->y, .time_ms = clock_milliseconds());
    if (hit != HIT_CLIENT)
    {
        return 1;
    }
    unsigned int at = 0u;
    if ((input->button != BUTTON_LEFT) || !strip_hit(window, input, &at))
    {
        return 0;
    }
    // the tools are fewer than an int counts
    EMBED_CALL(window_chrome.tool_press, WindowChromeCfg, .chrome = &window->chrome, .frame_read = &window->frame,
               .at = (int)at, .time_ms = clock_milliseconds());
    pixel_strip_pressed(window, at);
    return 1;
}

static void chrome_released(PixelWindow *window, const Input *input)
{
    const unsigned int pressed = window->chrome.pressed;
    window->chrome.pressed = (input->button != BUTTON_RIGHT) ? HIT_CLIENT : pressed;
    EMBED_CALL(window_chrome.release, WindowChromeCfg, .chrome = &window->chrome, .frame_read = &window->frame,
               .buttons_more = EMBED_NULL, .time_ms = clock_milliseconds());
    // a control pressed and let go over itself acts
    if ((input->button != BUTTON_RIGHT) && (pressed != HIT_CLIENT) && (chrome_hit(window, input) == pressed))
    {
        const unsigned int size = (pressed == HIT_MINIMIZE) ? ACT_MINIMIZE : ACT_MAXIMIZE;
        const int sizes = (pressed == HIT_MINIMIZE) || (pressed == HIT_MAXIMIZE);
        EMBED_CALL(system_table.act, SystemCfg, .system = window->system, .act = sizes ? size : ACT_CLOSE);
    }
}

// ---- the inputs ----

// the presses in a row, as those of reddo count
static void clicks_counted(PixelWindow *window, const Input *input)
{
    const unsigned long long now_ms = clock_milliseconds();
    const int across = input->x - window->clicked_x;
    const int down = input->y - window->clicked_y;
    const int adjacent = (across <= CLICK_ADJACENT) && (across >= -CLICK_ADJACENT) && (down <= CLICK_ADJACENT) &&
                         (down >= -CLICK_ADJACENT);
    const int again = adjacent && (input->button == window->clicked_button) && (now_ms <= window->click_deadline_ms);
    window->clicks = again ? (window->clicks + 1u) : 1u;
    window->clicked_button = input->button;
    window->clicked_x = input->x;
    window->clicked_y = input->y;
    window->click_deadline_ms = now_ms + DOUBLE_CLICK_MS;
}

// The command of a key that goes down while the space bar is down. The catalog names such keys with the space bar first
static int space_keyed(const char *name, CommandLineItem *item)
{
    char keys[LABEL_MAX_LEN];
    VerbaLinea line = mmgr_line_over(keys, EMBED_SIZEOF(keys));
    CommandLineItem held;
    if (!menus_named(&(MenusCfg){.name = reddo_key_command(REDDO_KEY_HOLD), .item = &held}))
    {
        return 0;
    }
    mmgr_line_put(&line, held.keys);
    mmgr_line_ch(&line, '+');
    mmgr_line_put(&line, name);
    return mmgr_line_finish(&line) && menus_keyed(&(MenusCfg){.name = keys, .item = item});
}

// A key that no part of the view takes. Escape and Enter end a stroke or the floating pixels. A digit sets the zoom,
// and another key runs the command that the catalog gives it
static void key_passed(PixelWindow *window, const char *name)
{
    static const char *const s_zooms[] = {"100", "200", "400", "800", "1600", "3200"};
    Studio *const studio = window->studio;
    const int leaves = reddo_key_is(name, REDDO_KEY_CANCEL);
    if ((leaves || reddo_key_is(name, REDDO_KEY_ACCEPT)) &&
        ((studio->stroke.active != 0u) || (studio->floating.active != 0u)))
    {
        leaves ? pixel_work_dropped(studio) : pixel_work_ended(studio);
        window->stale = 1;
        return;
    }
    if (leaves && ((studio->show & STUDIO_SHOW_FULL) != 0u))
    {
        (void)pixel_window_command("toggle-fullscreen-preview", EMBED_NULL, 0u, 1);
        return;
    }
    for (unsigned int at = 0u; !window->space && (at < (EMBED_SIZEOF(s_zooms) / EMBED_SIZEOF(s_zooms[0]))); at += 1u)
    {
        if (reddo_key_is(name, REDDO_KEY_ZOOM_100 + at))
        {
            (void)pixel_window_command("zoom-level", &s_zooms[at], 1u, 1);
            return;
        }
    }
    CommandLineItem item;
    if (window->space ? space_keyed(name, &item) : menus_keyed(&(MenusCfg){.name = name, .item = &item}))
    {
        char command[LABEL_MAX_LEN];
        pixel_name_put(command, LABEL_MAX_LEN, item.command);
        (void)pixel_window_command(command, EMBED_NULL, 0u, 1);
    }
}

static void window_input(const EachInputCfg *args)
{
    // Explicit cast reads the context as the state that the open gave
    PixelWindow *const window = (PixelWindow *)args->context;
    const Input *const input = args->input;
    // The system can give the focus while it makes the window. A leave of the system does not take away a pointer that
    // the door drives
    if ((window->system == EMBED_NULL) || ((input->type == INPUT_LEFT) && window_hands.state()->own))
    {
        return;
    }
    if (input->type <= INPUT_WHEEL)
    {
        pointer_placed(window, input);
        pixel_pointer_sent(window);
    }
    if (input->type == INPUT_DOWN)
    {
        tip_cleared(window);
        clicks_counted(window, input);
        const int free_pointer = window->held == PIXEL_HELD_NONE;
        if (!free_pointer || (!pixel_menus_pressed(window, input) && !chrome_pressed(window, input)))
        {
            pixel_view_pressed(window, input);
        }
        window->owed = 1;
    }
    else if (input->type == INPUT_UP)
    {
        chrome_released(window, input);
        pixel_view_released(window, input);
        window->owed = 1;
    }
    else if (input->type == INPUT_MOVED)
    {
        if (window->held == PIXEL_HELD_NONE)
        {
            chrome_moved(window, input);
            pixel_menus_moved(window, input);
        }
        pixel_view_moved(window, input);
    }
    else if (input->type == INPUT_LEFT)
    {
        tip_cleared(window);
        EMBED_CALL(window_chrome.leave, WindowChromeCfg, .chrome = &window->chrome, .frame_read = &window->frame,
                   .time_ms = clock_milliseconds());
        window->owed = 1;
    }
    else if (input->type == INPUT_WHEEL)
    {
        if (!pixel_menus_wheeled(window, input))
        {
            pixel_view_wheeled(window, input);
        }
        window->owed = 1;
    }
    else if (input->type == INPUT_KEY)
    {
        tip_cleared(window);
        // the text of a key that opens the prompt is not a text of it
        const int asked = window->prompt.open;
        if (!pixel_prompt_keyed(window, input->name) && !pixel_menus_keyed(window, input->name))
        {
            key_passed(window, input->name);
        }
        window->text_taken = !asked && window->prompt.open;
        window->owed = 1;
    }
    else if (input->type == INPUT_TEXT)
    {
        if (!window->text_taken)
        {
            pixel_prompt_typed(window, input->text, input->size);
        }
        window->text_taken = 0;
        window->owed = 1;
    }
    else if ((input->type == INPUT_KEY_PRESSED) || (input->type == INPUT_KEY_RELEASED))
    {
        window->space = reddo_key_is(input->name, REDDO_KEY_HOLD) ? (input->type == INPUT_KEY_PRESSED) : window->space;
        return;
    }
    else if (input->type == INPUT_FOCUS)
    {
        // the focus is on the studio, and not on Preferences
        window->preferences.preferences.focused = 0;
        window->preferences.pending = 1;
        window->owed = 1;
    }
    else if (input->type == INPUT_BLUR)
    {
        window->space = 0;
    }
    window_framed(window);
}

// An input of the door or of a macro taken as one of the system. The system gives the character of a key after the key,
// and these give none. Thus the text after such a key is a text of its own
static void window_driven(PixelWindow *window, const Input *input)
{
    window_input(&(EachInputCfg){.context = window, .input = input});
    window->text_taken = 0;
}

// The next line of the macro that plays. A key and a text go in as inputs of the window, and a command runs as one of
// the door
static void macro_stepped(PixelWindow *window)
{
    PixelMacroLine line;
    const unsigned long long now_ms = clock_milliseconds();
    if (!pixel_macro_plays() || (now_ms < window->macro_due_ms))
    {
        return;
    }
    window->macro_due_ms = now_ms + pixel_macro_pace_ms();
    if (!pixel_macro_next(window->studio, &line))
    {
        pixel_window_told(window);
        window->owed = 1;
        return;
    }
    if (line.type == INPUT_LINE_NONE)
    {
        if (pixel_window_command(line.text, line.words, line.count, 0) != 1)
        {
            pixel_macro_ended();
        }
        return;
    }
    const int key = line.type == INPUT_LINE_KEY;
    window_driven(
        window,
        &(Input){.type = key ? INPUT_KEY : INPUT_TEXT, .name = line.text, .text = line.text, .size = line.size});
}

static void window_woken(void *context)
{
    // Explicit cast reads the context as the state that the open gave
    PixelWindow *const window = (PixelWindow *)context;
    window_framed(window);
    window_hands.glide();
    Input driven;
    while (reddo_drive_next(&driven))
    {
        window_driven(window, &driven);
    }
    macro_stepped(window);
    window_paced(window);
}

static void window_sized(const EachWidthHeightScaleCfg *args)
{
    // Explicit cast reads the context as the state that the open gave
    PixelWindow *const window = (PixelWindow *)args->context;
    (void)pixel_chrome_sized(window, args->width, args->height, args->scale);
    // the window has no picture at its new size
    reddo_kept_lost(&window->kept);
    pixel_pointer_sent(window);
    window_framed(window);
}

static void window_closing(void *context)
{
    // Explicit cast reads the context as the state that the open gave
    PixelWindow *const window = (PixelWindow *)context;
    (void)pixel_window_command("exit", EMBED_NULL, 0u, 1);
    window_framed(window);
}

static unsigned int window_hit(const EachInputCfg *args)
{
    // Explicit cast reads the context as the state that the open gave
    return chrome_hit((const PixelWindow *)args->context, args->input);
}

static void window_displayed(const CallbackCfgEachDisplayedCfg *args)
{
    // Explicit cast reads the context as the state that the open gave
    PixelWindow *const window = (PixelWindow *)args->context;
    EMBED_CALL(window_chrome.shown, WindowChromeCfg, .chrome = &window->chrome, .on = args->displayed,
               .time_ms = clock_milliseconds());
    window->owed = 1;
    window_framed(window);
}

static void motion_read(PixelWindow *window)
{
    window->chrome.motion_system =
        EMBED_CALL(window_system_position.motion_reduce, SystemPositionCfg, .system_read = window->system);
    EMBED_CALL(window_chrome.motion, WindowChromeCfg, .chrome = &window->chrome, .frame = &window->frame,
               .palette = window->palette, .menubar = &window->menubar, .time_ms = clock_milliseconds());
    window->owed = 1;
}

static void window_motion(void *context)
{
    // Explicit cast reads the context as the state that the open gave
    PixelWindow *const window = (PixelWindow *)context;
    motion_read(window);
    window_framed(window);
}

// ---- the open and the close ----

static const SystemEvents s_events = {
    .sized = window_sized,
    .input = window_input,
    .woken = window_woken,
    .closing = window_closing,
    .hit = window_hit,
    .displayed = window_displayed,
    .motion = window_motion,
};

static int parts_taken(PixelWindow *window)
{
    EMBED_CALL(system_width.display_max, SystemWidthCfg, .width = &window->monitor_width,
               .height = &window->monitor_height);
    if (!EMBED_CALL(window_block_size.init, BlockSizeCfg, .pages = window_block_pages(), .width = window->monitor_width,
                    .height = window->monitor_height))
    {
        return window_refused(command_line_message("studio.window.block-not-there"));
    }
    char reason[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    if (!EMBED_CALL(window_glyphs.init, GlyphsCfg, .faces = window_glyph_faces(), .err_msg = &why))
    {
        (void)mmgr_line_finish(&why);
        return window_refused(reason);
    }
    EMBED_CALL(window_icons.init, IconsCfg, .shapes = reddo_icons, .shapes_count = REDDO_ICONS_COUNT);
    EMBED_CALL(palette_scheme.own_init, PaletteCfg, .own = &window->palette_own, .scheme = SCHEME_DARK);
    window->palette = &window->palette_own.colors;
    return chrome_begun(window) || window_refused(command_line_message("studio.window.block-not-there"));
}

// the window opened over three quarters of the largest monitor, at its middle
static int system_opened(PixelWindow *window)
{
    const unsigned int width = (window->monitor_width * 3u) / 4u;
    const unsigned int height = (window->monitor_height * 3u) / 4u;
    // a window inside a monitor has sides far below the range of an int
    const WindowPosition place = {(int)((window->monitor_width - width) / 2u),
                                  (int)((window->monitor_height - height) / 2u), width, height, 0};
    char reason[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    window->system = EMBED_CALL(system_position_title.open, SystemPositionTitleCfg, .place = &place,
                                .title = command_line_message("studio.name"), .events = &s_events, .context = window,
                                .err_msg = &why);
    if (window->system == EMBED_NULL)
    {
        (void)mmgr_line_finish(&why);
        return window_refused(reason);
    }
    motion_read(window);
    // Windows gives the size while the window opens. The other systems give it with the first events
    return (window->frame.scale != 0) ||
           pixel_chrome_sized(
               window, width, height,
               EMBED_CALL(window_system_position.scale, SystemPositionCfg, .system_read = window->system)) ||
           window_refused(command_line_message("studio.window.block-not-there"));
}

static int door_opened(PixelWindow *window)
{
    char root[PATH_MAX_LEN] = "";
    char reason[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    // the door finds a window by the whole path of its folder
    (void)EMBED_CALL(query_capacity_path_internal.path_full, QueryCapacityPathCtx, .path = ".", .full = root,
                     .capacity = EMBED_SIZEOF(root));
    window->door = reach_open(&(ReachCfg){.root = root, .woken = window_woken_by, .err_msg = &why});
    if (!window->door)
    {
        (void)mmgr_line_finish(&why);
        return window_refused(reason);
    }
    return 1;
}

// the icons of the program, which the system copies. The window goes on without them where the pool has no cell
static void icon_given(const PixelWindow *window)
{
    Raster title;
    Raster taskbar;
    if (EMBED_CALL(path_icon.window, PathIconCfg, .icon = &s_reddo_icon, .title = &title, .taskbar = &taskbar,
                   .owner = PIXEL_OWNER))
    {
        EMBED_CALL(system_title_icon.icon, SystemTitleIconCfg, .system = window->system, .title_icon = &title,
                   .taskbar_icon = &taskbar);
        g_platform_guard->buf_release(title.pixels, PIXEL_OWNER);
    }
}

static void window_given(PixelWindow *window)
{
    EMBED_CALL(embed_atomic_word_table.store, EmbedAtomicWordStoreCfg, .word = &window->ended, .value = 1u);
    if (window->door)
    {
        reach_forget();
        reach_close();
    }
    window_ground_waking(EMBED_NULL);
    pixel_preferences_ended(window);
    EMBED_CALL(window_chrome.end, WindowChromeCfg, .chrome = &window->chrome, .time_ms = clock_milliseconds());
    reddo_kept_released(&window->kept);
    pixel_view_ended();
    EMBED_CALL(framebuffer_rings.free, FramebufferRingsCfg);
    if (window->system != EMBED_NULL)
    {
        // the surface of the pointer closes before the window that it is over
        EMBED_CALL(window_system_pointer.close, SystemPointerCfg, .shown = 0);
        EMBED_CALL(system_table.free, SystemCfg, .system = window->system);
        window->system = EMBED_NULL;
    }
    EMBED_CALL(window_glyphs.free, GlyphsCfg);
    EMBED_CALL(window_block_size.free, BlockSizeCfg);
}

int pixel_window_ran(Studio *studio)
{
    PixelWindow *const window = &s_window;
    window->studio = studio;
    window->stale = 1;
    const int opened = parts_taken(window) && system_opened(window) && door_opened(window);
    if (opened)
    {
        (void)reddo_pacer_begun(window->system);
        window_framed(window);
        icon_given(window);
        EMBED_CALL(system_table.run, SystemCfg, .system = window->system);
        reddo_pacer_ended();
    }
    window_given(window);
    return opened;
}

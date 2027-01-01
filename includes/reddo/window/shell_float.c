// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// shell_float.c: the floating window of a studio (shell_float.h). The system moves the focus while it opens or closes a
// window, and so it can call the studio inside that call. The frame of such a call leaves this window alone
#include "shell_float.h"

#include "graphics/glass/glass.h"
#include "text/messages/messages.h"
#include "window/block.h"

// the border of a window that has the focus, on a system where the program draws it, as that of the studio
#define FLOAT_BORDER_ACTIVE FORMATS_RGB(0x6bu, 0x69u, 0xd6u)
// the pixels of the page between the window and the foot of the studio, where it opens first
#define FLOAT_FOOT 48

// The window, its raster and the pixels that it shows, and the pointer over it. `place` is where it was last, and
// `placed` is 1 where it was open before. `holds` is 1 from a press of the door to its release
typedef struct
{
    const ReddoFloatHooks *hooks;
    System *system;
    Raster raster;
    ReddoKept kept;
    Pointer pointer;
    WindowPosition place;
    int placed;
    int shown;
    int turning;
    int owed;
    int holds;
} ReddoFloat;
static ReddoFloat s_float;

void reddo_float_shown(const ReddoFloatHooks *hooks, int shown)
{
    s_float.hooks = hooks;
    s_float.shown = shown;
    s_float.owed = 1;
}

void reddo_float_owed(void)
{
    s_float.owed = 1;
}

int reddo_float_place(int *x_out, int *y_out)
{
    WindowPosition own;
    WindowPosition over;
    if (s_float.system == EMBED_NULL)
    {
        return 0;
    }
    EMBED_CALL(window_system_position.place, SystemPositionCfg, .system_read = s_float.system, .position_out = &own);
    EMBED_CALL(window_system_position.place, SystemPositionCfg, .system_read = reddo_shell()->system,
               .position_out = &over);
    *x_out = own.x - over.x;
    *y_out = own.y - over.y;
    return 1;
}

Pointer *reddo_float_pointed(const System **system_out)
{
    *system_out = s_float.system;
    return ((s_float.system != EMBED_NULL) && s_float.pointer.shown) ? &s_float.pointer : EMBED_NULL;
}

// ---- the events ----

static void float_sized(const EachWidthHeightScaleCfg *args)
{
    Raster drawn = s_float.raster;
    if (EMBED_CALL(block_raster.init, BlockRasterCfg, .raster = &drawn, .width = args->width, .height = args->height,
                   .part = BLOCK_DIALOG))
    {
        s_float.raster = drawn;
    }
    reddo_kept_lost(&s_float.kept);
    s_float.owed = 1;
    reddo_shell_woken();
}

static void float_input(const EachInputCfg *args)
{
    const Input *const input = args->input;
    const int inside = (input->type == INPUT_MOVED) || (input->type == INPUT_DOWN) || (input->type == INPUT_UP);
    if (inside || (input->type == INPUT_LEFT))
    {
        const int moves = inside && s_float.hooks->moves(input->x, input->y);
        (void)EMBED_CALL(pointer_place_table.place, PointerPlaceCfg, .pointer = &s_float.pointer, .x = input->x,
                         .y = input->y, .shape = moves ? POINTER_ARROW : POINTER_HAND, .shown = inside);
        reddo_shell_pointer_sent();
    }
    if (inside || (input->type == INPUT_BLUR))
    {
        s_float.hooks->input(input);
    }
    else if ((input->type == INPUT_KEY) || (input->type == INPUT_TEXT) || (input->type == INPUT_KEY_PRESSED) ||
             (input->type == INPUT_KEY_RELEASED))
    {
        // a command of the key can close this window, and the window stays up to the end of its event
        s_float.turning = 1;
        reddo_shell_input(input);
        s_float.turning = 0;
    }
    reddo_shell_woken();
}

static void float_closing(void *context)
{
    (void)context;
    s_float.hooks->closing();
    reddo_shell_woken();
}

static unsigned int float_hit(const EachInputCfg *args)
{
    return s_float.hooks->moves(args->input->x, args->input->y) ? HIT_CAPTION : HIT_CLIENT;
}

static void float_displayed(const CallbackCfgEachDisplayedCfg *args)
{
    (void)args;
    s_float.owed = 1;
    reddo_shell_woken();
}

// a wake and a change of the wish for less motion go to the window of the studio
static void float_nothing(void *context)
{
    (void)context;
}

// ---- the window ----

// the window opened at its last place, or the first time at the middle of the foot of the studio
static void float_opened(void)
{
    static const SystemEvents s_events = {.sized = float_sized,
                                          .input = float_input,
                                          .woken = float_nothing,
                                          .closing = float_closing,
                                          .hit = float_hit,
                                          .displayed = float_displayed,
                                          .motion = float_nothing};
    ReddoShell *const shell = reddo_shell();
    WindowPosition *const place = &s_float.place;
    s_float.hooks->wanted(&place->width, &place->height);
    if (!s_float.placed)
    {
        WindowPosition over;
        EMBED_CALL(window_system_position.place, SystemPositionCfg, .system_read = shell->system,
                   .position_out = &over);
        // the sides of a window are far inside an int
        place->x = over.x + (((int)over.width - (int)place->width) / 2);
        place->y = (over.y + (int)over.height) - (int)place->height - reddo_shell_paged(FLOAT_FOOT);
    }
    EMBED_CALL(window_pointer.init, PointerCfg, .pointer = &s_float.pointer);
    char reason[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    s_float.turning = 1;
    s_float.system = EMBED_CALL(system_position_title.owner_open, SystemPositionTitleCfg, .owner = shell->system,
                                .place = place, .title = command_line_message(s_float.hooks->title),
                                .events = &s_events, .context = &s_float, .err_msg = &why);
    s_float.turning = 0;
    (void)mmgr_line_finish(&why);
    if (s_float.system == EMBED_NULL)
    {
        reddo_shell_said(s_float.hooks->title, reason, 1);
        s_float.shown = 0;
        s_float.hooks->closing();
        return;
    }
    s_float.placed = 1;
    float_sized(&(EachWidthHeightScaleCfg){.context = &s_float, .width = place->width, .height = place->height});
}

int reddo_float_ended(void)
{
    if (s_float.turning || (s_float.system == EMBED_NULL))
    {
        return !s_float.turning;
    }
    EMBED_CALL(window_system_position.place, SystemPositionCfg, .system_read = s_float.system,
               .position_out = &s_float.place);
    s_float.turning = 1;
    EMBED_CALL(system_table.close, SystemCfg, .system = s_float.system);
    EMBED_CALL(system_table.free, SystemCfg, .system = s_float.system);
    s_float.system = EMBED_NULL;
    s_float.turning = 0;
    s_float.raster = (Raster){0};
    s_float.pointer.shown = 0;
    s_float.holds = 0;
    reddo_kept_released(&s_float.kept);
    EMBED_CALL(block_part.given, BlockPartCfg, .part = BLOCK_DIALOG, .segment = 0u);
    return 1;
}

static void float_drawn(void)
{
    ReddoShell *const shell = reddo_shell();
    const Palette *const palette = shell->palette;
    Raster *const studio = shell->raster;
    // the sides of a raster are far inside an int
    const Rect whole = {0, 0, (int)s_float.raster.width, (int)s_float.raster.height};
    const Under table = EMBED_CALL(glass_glass.table, GlassCfg, .background_fill = EMBED_NULL, .color = palette->deep,
                                   .glass = palette->glass, .grain = palette->grain);
    s_float.owed = 0;
    EMBED_CALL(raster_rect_radius_background.pane, RasterRectRadiusBackgroundCfg, .raster = &s_float.raster,
               .background_fill = table, .rect = whole, .radius = 0u, .inner = palette->glass);
    shell->raster = &s_float.raster;
    s_float.hooks->drawn(shell);
    shell->raster = studio;
    reddo_raster_sent(&(ReddoSentCfg){.system = s_float.system,
                                      .raster = &s_float.raster,
                                      .kept = &s_float.kept,
                                      .part = whole,
                                      .border_active = FLOAT_BORDER_ACTIVE,
                                      .border_inactive = palette->line});
}

void reddo_float_framed(void)
{
    if (s_float.turning || (reddo_shell()->system == EMBED_NULL))
    {
        return;
    }
    if (!s_float.shown)
    {
        (void)reddo_float_ended();
        return;
    }
    if (s_float.system == EMBED_NULL)
    {
        float_opened();
    }
    if (s_float.owed && (s_float.system != EMBED_NULL) && (s_float.raster.pixels != EMBED_NULL))
    {
        float_drawn();
    }
}

int reddo_float_driven(const Input *input)
{
    int x = 0;
    int y = 0;
    const int points = (input->type == INPUT_MOVED) || (input->type == INPUT_DOWN) || (input->type == INPUT_UP);
    if (!points || !reddo_float_place(&x, &y))
    {
        return 0;
    }
    Input own = *input;
    own.x -= x;
    own.y -= y;
    const int inside =
        (own.x >= 0) && (own.y >= 0) && (own.x < (int)s_float.raster.width) && (own.y < (int)s_float.raster.height);
    if (!inside && !s_float.holds)
    {
        return 0;
    }
    s_float.holds = (input->type == INPUT_DOWN) || (s_float.holds && (input->type != INPUT_UP));
    s_float.hooks->input(&own);
    return 1;
}

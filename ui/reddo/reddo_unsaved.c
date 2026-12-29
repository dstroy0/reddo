// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// reddo_unsaved.c: the question of Spine about a file with unsaved changes, before the window of reddo closes
#include "reddo_parts.h"
#include "window/dialog.h"

// The question is the dialog of includes/window/dialog.h in a window of its own, over the main window. Its shape copies
// the window of Preferences (reddo_preferences.c). An event of the window changes the dialog and wakes the main window.
// The frame of the main window opens it, draws it, closes it and takes its answer. Thus no event of the window closes
// that window.
//
// While the question shows, the main window takes no press, key or wheel. A key that comes to the main window goes to
// the question

// the buttons in the order of Spine, and their count
#define UNSAVED_CONTINUE 0u
#define UNSAVED_SAVE 1u
#define UNSAVED_CANCEL 2u
#define UNSAVED_BUTTONS 3u

// The dialog with the button of its last answer, UNSAVED_BUTTONS for none. Then its window with the raster and the
// pointer. `turning` is 1 while the system opens or closes that window, as it can call the main window in that call.
// `owed` is 1 where the window owes a frame
typedef struct
{
    Dialog dialog;
    unsigned int answer;
    System *system;
    Raster raster;
    Pointer pointer;
    int turning;
    int owed;
} ReddoUnsaved;

static ReddoUnsaved s_unsaved = {.answer = UNSAVED_BUTTONS};

int reddo_unsaved_displayed(void)
{
    return s_unsaved.dialog.displayed;
}

int reddo_unsaved_asked(const ReddoCfg *args)
{
    Reddo *const reddo = args->reddo;
    if (s_unsaved.dialog.displayed || !reddo->viewed || (reddo->close_unasked != 0) ||
        !EMBED_CALL(reddo_text.modified, ReddoTextCfg, .key = reddo->view_key))
    {
        return s_unsaved.dialog.displayed;
    }
    const char *const labels[UNSAVED_BUTTONS] = {command_line_message("reddo.unsaved-continue"),
                                                 command_line_message("reddo.unsaved-save"),
                                                 command_line_message("reddo.unsaved-cancel")};
    EMBED_CALL(window_dialog.init, DialogCfg, .dialog = &s_unsaved.dialog);
    EMBED_CALL(window_pointer.init, PointerCfg, .pointer = &s_unsaved.pointer);
    s_unsaved.answer = UNSAVED_BUTTONS;
    s_unsaved.owed = 1;
    reddo->owed = 1;
    return EMBED_CALL(dialog_asking.ask, DialogAskCfg, .dialog = &s_unsaved.dialog, .title = reddo->title,
                      .body = command_line_message("reddo.unsaved-changes"), .labels = labels, .count = UNSAVED_BUTTONS,
                      .preferred = UNSAVED_SAVE);
}

// The change `change` of the dialog taken. An answer waits for the next frame of the main window, and a close of the
// dialog is Cancel
static void unsaved_changed(const DialogChange *change)
{
    s_unsaved.owed = (change->type != DIALOG_NOTHING) || s_unsaved.owed;
    s_unsaved.answer = (change->type == DIALOG_ANSWERED) ? change->button : s_unsaved.answer;
}

void reddo_unsaved_keyed(const ReddoCfg *args)
{
    DialogChange change = {DIALOG_NOTHING, DIALOG_BUTTONS_MAX};
    EMBED_CALL(dialog_keys.key, DialogKeyCfg, .dialog = &s_unsaved.dialog, .name = args->text, .change = &change);
    unsaved_changed(&change);
    args->reddo->owed = 1;
}

Pointer *reddo_unsaved_pointed(System **system_out)
{
    *system_out = s_unsaved.system;
    return ((s_unsaved.system != EMBED_NULL) && s_unsaved.pointer.shown) ? &s_unsaved.pointer : EMBED_NULL;
}

// the main window woken, whose frame draws the question or closes it
static void unsaved_told(Reddo *reddo)
{
    EMBED_CALL(system_table.wake, SystemCfg, .system = reddo->system);
}

static void unsaved_sized(const EachWidthHeightScaleCfg *args)
{
    Raster drawn = s_unsaved.raster;
    if (EMBED_CALL(block_raster.init, BlockRasterCfg, .raster = &drawn, .width = args->width, .height = args->height,
                   .part = BLOCK_DIALOG))
    {
        s_unsaved.raster = drawn;
        EMBED_CALL(dialog_width.resize, DialogWidthCfg, .dialog = &s_unsaved.dialog, .width = args->width,
                   .height = args->height, .scale = args->scale);
    }
    s_unsaved.owed = 1;
    // Explicit cast reads the context as the state that the open gave
    unsaved_told((Reddo *)args->context);
}

// the place of `input` on the window: a button or the close mark is the client, and the rest of the head moves it
static unsigned int unsaved_hit(const EachInputCfg *args)
{
    const Rect head = EMBED_CALL(window_dialog_read.head_rect, DialogReadCfg, .dialog_read = &s_unsaved.dialog);
    const Rect mark = EMBED_CALL(window_dialog_read.close_rect, DialogReadCfg, .dialog_read = &s_unsaved.dialog);
    const int moves = EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg, .rect = head, .x = args->input->x,
                                 .y = args->input->y) &&
                      !EMBED_CALL(glass_raster_rect.rect_holds, RasterRectCfg, .rect = mark, .x = args->input->x,
                                  .y = args->input->y);
    return moves ? HIT_CAPTION : HIT_CLIENT;
}

static void unsaved_input(const EachInputCfg *args)
{
    // Explicit cast reads the context as the state that the open gave
    Reddo *const reddo = (Reddo *)args->context;
    const Input *const input = args->input;
    Dialog *const dialog = &s_unsaved.dialog;
    DialogChange change = {DIALOG_NOTHING, DIALOG_BUTTONS_MAX};
    if ((input->type == INPUT_DOWN) && (input->button == BUTTON_LEFT))
    {
        EMBED_CALL(dialog_point.press, DialogPointCfg, .dialog = dialog, .x = input->x, .y = input->y,
                   .change = &change);
    }
    else if ((input->type == INPUT_UP) && (input->button == BUTTON_LEFT))
    {
        EMBED_CALL(dialog_point.release, DialogPointCfg, .dialog = dialog, .x = input->x, .y = input->y,
                   .change = &change);
    }
    else if ((input->type == INPUT_MOVED) || (input->type == INPUT_LEFT))
    {
        const int inside = input->type == INPUT_MOVED;
        EMBED_CALL(dialog_point.move, DialogPointCfg, .dialog = dialog, .x = inside ? input->x : -1,
                   .y = inside ? input->y : -1, .change = &change);
        const int hand = (dialog->pointed < DIALOG_BUTTONS_MAX) || dialog->close_pointed;
        (void)EMBED_CALL(pointer_place_table.place, PointerPlaceCfg, .pointer = &s_unsaved.pointer, .x = input->x,
                         .y = input->y, .shape = hand ? POINTER_HAND : POINTER_ARROW, .shown = inside);
        EMBED_CALL(reddo_pointer_sent, ReddoCfg, .reddo = reddo);
    }
    else if (input->type == INPUT_KEY)
    {
        EMBED_CALL(dialog_keys.key, DialogKeyCfg, .dialog = dialog, .name = input->name, .change = &change);
    }
    else if ((input->type == INPUT_FOCUS) || (input->type == INPUT_BLUR))
    {
        dialog->focused = input->type == INPUT_FOCUS;
        s_unsaved.owed = 1;
    }
    unsaved_changed(&change);
    unsaved_told(reddo);
}

static void unsaved_closing(void *context)
{
    s_unsaved.dialog.displayed = 0;
    // Explicit cast reads the context as the state that the open gave
    unsaved_told((Reddo *)context);
}

static void unsaved_displayed(const CallbackCfgEachDisplayedCfg *args)
{
    s_unsaved.owed = 1;
    // Explicit cast reads the context as the state that the open gave
    unsaved_told((Reddo *)args->context);
}

static void unsaved_nothing(void *context)
{
    (void)context;
}

// The window of the question opened in the middle of the main window, at the size that the dialog wants. Where the
// system refuses it, reddo says the reason, the question ends, and the main window stays open
static void unsaved_opened(Reddo *reddo)
{
    static const SystemEvents s_events = {.sized = unsaved_sized,
                                          .input = unsaved_input,
                                          .woken = unsaved_nothing,
                                          .closing = unsaved_closing,
                                          .hit = unsaved_hit,
                                          .displayed = unsaved_displayed,
                                          .motion = unsaved_nothing};
    WindowPosition over;
    EMBED_CALL(window_system_position.place, SystemPositionCfg, .system_read = reddo->system, .position_out = &over);
    unsigned int width = 0u;
    unsigned int height = 0u;
    EMBED_CALL(dialog_wanting.want, DialogWantCfg, .dialog_read = &s_unsaved.dialog, .scale = reddo->system_scale,
               .width_pointer = &width, .height_pointer = &height);
    const WindowPosition place = {reddo_middle_of(over.x, over.width, width),
                                  reddo_middle_of(over.y, over.height, height), width, height, 0};
    char reason[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    s_unsaved.turning = 1;
    s_unsaved.system =
        EMBED_CALL(system_position_title.owner_open, SystemPositionTitleCfg, .owner = reddo->system, .place = &place,
                   .title = reddo->title, .events = &s_events, .context = reddo, .err_msg = &why);
    s_unsaved.turning = 0;
    if (s_unsaved.system == EMBED_NULL)
    {
        (void)mmgr_line_finish(&why);
        (void)EMBED_CALL(reddo_refused, ReddoCfg, .reddo = reddo, .text = reason);
        s_unsaved.dialog.displayed = 0;
        return;
    }
    unsaved_sized(&(EachWidthHeightScaleCfg){
        .context = reddo,
        .width = width,
        .height = height,
        .scale = EMBED_CALL(window_system_position.scale, SystemPositionCfg, .system_read = s_unsaved.system)});
}

void reddo_unsaved_ended(const ReddoCfg *args)
{
    if (s_unsaved.system == EMBED_NULL)
    {
        return;
    }
    s_unsaved.turning = 1;
    EMBED_CALL(system_table.close, SystemCfg, .system = s_unsaved.system);
    EMBED_CALL(system_table.free, SystemCfg, .system = s_unsaved.system);
    s_unsaved.system = EMBED_NULL;
    s_unsaved.turning = 0;
    s_unsaved.raster = (Raster){0};
    s_unsaved.pointer.shown = 0;
    EMBED_CALL(block_part.given, BlockPartCfg, .part = BLOCK_DIALOG, .segment = 0u);
    // the main window has the focus again, and its outline is lit
    args->reddo->owed = 1;
}

int reddo_unsaved_framed(const ReddoCfg *args)
{
    Reddo *const reddo = args->reddo;
    if (s_unsaved.turning)
    {
        return 0;
    }
    if (!s_unsaved.dialog.displayed)
    {
        const unsigned int answer = s_unsaved.answer;
        s_unsaved.answer = UNSAVED_BUTTONS;
        reddo_unsaved_ended(args);
        // a save that reddo refuses leaves the window open, with the reason said
        return (answer == UNSAVED_CONTINUE) ||
               ((answer == UNSAVED_SAVE) &&
                (EMBED_CALL(reddo_command_run, ReddoCfg, .reddo = reddo, .text = REDDO_COMMAND_SAVE) == 1));
    }
    if ((s_unsaved.system == EMBED_NULL) && (reddo->system != EMBED_NULL))
    {
        unsaved_opened(reddo);
    }
    if (s_unsaved.owed && (s_unsaved.system != EMBED_NULL) && (s_unsaved.raster.pixels != EMBED_NULL))
    {
        s_unsaved.owed = 0;
        EMBED_CALL(dialog_drawing.draw, DialogDrawCfg, .dialog_read = &s_unsaved.dialog, .raster = &s_unsaved.raster,
                   .palette = reddo->palette, .ground = EMBED_NULL);
        EMBED_CALL(system_raster.present, SystemRasterCfg, .system = s_unsaved.system, .raster = &s_unsaved.raster,
                   .border_active = reddo->palette->signal, .border_inactive = reddo->palette->line);
    }
    return 0;
}

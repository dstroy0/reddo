// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// studio_piano.c: the keyboard of the studio (studio.h), in a window of its own that floats in front, as that of
// Preferences does in reddo. It plays the instrument of the channel chosen, by the way of a MIDI keyboard. A press on a
// key plays it, and a drag goes from key to key. The keys of the computer play too, and the layout says which ones.
//
// The head moves the window to any place of the desktop. Its keys of the computer go to the window of the studio.
//
// The system moves the focus while it opens or closes a window, and thus it can call the studio inside that call. An
// event here changes the state alone. The next frame of the studio opens, draws and closes the window
#include "studio.h"

#include "cellularum_laboro/cellularum_laboro.h"
#include "graphics/glass/glass.h"
#include "program/command_line/commands.h"
#include "text/messages/messages.h"
#include "window/block.h"

// the sizes in pixels of the page: the head, a white key, the part of it that a black key covers, and the space around
#define HEAD_TALL 24
#define WHITE_WIDE 22
#define WHITE_TALL 96
#define BLACK_WIDE 14
#define BLACK_TALL 58
#define PAD 6
#define BUTTON_SIDE 18
#define TEXT 12u
#define TEXT_SMALL 10u
// three octaves and the C after them
#define PIANO_KEYS 37u
#define OCTAVE 12u
#define WHITES 22
#define NOTE_ON 0x90u
#define NOTE_OFF 0x80u
#define NAME_WIDE 62
// the pixels between the window and the foot of the studio, where it opens first
#define FOOT 48
// the most ways by which a key is down, as a byte counts them
#define KEY_WAYS 255u

// The window, its raster and the pixels that it shows, and the pointer over it. `place` is where it was last, and
// `placed` is 1 where it was open before. `turning` is 1 inside an event of it, and inside its open and its close
typedef struct
{
    System *system;
    Raster raster;
    ReddoKept kept;
    Pointer pointer;
    WindowPosition place;
    int placed;
    int turning;
    int owed;
} PianoWindow;
static PianoWindow s_float;

// the white key of each key of an octave, and a bit for each black one
static const int s_white[OCTAVE] = {0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6};
#define BLACKS 0x54au

static int key_black(unsigned int key)
{
    return ((BLACKS >> (key % OCTAVE)) & 1u) != 0u;
}

embed_u32 studio_piano_key(const Studio *at, const char *name)
{
    unsigned int key = 0u;
    while ((key < at->layout.play_keys) &&
           !EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = name, .other = at->layout.plays[key], .cap = STUDIO_NAME))
    {
        key += 1u;
    }
    const embed_u32 note = ((embed_u32)at->piano.octave * OCTAVE) + key;
    return ((key < at->layout.play_keys) && (note < STUDIO_KEYS)) ? note : STUDIO_NONE;
}

void studio_struck(Studio *at, embed_u32 key, int down)
{
    embed_u8 *const held = &at->piano.down[key];
    const embed_u32 keyed = at->session.keyed;
    const int plays = keyed != MIX_MASTER;
    // A key goes up with no instrument too, as an output can end under a key that is down
    if (down ? (!plays || (*held == KEY_WAYS)) : (*held == 0u))
    {
        return;
    }
    const embed_u32 own = plays ? at->session.project.track[keyed]->channel : 0u;
    const embed_u32 channel = (own == TRACK_EACH_CHANNEL) ? 0u : own;
    // a key that is down in two ways sounds from the first one to the end of the last one
    if (down && (*held == 0u))
    {
        (void)session_struck(&at->session, NOTE_ON | channel, key, at->piano.velocity);
        at->piano.struck += 1u;
        at->piano.sounding += 1u;
    }
    else if (!down && (*held == 1u))
    {
        (void)(plays && session_struck(&at->session, NOTE_OFF | channel, key, 0u));
        at->piano.sounding -= 1u;
    }
    studio_piano_owed();
    *held = (embed_u8)(down ? (*held + 1u) : (*held - 1u));
}

static void key_drawn(Studio *at, unsigned int each, Rect body)
{
    const Palette *const palette = studio_window()->palette;
    const embed_u32 note = ((embed_u32)at->piano.octave * OCTAVE) + each;
    const int black = key_black(each);
    const int white = studio_paged(WHITE_WIDE);
    const int wide = studio_paged(BLACK_WIDE);
    const int left = body.x + (((int)(each / OCTAVE) * 7) + s_white[each % OCTAVE]) * white;
    const Rect rect = black ? (Rect){(left + white) - (wide / 2), body.y, wide, studio_paged(BLACK_TALL)}
                            : (Rect){left, body.y, white - 1, body.height};
    if (note >= STUDIO_KEYS)
    {
        return;
    }
    // the note is one of the keys here, and the bound changes none of them
    const int down = at->piano.down[note % STUDIO_KEYS] != 0u;
    studio_box(rect, body, down ? palette->signal : (black ? palette->deep : palette->top_menu_bright));
    studio_spot_put(&at->piano.spots, rect, SPOT_KEY, note, EMBED_NULL);
    const char *const name = (each < at->layout.play_keys) ? at->layout.plays[each] : "";
    const int text = studio_text_wide(TEXT_SMALL, name);
    const int line = studio_paged((int)TEXT_SMALL + 4);
    studio_text((Rect){rect.x + ((rect.width - text) / 2), (rect.y + rect.height) - line, text, line}, TEXT_SMALL, name,
                black ? palette->text : palette->deep, body);
}

// a button of the head with its text in the middle
static void head_button(Studio *at, Rect rect, const char *icon, const char *command)
{
    const Palette *const palette = studio_window()->palette;
    studio_round(rect, 3, palette->surface);
    studio_icon(rect, icon, palette->text, rect);
    studio_spot_put(&at->piano.spots, rect, SPOT_COMMAND, 0u, command);
}

static void piano_drawn(Studio *at, Rect whole)
{
    const StudioPiano *const piano = &at->piano;
    const Palette *const palette = studio_window()->palette;
    const int pad = studio_paged(PAD);
    const int head = studio_paged(HEAD_TALL);
    const int side = studio_paged(BUTTON_SIDE);
    const int top = (head - side) / 2;
    at->piano.spots.count = 0u;
    studio_text((Rect){2 * pad, 0, whole.width / 2, head}, TEXT,
                command_line_message((at->session.keyed != MIX_MASTER) ? "music.piano.title" : "music.piano.none"),
                palette->text, whole);
    int button = whole.width - pad - side;
    head_button(at, (Rect){button, top, side, side}, "close", "show-keyboard");
    button -= (2 * side);
    head_button(at, (Rect){button, top, side, side}, "next", "octave-up");
    char text[LABEL_MAX_LEN];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_ch(&line, 'C');
    // the key 60 is C3 in Cubase and C4 in REAPER, and the number of the layout has the place of its octave
    mmgr_line_put(&line, (piano->octave < at->layout.octave) ? "-" : "");
    const int octave = piano->octave - at->layout.octave;
    mmgr_line_decimal(&line, (unsigned int)((octave < 0) ? -octave : octave), 1u);
    (void)mmgr_line_finish(&line);
    const int name = studio_paged(NAME_WIDE) / 2;
    button -= name;
    studio_text((Rect){button + (pad / 2), 0, name, head}, TEXT, text, palette->text, whole);
    button -= side;
    head_button(at, (Rect){button, top, side, side}, "previous", "octave-down");
    const Rect body = {pad, head, whole.width - (2 * pad), studio_paged(WHITE_TALL)};
    for (unsigned int black = 0u; black < 2u; black += 1u)
    {
        for (unsigned int each = 0u; each < PIANO_KEYS; each += 1u)
        {
            if (key_black(each) == (int)black)
            {
                key_drawn(at, each, body);
            }
        }
    }
}

// the head moves the window where it has no button
static int piano_moves(int x, int y)
{
    return (y < studio_paged(HEAD_TALL)) && (studio_spot_at(&studio()->piano.spots, x, y) == EMBED_NULL);
}

// the key under the pointer down in place of the one before, and STUDIO_NONE for no key
static void key_pointed(Studio *at, embed_u32 key)
{
    const embed_u32 before = at->piano.pointed;
    if (key == before)
    {
        return;
    }
    at->piano.pointed = key;
    if (before != STUDIO_NONE)
    {
        studio_struck(at, before, 0);
    }
    if (key != STUDIO_NONE)
    {
        studio_struck(at, key, 1);
    }
}

// a press on a key plays it, and a drag goes from key to key
static void piano_input(const Input *input)
{
    Studio *const at = studio();
    const StudioSpot *const spot = studio_spot_at(&at->piano.spots, input->x, input->y);
    const embed_u32 key = ((spot != EMBED_NULL) && (spot->kind == SPOT_KEY)) ? spot->at : STUDIO_NONE;
    if (input->type == INPUT_BLUR)
    {
        studio_keys_up(at, 1);
    }
    else if (input->type == INPUT_UP)
    {
        at->piano.holds = 0;
        key_pointed(at, STUDIO_NONE);
    }
    else if ((input->type == INPUT_DOWN) && (input->button == BUTTON_LEFT))
    {
        at->piano.holds = 1;
        key_pointed(at, key);
        if ((spot != EMBED_NULL) && (spot->kind == SPOT_COMMAND))
        {
            (void)studio_command_ran(spot->command, EMBED_NULL, 0u, 1);
            studio_window()->owed = 1;
        }
    }
    else if ((input->type == INPUT_MOVED) && at->piano.holds)
    {
        key_pointed(at, key);
    }
}

void studio_keys_up(Studio *at, int pointed)
{
    if (pointed)
    {
        key_pointed(at, STUDIO_NONE);
    }
    for (embed_u32 key = 0u; (key < STUDIO_KEYS) && (at->piano.sounding != 0u); key += 1u)
    {
        const embed_u8 stays = (key == at->piano.pointed) ? 1u : 0u;
        while (at->piano.down[key] > stays)
        {
            studio_struck(at, key, 0);
        }
    }
}

// ---- its window ----

static void window_owed(void)
{
    s_float.owed = 1;
    studio_woken();
}

static void piano_sized(const EachWidthHeightScaleCfg *args)
{
    Raster drawn = s_float.raster;
    if (EMBED_CALL(block_raster.init, BlockRasterCfg, .raster = &drawn, .width = args->width, .height = args->height,
                   .part = BLOCK_DIALOG))
    {
        s_float.raster = drawn;
    }
    reddo_kept_lost(&s_float.kept);
    window_owed();
}

static int input_points(const Input *input)
{
    return (input->type == INPUT_MOVED) || (input->type == INPUT_DOWN) || (input->type == INPUT_UP);
}

static void piano_event(const EachInputCfg *args)
{
    const Input *const input = args->input;
    const int points = input_points(input);
    if (points || (input->type == INPUT_LEFT))
    {
        const int moves = points && piano_moves(input->x, input->y);
        (void)EMBED_CALL(pointer_place_table.place, PointerPlaceCfg, .pointer = &s_float.pointer, .x = input->x,
                         .y = input->y, .shape = moves ? POINTER_ARROW : POINTER_HAND, .shown = points);
        studio_pointer_sent();
    }
    if (points || (input->type == INPUT_BLUR))
    {
        piano_input(input);
    }
    else if ((input->type == INPUT_KEY) || (input->type == INPUT_TEXT) || (input->type == INPUT_KEY_PRESSED) ||
             (input->type == INPUT_KEY_RELEASED))
    {
        // a command of the key can close this window, and the window stays up to the end of its event
        s_float.turning = 1;
        studio_input(input);
        s_float.turning = 0;
    }
    studio_woken();
}

static void piano_closing(void *context)
{
    (void)context;
    Studio *const at = studio();
    at->piano.shown = 0;
    studio_piano_shown(at);
    studio_window()->owed = 1;
    studio_woken();
}

static unsigned int piano_hit(const EachInputCfg *args)
{
    return piano_moves(args->input->x, args->input->y) ? HIT_CAPTION : HIT_CLIENT;
}

static void piano_displayed(const CallbackCfgEachDisplayedCfg *args)
{
    (void)args;
    window_owed();
}

// a wake and a change of the wish for less motion go to the window of the studio
static void piano_nothing(void *context)
{
    (void)context;
}

// the window opened at its last place, or the first time at the middle of the foot of the studio
static void piano_opened(void)
{
    static const SystemEvents s_events = {.sized = piano_sized,
                                          .input = piano_event,
                                          .woken = piano_nothing,
                                          .closing = piano_closing,
                                          .hit = piano_hit,
                                          .displayed = piano_displayed,
                                          .motion = piano_nothing};
    const System *const under = studio_window()->system;
    WindowPosition *const place = &s_float.place;
    // the sides are some hundred pixels
    place->width = (unsigned int)((WHITES * studio_paged(WHITE_WIDE)) + (2 * studio_paged(PAD)));
    place->height = (unsigned int)studio_paged(HEAD_TALL + WHITE_TALL + PAD);
    if (!s_float.placed)
    {
        WindowPosition over;
        EMBED_CALL(window_system_position.place, SystemPositionCfg, .system_read = under, .position_out = &over);
        place->x = over.x + (((int)over.width - (int)place->width) / 2);
        place->y = (over.y + (int)over.height) - (int)place->height - studio_paged(FOOT);
    }
    EMBED_CALL(window_pointer.init, PointerCfg, .pointer = &s_float.pointer);
    char reason[ERR_MSG_MAX_LEN];
    VerbaLinea why = mmgr_line_over(reason, EMBED_SIZEOF(reason));
    s_float.turning = 1;
    s_float.system = EMBED_CALL(
        system_position_title.owner_open, SystemPositionTitleCfg, .owner = studio_window()->system, .place = place,
        .title = command_line_message("music.piano.title"), .events = &s_events, .context = &s_float, .err_msg = &why);
    s_float.turning = 0;
    (void)mmgr_line_finish(&why);
    if (s_float.system == EMBED_NULL)
    {
        piano_closing(EMBED_NULL);
        studio_said("music.piano.title", reason, 1);
        return;
    }
    s_float.placed = 1;
    piano_sized(&(EachWidthHeightScaleCfg){.width = place->width, .height = place->height});
}

// the draws of the studio go into the raster of its window, which is that of the keyboard for this draw
static void window_drawn(void)
{
    StudioWindow *const window = studio_window();
    const Palette *const palette = window->palette;
    Raster *const under = window->raster;
    // the sides of a raster are far inside an int
    const Rect whole = {0, 0, (int)s_float.raster.width, (int)s_float.raster.height};
    const Under table = EMBED_CALL(glass_glass.table, GlassCfg, .background_fill = EMBED_NULL, .color = palette->deep,
                                   .glass = palette->glass, .grain = palette->grain);
    s_float.owed = 0;
    EMBED_CALL(raster_rect_radius_background.pane, RasterRectRadiusBackgroundCfg, .raster = &s_float.raster,
               .background_fill = table, .rect = whole, .radius = 0u, .inner = palette->glass);
    window->raster = &s_float.raster;
    piano_drawn(studio(), whole);
    window->raster = under;
    reddo_raster_sent(&(ReddoSentCfg){.system = s_float.system,
                                      .raster = &s_float.raster,
                                      .kept = &s_float.kept,
                                      .part = whole,
                                      .border_active = STUDIO_BORDER_ACTIVE,
                                      .border_inactive = palette->line});
}

void studio_piano_owed(void)
{
    s_float.owed = 1;
}

void studio_piano_framed(void)
{
    if (s_float.turning || (studio_window()->system == EMBED_NULL))
    {
        return;
    }
    if (!studio()->piano.shown)
    {
        (void)studio_piano_ended();
        return;
    }
    if (s_float.system == EMBED_NULL)
    {
        piano_opened();
    }
    if (s_float.owed && (s_float.system != EMBED_NULL) && (s_float.raster.pixels != EMBED_NULL))
    {
        window_drawn();
    }
}

int studio_piano_ended(void)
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
    reddo_kept_released(&s_float.kept);
    EMBED_CALL(block_part.given, BlockPartCfg, .part = BLOCK_DIALOG, .segment = 0u);
    return 1;
}

Pointer *studio_piano_pointed(const System **system_out)
{
    *system_out = s_float.system;
    return ((s_float.system != EMBED_NULL) && s_float.pointer.shown) ? &s_float.pointer : EMBED_NULL;
}

int studio_piano_place(int *x_out, int *y_out)
{
    WindowPosition own;
    WindowPosition over;
    if (s_float.system == EMBED_NULL)
    {
        return 0;
    }
    EMBED_CALL(window_system_position.place, SystemPositionCfg, .system_read = s_float.system, .position_out = &own);
    EMBED_CALL(window_system_position.place, SystemPositionCfg, .system_read = studio_window()->system,
               .position_out = &over);
    *x_out = own.x - over.x;
    *y_out = own.y - over.y;
    return 1;
}

int studio_piano_driven(const Input *input)
{
    int x = 0;
    int y = 0;
    if (!input_points(input) || !studio_piano_place(&x, &y))
    {
        return 0;
    }
    Input own = *input;
    own.x -= x;
    own.y -= y;
    // the sides of a raster are far inside an int
    const Rect whole = {0, 0, (int)s_float.raster.width, (int)s_float.raster.height};
    if (!studio_holds(whole, own.x, own.y) && !studio()->piano.holds)
    {
        return 0;
    }
    piano_input(&own);
    return 1;
}

void studio_piano_shown(Studio *at)
{
    studio_keys_up(at, 1);
    at->piano.holds = 0;
    studio_keys_given(at);
    s_float.owed = 1;
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// studio_piano.c: the keyboard of the studio (studio.h), in a window that floats (shell_float.h). It plays the
// instrument of the channel chosen, by the way of a MIDI keyboard. A press on a key plays it, and a drag goes from key
// to key. The keys of the computer play too, and the layout says which ones
#include "studio.h"

#include "../../includes/reddo/window/shell_float.h"

#include "program/command_line/commands.h"
#include "text/messages/messages.h"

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
// the most ways by which a key is down, as a byte counts them
#define KEY_WAYS 255u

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
    reddo_float_owed();
    *held = (embed_u8)(down ? (*held + 1u) : (*held - 1u));
}

static void key_drawn(Studio *at, unsigned int each, Rect body)
{
    const Palette *const palette = reddo_shell()->palette;
    const embed_u32 note = ((embed_u32)at->piano.octave * OCTAVE) + each;
    const int black = key_black(each);
    const int white = reddo_shell_paged(WHITE_WIDE);
    const int wide = reddo_shell_paged(BLACK_WIDE);
    const int left = body.x + (((int)(each / OCTAVE) * 7) + s_white[each % OCTAVE]) * white;
    const Rect rect = black ? (Rect){(left + white) - (wide / 2), body.y, wide, reddo_shell_paged(BLACK_TALL)}
                            : (Rect){left, body.y, white - 1, body.height};
    if (note >= STUDIO_KEYS)
    {
        return;
    }
    // the note is one of the keys here, and the bound changes none of them
    const int down = at->piano.down[note % STUDIO_KEYS] != 0u;
    reddo_shell_box(rect, body, down ? palette->signal : (black ? palette->deep : palette->top_menu_bright));
    studio_spot_put(&at->piano.spots, rect, SPOT_KEY, note, EMBED_NULL);
    const char *const name = (each < at->layout.play_keys) ? at->layout.plays[each] : "";
    const int text = reddo_shell_text_wide(TEXT_SMALL, name);
    const int line = reddo_shell_paged((int)TEXT_SMALL + 4);
    reddo_shell_text((Rect){rect.x + ((rect.width - text) / 2), (rect.y + rect.height) - line, text, line}, TEXT_SMALL,
                     name, black ? palette->text : palette->deep, body);
}

// a button of the head with its text in the middle
static void head_button(Studio *at, Rect rect, const char *icon, const char *command)
{
    const Palette *const palette = reddo_shell()->palette;
    reddo_shell_round(rect, 3, palette->surface);
    reddo_shell_icon(rect, icon, palette->text, rect);
    studio_spot_put(&at->piano.spots, rect, SPOT_COMMAND, 0u, command);
}

// ---- the floating window ----

static void piano_wanted(unsigned int *width_out, unsigned int *height_out)
{
    // the sides are some hundred pixels
    *width_out = (unsigned int)((WHITES * reddo_shell_paged(WHITE_WIDE)) + (2 * reddo_shell_paged(PAD)));
    *height_out = (unsigned int)reddo_shell_paged(HEAD_TALL + WHITE_TALL + PAD);
}

static void piano_drawn(ReddoShell *shell)
{
    Studio *const at = studio();
    const StudioPiano *const piano = &at->piano;
    const Palette *const palette = shell->palette;
    const int pad = reddo_shell_paged(PAD);
    const int head = reddo_shell_paged(HEAD_TALL);
    const int side = reddo_shell_paged(BUTTON_SIDE);
    const int top = (head - side) / 2;
    const Rect whole = {0, 0, (int)shell->raster->width, (int)shell->raster->height};
    at->piano.spots.count = 0u;
    reddo_shell_text((Rect){2 * pad, 0, whole.width / 2, head}, TEXT,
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
    const int name = reddo_shell_paged(NAME_WIDE) / 2;
    button -= name;
    reddo_shell_text((Rect){button + (pad / 2), 0, name, head}, TEXT, text, palette->text, whole);
    button -= side;
    head_button(at, (Rect){button, top, side, side}, "previous", "octave-down");
    const Rect body = {pad, head, whole.width - (2 * pad), reddo_shell_paged(WHITE_TALL)};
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
    return (y < reddo_shell_paged(HEAD_TALL)) && (studio_spot_at(&studio()->piano.spots, x, y) == EMBED_NULL);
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
            reddo_shell()->owed = 1;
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

static void piano_closing(void)
{
    Studio *const at = studio();
    at->piano.shown = 0;
    studio_piano_shown(at);
    reddo_shell()->owed = 1;
}

void studio_piano_shown(Studio *at)
{
    static const ReddoFloatHooks s_hooks = {.title = "music.piano.title",
                                            .wanted = piano_wanted,
                                            .drawn = piano_drawn,
                                            .input = piano_input,
                                            .moves = piano_moves,
                                            .closing = piano_closing};
    studio_keys_up(at, 1);
    at->piano.holds = 0;
    studio_keys_given(at);
    reddo_float_shown(&s_hooks, at->piano.shown);
}

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// canvas.c: the messages of a channel that the module takes (canvas.h). A part takes a message where its channel is
// that of the message and its switch for the type of the message is on
#include "canvas.h"

#include "memoria_operor/memoria_operor.h"

// the types of the messages of a channel, the high 4 bits of the status
#define MESSAGE_NOTE_OFF 0x8u
#define MESSAGE_NOTE_ON 0x9u
#define MESSAGE_KEY_PRESSURE 0xau
#define MESSAGE_CONTROL 0xbu
#define MESSAGE_PROGRAM 0xcu
#define MESSAGE_PRESSURE 0xdu
#define MESSAGE_BEND 0xeu

// the numbers of the controllers
#define CONTROL_BANK 0u
#define CONTROL_MODULATION 1u
#define CONTROL_PORTAMENTO_TIME 5u
#define CONTROL_DATA_HIGH 6u
#define CONTROL_VOLUME 7u
#define CONTROL_PAN 10u
#define CONTROL_EXPRESSION 11u
#define CONTROL_DATA_LOW 38u
#define CONTROL_HOLD 64u
#define CONTROL_PORTAMENTO 65u
#define CONTROL_SOSTENUTO 66u
#define CONTROL_SOFT 67u
#define CONTROL_SOURCE 84u
#define CONTROL_REVERB 91u
#define CONTROL_CHORUS 93u
#define CONTROL_NRPN_LOW 98u
#define CONTROL_NRPN_HIGH 99u
#define CONTROL_RPN_LOW 100u
#define CONTROL_RPN_HIGH 101u
#define CONTROL_SOUNDS_OFF 120u
#define CONTROL_RESET 121u
#define CONTROL_NOTES_OFF 123u
#define CONTROL_OMNI_OFF 124u
#define CONTROL_OMNI_ON 125u
#define CONTROL_MONO 126u
#define CONTROL_POLY 127u

// The number of a parameter has 14 bits, and this bit is 1 for an NRPN. Then come the numbers of the RPN, and the
// number for none
#define PARAMETER_NRPN 0x4000u
#define RPN_BEND_RANGE 0u
#define RPN_FINE 1u
#define RPN_COARSE 2u
#define PARAMETER_RESET 0x3fffu
// the high bytes of the numbers of the NRPN: the changes of a tone, and those of a key of a drum map
#define NRPN_TONE 0x01u
#define NRPN_DRUM_PITCH 0x18u
#define NRPN_DRUM_LEVEL 0x1au
#define NRPN_DRUM_PAN 0x1cu
#define NRPN_DRUM_REVERB 0x1du

// the most semitones of the range of the bend
#define BEND_RANGE_MOST 24u

static embed_u8 *page_of_part(Canvas *canvas, embed_u32 part)
{
    return canvas->map[CANVAS_PAGE_PART + part];
}

static int takes(Canvas *canvas, embed_u32 part, embed_u32 place)
{
    return page_of_part(canvas, part)[place] != 0u;
}

// the place in the page of a part of the change of a tone with the low byte `low`, or CANVAS_NONE
static embed_u32 tone_place(embed_u32 low)
{
    static const embed_u8 s_places[8][2] = {{0x08u, CANVAS_VIBRATO_RATE},  {0x09u, CANVAS_VIBRATO_DEPTH},
                                            {0x0au, CANVAS_VIBRATO_DELAY}, {0x20u, CANVAS_CUTOFF},
                                            {0x21u, CANVAS_RESONANCE},     {0x63u, CANVAS_ATTACK},
                                            {0x64u, CANVAS_DECAY},         {0x66u, CANVAS_RELEASE}};
    for (embed_u32 at = 0u; at < 8u; at += 1u)
    {
        if (s_places[at][0] == low)
        {
            return s_places[at][1];
        }
    }
    return CANVAS_NONE;
}

// the page of a drum map that the number with the high byte `high` sets, or CANVAS_NONE
static embed_u32 drum_page(embed_u32 high)
{
    switch (high)
    {
    case NRPN_DRUM_PITCH:
        return CANVAS_DRUM_PITCH;
    case NRPN_DRUM_LEVEL:
        return CANVAS_DRUM_LEVEL;
    case NRPN_DRUM_PAN:
        return CANVAS_DRUM_PAN;
    case NRPN_DRUM_REVERB:
        return CANVAS_DRUM_REVERB;
    default:
        return CANVAS_NONE;
    }
}

// the high byte `value` of a data entry into the NRPN of `part`
static void nrpn_entered(Canvas *canvas, embed_u32 part, embed_u32 value)
{
    const embed_u32 high = (canvas->part[part].parameter >> 7u) & 0x7fu;
    const embed_u32 low = canvas->part[part].parameter & 0x7fu;
    const embed_u32 map = page_of_part(canvas, part)[CANVAS_RHYTHM];
    const embed_u32 place = (high == NRPN_TONE) ? tone_place(low) : CANVAS_NONE;
    const embed_u32 drum = (map != 0u) ? drum_page(high) : CANVAS_NONE;
    if (place != CANVAS_NONE)
    {
        (void)canvas_put(canvas, CANVAS_PAGE_PART + part, place, value);
    }
    if (drum != CANVAS_NONE)
    {
        (void)canvas_put(canvas, CANVAS_PAGE_DRUM + ((map - 1u) * CANVAS_DRUM_PAGES) + drum, low, value);
    }
}

// a data entry of `part`: its high byte, or its low byte where `lower` is 1
static void data_entered(Canvas *canvas, embed_u32 part, embed_u32 value, int lower)
{
    CanvasPart *const at = &canvas->part[part];
    if (at->parameter == CANVAS_NONE)
    {
        return;
    }
    if ((at->parameter & PARAMETER_NRPN) != 0u)
    {
        if (!lower)
        {
            nrpn_entered(canvas, part, value);
        }
        return;
    }
    if (at->parameter == RPN_FINE)
    {
        at->fine = lower ? ((at->fine & 0x3f80u) | value) : ((value << 7u) | (at->fine & 0x7fu));
    }
    else if ((at->parameter == RPN_BEND_RANGE) && !lower && (value <= BEND_RANGE_MOST))
    {
        (void)canvas_put(canvas, CANVAS_PAGE_ROUTE + part, CANVAS_ROUTE_BEND + CANVAS_ROUTE_PITCH, 0x40u + value);
    }
    else if ((at->parameter == RPN_COARSE) && !lower && (value >= 0x28u) && (value <= 0x58u))
    {
        // the range keeps the value below 128
        at->coarse = (embed_u8)value;
    }
}

// One byte of the number of a parameter of `part`. The two bytes come in either order, and the number for none ends the
// data entries
static void parameter_chosen(Canvas *canvas, embed_u32 part, embed_u32 control, embed_u32 value)
{
    CanvasPart *const at = &canvas->part[part];
    const int registered = control >= CONTROL_RPN_LOW;
    if (!takes(canvas, part, registered ? CANVAS_TAKES_RPN : CANVAS_TAKES_NRPN))
    {
        return;
    }
    if ((control == CONTROL_RPN_HIGH) || (control == CONTROL_NRPN_HIGH))
    {
        at->parameter_high = value;
    }
    else
    {
        at->parameter_low = value;
    }
    const embed_u32 number = (at->parameter_high << 7u) | at->parameter_low;
    at->parameter = (number == PARAMETER_RESET) ? CANVAS_NONE : (number | (registered ? 0u : PARAMETER_NRPN));
}

// the controllers of `part` as they are after its power goes on. The volume, the pan and the sends stay
static void controllers_reset(Canvas *canvas, embed_u32 part)
{
    CanvasPart *const at = &canvas->part[part];
    at->bend = 0x2000u;
    at->pressure = 0u;
    at->modulation = 0u;
    at->expression = 0x7fu;
    at->hold = 0u;
    at->portamento = 0u;
    at->sostenuto = 0u;
    at->soft = 0u;
    at->parameter = CANVAS_NONE;
    at->parameter_high = 0x7fu;
    at->parameter_low = 0x7fu;
    at->source = CANVAS_NONE;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = at->key_pressure, .val = 0, .bytes = CANVAS_KEYS);
    canvas_pedals_changed(canvas, part);
}

// the messages of the mode of a channel, which are the controllers from 120 on
static void mode_changed(Canvas *canvas, embed_u32 part, embed_u32 control)
{
    switch (control)
    {
    case CONTROL_SOUNDS_OFF:
        canvas_sounds_off(canvas, part);
        return;
    case CONTROL_RESET:
        controllers_reset(canvas, part);
        return;
    case CONTROL_MONO:
    case CONTROL_POLY:
        (void)canvas_put(canvas, CANVAS_PAGE_PART + part, CANVAS_POLY, (control == CONTROL_POLY) ? 1u : 0u);
        return;
    case CONTROL_NOTES_OFF:
    case CONTROL_OMNI_OFF:
    case CONTROL_OMNI_ON:
        canvas_notes_off(canvas, part);
        return;
    default:
        return;
    }
}

// one of the four pedals of `part` moved
static void pedal_moved(Canvas *canvas, embed_u32 part, embed_u32 control, embed_u8 value)
{
    CanvasPart *const at = &canvas->part[part];
    const int down = value >= 0x40u;
    if ((control == CONTROL_HOLD) && takes(canvas, part, CANVAS_TAKES_HOLD))
    {
        at->hold = value;
        canvas_pedals_changed(canvas, part);
    }
    else if ((control == CONTROL_SOSTENUTO) && takes(canvas, part, CANVAS_TAKES_SOSTENUTO))
    {
        // the pedal takes the keys as it goes down, and a second value above the middle takes no more of them
        const int was = at->sostenuto >= 0x40u;
        at->sostenuto = value;
        if (down && !was)
        {
            canvas_sostenuto_down(canvas, part);
        }
        canvas_pedals_changed(canvas, part);
    }
    else if ((control == CONTROL_PORTAMENTO) && takes(canvas, part, CANVAS_TAKES_PORTAMENTO))
    {
        at->portamento = value;
    }
    else if ((control == CONTROL_SOFT) && takes(canvas, part, CANVAS_TAKES_SOFT))
    {
        at->soft = value;
    }
}

// a controller that is a setting of the map, with the place of the setting and that of its switch
static void setting_moved(Canvas *canvas, embed_u32 part, embed_u32 place, embed_u32 place_switch, embed_u32 value)
{
    if (takes(canvas, part, place_switch))
    {
        (void)canvas_put(canvas, CANVAS_PAGE_PART + part, place, value);
    }
}

static void control_changed(Canvas *canvas, embed_u32 part, embed_u32 control, embed_u32 value)
{
    CanvasPart *const at = &canvas->part[part];
    // a data byte is below 128
    const embed_u8 level = (embed_u8)value;
    at->free_one = (page_of_part(canvas, part)[CANVAS_FREE_ONE] == control) ? level : at->free_one;
    at->free_two = (page_of_part(canvas, part)[CANVAS_FREE_TWO] == control) ? level : at->free_two;
    switch (control)
    {
    case CONTROL_BANK:
        at->bank = level;
        return;
    case CONTROL_MODULATION:
        at->modulation = takes(canvas, part, CANVAS_TAKES_MODULATION) ? level : at->modulation;
        return;
    case CONTROL_PORTAMENTO_TIME:
        at->portamento_time = level;
        return;
    case CONTROL_DATA_HIGH:
    case CONTROL_DATA_LOW:
        data_entered(canvas, part, value, control == CONTROL_DATA_LOW);
        return;
    case CONTROL_VOLUME:
        setting_moved(canvas, part, CANVAS_VOLUME, CANVAS_TAKES_VOLUME, value);
        return;
    case CONTROL_PAN:
        // the 0 of the map is a random place, and the 0 of the controller is the left one
        setting_moved(canvas, part, CANVAS_PAN, CANVAS_TAKES_PAN, (value != 0u) ? value : 1u);
        return;
    case CONTROL_EXPRESSION:
        at->expression = takes(canvas, part, CANVAS_TAKES_EXPRESSION) ? level : at->expression;
        return;
    case CONTROL_HOLD:
    case CONTROL_PORTAMENTO:
    case CONTROL_SOSTENUTO:
    case CONTROL_SOFT:
        pedal_moved(canvas, part, control, level);
        return;
    case CONTROL_SOURCE:
        at->source = value;
        return;
    case CONTROL_REVERB:
        setting_moved(canvas, part, CANVAS_REVERB_SEND, CANVAS_TAKES_CONTROL, value);
        return;
    case CONTROL_CHORUS:
        setting_moved(canvas, part, CANVAS_CHORUS_SEND, CANVAS_TAKES_CONTROL, value);
        return;
    case CONTROL_NRPN_LOW:
    case CONTROL_NRPN_HIGH:
    case CONTROL_RPN_LOW:
    case CONTROL_RPN_HIGH:
        parameter_chosen(canvas, part, control, value);
        return;
    default:
        return;
    }
}

// a note of `part` on. A key outside of the range of the part plays nothing
static void note_begun(Canvas *canvas, embed_u32 part, embed_u32 key, embed_u32 velocity)
{
    const embed_u8 *const page = page_of_part(canvas, part);
    if ((key >= page[CANVAS_KEY_LOW]) && (key <= page[CANVAS_KEY_HIGH]))
    {
        canvas_note_on(canvas, part, key, velocity, (canvas->part[part].partials == 2u) ? 2u : 1u);
    }
}

// the message of the type `type` for `part`, whose channel is that of the message
static void part_message(Canvas *canvas, embed_u32 part, embed_u32 type, embed_u32 first, embed_u32 second)
{
    CanvasPart *const at = &canvas->part[part];
    switch (type)
    {
    case MESSAGE_NOTE_OFF:
    case MESSAGE_NOTE_ON:
        if (!takes(canvas, part, CANVAS_TAKES_NOTE))
        {
            return;
        }
        if ((type == MESSAGE_NOTE_ON) && (second != 0u))
        {
            note_begun(canvas, part, first, second);
            return;
        }
        canvas_note_off(canvas, part, first);
        return;
    case MESSAGE_KEY_PRESSURE:
        // a data byte is below 128
        at->key_pressure[first] =
            takes(canvas, part, CANVAS_TAKES_KEY_PRESSURE) ? (embed_u8)second : at->key_pressure[first];
        return;
    case MESSAGE_CONTROL:
        // the messages of the mode are no controllers, and the switch of the controllers does not stop them
        if (first >= CONTROL_SOUNDS_OFF)
        {
            mode_changed(canvas, part, first);
        }
        else if (takes(canvas, part, CANVAS_TAKES_CONTROL))
        {
            control_changed(canvas, part, first, second);
        }
        return;
    case MESSAGE_PROGRAM:
        if (takes(canvas, part, CANVAS_TAKES_PROGRAM))
        {
            (void)canvas_put(canvas, CANVAS_PAGE_PART + part, CANVAS_BANK, at->bank);
            (void)canvas_put(canvas, CANVAS_PAGE_PART + part, CANVAS_PROGRAM, first);
        }
        return;
    case MESSAGE_PRESSURE:
        at->pressure = takes(canvas, part, CANVAS_TAKES_PRESSURE) ? (embed_u8)first : at->pressure;
        return;
    case MESSAGE_BEND:
        at->bend = takes(canvas, part, CANVAS_TAKES_BEND) ? (first | (second << 7u)) : at->bend;
        return;
    default:
        return;
    }
}

void canvas_message(Canvas *canvas, embed_u32 status, embed_u32 first, embed_u32 second)
{
    const embed_u32 channel = status & 0x0fu;
    for (embed_u32 part = 0u; part < CANVAS_PARTS; part += 1u)
    {
        if (page_of_part(canvas, part)[CANVAS_CHANNEL] == channel)
        {
            part_message(canvas, part, status >> 4u, first & 0x7fu, second & 0x7fu);
        }
    }
}

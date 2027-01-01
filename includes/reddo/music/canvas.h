// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// canvas.h: the sound module of the music studio. It takes the messages of MIDI that a Roland SC-55 takes, by
// version 1.00 of the MIDI implementation in its manual. Its sounds are its own.
//
// Each setting that an exclusive message can reach has a byte in the map of the module, at the address of the manual. A
// controller that the manual names as the same setting writes the same byte. Thus the volume of a part has one place,
// for the controller 7 and for the address 40 1n 19 (canvas_map.c).
//
// The module has 24 partials, and a tone takes one or two of them. This part has the notes: which partial plays which
// key of which part, and which note stops where no partial is free (canvas_note.c). The sound of a partial is a part of
// its own
#ifndef REDDO_CANVAS_H
#define REDDO_CANVAS_H
#include "embed_types.h"

#define CANVAS_PARTS 16u
#define CANVAS_KEYS 128u
#define CANVAS_PARTIALS 24u
#define CANVAS_DRUM_MAPS 2u
#define CANVAS_NONE 0xffffffffu

// The pages of the map. The first two have the settings of the whole module, at 40 00 and 40 01. Then each part has a
// page at 40 1n and a page at 40 2n. Then each drum map has nine pages at 41 m0 to 41 m8
#define CANVAS_PAGE_SYSTEM 0u
#define CANVAS_PAGE_PATCH 1u
#define CANVAS_PAGE_PART 2u
#define CANVAS_PAGE_ROUTE (CANVAS_PAGE_PART + CANVAS_PARTS)
#define CANVAS_PAGE_DRUM (CANVAS_PAGE_ROUTE + CANVAS_PARTS)
#define CANVAS_DRUM_PAGES 9u
#define CANVAS_PAGES (CANVAS_PAGE_DRUM + (CANVAS_DRUM_MAPS * CANVAS_DRUM_PAGES))

// the places in the page of the system
#define CANVAS_MASTER_TUNE 0x00u
#define CANVAS_MASTER_VOLUME 0x04u
#define CANVAS_MASTER_KEY 0x05u
#define CANVAS_MASTER_PAN 0x06u
#define CANVAS_RESET 0x7fu

// the places in the page of the patch
#define CANVAS_RESERVE 0x10u
#define CANVAS_REVERB_MACRO 0x30u
#define CANVAS_REVERB_CHARACTER 0x31u
#define CANVAS_REVERB_FILTER 0x32u
#define CANVAS_REVERB_LEVEL 0x33u
#define CANVAS_REVERB_TIME 0x34u
#define CANVAS_REVERB_FEEDBACK 0x35u
#define CANVAS_REVERB_TO_CHORUS 0x36u
#define CANVAS_CHORUS_MACRO 0x38u
#define CANVAS_CHORUS_FILTER 0x39u
#define CANVAS_CHORUS_LEVEL 0x3au
#define CANVAS_CHORUS_FEEDBACK 0x3bu
#define CANVAS_CHORUS_DELAY 0x3cu
#define CANVAS_CHORUS_RATE 0x3du
#define CANVAS_CHORUS_DEPTH 0x3eu
#define CANVAS_CHORUS_TO_REVERB 0x3fu

// The places in the page of a part. The switches have one place for each type of message that the part takes, in the
// order of the manual
#define CANVAS_BANK 0x00u
#define CANVAS_PROGRAM 0x01u
#define CANVAS_CHANNEL 0x02u
#define CANVAS_TAKES_BEND 0x03u
#define CANVAS_TAKES_PRESSURE 0x04u
#define CANVAS_TAKES_PROGRAM 0x05u
#define CANVAS_TAKES_CONTROL 0x06u
#define CANVAS_TAKES_KEY_PRESSURE 0x07u
#define CANVAS_TAKES_NOTE 0x08u
#define CANVAS_TAKES_RPN 0x09u
#define CANVAS_TAKES_NRPN 0x0au
#define CANVAS_TAKES_MODULATION 0x0bu
#define CANVAS_TAKES_VOLUME 0x0cu
#define CANVAS_TAKES_PAN 0x0du
#define CANVAS_TAKES_EXPRESSION 0x0eu
#define CANVAS_TAKES_HOLD 0x0fu
#define CANVAS_TAKES_PORTAMENTO 0x10u
#define CANVAS_TAKES_SOSTENUTO 0x11u
#define CANVAS_TAKES_SOFT 0x12u
#define CANVAS_POLY 0x13u
#define CANVAS_ASSIGN 0x14u
#define CANVAS_RHYTHM 0x15u
#define CANVAS_KEY_SHIFT 0x16u
#define CANVAS_PITCH_OFFSET 0x17u
#define CANVAS_PITCH_OFFSET_LOW 0x18u
#define CANVAS_VOLUME 0x19u
#define CANVAS_VELOCITY_DEPTH 0x1au
#define CANVAS_VELOCITY_OFFSET 0x1bu
#define CANVAS_PAN 0x1cu
#define CANVAS_KEY_LOW 0x1du
#define CANVAS_KEY_HIGH 0x1eu
#define CANVAS_FREE_ONE 0x1fu
#define CANVAS_FREE_TWO 0x20u
#define CANVAS_CHORUS_SEND 0x21u
#define CANVAS_REVERB_SEND 0x22u
#define CANVAS_VIBRATO_RATE 0x30u
#define CANVAS_VIBRATO_DEPTH 0x31u
#define CANVAS_CUTOFF 0x32u
#define CANVAS_RESONANCE 0x33u
#define CANVAS_ATTACK 0x34u
#define CANVAS_DECAY 0x35u
#define CANVAS_RELEASE 0x36u
#define CANVAS_VIBRATO_DELAY 0x37u
#define CANVAS_SCALE 0x40u

// The page of the routes of a part has 16 places for each source, and the first 11 of them are the targets
#define CANVAS_ROUTE_MODULATION 0x00u
#define CANVAS_ROUTE_BEND 0x10u
#define CANVAS_ROUTE_PRESSURE 0x20u
#define CANVAS_ROUTE_KEY_PRESSURE 0x30u
#define CANVAS_ROUTE_FREE_ONE 0x40u
#define CANVAS_ROUTE_FREE_TWO 0x50u
#define CANVAS_ROUTE_PITCH 0x00u

// the pages of a drum map, each with a place for each key
#define CANVAS_DRUM_NAME 0u
#define CANVAS_DRUM_PITCH 1u
#define CANVAS_DRUM_LEVEL 2u
#define CANVAS_DRUM_GROUP 3u
#define CANVAS_DRUM_PAN 4u
#define CANVAS_DRUM_REVERB 5u
#define CANVAS_DRUM_CHORUS 6u
#define CANVAS_DRUM_TAKES_OFF 7u
#define CANVAS_DRUM_TAKES_ON 8u

// The assign modes of a part, for a key that plays again before its note ends. The mode of one note stops the first
// note. The manual gives no number for the limited mode, and it plays here as the full one does
#define CANVAS_ASSIGN_SINGLE 0u
#define CANVAS_ASSIGN_LIMITED 1u
#define CANVAS_ASSIGN_FULL 2u

// The states of a partial. One with a pedal down plays on after its key goes up. One with a release fades, and
// canvas_partial_ended makes it free
#define CANVAS_FREE 0u
#define CANVAS_DOWN 1u
#define CANVAS_PEDAL 2u
#define CANVAS_RELEASED 3u

// the letters and the rows of dots of the display that a song can draw
#define CANVAS_LETTERS 32u
#define CANVAS_DOTS 64u

// What the controllers of a part have, which is no setting of the map. The bend is 0 to 16383 with its middle at 8192,
// and so is the fine tune. The coarse tune is semitones above 0x40. The bank waits for the next program change.
//
// `parameter` is the number that a data entry sets, with 14 bits. The bit above them is 1 for an NRPN and 0 for an RPN.
// It is CANVAS_NONE where there is no number. `partials` is 2 where the next note needs two partials, which the sound
// of the module sets. `source` is the key of the controller 84, which the next note comes from, or CANVAS_NONE
typedef struct
{
    embed_u32 bend;
    embed_u32 fine;
    embed_u32 parameter;
    embed_u32 parameter_high;
    embed_u32 parameter_low;
    embed_u32 source;
    embed_u8 coarse;
    embed_u8 bank;
    embed_u8 modulation;
    embed_u8 pressure;
    embed_u8 expression;
    embed_u8 hold;
    embed_u8 sostenuto;
    embed_u8 soft;
    embed_u8 portamento;
    embed_u8 portamento_time;
    embed_u8 free_one;
    embed_u8 free_two;
    embed_u8 partials;
    embed_u8 key_pressure[CANVAS_KEYS];
} CanvasPart;

// A partial: its state, its part, its key and its velocity. `kept` is 1 where the sostenuto pedal took its key. `begun`
// is the count of the notes before it, the same for the two partials of one note. `source` is the key that its pitch
// comes from, or CANVAS_NONE
typedef struct
{
    embed_u8 state;
    embed_u8 part;
    embed_u8 key;
    embed_u8 velocity;
    embed_u8 kept;
    embed_u32 source;
    embed_u64 begun;
} CanvasPartial;

// the module: its map, its parts, its partials, the count of its notes, and its display
typedef struct
{
    embed_u8 map[CANVAS_PAGES][CANVAS_KEYS];
    CanvasPart part[CANVAS_PARTS];
    CanvasPartial partial[CANVAS_PARTIALS];
    embed_u64 notes;
    embed_u8 letters[CANVAS_LETTERS];
    embed_u32 letters_count;
    embed_u8 dots[CANVAS_DOTS];
} Canvas;

// `canvas` as it is after its power goes on, and after the reset of an exclusive message. No note plays
void canvas_reset(Canvas *canvas);
// The message of a channel with `status` and its two data bytes. Each part that takes the channel and the type of the
// message takes it
void canvas_message(Canvas *canvas, embed_u32 status, embed_u32 first, embed_u32 second);
// The exclusive message of the `length` bytes at `bytes`, from the byte after f0 to the f7. The answer is 1, or 0 for a
// message to another device, one with a wrong sum, and one with no place in the map
int canvas_exclusive(Canvas *canvas, const embed_u8 *bytes, embed_u32 length);
// `value` into the place `at` of the page `page`, with what the place does. The answer is 0 for a place that the map
// does not have and for a value that the place does not take
int canvas_put(Canvas *canvas, embed_u32 page, embed_u32 at, embed_u32 value);

// A note of `part`. It takes `partials` partials, 1 or 2, which its tone needs. A velocity of 0 is no note here, as
// canvas_message gives it to canvas_note_off. After the controller 84, a voice can
// sound for the key of that controller. It then goes on with the new key and its old velocity, and no new note begins
void canvas_note_on(Canvas *canvas, embed_u32 part, embed_u32 key, embed_u32 velocity, embed_u32 partials);
void canvas_note_off(Canvas *canvas, embed_u32 part, embed_u32 key);
// each key of `part` up. A note that a pedal has plays on
void canvas_notes_off(Canvas *canvas, embed_u32 part);
// each partial of `part` free at once
void canvas_sounds_off(Canvas *canvas, embed_u32 part);
// each note of `part` in the state of a pedal goes to its release, where no pedal is down for it now
void canvas_pedals_changed(Canvas *canvas, embed_u32 part);
// the sostenuto pedal of `part` down: it takes each key that is down now
void canvas_sostenuto_down(Canvas *canvas, embed_u32 part);
// the partial `partial` free, which its sound calls at its end
void canvas_partial_ended(Canvas *canvas, embed_u32 partial);

#endif

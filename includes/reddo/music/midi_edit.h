// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// midi_edit.h: a note put into a Standard MIDI File, or taken out of it. The result is a new file in memory. It has
// each other event of the old one with the same bytes, those that midi.h passes over too. Thus a name, a text or a
// marker stays (midi_edit.c).
//
// The notes of a file go by their ticks, and a file of format 2 has more than one song and takes no edit
#ifndef REDDO_MIDI_EDIT_H
#define REDDO_MIDI_EDIT_H
#include "midi.h"

// The answers after those of midi.h: a note that the file does not have, or a room that is too small
#define MIDI_NO_NOTE 5u
#define MIDI_NO_ROOM 6u

// the bytes that a file can grow by with one note
#define MIDI_EDIT_ROOM 64u

// A note: its channel from 0, its key and its velocity, which is not 0. Then its first tick, and its ticks up to the
// release, 1 at the least
typedef struct
{
    embed_u32 channel;
    embed_u32 key;
    embed_u32 velocity;
    embed_u64 tick;
    embed_u64 ticks;
} MidiNote;

// The file of `song` with the note `note`, into `out` of `room` bytes, and its bytes into `size_out`. The note goes
// into the first track with a message of its channel, or into the last track. At its tick it comes after each other
// event
unsigned int midi_note_put(const MidiSong *song, const MidiNote *note, embed_u8 *out, embed_u32 room,
                           embed_u32 *size_out);
// The file of `song` without the note that begins at `tick` with the key `key` on `channel`, as midi_note_put gives it.
// The release after it goes too
unsigned int midi_note_cut(const MidiSong *song, embed_u32 channel, embed_u32 key, embed_u64 tick, embed_u8 *out,
                           embed_u32 room, embed_u32 *size_out);

#endif

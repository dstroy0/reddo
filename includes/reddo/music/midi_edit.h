// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// midi_edit.h: a note put into a Standard MIDI File, or taken out of it, and a tempo or a time signature put into it.
// The result is a new file in memory. It has each other event of the old one with the same bytes, those that midi.h
// passes over too. Thus a name, a text or a marker stays (midi_edit.c).
//
// The notes of a file go by their ticks, and a file of format 2 has more than one song and takes no edit
#ifndef REDDO_MIDI_EDIT_H
#define REDDO_MIDI_EDIT_H
#include "midi.h"

// The answers after those of midi.h: a note that the file does not have, or a room that is too small
#define MIDI_NO_NOTE 5u
#define MIDI_NO_ROOM 6u

// the bytes that a file can grow by with one note, and with each message of midi_messages_put past the first ones
#define MIDI_EDIT_ROOM 64u
#define MIDI_PUT_ROOM 16u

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

// A message of a channel that goes into a file: its tick, its status with the channel, and its data. `late` is 1 for
// one that comes after the other events of that tick
typedef struct
{
    embed_u64 tick;
    embed_u32 late;
    embed_u8 status;
    embed_u8 first;
    embed_u8 second;
} MidiPut;

// The file of `song` with the `puts` messages at `put`, into `out` of `room` bytes, and its bytes into `size_out`. The
// messages are for one channel and in the order of their ticks. They go into the first track with a message of that
// channel, or into the last track
unsigned int midi_messages_put(const MidiSong *song, const MidiPut *put, embed_u32 puts, embed_u8 *out, embed_u32 room,
                               embed_u32 *size_out);
// The file of `song` with the note `note`, into `out` of `room` bytes, and its bytes into `size_out`. The note goes
// into the first track with a message of its channel, or into the last track. At its tick it comes after each other
// event
unsigned int midi_note_put(const MidiSong *song, const MidiNote *note, embed_u8 *out, embed_u32 room,
                           embed_u32 *size_out);
// The file of `song` without the note that begins at `tick` with the key `key` on `channel`, as midi_note_put gives it.
// The release after it goes too
unsigned int midi_note_cut(const MidiSong *song, embed_u32 channel, embed_u32 key, embed_u64 tick, embed_u8 *out,
                           embed_u32 room, embed_u32 *size_out);
// The tick of `song` for `quarters`, in 1/MIDI_QUARTER. It is the tick before them where no tick is at that place. A
// song in format 2 or with a division of SMPTE has none of use, and midi_mark_put refuses both
embed_u64 midi_tick(const MidiSong *song, embed_u64 quarters);
// The file of `song` with the tempo or the time signature `mark`, as midi_note_put gives it. `time` is its tick, and
// `status`, `at`, `first` and `second` are those of a MidiEvent of its kind. It takes the place of the one that counts
// at that tick. With none there, it goes into the first track, ahead of each message of that tick
unsigned int midi_mark_put(const MidiSong *song, const MidiEvent *mark, embed_u8 *out, embed_u32 room,
                           embed_u32 *size_out);

#endif

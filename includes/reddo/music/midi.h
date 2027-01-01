// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// midi.h: the read of a Standard MIDI File, by the specification 1.1 of the file. The read gives the events of all
// tracks as one list in the order of their time. It keeps the messages of the channels, the exclusive messages, the
// tempo and the time signature, and it passes over each other event.
//
// A caller counts the events first, gives a table of that size, and reads. The times are ticks then. midi_timed turns
// them into the frames of a sample rate. It adds whole numbers from the start of the song, and thus a long song has no
// drift, and each system gives the same frames
#ifndef REDDO_MIDI_H
#define REDDO_MIDI_H
#include "embed_types.h"

// The answers. The file reads, or it is not a MIDI file. A damaged file has a chunk or an event past its end, or bytes
// that are no event. The last two are a format that the specification does not have, and a song past MIDI_TICKS_MOST
#define MIDI_READ 0u
#define MIDI_NOT_MIDI 1u
#define MIDI_DAMAGED 2u
#define MIDI_FORMAT 3u
#define MIDI_TOO_LONG 4u

// the most ticks of a song, for which the sums of the times stay in 64 bits at each tempo
#define MIDI_TICKS_MOST (1ULL << 36u)

// the status of the events that are no message of a channel: the two exclusive ones, the tempo and the time
// signature. The last one has a value that no event of a file can have
#define MIDI_EXCLUSIVE 0xf0u
#define MIDI_ESCAPE 0xf7u
#define MIDI_TEMPO 0xffu
#define MIDI_METER 0xf9u
// the parts of a quarter note in the place of a tempo and of a time signature
#define MIDI_QUARTER 960u
// the microseconds of a quarter note before the first tempo of a song, 120 quarter notes in a minute
#define MIDI_TEMPO_FIRST 500000u

// An event:
//   - its time, in ticks after midi_read and in frames after midi_timed.
//   - its status, with the channel in the low 4 bits of a message of a channel, and its two data bytes.
//   - the port of its track, 0 where the track names none.
//   - the place and the count of the bytes of an exclusive message in the file, with no status and no length before
//     them. For the tempo, the place is the microseconds of a quarter note. Its length is 0 after midi_read. After
//     midi_timed it is the quarter notes before the tempo in 1/MIDI_QUARTER, from its ticks, 32 bits at most.
//   - for a time signature, the same length. Its first data byte is the beats of a bar. The second one is the power of
//     two of the note of a beat, 2 for a quarter note.
//   - its place in the file, which keeps the order of the events at one time
typedef struct
{
    embed_u64 time;
    embed_u8 status;
    embed_u8 first;
    embed_u8 second;
    embed_u8 port;
    embed_u32 at;
    embed_u32 length;
    embed_u32 order;
} MidiEvent;

// A song: the bytes of its file and their count. Then the format, the division as the file has it, and the tracks. Then
// the table of its events and their count. Last is the end of its last track, in the
// unit of the events
typedef struct
{
    const embed_u8 *bytes;
    embed_u32 length;
    embed_u32 format;
    embed_u32 division;
    embed_u32 tracks;
    MidiEvent *events;
    embed_u32 count;
    embed_u64 end;
} MidiSong;

// the head of the song in `bytes` and `length` of `song`, and the count of its events
unsigned int midi_counted(MidiSong *song);
// the events of `song` into its table, which has the room that midi_counted gave
unsigned int midi_read(MidiSong *song);
// The times of the events of `song` and its end, turned from ticks into frames at `rate` in a second. A time between
// two frames goes to the frame before it
void midi_timed(MidiSong *song, embed_u32 rate);

// A track in a walk over its bytes: its end in the file, its next byte and its time in ticks. Then the running status
// and the port.
//
// After a step come the places of its last event. `from` is that of its delta time, and `body` that of its status, or
// of its data where `stated` is 0 for a running status. `at` is the place after it. `status`, `first` and `second` are
// those of the event, and a long event has no data there
typedef struct
{
    embed_u32 end;
    embed_u32 at;
    embed_u64 time;
    embed_u32 running;
    embed_u32 port;
    embed_u32 from;
    embed_u32 body;
    embed_u32 stated;
    embed_u32 status;
    embed_u32 first;
    embed_u32 second;
} MidiTrack;

// The chunk of the next track of `song` from the place `at` on, which starts at 0 for the first one: its first byte and
// its end. 0 where no track follows
int midi_chunk(const MidiSong *song, embed_u32 *at, embed_u32 *body_out, embed_u32 *end_out);
// The next event of `track`, and into the table of `song` where it has one. `ended` gets 1 at the end of the track
unsigned int midi_stepped(MidiSong *song, MidiTrack *track, int *ended);

#endif

// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// take.h: what a person played, as events of a song: the keys, the pedals, the wheel and the other controllers. Each
// one has the frame of the song at which its sound began. Thus a take plays back at the times that the person heard, up
// to a tick of the song (take.c)
#ifndef REDDO_TAKE_H
#define REDDO_TAKE_H
#include "midi.h"
#include "platform/platform.h"

// The answers: the song is there, the pool has no room, or the song takes no note. The last is for a file of format 2
// and for one that counts in frames of a film
#define TAKE_READ 0u
#define TAKE_NO_CELL 1u
#define TAKE_NO_NOTES 2u

// A message of a keyboard: its frame, its status and its two data bytes
typedef struct
{
    embed_u64 frame;
    embed_u8 status;
    embed_u8 first;
    embed_u8 second;
} TakeKey;

// The messages of a take in the order of their frames, each a TakeKey. They grow while the person plays, and thus they
// are on the movable tier. A take of zeros is an empty one
typedef struct
{
    PlatformArray key;
} MusicTake;

// A song that a take made: its bytes in a temporary cell, and the counts of the notes and of the messages that came in.
// The caller gives the cell back before its own call ends
typedef struct
{
    void *bytes;
    embed_u32 length;
    embed_u32 notes;
    embed_u32 messages;
} TakeSong;

// `key` after the other messages of `take`. The answer is 0 where the pool has no room
int take_put(MusicTake *take, const TakeKey *key);
// The file of `song` with the messages of `take` on the channel `channel` of MIDI. The times of `song` are in frames at
// `rate`, as midi_timed gives them. A key that is still down ends at the frame `end`. A pedal that is down, a wheel out
// of its middle and a pressure go to their rest there
unsigned int take_sung(const MusicTake *take, const MidiSong *song, embed_u32 rate, embed_u64 end, embed_u32 channel,
                       TakeSong *out);
// The last message of the kind `kind` in `take`, taken out of it. For a key or a controller, its number
// is `first`
void take_lifted(MusicTake *take, embed_u32 kind, embed_u32 first);
void take_ended(MusicTake *take);

#endif

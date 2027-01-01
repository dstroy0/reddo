// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// take.h: the keys that a person played, as notes of a song. Each key has the frame of the song at which its sound
// began. Thus a take plays back at the times that the person heard, up to a tick of the song (take.c)
#ifndef REDDO_TAKE_H
#define REDDO_TAKE_H
#include "midi.h"

// The answers: the song is there, the pool has no room, or the song takes no note. The last is for a file of format 2
// and for one that counts in frames of a film
#define TAKE_READ 0u
#define TAKE_NO_CELL 1u
#define TAKE_NO_NOTES 2u

// A message of a key: its frame, its status and its two data bytes. A ring has such messages, and its segments are of a
// power of two
typedef struct
{
    _Alignas(16) embed_u64 frame;
    embed_u8 status;
    embed_u8 first;
    embed_u8 second;
} TakeKey;

// The messages of a take in the order of their frames, `count` of them in a cell with room for `room`
typedef struct
{
    TakeKey *key;
    embed_u32 count;
    embed_u32 room;
} MusicTake;

// A song that a take made: its bytes in a persistent cell, and the count of the notes that came in
typedef struct
{
    void *bytes;
    embed_u32 length;
    embed_u32 notes;
} TakeSong;

// `key` after the other messages of `take`. The answer is 0 where the pool has no room
int take_put(MusicTake *take, const TakeKey *key);
// The file of `song` with the notes of `take` on the channel `channel` of MIDI. The times of `song` are in frames at
// `rate`, as midi_timed gives them. A key that is still down ends at the frame `end`
unsigned int take_sung(const MusicTake *take, const MidiSong *song, embed_u32 rate, embed_u64 end, embed_u32 channel,
                       TakeSong *out);
// the last message of `take` where the key `first` goes down, taken out of it
void take_lifted(MusicTake *take, embed_u32 first);
void take_ended(MusicTake *take);

#endif

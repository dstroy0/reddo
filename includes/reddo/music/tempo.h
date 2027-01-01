// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// tempo.h: the tempos and the time signatures of a song, and the way between its bars, its quarter notes and its frames
// (tempo.c). The ruler of the
// studio and the click of the metronome (click.h) count with the same table, and thus they agree
#ifndef REDDO_TEMPO_H
#define REDDO_TEMPO_H
#include "midi.h"

// the parts of a quarter note, and the tempos and the time signatures of a song at most
#define TEMPO_QUARTER MIDI_QUARTER
#define TEMPOS_MOST 1024u
#define METERS_MOST 256u

// A tempo from a frame on: the quarter notes before that frame in 1/TEMPO_QUARTER, and the microseconds of one
typedef struct
{
    embed_u64 frame;
    embed_u64 quarters;
    embed_u32 micros;
} MusicTempo;

// A time signature from a bar on: the quarter notes, the bars and the beats before it. Then the beats of a bar, and the
// parts of a beat in 1/TEMPO_QUARTER. The quarter notes are in 1/TEMPO_QUARTER too
typedef struct
{
    embed_u64 quarters;
    embed_u64 bar;
    embed_u64 beat;
    embed_u32 beats;
    embed_u32 parts;
} MusicMeter;

// the time of a song: its `tempos` tempos at `tempo` and its `meters` time signatures at `meter`
typedef struct
{
    MusicTempo tempo[TEMPOS_MOST];
    embed_u32 tempos;
    MusicMeter meter[METERS_MOST];
    embed_u32 meters;
} MusicTime;

// A place in the bars of a song, each count from 0: the bar, the beat in it, and the parts of 1/TEMPO_QUARTER in the
// beat. `all` is the beats before it from the start of the song
typedef struct
{
    embed_u64 bar;
    embed_u64 all;
    embed_u32 beat;
    embed_u32 part;
} MusicPlace;

// A part of a song that goes around: from the frame `from` to before the frame `to`. One of zeros is none
typedef struct
{
    embed_u64 from;
    embed_u64 to;
} MusicCycle;

// the frame of the song where a play is that came to `frame` with no turn of `cycle`
embed_u64 cycle_frame(const MusicCycle *cycle, embed_u64 frame);
// The tempos of `song`, whose times are in frames, into `tempo`, TEMPOS_MOST at most. The first one is from the frame 0
// on, and it is there for no song too. The answer is their count
embed_u32 tempos_read(const MidiSong *song, MusicTempo *tempo);
// the tempo that goes on at `frame`, one of the `count` at `tempo`
const MusicTempo *tempo_at(const MusicTempo *tempo, embed_u32 count, embed_u64 frame);
// The quarter notes up to `frame` in 1/TEMPO_QUARTER, and the way back to the frame before or at their time. The
// quarter notes of the frame that tempo_frame gives for `quarters` are `quarters` again
embed_u64 tempo_quarters(const MusicTempo *tempo, embed_u32 count, embed_u64 frame);
embed_u64 tempo_frame(const MusicTempo *tempo, embed_u32 count, embed_u64 quarters);
// The time signatures of `song`, whose times are in frames, into `meter`, METERS_MOST at most. The first one is 4/4
// from the start on where the song or its first bar has none. A signature inside of a bar ends that bar. The answer is
// their count
embed_u32 meters_read(const MidiSong *song, MusicMeter *meter);
// the time signature that goes on at `quarters`, one of the `count` at `meter`
const MusicMeter *meter_at(const MusicMeter *meter, embed_u32 count, embed_u64 quarters);
// the place of `quarters` in the bars
MusicPlace meter_place(const MusicMeter *meter, embed_u32 count, embed_u64 quarters);
// the quarter notes before the bar `bar` and before the beat `beat` of the whole song, both from 0 on
embed_u64 meter_bar(const MusicMeter *meter, embed_u32 count, embed_u64 bar);
embed_u64 meter_beat(const MusicMeter *meter, embed_u32 count, embed_u64 beat);

#endif

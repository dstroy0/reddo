// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// tempo.h: the tempos of a song, and the way between its quarter notes and its frames (tempo.c). The ruler of the
// studio and the click of the metronome (click.h) count with the same table, and thus they agree
#ifndef REDDO_TEMPO_H
#define REDDO_TEMPO_H
#include "midi.h"

// the parts of a quarter note, the quarter notes of a bar, and the tempos of a song at most
#define TEMPO_QUARTER MIDI_QUARTER
#define TEMPO_BAR 4u
#define TEMPOS_MOST 1024u

// A tempo from a frame on: the quarter notes before that frame in 1/TEMPO_QUARTER, and the microseconds of one
typedef struct
{
    embed_u64 frame;
    embed_u64 quarters;
    embed_u32 micros;
} MusicTempo;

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

#endif

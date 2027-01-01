// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// click.h: the click of the metronome over the sound of a play, and the bars that it counts before the song starts
// (click.c). A render has no click, as the click is no part of the project
#ifndef REDDO_CLICK_H
#define REDDO_CLICK_H
#include "tempo.h"

// A metronome, with a copy of the time of the song. It clicks on each beat of the time signature. `sounds` is 1 where
// it clicks in the song. The bars that it counts click in each case.
//
// `place` is the frame of the song where the play starts, and `lead` is the count of the frames before it. The first
// beat from `place` on is `first`, and it is the beat `phase` of its bar. `beats` is the count of the beats before that
// one, whole bars of `bar` beats. Each has `parts` parts of a quarter note, which has `micros` microseconds.
//
// `cycle` is the part of the song that goes around, and `turn` is the frame of the play where it starts again, or 0.
//
// `next` is the number of the next click of the play, and `due` is its frame there. `age` counts the frames of the
// click that sounds, and `level` is its loudness there. `strong` is 1 for the first beat of a bar
typedef struct
{
    MusicTime time;
    embed_u32 sounds;
    embed_u64 place;
    embed_u64 lead;
    embed_u64 first;
    embed_u32 phase;
    embed_u32 bar;
    embed_u32 parts;
    embed_u32 beats;
    embed_u32 micros;
    MusicCycle cycle;
    embed_u64 turn;
    embed_u64 next;
    embed_u64 due;
    embed_u32 age;
    embed_i32 level;
    embed_u32 strong;
} MusicClick;

// `click` for a play from the frame `place` of a song on, with `bars` bars before it. `time` is the time of the song
void click_begun(MusicClick *click, const MusicTime *time, embed_u64 place, embed_u32 bars);
// the click goes around in `cycle`, whose end is after the place of the play. It comes after click_begun
void click_cycled(MusicClick *click, const MusicCycle *cycle);
// the click into the `count` frames at `out`, which come after the first `made` ones of the play
void click_played(MusicClick *click, embed_i32 *out, embed_u64 made, embed_u32 count);

#endif

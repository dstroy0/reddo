// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// click.c: the click of the metronome (click.h), a sine that fades. The first beat of a bar is higher and louder
#include "click.h"

#include "memoria_operor/memoria_operor.h"
#include "mix.h"
#include "synth.h"

#define MICROS 1000000ULL
// the frames of a click, 85 ms, and the shift of its fade, which takes 11 ms for each 8.7 dB
#define CLICK_FRAMES 4096u
#define CLICK_FADE 9u
// the loudness of the first beat of a bar, 12 dB below the top of 24 bits, and that of the others
#define CLICK_STRONG (1 << 21)
#define CLICK_WEAK (3 << 19)
// the turns of the sine in a frame, a whole turn in 32 bits, for 1600 Hz and for 1000 Hz
#define CLICK_HIGH ((embed_u32)((1600ULL << 32u) / SYNTH_RATE))
#define CLICK_LOW ((embed_u32)((1000ULL << 32u) / SYNTH_RATE))

// the frame of the song for its beat `beat`
static embed_u64 beat_frame(const MusicTime *time, embed_u64 beat)
{
    return tempo_frame(time->tempo, time->tempos, meter_beat(time->meter, time->meters, beat));
}

// the frames of the `beats` beats before the song
static embed_u64 count_frames(const MusicClick *click, embed_u64 beats)
{
    return beats * click->parts * click->micros / TEMPO_QUARTER * SYNTH_RATE / MICROS;
}

// the frame of the play for its click `next`
static embed_u64 due_at(const MusicClick *click, embed_u64 next)
{
    const embed_u64 beat = (next < click->beats) ? click->first : (click->first + (next - click->beats));
    const embed_u64 frame = click->lead + (beat_frame(&click->time, beat) - click->place);
    const embed_u64 before = (next < click->beats) ? (click->beats - next) : 0ULL;
    return frame - count_frames(click, before);
}

// the first beat from the place of the click on
static void first_found(MusicClick *click)
{
    const MusicTime *const time = &click->time;
    click->first = meter_place(time->meter, time->meters, tempo_quarters(time->tempo, time->tempos, click->place)).all;
    while (beat_frame(time, click->first) < click->place)
    {
        click->first += 1ULL;
    }
}

// 1 where the click `next` is the first beat of a bar
static embed_u32 bar_begins(const MusicClick *click)
{
    if (click->next < click->beats)
    {
        // whole bars come before the song, and thus their beats go on over its start
        return (((click->phase + click->next) % click->bar) == 0ULL) ? 1u : 0u;
    }
    const MusicTime *const time = &click->time;
    const embed_u64 quarters = meter_beat(time->meter, time->meters, click->first + (click->next - click->beats));
    return (meter_place(time->meter, time->meters, quarters).beat == 0u) ? 1u : 0u;
}

void click_begun(MusicClick *click, const MusicTime *time, embed_u64 place, embed_u32 bars)
{
    click->time = *time;
    click->place = place;
    click->micros = tempo_at(time->tempo, time->tempos, place)->micros;
    first_found(click);
    const embed_u64 quarters = meter_beat(time->meter, time->meters, click->first);
    const MusicMeter *const meter = meter_at(time->meter, time->meters, quarters);
    click->phase = meter_place(time->meter, time->meters, quarters).beat;
    click->bar = meter->beats;
    click->parts = meter->parts;
    click->beats = bars * click->bar;
    click->lead = count_frames(click, click->beats);
    click->next = 0ULL;
    click->due = due_at(click, 0ULL);
    click->age = CLICK_FRAMES;
    click->turn = 0ULL;
}

void click_cycled(MusicClick *click, const MusicCycle *cycle)
{
    click->cycle = *cycle;
    click->turn = (cycle->to != 0ULL) ? (click->lead + (cycle->to - click->place)) : 0ULL;
}

// the song at the start of its cycle again, at the frame `turn` of the play
static void click_turned(MusicClick *click)
{
    click->place = click->cycle.from;
    click->lead = click->turn;
    click->beats = 0u;
    click->next = 0ULL;
    first_found(click);
    click->due = due_at(click, 0ULL);
    click->turn += click->cycle.to - click->cycle.from;
}

void click_played(MusicClick *click, embed_i32 *out, embed_u64 made, embed_u32 count)
{
    for (embed_u32 at = 0u; (click->time.tempos != 0u) && (at < count); at += 1u)
    {
        if ((click->turn != 0ULL) && ((made + at) == click->turn))
        {
            click_turned(click);
        }
        if ((made + at) == click->due)
        {
            if ((click->next < click->beats) || (click->sounds != 0u))
            {
                click->strong = bar_begins(click);
                click->level = (click->strong != 0u) ? CLICK_STRONG : CLICK_WEAK;
                click->age = 0u;
            }
            click->next += 1ULL;
            click->due = due_at(click, click->next);
        }
        if (click->age < CLICK_FRAMES)
        {
            const embed_u32 angle = click->age * ((click->strong != 0u) ? CLICK_HIGH : CLICK_LOW);
            // the sine is in 1/32768
            const embed_i32 value = (embed_i32)(((embed_i64)synth_sine(angle) * click->level) / 32768);
            for (embed_u32 side = 0u; side < MIX_SIDES; side += 1u)
            {
                out[(at * MIX_SIDES) + side] += value;
            }
            click->level -= click->level >> CLICK_FADE;
            click->age += 1u;
        }
    }
}

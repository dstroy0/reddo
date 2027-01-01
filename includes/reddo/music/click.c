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

// the frame of the play for its click `next`
static embed_u64 due_at(const MusicClick *click, embed_u64 next)
{
    const embed_u64 beat = (next < click->beats) ? click->first : (click->first + (next - click->beats));
    const embed_u64 frame =
        click->lead + (tempo_frame(click->tempo, click->tempos, beat * TEMPO_QUARTER) - click->place);
    const embed_u64 before = (next < click->beats) ? (click->beats - next) : 0ULL;
    return frame - (before * click->micros * SYNTH_RATE / MICROS);
}

// the first beat from the place of the click on
static void first_found(MusicClick *click)
{
    click->first = tempo_quarters(click->tempo, click->tempos, click->place) / TEMPO_QUARTER;
    while (tempo_frame(click->tempo, click->tempos, click->first * TEMPO_QUARTER) < click->place)
    {
        click->first += 1ULL;
    }
}

void click_begun(MusicClick *click, const MusicTempo *tempo, embed_u32 tempos, embed_u64 place, embed_u32 bars)
{
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = click->tempo, .src = tempo, .bytes = tempos * EMBED_SIZEOF(MusicTempo));
    click->tempos = tempos;
    click->place = place;
    click->micros = tempo_at(tempo, tempos, place)->micros;
    click->beats = bars * TEMPO_BAR;
    click->lead = (embed_u64)click->beats * click->micros * SYNTH_RATE / MICROS;
    first_found(click);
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
    for (embed_u32 at = 0u; (click->tempos != 0u) && (at < count); at += 1u)
    {
        if ((click->turn != 0ULL) && ((made + at) == click->turn))
        {
            click_turned(click);
        }
        if ((made + at) == click->due)
        {
            if ((click->next < click->beats) || (click->sounds != 0u))
            {
                // whole bars come before the song, and thus the count of a bar goes on over its start
                click->strong = (((click->first + click->next) % TEMPO_BAR) == 0ULL) ? 1u : 0u;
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

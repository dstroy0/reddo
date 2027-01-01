// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// tempo_test.c: the check of the tempos of a song (tempo.h). The place of a tempo comes from its ticks, and thus a song
// with many tempos has no drift. The quarter notes of a frame are the way back of the frame of the quarter notes
#include "../../../../../../includes/reddo/music/synth.h"
#include "../../../../../../includes/reddo/music/tempo.h"
#include "../../../check/check.h"

// a song that gets slower at each GAP ticks
#define DIVISION 480u
#define GAP 24u
#define CHANGES 1000u

static MidiEvent s_events[CHANGES];
static MusicTempo s_tempo[TEMPOS_MOST];

static void drift_checked(void)
{
    MidiSong song = {.division = DIVISION, .events = s_events, .count = CHANGES, .end = (embed_u64)CHANGES * GAP};
    for (embed_u32 at = 0u; at < CHANGES; at += 1u)
    {
        s_events[at] = (MidiEvent){.time = (at + 1ULL) * GAP, .status = MIDI_TEMPO, .at = 500000u + ((at + 1u) * 400u)};
    }
    midi_timed(&song, SYNTH_RATE);
    const embed_u32 count = tempos_read(&song, s_tempo);
    int right = count == (CHANGES + 1u);
    for (embed_u32 at = 0u; right && (at < count); at += 1u)
    {
        right = (s_tempo[at].quarters == ((embed_u64)at * GAP * TEMPO_QUARTER / DIVISION)) &&
                (tempo_quarters(s_tempo, count, s_tempo[at].frame) == s_tempo[at].quarters);
    }
    check_that(right, "a song with a thousand tempos has each of them at its tick");
}

static void back_checked(void)
{
    // 130, 97 and 241 quarter notes a minute
    static const embed_u32 s_micros[] = {461538u, 618556u, 248962u};
    int right = 1;
    for (embed_u32 each = 0u; each < 3u; each += 1u)
    {
        const MusicTempo tempo = {.micros = s_micros[each]};
        embed_u64 last = 0ULL;
        for (embed_u64 quarters = 0ULL; right && (quarters < (400ULL * TEMPO_QUARTER)); quarters += 1ULL)
        {
            const embed_u64 frame = tempo_frame(&tempo, 1u, quarters);
            right = (tempo_quarters(&tempo, 1u, frame) == quarters) && (frame >= last);
            last = frame;
        }
    }
    check_that(right, "the frame of each part of a quarter note gives that part back");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    drift_checked();
    back_checked();
    return check_ended();
}

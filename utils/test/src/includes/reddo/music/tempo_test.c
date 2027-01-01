// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// tempo_test.c: the check of the tempos and of the time signatures of a song (tempo.h). The place of a tempo comes from
// its ticks, and thus a song with many tempos has no drift. The quarter notes of a frame are the way back of the frame
// of the quarter notes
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

// 3/4 from the start, 7/8 from the third bar on, and 4/4 inside the second bar of 7/8
static void meters_checked(void)
{
    static MusicMeter s_meter[METERS_MOST];
    static const embed_u64 s_bars[] = {0ULL, 2880ULL, 5760ULL, 9120ULL, 10560ULL, 14400ULL};
    s_events[0] = (MidiEvent){.time = 0ULL, .status = MIDI_METER, .first = 3u, .second = 2u};
    s_events[1] = (MidiEvent){.time = 6ULL * DIVISION, .status = MIDI_METER, .first = 7u, .second = 3u};
    s_events[2] = (MidiEvent){.time = 11ULL * DIVISION, .status = MIDI_METER, .first = 4u, .second = 2u};
    // no bar has 0 beats
    s_events[3] = (MidiEvent){.time = 12ULL * DIVISION, .status = MIDI_METER, .second = 2u};
    MidiSong song = {.division = DIVISION, .events = s_events, .count = 4u, .end = 20ULL * DIVISION};
    midi_timed(&song, SYNTH_RATE);
    const embed_u32 count = meters_read(&song, s_meter);
    int right = count == 3u;
    for (embed_u32 at = 0u; right && (at < 6u); at += 1u)
    {
        const MusicPlace place = meter_place(s_meter, count, s_bars[at]);
        right = (meter_bar(s_meter, count, at) == s_bars[at]) && (place.bar == at) && (place.beat == 0u) &&
                (place.part == 0u) && (meter_beat(s_meter, count, place.all) == s_bars[at]);
    }
    check_that(right, "each bar begins at its place over a change of the time signature, also inside of a bar");
    // the third eighth note of the first bar of 7/8, and 100 parts more
    const MusicPlace place = meter_place(s_meter, count, 5760ULL + 960ULL + 100ULL);
    check_that(right && (place.bar == 2ULL) && (place.beat == 2u) && (place.part == 100u) && (place.all == 8ULL),
               "a beat of 7/8 is an eighth note");
    const embed_u32 none = meters_read(EMBED_NULL, s_meter);
    check_that((none == 1u) && (s_meter[0].beats == 4u) && (s_meter[0].parts == TEMPO_QUARTER),
               "a song with no time signature is in 4/4");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    drift_checked();
    back_checked();
    meters_checked();
    return check_ended();
}

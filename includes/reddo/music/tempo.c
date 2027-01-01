// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// tempo.c: the tempos and the time signatures of a song (tempo.h)
#include "tempo.h"

#include "synth.h"

#define MICROS 1000000ULL
// the beats of a bar before the first time signature, and the power of two of the shortest beat, 1/64
#define METER_BEATS 4u
#define METER_SHORTEST 6u

embed_u64 cycle_frame(const MusicCycle *cycle, embed_u64 frame)
{
    return ((cycle->to == 0ULL) || (frame < cycle->to))
               ? frame
               : (cycle->from + ((frame - cycle->to) % (cycle->to - cycle->from)));
}

const MusicTempo *tempo_at(const MusicTempo *tempo, embed_u32 count, embed_u64 frame)
{
    embed_u32 place = 0u;
    while (((place + 1u) < count) && (tempo[place + 1u].frame <= frame))
    {
        place += 1u;
    }
    return &tempo[place];
}

// the frame of `quarters` in the tempo `own`
static embed_u64 part_frame(const MusicTempo *own, embed_u64 quarters)
{
    return own->frame + ((quarters - own->quarters) * own->micros / TEMPO_QUARTER * SYNTH_RATE / MICROS);
}

embed_u64 tempo_quarters(const MusicTempo *tempo, embed_u32 count, embed_u64 frame)
{
    const MusicTempo *const own = tempo_at(tempo, count, frame);
    // a song of a day has 2^32 frames, and the product stays inside 64 bits
    embed_u64 quarters =
        own->quarters + (((frame - own->frame) * MICROS / SYNTH_RATE) * TEMPO_QUARTER / (embed_u64)own->micros);
    // a part of a quarter note begins between two frames, and the frame before it has that part
    while (part_frame(own, quarters + 1ULL) <= frame)
    {
        quarters += 1ULL;
    }
    return quarters;
}

embed_u64 tempo_frame(const MusicTempo *tempo, embed_u32 count, embed_u64 quarters)
{
    embed_u32 place = 0u;
    while (((place + 1u) < count) && (tempo[place + 1u].quarters <= quarters))
    {
        place += 1u;
    }
    return part_frame(&tempo[place], quarters);
}

embed_u32 tempos_read(const MidiSong *song, MusicTempo *tempo)
{
    embed_u32 count = 1u;
    tempo[0] = (MusicTempo){.micros = MIDI_TEMPO_FIRST};
    for (embed_u32 each = 0u; (song != EMBED_NULL) && (each < song->count); each += 1u)
    {
        const MidiEvent *const event = &song->events[each];
        if ((event->status != MIDI_TEMPO) || (event->at == 0u))
        {
            continue;
        }
        // a division of SMPTE has no ticks of a quarter note
        const embed_u64 quarters =
            ((song->division & 0x8000u) != 0u) ? tempo_quarters(tempo, count, event->time) : event->length;
        if (tempo[count - 1u].frame == event->time)
        {
            tempo[count - 1u].micros = event->at;
        }
        else if (count < TEMPOS_MOST)
        {
            tempo[count] = (MusicTempo){event->time, quarters, event->at};
            count += 1u;
        }
    }
    return count;
}

// the count of the parts `parts` in `quarters`, where a begun one counts as a whole
static embed_u64 begun_count(embed_u64 quarters, embed_u64 parts)
{
    return (quarters + parts - 1ULL) / parts;
}

embed_u32 meters_read(const MidiSong *song, MusicMeter *meter)
{
    embed_u32 count = 1u;
    meter[0] = (MusicMeter){.beats = METER_BEATS, .parts = TEMPO_QUARTER};
    for (embed_u32 each = 0u; (song != EMBED_NULL) && (each < song->count); each += 1u)
    {
        const MidiEvent *const event = &song->events[each];
        // a division of SMPTE has no ticks of a quarter note, and thus no bars of its own
        if ((event->status != MIDI_METER) || (event->first == 0u) || (event->second > METER_SHORTEST) ||
            ((song->division & 0x8000u) != 0u))
        {
            continue;
        }
        MusicMeter *const last = &meter[count - 1u];
        const embed_u32 parts = (4u * TEMPO_QUARTER) >> event->second;
        const embed_u64 passed = event->length - last->quarters;
        if (passed == 0ULL)
        {
            last->beats = event->first;
            last->parts = parts;
        }
        else if (((last->beats != event->first) || (last->parts != parts)) && (count < METERS_MOST))
        {
            meter[count] = (MusicMeter){.quarters = event->length,
                                        .bar = last->bar + begun_count(passed, (embed_u64)last->beats * last->parts),
                                        .beat = last->beat + begun_count(passed, last->parts),
                                        .beats = event->first,
                                        .parts = parts};
            count += 1u;
        }
    }
    return count;
}

const MusicMeter *meter_at(const MusicMeter *meter, embed_u32 count, embed_u64 quarters)
{
    embed_u32 place = 0u;
    while (((place + 1u) < count) && (meter[place + 1u].quarters <= quarters))
    {
        place += 1u;
    }
    return &meter[place];
}

MusicPlace meter_place(const MusicMeter *meter, embed_u32 count, embed_u64 quarters)
{
    const MusicMeter *const own = meter_at(meter, count, quarters);
    const embed_u64 beats = (quarters - own->quarters) / own->parts;
    // the beats of a bar and the parts of a beat are small numbers
    return (MusicPlace){.bar = own->bar + (beats / own->beats),
                        .all = own->beat + beats,
                        .beat = (embed_u32)(beats % own->beats),
                        .part = (embed_u32)((quarters - own->quarters) % own->parts)};
}

embed_u64 meter_bar(const MusicMeter *meter, embed_u32 count, embed_u64 bar)
{
    embed_u32 place = 0u;
    while (((place + 1u) < count) && (meter[place + 1u].bar <= bar))
    {
        place += 1u;
    }
    const MusicMeter *const own = &meter[place];
    return own->quarters + ((bar - own->bar) * own->beats * own->parts);
}

embed_u64 meter_beat(const MusicMeter *meter, embed_u32 count, embed_u64 beat)
{
    embed_u32 place = 0u;
    while (((place + 1u) < count) && (meter[place + 1u].beat <= beat))
    {
        place += 1u;
    }
    const MusicMeter *const own = &meter[place];
    return own->quarters + ((beat - own->beat) * own->parts);
}

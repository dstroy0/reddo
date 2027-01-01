// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// tempo.c: the tempos of a song (tempo.h)
#include "tempo.h"

#include "synth.h"

#define MICROS 1000000ULL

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

embed_u64 tempo_quarters(const MusicTempo *tempo, embed_u32 count, embed_u64 frame)
{
    const MusicTempo *const own = tempo_at(tempo, count, frame);
    // a song of a day has 2^32 frames, and the product stays inside 64 bits
    return own->quarters + (((frame - own->frame) * MICROS / SYNTH_RATE) * TEMPO_QUARTER / (embed_u64)own->micros);
}

embed_u64 tempo_frame(const MusicTempo *tempo, embed_u32 count, embed_u64 quarters)
{
    embed_u32 place = 0u;
    while (((place + 1u) < count) && (tempo[place + 1u].quarters <= quarters))
    {
        place += 1u;
    }
    const MusicTempo *const own = &tempo[place];
    return own->frame + ((quarters - own->quarters) * own->micros / TEMPO_QUARTER * SYNTH_RATE / MICROS);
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
        const embed_u64 quarters = tempo_quarters(tempo, count, event->time);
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

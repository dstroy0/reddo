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

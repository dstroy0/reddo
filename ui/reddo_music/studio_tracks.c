// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// studio_tracks.c: what the view has of each track (studio.h). It finds the notes of a song, the loudness of a
// recording, and the tempos for the bars of the ruler. It makes them once for each project, and a draw reads them alone
#include "studio.h"

#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform_pool.h"

#define NOTE_OFF 0x80u
#define NOTE_ON 0x90u
// the microseconds of a quarter note where a song gives none, which are 120 in a minute
#define TEMPO_FIRST 500000u
#define MICROS 1000000ULL
// the bits of a sample below the top 8 of its size
#define LOUD_SHIFT 15u
// the units of the cents of a level in 1/100 dB
#define CENTIBELS 1000

unsigned int studio_track_of(const Studio *at, embed_u32 channel)
{
    unsigned int track = 0u;
    while ((track < at->tracks) && (at->track[track].channel != channel))
    {
        track += 1u;
    }
    return (track < at->tracks) ? track : STUDIO_NONE;
}

int studio_level_read(embed_i32 level)
{
    const embed_i64 scaled = (embed_i64)level * CENTIBELS;
    const embed_i64 half = (scaled < 0) ? -(SYNTH_CENTIBEL_CENTS / 2) : (SYNTH_CENTIBEL_CENTS / 2);
    // a level of the mixer is at most a few hundred dB
    return (int)((scaled + half) / SYNTH_CENTIBEL_CENTS);
}

embed_i32 studio_level(int hundredths)
{
    return (embed_i32)((embed_i64)hundredths * SYNTH_CENTIBEL_CENTS / CENTIBELS);
}

// the tempo that holds at `frame`
static const StudioTempo *tempo_at(const Studio *at, embed_u64 frame)
{
    unsigned int place = 0u;
    while (((place + 1u) < at->tempos) && (at->tempo[place + 1u].frame <= frame))
    {
        place += 1u;
    }
    return &at->tempo[place];
}

embed_u64 studio_quarters(const Studio *at, embed_u64 frame)
{
    const StudioTempo *const tempo = tempo_at(at, frame);
    // a song of a day has 2^32 frames, and the product stays inside 64 bits
    return tempo->quarters +
           (((frame - tempo->frame) * MICROS / SYNTH_RATE) * STUDIO_QUARTER / (embed_u64)tempo->micros);
}

embed_u64 studio_frame(const Studio *at, embed_u64 quarters)
{
    unsigned int place = 0u;
    while (((place + 1u) < at->tempos) && (at->tempo[place + 1u].quarters <= quarters))
    {
        place += 1u;
    }
    const StudioTempo *const tempo = &at->tempo[place];
    return tempo->frame + ((quarters - tempo->quarters) * tempo->micros / STUDIO_QUARTER * SYNTH_RATE / MICROS);
}

// the tempos of the first song of the project
static void tempos_read(Studio *at)
{
    at->tempo[0] = (StudioTempo){.micros = TEMPO_FIRST};
    at->tempos = 1u;
    unsigned int track = 0u;
    while ((track < at->tracks) && (at->track[track].kind != TRACK_INSTRUMENT))
    {
        track += 1u;
    }
    if (track == at->tracks)
    {
        return;
    }
    const MidiSong *const song = &at->session.song[at->track[track].channel];
    for (embed_u32 each = 0u; each < song->count; each += 1u)
    {
        const MidiEvent *const event = &song->events[each];
        if ((event->status != MIDI_TEMPO) || (event->at == 0u))
        {
            continue;
        }
        const embed_u64 quarters = studio_quarters(at, event->time);
        StudioTempo *const last = &at->tempo[at->tempos - 1u];
        if (last->frame == event->time)
        {
            last->micros = event->at;
        }
        else if (at->tempos < STUDIO_TEMPOS)
        {
            at->tempo[at->tempos] = (StudioTempo){event->time, quarters, event->at};
            at->tempos += 1u;
        }
    }
}

static int note_is(const MusicTrack *track, const MidiEvent *event)
{
    const embed_u32 kind = event->status & 0xf0u;
    const int own = (track->channel == TRACK_EACH_CHANNEL) || ((event->status & 0x0fu) == track->channel);
    return own && (event->port == 0u) && ((kind == NOTE_ON) || (kind == NOTE_OFF));
}

// The notes of the instrument `track` in `song` into `out`. Two notes of one key that overlap end in the order of their
// starts
static int notes_read(const MusicTrack *track, const MidiSong *song, StudioTrack *out)
{
    embed_u32 count = 0u;
    for (embed_u32 each = 0u; each < song->count; each += 1u)
    {
        const MidiEvent *const event = &song->events[each];
        count += (note_is(track, event) && ((event->status & 0xf0u) == NOTE_ON) && (event->second != 0u)) ? 1u : 0u;
    }
    if (count == 0u)
    {
        return 1;
    }
    out->notes = (StudioNote *)g_platform_guard->persistent_buf_alloc((embed_word)count * EMBED_SIZEOF(StudioNote),
                                                                      g_game_owner);
    if (out->notes == EMBED_NULL)
    {
        return 0;
    }
    out->low = STUDIO_KEYS - 1u;
    out->high = 0u;
    // the first open note of each key of each channel, and a note that no event ends goes to the end of the song
    for (embed_u32 each = 0u; each < song->count; each += 1u)
    {
        const MidiEvent *const event = &song->events[each];
        if (!note_is(track, event))
        {
            continue;
        }
        const embed_u32 key = event->first;
        if (((event->status & 0xf0u) == NOTE_ON) && (event->second != 0u))
        {
            out->notes[out->count] = (StudioNote){event->time, song->end, key};
            out->count += 1u;
            out->low = (key < out->low) ? key : out->low;
            out->high = (key > out->high) ? key : out->high;
            continue;
        }
        StudioNote *open = EMBED_NULL;
        for (embed_u32 back = out->count; (back != 0u) && ((out->count - back) < STUDIO_KEYS); back -= 1u)
        {
            StudioNote *const note = &out->notes[back - 1u];
            open = ((note->key == key) && (note->to == song->end)) ? note : open;
        }
        if (open != EMBED_NULL)
        {
            open->to = event->time;
        }
    }
    out->from = out->notes[0].from;
    for (embed_u32 each = 0u; each < out->count; each += 1u)
    {
        out->to = (out->notes[each].to > out->to) ? out->notes[each].to : out->to;
    }
    return 1;
}

// the loudness of the recording of `track` into `out`
static int louds_read(const MusicTrack *track, StudioTrack *out)
{
    const ToneSample *const sample = &track->sample;
    // a recording is far below 2^40 frames
    const embed_u32 count = (embed_u32)(((embed_u64)sample->count + STUDIO_LOUD_FRAMES - 1u) / STUDIO_LOUD_FRAMES);
    out->from = track->start;
    out->to = track->start + sample->count;
    out->loud = (embed_u8 *)g_platform_guard->persistent_buf_alloc((embed_word)count + 1u, g_game_owner);
    if (out->loud == EMBED_NULL)
    {
        return 0;
    }
    for (embed_u32 each = 0u; each < count; each += 1u)
    {
        const embed_u64 from = (embed_u64)each * STUDIO_LOUD_FRAMES;
        const embed_u64 left = sample->count - from;
        const embed_u64 run = (left < STUDIO_LOUD_FRAMES) ? left : STUDIO_LOUD_FRAMES;
        const embed_u32 peak = mix_peak(&sample->frames[from * sample->channels], run * sample->channels) >> LOUD_SHIFT;
        out->loud[each] = (embed_u8)((peak < 0xffu) ? peak : 0xffu);
    }
    out->louds = count;
    return 1;
}

static void cell_released(void *cell)
{
    if (cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(cell, g_game_owner);
    }
}

void studio_tracks_ended(Studio *at)
{
    for (unsigned int each = 0u; each < at->tracks; each += 1u)
    {
        cell_released(at->track[each].notes);
        cell_released(at->track[each].loud);
    }
    at->tracks = 0u;
}

void studio_notes_marked(Studio *at, embed_u32 channel, int edited)
{
    const MusicProject *const project = &at->session.project;
    const char *const path = project->track[channel]->path;
    for (unsigned int each = 0u; each < at->tracks; each += 1u)
    {
        StudioTrack *const own = &at->track[each];
        if ((own->kind == TRACK_INSTRUMENT) &&
            (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = path, .other = project->track[own->channel]->path,
                        .cap = MUSIC_PATH_BYTES) != 0))
        {
            own->edited = edited;
        }
    }
}

int studio_notes_read(Studio *at, embed_u32 channel)
{
    int whole = 1;
    studio_notes_marked(at, channel, 1);
    // a track with a change from before gets its notes again too, and they are the same
    for (unsigned int each = 0u; whole && (each < at->tracks); each += 1u)
    {
        StudioTrack *const own = &at->track[each];
        if (own->edited != 0)
        {
            cell_released(own->notes);
            *own = (StudioTrack){.channel = own->channel, .kind = own->kind, .edited = own->edited};
            whole = notes_read(at->session.project.track[own->channel], &at->session.song[own->channel], own);
        }
    }
    at->end = session_end(&at->session);
    return whole;
}

int studio_tracks_read(Studio *at)
{
    const MusicProject *const project = &at->session.project;
    int whole = 1;
    studio_tracks_ended(at);
    for (embed_u32 channel = 1u; whole && (channel < project->mix.channels); channel += 1u)
    {
        if (project->kind[channel] == TRACK_NONE)
        {
            continue;
        }
        StudioTrack *const out = &at->track[at->tracks];
        *out = (StudioTrack){.channel = channel, .kind = project->kind[channel]};
        at->tracks += 1u;
        const MusicTrack *const track = project->track[channel];
        whole = (out->kind == TRACK_INSTRUMENT) ? notes_read(track, &at->session.song[channel], out)
                                                : ((out->kind != TRACK_AUDIO) || louds_read(track, out));
    }
    at->end = session_end(&at->session);
    tempos_read(at);
    return whole;
}

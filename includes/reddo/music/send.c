// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// send.c: a song to a MIDI port (render.h), such as that of a sound module. Each event goes out at its time after the
// first one, by the clock of the system. Thus no wait adds its error to the next one.
//
// A song that stops early would leave its keys down in the module. Each channel gets its pedal and its keys up at the
// end
#include "cellularum_laboro/cellularum_laboro.h"
#include "platform/platform.h"
#include "render.h"
#include "track.h"

#define SECOND_NS 1000000000ULL
#define MILLISECOND_NS 1000000ULL
// the longest pause in milliseconds, after which the song looks at music_stops
#define PAUSE_MOST 20ULL
// the message of a controller, and the two controllers of the end: the hold pedal and all notes off
#define MIDI_CONTROL 0xb0u
#define CONTROL_HOLD 64u
#define CONTROL_NOTES_OFF 123u

// The wait for the frame `frame` of the song that began at `begun`. The answer is 0 where the song has to stop
static int frame_waited(embed_u64 begun, embed_u64 frame)
{
    // a song of a day is far below 2^64 here, as the seconds and the rest go apart
    const embed_u64 due =
        begun + ((frame / SYNTH_RATE) * SECOND_NS) + (((frame % SYNTH_RATE) * SECOND_NS) / SYNTH_RATE);
    for (embed_u64 now = platform_clock_ns(); (now < due) && !music_stops(); now = platform_clock_ns())
    {
        const embed_u64 left = (due - now) / MILLISECOND_NS;
        const embed_u64 pause = (left < PAUSE_MOST) ? left : PAUSE_MOST;
        platform_paused((pause != 0ULL) ? pause : 1ULL);
    }
    return !music_stops();
}

// the event `event` of `track` to `midi`, where it is a message. The answer is 0 where the system refuses it
static int event_sent(MidiDevice *midi, MusicTrack *track, const MidiEvent *event)
{
    if ((event->status == MIDI_TEMPO) || (event->status == MIDI_METER) || (event->status == MIDI_ESCAPE))
    {
        return 1;
    }
    if (event->port != 0u)
    {
        track->other_port += 1u;
        return 1;
    }
    MidiMessage message = {.status = event->status, .first = event->first, .second = event->second};
    if (event->status == MIDI_EXCLUSIVE)
    {
        message =
            (MidiMessage){.status = MIDI_EXCLUSIVE, .bytes = track->song.bytes + event->at, .length = event->length};
    }
    return midi_device_given(midi, &message);
}

// the events of `track` to `midi`, each at its time
static embed_u32 song_sent(MidiDevice *midi, MusicTrack *track)
{
    const MidiSong *const song = &track->song;
    const embed_u64 begun = platform_clock_ns();
    int whole = 1;
    for (embed_u32 at = 0u; whole && (at < song->count) && frame_waited(begun, song->events[at].time); at += 1u)
    {
        whole = event_sent(midi, track, &song->events[at]);
    }
    if (whole)
    {
        (void)frame_waited(begun, song->end);
    }
    for (embed_u32 channel = 0u; channel < CANVAS_PARTS; channel += 1u)
    {
        const MidiMessage hold = {.status = (embed_u8)(MIDI_CONTROL | channel), .first = CONTROL_HOLD};
        const MidiMessage off = {.status = (embed_u8)(MIDI_CONTROL | channel), .first = CONTROL_NOTES_OFF};
        whole = midi_device_given(midi, &hold) && midi_device_given(midi, &off) && whole;
    }
    return whole ? PROJECT_READ : RENDER_OUTPUT_LOST;
}

embed_u32 music_sent(MusicRender *render)
{
    MusicTrack *const track =
        (MusicTrack *)g_platform_guard->persistent_buf_alloc(EMBED_SIZEOF(MusicTrack), g_game_owner);
    MidiDevice *const midi =
        (MidiDevice *)g_platform_guard->persistent_buf_alloc(EMBED_SIZEOF(MidiDevice), g_game_owner);
    embed_u32 answer = PROJECT_NO_CELL;
    if ((track != EMBED_NULL) && (midi != EMBED_NULL))
    {
        *track = (MusicTrack){.kind = TRACK_INSTRUMENT};
        answer = track_song(track, render->song);
        (void)EMBED_CALL(cellul.copy, CatenaFinitaCfg, .dst = render->refused, .src = render->song,
                         .cap = MUSIC_PATH_BYTES);
        if (answer == PROJECT_READ)
        {
            answer = midi_device_opened(midi) ? PROJECT_READ : RENDER_NO_MIDI;
        }
        if (answer == PROJECT_READ)
        {
            answer = midi_device_joined(midi, render->port, 0) ? song_sent(midi, track) : RENDER_NO_PORT;
            midi_device_closed(midi);
        }
        render->frames = track->song.end;
        render->other_port = track->other_port;
        track_ended(track);
    }
    if (track != EMBED_NULL)
    {
        g_platform_guard->buf_release(track, g_game_owner);
    }
    if (midi != EMBED_NULL)
    {
        g_platform_guard->buf_release(midi, g_game_owner);
    }
    return answer;
}

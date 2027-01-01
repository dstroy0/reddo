// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// session.c: a project that a person works on (session.h). Each change of the place, of the way or of the keys closes
// the output and opens it again. The module of each track is then at the new place with what the song set up to there.
// A setting of the mixer goes to the play as a turn, and the output stays open
#include "session.h"

#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform.h"
#include "render.h"

// the rest of the thread that feeds the ring, a small part of the ring, and the time that an output has to start
#define FEED_MS 10u
#define START_NS 5000000000ULL
// the frames of the buffer of the output under the keys, 10 ms
#define KEYED_FRAMES (SYNTH_RATE / 100u)
// the frames after the last one of the song, with which the sound of that one is over on the output
#define AFTER_FRAMES (SYNTH_RATE / 10u)

static void ring_fed(void *context)
{
    MusicSession *const session = (MusicSession *)context;
    while (EMBED_ATOMIC_LOAD(&session->stops) == 0u)
    {
        play_filled(&session->play);
        platform_paused(FEED_MS);
    }
}

// the output closed, with the place of the song that it came to
static void sound_closed(MusicSession *session)
{
    if (session->sounds == 0u)
    {
        return;
    }
    const embed_u64 place = session_place(session);
    EMBED_CALL(audio_device.closed, AudioDeviceCfg, .device = &session->device);
    if (session->feeds != 0u)
    {
        (void)EMBED_ATOMIC_EXCHANGE_32(&session->stops, 1u);
        platform_worker_joined(&session->feeder);
        session->feeds = 0u;
    }
    // the turns that the play did not take yet
    for (embed_u32 at = 0u; at < session->project.mix.channels; at += 1u)
    {
        MixChannel *const channel = &session->project.mix.channel[at];
        channel->level = session->channel[at].level;
        channel->pan = session->channel[at].pan;
        channel->muted = session->channel[at].muted;
        channel->soloed = session->channel[at].soloed;
    }
    play_ended(&session->play);
    session->place = place;
    session->sounds = 0u;
}

// The output open for what the session does now, or closed where nothing can sound. A refusal stops the song
static embed_u32 sound_opened(MusicSession *session)
{
    MusicProject *const project = &session->project;
    sound_closed(session);
    if ((session->read == 0u) || ((session->rolls == 0u) && (session->keyed == MIX_MASTER)))
    {
        return PROJECT_READ;
    }
    project_keyed(project, session->keyed);
    embed_u32 answer = project_located(project, session->place);
    project_rested(project, (session->rolls == 0u) ? 1u : 0u);
    answer = (answer == PROJECT_READ)
                 ? play_begun(&session->play, project, (session->midi.open != 0u) ? &session->midi : EMBED_NULL)
                 : answer;
    if (answer == PROJECT_READ)
    {
        project_arrived(project);
        play_filled(&session->play);
        (void)EMBED_ATOMIC_EXCHANGE_32(&session->stops, 0u);
        session->feeds =
            ((project->live == 0u) && platform_worker_started(&session->feeder, ring_fed, session)) ? 1u : 0u;
        const int fed = (project->live != 0u) || (session->feeds != 0u);
        const unsigned int opened =
            EMBED_CALL(audio_device.opened, AudioDeviceCfg, .device = &session->device, .source = play_given,
                       .context = &session->play, .frames = (project->live != 0u) ? KEYED_FRAMES : 0u);
        session->sounds = 1u;
        session->begun = platform_clock_ns();
        answer = (fed && (opened == AUDIO_READ)) ? PROJECT_READ : RENDER_NO_OUTPUT;
    }
    if (answer != PROJECT_READ)
    {
        session->rolls = 0u;
        sound_closed(session);
        play_ended(&session->play);
    }
    return answer;
}

embed_u32 session_taken(MusicSession *session, embed_u32 answer)
{
    session->place = 0ULL;
    session->read = (answer == PROJECT_READ) ? 1u : 0u;
    for (embed_u32 at = 0u; at < MIX_CHANNELS; at += 1u)
    {
        session->channel[at] = session->project.mix.channel[at];
    }
    if (answer != PROJECT_READ)
    {
        project_ended(&session->project);
    }
    return answer;
}

// the project of the session given back, with its output closed
static void project_closed(MusicSession *session)
{
    session->rolls = 0u;
    sound_closed(session);
    session->keyed = MIX_MASTER;
    if (session->read != 0u)
    {
        project_ended(&session->project);
        session->read = 0u;
    }
}

embed_u32 session_read(MusicSession *session, const char *path)
{
    project_closed(session);
    return session_taken(session, project_read(&session->project, path));
}

embed_u32 session_rolled(MusicSession *session, embed_u32 rolls)
{
    if ((session->read == 0u) || (session->rolls == rolls))
    {
        return PROJECT_READ;
    }
    sound_closed(session);
    session->rolls = rolls;
    return sound_opened(session);
}

embed_u32 session_located(MusicSession *session, embed_u64 frame)
{
    if (session->rolls != 0u)
    {
        sound_closed(session);
        session->place = frame;
        return sound_opened(session);
    }
    // a song that stands still has its place alone, and the keys go on
    session->place = frame;
    return PROJECT_READ;
}

embed_u32 session_keyed(MusicSession *session, embed_u32 channel)
{
    const int plays = (session->read != 0u) && (channel < session->project.mix.channels) &&
                      (session->project.kind[channel] == TRACK_INSTRUMENT);
    const embed_u32 keyed = plays ? channel : MIX_MASTER;
    if (keyed == session->keyed)
    {
        return PROJECT_READ;
    }
    sound_closed(session);
    session->keyed = keyed;
    if ((keyed == MIX_MASTER) && (session->midi.open != 0u))
    {
        midi_device_closed(&session->midi);
    }
    else if ((keyed != MIX_MASTER) && (session->midi.open == 0u) && midi_device_opened(&session->midi))
    {
        // a system with no keyboard yet is no refusal, as one can come later
        (void)midi_device_followed(&session->midi, "");
    }
    return sound_opened(session);
}

// a song that waits to take the place of the one on its channel
typedef struct
{
    MidiSong song;
    void *text;
} SongNext;

// a cell of the pool given back, where there is one
static void cell_given(void *cell)
{
    if (cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(cell, g_game_owner);
    }
}

// whether `channel` plays the MIDI file at `path`
static int plays_file(const MusicProject *project, embed_u32 channel, const char *path)
{
    return (project->kind[channel] == TRACK_INSTRUMENT) && (project->track[channel]->text != EMBED_NULL) &&
           (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = project->track[channel]->path, .other = path,
                       .cap = MUSIC_PATH_BYTES) != 0);
}

// each song of the file at `path` read from the bytes into its place of `next`
static embed_u32 songs_read(const MusicProject *project, const char *path, const void *bytes, embed_u32 length,
                            SongNext *next)
{
    embed_u32 answer = PROJECT_READ;
    for (embed_u32 at = 0u; (answer == PROJECT_READ) && (at < project->mix.channels); at += 1u)
    {
        if (!plays_file(project, at, path))
        {
            continue;
        }
        next[at].text = g_platform_guard->persistent_buf_alloc((embed_word)length + 1u, g_game_owner);
        if (next[at].text == EMBED_NULL)
        {
            return PROJECT_NO_CELL;
        }
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = next[at].text, .src = bytes, .bytes = length);
        answer = track_song_read(&next[at].song, next[at].text, length);
    }
    return answer;
}

embed_u32 session_song_given(MusicSession *session, embed_u32 channel, const void *bytes, embed_u32 length)
{
    MusicProject *const project = &session->project;
    if ((session->read == 0u) || (channel >= project->mix.channels) || (project->kind[channel] != TRACK_INSTRUMENT) ||
        (project->track[channel]->text == EMBED_NULL))
    {
        return PROJECT_SONG;
    }
    SongNext *const next = (SongNext *)g_platform_guard->temporary_buf_alloc(
        (embed_word)project->mix.channels * EMBED_SIZEOF(SongNext), g_game_owner);
    if (next == EMBED_NULL)
    {
        return PROJECT_NO_CELL;
    }
    EMBED_CALL(memor.set, MemoriaCfg, .dst = next, .val = 0,
               .bytes = (embed_word)project->mix.channels * EMBED_SIZEOF(SongNext));
    embed_u32 answer = songs_read(project, project->track[channel]->path, bytes, length, next);
    const int whole = answer == PROJECT_READ;
    const embed_u32 sounds = session->sounds;
    if (whole)
    {
        sound_closed(session);
    }
    for (embed_u32 at = 0u; at < project->mix.channels; at += 1u)
    {
        MusicTrack *const track = project->track[at];
        if (whole && (next[at].text != EMBED_NULL))
        {
            const SongNext old = {.song = track->song, .text = track->text};
            track->song = next[at].song;
            track->text = next[at].text;
            next[at] = old;
        }
        cell_given(next[at].song.events);
        cell_given(next[at].text);
    }
    g_platform_guard->buf_release(next, g_game_owner);
    return (whole && (sounds != 0u)) ? sound_opened(session) : answer;
}

// the setting `what` of `channel`, as the session has it, to the play. A full play leaves it owed
static void turn_given(MusicSession *session, embed_u32 what, embed_u32 channel)
{
    const MixChannel *const own = &session->channel[channel];
    // the two switches are 0 or 1
    const embed_i32 value[] = {own->level, own->pan, (embed_i32)own->muted, (embed_i32)own->soloed};
    const PlayTurn turn = {.what = what, .channel = channel, .value = value[what]};
    const embed_u32 bit = 1u << what;
    session->owed[channel] &= ~bit;
    if (session->sounds == 0u)
    {
        play_turn_put(&session->project, &turn);
    }
    else if (!play_turned(&session->play, &turn))
    {
        session->owed[channel] |= bit;
    }
}

void session_turned(MusicSession *session, embed_u32 what, embed_u32 channel, embed_i32 value)
{
    MixChannel *const own = &session->channel[channel];
    own->level = (what == PLAY_TURN_LEVEL) ? value : own->level;
    own->pan = (what == PLAY_TURN_PAN) ? value : own->pan;
    // the two switches are 0 or 1
    own->muted = (what == PLAY_TURN_MUTE) ? (embed_u32)value : own->muted;
    own->soloed = (what == PLAY_TURN_SOLO) ? (embed_u32)value : own->soloed;
    turn_given(session, what, channel);
}

int session_struck(MusicSession *session, embed_u32 status, embed_u32 first, embed_u32 second)
{
    // the bytes of a message are below 256
    const PlayTurn turn = {
        .what = PLAY_TURN_KEY, .channel = status, .value = (embed_i32)first, .second = (embed_i32)second};
    return (session->keyed != MIX_MASTER) && (session->sounds != 0u) && play_turned(&session->play, &turn);
}

embed_u64 session_place(const MusicSession *session)
{
    const embed_u64 given =
        ((session->sounds != 0u) && (session->rolls != 0u)) ? EMBED_ATOMIC_LOAD(&session->device.given) : 0u;
    return session->place + given;
}

embed_u32 session_watched(MusicSession *session)
{
    if (session->sounds == 0u)
    {
        return PROJECT_READ;
    }
    if (session->midi.open != 0u)
    {
        midi_device_watched(&session->midi);
    }
    for (embed_u32 at = 0u; at < session->project.mix.channels; at += 1u)
    {
        for (embed_u32 what = PLAY_TURN_LEVEL; (session->owed[at] != 0u) && (what <= PLAY_TURN_SOLO); what += 1u)
        {
            if ((session->owed[at] & (1u << what)) != 0u)
            {
                turn_given(session, what, at);
            }
        }
    }
    const int over = EMBED_ATOMIC_LOAD(&session->play.after) >= AFTER_FRAMES;
    const int silent =
        (EMBED_ATOMIC_LOAD(&session->device.playing) == 0u) && ((platform_clock_ns() - session->begun) > START_NS);
    if (!over && !silent)
    {
        return PROJECT_READ;
    }
    const embed_u32 answer = silent ? RENDER_NO_OUTPUT : session->play.answer;
    session->rolls = 0u;
    session->keyed = silent ? MIX_MASTER : session->keyed;
    sound_closed(session);
    return answer;
}

void session_ended(MusicSession *session)
{
    project_closed(session);
    if (session->midi.open != 0u)
    {
        midi_device_closed(&session->midi);
    }
}

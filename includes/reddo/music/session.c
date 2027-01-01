// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// session.c: a project that a person works on (session.h). Each change of the place, of the way or of the keys closes
// the output and opens it again. The module of each track is then at the new place with what the song set up to there.
// A setting of the mixer goes to the play as a turn, and the output stays open
#include "session.h"

#include "base/job_ring/job_ring.h"
#include "base/job_ring/job_workers.h"
#include "cellularum_laboro/cellularum_laboro.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform.h"
#include "render.h"

// the rest of the job that feeds the ring, a small part of the ring, and the time that an output has to start
#define FEED_MS 10u
#define START_NS 5000000000ULL
// the shortest cycle, 100 ms
#define CYCLE_LEAST (SYNTH_RATE / 10u)
// the frames of the pause that ends the keys with no record, 30 seconds as in Cubase
#define LATE_PAUSE (30ULL * SYNTH_RATE)
// the frames of the buffer of the output under the keys, 10 ms
#define KEYED_FRAMES (SYNTH_RATE / 100u)
// the frames after the last one of the song, with which the sound of that one is over on the output
#define AFTER_FRAMES (SYNTH_RATE / 10u)

// the places of the ring of the feeder, as a power of two
#define FEED_JOBS_SHIFT 1u

static int ring_fed(void *job)
{
    MusicSession *const session = (MusicSession *)job;
    while (EMBED_ATOMIC_LOAD(&session->stops) == 0u)
    {
        play_filled(&session->play);
        platform_paused(FEED_MS);
    }
    return 1;
}

static EmbedTicketRingSlot s_feed_jobs[1u << FEED_JOBS_SHIFT];
static JobWorkers s_feeders = JOB_WORKERS_INIT(ring_fed, s_feed_jobs, FEED_JOBS_SHIFT);

// a cell of the pool given back, where there is one
static void cell_given(void *cell)
{
    if (cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(cell, g_game_owner);
    }
}

// `next` given back, with the song in it
static void song_released(TrackSong *next)
{
    cell_given(next->song.events);
    cell_given(next->text);
    cell_given(next);
}

// The songs that the play took given back, in their order. Where `closed` is 1, no play goes on, and each other song
// goes into its track here
static void songs_settled(MusicSession *session, int closed)
{
    while ((session->given != EMBED_NULL) && (closed || (EMBED_ATOMIC_LOAD(&session->given->taken) != 0u)))
    {
        TrackSong *const next = session->given;
        if (EMBED_ATOMIC_LOAD(&next->taken) == 0u)
        {
            track_song_put(session->project.track[next->channel], next);
        }
        session->given = next->after;
        song_released(next);
    }
}

// The frame of the song up to which the output that is open now played. The keys of a song that stands still have their
// distances, and thus it goes on there too
static embed_u64 heard_to(const MusicSession *session)
{
    const embed_u64 given = EMBED_ATOMIC_LOAD(&session->device.given);
    return session->place + ((given > session->lead) ? (given - session->lead) : 0ULL);
}

// a take ended at the frame `end`. A later key with no record is none of those before it
static void take_closed(MusicSession *session, embed_u64 end)
{
    KeyRange *const take = &session->take;
    session->records = 0u;
    // the last key can be ahead of the frames that the output told of
    take->end = (end > take->end) ? end : take->end;
    take->end = (take->end < session->take_most) ? take->end : session->take_most;
    // a song that stopped before the place of the punch has no take
    take->to = (take->end > take->start) ? key_log_count(&session->log) : take->from;
    session->late_open = 0u;
}

// the range of the keys with no record, ready for one at `frame`. Another output begins it anew, and so does a pause
// while the song stands still
static void late_begun(MusicSession *session, embed_u64 frame)
{
    const int pause = (session->rolls == 0u) && (frame > (session->late.end + LATE_PAUSE));
    if ((session->late_open != session->opens) || pause)
    {
        session->late.from = key_log_count(&session->log);
    }
    session->late_open = session->opens;
    session->late_turns = session->turns;
    session->late.end = frame;
}

// The keys that the play took into the log. A take ends where the log takes no more
static void keys_taken(MusicSession *session)
{
    TakeKey key;
    while (play_heard(&session->play, &key))
    {
        const int early = key.frame < session->lead;
        key.early = early ? 1u : 0u;
        key.frame = session->place + (early ? 0ULL : (key.frame - session->lead));
        const int late = session->records == 0u;
        if (late)
        {
            late_begun(session, key.frame);
        }
        if (!key_log_put(&session->log, &key) && !late)
        {
            take_closed(session, key.frame);
        }
        session->late.to = late ? key_log_count(&session->log) : session->late.to;
        session->take.end =
            ((session->records != 0u) && (key.frame > session->take.end)) ? key.frame : session->take.end;
    }
    if (!key_log_settled(&session->log) && (session->records != 0u))
    {
        take_closed(session, heard_to(session));
    }
}

// a take ended at the place of the song, after the keys of the play are in it
static void take_over(MusicSession *session)
{
    if (session->records != 0u)
    {
        take_closed(session, (session->sounds != 0u) ? heard_to(session) : session->heard);
    }
}

// the end of the keys with no record, where the output that is open now has them
static void late_ended(MusicSession *session)
{
    if ((session->records == 0u) && (session->late_open == session->opens))
    {
        const embed_u64 end = heard_to(session);
        session->late.end = (end > session->late.end) ? end : session->late.end;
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
    const embed_u64 heard = heard_to(session);
    EMBED_CALL(audio_device.closed, AudioDeviceCfg, .device = &session->device);
    if (session->feeds != 0u)
    {
        (void)EMBED_ATOMIC_EXCHANGE_32(&session->stops, 1u);
        job_workers_waited(&s_feeders, session->feeder);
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
    songs_settled(session, 1);
    keys_taken(session);
    late_ended(session);
    play_ended(&session->play);
    session->heard = heard;
    session->turns = (MusicCycle){0};
    session->lead = 0ULL;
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
    const embed_u32 bars = ((session->rolls != 0u) && (project->live != 0u)) ? session->bars : 0u;
    session->bars = 0u;
    project_rested(project, ((session->rolls == 0u) || (bars != 0u)) ? 1u : 0u);
    answer = (answer == PROJECT_READ)
                 ? play_begun(&session->play, project, (session->midi.open != 0u) ? &session->midi : EMBED_NULL)
                 : answer;
    if ((answer == PROJECT_READ) && (session->rolls != 0u))
    {
        click_begun(&session->play.click, &session->time, session->place, bars);
        session->play.click.sounds = session->clicks;
        session->turns = (session->place < session->cycle.to) ? session->cycle : (MusicCycle){0};
        click_cycled(&session->play.click, &session->turns);
        session->lead = session->play.click.lead;
    }
    if (answer == PROJECT_READ)
    {
        project_cycled(project, &session->turns);
        project_arrived(project);
        play_filled(&session->play);
        (void)EMBED_ATOMIC_EXCHANGE_32(&session->stops, 0u);
        session->feeds = ((project->live == 0u) && (job_workers_started(&s_feeders, 1u) != 0u)) ? 1u : 0u;
        if (session->feeds != 0u)
        {
            session->feeder = job_workers_push(&s_feeders, session);
        }
        const int fed = (project->live != 0u) || (session->feeds != 0u);
        const unsigned int opened =
            EMBED_CALL(audio_device.opened, AudioDeviceCfg, .device = &session->device, .source = play_given,
                       .context = &session->play, .frames = (project->live != 0u) ? KEYED_FRAMES : 0u);
        session->sounds = 1u;
        session->opens += 1u;
        session->begun = platform_clock_ns();
        answer = (fed && (opened == AUDIO_READ)) ? PROJECT_READ : RENDER_NO_OUTPUT;
    }
    if (answer != PROJECT_READ)
    {
        session->rolls = 0u;
        sound_closed(session);
        take_over(session);
        play_ended(&session->play);
    }
    return answer;
}

// the tempos and the time signatures of the first instrument of the session
static void time_taken(MusicSession *session)
{
    embed_u32 at = 1u;
    while ((at < MIX_CHANNELS) && (session->song[at].bytes == EMBED_NULL))
    {
        at += 1u;
    }
    const MidiSong *const song = (at < MIX_CHANNELS) ? &session->song[at] : EMBED_NULL;
    session->time.tempos = tempos_read(song, session->time.tempo);
    session->time.meters = meters_read(song, session->time.meter);
}

embed_u32 session_taken(MusicSession *session, embed_u32 answer)
{
    session->place = 0ULL;
    session->read = (answer == PROJECT_READ) ? 1u : 0u;
    for (embed_u32 at = 0u; at < MIX_CHANNELS; at += 1u)
    {
        session->channel[at] = session->project.mix.channel[at];
        session->song[at] = (MidiSong){0};
        if ((session->read != 0u) && (session->project.kind[at] == TRACK_INSTRUMENT))
        {
            session->song[at] = session->project.track[at]->song;
        }
    }
    time_taken(session);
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
    session->records = 0u;
    session->take = (KeyRange){0};
    session->late = (KeyRange){0};
    session->late_open = 0u;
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
    if (rolls == 0u)
    {
        take_over(session);
    }
    session->rolls = rolls;
    return sound_opened(session);
}

void session_clicked(MusicSession *session, embed_u32 clicks)
{
    session->clicks = clicks;
    // the two values are 0 and 1
    const PlayTurn turn = {.what = PLAY_TURN_CLICK, .value = (embed_i32)clicks};
    session->click_owed =
        ((session->sounds != 0u) && (session->rolls != 0u) && !play_turned(&session->play, &turn)) ? 1u : 0u;
}

void session_counted(MusicSession *session, embed_u32 bars)
{
    session->bars = bars;
}

int session_recorded(MusicSession *session, embed_u32 records)
{
    const int can = (session->sounds != 0u) && (session->rolls != 0u) && (session->keyed != MIX_MASTER) &&
                    (session->log.open != 0u);
    if (session->sounds != 0u)
    {
        keys_taken(session);
    }
    take_over(session);
    if ((records != 0u) && can)
    {
        session->take = (KeyRange){.from = key_log_count(&session->log), .start = session->punch_in};
        session->take_most = (session->punch_out > heard_to(session)) ? session->punch_out : ~0ULL;
        session->take_turns = session->turns;
    }
    session->records = ((records != 0u) && can) ? 1u : 0u;
    return can || (records == 0u);
}

embed_u32 session_cycled(MusicSession *session, const MusicCycle *cycle)
{
    const int goes = cycle->to >= (cycle->from + CYCLE_LEAST);
    const MusicCycle next = goes ? *cycle : (MusicCycle){0};
    if ((next.from == session->cycle.from) && (next.to == session->cycle.to))
    {
        return PROJECT_READ;
    }
    session->cycle = next;
    // the tracks have the cycle of a play from its start on
    return (session->rolls != 0u) ? session_located(session, session_place(session)) : PROJECT_READ;
}

void session_punched(MusicSession *session, embed_u64 from, embed_u64 to)
{
    session->punch_in = from;
    session->punch_out = to;
}

int session_remembered(MusicSession *session)
{
    if (session->sounds != 0u)
    {
        keys_taken(session);
        late_ended(session);
    }
    // no output has the number 0, and thus the next key begins anew
    session->late_open = 0u;
    return session->late.to > session->late.from;
}

embed_u32 session_located(MusicSession *session, embed_u64 frame)
{
    if (session->rolls != 0u)
    {
        sound_closed(session);
        take_over(session);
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
    take_over(session);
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

// whether the instrument on `channel` plays the MIDI file at `path`
static int plays_file(const MusicSession *session, embed_u32 channel, const char *path)
{
    return (session->song[channel].bytes != EMBED_NULL) &&
           (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = session->project.track[channel]->path, .other = path,
                       .cap = MUSIC_PATH_BYTES) != 0);
}

// a song of `length` bytes at `bytes` for `channel`, in cells of its own, or EMBED_NULL with the answer of the read
static TrackSong *song_made(embed_u32 channel, const void *bytes, embed_u32 length, embed_u32 *answer_out)
{
    TrackSong *const next = (TrackSong *)g_platform_guard->persistent_buf_alloc(EMBED_SIZEOF(TrackSong), g_game_owner);
    *answer_out = PROJECT_NO_CELL;
    if (next == EMBED_NULL)
    {
        return EMBED_NULL;
    }
    *next = (TrackSong){.channel = channel};
    next->text = g_platform_guard->persistent_buf_alloc((embed_word)length + 1u, g_game_owner);
    if (next->text != EMBED_NULL)
    {
        EMBED_CALL(memor.cpy, MemoriaCfg, .dst = next->text, .src = bytes, .bytes = length);
        *answer_out = track_song_read(&next->song, next->text, length);
    }
    if (*answer_out != PROJECT_READ)
    {
        song_released(next);
        return EMBED_NULL;
    }
    return next;
}

embed_u32 session_song_given(MusicSession *session, embed_u32 channel, const void *bytes, embed_u32 length)
{
    if ((session->read == 0u) || (channel >= session->project.mix.channels) ||
        (session->song[channel].bytes == EMBED_NULL))
    {
        return PROJECT_SONG;
    }
    const char *const path = session->project.track[channel]->path;
    TrackSong *first = EMBED_NULL;
    TrackSong **last = &first;
    embed_u32 answer = PROJECT_READ;
    for (embed_u32 at = 0u; (answer == PROJECT_READ) && (at < session->project.mix.channels); at += 1u)
    {
        if (plays_file(session, at, path))
        {
            *last = song_made(at, bytes, length, &answer);
            last = (*last != EMBED_NULL) ? &(*last)->after : last;
        }
    }
    while ((answer != PROJECT_READ) && (first != EMBED_NULL))
    {
        TrackSong *const refused = first;
        first = refused->after;
        song_released(refused);
    }
    if (answer != PROJECT_READ)
    {
        return answer;
    }
    songs_settled(session, 0);
    last = &session->given;
    while (*last != EMBED_NULL)
    {
        last = &(*last)->after;
    }
    *last = first;
    int fits = session->sounds != 0u;
    for (TrackSong *next = first; next != EMBED_NULL; next = next->after)
    {
        // the play has the song from the turn on, and thus the copy comes first
        session->song[next->channel] = next->song;
        const PlayTurn turn = {.what = PLAY_TURN_SONG, .channel = next->channel, .song = next};
        fits = fits && play_turned(&session->play, &turn);
    }
    time_taken(session);
    if (fits)
    {
        return PROJECT_READ;
    }
    // a play with too many turns starts again, and its close puts the songs in
    if (session->sounds != 0u)
    {
        sound_closed(session);
        return sound_opened(session);
    }
    songs_settled(session, 1);
    return PROJECT_READ;
}

embed_u64 session_end(const MusicSession *session)
{
    embed_u64 end = 0ULL;
    for (embed_u32 at = 1u; at < session->project.mix.channels; at += 1u)
    {
        const MusicTrack *const track = session->project.track[at];
        const int sings = session->song[at].bytes != EMBED_NULL;
        const embed_u64 own = sings ? session->song[at].end : ((track != EMBED_NULL) ? track_end(track) : 0ULL);
        end = (own > end) ? own : end;
    }
    return end;
}

// the setting `what` of `channel`, as the session has it, to the play. A full play leaves it owed
static void turn_given(MusicSession *session, embed_u32 what, embed_u32 channel)
{
    const MixChannel *const own = &session->channel[channel];
    // the two switches are 0 or 1
    const embed_i32 value[] = {own->level, own->pan, (embed_i32)own->muted, (embed_i32)own->soloed};
    const PlayTurn turn = {
        .what = what, .channel = channel, .value = (what <= PLAY_TURN_SOLO) ? value[what] : value[PLAY_TURN_LEVEL]};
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
    const PlayTurn turn = {.what = PLAY_TURN_KEY,
                           .channel = status,
                           .value = (embed_i32)first,
                           .second = (embed_i32)second,
                           .ms = take_clock_ms()};
    return (session->keyed != MIX_MASTER) && (session->sounds != 0u) && play_turned(&session->play, &turn);
}

embed_u64 session_place(const MusicSession *session)
{
    return ((session->sounds != 0u) && (session->rolls != 0u)) ? cycle_frame(&session->turns, heard_to(session))
                                                               : session->place;
}

embed_u32 session_watched(MusicSession *session)
{
    if (session->sounds == 0u)
    {
        return PROJECT_READ;
    }
    songs_settled(session, 0);
    keys_taken(session);
    if ((session->records != 0u) && (heard_to(session) >= session->take_most))
    {
        take_over(session);
    }
    if (session->midi.open != 0u)
    {
        midi_device_watched(&session->midi);
    }
    if (session->click_owed != 0u)
    {
        session_clicked(session, session->clicks);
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
    take_over(session);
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

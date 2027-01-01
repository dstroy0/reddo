// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// play.c: the play of a project (play.h). The ring has the samples of the render, and thus a play and a render have the
// same sound. An output of 16 bits gets each sample with a noise below its last bit there. Without the noise, a quiet
// tail would turn into steps that a person hears
#include "play.h"

#include "memoria_operor/memoria_operor.h"
#include "platform/platform.h"

#define PLAY_FRAME_BYTES (MIX_SIDES * EMBED_SIZEOF(embed_i32))
// the bits of a sample below those of the output, and the largest sample there
#define PLAY_FINER_BITS 8u
#define PLAY_FINER_MASK 0xffu
#define PLAY_TOP 32767
// the largest sample of 24 bits, and the bits below it in a wide sample
#define PLAY_WIDE_TOP 0x7fffff
#define PLAY_WIDE_FINER 8
// the noise never has the state 0, where it would stay
#define PLAY_NOISE 0x2545f491u
// the wait for a free segment, which is a small part of the ring, or for the end of a live play. Then the milliseconds
// that an output has to start
#define PLAY_WAIT_MS 10u
// the frames of the buffer of the output under a live instrument, 10 ms
#define PLAY_LIVE_BUFFER (SYNTH_RATE / 100u)
#define PLAY_START_MS 5000u
#define PLAY_SECOND_NS 1000000000ULL
// the frames past the last one after which that one is over on the output. They are twice the buffer of an output
#define PLAY_AFTER_FRAMES (SYNTH_RATE / 10u)

// a cell of the pool starts at a multiple of that, and a type with a larger one faults there on x86
EMBED_STATIC_ASSERT(EMBED_ALIGNOF(MusicPlay) <= MMGR_CARCER_ALIGN, "a play is in a cell of the pool");

embed_u32 play_begun(MusicPlay *play, MusicProject *project, MidiDevice *midi)
{
    const int live = project->live != 0u;
    const embed_word segments = live ? 1u : PLAY_SEGMENTS;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = play, .val = 0, .bytes = EMBED_SIZEOF(*play));
    play->project = project;
    play->midi = midi;
    play->frames = live ? PLAY_LIVE_FRAMES : PLAY_FRAMES;
    play->noise = PLAY_NOISE;
    play->cells =
        (embed_u8 *)g_platform_guard->persistent_buf_alloc(segments * play->frames * PLAY_FRAME_BYTES, g_game_owner);
    const embed_bool ready =
        (play->cells != EMBED_NULL) &&
        EMBED_CALL(anularis.init, AnularisCfg, .ring = &play->ring, .buf = play->cells,
                   .capacity = segments * play->frames * PLAY_FRAME_BYTES, .segment_count = segments);
    const embed_bool turns = EMBED_CALL(anularis.init, AnularisCfg, .ring = &play->turns, .buf = (embed_u8 *)play->turn,
                                        .capacity = EMBED_SIZEOF(play->turn), .segment_count = PLAY_TURNS,
                                        .segment_bytes = EMBED_SIZEOF(PlayTurn));
    const embed_bool keys = EMBED_CALL(anularis.init, AnularisCfg, .ring = &play->keys, .buf = (embed_u8 *)play->key,
                                       .capacity = EMBED_SIZEOF(play->key), .segment_count = PLAY_KEYS,
                                       .segment_bytes = EMBED_SIZEOF(TakeKey));
    play->answer = (ready && turns && keys) ? project_started(project) : PROJECT_NO_CELL;
    return play->answer;
}

int play_turned(MusicPlay *play, const PlayTurn *turn)
{
    embed_word place = 0u;
    if (!EMBED_CALL(anularis.seg_next, AnularisCfg, .ring = &play->turns, .out_index = &place))
    {
        return 0;
    }
    play->turn[place] = *turn;
    EMBED_CALL(anularis.seg_publish, AnularisCfg, .ring = &play->turns);
    return 1;
}

int play_heard(MusicPlay *play, TakeKey *key_out)
{
    embed_word place = 0u;
    if (!EMBED_CALL(anularis.seg_front, AnularisCfg, .ring = &play->keys, .out_index = &place))
    {
        return 0;
    }
    *key_out = play->key[place];
    EMBED_CALL(anularis.seg_release, AnularisCfg, .ring = &play->keys);
    return 1;
}

// the message of a key that goes into the project now, for the thread that looks at them
static void key_kept(MusicPlay *play, embed_u32 ms, embed_u8 status, embed_u8 first, embed_u8 second)
{
    embed_word place = 0u;
    if (!EMBED_CALL(anularis.seg_next, AnularisCfg, .ring = &play->keys, .out_index = &place))
    {
        (void)EMBED_ATOMIC_ADD_32(&play->missed, 1u);
        return;
    }
    play->key[place] = (TakeKey){.frame = play->made, .ms = ms, .status = status, .first = first, .second = second};
    EMBED_CALL(anularis.seg_publish, AnularisCfg, .ring = &play->keys);
}

void play_turn_put(MusicProject *project, const PlayTurn *turn)
{
    if (turn->what == PLAY_TURN_KEY)
    {
        // a status and a data byte are below 256
        const MidiMessage message = {
            .status = (embed_u8)turn->channel, .first = (embed_u8)turn->value, .second = (embed_u8)turn->second};
        project_message(project, &message);
        return;
    }
    if (turn->what == PLAY_TURN_SONG)
    {
        track_song_put(project->track[turn->channel], turn->song);
        (void)EMBED_ATOMIC_EXCHANGE_32(&turn->song->taken, 1u);
        return;
    }
    MixChannel *const channel = &project->mix.channel[turn->channel];
    switch (turn->what)
    {
    case PLAY_TURN_LEVEL:
        channel->level = turn->value;
        break;
    case PLAY_TURN_PAN:
        channel->pan = turn->value;
        break;
    case PLAY_TURN_MUTE:
        channel->muted = (embed_u32)turn->value;
        break;
    default:
        channel->soloed = (embed_u32)turn->value;
        break;
    }
}

// the turns and the messages that arrived into the project
static void messages_taken(MusicPlay *play)
{
    embed_word place = 0u;
    while (EMBED_CALL(anularis.seg_front, AnularisCfg, .ring = &play->turns, .out_index = &place))
    {
        const PlayTurn *const turn = &play->turn[place];
        if (turn->what == PLAY_TURN_CLICK)
        {
            play->click.sounds = (embed_u32)turn->value;
        }
        else
        {
            play_turn_put(play->project, turn);
        }
        if (turn->what == PLAY_TURN_KEY)
        {
            // a status and a data byte are below 256
            key_kept(play, turn->ms, (embed_u8)turn->channel, (embed_u8)turn->value, (embed_u8)turn->second);
        }
        EMBED_CALL(anularis.seg_release, AnularisCfg, .ring = &play->turns);
    }
    MidiMessage message;
    while ((play->midi != EMBED_NULL) && midi_device_taken(play->midi, &message))
    {
        project_message(play->project, &message);
        if ((play->project->keyed != MIX_MASTER) && (message.status < MIDI_EXCLUSIVE))
        {
            key_kept(play, take_clock_ms(), message.status, message.first, message.second);
        }
    }
}

// the next `count` frames of the project into `frames`, with the time that they took. The answer is 0 where it refuses
static int project_taken(MusicPlay *play, embed_i32 *frames, embed_u32 count)
{
    const embed_u64 begun = platform_clock_ns();
    play->answer = project_played(play->project, frames, count);
    const embed_u64 took = platform_clock_ns() - begun;
    play->busy += took;
    play->longest = (took > play->longest) ? took : play->longest;
    play->made += (play->answer == PROJECT_READ) ? count : 0u;
    return play->answer == PROJECT_READ;
}

void play_filled(MusicPlay *play)
{
    embed_word segment = 0u;
    while ((play->project->live == 0u) && (EMBED_ATOMIC_LOAD(&play->ended) == 0u) &&
           EMBED_CALL(anularis.seg_next, AnularisCfg, .ring = &play->ring, .out_index = &segment))
    {
        // a segment starts at a multiple of its size in a cell of the pool, and thus a sample fits there
        embed_i32 *const frames =
            (embed_i32 *)(void *)EMBED_CALL(anularis.seg_at, AnularisCfg, .ring = &play->ring, .index = segment);
        messages_taken(play);
        // a turn can bring another song, with another end
        const embed_u64 end = project_end(play->project);
        int last = !project_taken(play, frames, play->frames);
        if (!last)
        {
            // the click is no sound of the project, and its end does not wait for it
            const int silent = mix_peak(frames, (embed_u64)play->frames * MIX_SIDES) < PROJECT_QUIET_PEAK;
            click_played(&play->click, frames, play->made - play->frames, play->frames);
            EMBED_CALL(anularis.seg_publish, AnularisCfg, .ring = &play->ring);
            play->quiet = (silent && (play->made > end)) ? (play->quiet + play->frames) : 0ULL;
            // a song that goes around has no end
            last = (play->click.turn == 0ULL) &&
                   ((play->quiet >= PROJECT_QUIET_FRAMES) || (play->made >= (end + PROJECT_TAIL_FRAMES)));
        }
        if (last)
        {
            (void)EMBED_ATOMIC_EXCHANGE_32(&play->ended, 1u);
        }
    }
}

// The next number of the noise of `play`, which goes through each number of 32 bits but 0. The shifts are those of
// Marsaglia's xorshift
static embed_u32 noise_next(MusicPlay *play)
{
    play->noise ^= play->noise << 13u;
    play->noise ^= play->noise >> 17u;
    play->noise ^= play->noise << 5u;
    return play->noise;
}

// The sample `value` of 24 bits in the 16 bits of the output. The noise is the difference of two even ones, which takes
// the error of the last bit apart from the sound. A silent sample stays silent
static embed_i16 sample_given(MusicPlay *play, embed_i32 value)
{
    if (value == 0)
    {
        return 0;
    }
    const embed_u32 noise = noise_next(play);
    const embed_i32 first = (embed_i32)(noise & PLAY_FINER_MASK);
    const embed_i32 second = (embed_i32)((noise >> 16u) & PLAY_FINER_MASK);
    const embed_i32 half = 1 << (PLAY_FINER_BITS - 1u);
    const embed_i32 near = (embed_i32)(((embed_i64)value + first - second + half) >> PLAY_FINER_BITS);
    const int past = (near > PLAY_TOP) || (near < (-PLAY_TOP - 1));
    play->clipped += past ? 1ULL : 0ULL;
    // the two bounds are those of 16 bits
    return (embed_i16)(past ? ((near > 0) ? PLAY_TOP : (-PLAY_TOP - 1)) : near);
}

// the sample `value` of 24 bits at the top of the 32 bits of the output, which loses nothing of it
static embed_i32 wide_given(MusicPlay *play, embed_i32 value)
{
    const int past = (value > PLAY_WIDE_TOP) || (value < (-PLAY_WIDE_TOP - 1));
    play->clipped += past ? 1ULL : 0ULL;
    return (past ? ((value > 0) ? PLAY_WIDE_TOP : (-PLAY_WIDE_TOP - 1)) : value) * (1 << PLAY_WIDE_FINER);
}

// the `count` frames at `frames` into `out` after the `done` ones there
static void frames_given(MusicPlay *play, void *out, unsigned int done, const embed_i32 *frames, unsigned int count,
                         unsigned int bits)
{
    embed_i32 *const wide = (embed_i32 *)out + ((embed_u64)done * MIX_SIDES);
    for (unsigned int at = 0u; (bits == AUDIO_WIDE_BITS) && (at < (count * MIX_SIDES)); at += 1u)
    {
        wide[at] = wide_given(play, frames[at]);
    }
    embed_i16 *const narrow = (embed_i16 *)out + ((embed_u64)done * MIX_SIDES);
    for (unsigned int at = 0u; (bits != AUDIO_WIDE_BITS) && (at < (count * MIX_SIDES)); at += 1u)
    {
        narrow[at] = sample_given(play, frames[at]);
    }
}

// silence into `out` after the `done` frames there, up to the frame `count`
static void silence_given(void *out, unsigned int done, unsigned int count, unsigned int bits)
{
    const embed_u64 frame = (embed_u64)MIX_SIDES * bits / 8ULL;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = (embed_u8 *)out + (done * frame), .val = 0,
               .bytes = (count - done) * frame);
}

// play_given for a live play. A project that refuses ends the play
static void live_given(MusicPlay *play, void *out, unsigned int count, unsigned int bits)
{
    // a cell of the pool starts at a multiple of 8, and thus a sample fits there
    embed_i32 *const frames = (embed_i32 *)(void *)play->cells;
    unsigned int done = 0u;
    while ((done < count) && (EMBED_ATOMIC_LOAD(&play->ended) == 0u))
    {
        const embed_u64 left = (play->click.lead > play->made) ? (play->click.lead - play->made) : PLAY_LIVE_FRAMES;
        unsigned int run = ((count - done) < PLAY_LIVE_FRAMES) ? (count - done) : PLAY_LIVE_FRAMES;
        // the song starts at the frame after the last one of the count
        run = (left < run) ? (unsigned int)left : run;
        if ((play->click.lead != 0ULL) && (play->click.lead == play->made))
        {
            project_rested(play->project, 0u);
        }
        messages_taken(play);
        if (!project_taken(play, frames, run))
        {
            (void)EMBED_ATOMIC_EXCHANGE_32(&play->ended, 1u);
            break;
        }
        click_played(&play->click, frames, play->made - run, run);
        frames_given(play, out, done, frames, run, bits);
        done += run;
    }
    silence_given(out, done, count, bits);
    (void)EMBED_ATOMIC_ADD_32(&play->after, count - done);
}

void play_given(void *context, void *out, unsigned int count, unsigned int bits)
{
    MusicPlay *const play = (MusicPlay *)context;
    if (play->project->live != 0u)
    {
        live_given(play, out, count, bits);
        return;
    }
    for (unsigned int done = 0u; done < count;)
    {
        // the word goes first. Where it is 1, the ring below has each segment up to the last one
        const int ended = EMBED_ATOMIC_LOAD(&play->ended) != 0u;
        embed_word segment = 0u;
        if (!EMBED_CALL(anularis.seg_front, AnularisCfg, .ring = &play->ring, .out_index = &segment))
        {
            const unsigned int left = count - done;
            silence_given(out, done, count, bits);
            play->gaps += ended ? 0u : left;
            (void)EMBED_ATOMIC_ADD_32(&play->after, ended ? left : 0u);
            return;
        }
        const embed_i32 *const frames = (const embed_i32 *)(const void *)EMBED_CALL(
                                            anularis.seg_at, AnularisCfg, .ring = &play->ring, .index = segment) +
                                        ((embed_u64)play->taken * MIX_SIDES);
        const unsigned int held = play->frames - play->taken;
        const unsigned int run = ((count - done) < held) ? (count - done) : held;
        frames_given(play, out, done, frames, run, bits);
        done += run;
        play->taken += run;
        if (play->taken == play->frames)
        {
            play->taken = 0u;
            EMBED_CALL(anularis.seg_release, AnularisCfg, .ring = &play->ring);
        }
    }
}

void play_ended(MusicPlay *play)
{
    if (play->cells != EMBED_NULL)
    {
        g_platform_guard->buf_release(play->cells, g_game_owner);
        play->cells = EMBED_NULL;
    }
}

// The play `play` on `device` up to its last frame, or to music_stopped. The answer is that of the play, or the way
// that the output failed
static embed_u32 device_fed(MusicPlay *play, AudioDevice *device)
{
    embed_u32 waited = 0u;
    int heard = 0;
    while ((EMBED_ATOMIC_LOAD(&play->after) < PLAY_AFTER_FRAMES) && !music_stops())
    {
        play_filled(play);
        if (play->midi != EMBED_NULL)
        {
            midi_device_watched(play->midi);
        }
        platform_paused(PLAY_WAIT_MS);
        const int plays = EMBED_ATOMIC_LOAD(&device->playing) != 0u;
        waited += PLAY_WAIT_MS;
        if (!plays && (heard || (waited >= PLAY_START_MS)))
        {
            return heard ? RENDER_OUTPUT_LOST : RENDER_NO_OUTPUT;
        }
        heard = heard || plays;
    }
    return play->answer;
}

// The time `took` as the percent of the length of `frames` frames, a part of one as a whole one. No frame has no length
static embed_u32 load_of(embed_u64 took, embed_u64 frames)
{
    const embed_u64 length = frames * PLAY_SECOND_NS / SYNTH_RATE;
    // a play of a year and a load of a million percent both stay inside 64 and 32 bits
    return (length != 0ULL) ? (embed_u32)((((took / 1000ULL) * 100ULL) + (length / 1000ULL)) / (length / 1000ULL)) : 0u;
}

// `midi` open and joined to the port of `render`, or to each port for none
static embed_u32 port_joined(const MusicRender *render, MidiDevice *midi)
{
    const int named = render->port != EMBED_NULL;
    if (!midi_device_opened(midi))
    {
        return RENDER_NO_MIDI;
    }
    // with no name, a system with no keyboard yet is no refusal, as another program can join the port of this one
    return (midi_device_followed(midi, named ? render->port : "") || !named) ? PROJECT_READ : RENDER_NO_PORT;
}

embed_u32 music_played(MusicRender *render, MusicProject *project)
{
    const int live = project->live != 0u;
    MusicPlay *const play = (MusicPlay *)g_platform_guard->persistent_buf_alloc(EMBED_SIZEOF(MusicPlay), g_game_owner);
    AudioDevice *const device =
        (AudioDevice *)g_platform_guard->persistent_buf_alloc(EMBED_SIZEOF(AudioDevice), g_game_owner);
    MidiDevice *const midi =
        live ? (MidiDevice *)g_platform_guard->persistent_buf_alloc(EMBED_SIZEOF(MidiDevice), g_game_owner)
             : EMBED_NULL;
    embed_u32 answer = PROJECT_NO_CELL;
    if ((play != EMBED_NULL) && (device != EMBED_NULL) && (!live || (midi != EMBED_NULL)))
    {
        EMBED_CALL(memor.set, MemoriaCfg, .dst = device, .val = 0, .bytes = EMBED_SIZEOF(*device));
        answer = play_begun(play, project, midi);
        answer = ((answer == PROJECT_READ) && live) ? port_joined(render, midi) : answer;
        if (answer == PROJECT_READ)
        {
            project_arrived(project);
            // a ring is full before the output asks for its first frame
            play_filled(play);
            const unsigned int opened =
                EMBED_CALL(audio_device.opened, AudioDeviceCfg, .device = device, .source = play_given, .context = play,
                           .frames = live ? PLAY_LIVE_BUFFER : 0u);
            answer = (opened == AUDIO_READ) ? device_fed(play, device) : RENDER_NO_OUTPUT;
            EMBED_CALL(audio_device.closed, AudioDeviceCfg, .device = device);
        }
        render->frames = play->made;
        render->gaps = play->gaps;
        render->clipped = play->clipped;
        render->empty = EMBED_ATOMIC_LOAD(&device->empty);
        render->load = load_of(play->busy, play->made);
        render->load_most = load_of(play->longest, play->frames);
        play_ended(play);
    }
    if (midi != EMBED_NULL)
    {
        midi_device_closed(midi);
        g_platform_guard->buf_release(midi, g_game_owner);
    }
    if (play != EMBED_NULL)
    {
        g_platform_guard->buf_release(play, g_game_owner);
    }
    if (device != EMBED_NULL)
    {
        g_platform_guard->buf_release(device, g_game_owner);
    }
    return answer;
}

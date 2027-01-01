// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// take_test.c: the check of the keys that a person plays as notes of a song (take.h). The notes of a song with two
// tempos go through frames and back, and the file is the same byte for byte. A live play with two keys gives the
// samples that its song gives after the take
#include "../../../../../../includes/reddo/music/midi_edit.h"
#include "../../../../../../includes/reddo/music/render.h"
#include "../../../../../../includes/reddo/music/session.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform.h"
#include "song_files.h"

#define NOTES 300u
#define NOTE_TICKS 37u
#define NOTE_STEP 23u
#define LIVE_FRAMES 19200u
#define FILE_BYTES 65536u

static MusicSession s_session;
static embed_i32 s_live[LIVE_FRAMES * 2u];
static embed_i32 s_sung[LIVE_FRAMES * 2u];

// two tempos in one track of 480 ticks, 120 a minute and then 77 from the tick 960 on
static const embed_u8 s_plain[] = {0u,    0xffu, 0x51u, 3u,    0x07u, 0xa1u, 0x20u, 0x87u, 0x40u, 0xffu,
                                   0x51u, 3u,    0x0bu, 0xe3u, 0x2au, 0u,    0xffu, 0x2fu, 0u};
static const embed_u8 s_head[] = {0x4du, 0x54u, 0x68u, 0x64u, 0u,    0u,    0u,    6u, 0u, 0u, 0u,
                                  1u,    0x01u, 0xe0u, 0x4du, 0x54u, 0x72u, 0x6bu, 0u, 0u, 0u, EMBED_SIZEOF(s_plain)};

static embed_u8 s_base[EMBED_SIZEOF(s_head) + EMBED_SIZEOF(s_plain)];

// the song with its two tempos and no note into s_base, and its bytes
static embed_u32 base_made(void)
{
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_base, .src = s_head, .bytes = EMBED_SIZEOF(s_head));
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_base + EMBED_SIZEOF(s_head), .src = s_plain,
               .bytes = EMBED_SIZEOF(s_plain));
    return EMBED_SIZEOF(s_base);
}

// each note starts NOTE_STEP ticks after the one before it, and two of them sound at once
static MidiNote note_of(embed_u32 at)
{
    return (MidiNote){.channel = 3u,
                      .key = 40u + (at % 5u),
                      .velocity = 1u + (at % 127u),
                      .tick = at * NOTE_STEP,
                      .ticks = NOTE_TICKS};
}

// the song of `bytes` with its times in frames
static int song_timed(MidiSong *song, const void *bytes, embed_u32 length)
{
    return track_song_read(song, bytes, length) == PROJECT_READ;
}

static void tempos_checked(void)
{
    static embed_u8 s_file[2][FILE_BYTES];
    const embed_u32 first = base_made();
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_file[0], .src = s_base, .bytes = first);
    MidiSong song = {.bytes = s_file[0], .length = first};
    int right = midi_counted(&song) == MIDI_READ;
    for (embed_u32 at = 0u; right && (at < NOTES); at += 1u)
    {
        const MidiNote note = note_of(at);
        embed_u32 size = 0u;
        embed_u8 *const out = s_file[(at + 1u) % 2u];
        right = midi_note_put(&song, &note, out, FILE_BYTES, &size) == MIDI_READ;
        song.bytes = out;
        song.length = size;
    }
    MidiSong whole;
    MidiSong base;
    MusicTake take = {0};
    right = right && song_timed(&whole, song.bytes, song.length) && song_timed(&base, s_base, first);
    for (embed_u32 at = 0u; right && (at < whole.count); at += 1u)
    {
        const MidiEvent *const event = &whole.events[at];
        const TakeKey key = {.frame = event->time,
                             .status = (embed_u8)(event->status & 0xf0u),
                             .first = event->first,
                             .second = event->second};
        right = (event->status >= MIDI_EXCLUSIVE) || take_put(&take, &key);
    }
    TakeSong sung = {0};
    right = right && (take.key.count == (NOTES * 2u)) &&
            (take_sung(&take, &base, SYNTH_RATE, whole.end, 3u, &sung) == TAKE_READ) && (sung.notes == NOTES);
    check_that(
        right && (sung.length == song.length) &&
            (EMBED_CALL(memor.cmp, MemoriaCfg, .src = sung.bytes, .other = song.bytes, .bytes = song.length) == 0),
        "the notes of a song with two tempos come back from their frames byte for byte");
    take_ended(&take);
    // a key that stays down, one that goes down twice, and one that goes up alone
    static const TakeKey s_keys[] = {{.frame = 0u, .status = 0x80u, .first = 50u},
                                     {.frame = 4800u, .status = 0x95u, .first = 60u, .second = 80u},
                                     {.frame = 9600u, .status = 0x95u, .first = 60u, .second = 81u},
                                     {.frame = 9600u, .status = 0xb0u, .first = 64u, .second = 127u}};
    for (embed_u32 at = 0u; at < 4u; at += 1u)
    {
        right = right && take_put(&take, &s_keys[at]);
    }
    g_platform_guard->buf_release(sung.bytes, g_game_owner);
    right = right && (take_sung(&take, &base, SYNTH_RATE, 24000ULL, 9u, &sung) == TAKE_READ) && (sung.notes == 2u);
    MidiSong ends = {0};
    right = right && song_timed(&ends, sung.bytes, sung.length);
    embed_u32 ons = 0u;
    for (embed_u32 at = 0u; right && (at < ends.count); at += 1u)
    {
        const MidiEvent *const event = &ends.events[at];
        ons += ((event->status == 0x99u) && ((event->time == 4800u) || (event->time == 9600u))) ? 1u : 0u;
        // the last key ends with the take
        right = (event->status != 0x89u) || (event->time == 9600u) || (event->time == 24000u);
    }
    check_that(right && (ons == 2u) && (ends.end == base.end),
               "a key that is down at the end of a take ends there, and one that goes down twice is two notes");
    g_platform_guard->buf_release(sung.bytes, g_game_owner);
    g_platform_guard->buf_release(ends.events, g_game_owner);
    base.division = 0xe728u;
    check_that(take_sung(&take, &base, SYNTH_RATE, 0ULL, 0u, &sung) == TAKE_NO_NOTES,
               "a song that counts in frames of a film takes no keys");
    take_ended(&take);
    g_platform_guard->buf_release(whole.events, g_game_owner);
    g_platform_guard->buf_release(base.events, g_game_owner);
}

// the message `status`, `first`, `second` at the frame `time` in the events of `song`, which have `count` of it
static embed_u32 messages_found(const MidiSong *song, embed_u64 time, embed_u32 status, embed_u32 first,
                                embed_u32 second)
{
    embed_u32 found = 0u;
    for (embed_u32 at = 0u; at < song->count; at += 1u)
    {
        const MidiEvent *const event = &song->events[at];
        found +=
            ((event->time == time) && (event->status == status) && (event->first == first) && (event->second == second))
                ? 1u
                : 0u;
    }
    return found;
}

// The pedals, the wheel, the pressure and the program in a take. What is out of its rest at the end goes there
static void controls_checked(void)
{
    static const TakeKey s_played[] = {{.frame = 0u, .status = 0xc2u, .first = 5u},
                                       {.frame = 2400u, .status = 0xb2u, .first = 64u, .second = 127u},
                                       {.frame = 4800u, .status = 0x92u, .first = 60u, .second = 90u},
                                       {.frame = 7200u, .status = 0xe2u, .first = 1u, .second = 80u},
                                       {.frame = 9600u, .status = 0xd2u, .first = 33u},
                                       {.frame = 12000u, .status = 0x82u, .first = 60u},
                                       {.frame = 14400u, .status = 0xd2u, .first = 0u},
                                       {.frame = 14400u, .status = 0xb2u, .first = 1u, .second = 50u}};
    MidiSong base;
    MidiSong whole = {0};
    MusicTake take = {0};
    TakeSong sung = {0};
    const embed_u32 first = base_made();
    int right = song_timed(&base, s_base, first);
    for (embed_u32 at = 0u; right && (at < 8u); at += 1u)
    {
        right = take_put(&take, &s_played[at]);
    }
    right = right && (take_sung(&take, &base, SYNTH_RATE, 24000ULL, 9u, &sung) == TAKE_READ) && (sung.notes == 1u) &&
            (sung.messages == 10u) && song_timed(&whole, sung.bytes, sung.length);
    check_that(right && (messages_found(&whole, 0ULL, 0xc9u, 5u, 0u) == 1u) &&
                   (messages_found(&whole, 2400ULL, 0xb9u, 64u, 127u) == 1u) &&
                   (messages_found(&whole, 7200ULL, 0xe9u, 1u, 80u) == 1u) &&
                   (messages_found(&whole, 9600ULL, 0xd9u, 33u, 0u) == 1u) &&
                   (messages_found(&whole, 14400ULL, 0xb9u, 1u, 50u) == 1u),
               "a take has the program, the pedal, the wheel, the pressure and a controller at their frames");
    check_that(
        right && (messages_found(&whole, 24000ULL, 0xb9u, 64u, 0u) == 1u) &&
            (messages_found(&whole, 24000ULL, 0xe9u, 0u, 64u) == 1u) &&
            (messages_found(&whole, 24000ULL, 0xd9u, 0u, 0u) == 0u),
        "a pedal that is down and a wheel out of its middle go to their rest at the end, and a pressure of 0 stays");
    take_lifted(&take, 0xe0u, 0u);
    take_lifted(&take, 0xb0u, 64u);
    TakeKey key = {0};
    right = right && (take.key.count == 6ULL) && platform_array_read(&take.key, 1ULL, &key) && (key.status == 0x92u) &&
            platform_array_read(&take.key, 5ULL, &key) && (key.first == 1u);
    check_that(right, "a wheel and a pedal come out of a take, and the other messages keep their order");
    if (sung.bytes != EMBED_NULL)
    {
        g_platform_guard->buf_release(sung.bytes, g_game_owner);
        g_platform_guard->buf_release(whole.events, g_game_owner);
    }
    take_ended(&take);
    g_platform_guard->buf_release(base.events, g_game_owner);
}

static void files_made(void)
{
    static short s_noise[6000u * 2u];
    embed_u32 noise = 9u;
    for (embed_u32 at = 0u; at < (6000u * 2u); at += 1u)
    {
        noise = (noise * 1664525u) + 1013904223u;
        // 14 bits with a sign
        s_noise[at] = (short)((embed_i32)((noise >> 16u) & 0x3fffu) - 0x2000);
    }
    wave_file("noise.wav", s_noise, 6000u, 0u, 0u);
    text_file("set.txt", "sounds 1\ntone 1 0 noise.sfz\n");
    text_file("noise.sfz", "<region> sample=noise.wav lokey=0 hikey=127 pitch_keycenter=60\n");
    // the program 1 on the channel 4, and an end after 400 ms. A tick is 50 frames
    static const embed_u8 s_song[] = {0u, 0xc3u, 0u, 0x83u, 0x00u, 0xffu, 0x2fu, 0u};
    song_file("song.mid", s_song, EMBED_SIZEOF(s_song));
    text_file("project.rson", "project 1\nsounds 1 set.txt\ninstrument 1 song.mid 1 4\n");
}

static int project_opened(void)
{
    char path[PATH_MAX_LEN];
    return session_read(&s_session, file_path("project.rson", path)) == PROJECT_READ;
}

// The project of the session on a live play with a keyboard that sends on the channel 1. The keys go at whole ticks
// into `take`
static int live_played(MusicTake *take)
{
    static MusicPlay s_play;
    static const TakeKey s_keys[] = {{.frame = 3200u, .status = 0x90u, .first = 60u, .second = 100u},
                                     {.frame = 6400u, .status = 0x90u, .first = 67u, .second = 70u},
                                     {.frame = 9600u, .status = 0x80u, .first = 60u},
                                     {.frame = 12800u, .status = 0x80u, .first = 67u}};
    MusicProject *const project = &s_session.project;
    project_keyed(project, 1u);
    int right =
        (project_located(project, 0ULL) == PROJECT_READ) && (play_begun(&s_play, project, EMBED_NULL) == PROJECT_READ);
    project_arrived(project);
    embed_u32 next = 0u;
    for (embed_u32 at = 0u; right && (at < LIVE_FRAMES); at += PLAY_LIVE_FRAMES)
    {
        while ((next < 4u) && (s_keys[next].frame == at))
        {
            const PlayTurn turn = {.what = PLAY_TURN_KEY,
                                   .channel = s_keys[next].status,
                                   .value = s_keys[next].first,
                                   .second = s_keys[next].second};
            right = right && play_turned(&s_play, &turn);
            next += 1u;
        }
        play_given(&s_play, s_live + ((embed_u64)at * 2u), PLAY_LIVE_FRAMES, AUDIO_WIDE_BITS);
    }
    TakeKey key;
    while (play_heard(&s_play, &key))
    {
        right = right && (key.frame == s_keys[take->key.count].frame) && take_put(take, &key);
    }
    play_ended(&s_play);
    project_keyed(project, MIX_MASTER);
    return right && (take->key.count == 4u);
}

static void heard_checked(void)
{
    MusicTake take = {0};
    TakeSong sung = {0};
    files_made();
    int right = project_opened() && live_played(&take);
    check_that(right && (mix_peak(s_live, LIVE_FRAMES * 2ULL) != 0u),
               "a keyboard on the channel 1 plays an instrument on the channel 4, and the play keeps each key");
    right = right && (take_sung(&take, &s_session.song[1], SYNTH_RATE, LIVE_FRAMES, 3u, &sung) == TAKE_READ) &&
            (session_song_given(&s_session, 1u, sung.bytes, sung.length) == PROJECT_READ);
    MusicProject *const project = &s_session.project;
    right = right && (project_located(project, 0ULL) == PROJECT_READ) && (project_started(project) == PROJECT_READ) &&
            (project_played(project, s_sung, LIVE_FRAMES) == PROJECT_READ);
    for (embed_u32 at = 0u; right && (at < (LIVE_FRAMES * 2u)); at += 1u)
    {
        // a wide sample has the 24 bits of the mix at its top
        right = s_live[at] == (s_sung[at] * 256);
    }
    check_that(right, "a take plays back with the samples that the person heard");
    if (sung.bytes != EMBED_NULL)
    {
        g_platform_guard->buf_release(sung.bytes, g_game_owner);
    }
    take_ended(&take);
    session_ended(&s_session);
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_folder("take", s_folder);
    tempos_checked();
    controls_checked();
    heard_checked();
    return check_ended();
}

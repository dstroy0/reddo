// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// session_test.c: the check of a project that starts at any place, rests there and takes keys (session.h). A project
// from a place on gives the samples that the whole one has there. The checks with an output run where the system has
// one, and their sound is at -144 dB
#include "../../../../../../includes/reddo/music/midi_edit.h"
#include "../../../../../../includes/reddo/music/render.h"
#include "../../../../../../includes/reddo/music/session.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform.h"
#include "song_files.h"

#define SOUND_FRAMES 6000u
#define PART_FRAMES 9600u
// the place of the second note of the song, in frames
#define SECOND_NOTE 4800u

static MusicSession s_session;
static embed_i32 s_whole[PART_FRAMES * 2u];
static embed_i32 s_part[PART_FRAMES * 2u];

static void files_made(void)
{
    static short s_noise[SOUND_FRAMES * 2u];
    embed_u32 noise = 9u;
    for (embed_u32 at = 0u; at < (SOUND_FRAMES * 2u); at += 1u)
    {
        noise = (noise * 1664525u) + 1013904223u;
        // 14 bits with a sign
        s_noise[at] = (short)((embed_i32)((noise >> 16u) & 0x3fffu) - 0x2000);
    }
    wave_file("noise.wav", s_noise, SOUND_FRAMES, 0u, 0u);
    text_file("set.txt", "sounds 1\ntone 6 0 noise.sfz\n");
    text_file("noise.sfz", "<region> sample=noise.wav lokey=0 hikey=127 pitch_keycenter=60\n");
    // The program 6, a note of 50 ms at 0 and one at 100 ms. A tick is 50 frames
    static const embed_u8 s_song[] = {0u,    0xc0u, 5u,   0u,  0x90u, 60u, 100u, 48u, 0x80u, 60u,   0u, 48u,
                                      0x90u, 64u,   100u, 48u, 0x80u, 64u, 0u,   0u,  0xffu, 0x2fu, 0u};
    song_file("song.mid", s_song, EMBED_SIZEOF(s_song));
}

// the session with the project `text`, which goes into the file project.txt
static int opened(const char *text)
{
    char path[PATH_MAX_LEN];
    text_file("project.txt", text);
    return session_read(&s_session, file_path("project.txt", path)) == PROJECT_READ;
}

// the project from `frame` on into `out`
static int played(embed_i32 *out, embed_u64 frame, embed_u32 count)
{
    return (project_located(&s_session.project, frame) == PROJECT_READ) &&
           (project_started(&s_session.project) == PROJECT_READ) &&
           (project_played(&s_session.project, out, count) == PROJECT_READ);
}

static int same(const embed_i32 *one, const embed_i32 *other, embed_u32 count)
{
    return EMBED_CALL(memor.cmp, MemoriaCfg, .src = one, .other = other,
                      .bytes = (embed_word)count * MIX_SIDES * EMBED_SIZEOF(embed_i32)) == 0;
}

static void located_checked(void)
{
    int right =
        opened("project 1\naudio 1 noise.wav 0.01\npan 1 30\nlevel 1 -3\n") && played(s_whole, 0ULL, PART_FRAMES);
    right = right && (mix_peak(s_whole, PART_FRAMES * 2ULL) != 0u);
    // a place before the recording, one inside it, and one that is no multiple of a block
    static const embed_u32 s_places[] = {100u, 2048u, 3333u};
    for (embed_u32 at = 0u; at < 3u; at += 1u)
    {
        const embed_u32 place = s_places[at];
        right = right && played(s_part, place, PART_FRAMES - place) &&
                same(s_part, s_whole + (place * 2u), PART_FRAMES - place);
    }
    check_that(right, "a recording from a place on has the samples of the whole one");
    right = opened("project 1\nsounds 1 set.txt\ninstrument 1 song.mid 1\nreverb 2 hall2\nsend 1 2 -6\n") &&
            played(s_whole, 0ULL, PART_FRAMES) && played(s_part, 5000ULL, 700u) && played(s_part, 0ULL, PART_FRAMES);
    check_that(right && (mix_peak(s_whole, PART_FRAMES * 2ULL) != 0u) && same(s_part, s_whole, PART_FRAMES),
               "a song goes back to its start, and it has the same samples again");
    right = right && played(s_part, 3000ULL, 1900u);
    check_that(right && (mix_peak(s_part, (SECOND_NOTE - 3000ULL) * 2ULL) == 0u) &&
                   (mix_peak(s_part + ((SECOND_NOTE - 3000u) * 2u), 200ULL) != 0u),
               "from a place on, a song is silent up to its next note");
    const Synth *const synth = s_session.project.track[1]->synth;
    check_that(right && (synth->canvas.map[CANVAS_PAGE_PART][CANVAS_PROGRAM] == 5u),
               "the module has the program that the song set before that place");
}

static void rests_checked(void)
{
    int right = opened("project 1\nsounds 1 set.txt\ninstrument 1 song.mid 1\naudio 2 noise.wav\n");
    MusicProject *const project = &s_session.project;
    project_keyed(project, 1u);
    right = right && (project->live == 1u) && (project_located(project, 1000ULL) == PROJECT_READ);
    project_rested(project, 1u);
    project_arrived(project);
    right = right && (project_played(project, s_part, 4000u) == PROJECT_READ);
    const embed_u32 before = mix_peak(s_part, 8000ULL);
    const PlayTurn key = {.what = PLAY_TURN_KEY, .channel = 0x90u, .value = 72, .second = 100};
    play_turn_put(project, &key);
    right = right && (project_played(project, s_part, 4000u) == PROJECT_READ);
    check_that(right && (before == 0u) && (mix_peak(s_part, 8000ULL) != 0u) && (project->track[1]->at == 1000ULL) &&
                   (project->track[2]->at == 1000ULL),
               "a song that rests stays at its place, and a key sounds there");
    project_keyed(project, MIX_MASTER);
    check_that(project->live == 0u, "a project with no keys has no live instrument");
}

static void turns_checked(void)
{
    static embed_i32 s_out[PLAY_FRAMES * PLAY_SEGMENTS * 2u];
    static MusicPlay s_play;
    int right = opened("project 1\naudio 1 noise.wav\naudio 2 noise.wav 0.1\n") &&
                (play_begun(&s_play, &s_session.project, EMBED_NULL) == PROJECT_READ);
    const PlayTurn mute = {.what = PLAY_TURN_MUTE, .channel = 1u, .value = 1};
    const PlayTurn level = {.what = PLAY_TURN_LEVEL, .channel = 2u, .value = -1200 * SYNTH_CENT};
    right = right && play_turned(&s_play, &mute) && play_turned(&s_play, &level);
    play_filled(&s_play);
    play_given(&s_play, s_out, PLAY_FRAMES * 9u, AUDIO_WIDE_BITS);
    const MixChannel *const channel = s_session.project.mix.channel;
    // the first segment goes down to the mute, and the next ones have the other channel alone, which begins later
    check_that(right && (channel[1].muted == 1u) && (channel[2].level == (-1200 * SYNTH_CENT)) &&
                   (mix_peak(s_out, PLAY_FRAMES * 2ULL) != 0u) &&
                   (mix_peak(s_out + (PLAY_FRAMES * 2u), PLAY_FRAMES * 14ULL) == 0u),
               "the settings of a play change while it goes on");
    embed_u32 taken = 0u;
    while ((taken <= PLAY_TURNS) && play_turned(&s_play, &mute))
    {
        taken += 1u;
    }
    check_that(taken == PLAY_TURNS, "a play that takes no turns refuses the one past its room");
    play_ended(&s_play);
}

// the session watched for `turns` times 10 ms. The answer is its last one
static embed_u32 watched(embed_u32 turns)
{
    embed_u32 answer = PROJECT_READ;
    for (embed_u32 at = 0u; (at < turns) && (answer == PROJECT_READ); at += 1u)
    {
        platform_paused(10u);
        answer = session_watched(&s_session);
    }
    return answer;
}

// the session watched until its place is past `frame`, for 5 s at most, as an output has that time to start
static int passed(embed_u64 frame)
{
    for (embed_u32 at = 0u; (at < 500u) && (session_place(&s_session) <= frame); at += 1u)
    {
        (void)watched(1u);
    }
    return session_place(&s_session) > frame;
}

// a note put into the song of the session, which stands still
static void songs_checked(void)
{
    static embed_u8 s_bytes[4096];
    const MusicTrack *const track = s_session.project.track[1];
    const embed_u32 count = track->song.count;
    const MidiNote note = {.channel = 0u, .key = 61u, .velocity = 90u, .tick = 1u, .ticks = 5u};
    embed_u32 size = 0u;
    int right = (midi_note_put(&track->song, &note, s_bytes, EMBED_SIZEOF(s_bytes), &size) == MIDI_READ) &&
                (session_song_given(&s_session, 1u, s_bytes, size) == PROJECT_READ);
    check_that(right && (track->song.count == (count + 2u)) && (track->song.length == size) &&
                   (track->song.bytes != s_bytes) && (s_session.sounds == 0u),
               "a session takes a new song for a channel, and it has its own bytes of it");
    right = (session_song_given(&s_session, 1u, s_bytes, 9u) == PROJECT_SONG) &&
            (session_song_given(&s_session, 2u, s_bytes, size) == PROJECT_SONG) &&
            (session_song_given(&s_session, 99u, s_bytes, size) == PROJECT_SONG);
    check_that(right && (track->song.count == (count + 2u)), "a song that does not read leaves the old one");
}

static void session_checked(void)
{
    if (!opened("project 1\nsounds 1 set.txt\ninstrument 1 song.mid 1\naudio 2 noise.wav 0.3\nlevel 0 -144\n"))
    {
        check_that(0, "a session reads its project");
        return;
    }
    int right = session_rolled(&s_session, 1u) == PROJECT_READ;
    (void)watched(20u);
    // a system with no output plays nothing, and the rest says nothing there
    if (!right || (EMBED_ATOMIC_LOAD(&s_session.device.playing) == 0u))
    {
        session_ended(&s_session);
        return;
    }
    right = session_place(&s_session) != 0ULL;
    session_turned(&s_session, PLAY_TURN_PAN, 2u, 400);
    right = right && (session_rolled(&s_session, 0u) == PROJECT_READ);
    const embed_u64 place = session_place(&s_session);
    (void)watched(3u);
    check_that(right && (place != 0ULL) && (session_place(&s_session) == place) && (s_session.sounds == 0u) &&
                   (s_session.project.mix.channel[2].pan == 400),
               "a session stops at its place, with each setting that it got");
    right = (session_located(&s_session, 1000ULL) == PROJECT_READ) && (session_keyed(&s_session, 1u) == PROJECT_READ) &&
            session_struck(&s_session, 0x90u, 60u, 100u);
    (void)watched(10u);
    check_that(right && (session_place(&s_session) == 1000ULL) && (s_session.sounds == 1u) &&
                   (s_session.project.live == 1u),
               "a session takes keys while its song stands still");
    right = (session_rolled(&s_session, 1u) == PROJECT_READ);
    check_that(right && passed(1000ULL), "a song plays under its keys");
    right = (session_keyed(&s_session, MIX_MASTER) == PROJECT_READ) && (s_session.rolls == 1u);
    for (embed_u32 at = 0u; (at < 20u) && (s_session.rolls != 0u); at += 1u)
    {
        right = right && (watched(50u) == PROJECT_READ);
    }
    check_that(right && (s_session.rolls == 0u) && !session_struck(&s_session, 0x90u, 60u, 100u),
               "a song goes on without the keys, and the session stops at its end");
    songs_checked();
    // a stop can come while the output still opens
    const unsigned long long begun = platform_clock_ns();
    right = session_located(&s_session, 0ULL) == PROJECT_READ;
    for (embed_u32 at = 0u; at < 40u; at += 1u)
    {
        right = right && (session_rolled(&s_session, 1u) == PROJECT_READ);
        platform_paused(at % 8u);
        right = right && (session_rolled(&s_session, 0u) == PROJECT_READ);
    }
    check_that(right && ((platform_clock_ns() - begun) < (4ULL * 1000000000ULL)),
               "a stop right after the start of a song takes no wait");
    session_ended(&s_session);
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_folder("session", s_folder);
    files_made();
    located_checked();
    rests_checked();
    turns_checked();
    session_checked();
    session_ended(&s_session);
    return check_ended();
}

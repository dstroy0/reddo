// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// click_test.c: the check of the metronome (click.h). Each click begins at the frame of its beat, over a change of the
// tempo and after a start inside of a beat. The bars before a song end at its first frame, and the song then plays as
// it does with no count
#include "../../../../../../includes/reddo/music/session.h"
#include "memoria_operor/memoria_operor.h"
#include "platform/platform.h"
#include "song_files.h"

#define OUT_FRAMES 240000u
// 120 and then 75 quarter notes a minute, which are 24000 and 38400 frames
#define QUICK 24000u
#define SLOW 38400u
#define CHANGE (QUICK * 5u)
#define MOST 16u

static MusicClick s_click;
static embed_i32 s_out[OUT_FRAMES * 2u];
static embed_i32 s_plain[OUT_FRAMES * 2u];
static MusicSession s_session;
static const MusicTime s_time = {.tempo = {{0ULL, 0ULL, 500000u}, {CHANGE, 5u * TEMPO_QUARTER, 800000u}},
                                 .tempos = 2u,
                                 .meter = {{.beats = 4u, .parts = TEMPO_QUARTER}},
                                 .meters = 1u};

// The frames where a click begins among the `count` at s_out into `at`, and a 1 in `strong` for each loud one. A click
// begins after a silent frame, and its second frame is its first one with a sound
static embed_u32 clicks_found(embed_u32 count, embed_u32 *at, embed_u32 *strong)
{
    embed_u32 found = 0u;
    embed_u32 silent = 2u;
    for (embed_u32 frame = 0u; frame < count; frame += 1u)
    {
        const int sounds = s_out[frame * 2u] != 0;
        if (sounds && (silent > 200u) && (found < MOST))
        {
            at[found] = frame - 1u;
            strong[found] = (mix_peak(s_out + (frame * 2u), 400ULL) > (1u << 20u) + (3u << 18u)) ? 1u : 0u;
            found += 1u;
        }
        silent = sounds ? 0u : (silent + 1u);
        silent += (frame == 0u) ? 200u : 0u;
    }
    return found;
}

// the click from `place` on with `bars` bars before it, in calls of an odd length
static embed_u32 clicked(const MusicTime *time, embed_u64 place, embed_u32 bars, embed_u32 sounds, embed_u32 *at,
                         embed_u32 *strong)
{
    EMBED_CALL(memor.set, MemoriaCfg, .dst = s_out, .val = 0, .bytes = EMBED_SIZEOF(s_out));
    click_begun(&s_click, time, place, bars);
    s_click.sounds = sounds;
    for (embed_u32 made = 0u; made < OUT_FRAMES; made += 127u)
    {
        const embed_u32 left = OUT_FRAMES - made;
        click_played(&s_click, s_out + (made * 2u), made, (left < 127u) ? left : 127u);
    }
    return clicks_found(OUT_FRAMES, at, strong);
}

static void beats_checked(void)
{
    embed_u32 at[MOST];
    embed_u32 strong[MOST];
    embed_u32 count = clicked(&s_time, 0ULL, 0u, 1u, at, strong);
    int right = count == 9u;
    for (embed_u32 each = 0u; right && (each < count); each += 1u)
    {
        const embed_u32 wanted = (each < 5u) ? (each * QUICK) : (CHANGE + ((each - 5u) * SLOW));
        right = (at[each] == wanted) && (strong[each] == (((each % 4u) == 0u) ? 1u : 0u));
    }
    check_that(right, "each click begins at its beat over a change of the tempo, and the first of a bar is loud");
    // from the middle of the third beat on, with a bar before it. The fourth beat is half of one after the start
    count = clicked(&s_time, (QUICK * 2u) + (QUICK / 2u), 1u, 1u, at, strong);
    right = (count >= 6u) && (s_click.lead == (QUICK * 4ULL));
    for (embed_u32 each = 0u; right && (each < 6u); each += 1u)
    {
        // the clicks are the beats 3, 4, 1, 2, and then 3 and 4 of the song
        right = (at[each] == ((QUICK / 2u) + (each * QUICK))) && (strong[each] == ((each == 1u) || (each == 5u)));
    }
    check_that(right, "the bar before a start inside of a beat has the beats of the song");
    count = clicked(&s_time, 0ULL, 2u, 0u, at, strong);
    check_that((count == 8u) && (at[0] == 0u) && (at[7] == (QUICK * 7u)) && (strong[0] == 1u) && (strong[4] == 1u),
               "a metronome that is off in the song still counts the bars before it");
}

// one bar of 3/4 and then bars of 6/8, whose beats are eighth notes of 12000 frames
static void meters_checked(void)
{
    static const MusicTime s_odd = {
        .tempo = {{0ULL, 0ULL, 500000u}},
        .tempos = 1u,
        .meter = {{.beats = 3u, .parts = TEMPO_QUARTER}, {3u * TEMPO_QUARTER, 1ULL, 3ULL, 6u, TEMPO_QUARTER / 2u}},
        .meters = 2u};
    embed_u32 at[MOST];
    embed_u32 strong[MOST];
    embed_u32 count = clicked(&s_odd, 0ULL, 0u, 1u, at, strong);
    int right = count == 17u - 1u;
    for (embed_u32 each = 0u; right && (each < count); each += 1u)
    {
        const embed_u32 wanted = (each < 3u) ? (each * QUICK) : ((3u * QUICK) + ((each - 3u) * (QUICK / 2u)));
        right = (at[each] == wanted) &&
                (strong[each] == (((each == 0u) || (each == 3u) || (each == 9u) || (each == 15u)) ? 1u : 0u));
    }
    check_that(right, "the metronome clicks on the beats of each time signature, and the first of a bar is loud");
    // from the third beat of the first bar of 6/8 on
    count = clicked(&s_odd, (3u * QUICK) + QUICK, 1u, 1u, at, strong);
    right = (count >= 12u) && (s_click.lead == (QUICK * 3ULL));
    for (embed_u32 each = 0u; right && (each < 12u); each += 1u)
    {
        right = (at[each] == (each * (QUICK / 2u))) && (strong[each] == (((each == 4u) || (each == 10u)) ? 1u : 0u));
    }
    check_that(right, "the bar before a start has the beats of the time signature there");
}

// the frames of the session from its start on, with `bars` bars before it. Two keys go down in the count
static int played(embed_i32 *out, embed_u32 bars, embed_u32 count, embed_u32 struck)
{
    static MusicPlay s_play;
    MusicProject *const project = &s_session.project;
    project_keyed(project, 1u);
    int right = project_located(project, 0ULL) == PROJECT_READ;
    project_rested(project, (bars != 0u) ? 1u : 0u);
    right = right && (play_begun(&s_play, project, EMBED_NULL) == PROJECT_READ);
    click_begun(&s_play.click, &s_session.time, 0ULL, bars);
    project_arrived(project);
    const PlayTurn key = {.what = PLAY_TURN_KEY, .channel = 0x90u, .value = 72, .second = 100};
    right = right && ((struck == 0u) || play_turned(&s_play, &key));
    play_given(&s_play, out, count, AUDIO_WIDE_BITS);
    // the song waits at its start for the whole count
    const embed_u64 wanted = (count > s_play.click.lead) ? (count - s_play.click.lead) : 0ULL;
    right = right && (s_play.gaps == 0ULL) && (project->track[1]->at == wanted);
    play_ended(&s_play);
    project_keyed(project, MIX_MASTER);
    return right;
}

// the clicks of a cycle of three beats, from the second one on, which starts at the third
static void turns_checked(void)
{
    static const MusicCycle s_cycle = {QUICK, QUICK * 4ULL};
    embed_u32 at[MOST];
    embed_u32 strong[MOST];
    EMBED_CALL(memor.set, MemoriaCfg, .dst = s_out, .val = 0, .bytes = EMBED_SIZEOF(s_out));
    click_begun(&s_click, &s_time, QUICK * 2ULL, 0u);
    s_click.sounds = 1u;
    click_cycled(&s_click, &s_cycle);
    for (embed_u32 made = 0u; made < OUT_FRAMES; made += 127u)
    {
        const embed_u32 left = OUT_FRAMES - made;
        click_played(&s_click, s_out + (made * 2u), made, (left < 127u) ? left : 127u);
    }
    int right = clicks_found(OUT_FRAMES, at, strong) == (OUT_FRAMES / QUICK);
    for (embed_u32 each = 0u; right && (each < (OUT_FRAMES / QUICK)); each += 1u)
    {
        // the first beat of the bar is outside the cycle
        right = (at[each] == (each * QUICK)) && (strong[each] == 0u);
    }
    check_that(right, "the metronome goes around with the song");
}

static int same(const embed_i32 *one, const embed_i32 *other, embed_u32 count)
{
    return EMBED_CALL(memor.cmp, MemoriaCfg, .src = one, .other = other,
                      .bytes = (embed_word)count * 2u * EMBED_SIZEOF(embed_i32)) == 0;
}

static void counts_checked(void)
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
    // 1000000 microseconds of a quarter note at the start, 60 in a minute, and a note of 200 ms there
    static const embed_u8 s_song[] = {0u,   0xffu, 0x51u, 3u,  0x0fu, 0x42u, 0x40u, 0u,    0x90u, 60u,
                                      100u, 96u,   0x80u, 60u, 0u,    0u,    0xffu, 0x2fu, 0u};
    song_file("song.mid", s_song, EMBED_SIZEOF(s_song));
    text_file("project.rson", "project 1\nsounds 1 set.txt\ninstrument 1 song.mid 1\n");
    char path[PATH_MAX_LEN];
    int right = session_read(&s_session, file_path("project.rson", path)) == PROJECT_READ;
    check_that(right && (s_session.time.tempos == 1u) && (s_session.time.tempo[0].micros == 1000000u),
               "a session has the tempo of its song");
    const embed_u32 lead = 4u * SYNTH_RATE;
    right = right && played(s_plain, 0u, 9600u, 0u) &&
            (session_read(&s_session, file_path("project.rson", path)) == PROJECT_READ) &&
            played(s_out, 1u, lead + 9600u, 0u);
    // the last click of the count is over long before the song
    check_that(right && (mix_peak(s_plain, 19200ULL) != 0u) && same(s_out + (lead * 2u), s_plain, 9600u) &&
                   (mix_peak(s_out + ((lead - 9600u) * 2u), 19200ULL) == 0u),
               "the song starts at the frame after the count, with the samples that it has with no count");
    right = right && (session_read(&s_session, file_path("project.rson", path)) == PROJECT_READ) &&
            played(s_plain, 1u, 4800u, 0u) &&
            (session_read(&s_session, file_path("project.rson", path)) == PROJECT_READ) && played(s_out, 1u, 4800u, 1u);
    check_that(right && !same(s_out, s_plain, 4800u), "a key sounds while the metronome counts");
}

// the count of the keys with no record, as a person gets them
static embed_u64 late_count(void)
{
    return session_remembered(&s_session) ? (s_session.late.to - s_session.late.from) : 0ULL;
}

// whether the output of the session asks for frames, within 5 s, as an output has that time to start
static int output_ran(void)
{
    for (embed_u32 at = 0u; (at < 500u) && (EMBED_ATOMIC_LOAD(&s_session.device.given) == 0ULL); at += 1u)
    {
        platform_paused(10u);
    }
    return EMBED_ATOMIC_LOAD(&s_session.device.given) != 0ULL;
}

// keys with no record after a take, on the song that stands still
static void late_checked(void)
{
    const embed_u64 none = late_count();
    int right = output_ran() && session_struck(&s_session, 0x90u, 60u, 90u);
    platform_paused(50u);
    right = right && session_struck(&s_session, 0x80u, 60u, 0u);
    platform_paused(50u);
    const embed_u64 two = late_count();
    const KeyRange range = s_session.late;
    const embed_u64 again = late_count();
    MusicTake take = {0};
    TakeKey down = {0};
    TakeKey up = {0};
    right = right && (key_log_read(&s_session.log, &range, &take) == TAKE_READ) &&
            platform_array_read(&take.key, 0ULL, &down) && platform_array_read(&take.key, 1ULL, &up);
    check_that(right && (none == 0ULL) && (two == 2ULL) && (again == 2ULL) && (down.first == 60u) &&
                   (down.frame < up.frame) && (up.frame <= range.end),
               "the keys with no record are there after they sound, and none of the take before them");
    take_ended(&take);
    right = session_struck(&s_session, 0x90u, 62u, 90u);
    platform_paused(50u);
    check_that(right && (late_count() == 1ULL), "the first key after that begins anew");
}

// a record of the session with a bar of count and two keys in it, on the output of the system where there is one
static void record_checked(void)
{
    char path[PATH_MAX_LEN];
    int right = (session_read(&s_session, file_path("project.rson", path)) == PROJECT_READ) &&
                (session_located(&s_session, 4800ULL) == PROJECT_READ) &&
                (session_keyed(&s_session, 1u) == PROJECT_READ);
    right = right && key_log_begun(&s_session.log, file_path("click.log", path));
    session_counted(&s_session, 1u);
    right = right && (session_rolled(&s_session, 1u) == PROJECT_READ) && session_recorded(&s_session, 1u);
    for (embed_u32 at = 0u; at < 20u; at += 1u)
    {
        platform_paused(10u);
        (void)session_watched(&s_session);
    }
    if (EMBED_ATOMIC_LOAD(&s_session.device.playing) == 0u)
    {
        session_ended(&s_session);
        key_log_ended(&s_session.log);
        return;
    }
    // a key that comes and goes in the count, and one that stays down over its end
    right = right && session_struck(&s_session, 0x90u, 50u, 90u) && session_struck(&s_session, 0x80u, 50u, 0u) &&
            session_struck(&s_session, 0xb0u, 64u, 90u) && session_struck(&s_session, 0xb0u, 64u, 127u) &&
            session_struck(&s_session, 0x90u, 52u, 91u);
    const int waits = (session_place(&s_session) == 4800ULL) && (s_session.lead == (4ULL * SYNTH_RATE));
    for (embed_u32 at = 0u; (at < 900u) && (session_place(&s_session) < 9600ULL); at += 1u)
    {
        platform_paused(10u);
        (void)session_watched(&s_session);
    }
    right = right && session_struck(&s_session, 0x80u, 52u, 0u);
    platform_paused(30u);
    right = right && (session_rolled(&s_session, 0u) == PROJECT_READ);
    MusicTake heard = {0};
    const PlatformArray *const take = &heard.key;
    right = right && (key_log_read(&s_session.log, &s_session.take, &heard) == TAKE_READ);
    TakeKey pedal = {0};
    TakeKey down = {0};
    TakeKey up = {0};
    right = right && platform_array_read(take, 0ULL, &pedal) && platform_array_read(take, 1ULL, &down) &&
            platform_array_read(take, 2ULL, &up);
    check_that(right && waits && (take->count == 3ULL) && (pedal.first == 64u) && (pedal.second == 127u) &&
                   (pedal.frame == 4800ULL) && (down.first == 52u) && (down.frame == 4800ULL) &&
                   (up.frame >= 9600ULL) && (up.frame < 24000ULL) && (s_session.lead == 0ULL) &&
                   (s_session.take.end >= 9600ULL),
               "a key and a pedal that stay down over the end of the count are there from the start on, and an earlier "
               "key is not");
    take_ended(&heard);
    late_checked();
    session_ended(&s_session);
    key_log_ended(&s_session.log);
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_folder("click", s_folder);
    beats_checked();
    meters_checked();
    turns_checked();
    counts_checked();
    record_checked();
    session_ended(&s_session);
    return check_ended();
}

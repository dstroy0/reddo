// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// play_test.c: the check of the play of a project, with the check in the place of the output. It takes the frames in
// calls of many lengths, and they are those of the render in 16 bits. A thread can take them while another one plays.
//
// Frames that come too late are silent, and the play counts them and loses none. A sound past the top stays at the top
#include "../../../../../../includes/reddo/music/play.h"
#include "memoria_operor/memoria_operor.h"
#include "sound_files.h"

#define SOUND_FRAMES 6000u
// more frames than the longest tail needs
#define MOST_FRAMES (13u * SYNTH_RATE)
// the longest call of an output in the check
#define MOST_CALL 3000u

static MusicProject s_project;
static MusicPlay s_play;
static embed_i32 s_sound[MOST_FRAMES * 2u];
static embed_i16 s_out[(MOST_FRAMES + MOST_CALL) * 2u];
static embed_u32 s_random = 5u;

static embed_u32 random_next(void)
{
    s_random = (s_random * 1664525u) + 1013904223u;
    return s_random >> 8u;
}

static void files_made(void)
{
    static short s_noise[SOUND_FRAMES * 2u];
    embed_u32 noise = 9u;
    for (embed_u32 at = 0u; at < (SOUND_FRAMES * 2u); at += 1u)
    {
        noise = (noise * 1664525u) + 1013904223u;
        // 14 bits with a sign
        s_noise[at] = (short)((int)(noise >> 18u) - 8192);
    }
    wave_file("noise.wav", s_noise, SOUND_FRAMES, 0u, 0u);
}

// The play of the project `text`, and its first frames in s_sound, as the render gives them
static int begun(const char *text)
{
    char path[PATH_MAX_LEN];
    text_file("project.txt", text);
    int whole = 1;
    for (int each = 0; whole && (each < 2); each += 1)
    {
        project_ended(&s_project);
        whole = project_read(&s_project, file_path("project.txt", path)) == PROJECT_READ;
        whole = whole && ((each != 0) || ((project_started(&s_project) == PROJECT_READ) &&
                                          (project_played(&s_project, s_sound, MOST_FRAMES) == PROJECT_READ)));
    }
    play_ended(&s_play);
    return whole && (play_begun(&s_play, &s_project) == PROJECT_READ);
}

// the `count` frames at `out` against those of the render from the frame `from`. Each is at most 1.5 steps apart
static int near(const embed_i16 *out, embed_u64 from, embed_u64 count)
{
    embed_i32 most = 0;
    for (embed_u64 at = 0ULL; at < (count * 2ULL); at += 1ULL)
    {
        const embed_i32 apart = ((embed_i32)out[at] * 256) - s_sound[(from * 2ULL) + at];
        const embed_i32 size = (apart < 0) ? -apart : apart;
        most = (size > most) ? size : most;
    }
    return most <= 384;
}

static void frames_checked(void)
{
    int right = begun("project 1\naudio 1 noise.wav 0.1\nreverb 2 hall2\nsend 1 2 -6\npan 1 30\n");
    embed_u64 done = 0ULL;
    while (right && (EMBED_ATOMIC_LOAD(&s_play.after) == 0u) && (done < MOST_FRAMES))
    {
        play_filled(&s_play);
        const embed_u32 run = (random_next() % MOST_CALL) + 1u;
        play_given(&s_play, s_out + (done * 2ULL), run);
        done += run;
    }
    right = right && ((done - EMBED_ATOMIC_LOAD(&s_play.after)) == s_play.made);
    check_that(right && (s_play.made > (SOUND_FRAMES + 4800u + PROJECT_QUIET_FRAMES)) && (s_play.gaps == 0ULL),
               "a play gives each frame of the project and of its tail, and then it ends");
    check_that(right && near(s_out, 0ULL, s_play.made) && (s_play.clipped == 0ULL),
               "the frames of a play are those of the render in 16 bits");
}

static void gaps_checked(void)
{
    int right = begun("project 1\naudio 1 noise.wav\n");
    play_filled(&s_play);
    const embed_u32 whole = PLAY_FRAMES * PLAY_SEGMENTS;
    // the ring gives its frames and then 100 silent ones, and the next call goes on after the last of its frames
    play_given(&s_play, s_out, whole + 100u);
    int silent = 1;
    for (embed_u32 at = whole * 2u; at < ((whole + 100u) * 2u); at += 1u)
    {
        silent = silent && (s_out[at] == 0);
    }
    right = right && silent && (s_play.gaps == 100ULL) && near(s_out, 0ULL, whole);
    play_filled(&s_play);
    play_given(&s_play, s_out, 700u);
    check_that(right && near(s_out, whole, 700u) && (s_play.gaps == 100ULL),
               "frames that come too late are silent and have a count, and no frame is lost");
}

static void tops_checked(void)
{
    const int right = begun("project 1\naudio 1 noise.wav\nlevel 1 12\nlevel 0 12\n");
    play_filled(&s_play);
    play_given(&s_play, s_out, SOUND_FRAMES);
    embed_u64 past = 0ULL;
    int held = 1;
    for (embed_u32 at = 0u; at < (SOUND_FRAMES * 2u); at += 1u)
    {
        // a step past the top is a whole one, as the noise is below 1.5
        const int over = s_sound[at] > ((32767 * 256) + 384);
        const int under = s_sound[at] < ((-32768 * 256) - 384);
        past += (over || under) ? 1ULL : 0ULL;
        held = held && (!over || (s_out[at] == 32767)) && (!under || (s_out[at] == -32768));
    }
    check_that(right && held && (past > 1000ULL) && (s_play.clipped >= past) && (s_play.clipped < (past + 200ULL)),
               "a sample past the top of the output stays at the top and has a count");
}

// the frames of the play taken on another thread, as the output of a system does
static void frames_taken(void *context)
{
    embed_u64 *const done = (embed_u64 *)context;
    while ((EMBED_ATOMIC_LOAD(&s_play.after) == 0u) && (*done < MOST_FRAMES))
    {
        const embed_u64 gaps = s_play.gaps;
        play_given(&s_play, s_out + (*done * 2ULL), 480u);
        // a gap is no frame of the project, and the next call goes over it
        *done += 480u - (s_play.gaps - gaps);
    }
}

static void threads_checked(void)
{
    int right = begun("project 1\naudio 1 noise.wav 0.2\nreverb 2 plate\nsend 1 2 -6\n");
    embed_u64 done = 0ULL;
    PlatformWorker worker;
    right = right && (platform_worker_started(&worker, frames_taken, &done) != 0);
    while (right && (EMBED_ATOMIC_LOAD(&s_play.ended) == 0u))
    {
        play_filled(&s_play);
        platform_paused(1u);
    }
    if (right)
    {
        platform_worker_joined(&worker);
    }
    check_that(right && ((done - EMBED_ATOMIC_LOAD(&s_play.after)) == s_play.made) && near(s_out, 0ULL, s_play.made),
               "a thread takes the frames of a play while another one makes them");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_folder("play", s_folder);
    files_made();
    frames_checked();
    gaps_checked();
    tops_checked();
    threads_checked();
    play_ended(&s_play);
    project_ended(&s_project);
    return check_ended();
}

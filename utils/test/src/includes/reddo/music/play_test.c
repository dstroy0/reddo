// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// play_test.c: the check of the play of a project, with the check in the place of the output. It takes the frames in
// calls of many lengths, and they are those of the render in 16 bits. In 32 bits, they have each bit of it. A thread
// can take them while another one plays.
//
// A live instrument plays the notes of a MIDI port, and a song goes out to a port with its messages in their order.
// Both need a system where a program has a MIDI port.
//
// Frames that come too late are silent, and the play counts them and loses none. A sound past the top stays at the top
#include "../../../../../../includes/reddo/music/play.h"
#include "base/job_ring/job_ring.h"
#include "base/job_ring/job_workers.h"
#include "memoria_operor/memoria_operor.h"
#include "song_files.h"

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
    text_file("noise.sfz", "<region> sample=noise.wav pitch_keycenter=60\n");
    text_file("set.txt", "sounds 1\ntone 1 0 noise.sfz\n");
}

// The play of the project `text`, and its first frames in s_sound, as the render gives them
static int begun(const char *text)
{
    char path[PATH_MAX_LEN];
    text_file("project.rson", text);
    int whole = 1;
    for (int each = 0; whole && (each < 2); each += 1)
    {
        project_ended(&s_project);
        whole = project_read(&s_project, file_path("project.rson", path)) == PROJECT_READ;
        whole = whole && ((each != 0) || ((project_started(&s_project) == PROJECT_READ) &&
                                          (project_played(&s_project, s_sound, MOST_FRAMES) == PROJECT_READ)));
    }
    play_ended(&s_play);
    return whole && (play_begun(&s_play, &s_project, EMBED_NULL) == PROJECT_READ);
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
        play_given(&s_play, s_out + (done * 2ULL), run, AUDIO_BITS);
        done += run;
    }
    right = right && ((done - EMBED_ATOMIC_LOAD(&s_play.after)) == s_play.made);
    check_that(right && (s_play.longest != 0ULL) && (s_play.longest <= s_play.busy) &&
                   (s_play.busy <= (s_play.longest * (s_play.made / PLAY_FRAMES))),
               "a play has the time that it took, and that of its slowest segment");
    check_that(right && (s_play.made > (SOUND_FRAMES + 4800u + PROJECT_QUIET_FRAMES)) && (s_play.gaps == 0ULL),
               "a play gives each frame of the project and of its tail, and then it ends");
    check_that(right && near(s_out, 0ULL, s_play.made) && (s_play.clipped == 0ULL),
               "the frames of a play are those of the render in 16 bits");
}

static void wide_checked(void)
{
    static embed_i32 s_wide[SOUND_FRAMES * 2u];
    embed_u64 past = 0ULL;
    int right = begun("project 1\naudio 1 noise.wav\nlevel 1 12\nlevel 0 12\npan 1 77\n");
    play_filled(&s_play);
    play_given(&s_play, s_wide, 1000u, AUDIO_WIDE_BITS);
    play_given(&s_play, s_wide + 2000u, SOUND_FRAMES - 1000u, AUDIO_WIDE_BITS);
    embed_u64 inside = 0ULL;
    for (embed_u32 at = 0u; at < (SOUND_FRAMES * 2u); at += 1u)
    {
        const int over = s_sound[at] > 0x7fffff;
        const int under = s_sound[at] < -0x800000;
        const embed_i32 held = over ? 0x7fffff : (under ? -0x800000 : s_sound[at]);
        past += (over || under) ? 1ULL : 0ULL;
        inside += ((held & 0xff) != 0) ? 1ULL : 0ULL;
        right = right && (s_wide[at] == (held * 256));
    }
    check_that(right && (past > 1000ULL) && (inside > 1000ULL) && (s_play.clipped == past),
               "the wide frames of a play have each bit of the render, and a sample past the top stays there");
}

static void gaps_checked(void)
{
    int right = begun("project 1\naudio 1 noise.wav\n");
    play_filled(&s_play);
    const embed_u32 whole = PLAY_FRAMES * PLAY_SEGMENTS;
    // the ring gives its frames and then 100 silent ones, and the next call goes on after the last of its frames
    play_given(&s_play, s_out, whole + 100u, AUDIO_BITS);
    int silent = 1;
    for (embed_u32 at = whole * 2u; at < ((whole + 100u) * 2u); at += 1u)
    {
        silent = silent && (s_out[at] == 0);
    }
    right = right && silent && (s_play.gaps == 100ULL) && near(s_out, 0ULL, whole);
    play_filled(&s_play);
    play_given(&s_play, s_out, 700u, AUDIO_BITS);
    check_that(right && near(s_out, whole, 700u) && (s_play.gaps == 100ULL),
               "frames that come too late are silent and have a count, and no frame is lost");
}

static void tops_checked(void)
{
    const int right = begun("project 1\naudio 1 noise.wav\nlevel 1 12\nlevel 0 12\n");
    play_filled(&s_play);
    play_given(&s_play, s_out, SOUND_FRAMES, AUDIO_BITS);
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
static int frames_taken(void *job)
{
    embed_u64 *const done = (embed_u64 *)job;
    while ((EMBED_ATOMIC_LOAD(&s_play.after) == 0u) && (*done < MOST_FRAMES))
    {
        const embed_u64 gaps = s_play.gaps;
        play_given(&s_play, s_out + (*done * 2ULL), 480u, AUDIO_BITS);
        // a gap is no frame of the project, and the next call goes over it
        *done += 480u - (s_play.gaps - gaps);
    }
    return 1;
}

static EmbedTicketRingSlot s_takers_jobs[2];
static JobWorkers s_takers = JOB_WORKERS_INIT(frames_taken, s_takers_jobs, 1u);

static void threads_checked(void)
{
    int right = begun("project 1\naudio 1 noise.wav 0.2\nreverb 2 plate\nsend 1 2 -6\n");
    embed_u64 done = 0ULL;
    right = right && (job_workers_started(&s_takers, 1u) != 0u);
    const embed_u32 ticket = right ? job_workers_push(&s_takers, &done) : 0u;
    while (right && (EMBED_ATOMIC_LOAD(&s_play.ended) == 0u))
    {
        play_filled(&s_play);
        platform_paused(1u);
    }
    if (right)
    {
        job_workers_waited(&s_takers, ticket);
    }
    check_that(right && ((done - EMBED_ATOMIC_LOAD(&s_play.after)) == s_play.made) && near(s_out, 0ULL, s_play.made),
               "a thread takes the frames of a play while another one makes them");
}

static MidiDevice s_keys;
static MidiDevice s_module;

static void live_checked(void)
{
    char path[PATH_MAX_LEN];
    play_ended(&s_play);
    project_ended(&s_project);
    int right = (project_live(&s_project, file_path("set.txt", path)) == PROJECT_READ) &&
                midi_device_joined(&s_module, s_keys.own, 1) &&
                (play_begun(&s_play, &s_project, &s_module) == PROJECT_READ);
    project_arrived(&s_project);
    // no multiple of the frames between two looks at the messages
    const embed_u32 whole = (PLAY_LIVE_FRAMES * 3u) + 96u;
    embed_i32 loud[2] = {0, 0};
    for (embed_u32 each = 0u; right && (each < 2u); each += 1u)
    {
        const MidiMessage note = {.status = 0x90u, .first = 60u, .second = 100u};
        right = (each == 0u) || midi_device_given(&s_keys, &note);
        // the server of a system can take a moment to give the message on
        for (embed_u32 waited = 0u; right && (loud[each] == 0) && (waited < ((each == 0u) ? 1u : 1000u)); waited += 1u)
        {
            platform_paused(waited != 0u ? 1u : 0u);
            play_given(&s_play, s_out, whole, AUDIO_BITS);
            for (embed_u32 at = 0u; at < (whole * 2u); at += 1u)
            {
                loud[each] |= s_out[at];
            }
        }
    }
    check_that(right && (loud[0] == 0) && (loud[1] != 0) && (s_play.gaps == 0ULL) &&
                   (EMBED_ATOMIC_LOAD(&s_play.ended) == 0u),
               "a key of a MIDI port sounds in the next frames of the play, which has no end");
}

static MusicRender s_sent;
static embed_u32 s_answer;

static int song_run(void *job)
{
    s_answer = music_sent((MusicRender *)job);
    return 1;
}

static EmbedTicketRingSlot s_senders_jobs[2];
static JobWorkers s_senders = JOB_WORKERS_INIT(song_run, s_senders_jobs, 1u);

static void sent_checked(void)
{
    // the notes are 48 ticks apart, which are 50 ms. An exclusive message and a tempo are between them
    static const embed_u8 s_song[] = {0u,    0xc0u, 5u,    0u,    0x90u, 60u,   100u, 48u,   0xf0u, 5u,    0x41u, 0x10u,
                                      0x42u, 0x12u, 0xf7u, 0u,    0xffu, 0x51u, 3u,   0x07u, 0xa1u, 0x20u, 0u,    0x90u,
                                      64u,   90u,   48u,   0x80u, 60u,   0u,    0u,   0xffu, 0x2fu, 0u};
    static const embed_u8 s_wanted[][2] = {{0xc0u, 5u}, {0x90u, 60u}, {0xf0u, 0u}, {0x90u, 64u}, {0x80u, 60u}};
    char path[PATH_MAX_LEN];
    song_file("sent.mid", s_song, EMBED_SIZEOF(s_song));
    s_sent = (MusicRender){.song = file_path("sent.mid", path), .port = s_keys.hears};
    const int sends = job_workers_started(&s_senders, 1u) != 0u;
    const embed_u32 ticket = sends ? job_workers_push(&s_senders, &s_sent) : 0u;
    int right = sends;
    embed_u32 count = 0u;
    embed_u32 ends = 0u;
    embed_u64 first = 0ULL;
    embed_u64 last = 0ULL;
    for (embed_u32 waited = 0u; right && (waited < 1000u) && (ends < 32u); waited += 1u)
    {
        MidiMessage message;
        while (midi_device_taken(&s_keys, &message))
        {
            if (count < 5u)
            {
                right = right && (message.status == s_wanted[count][0]) &&
                        ((message.status == 0xf0u) ? ((message.length == 5u) && (message.bytes[4] == 0xf7u))
                                                   : (message.first == s_wanted[count][1]));
                first = (count == 1u) ? platform_clock_ns() : first;
                last = platform_clock_ns();
                count += 1u;
                continue;
            }
            ends += ((message.status & 0xf0u) == 0xb0u) ? 1u : 0u;
        }
        platform_paused(1u);
    }
    if (sends)
    {
        job_workers_waited(&s_senders, ticket);
    }
    check_that(right && (s_answer == PROJECT_READ) && (count == 5u) && (ends == 32u),
               "a song goes to a MIDI port in its order, and each channel gets its keys up at the end");
    // the clock of a busy system can be late, and no message is early
    check_that((last - first) > 90000000ULL, "the messages of a song go out at their times");
    s_sent.port = "no such port";
    check_that(music_sent(&s_sent) == RENDER_NO_PORT, "a port that is not there is a refusal");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_folder("play", s_folder);
    files_made();
    frames_checked();
    wide_checked();
    gaps_checked();
    tops_checked();
    threads_checked();
    // on Windows a program has no port of its own, and nothing there plays into the check
    if (midi_device_opened(&s_keys) && midi_device_opened(&s_module) && (s_keys.own[0] != '\0'))
    {
        live_checked();
        sent_checked();
    }
    midi_device_closed(&s_module);
    midi_device_closed(&s_keys);
    play_ended(&s_play);
    project_ended(&s_project);
    return check_ended();
}

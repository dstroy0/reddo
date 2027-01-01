// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// project_test.c: the check of a project, its channels, its play and its render. A route of the text has a null test. A
// recording meets itself there with its sign turned, and nothing stays
//
// A project plays again in calls of many lengths, and each play gives the samples of the render. Each line that is no
// statement has a refusal with its place
#include "../../../../../../includes/reddo/music/render.h"
#include "memoria_operor/memoria_operor.h"
#include "song_files.h"

#define SOUND_FRAMES 6000u
#define PLAY_FRAMES 72000u

static MusicProject s_project;
static short s_sound[SOUND_FRAMES * 2u];
static embed_i32 s_out[PLAY_FRAMES * 2u];
static embed_i32 s_again[PLAY_FRAMES * 2u];
static embed_u32 s_random = 5u;

static embed_u32 random_next(void)
{
    s_random = (s_random * 1664525u) + 1013904223u;
    return s_random >> 8u;
}

// the project of `text`, which goes into the file project.rson
static embed_u32 project_text(const char *text)
{
    char path[PATH_MAX_LEN];
    project_ended(&s_project);
    text_file("project.rson", text);
    return project_read(&s_project, file_path("project.rson", path));
}

// the first frames of `s_project` into `out`, in calls of `most` frames at most
static int played(embed_i32 *out, embed_u32 most)
{
    int whole = 1;
    for (embed_u32 done = 0u; done < PLAY_FRAMES;)
    {
        const embed_u32 wanted = (most == 0u) ? PLAY_FRAMES : ((random_next() % most) + 1u);
        const embed_u32 run = (wanted < (PLAY_FRAMES - done)) ? wanted : (PLAY_FRAMES - done);
        whole = whole && (project_played(&s_project, out + (done * 2u), run) == PROJECT_READ);
        done += run;
    }
    return whole;
}

// the largest sample of the first frames of the project `text`, or 0xffffffff where it does not play
static embed_u32 peak_of(const char *text)
{
    if ((project_text(text) != PROJECT_READ) || !played(s_out, 0u))
    {
        return 0xffffffffu;
    }
    embed_u32 most = 0u;
    for (embed_u32 at = 0u; at < (PLAY_FRAMES * 2u); at += 1u)
    {
        const embed_u32 size = (embed_u32)((s_out[at] < 0) ? -s_out[at] : s_out[at]);
        most = (size > most) ? size : most;
    }
    return most;
}

static int same(void)
{
    return EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_out, .other = s_again, .bytes = EMBED_SIZEOF(s_out)) == 0;
}

static void files_made(void)
{
    embed_u32 noise = 9u;
    for (embed_u32 at = 0u; at < (SOUND_FRAMES * 2u); at += 1u)
    {
        noise = (noise * 1664525u) + 1013904223u;
        // 14 bits with a sign
        s_sound[at] = (short)((int)(noise >> 18u) - 8192);
    }
    flac_file("noise.flac", s_sound, SOUND_FRAMES);
    wave_file("noise.wav", s_sound, SOUND_FRAMES, 0u, 0u);
    text_file("noise.sfz", "<region> sample=noise.flac pitch_keycenter=60\n");
    text_file("turns.sfz", "<global> pitch_keycenter=60 seq_length=2\n<region> sample=noise.flac seq_position=1\n"
                           "<region> sample=noise.wav seq_position=2 tune=300\n");
    text_file("set.txt", "sounds 1\ntone 1 0 noise.sfz\ntone 2 0 turns.sfz\n");
    // Two channels with the programs 1 and 2. The notes are at ticks that no block of the module has. 480 ticks are
    // half of a second
    static const embed_u8 s_song[] = {0u,    0xc1u, 1u,   0u,   0x90u, 60u,   100u, 7u,  0x91u, 67u,   90u, 13u,
                                      0x91u, 64u,   127u, 29u,  0x90u, 55u,   80u,  3u,  0xe0u, 0u,    80u, 0x81u,
                                      5u,    0x91u, 67u,  111u, 50u,   0xb0u, 1u,   99u, 60u,   0x91u, 62u, 77u,
                                      0u,    60u,   99u,  100u, 0x80u, 60u,   0u,   0u,  0xffu, 0x2fu, 0u};
    song_file("song.mid", s_song, EMBED_SIZEOF(s_song));
}

static void routes_checked(void)
{
    const embed_u32 loud = peak_of("project 1\naudio 1 noise.wav\n");
    int right = loud > 0x1f0000u;
    for (embed_u32 at = 0u; at < (SOUND_FRAMES * 2u); at += 1u)
    {
        right = right && (s_out[at] == ((embed_i32)s_sound[at] * 256));
    }
    check_that(right && (project_end(&s_project) == SOUND_FRAMES), "an audio track gives its recording bit for bit");
    check_that(peak_of("project 1\naudio 1 noise.wav\naudio 2 noise.flac\nphase 2\n") == 0u,
               "a WAV file and a FLAC file leave nothing against each other");
    check_that(peak_of("project 1\nout 1 9\nout 9 30\naudio 1 noise.wav 0.125\naudio 2 noise.wav 0.125\nphase 2\n"
                       "group 9\ngroup 30\n") == 0u,
               "the way through two groups leaves nothing against the direct one, and a group can come later");
    check_that(peak_of("project 1\naudio 1 noise.wav\naudio 2 noise.wav\nphase 2\ngroup 3\nlevel 1 -144\n"
                       "send 1 3 0 pre\n") <= 2u,
               "a send from before the fader has the whole sound");
    check_that(peak_of("project 1\naudio 1 noise.wav\nmute 1\n") == 0u, "a channel that is off is silent");
    right = peak_of("project 1\naudio 1 noise.wav\naudio 2 noise.wav 1\nsolo 2\n") == loud;
    check_that(right && (s_out[0] == 0) && (s_out[96000] == ((embed_i32)s_sound[0] * 256)),
               "an audio track starts at its second, and a solo plays alone");
    right = peak_of("project 1\naudio 1 noise.wav\npan 1 100\n") == loud;
    for (embed_u32 at = 0u; at < SOUND_FRAMES; at += 1u)
    {
        right = right && (s_out[at * 2u] == 0);
    }
    const embed_u32 half = peak_of("project 1\naudio 1 noise.wav\nlevel 0 -6.02\n");
    check_that(right && (half > ((loud / 2u) - 64u)) && (half < ((loud / 2u) + 2048u)),
               "the pan and the level of the text go to the mixer");
}

// the same channels twice, the second ones turned, each pair through a reverb and a chorus of its own
static void effects_checked(void)
{
    check_that(peak_of("project 1\naudio 1 noise.wav\nlevel 1 -144\nreverb 2 hall2\nsend 1 2 0 pre\n") > 0x10000u,
               "a send to a reverb sounds");
    embed_u32 tail = 0u;
    for (embed_u32 at = SOUND_FRAMES + 24000u; at < PLAY_FRAMES; at += 1u)
    {
        tail |= (embed_u32)s_out[at * 2u];
    }
    check_that(tail != 0u, "the reverb goes on after the recording");
    check_that(peak_of("project 1\naudio 1 noise.wav\nlevel 1 -144\nreverb 2 plate\nchorus 3 flanger\nreverb 4 plate\n"
                       "chorus 5 flanger\nsend 1 2 -3 pre\nsend 1 4 -3 pre\nout 2 3\nout 4 5\nphase 5\n") == 0u,
               "two equal chains of effects leave nothing against each other");
}

static void plays_checked(void)
{
    static const char s_text[] = "project 1\nsounds 1 set.txt\ninstrument 1 song.mid 1 1\ninstrument 2 song.mid 1 2\n"
                                 "audio 3 noise.flac 0.3\ngroup 10\nreverb 20 hall1\nchorus 21 chorus3\nout 2 10\n"
                                 "out 3 10\nlevel 1 -3\npan 2 -40\npan 3 25\nsend 1 20 -9\nsend 10 20 -6.5 pre\n"
                                 "send 10 21 -12\nlevel 0 -1\n";
    int right = (project_text(s_text) == PROJECT_READ) && played(s_again, 0u);
    for (embed_u32 most = 1u; right && (most <= 5000u); most = (most * 7u) + 3u)
    {
        right = (project_text(s_text) == PROJECT_READ) && played(s_out, most) && same();
    }
    right = right && (project_text(s_text) == PROJECT_READ);
    s_project.mix.workers = 1u;
    right = right && played(s_out, 700u) && same();
    check_that(right, "a project plays the same for calls of each length and on one thread");
    // the render is the same again, and its file has those samples
    static MusicRender s_render;
    char path[2][PATH_MAX_LEN];
    s_render = (MusicRender){.project = file_path("project.rson", path[0]), .out = file_path("project.wav", path[1])};
    const embed_u32 answer = music_rendered(&s_render);
    const embed_u64 size = wave_read("project.wav");
    right = (answer == PROJECT_READ) && (size == (44ULL + (s_render.frames * 6ULL))) && (s_render.peak < 0x800000u) &&
            (s_render.peak > 0x10000u);
    for (embed_u64 at = 0ULL; right && (at < (PLAY_FRAMES * 2ULL)) && (at < (s_render.frames * 2ULL)); at += 1ULL)
    {
        right = wave_sample(at) == s_again[at];
    }
    check_that(right, "the play and the render of a project are the same samples");
}

// A recording that goes around has each frame at its place of the song, with none left out at a turn. A song of notes
// that goes around plays the same for calls of each length, and its later turns sound
static void cycles_checked(void)
{
    static const MusicCycle s_sounds = {1000ULL, 5001ULL};
    static const MusicCycle s_notes = {500ULL, 9011ULL};
    int right = project_text("project 1\naudio 1 noise.wav\n") == PROJECT_READ;
    project_cycled(&s_project, &s_sounds);
    right = right && played(s_out, 777u);
    for (embed_u32 at = 0u; right && (at < (PLAY_FRAMES * 2u)); at += 1u)
    {
        const embed_u64 from = cycle_frame(&s_sounds, at / 2u);
        right = s_out[at] == ((embed_i32)s_sound[(from * 2ULL) + (at & 1u)] * 256);
    }
    check_that(right, "a recording goes around in its cycle bit for bit");
    static const char s_text[] = "project 1\nsounds 1 set.txt\ninstrument 1 song.mid 1\n";
    right = project_text(s_text) == PROJECT_READ;
    project_cycled(&s_project, &s_notes);
    right = right && played(s_again, 0u) && (project_text(s_text) == PROJECT_READ);
    project_cycled(&s_project, &s_notes);
    right = right && played(s_out, 900u) && same();
    embed_i32 loud = 0;
    for (embed_u32 at = (PLAY_FRAMES - 8511u) * 2u; at < (PLAY_FRAMES * 2u); at += 1u)
    {
        loud |= s_out[at];
    }
    check_that(right && (loud != 0), "a song of notes goes around the same for calls of each length");
}

// A live instrument takes the messages of a song at its start, and it gives the samples of that song
static void live_checked(void)
{
    static const embed_u8 s_held[] = {0u,    0xc1u, 1u,  0u, 0x91u, 60u, 100u, 0u,    0xb1u, 10u,   20u,   0u,
                                      0x91u, 67u,   90u, 0u, 0x92u, 50u, 90u,  0x9eu, 0u,    0xffu, 0x2fu, 0u};
    static const embed_u8 s_messages[][3] = {
        {0xc1u, 1u, 0u}, {0x91u, 60u, 100u}, {0xb1u, 10u, 20u}, {0x91u, 67u, 90u}, {0x92u, 50u, 90u}};
    song_file("held.mid", s_held, EMBED_SIZEOF(s_held));
    int right = (project_text("project 1\nsounds 1 set.txt\ninstrument 4 held.mid 1 2\n") == PROJECT_READ) &&
                played(s_again, 0u);
    right = right &&
            (project_text("project 1\nsounds 1 set.txt\nlive 4 1 2\naudio 5 noise.wav\nmute 5\n") == PROJECT_READ) &&
            (s_project.live == 1u);
    project_arrived(&s_project);
    for (embed_u32 at = 0u; at < (EMBED_SIZEOF(s_messages) / 3u); at += 1u)
    {
        const MidiMessage message = {
            .status = s_messages[at][0], .first = s_messages[at][1], .second = s_messages[at][2]};
        project_message(&s_project, &message);
        // a note of a live instrument waits for its recording, and the one of a song does not
        project_arrived(&s_project);
    }
    right = right && played(s_out, 0u) && same();
    embed_i32 loud = 0;
    for (embed_u32 at = 0u; at < (PLAY_FRAMES * 2u); at += 1u)
    {
        loud |= s_out[at];
    }
    check_that(right && (loud != 0), "a live instrument gives the samples of a song with the same messages");
}

// a compressor whose key is silent changes nothing, and a loud key takes the sound down
static void compressor_checked(void)
{
    const int plain = (project_text("project 1\naudio 1 noise.wav\n") == PROJECT_READ) && played(s_again, 0u);
    const int silent = (project_text("project 1\naudio 1 noise.wav\naudio 2 noise.wav\ncompressor 3 -40 10 1 100\n"
                                     "out 1 3\nlevel 2 -144\nkey 2 3 0\n") == PROJECT_READ) &&
                       played(s_out, 0u) && same();
    check_that(plain && silent, "a compressor with a silent key leaves the sound bit for bit");
    const embed_u32 whole = peak_of("project 1\naudio 1 noise.wav 0.1\n");
    const embed_u32 down = peak_of("project 1\naudio 1 noise.wav 0.1\naudio 2 noise.wav\nlevel 2 -144\n"
                                   "compressor 3 -40 10 1 5000\nout 1 3\nkey 2 3 0 pre\n");
    check_that((down != 0u) && (down < (whole / 4u)), "a key from before its fader takes the other sound down");
}

static void instruments_checked(void)
{
    char path[2][PATH_MAX_LEN];
    project_ended(&s_project);
    int right =
        (project_plain(&s_project, file_path("song.mid", path[0]), file_path("set.txt", path[1])) == PROJECT_READ) &&
        played(s_again, 0u);
    right = right && (project_text("project 1\nsounds 4 set.txt\ninstrument 7 song.mid 4\n") == PROJECT_READ) &&
            played(s_out, 0u) && same();
    check_that(right, "a song alone and a project with one instrument are the same");
    // the channel 3 has no note, and the channels 1 and 2 have some each
    const embed_u32 first = peak_of("project 1\nsounds 1 set.txt\ninstrument 1 song.mid 1 1\n");
    const embed_u32 second = peak_of("project 1\nsounds 1 set.txt\ninstrument 1 song.mid 1 2\n");
    const embed_u32 third = peak_of("project 1\nsounds 1 set.txt\ninstrument 1 song.mid 1 3\n");
    check_that((first > 1000u) && (first != 0xffffffffu) && (second > 1000u) && (second != 0xffffffffu) &&
                   (third == 0u),
               "an instrument takes one channel of its song");
}

// whether the project `text` refuses with `answer` at the line `line` of the file `name`
static int refused(const char *text, embed_u32 answer, const char *name, embed_u32 line)
{
    char path[PATH_MAX_LEN];
    return (project_text(text) == answer) && (s_project.line == line) &&
           (EMBED_CALL(cellul.eq, CatenaFinitaCfg, .src = s_project.refused, .other = file_path(name, path),
                       .cap = MUSIC_PATH_BYTES) != 0);
}

static void refusals_checked(void)
{
    static const char *const s_lines[] = {
        "sounds 1 set.txt\n",
        "audio 1 noise.wav\n",
        "audio 0 noise.wav\n",
        "audio 256 noise.wav\n",
        "audio 2\n",
        "audio 2 a.wav -1\n",
        "group 2 3\n",
        "reverb 2 hall9\n",
        "chorus 2 hall1\n",
        "level 2 0\n",
        "level 1 12.5\n",
        "pan 1 101\n",
        "out 1 2\n",
        "out 0 1\n",
        "send 1 1\n",
        "send 1 0 0 post\n",
        "instrument 2 song.mid 2\n",
        "instrument 2 song.mid 1 17\n",
        "compressor 2 -20 4 5\n",
        "compressor 2 -20 0.5 5 100\n",
        "compressor 2 -20 4 0 100\n",
        "key 1 0 0\n",
        "live 2\n",
        "live 2 2\n",
        "live 2 1 17\n",
        "live 1 1\n",
        "mute\n",
        "noise 1\n",
        "project 1\n",
    };
    int right = 1;
    for (embed_u32 at = 0u; at < (EMBED_SIZEOF(s_lines) / EMBED_SIZEOF(s_lines[0])); at += 1u)
    {
        char text[256];
        VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
        mmgr_line_put(&line, "project 1\n# a comment\nsounds 1 set.txt\naudio 1 noise.wav\n\n");
        mmgr_line_put(&line, s_lines[at]);
        (void)mmgr_line_finish(&line);
        if (!refused(text, PROJECT_LINE, "project.rson", 6u))
        {
            check_that(0, s_lines[at]);
            right = 0;
        }
    }
    check_that(right, "each line that is no statement has a refusal with its place");
    bytes_file("slow.wav", s_flac_file, 0ULL);
    wave_file("slow.wav", s_sound, SOUND_FRAMES, 0u, 0u);
    // the rate of a WAV file is its byte 24, and 44100 has the bytes 44 and ac
    s_flac_file[24] = 0x44u;
    s_flac_file[25] = 0xacu;
    bytes_file("slow.wav", s_flac_file, 44ULL + (SOUND_FRAMES * 4ULL));
    text_file("bad.txt", "sounds 1\nnoise\n");
    check_that(refused("project 1\naudio 1 slow.wav\n", PROJECT_RATE, "slow.wav", 0u) &&
                   refused("project 1\naudio 1 none.wav\n", PROJECT_UNREAD, "none.wav", 0u) &&
                   refused("project 1\naudio 1 set.txt\n", PROJECT_RECORDING, "set.txt", 0u) &&
                   refused("project 1\nsounds 1 bad.txt\n", PROJECT_SOUNDS, "bad.txt", 2u) &&
                   refused("project 1\nsounds 1 set.txt\ninstrument 1 set.txt 1\n", PROJECT_SONG, "set.txt", 0u),
               "a file that does not read has a refusal with its path");
    check_that(refused("project 1\ngroup 1\ngroup 2\nout 1 2\nsend 2 1 -6\n", PROJECT_CIRCLE, "project.rson", 0u) &&
                   refused("noise\n", PROJECT_LINE, "project.rson", 1u) &&
                   refused("project 1\ngroup 1\ngroup 2\nkey 1 2 0\n", PROJECT_LINE, "project.rson", 4u),
               "a circle has a refusal, and so have a text that is no project and a key to a group");
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    check_folder("project", s_folder);
    files_made();
    routes_checked();
    effects_checked();
    plays_checked();
    cycles_checked();
    instruments_checked();
    live_checked();
    compressor_checked();
    refusals_checked();
    project_ended(&s_project);
    return check_ended();
}

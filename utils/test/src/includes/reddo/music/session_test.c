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

// the session with the project `text`, which goes into the file project.rson
static int opened(const char *text)
{
    char path[PATH_MAX_LEN];
    text_file("project.rson", text);
    return session_read(&s_session, file_path("project.rson", path)) == PROJECT_READ;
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

// the song of the session with its own bytes and `note`, where it is not EMBED_NULL, or without its key at `cut`
static int song_changed(TrackSong *next, const MidiNote *note, embed_u64 cut)
{
    static embed_u8 s_bytes[4096];
    const MidiSong *const song = &s_session.song[1];
    embed_u32 size = 0u;
    const unsigned int edited = (note != EMBED_NULL)
                                    ? midi_note_put(song, note, s_bytes, EMBED_SIZEOF(s_bytes), &size)
                                    : midi_note_cut(song, 0u, 64u, cut, s_bytes, EMBED_SIZEOF(s_bytes), &size);
    *next = (TrackSong){.channel = 1u};
    next->text = g_platform_guard->persistent_buf_alloc(size + 1u, g_game_owner);
    if ((edited != MIDI_READ) || (next->text == EMBED_NULL))
    {
        return 0;
    }
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = next->text, .src = s_bytes, .bytes = size);
    return track_song_read(&next->song, next->text, size) == PROJECT_READ;
}

// the cells of `next`, which has the older song after a change
static void song_freed(const TrackSong *next)
{
    g_platform_guard->buf_release(next->song.events, g_game_owner);
    g_platform_guard->buf_release(next->text, g_game_owner);
}

// A song that changes while it plays. The note comes at the tick 120, and that is the frame 6000
static void swapped_checked(void)
{
    static const char s_project[] = "project 1\nsounds 1 set.txt\ninstrument 1 song.mid 1\n";
    const MidiNote note = {.channel = 0u, .key = 67u, .velocity = 110u, .tick = 120u, .ticks = 30u};
    MusicProject *const project = &s_session.project;
    TrackSong next;
    int right = opened(s_project) && song_changed(&next, &note, 0ULL);
    if (!right)
    {
        check_that(0, "a song takes a change");
        return;
    }
    track_song_put(project->track[1], &next);
    song_freed(&next);
    right = played(s_whole, 0ULL, PART_FRAMES);
    right = opened(s_project) && right && song_changed(&next, &note, 0ULL) && played(s_part, 0ULL, 5500u);
    track_song_put(project->track[1], &next);
    song_freed(&next);
    right = right && (project_played(project, s_part + (5500u * 2u), PART_FRAMES - 5500u) == PROJECT_READ);
    check_that(right && same(s_part, s_whole, PART_FRAMES),
               "a song that changes while it plays has the samples of the changed file");
    // the second note is down from the frame 4800 to the frame 7200
    right = opened(s_project) && song_changed(&next, EMBED_NULL, 96ULL) && played(s_part, 0ULL, 5500u);
    const embed_u64 *const sounding = project->track[1]->sounding[0];
    const int down = (sounding[0] == 0ULL) && (sounding[1] == 1ULL);
    track_song_put(project->track[1], &next);
    song_freed(&next);
    check_that(right && down && (sounding[0] == 0ULL) && (sounding[1] == 0ULL),
               "a note that goes away while it sounds lifts its key");
    session_ended(&s_session);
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

// The nanoseconds of `turns` starts of the song with a stop after each one, with no time of a pause in them. A stop
// comes `least` ms after its start and up to 7 ms more. 0 where one did not go
static embed_u64 stops_timed(embed_u32 turns, embed_u32 least)
{
    embed_u64 sum = 0ULL;
    int right = 1;
    for (embed_u32 at = 0u; at < turns; at += 1u)
    {
        const embed_u64 start = platform_clock_ns();
        right = right && (session_rolled(&s_session, 1u) == PROJECT_READ);
        sum += platform_clock_ns() - start;
        platform_paused(least + (at % 8u));
        const embed_u64 stop = platform_clock_ns();
        right = right && (session_rolled(&s_session, 0u) == PROJECT_READ);
        sum += platform_clock_ns() - stop;
    }
    return right ? sum : 0ULL;
}

// A stop can come while the output still opens. CoreAudio opens and closes an output inside the call. Thus the limit is
// the time of the same starts and stops with an open output, and the 4 s past it are a wait
static void stops_checked(void)
{
    char text[160];
    VerbaLinea line = mmgr_line_over(text, EMBED_SIZEOF(text));
    const int located = session_located(&s_session, 0ULL) == PROJECT_READ;
    const embed_u64 settled = stops_timed(8u, 200u) * 5ULL;
    const embed_u64 early = stops_timed(40u, 0u);
    mmgr_line_put(&line, "a stop right after the start of a song takes no wait, ms of 40: ");
    mmgr_line_decimal(&line, early / 1000000ULL, 1u);
    mmgr_line_put(&line, ", with an open output: ");
    mmgr_line_decimal(&line, settled / 1000000ULL, 1u);
    (void)mmgr_line_finish(&line);
    check_that(located && (settled != 0ULL) && (early != 0ULL) && (early < (settled + (4ULL * 1000000000ULL))), text);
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
    // the same bytes again and again, as a person changes one note after the other
    static embed_u8 s_same[4096];
    const embed_u32 length = s_session.song[1].length;
    const embed_u64 open = s_session.begun;
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_same, .src = s_session.song[1].bytes, .bytes = length);
    for (embed_u32 at = 0u; at < 20u; at += 1u)
    {
        right = right && (session_song_given(&s_session, 1u, s_same, length) == PROJECT_READ);
    }
    (void)watched(6u);
    check_that(right && (s_session.begun == open) && (s_session.sounds == 1u) && (s_session.given == EMBED_NULL),
               "the output stays open while its song changes, and the play gives each old song back");
    for (embed_u32 at = 0u; at < (PLAY_TURNS * 2u); at += 1u)
    {
        right = right && (session_song_given(&s_session, 1u, s_same, length) == PROJECT_READ);
    }
    // the last songs wait for an output that begins anew, and it has 5 s to start
    for (embed_u32 at = 0u; (at < 500u) && (s_session.given != EMBED_NULL); at += 1u)
    {
        (void)watched(1u);
    }
    check_that(right && (s_session.sounds == 1u) && (s_session.given == EMBED_NULL),
               "a session takes more songs at once than its play has room for");
    right = (session_keyed(&s_session, MIX_MASTER) == PROJECT_READ) && (s_session.rolls == 1u);
    for (embed_u32 at = 0u; (at < 20u) && (s_session.rolls != 0u); at += 1u)
    {
        right = right && (watched(50u) == PROJECT_READ);
    }
    check_that(right && (s_session.rolls == 0u) && !session_struck(&s_session, 0x90u, 60u, 100u),
               "a song goes on without the keys, and the session stops at its end");
    songs_checked();
    stops_checked();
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
    swapped_checked();
    session_checked();
    session_ended(&s_session);
    return check_ended();
}

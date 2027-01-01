// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// music_test.c: the check of the music, the ambience and the jingles of a game. Each action reads with its values, and
// the world keeps it as an order of its step. The check then puts the orders into the mixer of a runner with no device
// and mixes them itself.
//
// The music goes round its loop, and a play of the same music goes on with its new volume. A jingle holds the music. A
// WAV file gives the loop of its chunk `smpl`, at the rate of the mixer
#include "../../../../../../includes/reddo/reddo2d/runner_internal.h"
#include "../../../../../../includes/reddo/reddo2d/sound_file.h"
#include "../../../check/check.h"
#include "platform/platform.h"

#define MUSIC_FRAMES 4800u

static double s_cell[1u << 16u];
static Reddo2dRunner s_runner;
static embed_i16 s_song[MUSIC_FRAMES * AUDIO_CHANNELS];
static embed_i16 s_tune[200u * AUDIO_CHANNELS];
static embed_i16 s_out[MUSIC_FRAMES * AUDIO_CHANNELS];

// the front of each game of the check, with the sound 0 for the music and the sound 1 for a jingle. The sound 2 has
// half of its strength
#define CHECK_HEAD                                                                                                     \
    "game g\nspeed 60\nsound song a.wav\nsound tune b.wav\nsound whisper a.wav volume 0.5\nkey.A.pressed "

// the length of a terminated text of the check, a few thousand bytes at most
static unsigned int length_of(const char *text)
{
    return (unsigned int)EMBED_CALL(cellul.len, CatenaFinitaCfg, .src = text, .cap = 1u << 16u);
}

// the answer of a game whose key `A` does `action`, with its world begun where it reads
static unsigned int read_of(const char *action)
{
    static char text[2048];
    Reddo2dGame *const game = &s_runner.play.game;
    Reddo2dGameCounts counts;
    unsigned int line = 0u;
    VerbaLinea out = mmgr_line_over(text, EMBED_SIZEOF(text));
    mmgr_line_put(&out, CHECK_HEAD);
    mmgr_line_put(&out, action);
    mmgr_line_put(&out, "\n");
    if ((mmgr_line_finish(&out) == 0u) ||
        (EMBED_CALL(reddo2d_game.counted, Reddo2dGameCfg, .text = text, .length = length_of(text),
                    .counts_out = &counts) != REDDO2D_READ) ||
        (EMBED_CALL(reddo2d_game.bytes, Reddo2dGameCfg, .counts = &counts) > EMBED_SIZEOF(s_cell)))
    {
        return REDDO2D_NO_CELL;
    }
    EMBED_CALL(reddo2d_game.laid, Reddo2dGameCfg, .counts = &counts, .cell = s_cell, .game = game);
    const unsigned int answer = EMBED_CALL(reddo2d_game.read, Reddo2dGameCfg, .text = text, .length = length_of(text),
                                           .game = game, .owner = g_view_owner, .line_out = &line);
    return (answer == REDDO2D_READ)
               ? EMBED_CALL(reddo2d_world.begun, Reddo2dWorldCfg, .world = &s_runner.world, .game = game)
               : answer;
}

// The order that `action` gives in a step, which goes into the mixer of the runner
static const Reddo2dSoundOrder *ordered(const char *action)
{
    check_that(read_of(action) == REDDO2D_READ, action);
    EMBED_CALL(reddo2d_world.keyed, Reddo2dWorldCfg, .world = &s_runner.world, .name = "A", .down = 1u);
    (void)EMBED_CALL(reddo2d_world.stepped, Reddo2dWorldCfg, .world = &s_runner.world);
    runner_sounds_put(&s_runner, 0);
    return &s_runner.world.sound_played[0];
}

// `count` frames of the mixer of the runner
static void mixed(unsigned int count)
{
    EMBED_CALL(audio.mixed, AudioCfg, .mixer = &s_runner.mixer, .out = s_out, .count = count);
}

static void grammar_checked(void)
{
    check_that(
        (read_of("music.play(song)") == REDDO2D_READ) && (read_of("music.play(s song 0.5 1.5 -1 2)") == REDDO2D_READ) &&
            (read_of("audio_play_sound(tune 0.5 2 1)") == REDDO2D_READ) &&
            (read_of("ambience.volume(ms 0.3 500)") == REDDO2D_READ) && (read_of("music.stop(s 2)") == REDDO2D_READ) &&
            (read_of("music.keep") == REDDO2D_READ) && (read_of("music.resume") == REDDO2D_READ) &&
            (read_of("sounds.stop") == REDDO2D_READ) && (read_of("jingle.play(tune)") == REDDO2D_READ),
        "each action of a sound reads");
    check_that((read_of("music.play(gone)") == REDDO2D_NAME_UNKNOWN) &&
                   (read_of("music.play(song 1.5)") == REDDO2D_RANGE) &&
                   (read_of("music.play(song 1 0)") == REDDO2D_RANGE) &&
                   (read_of("music.play(song 1 1 2)") == REDDO2D_RANGE) &&
                   (read_of("music.play(s song 0.5)") == REDDO2D_UNKNOWN) &&
                   (read_of("music.play") == REDDO2D_WORD_COUNT) && (read_of("music.volume") == REDDO2D_WORD_COUNT) &&
                   (read_of("audio_play_sound(tune 1 1 0 20)") == REDDO2D_WORD_COUNT) &&
                   (read_of("music.keep(2)") == REDDO2D_WORD_COUNT) && (read_of("jingle.keep") == REDDO2D_UNKNOWN),
               "a value past its range, a time with no place and a word too many are refusals");
}

static void orders_checked(void)
{
    for (unsigned int at = 0u; at < (MUSIC_FRAMES * AUDIO_CHANNELS); at += 1u)
    {
        s_song[at] = 8000;
    }
    for (unsigned int at = 0u; at < (200u * AUDIO_CHANNELS); at += 1u)
    {
        s_tune[at] = 100;
    }
    static AudioSound sounds[3];
    sounds[0] = (AudioSound){s_song, MUSIC_FRAMES, 0u, 0u};
    sounds[1] = (AudioSound){s_tune, 200u, 0u, 0u};
    sounds[2] = sounds[0];
    EMBED_CALL(audio.mixer_begun, AudioCfg, .mixer = &s_runner.mixer, .sounds = sounds, .sounds_count = 3u);
    // the runner puts its orders where its device is open, and the check is the device
    s_runner.device.open = 1u;
    const Reddo2dSoundOrder *const order = ordered("music.play(s song 0.5 1 -1 0.5)");
    check_that((order->kind == REDDO2D_AUDIO_PLAY) && (order->deck == REDDO2D_DECK_MUSIC) && (order->sound == 0u) &&
                   (order->volume == REDDO2D_FIXED(1) / 2) && (order->balance == -REDDO2D_FIXED(1)) &&
                   (order->steps == 30),
               "an order has the values of its line, and the steps of its time");
    mixed(MUSIC_FRAMES);
    const int half = s_out[0];
    for (unsigned int pass = 0u; pass < 5u; pass += 1u)
    {
        mixed(MUSIC_FRAMES);
    }
    check_that((half == 0) && (s_out[0] == 4000) && (s_out[1] == 0) && (s_runner.mixer.voices == 1u),
               "the music fades in, goes round and has its volume and its balance");
    mixed(100u);
    (void)ordered("music.play(song 1)");
    mixed(1u);
    check_that((s_out[0] == 8000) && (s_runner.mixer.voice[0].at == 101u),
               "a play of the same music goes on with the new volume");
    (void)ordered("jingle.play(tune)");
    mixed(200u);
    check_that((s_out[0] == 100) && (s_out[398] == 100) && (s_runner.mixer.voices == 1u) &&
                   (s_runner.mixer.voice[0].at == 101u),
               "the music waits while a jingle plays");
    mixed(AUDIO_FADE_BACK / 10u);
    mixed(1u);
    check_that((s_out[0] > 700) && (s_out[0] < 900), "and then it fades in again");
    (void)ordered("music.keep");
    (void)ordered("ambience.play(song 0.25)");
    (void)ordered("music.stop");
    mixed(1u);
    check_that((s_out[0] == 2000) && (s_runner.mixer.voices == 1u),
               "the ambience plays beside the music, and on after it");
    (void)ordered("ambience.volume(0.5)");
    (void)ordered("music.resume");
    mixed(1u);
    check_that((s_runner.mixer.voices == 2u) && (s_out[0] == (4000 + 8000)), "the music that a game kept plays again");
    (void)ordered("audio_play_sound(tune 0.5 2)");
    mixed(1u);
    check_that(s_runner.mixer.voices == 3u, "a sound plays beside them");
    runner_sounds_stopped(&s_runner);
    mixed(1u);
    check_that((s_runner.mixer.voices == 0u) && (s_out[0] == 0), "a game that begins again has no sound of before");
}

// the sound whose line has a volume, after orders_checked put its sounds into the mixer
static void volumes_checked(void)
{
    (void)ordered("audio_play_sound(whisper)");
    mixed(1u);
    check_that(s_out[0] == 4000, "a sound plays at the volume of its line");
    (void)ordered("sounds.stop");
    (void)ordered("music.play(whisper 0.5)");
    mixed(1u);
    check_that(s_out[0] == 2000, "the volume of a play goes by the volume of the line");
    (void)ordered("music.volume(1)");
    mixed(1u);
    check_that(s_out[0] == 4000, "a new volume of the music goes by it too");
    (void)ordered("music.keep");
    (void)ordered("music.play(song)");
    mixed(1u);
    const int other = s_out[0];
    (void)ordered("music.resume");
    (void)ordered("music.volume(0.5)");
    mixed(1u);
    check_that((other == 8000) && (s_out[0] == 2000), "and so does the music that a game kept and plays again");
    runner_sounds_stopped(&s_runner);
    check_that((read_of("game.end\nsound loud c.wav volume 1.5") == REDDO2D_RANGE) &&
                   (read_of("game.end\nsound loud c.wav volume high") == REDDO2D_NUMBER) &&
                   (read_of("game.end\nsound loud c.wav volume") == REDDO2D_WORD_COUNT) &&
                   (read_of("game.end\nsound loud c.wav volume 0") == REDDO2D_READ),
               "the volume of a line is a number from 0 to 1");
}

// the number `value` put at `bytes` in `count` bytes, its low byte first
static void number_put(unsigned char *bytes, unsigned int value, unsigned int count)
{
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        // the low byte of a number is its first byte
        bytes[at] = (unsigned char)((value >> (8u * at)) & 0xffu);
    }
}

// A WAV file of 100 frames at 24000 a second, one channel of 16 bits, whose loop goes from the frame 10 to the frame 59
static void loop_checked(void)
{
    static unsigned char s_wave[12u + 24u + 68u + 8u + 200u];
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_wave, .src = "RIFF    WAVEfmt ", .bytes = 16u);
    number_put(s_wave + 4u, (unsigned int)EMBED_SIZEOF(s_wave) - 8u, 4u);
    number_put(s_wave + 16u, 16u, 4u);
    number_put(s_wave + 20u, 1u, 2u);
    number_put(s_wave + 22u, 1u, 2u);
    number_put(s_wave + 24u, 24000u, 4u);
    number_put(s_wave + 28u, 48000u, 4u);
    number_put(s_wave + 32u, 2u, 2u);
    number_put(s_wave + 34u, 16u, 2u);
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_wave + 36u, .src = "smpl", .bytes = 4u);
    number_put(s_wave + 40u, 60u, 4u);
    number_put(s_wave + 44u + 28u, 1u, 4u);
    number_put(s_wave + 44u + 36u + 8u, 10u, 4u);
    number_put(s_wave + 44u + 36u + 12u, 59u, 4u);
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = s_wave + 104u, .src = "data", .bytes = 4u);
    number_put(s_wave + 108u, 200u, 4u);
    static char s_root[PATH_MAX_LEN];
    static char s_path[PATH_MAX_LEN];
    check_folder("music_tree", s_root);
    VerbaLinea line = mmgr_line_over(s_path, EMBED_SIZEOF(s_path));
    mmgr_line_put(&line, s_root);
    mmgr_line_put(&line, "/loop.wav");
    (void)mmgr_line_finish(&line);
    (void)platform_file_written(s_path, s_wave, EMBED_SIZEOF(s_wave));
    AudioSound sound = {0};
    void *cell = EMBED_NULL;
    const unsigned int answer = EMBED_CALL(reddo2d_sound_file.read, Reddo2dSoundFileCfg, .path = s_path,
                                           .sound_out = &sound, .cell_out = &cell, .owner = g_view_owner);
    check_that((answer == REDDO2D_READ) && (sound.loop_start == 20u) && (sound.loop_end == 120u) &&
                   (sound.count >= 199u),
               "the loop of a file goes to the rate of the mixer");
    if (cell != EMBED_NULL)
    {
        g_platform_guard->buf_release(cell, g_view_owner);
    }
}

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    grammar_checked();
    orders_checked();
    volumes_checked();
    loop_checked();
    return check_ended();
}

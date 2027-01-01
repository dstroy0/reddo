// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// audio_test.c: the check of the sound. A WAV file of 16 bits in two channels at the rate of the mixer reads as it is.
// A file of 8 bits in one channel at half the rate reads to both channels, with a frame between each two. The walk
// passes over a chunk of an odd count and its pad. A recording of 8 to 32 bits keeps its rate, in 24 bits. A file that
// is not RIFF, a format that the read does not take, and a chunk past the end each refuse.
//
// The mixer adds each voice at its gain and clamps the sum to 16 bits. A sound that ends gives back its voice. Where
// all voices play, an order takes the voice furthest into its sound. A full ring refuses an order. A muted mixer gives
// silence, and its voices go on. A paused mixer gives silence, and its voices stay where they are.
//
// The lanes give the same bits as the scalar form over many orders and many counts of frames. Last, the device of the
// system plays a sound of silence where the system has an output, and its close stops its thread
#include "../../../../../../includes/reddo/audio/audio_device.h"
#include "../../../check/check.h"
#include "platform/platform.h"

// the bytes of the WAV files that the checks write, and the frames of the sounds of the mixer
#define WAVE_TEST_BYTES 512u
#define MIX_TEST_FRAMES 4096u
#define MIX_TEST_SOUNDS 4u

// The frames of the sound of silence of the device, a second. Then the longest wait for the output, and the frames
// that the output takes in that wait at the least, a tenth of a second
#define DEVICE_TEST_FRAMES AUDIO_RATE
#define DEVICE_TEST_WAIT_MS 1000u
#define DEVICE_TEST_GIVEN (AUDIO_RATE / 10u)

// A WAV file under construction: its bytes and the count of them
typedef struct
{
    unsigned char bytes[WAVE_TEST_BYTES];
    unsigned int at;
} WaveText;

// the number `value` of `bytes` bytes, low byte first, at the end of `text`
static void wave_number(WaveText *text, unsigned int value, unsigned int bytes)
{
    for (unsigned int at = 0u; at < bytes; at += 1u)
    {
        // each byte is the next 8 bits of the number
        text->bytes[text->at] = (unsigned char)(value >> (8u * at));
        text->at += 1u;
    }
}

// the 4 bytes of `id` at the end of `text`
static void wave_id(WaveText *text, const char *id)
{
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &text->bytes[text->at], .src = id, .bytes = 4u);
    text->at += 4u;
}

// The head of RIFF and the chunk `fmt ` of `format`, `channels`, `rate` and `bits` begun in `text`. With `odd`, a
// chunk `LIST` of 3 bytes and its pad come after it. The end of the file sets the count of RIFF
static void wave_begun(WaveText *text, unsigned int format, unsigned int channels, unsigned int rate, unsigned int bits,
                       int odd)
{
    text->at = 0u;
    wave_id(text, "RIFF");
    wave_number(text, 0u, 4u);
    wave_id(text, "WAVE");
    wave_id(text, "fmt ");
    wave_number(text, 16u, 4u);
    wave_number(text, format, 2u);
    wave_number(text, channels, 2u);
    wave_number(text, rate, 4u);
    wave_number(text, rate * channels * (bits / 8u), 4u);
    wave_number(text, channels * (bits / 8u), 2u);
    wave_number(text, bits, 2u);
    if (odd)
    {
        wave_id(text, "LIST");
        wave_number(text, 3u, 4u);
        wave_number(text, 0x616263u, 3u);
        wave_number(text, 0u, 1u);
    }
}

// the chunk `data` of the `bytes` bytes at `data` at the end of `text`, and the count of RIFF set
static void wave_ended(WaveText *text, const unsigned char *data, unsigned int bytes)
{
    wave_id(text, "data");
    wave_number(text, bytes, 4u);
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = &text->bytes[text->at], .src = data, .bytes = bytes);
    text->at += bytes;
    const unsigned int whole = text->at;
    text->at = 4u;
    wave_number(text, whole - 8u, 4u);
    text->at = whole;
}

// the answer of a read of `text` into `frames`, with its count of frames in `count`
static unsigned int wave_taken(const WaveText *text, embed_i16 *frames, unsigned int *count)
{
    unsigned int answer =
        EMBED_CALL(audio.wave_counted, AudioCfg, .text = text->bytes, .length = text->at, .frames_out = count);
    answer = (answer == AUDIO_READ) ? EMBED_CALL(audio.wave_read, AudioCfg, .text = text->bytes, .length = text->at,
                                                 .frames = frames, .frames_count = *count)
                                    : answer;
    return answer;
}

static void waves_checked(void)
{
    WaveText text;
    embed_i16 frames[64];
    unsigned int count = 0u;
    static const unsigned char s_whole[16] = {0x01, 0x00, 0xff, 0xff, 0x00, 0x80, 0xff, 0x7f,
                                              0x10, 0x00, 0x20, 0x00, 0x30, 0x00, 0x40, 0x00};
    wave_begun(&text, 1u, 2u, AUDIO_RATE, 16u, 0);
    wave_ended(&text, s_whole, EMBED_SIZEOF(s_whole));
    check_that((wave_taken(&text, frames, &count) == AUDIO_READ) && (count == 4u) && (frames[0] == 1) &&
                   (frames[1] == -1) && (frames[2] == -32768) && (frames[3] == 32767) && (frames[7] == 64),
               "a WAV file of 16 bits in two channels at the rate of the mixer reads as it is");
    static const unsigned char s_half[3] = {0u, 128u, 255u};
    wave_begun(&text, 1u, 1u, AUDIO_RATE / 2u, 8u, 1);
    wave_ended(&text, s_half, EMBED_SIZEOF(s_half));
    check_that((wave_taken(&text, frames, &count) == AUDIO_READ) && (count == 5u) && (frames[0] == -32768) &&
                   (frames[1] == -32768) && (frames[2] == -16384) && (frames[4] == 0) && (frames[6] == 16256) &&
                   (frames[8] == 32512) && (frames[9] == 32512),
               "a file of 8 bits in one channel at half the rate reads to both channels, a frame between each two, "
               "past a chunk of an odd count");
    WaveText none = {.at = 12u};
    EMBED_CALL(memor.cpy, MemoriaCfg, .dst = none.bytes, .src = "RIFX\0\0\0\0WAVE", .bytes = 12u);
    check_that(wave_taken(&none, frames, &count) == AUDIO_NOT_WAVE, "a file that is not RIFF refuses");
    wave_begun(&text, 3u, 2u, AUDIO_RATE, 16u, 0);
    wave_ended(&text, s_whole, EMBED_SIZEOF(s_whole));
    const unsigned int floating = wave_taken(&text, frames, &count);
    wave_begun(&text, 1u, 2u, AUDIO_RATE, 24u, 0);
    wave_ended(&text, s_whole, 12u);
    check_that((floating == AUDIO_FORMAT) && (wave_taken(&text, frames, &count) == AUDIO_FORMAT),
               "a format of floats, or of 24 bits, refuses");
    wave_begun(&text, 1u, 2u, AUDIO_RATE, 16u, 0);
    wave_ended(&text, s_whole, EMBED_SIZEOF(s_whole));
    text.at -= 4u;
    check_that(wave_taken(&text, frames, &count) == AUDIO_NOT_WAVE, "a chunk past the end of the file refuses");
    wave_begun(&text, 1u, 1u, AUDIO_RATE, 8u, 0);
    wave_ended(&text, s_half, EMBED_SIZEOF(s_half));
    wave_id(&text, "INFO");
    wave_number(&text, 5u, 4u);
    wave_number(&text, 0x01020304u, 4u);
    check_that((wave_taken(&text, frames, &count) == AUDIO_READ) && (count == 3u) && (frames[4] == 32512),
               "a file with no pad after its samples of an odd count reads, though its next chunk is out of place");
}

// A WAV file of `bits` bits in one channel with the `bytes` bytes at `data` read as a recording into `wide`. The answer
// is 1 where it has `count` samples at its own rate
static int recording_taken(unsigned int bits, const unsigned char *data, unsigned int bytes, unsigned int count,
                           embed_i32 *wide)
{
    WaveText text;
    AudioTold told = {0};
    wave_begun(&text, 1u, 1u, 44100u, bits, 1);
    wave_ended(&text, data, bytes);
    return (EMBED_CALL(audio.wave_told, AudioCfg, .text = text.bytes, .length = text.at, .told = &told) ==
            AUDIO_READ) &&
           (told.rate == 44100u) && (told.channels == 1u) && (told.count == count) &&
           (EMBED_CALL(audio.wave_samples, AudioCfg, .text = text.bytes, .length = text.at, .wide = wide) ==
            AUDIO_READ);
}

static void recordings_checked(void)
{
    embed_i32 wide[4] = {0};
    static const unsigned char s_bytes[3] = {0u, 128u, 255u};
    check_that(recording_taken(8u, s_bytes, 3u, 3u, wide) && (wide[0] == -8388608) && (wide[1] == 0) &&
                   (wide[2] == 8323072),
               "a recording of 8 bits has its samples in 24 bits");
    static const unsigned char s_deep[9] = {0x01, 0x00, 0x00, 0xff, 0xff, 0xff, 0x00, 0x00, 0x80};
    check_that(recording_taken(24u, s_deep, 9u, 3u, wide) && (wide[0] == 1) && (wide[1] == -1) && (wide[2] == -8388608),
               "a recording of 24 bits reads with no loss");
    static const unsigned char s_deepest[8] = {0xff, 0xff, 0xff, 0x7f, 0x00, 0xff, 0xff, 0xff};
    check_that(recording_taken(32u, s_deepest, 8u, 2u, wide) && (wide[0] == 8388607) && (wide[1] == -1),
               "a recording of 32 bits comes down to 24 bits");
    // the floats 0.5, -1, 1.5 and 2^-23, low byte first
    static const unsigned char s_floats[16] = {0x00, 0x00, 0x00, 0x3f, 0x00, 0x00, 0x80, 0xbf,
                                               0x00, 0x00, 0xc0, 0x3f, 0x00, 0x00, 0x00, 0x34};
    WaveText text;
    AudioTold told = {0};
    wave_begun(&text, 3u, 1u, 44100u, 32u, 0);
    wave_ended(&text, s_floats, 16u);
    check_that(
        (EMBED_CALL(audio.wave_samples, AudioCfg, .text = text.bytes, .length = text.at, .wide = wide) == AUDIO_READ) &&
            (wide[0] == 4194304) && (wide[1] == -8388607) && (wide[2] == 8388607) && (wide[3] == 1),
        "a recording of floats has its samples in 24 bits");
    wave_begun(&text, 3u, 1u, 44100u, 64u, 0);
    wave_ended(&text, s_floats, 16u);
    check_that(EMBED_CALL(audio.wave_told, AudioCfg, .text = text.bytes, .length = text.at, .told = &told) ==
                   AUDIO_FORMAT,
               "a recording of floats of 64 bits refuses");
}

// What a WAV file of 8 frames says of its loop. Its chunk `smpl` has `loops` loops, and the first one has the kind
// `kind`. That loop goes from the frame `start` to the frame `end`
static AudioTold loop_told(unsigned int loops, unsigned int kind, unsigned int start, unsigned int end)
{
    static const unsigned char s_frames[8] = {0};
    WaveText text;
    AudioTold told = {0};
    wave_begun(&text, 1u, 1u, 44100u, 8u, 0);
    wave_id(&text, "smpl");
    wave_number(&text, 36u + (loops * 24u), 4u);
    const unsigned int body = text.at;
    EMBED_CALL(memor.set, MemoriaCfg, .dst = &text.bytes[body], .val = 0, .bytes = 36u + (loops * 24u));
    text.at = body + 28u;
    wave_number(&text, loops, 4u);
    if (loops != 0u)
    {
        text.at = body + 40u;
        wave_number(&text, kind, 4u);
        wave_number(&text, start, 4u);
        wave_number(&text, end, 4u);
    }
    text.at = body + 36u + (loops * 24u);
    wave_ended(&text, s_frames, 8u);
    check_that(EMBED_CALL(audio.wave_told, AudioCfg, .text = text.bytes, .length = text.at, .told = &told) ==
                       AUDIO_READ &&
                   (told.count == 8u),
               "a recording with a chunk of loops reads");
    return told;
}

static void loops_checked(void)
{
    const AudioTold one = loop_told(1u, 0u, 2u, 7u);
    const AudioTold two = loop_told(2u, 0u, 0u, 5u);
    check_that((one.loop_start == 2u) && (one.loop_end == 7u) && (two.loop_start == 0u) && (two.loop_end == 5u),
               "a recording gives its first loop, up to its last frame");
    check_that((loop_told(0u, 0u, 0u, 0u).loop_end == 0u) && (loop_told(1u, 1u, 2u, 7u).loop_end == 0u) &&
                   (loop_told(1u, 0u, 2u, 8u).loop_end == 0u) && (loop_told(1u, 0u, 5u, 5u).loop_end == 0u),
               "a loop that goes back, that has one frame or that goes past the end is no loop");
}

// a sound of `count` frames, each sample `sample`
static void sound_filled(embed_i16 *frames, unsigned int count, embed_i16 sample)
{
    for (unsigned int at = 0u; at < count * AUDIO_CHANNELS; at += 1u)
    {
        frames[at] = sample;
    }
}

static void mixes_checked(void)
{
    static embed_i16 s_loud[16];
    static embed_i16 s_low[16];
    static embed_i16 s_short[6];
    static embed_i16 s_out[64];
    static AudioMixer s_mixer;
    sound_filled(s_loud, 8u, 30000);
    sound_filled(s_low, 8u, -1001);
    sound_filled(s_short, 3u, 1000);
    const AudioSound sounds[3] = {{s_loud, 8u}, {s_low, 8u}, {s_short, 3u}};
    EMBED_CALL(audio.mixer_begun, AudioCfg, .mixer = &s_mixer, .sounds = sounds, .sounds_count = 3u);
    (void)EMBED_CALL(audio.played, AudioCfg, .mixer = &s_mixer, .sound = 0u, .gain = AUDIO_GAIN_ONE);
    (void)EMBED_CALL(audio.played, AudioCfg, .mixer = &s_mixer, .sound = 0u, .gain = AUDIO_GAIN_ONE);
    EMBED_CALL(audio.mixed, AudioCfg, .mixer = &s_mixer, .out = s_out, .count = 2u);
    check_that((s_out[0] == 32767) && (s_out[3] == 32767), "two loud voices clamp to the most of 16 bits");
    EMBED_CALL(audio.mixer_begun, AudioCfg, .mixer = &s_mixer, .sounds = sounds, .sounds_count = 3u);
    (void)EMBED_CALL(audio.played, AudioCfg, .mixer = &s_mixer, .sound = 1u, .gain = AUDIO_GAIN_ONE / 2);
    (void)EMBED_CALL(audio.played, AudioCfg, .mixer = &s_mixer, .sound = 2u, .gain = AUDIO_GAIN_ONE);
    EMBED_CALL(audio.mixed, AudioCfg, .mixer = &s_mixer, .out = s_out, .count = 5u);
    check_that((s_out[0] == 1000 - 501) && (s_out[5] == 1000 - 501) && (s_out[6] == -501) && (s_out[9] == -501),
               "a voice adds at its gain, and a sound that ends adds nothing after its end");
    check_that(s_mixer.voices == 1u, "a sound that ends gives back its voice");
    static AudioMixer s_sided;
    EMBED_CALL(audio.mixer_begun, AudioCfg, .mixer = &s_sided, .sounds = sounds, .sounds_count = 3u);
    (void)EMBED_CALL(audio.played, AudioCfg, .mixer = &s_sided, .sound = 2u, .gain = AUDIO_GAIN_ONE,
                     .balance = AUDIO_GAIN_ONE);
    (void)EMBED_CALL(audio.played, AudioCfg, .mixer = &s_sided, .sound = 1u, .gain = AUDIO_GAIN_ONE,
                     .balance = -AUDIO_GAIN_ONE / 2);
    EMBED_CALL(audio.mixed, AudioCfg, .mixer = &s_sided, .out = s_out, .count = 5u);
    check_that((s_out[0] == -1001) && (s_out[1] == 1000 - 501) && (s_out[8] == -1001) && (s_out[9] == -501),
               "a balance takes its share from the gain of the other channel");
    unsigned int taken = 0u;
    while (EMBED_CALL(audio.played, AudioCfg, .mixer = &s_mixer, .sound = 0u, .gain = AUDIO_GAIN_ONE) == AUDIO_READ)
    {
        taken += 1u;
    }
    check_that((taken + 1u >= AUDIO_ORDERS) && (taken <= AUDIO_ORDERS), "a full ring refuses an order");
    EMBED_CALL(audio.mixed, AudioCfg, .mixer = &s_mixer, .out = s_out, .count = 1u);
    check_that((s_mixer.voices == AUDIO_VOICES) &&
                   (EMBED_CALL(audio.played, AudioCfg, .mixer = &s_mixer, .sound = 2u, .gain = 0) == AUDIO_READ),
               "the mix takes the orders, at most AUDIO_VOICES voices play, and the ring has room again");
    EMBED_CALL(audio.mixed, AudioCfg, .mixer = &s_mixer, .out = s_out, .count = 1u);
    unsigned int fresh = 0u;
    for (unsigned int voice = 0u; voice < s_mixer.voices; voice += 1u)
    {
        fresh += (s_mixer.voice[voice].sound == 2u) ? 1u : 0u;
    }
    check_that(fresh == 1u, "where all voices play, an order takes a voice");
}

// 1 where each of the `count` samples at `samples` is `sample`
static int samples_are(const embed_i16 *samples, unsigned int count, embed_i16 sample)
{
    int same = 1;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        same = same && (samples[at] == sample);
    }
    return same;
}

// The states of a mixer over one sound of 8 frames, two frames at a time. The muted state passes over two frames, and
// the paused state passes over none and leaves its order in the ring
static void states_checked(void)
{
    static embed_i16 s_sound[16];
    static embed_i16 s_out[4];
    static AudioMixer s_mixer;
    sound_filled(s_sound, 8u, 1000);
    const AudioSound sounds[1] = {{s_sound, 8u}};
    EMBED_CALL(audio.mixer_begun, AudioCfg, .mixer = &s_mixer, .sounds = sounds, .sounds_count = 1u);
    (void)EMBED_CALL(audio.played, AudioCfg, .mixer = &s_mixer, .sound = 0u, .gain = AUDIO_GAIN_ONE);
    EMBED_CALL(audio.mixed, AudioCfg, .mixer = &s_mixer, .out = s_out, .count = 2u);
    check_that(samples_are(s_out, 4u, 1000) && (s_mixer.voice[0].at == 2u), "a mixer begins with its sound on");
    EMBED_CALL(audio.loudness, AudioCfg, .mixer = &s_mixer, .gain = AUDIO_GAIN_ONE / 4);
    EMBED_CALL(audio.mixed, AudioCfg, .mixer = &s_mixer, .out = s_out, .count = 0u);
    EMBED_CALL(audio.stated, AudioCfg, .mixer = &s_mixer, .state = AUDIO_MUTED);
    EMBED_CALL(audio.mixed, AudioCfg, .mixer = &s_mixer, .out = s_out, .count = 2u);
    check_that(samples_are(s_out, 4u, 0) && (s_mixer.voice[0].at == 4u),
               "a muted mixer gives silence, and its voice goes on");
    EMBED_CALL(audio.stated, AudioCfg, .mixer = &s_mixer, .state = AUDIO_PAUSED);
    (void)EMBED_CALL(audio.played, AudioCfg, .mixer = &s_mixer, .sound = 0u, .gain = AUDIO_GAIN_ONE);
    sound_filled(s_out, 2u, 77);
    EMBED_CALL(audio.mixed, AudioCfg, .mixer = &s_mixer, .out = s_out, .count = 2u);
    check_that(samples_are(s_out, 4u, 0) && (s_mixer.voice[0].at == 4u) && (s_mixer.voices == 1u),
               "a paused mixer gives silence, its voice stays, and its order waits");
    EMBED_CALL(audio.stated, AudioCfg, .mixer = &s_mixer, .state = AUDIO_SOUNDING);
    EMBED_CALL(audio.mixed, AudioCfg, .mixer = &s_mixer, .out = s_out, .count = 2u);
    check_that(samples_are(s_out, 4u, 500) && (s_mixer.voice[0].at == 6u) && (s_mixer.voices == 2u),
               "after the pause the voice goes on, the order starts its own, and both have the gain of all voices");
}

// the `count` frames of `mixer` mixed into `out`
static void mixed_into(AudioMixer *mixer, embed_i16 *out, unsigned int count)
{
    EMBED_CALL(audio.mixed, AudioCfg, .mixer = mixer, .out = out, .count = count);
}

// The sound 0 has the 8 frames 0, 1000 to 7000, and its loop goes from the frame 2 to the frame 5. The sound 1 has one
// level of 1000 over 4000 frames
static void decks_checked(void)
{
    static embed_i16 s_ramp[16];
    static embed_i16 s_level[8000];
    static embed_i16 s_out[8000];
    static AudioMixer s_mixer;
    for (unsigned int at = 0u; at < 16u; at += 1u)
    {
        // a frame of the ramp is 7000 at most
        s_ramp[at] = (embed_i16)((at / 2u) * 1000u);
    }
    sound_filled(s_level, 4000u, 1000);
    const AudioSound sounds[2] = {{s_ramp, 8u, 2u, 6u}, {s_level, 4000u, 0u, 0u}};
    AudioCfg cfg = {.mixer = &s_mixer, .sounds = sounds, .sounds_count = 2u, .gain = AUDIO_GAIN_ONE};
    audio.mixer_begun(&cfg);
    cfg.looped = 1u;
    cfg.deck = 1u;
    (void)audio.played(&cfg);
    mixed_into(&s_mixer, s_out, 12u);
    check_that((s_out[2] == 1000) && (s_out[10] == 5000) && (s_out[12] == 2000) && (s_out[18] == 5000) &&
                   (s_out[20] == 2000) && (s_mixer.voices == 1u),
               "a sound plays its start once and then goes round its loop");
    cfg.start = 9u;
    (void)audio.played(&cfg);
    mixed_into(&s_mixer, s_out, 2u);
    check_that((s_out[0] == 5000) && (s_out[2] == 2000) && (s_mixer.voices == 1u),
               "a new sound takes the place of the old one on its deck, and a start past the loop lies inside it");
    audio.mixer_begun(&cfg);
    cfg = (AudioCfg){.mixer = &s_mixer, .gain = AUDIO_GAIN_ONE, .pitch = AUDIO_PITCH_ONE / 2u};
    (void)audio.played(&cfg);
    mixed_into(&s_mixer, s_out, 20u);
    check_that((s_out[2] == 500) && (s_out[4] == 1000) && (s_out[28] == 7000) && (s_out[30] == 7000) &&
                   (s_out[32] == 0) && (s_mixer.voices == 0u),
               "half of the pitch goes between the frames, and the sound takes two times as long");
    cfg.pitch = AUDIO_PITCH_ONE * 2u;
    (void)audio.played(&cfg);
    mixed_into(&s_mixer, s_out, 6u);
    check_that((s_out[2] == 2000) && (s_out[6] == 6000) && (s_out[8] == 0),
               "two times the pitch takes each other frame");
    cfg = (AudioCfg){.mixer = &s_mixer, .sound = 1u, .gain = AUDIO_GAIN_ONE, .deck = 2u, .looped = 1u, .fade = 3200u};
    (void)audio.played(&cfg);
    mixed_into(&s_mixer, s_out, 3300u);
    check_that((s_out[0] == 0) && (s_out[3200] >= 495) && (s_out[3200] <= 500) && (s_out[6400] == 1000),
               "a fade brings a sound from silence to its gain");
    cfg = (AudioCfg){.mixer = &s_mixer, .deck = 2u, .fade = 1600u, .stops = 1u};
    (void)audio.changed(&cfg);
    mixed_into(&s_mixer, s_out, 1700u);
    check_that((s_out[0] == 1000) && (s_out[1600] >= 495) && (s_out[1600] <= 505) && (s_out[3200] == 0) &&
                   (s_mixer.voices == 0u),
               "and another one takes it away and ends its voice");
}

// The orders of two decks: a voice that holds the other deck, and a deck that keeps its place
static void holds_checked(void)
{
    static embed_i16 s_ramp[20000];
    static embed_i16 s_short[20];
    static embed_i16 s_out[2000];
    static AudioMixer s_mixer;
    for (unsigned int at = 0u; at < 20000u; at += 1u)
    {
        // a frame of the ramp is its own place, 9999 at most
        s_ramp[at] = (embed_i16)(at / 2u);
    }
    sound_filled(s_short, 10u, 100);
    const AudioSound sounds[2] = {{s_ramp, 10000u, 0u, 0u}, {s_short, 10u, 0u, 0u}};
    AudioCfg cfg = {.mixer = &s_mixer, .sounds = sounds, .sounds_count = 2u};
    audio.mixer_begun(&cfg);
    cfg = (AudioCfg){.mixer = &s_mixer, .gain = AUDIO_GAIN_ONE, .deck = 1u, .looped = 1u};
    (void)audio.played(&cfg);
    mixed_into(&s_mixer, s_out, 100u);
    const AudioCfg over = {.mixer = &s_mixer, .sound = 1u, .gain = AUDIO_GAIN_ONE, .holds = 1u};
    (void)audio.played(&over);
    mixed_into(&s_mixer, s_out, 10u);
    check_that(samples_are(s_out, 20u, 100) && (s_mixer.voice[0].at == 100u) && (s_mixer.voices == 1u),
               "a deck waits while the voice that holds it plays");
    mixed_into(&s_mixer, s_out, 64u);
    check_that((s_out[0] == 0) && (s_mixer.voice[0].at == 164u) && (s_mixer.voice[0].left == (AUDIO_FADE_BACK - 64u)),
               "then it goes on from its place with a fade");
    (void)audio.kept(&cfg);
    cfg.stops = 1u;
    cfg.gain = 0;
    (void)audio.changed(&cfg);
    mixed_into(&s_mixer, s_out, 4u);
    check_that(samples_are(s_out, 8u, 0) && (s_mixer.voices == 0u), "a stop with no fade ends the voice at once");
    (void)audio.resumed(&cfg);
    mixed_into(&s_mixer, s_out, 4u);
    check_that((s_out[0] == 164) && (s_out[6] == 167) && (s_mixer.voices == 1u),
               "a deck plays again from the place that it kept");
    const AudioCfg none = {.mixer = &s_mixer, .deck = 5u};
    (void)audio.resumed(&none);
    (void)EMBED_CALL(audio.played, AudioCfg, .mixer = &s_mixer, .sound = 1u, .gain = AUDIO_GAIN_ONE);
    (void)EMBED_CALL(audio.changed, AudioCfg, .mixer = &s_mixer, .stops = 1u);
    mixed_into(&s_mixer, s_out, 1u);
    check_that((s_mixer.voices == 1u) && (s_mixer.voice[0].deck == 1u),
               "the deck 0 stops each voice with no deck, and a deck that kept nothing plays nothing");
    for (unsigned int order = 0u; order < (2u * AUDIO_VOICES); order += 1u)
    {
        (void)EMBED_CALL(audio.played, AudioCfg, .mixer = &s_mixer, .sound = 1u, .gain = AUDIO_GAIN_ONE);
        mixed_into(&s_mixer, s_out, 0u);
    }
    check_that((s_mixer.voices == AUDIO_VOICES) && (s_mixer.voice[0].deck == 1u),
               "where all voices play, an order takes none that has a deck");
}

// the next number of a generator of the same numbers on each run
static unsigned int mix_next(unsigned int *seed)
{
    *seed = (*seed * 1103515245u) + 12345u;
    return *seed >> 8u;
}

static void lanes_checked(void)
{
    static embed_i16 s_frames[MIX_TEST_SOUNDS][MIX_TEST_FRAMES * AUDIO_CHANNELS];
    static embed_i16 s_lanes[AUDIO_BLOCK * 3u * AUDIO_CHANNELS];
    static embed_i16 s_scalar[AUDIO_BLOCK * 3u * AUDIO_CHANNELS];
    static AudioMixer s_one;
    static AudioMixer s_other;
    unsigned int seed = 7u;
    AudioSound sounds[MIX_TEST_SOUNDS];
    for (unsigned int sound = 0u; sound < MIX_TEST_SOUNDS; sound += 1u)
    {
        for (unsigned int at = 0u; at < MIX_TEST_FRAMES * AUDIO_CHANNELS; at += 1u)
        {
            // the low 16 bits of the number are a sample with a sign
            s_frames[sound][at] = (embed_i16)(mix_next(&seed) & 0xffffu);
        }
        sounds[sound] = (AudioSound){s_frames[sound], 1000u + (sound * 997u)};
    }
    EMBED_CALL(audio.mixer_begun, AudioCfg, .mixer = &s_one, .sounds = sounds, .sounds_count = MIX_TEST_SOUNDS);
    EMBED_CALL(audio.mixer_begun, AudioCfg, .mixer = &s_other, .sounds = sounds, .sounds_count = MIX_TEST_SOUNDS);
    int same = 1;
    unsigned int frames = 0u;
    for (unsigned int call = 0u; call < 300u; call += 1u)
    {
        const unsigned int orders = mix_next(&seed) % 3u;
        for (unsigned int order = 0u; order < orders; order += 1u)
        {
            const unsigned int sound = mix_next(&seed) % MIX_TEST_SOUNDS;
            // a gain up to AUDIO_GAIN_ONE fits 32 bits with a sign
            const embed_i32 gain = (embed_i32)(mix_next(&seed) % ((unsigned int)AUDIO_GAIN_ONE + 1u));
            // the balance goes to both sides of 0
            const embed_i32 balance =
                (embed_i32)(mix_next(&seed) % ((2u * (unsigned int)AUDIO_GAIN_ONE) + 1u)) - AUDIO_GAIN_ONE;
            // some plays have a deck, a loop, a pitch and a fade, and some orders change a deck
            const unsigned int deck = mix_next(&seed) % 4u;
            AudioCfg cfg = {.mixer = &s_one,
                            .sound = sound,
                            .gain = gain,
                            .balance = balance,
                            .deck = deck,
                            .looped = (deck == 1u) ? 1u : 0u,
                            .pitch = (deck > 1u) ? (30000u + (mix_next(&seed) % 90000u)) : 0u,
                            .fade = (deck != 0u) ? (mix_next(&seed) % 3000u) : 0u,
                            .holds = (deck == 3u) ? 1u : 0u};
            const int changes = (mix_next(&seed) % 5u) == 0u;
            cfg.stops = changes ? (mix_next(&seed) & 1u) : 0u;
            (void)(changes ? audio.changed(&cfg) : audio.played(&cfg));
            cfg.mixer = &s_other;
            (void)(changes ? audio.changed(&cfg) : audio.played(&cfg));
        }
        const unsigned int count = 1u + (mix_next(&seed) % (AUDIO_BLOCK * 3u));
        EMBED_CALL(audio.mixed, AudioCfg, .mixer = &s_one, .out = s_lanes, .count = count);
        EMBED_CALL(audio.mixed_scalar, AudioCfg, .mixer = &s_other, .out = s_scalar, .count = count);
        same = same && (EMBED_CALL(memor.cmp, MemoriaCfg, .src = s_lanes, .other = s_scalar,
                                   .bytes = count * AUDIO_CHANNELS * EMBED_SIZEOF(embed_i16)) == 0);
        frames += count;
    }
    check_that(same && (frames > AUDIO_BLOCK) && (s_one.voices == s_other.voices),
               "the lanes give the same bits as the scalar form over many orders and counts");
}

// The device of the system opened on a mixer that plays a sound of silence. Where the output of the system plays, the
// thread gives it frames. The close stops the thread, and the count of frames given stops with it. A system with no
// output gives no frames, and the open and the close still end
static void device_checked(void)
{
    static embed_i16 s_quiet[DEVICE_TEST_FRAMES * AUDIO_CHANNELS];
    static AudioMixer s_mixer;
    static AudioDevice s_device;
    const AudioSound sounds[1] = {{s_quiet, DEVICE_TEST_FRAMES}};
    EMBED_CALL(audio.mixer_begun, AudioCfg, .mixer = &s_mixer, .sounds = sounds, .sounds_count = 1u);
    const unsigned int opened = EMBED_CALL(audio_device.opened, AudioDeviceCfg, .device = &s_device, .mixer = &s_mixer);
    check_that(((opened == AUDIO_READ) && (s_device.open == 1u)) ||
                   ((opened == AUDIO_NO_DEVICE) && (s_device.open == 0u)),
               "an open starts the thread of the device, or says that the system gives no device");
    (void)EMBED_CALL(audio.played, AudioCfg, .mixer = &s_mixer, .sound = 0u, .gain = AUDIO_GAIN_ONE);
    unsigned int waited = 0u;
    while ((waited < DEVICE_TEST_WAIT_MS) && (EMBED_ATOMIC_LOAD(&s_device.given) < DEVICE_TEST_GIVEN))
    {
        platform_paused(10u);
        waited += 10u;
    }
    const int playing = EMBED_ATOMIC_LOAD(&s_device.playing) != 0u;
    check_that(!playing || (EMBED_ATOMIC_LOAD(&s_device.given) >= DEVICE_TEST_GIVEN),
               "an output that plays takes the frames of the mixer");
    EMBED_CALL(audio_device.closed, AudioDeviceCfg, .device = &s_device);
    const unsigned int given = EMBED_ATOMIC_LOAD(&s_device.given);
    platform_paused(50u);
    check_that((s_device.open == 0u) && (EMBED_ATOMIC_LOAD(&s_device.given) == given) &&
                   (EMBED_ATOMIC_LOAD(&s_device.playing) == 0u),
               "the close stops the thread, and no frame goes to the output after it");
    EMBED_CALL(audio_device.closed, AudioDeviceCfg, .device = &s_device);
    check_that(s_device.open == 0u, "a close of a device that is not open changes nothing");
    static AudioOutput s_outputs[AUDIO_OUTPUTS];
    const unsigned int count = EMBED_CALL(audio_device.listed, AudioDeviceCfg, .outputs_out = s_outputs);
    int whole = count <= AUDIO_OUTPUTS;
    for (unsigned int at = 0u; at < count; at += 1u)
    {
        whole = whole && (s_outputs[at].id[0] != '\0') && (s_outputs[at].name[0] != '\0');
    }
    check_that(whole, "each output of the list has an id and a name");
    // a system that plays by default plays by the id of an output too, and by an id that no output has
    const char *const ids[2] = {s_outputs[0].id, "no output"};
    int plays = 1;
    for (unsigned int each = 0u; playing && (each < 2u); each += 1u)
    {
        (void)EMBED_CALL(audio_device.opened, AudioDeviceCfg, .device = &s_device, .mixer = &s_mixer, .id = ids[each]);
        for (waited = 0u; (waited < DEVICE_TEST_WAIT_MS) && (EMBED_ATOMIC_LOAD(&s_device.playing) == 0u); waited += 10u)
        {
            platform_paused(10u);
        }
        plays = plays && (EMBED_ATOMIC_LOAD(&s_device.playing) != 0u);
        EMBED_CALL(audio_device.closed, AudioDeviceCfg, .device = &s_device);
    }
    check_that(plays, "an open by an id plays on that output, and on the default one for an id that is gone");
}

#if defined(__linux__)
// the fields between the name of a thread and its policy in its line (proc_pid_stat), 3 to 40
#define STAT_FIELDS 38u

// the threads seen, and those that take turns at a real-time level
static embed_u32 s_threads[2];

static void thread_seen(void *context, const char *name, int folder)
{
    (void)context;
    (void)folder;
    char path[PATH_MAX_LEN];
    char text[1024];
    unsigned long long size = 0ULL;
    VerbaLinea line = mmgr_line_over(path, EMBED_SIZEOF(path));
    mmgr_line_put(&line, "/proc/self/task/");
    mmgr_line_put(&line, name);
    mmgr_line_put(&line, "/stat");
    (void)mmgr_line_finish(&line);
    if (!platform_file_read(path, text, EMBED_SIZEOF(text) - 1u, &size))
    {
        return;
    }
    unsigned long long at = 0ULL;
    while ((at < size) && (text[at] != ')'))
    {
        at += 1ULL;
    }
    at += 1ULL;
    for (embed_u32 field = 0u; (field < STAT_FIELDS) && (at < size); field += 1u)
    {
        at += 1ULL;
        while ((at < size) && (text[at] != ' '))
        {
            at += 1ULL;
        }
    }
    s_threads[0] += 1u;
    // the policy of turns is 2
    s_threads[1] += ((at + 1ULL) < size) && (text[at + 1ULL] == '2') ? 1u : 0u;
}

// A system gives the right or refuses it, and both are right here. A program with threads at two levels is not
static void raise_checked(void)
{
    const unsigned int raised = audio_device.raised();
    (void)platform_folder_listed("/proc/self/task", thread_seen, EMBED_NULL);
    check_that((s_threads[0] > 1u) && (s_threads[1] == ((raised != 0u) ? s_threads[0] : 0u)),
               (raised != 0u) ? "a raise takes each thread of the program"
                              : "a refused raise leaves each thread alone");
}
#else
static void raise_checked(void)
{
}
#endif

int program_main(int word_count, char **words)
{
    (void)word_count;
    (void)words;
    (void)pool_made(POOL_BYTES);
    waves_checked();
    recordings_checked();
    loops_checked();
    mixes_checked();
    states_checked();
    decks_checked();
    holds_checked();
    lanes_checked();
    device_checked();
    raise_checked();
    return check_ended();
}

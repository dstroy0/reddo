// reddo - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
// SPDX-License-Identifier: AGPL-3.0-or-later WITH AdditionRef-Game-exception OR LicenseRef-Commercial OR LicenseRef-Educational
// audio.h: the sound of a game. A sound is whole PCM of 16 bits, two channels at AUDIO_RATE. The read of a WAV file, or
// of the samples that a decoder gives, makes it once. The mixer adds the voices that play into one buffer of the
// device, and the device takes it.
//
// Two threads share the mixer, and no lock. The thread of the game puts an order to play a sound into a ring of
// MMgr (memoria_anularis.h), and only that thread writes the ring. The thread of the device takes the orders and owns
// the voices. The sounds do not change while the device runs. A caller closes the device before it gives back the
// cells of the sounds.
//
// The mix adds AUDIO_LANES samples at a time where the compiler has vectors, and its scalar form gives the same bits
// (audio_wave.c, audio_mix.c). The device of each system is a body of its own (audio_device.h).
//
// A voice can play on a deck, as the music of a game does. A deck plays one sound at a time, and a new one takes the
// place of the old one. Later orders name the deck to fade its voice, to stop it, or to keep its place.
//
// The mixer has a state, one word that the thread of the game writes and the thread of the device reads. It puts the
// sounds on, mutes them, or pauses them
#ifndef AUDIO_H
#define AUDIO_H
#include "embed_atomic.h"
#include "embed_dispatch_layout.h"
#include "embed_types.h"
#include "memoria_anularis/memoria_anularis.h"

typedef struct AudioCfg AudioCfg;

// The frames of each second and the channels of each frame, left then right, which the device plays
#define AUDIO_RATE 48000u
#define AUDIO_CHANNELS 2u

// The voices that play at once, and the orders that wait in the ring, a power of two. Then the frames that one pass of
// the mix adds, and the samples that one step of the lanes adds
#define AUDIO_VOICES 32u
#define AUDIO_ORDERS 64u
#define AUDIO_BLOCK 512u
#define AUDIO_LANES 8u

// The decks of a mixer, from 1 to AUDIO_DECKS. The deck 0 is no deck. Then the pitch of a sound at its own speed, in
// 16.16, with the least and the most one. Then the frames that a fade goes at one gain, and those of the fade that
// brings back a deck after it waited
#define AUDIO_DECKS 16u
#define AUDIO_PITCH_ONE 65536u
#define AUDIO_PITCH_LEAST 4096u
#define AUDIO_PITCH_MOST 1048576u
#define AUDIO_FADE_STEP 32u
#define AUDIO_FADE_BACK (AUDIO_RATE / 2u)

// The gain of a voice at full strength, in 1/32768. Then the most frames of a sound, ten minutes
#define AUDIO_GAIN_ONE 32768
#define AUDIO_FRAMES_MOST (AUDIO_RATE * 600u)

// The answers. A WAV file reads, or it is not a WAV file of RIFF. The next is a file that is not PCM of 8 or 16 bits in
// one or two channels at a rate from 8000 to 192000. Then a sound past AUDIO_FRAMES_MOST, and a full ring. Last, a
// system that gives no device
#define AUDIO_READ 0u
#define AUDIO_NOT_WAVE 1u
#define AUDIO_FORMAT 2u
#define AUDIO_TOO_LARGE 3u
#define AUDIO_FULL 4u
#define AUDIO_NO_DEVICE 5u

// The states of a mixer. A muted mixer gives silence while its voices go on. A paused mixer gives silence too, but its
// voices stay where they are and its orders wait in the ring
#define AUDIO_SOUNDING 0u
#define AUDIO_MUTED 1u
#define AUDIO_PAUSED 2u

// A sound: its frames, each a sample of the left and then of the right, and the count of its frames. Then the first
// frame of its loop, and the frame after the last one. A `loop_end` of 0 loops the whole sound
typedef struct
{
    const embed_i16 *frames;
    unsigned int count;
    unsigned int loop_start;
    unsigned int loop_end;
} AudioSound;

// The samples that a decoder gives: 16 bits each, the channels of a frame side by side. Then the count of the frames,
// their rate in a second and their channels
typedef struct
{
    const embed_i16 *samples;
    unsigned int count;
    unsigned int rate;
    unsigned int channels;
} AudioPcm;

// What a WAV file says of its recording: its rate in a second, its channels, and the count of its frames. Then come the
// first and the last frame of its loop, both 0 for a file with none
typedef struct
{
    unsigned int rate;
    unsigned int channels;
    unsigned int count;
    unsigned int loop_start;
    unsigned int loop_end;
} AudioTold;

// The kinds of an order. It plays a sound, or it brings the voice of a deck to another gain. It keeps the place of the
// voice of a deck, or it plays a deck again from the place that it kept
#define AUDIO_ORDER_PLAY 0u
#define AUDIO_ORDER_CHANGE 1u
#define AUDIO_ORDER_KEEP 2u
#define AUDIO_ORDER_RESUME 3u

// An order of the kind `kind`. The gain is in 1/32768. The balance takes strength from one channel, from
// -AUDIO_GAIN_ONE for the left channel alone to AUDIO_GAIN_ONE for the right one alone. `fade` is the count of frames
// that the gain takes to its goal.
//
// A play begins at the frame `start`, at the pitch `pitch`, and it loops where `looped` is 1. While it plays, the voice
// of the deck `holds` waits. Where `stays` is 1, a sound that its deck plays already goes on, and it takes the gain and
// the pitch of the order. A change ends its voice at its goal where `stops` is 1. `filled` is 0, and it makes the
// bytes of an order a power of two, as the ring takes them
typedef struct
{
    unsigned int kind;
    unsigned int sound;
    embed_i32 gain;
    embed_i32 balance;
    unsigned int deck;
    unsigned int looped;
    unsigned int pitch;
    unsigned int fade;
    unsigned int start;
    unsigned int holds;
    unsigned int stops;
    unsigned int stays;
    unsigned int filled[4];
} AudioOrder;

// A voice: its sound, its next frame, and the part of a frame past it, in 1/65536. Then come its pitch and its deck,
// and whether it loops, ends at the goal of its fade, and waits now. `holds` is the deck that waits for it, 0 for none.
// Last are the gain of each of its channels, the goal of each, and the frames left to them. A gain has
// 1/32768 in steps of 1/256
typedef struct
{
    unsigned int sound;
    unsigned int at;
    unsigned int part;
    unsigned int pitch;
    unsigned int deck;
    unsigned int looped;
    unsigned int stops;
    unsigned int waited;
    unsigned int holds;
    unsigned int left;
    embed_i32 gain[AUDIO_CHANNELS];
    embed_i32 goal[AUDIO_CHANNELS];
} AudioVoice;

// The mixer: the sounds that its voices play, each voice, and the count of the voices that play. Then the voice that
// each deck kept, and a bit for each deck that kept one. The sum of one pass comes next, with the frames of a voice at
// another pitch. Then the ring of the orders and its bytes, and the state, an AUDIO_SOUNDING, AUDIO_MUTED or
// AUDIO_PAUSED. Last is the gain of all voices, in 1/32768
typedef struct
{
    const AudioSound *sounds;
    unsigned int sounds_count;
    AudioVoice voice[AUDIO_VOICES];
    unsigned int voices;
    AudioVoice kept[AUDIO_DECKS + 1u];
    unsigned int kept_bits;
    embed_i32 sum[AUDIO_BLOCK * AUDIO_CHANNELS];
    embed_i16 pitched[AUDIO_BLOCK * AUDIO_CHANNELS];
    mmgr_ring orders;
    EMBED_ALIGN(8) unsigned char order_bytes[AUDIO_ORDERS * EMBED_SIZEOF(AudioOrder)];
    embed_atomic_u32 state;
    embed_atomic_u32 loudness;
} AudioMixer;

// The frames of the sound that the `length` bytes at `text` hold, at the rate `rate`, into `frames_out`. A rate of 0 is
// AUDIO_RATE. The answer is AUDIO_READ, AUDIO_NOT_WAVE, AUDIO_FORMAT or AUDIO_TOO_LARGE
unsigned int audio_wave_counted(const AudioCfg *args);
// The sound that the `length` bytes at `text` hold, read into the `frames_count` frames at `frames`, the count that
// audio_wave_counted gives for the same `rate`. Each frame comes at that rate in two channels, between the two frames
// of the file on each side of it. One channel goes to both. The answer is that of audio_wave_counted
unsigned int audio_wave_read(const AudioCfg *args);
// What the WAV file of the `length` bytes at `text` says of its recording, into `told`. A recording has PCM of 8 to 32
// bits or floats of 32 bits, and it keeps its rate and its channels. The answer is that of audio_wave_counted
unsigned int audio_wave_told(const AudioCfg *args);
// The samples of that recording into `wide`, in 24 bits with a sign, the channels of a frame side by side. It has room
// for the channels times the count of audio_wave_told
unsigned int audio_wave_samples(const AudioCfg *args);
// audio_wave_counted for the samples `pcm`, which need not be there yet. The answer is AUDIO_READ, AUDIO_FORMAT or
// AUDIO_TOO_LARGE
unsigned int audio_pcm_counted(const AudioCfg *args);
// audio_wave_read for the samples `pcm`, into the count of frames that audio_pcm_counted gives for the same `rate`
unsigned int audio_pcm_read(const AudioCfg *args);
// The mixer `mixer` begun with the `sounds_count` sounds at `sounds`, with no voice and no order. Its sounds are on,
// and the gain of all voices is AUDIO_GAIN_ONE
void audio_mixer_begun(const AudioCfg *args);
// the state of `mixer` set to `state`. The next mix of the device takes it
void audio_stated(const AudioCfg *args);
// The gain `gain` put on all voices of `mixer`, from 0 to AUDIO_GAIN_ONE. The next mix of the device takes it, for the
// voices that play too
void audio_loudness(const AudioCfg *args);
// An order to play the sound `sound` of `mixer` at the gain `gain` and the balance `balance`, put in the ring. A
// balance of 0 plays both channels at the gain. Only the thread of the game calls this. The answer is AUDIO_READ, or
// AUDIO_FULL where the ring has no room.
//
// The other fields of a play can stay 0. On the deck `deck`, the sound takes the place of the voice of that deck. With
// `looped` at 1, it goes round its loop until an order stops it.
//
// `pitch` is its speed in 16.16, and 0 is its own one.
// `fade` is the count of frames that bring it from silence to its gain. It begins at the frame `start`. While it plays,
// the voice of the deck `holds` waits, and that voice then fades in again. With `stays` at 1, a sound that the deck
// plays already goes on from its place, and it takes the gain, the balance and the pitch alone
unsigned int audio_played(const AudioCfg *args);
// An order that brings the voice of the deck `deck` to the gain `gain` and the balance `balance` in `fade` frames. With
// `stops` at 1, the voice ends there. The deck 0 means each voice with no deck. The thread and the answer are those of
// audio_played
unsigned int audio_changed(const AudioCfg *args);
// An order that keeps the sound of the deck `deck` with its place, its gain and its pitch. A deck with no voice keeps
// nothing. Then an order that plays what the deck kept again from that place, with a fade of `fade` frames
unsigned int audio_kept(const AudioCfg *args);
unsigned int audio_resumed(const AudioCfg *args);
// The `count` frames at `out` mixed from each voice of `mixer`, after the orders in the ring start their voices. Only
// the thread of the device calls this. A sound that ends gives back its voice. Where all voices play, an order takes
// the voice with no deck that is furthest into its sound
void audio_mixed(const AudioCfg *args);
// audio_mixed one sample at a time, the reference that the lanes match
void audio_mixed_scalar(const AudioCfg *args);

struct AudioCfg
{
    const unsigned char *text;
    unsigned int length;
    const AudioPcm *pcm;
    unsigned int rate;
    unsigned int *frames_out;
    embed_i16 *frames;
    unsigned int frames_count;
    AudioMixer *mixer;
    const AudioSound *sounds;
    unsigned int sounds_count;
    unsigned int sound;
    embed_i32 gain;
    embed_i32 balance;
    embed_i16 *out;
    unsigned int count;
    unsigned int state;
    AudioTold *told;
    embed_i32 *wide;
    unsigned int deck;
    unsigned int looped;
    unsigned int pitch;
    unsigned int fade;
    unsigned int start;
    unsigned int holds;
    unsigned int stops;
    unsigned int stays;
};

typedef struct
{
    unsigned int (*wave_counted)(const AudioCfg *args);
    unsigned int (*wave_read)(const AudioCfg *args);
    unsigned int (*pcm_counted)(const AudioCfg *args);
    unsigned int (*pcm_read)(const AudioCfg *args);
    void (*mixer_begun)(const AudioCfg *args);
    unsigned int (*played)(const AudioCfg *args);
    void (*mixed)(const AudioCfg *args);
    void (*mixed_scalar)(const AudioCfg *args);
    void (*stated)(const AudioCfg *args);
    void (*loudness)(const AudioCfg *args);
    unsigned int (*wave_told)(const AudioCfg *args);
    unsigned int (*wave_samples)(const AudioCfg *args);
    unsigned int (*changed)(const AudioCfg *args);
    unsigned int (*kept)(const AudioCfg *args);
    unsigned int (*resumed)(const AudioCfg *args);
} AudioNs;
EMBED_TABLE_LAYOUT(AudioNs, wave_counted, wave_read, pcm_counted, pcm_read, mixer_begun, played, mixed, mixed_scalar,
                   stated, loudness, wave_told, wave_samples, changed, kept, resumed);
EMBED_TABLE_STORAGE AudioNs audio EMBED_UNUSED = {
    .wave_counted = audio_wave_counted,
    .wave_read = audio_wave_read,
    .pcm_counted = audio_pcm_counted,
    .pcm_read = audio_pcm_read,
    .mixer_begun = audio_mixer_begun,
    .played = audio_played,
    .mixed = audio_mixed,
    .mixed_scalar = audio_mixed_scalar,
    .stated = audio_stated,
    .loudness = audio_loudness,
    .wave_told = audio_wave_told,
    .wave_samples = audio_wave_samples,
    .changed = audio_changed,
    .kept = audio_kept,
    .resumed = audio_resumed,
};

#endif
